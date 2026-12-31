import json
import tempfile
import threading
import unittest
from unittest.mock import Mock
from http.server import ThreadingHTTPServer
from pathlib import Path
from urllib.error import HTTPError
from urllib.request import Request, urlopen

from server import CONFIG_PATHS, MONSTER_CONFIG_PATH, PROJECT_ROOT, make_handler
from game_launcher import GameLaunchError


class ConfigEditorServerTest(unittest.TestCase):
    def setUp(self):
        self.directory = tempfile.TemporaryDirectory()
        self.root = Path(self.directory.name)
        for kind, relative in CONFIG_PATHS.items():
            target = self.root / relative
            target.parent.mkdir(parents=True, exist_ok=True)
            if kind in ("monsters", "modifiers", "ratings", "oath", "release"):
                target.write_bytes((PROJECT_ROOT / CONFIG_PATHS[kind]).read_bytes())
            else:
                target.write_text(json.dumps({"levels": []} if kind == "levels" else
                                             {"upgrades": [], "skills": []}), encoding="utf-8")
        schema = Path("code/axmol/CastleGuard/Content/config/upgrade-attributes.json")
        (self.root / schema).write_bytes((PROJECT_ROOT / schema).read_bytes())
        icons = Path("code/axmol/CastleGuard/Content/config/progression-icons.json")
        (self.root / icons).write_bytes((PROJECT_ROOT / icons).read_bytes())
        self.launcher = Mock()
        self.launcher.launch.return_value = {"message": "游戏正在打开"}
        self.server = ThreadingHTTPServer(("127.0.0.1", 0), make_handler(self.root, self.launcher))
        self.thread = threading.Thread(target=self.server.serve_forever, daemon=True)
        self.thread.start()
        self.url = f"http://127.0.0.1:{self.server.server_port}"

    def tearDown(self):
        self.server.shutdown()
        self.server.server_close()
        self.thread.join()
        self.directory.cleanup()

    def request(self, path, data=None, content_type="application/json", method=None, origin=None):
        payload = None if data is None else json.dumps(data).encode("utf-8")
        headers = {"Content-Type": content_type}
        if origin:
            headers["Origin"] = origin
        request = Request(self.url + path, data=payload, headers=headers,
                          method=method or ("PUT" if data is not None else "GET"))
        try:
            with urlopen(request) as response:
                return response.status, json.load(response)
        except HTTPError as error:
            return error.code, json.load(error)

    def test_game_launch_uses_fixed_action_and_reports_failures(self):
        status, result = self.request("/api/game/launch", {}, method="POST", origin=self.url)
        self.assertEqual(status, 200)
        self.assertIn("游戏", result["message"])
        self.launcher.launch.assert_called_once_with()
        self.launcher.launch.side_effect = GameLaunchError(409, "游戏已经打开")
        status, result = self.request("/api/game/launch", {}, method="POST")
        self.assertEqual(status, 409)
        self.assertIn("已经打开", result["error"])

    def test_game_launch_rejects_cross_site_and_arbitrary_arguments(self):
        self.assertEqual(self.request("/api/game/launch", {}, method="POST",
                                      origin="http://other-site.invalid")[0], 403)
        self.assertEqual(self.request("/api/game/launch", {}, method="POST", content_type="text/plain")[0], 400)
        self.assertEqual(self.request("/api/game/launch", {"command": "other"}, method="POST")[0], 400)
        self.assertEqual(self.request("/api/game/launch", method="POST")[0], 400)
        self.assertEqual(self.request("/api/game/other", {}, method="POST")[0], 404)
        self.launcher.launch.assert_not_called()

    def test_node_lore_roundtrip_keeps_prices_and_rejects_invalid_captions(self):
        for kind in ("tree", "oath"):
            endpoint = "/api/" + kind
            doc = self.request(endpoint)[1]
            data = json.loads((PROJECT_ROOT / CONFIG_PATHS[kind]).read_text(encoding="utf-8"))
            if kind == "tree":
                data["upgrades"][0]["lore"] = "试射时，靶后多了一堵墙。"
                data["skills"][0]["lore"] = ""
                data["runBuffLore"]["critical"] = "只等它抬头。"
            else:
                data["lore"]["part.ring"] = "第一道齿痕。"
            doc["data"] = data
            self.assertEqual(self.request(endpoint, doc)[0], 200)
            saved = self.request(endpoint)[1]
            self.assertEqual(saved["data"], data)
            if kind == "tree":
                saved["data"]["skills"][1]["lore"] = ["invalid"]
            else:
                saved["data"]["lore"]["part.ring"] = "多行\n不可用"
            self.assertEqual(self.request(endpoint, saved)[0], 400)
            saved = self.request(endpoint)[1]
            saved["data"]["runBuffLore" if kind == "tree" else "lore"]["unknown"] = "未登记的键"
            self.assertEqual(self.request(endpoint, saved)[0], 400)
            self.assertEqual(self.request(endpoint)[1]["data"], data)

    def test_original_research_roundtrip_and_rejected_spell_preserve_revision(self):
        original = json.loads((PROJECT_ROOT / CONFIG_PATHS["tree"]).read_text(encoding="utf-8"))
        loaded = self.request("/api/tree")[1]
        status, saved = self.request("/api/tree", {"revision": loaded["revision"], "data": original})
        self.assertEqual(status, 200)
        self.assertEqual(self.request("/api/tree")[1]["data"], original)
        spell = next(node for node in original["upgrades"] if "spell" in node)
        spell["spell"]["levels"][1]["pulses"] = 0
        self.assertEqual(self.request("/api/tree", {"revision": saved["revision"], "data": original})[0], 400)
        self.assertEqual(self.request("/api/tree")[1]["revision"], saved["revision"])

    def test_oath_cost_tables_save_and_reject_invalid_rows_atomically(self):
        import copy
        loaded = self.request("/api/oath")[1]
        data = loaded["data"]
        row = data["costs"]["improve"]["winch"]
        row.update(currency="crystals", costs=[3, 4, 10], costIncrement=5)
        data["costs"]["learn"]["return"]["currency"] = "faith"
        status, change = self.request("/api/oath", loaded)
        self.assertEqual(status, 200)
        loaded.update(change)
        self.assertEqual(loaded, self.request("/api/oath")[1])
        for path, invalid in (("promote.costs", [0]), ("improve.ring.costs", []), ("improve.winch.costIncrement", -1),
                              ("learn.judgment.costs", [1, True, 3, 4]), ("repair.currency", "unknown"),
                              ("offer.costs", [5, 3.4, 2, 1]), ("prayerGain", 0), ("mechanicalPercent", 101)):
            proposal = copy.deepcopy(loaded)
            fields = path.split(".")
            section = proposal["data"]["costs"]
            for key in fields[:-1]:
                section = section[key]
            section[fields[-1]] = invalid
            self.assertEqual(self.request("/api/oath", proposal)[0], 400)
            self.assertEqual(loaded, self.request("/api/oath")[1])

    def test_tower_tree_layout_and_extensions_save_atomically(self):
        from copy import deepcopy
        release = self.request("/api/release")[1]
        workshop = self.request("/api/tree")[1]
        doc = self.request("/api/oath")[1]
        doc["data"]["tree"] = self.request("/api/oath/schema")[1]["layout"]["defaults"]
        nodes = doc["data"]["tree"]
        nodes[1].update(treeX=.38, icon="agility", name="齿轮", unlockStage=6)
        nodes.append(dict(id="spin", name="加速", track="machine", treeX=.5, treeRow=3,
                          prerequisites=[dict(id="part.ring", level=2)], any=False,
                          costs=[10], currency="coins", costIncrement=1, levelMode="infinite",
                          effects=[dict(attribute="turnBase", values=[.25], increment=.05)]))
        status, change = self.request("/api/oath", doc)
        self.assertEqual(status, 200)
        doc.update(change)
        self.assertEqual(doc, self.request("/api/oath")[1])
        for patch in (dict(treeX=nodes[0]["treeX"], treeRow=0), dict(icon="unknown_icon"),
                      dict(prerequisites=[dict(id="spin", level=1)]), dict(effects=[])):
            invalid = deepcopy(doc)
            invalid["data"]["tree"][-1].update(patch)
            self.assertEqual(self.request("/api/oath", invalid)[0], 400)
        self.assertEqual(doc, self.request("/api/oath")[1])
        self.assertEqual(workshop, self.request("/api/tree")[1])
        self.assertEqual(release, self.request("/api/release")[1])

    def test_release_and_oath_have_independent_revisions_and_validation(self):
        release = self.request("/api/release")[1]
        oath = self.request("/api/oath")[1]
        data = release["data"]["oath"]
        for auto, cast in ((0, 0), (0, 100), (100, 0), (100, 100)):
            data.update(autonomyPercent=auto, castingPercent=cast)
            status, saved = self.request("/api/release", release)
            self.assertEqual(status, 200)
            release.update(saved)
            self.assertEqual(self.request("/api/release")[1], release)
        for key, invalid in (("worldWeights", [33, 33, 33]), ("ritualWeights", [True, 99, 0]),
                             ("autonomyPercent", True), ("castingPercent", 101), ("tuning", {})):
            change = dict(release, data={"version": 1, "oath": {**data, key: invalid}})
            self.assertEqual(self.request("/api/release", change)[0], 400)
        self.assertEqual(self.request("/api/oath")[1], oath)
        schema = self.request("/api/oath/schema")[1]
        self.assertEqual(schema["fields"]["reloadGain"]["kind"], "FLOAT")
        data = oath["data"]
        data.update(regroupSeconds=47, advancePercent=99, repeatPercent=60, returnNodeMinutes=18, protectedCoins=337)
        data["tuning"].update(reloadGain=0.012, initialPriority=2, lossDivisor=2, lampDivisor=7, escortDivisor=9)
        status, saved = self.request("/api/oath", oath)
        self.assertEqual(status, 200)
        oath.update(saved)
        self.assertEqual(self.request("/api/oath")[1], oath)
        for key, invalid in (("advancePercent", 59), ("repeatPercent", 100), ("deliveryInterval", 0), ("offlineMinutes", 481),
                             ("regroupSeconds", -1), ("regroupSeconds", 3601), ("regroupSeconds", True),
                             ("returnNodeMinutes", -1), ("returnNodeMinutes", 121), ("worldWeights", [100, 0, 0]),
                             ("protectedCoins", -1), ("tuning", {**data["tuning"], "escortDivisor": 6}),
                             ("tuning", {}), ("tuning", {**data["tuning"], "energyCost": 20, "energyCap": 3})):
            change = dict(oath, data={**data, key: invalid})
            self.assertEqual(self.request("/api/oath", change)[0], 400)
        self.assertEqual(self.request("/api/oath")[1], oath)
        self.assertEqual(self.request("/api/release")[1], release)

    def test_roundtrip_and_stale_revision(self):
        status, loaded = self.request("/api/levels")
        self.assertEqual(status, 200)
        changed = {"levels": [{"name": "测试关", "clearCrystals": 1, "waves": []}]}
        status, saved = self.request("/api/levels", {"revision": loaded["revision"], "data": changed})
        self.assertEqual(status, 200)
        self.assertNotEqual(saved["revision"], loaded["revision"])
        status, conflict = self.request("/api/levels", {"revision": loaded["revision"], "data": changed})
        self.assertEqual(status, 409)
        self.assertIn("重新载入", conflict["error"])
        self.assertEqual(self.request("/api/levels")[1]["data"], changed)

    def test_presence_roundtrip_and_unknown_marker_rejection(self):
        loaded = self.request("/api/levels")[1]
        data = json.loads((PROJECT_ROOT / CONFIG_PATHS["levels"]).read_text(encoding="utf-8"))
        data["levels"][5]["presence"] = "boss"
        data["levels"][6]["presence"] = "story"
        status, saved = self.request("/api/levels", {"revision": loaded["revision"], "data": data})
        self.assertEqual(status, 200)
        self.assertEqual(self.request("/api/levels")[1]["data"]["levels"][6]["presence"], "story")
        data["levels"][6]["presence"] = "auto"
        self.assertEqual(self.request("/api/levels", {"revision": saved["revision"], "data": data})[0], 400)

    def test_chapter_v2_roundtrip_and_bad_identity_preserve_revision(self):
        data = json.loads((PROJECT_ROOT / CONFIG_PATHS["levels"]).read_text(encoding="utf-8"))
        loaded = self.request("/api/levels")[1]
        data["chapters"].append({"id": "second", "name": "第二章"})
        moved = data["levels"].pop(0)
        moved["chapter"] = "second"
        data["levels"].append(moved)
        status, saved = self.request("/api/levels", {"revision": loaded["revision"], "data": data})
        self.assertEqual(status, 200)
        self.assertEqual(self.request("/api/levels")[1]["data"], data)
        data["levels"][0]["id"] = moved["id"]
        self.assertEqual(self.request("/api/levels", {"revision": saved["revision"], "data": data})[0], 400)
        data["levels"][0]["id"] = "c1-02"
        data["levels"][0]["chapter"] = "missing"
        self.assertEqual(self.request("/api/levels", {"revision": saved["revision"], "data": data})[0], 400)
        self.assertEqual(self.request("/api/levels")[1]["revision"], saved["revision"])

    def test_level_monster_override_roundtrip_and_invalid_value(self):
        data = json.loads((PROJECT_ROOT / CONFIG_PATHS["levels"]).read_text(encoding="utf-8"))
        loaded = self.request("/api/levels")[1]
        data["levels"][24]["monsterOverrides"] = {"boss": {"maxHp": 880, "coinDrop": 30, "attackRange": 720}}
        status, saved = self.request("/api/levels", {"revision": loaded["revision"], "data": data})
        self.assertEqual(status, 200)
        self.assertEqual(self.request("/api/levels")[1]["data"]["levels"][24]["monsterOverrides"]["boss"]["maxHp"], 880)
        self.assertEqual(self.request("/api/levels")[1]["data"]["levels"][24]["monsterOverrides"]["boss"]["attackRange"], 720)
        data["levels"][24]["monsterOverrides"]["boss"]["coinDrop"] = 1.5
        self.assertEqual(self.request("/api/levels", {"revision": saved["revision"], "data": data})[0], 400)
        self.assertEqual(self.request("/api/levels")[1]["revision"], saved["revision"])

    def test_rejects_bad_documents_and_paths(self):
        loaded = self.request("/api/tree")[1]
        status, _ = self.request("/api/tree", {"revision": loaded["revision"], "data": {"skills": []}})
        self.assertEqual(status, 400)
        status, _ = self.request("/api/tree", {"revision": loaded["revision"], "data": loaded["data"]},
                                 content_type="text/plain")
        self.assertEqual(status, 400)
        status, _ = self.request("/api/../../README.md")
        self.assertEqual(status, 404)
        self.assertEqual(self.request("/api/tree")[1], loaded)

    def test_invalid_source_json_has_a_readable_error(self):
        (self.root / CONFIG_PATHS["levels"]).write_text("{broken", encoding="utf-8")
        status, response = self.request("/api/levels")
        self.assertEqual(status, 422)
        self.assertIn("JSON 格式错误", response["error"])

    def test_preview_model_script_is_served(self):
        with urlopen(self.url + "/preview-model.js") as response:
            self.assertEqual(response.status, 200)
            self.assertIn("javascript", response.headers["Content-Type"])
            self.assertIn(b"buildWave", response.read())
        with urlopen(self.url + "/monster-visual.js") as response:
            self.assertEqual(response.status, 200)
            self.assertIn("javascript", response.headers["Content-Type"])
            self.assertIn(b"MonsterVisual", response.read())
        with urlopen(self.url + "/tree-position.js") as response:
            self.assertEqual(response.status, 200)
            self.assertIn("javascript", response.headers["Content-Type"])
            self.assertIn(b"TreePosition", response.read())

    def test_shared_icon_catalog_and_renderer_are_served(self):
        status, result = self.request("/api/icons")
        self.assertEqual(status, 200)
        self.assertTrue(any(icon["id"] == "ice_age" for icon in result["data"]["icons"]))
        from icon_atlas import ATLAS, PAGES
        for key in ["oath/part-5", "result/target", "choice/supplies", "progression/agility"]:
            frame = result["frames"][key]
            x, y, w, h = frame["rect"]
            self.assertTrue(0 < x+w <= frame["size"][0] and 0 < y+h <= frame["size"][1])
            self.assertIn(frame["url"], PAGES)
        for url, stem in PAGES.items():
            with urlopen(self.url + url) as response:
                self.assertEqual(response.read(), (ATLAS / (stem+".png")).read_bytes())
        with urlopen(self.url + "/progression-icons.js") as response:
            self.assertIn(b"ProgressionIconLibrary", response.read())

    def test_shared_connection_router_is_served(self):
        for asset, marker in [("tree-routing.js", b"TreeRouting"),
                              ("tree-router-runtime.js", b"createTreeConnectionRouter")]:
            with urlopen(self.url + "/" + asset) as response:
                self.assertEqual(response.status, 200)
                self.assertIn("javascript", response.headers["Content-Type"])
                self.assertIn(marker, response.read())

    def test_planner_entry_and_home_asset_are_served(self):
        for asset, marker in [("/planner", "游戏策划配置".encode()),
                              ("/planner-home.js", b"PlannerHome")]:
            with urlopen(self.url + asset) as response:
                self.assertEqual(response.status, 200)
                self.assertIn(marker, response.read())

    def test_upgrade_attribute_schema_is_shared_and_read_only(self):
        status, response = self.request("/api/attributes")
        self.assertEqual(status, 200)
        self.assertEqual(response["data"]["attributes"][0]["id"], "arrow_damage")
        self.assertEqual(self.request("/api/attributes", {"data": {}})[0], 400)

    def test_tree_roundtrips_optional_locked_descriptions(self):
        loaded = self.request("/api/tree")[1]
        changed = json.loads((PROJECT_ROOT / CONFIG_PATHS["tree"]).read_text(encoding="utf-8"))
        request = {"revision": loaded["revision"], "data": changed}
        for category in ("upgrades", "skills"):
            changed[category][0]["lockedDescription"] = 42
            self.assertEqual(self.request("/api/tree", request)[0], 400)
            changed[category][0]["lockedDescription"] = "解锁前的提示"
        self.assertEqual(self.request("/api/tree", request)[0], 200)
        self.assertEqual(self.request("/api/tree")[1]["data"], changed)

    def test_monster_speeds_come_from_shared_config(self):
        status, response = self.request("/api/monster-speeds")
        self.assertEqual(status, 200)
        self.assertEqual(len(response["types"]), 14)
        self.assertEqual(response["types"]["normal"], 70)
        self.assertEqual(response["types"]["fast"], 126)
        self.assertEqual(response["types"]["shield"], 52.5)
        monster_target = self.root / MONSTER_CONFIG_PATH
        config = json.loads(monster_target.read_text(encoding="utf-8"))
        config["monsters"]["fast"]["speedMultiplier"] = 2.0
        monster_target.write_text(json.dumps(config), encoding="utf-8")
        self.assertEqual(self.request("/api/monster-speeds")[1]["types"]["fast"], 140)

    def test_guard_hits_belong_only_to_the_wooden_shield(self):
        loaded = self.request("/api/monsters")[1]
        for kind, hits in (("buckler", 0), ("buckler", 21), ("buckler", 1.5),
                           ("buckler", True), ("shield", 3), ("normal", 3)):
            draft = json.loads(json.dumps(loaded))
            draft["data"]["monsters"][kind]["guardHits"] = hits
            self.assertEqual(self.request("/api/monsters", draft)[0], 400)
            self.assertEqual(self.request("/api/monsters")[1], loaded)
        loaded["data"]["monsters"]["buckler"]["guardHits"] = 4
        self.assertEqual(self.request("/api/monsters", loaded)[0], 200)
        self.assertEqual(self.request("/api/monsters")[1]["data"]["monsters"]["buckler"]["guardHits"], 4)

    def test_codex_schema_comes_from_the_game_limits(self):
        status, info = self.request("/api/codex/schema")
        self.assertEqual(status, 200)
        self.assertEqual((info["nameLimit"], info["lineLimit"], info["rewardLimit"]), (10, 40, 9999))
        self.assertEqual(info["textFields"], ["name", "tactic", "note"])
        self.assertEqual(info["rewardFields"], ["coins", "crystals"])

    def test_codex_text_and_reward_round_trip_and_bad_values_are_refused_without_writing(self):
        loaded = self.request("/api/monsters")[1]
        self.assertEqual(loaded["data"]["monsters"]["ghost"]["codex"]["reward"], {"coins": 0, "crystals": 0})
        for path, value in (("name", ""), ("name", "字" * 11), ("tactic", "第一行\n第二行"), ("note", " 前导空格"),
                            ("reward.coins", -1), ("reward.crystals", 10000), ("reward.coins", 1.5),
                            ("reward.coins", True), ("title", "多余字段")):
            draft = json.loads(json.dumps(loaded))
            owner = draft["data"]["monsters"]["ghost"]["codex"]
            *parents, leaf = path.split(".")
            for key in parents:
                owner = owner[key]
            owner[leaf] = value
            self.assertEqual(self.request("/api/monsters", draft)[0], 400, path)
            self.assertEqual(self.request("/api/monsters")[1], loaded)
        loaded["data"]["monsters"]["ghost"]["codex"].update(name="幽魂", reward={"coins": 3, "crystals": 1})
        self.assertEqual(self.request("/api/monsters", loaded)[0], 200)
        saved = self.request("/api/monsters")[1]["data"]["monsters"]["ghost"]["codex"]
        self.assertEqual((saved["name"], saved["reward"]), ("幽魂", {"coins": 3, "crystals": 1}))

    def test_ratings_schema_comes_from_the_game_limits(self):
        status, info = self.request("/api/ratings/schema")
        self.assertEqual(status, 200)
        self.assertEqual((info["starCount"], info["nameLimit"], info["conditionLimit"]), (3, 6, 4))
        self.assertEqual(info["conditions"], ["clear", "wallAtLeast", "leaksAtMost", "bossVolleysAtMost"])
        self.assertEqual(info["limits"]["wallAtLeast"], {"min": 1, "max": 100})
        self.assertEqual(info["bossOnly"], ["bossVolleysAtMost"])

    def test_ratings_round_trip_and_bad_values_are_refused_without_writing(self):
        loaded = self.request("/api/ratings")[1]
        self.assertEqual([star["name"] for star in loaded["data"]["stars"]], ["通关", "稳固", "完美"])
        bad_edits = (
            lambda d: d["stars"][1]["conditions"][0].update(value=0),
            lambda d: d["stars"][1]["conditions"][0].update(value=101),
            lambda d: d["stars"][1]["conditions"][0].update(value=True),
            lambda d: d["stars"][1].update(name=""),
            lambda d: d["stars"][1].update(name="字" * 7),
            lambda d: d["stars"][0].update(conditions=[{"type": "wallAtLeast", "value": 50}]),
            lambda d: d["stars"][2].update(conditions=[]),
            lambda d: d["stars"][2]["conditions"].append({"type": "wallAtLeast", "value": 90}),
            lambda d: d["stars"][2]["conditions"].append({"type": "bossVolleysAtMost", "value": 0}),
            lambda d: d["stars"].pop(),
            lambda d: d.update(extra=1),
        )
        for index, mutate in enumerate(bad_edits):
            draft = json.loads(json.dumps(loaded))
            mutate(draft["data"])
            self.assertEqual(self.request("/api/ratings", draft)[0], 400, index)
            self.assertEqual(self.request("/api/ratings")[1], loaded, index)
        loaded["data"]["stars"][1].update(name="扎实", conditions=[{"type": "wallAtLeast", "value": 75}])
        self.assertEqual(self.request("/api/ratings", loaded)[0], 200)
        saved = self.request("/api/ratings")[1]["data"]["stars"][1]
        self.assertEqual((saved["name"], saved["conditions"]), ("扎实", [{"type": "wallAtLeast", "value": 75}]))

    def test_level_rating_override_round_trips_and_bad_overrides_are_refused(self):
        data = json.loads((PROJECT_ROOT / CONFIG_PATHS["levels"]).read_text(encoding="utf-8"))
        loaded = self.request("/api/levels")[1]
        data["levels"][0]["rating"] = {"2": {"off": True}, "3": {"conditions": [{"type": "wallAtLeast", "value": 80}]}}
        data["levels"][24]["rating"] = {"3": {"conditions": [{"type": "wallAtLeast", "value": 100},
                                                                {"type": "bossVolleysAtMost", "value": 0}]}}
        status, saved = self.request("/api/levels", {"revision": loaded["revision"], "data": data})
        self.assertEqual(status, 200)
        stored = self.request("/api/levels")[1]["data"]["levels"]
        self.assertEqual(stored[0]["rating"]["2"], {"off": True})
        self.assertEqual(stored[24]["rating"]["3"]["conditions"][1]["type"], "bossVolleysAtMost")
        bad_overrides = (
            (0, {"1": {"off": True}}),
            (0, {"4": {"off": True}}),
            (0, {"2": {"off": True, "conditions": [{"type": "wallAtLeast", "value": 50}]}}),
            (0, {"2": {"conditions": []}}),
            (0, {"2": {"conditions": [{"type": "clear"}]}}),
            (0, {"3": {"conditions": [{"type": "wallAtLeast", "value": 101}]}}),
            (0, {"3": {"conditions": [{"type": "bossVolleysAtMost", "value": 0}]}}),  # level 1 has no boss
            (24, {"3": {"conditions": [{"type": "bossVolleysAtMost", "value": 10}]}}),
        )
        for index, rating in bad_overrides:
            draft = json.loads(json.dumps(data))
            draft["levels"][index]["rating"] = rating
            self.assertEqual(self.request("/api/levels", {"revision": saved["revision"], "data": draft})[0], 400, (index, rating))
            self.assertEqual(self.request("/api/levels")[1]["revision"], saved["revision"])

    def test_monster_preview_reads_the_game_atlas_and_magic_overlay(self):
        self.assertEqual(self.request("/api/monster-art")[0], 404)
        for asset in ("atlas/monsters.plist", "atlas/monsters.png", "kingdom/layers.json", "kingdom/parapet.png"):
            rel = MONSTER_CONFIG_PATH.parent.parent / asset
            (self.root / rel).parent.mkdir(exist_ok=True)
            (self.root / rel).write_bytes((PROJECT_ROOT / rel).read_bytes())
        status, info = self.request("/api/monster-art")
        self.assertEqual(status, 200)
        self.assertIn("shield-shielded", info["cells"])
        self.assertIn("buckler-cracked", info["cells"])
        self.assertEqual(len(info["veil"]), 2)
        for path in ("/monster-art.png", "/monster-veil.png"):
            with urlopen(self.url + path) as response:
                self.assertEqual(response.headers["Content-Type"], "image/png")
                self.assertTrue(response.read().startswith(b"\x89PNG"))

    def test_monster_config_roundtrip_and_conflict(self):
        loaded = self.request("/api/monsters")[1]
        changed = loaded["data"]
        changed["baseSpeed"] = 80
        changed["monsters"]["fast"]["speedMultiplier"] = 2.0
        changed["monsters"]["fast"]["attackRange"] = 12.5
        changed["monsters"]["normal"].pop("attackRange", None)
        changed["monsters"]["fast"].update(reflectionFlat=2, reflectionRatio=.5, reflectionIncomingRatio=.25)
        status, saved = self.request("/api/monsters", {"revision": loaded["revision"], "data": changed})
        self.assertEqual(status, 200)
        self.assertNotEqual(saved["revision"], loaded["revision"])
        self.assertEqual(self.request("/api/monster-speeds")[1]["types"]["fast"], 160)
        self.assertEqual(self.request("/api/monsters")[1]["data"], changed)
        self.assertEqual(self.request("/api/monsters", {"revision": loaded["revision"], "data": changed})[0], 409)

    def test_monster_reflection_rejects_invalid_values_without_writing(self):
        loaded = self.request("/api/monsters")[1]
        for field, value in (("reflectionFlat", -1), ("reflectionFlat", 100000),
                             ("reflectionRatio", 11), ("reflectionIncomingRatio", -1),
                             ("reflectionRatio", True), ("reflectionFlat", "2")):
            changed = json.loads(json.dumps(loaded["data"]))
            changed["monsters"]["normal"][field] = value
            self.assertEqual(self.request("/api/monsters", {"revision": loaded["revision"], "data": changed})[0], 400)
        self.assertEqual(self.request("/api/monsters")[1], loaded)

    def test_optional_ability_roundtrip_and_unmount(self):
        loaded = self.request("/api/monsters")[1]
        changed = loaded["data"]
        normal = changed["monsters"]["normal"]
        normal["abilities"] = [{"id": "damage_reflection", "flat": 2, "ratio": .5, "incomingRatio": .25}]
        status, saved = self.request("/api/monsters", {"revision": loaded["revision"], "data": changed})
        self.assertEqual(status, 200)
        self.assertEqual(self.request("/api/monsters")[1]["data"], changed)
        normal["abilities"] = []
        self.assertEqual(self.request("/api/monsters", {"revision": saved["revision"], "data": changed})[0], 200)
        self.assertEqual(self.request("/api/monsters")[1]["data"]["monsters"]["normal"]["abilities"], [])

    def test_invalid_attachments_do_not_write(self):
        loaded = self.request("/api/monsters")[1]
        for abilities in ({}, [{"id": "unknown"}], [{"id": "damage_reflection"}] * 2,
                          [{"id": "damage_reflection", "ratio": 11}],
                          [{"id": "damage_reflection", "flat": True}],
                          [{"id": "damage_reflection", "typo": 1}]):
            changed = json.loads(json.dumps(loaded["data"]))
            changed["monsters"]["normal"]["abilities"] = abilities
            self.assertEqual(self.request("/api/monsters", {"revision": loaded["revision"], "data": changed})[0], 400)
        self.assertEqual(self.request("/api/monsters")[1], loaded)
        tree = self.request("/api/tree")[1]
        node = {"abilities": [], "effects": [{"attribute": "reflection_flat"}]}
        self.assertEqual(self.request("/api/tree", {"revision": tree["revision"], "data": {"upgrades": [node], "skills": []}})[0], 400)
        self.assertEqual(self.request("/api/tree")[1], tree)

    def test_monster_config_rejects_values_game_cannot_load(self):
        loaded = self.request("/api/monsters")[1]
        cases = [
            ("baseSpeed", 0),
            ("baseSpeed", 10 ** 1000),
            ("baseBodyRadius", 49),
            ("maxHp", 0),
            ("speedMultiplier", 10.1),
            ("actionPower", 1.5),
            ("coinDrop", 101),
            ("stopRatioMax", -1),
            ("attackRange", -1),
            ("attackRange", True),
            ("attackRange", 2001),
        ]
        for field, value in cases:
            with self.subTest(field=field):
                data = json.loads(json.dumps(loaded["data"]))
                if field in ("baseSpeed", "baseBodyRadius"):
                    data[field] = value
                else:
                    data["monsters"]["normal"][field] = value
                self.assertEqual(self.request("/api/monsters", {"revision": loaded["revision"], "data": data})[0], 400)
        data = json.loads(json.dumps(loaded["data"]))
        data["monsters"]["normal"]["stopRatioMin"] = 0.5
        self.assertEqual(self.request("/api/monsters", {"revision": loaded["revision"], "data": data})[0], 400)
        data = json.loads(json.dumps(loaded["data"]))
        del data["monsters"]["fast"]
        self.assertEqual(self.request("/api/monsters", {"revision": loaded["revision"], "data": data})[0], 400)
        self.assertEqual(self.request("/api/monsters")[1], loaded)

    def use_real_campaign(self):
        for kind, name in (("tree", "upgrades.json"), ("levels", "waves.json")):
            real = PROJECT_ROOT / CONFIG_PATHS[kind]
            (self.root / CONFIG_PATHS[kind]).write_bytes(real.read_bytes())
        data = json.loads((self.root / CONFIG_PATHS["levels"]).read_text(encoding="utf-8"))
        data["chapters"] = [c for c in data["chapters"] if "generator" not in c]
        data["levels"] = [level for level in data["levels"] if "generated" not in level]
        data["chapters"].append({"id": "g1", "name": "测试章", "generator": {"seed": 7, "levelCount": 10}})
        return data

    def test_campaign_generation_previews_without_writing_the_file(self):
        data = self.use_real_campaign()
        path = self.root / CONFIG_PATHS["levels"]
        before = path.read_bytes()
        status, result = self.request("/api/campaign/generate", {"data": data, "chapterId": "g1"},
                                      method="POST", origin=self.url)
        self.assertEqual(status, 200)
        self.assertEqual(len(result["data"]["levels"]), len(data["levels"]) + 10)
        self.assertEqual(len(result["rows"]), 10)
        self.assertEqual(result["report"]["firstStage"], len(data["levels"]) + 1)
        self.assertEqual(path.read_bytes(), before)
        status, edited = self.request("/api/campaign/generate", {
            "data": data, "chapterId": "g1", "generator": {"seed": 7, "levelCount": 15}, "route": "balanced"}, method="POST")
        self.assertEqual((status, len(edited["rows"])), (200, 15))
        status, audit = self.request("/api/campaign/audit", {"data": result["data"], "chapterId": "g1"}, method="POST")
        self.assertEqual((status, audit["rows"], audit["samples"]), (200, result["rows"], result["samples"]))

    def test_generator_description_exposes_defaults_limits_and_themes(self):
        status, info = self.request("/api/campaign/generator")
        self.assertEqual(status, 200)
        self.assertEqual(info["defaults"]["monsterHp"]["anchorStage"], 100)
        self.assertEqual(info["limits"]["waveSize"]["cap"], {"min": 3, "max": 12, "integer": True})
        self.assertEqual(len(info["themes"]), 9)
        self.assertTrue(all(set(group) == set(info["limits"][name]) for name, group in info["defaults"].items()))

    def test_campaign_generation_rejects_bad_requests(self):
        data = self.use_real_campaign()
        post = lambda body, **kw: self.request("/api/campaign/generate", body, method="POST", **kw)
        self.assertEqual(post({"data": data, "chapterId": "g1"}, origin="http://other-site.invalid")[0], 403)
        self.assertEqual(post({"data": data, "chapterId": "g1"}, content_type="text/plain")[0], 400)
        self.assertEqual(post({"data": data})[0], 400)
        self.assertEqual(post({"data": data, "chapterId": "missing"})[0], 400)
        self.assertEqual(post({"data": data, "chapterId": "g1", "generator": {"seed": 1, "levelCount": 0}})[0], 400)
        self.assertEqual(post({"data": data, "chapterId": "g1", "route": "reckless"})[0], 400)
        self.assertEqual(post({"data": {"version": 2}, "chapterId": "g1"})[0], 400)

    def test_saving_rejects_invalid_generator_parameters(self):
        data = self.use_real_campaign()
        loaded = self.request("/api/levels")[1]
        data["chapters"][-1]["generator"]["levelCount"] = 999
        self.assertEqual(self.request("/api/levels", {"revision": loaded["revision"], "data": data})[0], 400)
        data["chapters"][-1]["generator"]["levelCount"] = 10
        self.assertEqual(self.request("/api/levels", {"revision": loaded["revision"], "data": data})[0], 200)

    def test_modifiers_round_trip_and_reject_values_the_game_would_refuse(self):
        status, loaded = self.request("/api/modifiers")
        self.assertEqual(status, 200)
        self.assertEqual(set(loaded["data"]["affixes"]), {"giant", "swift", "regen", "command"})
        edited = json.loads(json.dumps(loaded["data"]))
        edited["affixes"]["giant"]["hpScale"] = 3.0
        status, saved = self.request("/api/modifiers", {"revision": loaded["revision"], "data": edited})
        self.assertEqual(status, 200)
        self.assertEqual(self.request("/api/modifiers")[1]["data"]["affixes"]["giant"]["hpScale"], 3.0)
        broken = []
        for path, value in (("affixes.giant.hpScale", 11), ("affixes.swift.intervalScale", 0.1),
                            ("rules.flank.every", 2.5), ("rules.reinforce.perWave", 0),
                            ("rules.reinforce.monster", "boss"), ("rules.reinforce.monster", "dragon"),
                            ("eliteCoinBonus", 21), ("eliteCoinBonus", True)):
            data = json.loads(json.dumps(edited))
            owner = data
            *parents, leaf = path.split(".")
            for key in parents:
                owner = owner[key]
            owner[leaf] = value
            broken.append(data)
        missing = json.loads(json.dumps(edited))
        del missing["affixes"]["regen"]
        extra = json.loads(json.dumps(edited))
        extra["rules"]["flank"]["surprise"] = 1
        blank = json.loads(json.dumps(edited))
        blank["rules"]["flank"]["summary"] = " "
        for data in (*broken, missing, extra, blank):
            self.assertEqual(self.request("/api/modifiers", {"revision": saved["revision"], "data": data})[0], 400)
        stale = json.loads(json.dumps(edited))
        stale["challenges"] = {}  # the removed challenge section is no longer part of the file
        self.assertEqual(self.request("/api/modifiers", {"revision": saved["revision"], "data": stale})[0], 400)
        self.assertEqual(self.request("/api/modifiers")[1]["data"], edited)

    def test_saving_levels_validates_elites_and_rules(self):
        data = self.use_real_campaign()
        level = data["levels"][0]
        level["waves"][0]["groups"][0].update({"type": "normal", "count": 4, "elite": {"affix": "command", "count": 1}})
        level["rule"] = "reinforce"
        loaded = self.request("/api/levels")[1]
        status, saved = self.request("/api/levels", {"revision": loaded["revision"], "data": data})
        self.assertEqual(status, 200)

        def refused(mutate):
            draft = json.loads(json.dumps(data))
            mutate(draft["levels"][0])
            return self.request("/api/levels", {"revision": saved["revision"], "data": draft})[0] == 400

        group = lambda lv: lv["waves"][0]["groups"][0]
        self.assertTrue(refused(lambda lv: group(lv).update(elite={"affix": "giant", "count": 9})))
        self.assertTrue(refused(lambda lv: group(lv).update(elite={"affix": "tough", "count": 1})))
        self.assertTrue(refused(lambda lv: lv.update(rule="tornado")))

    def test_audit_weighs_elites_and_reinforcements_from_modifiers_json(self):
        data = self.use_real_campaign()
        audit = lambda: next(row for row in self.request(
            "/api/campaign/audit", {"data": data, "chapterId": "c1"}, method="POST")[1]["rows"] if row["id"] == "c1-01")
        plain = audit()
        group = data["levels"][0]["waves"][0]["groups"][0]
        group["elite"] = {"affix": "giant", "count": 1}
        modifiers = json.loads((PROJECT_ROOT / CONFIG_PATHS["modifiers"]).read_text(encoding="utf-8"))
        weighted = audit()
        self.assertEqual(weighted["direct_gold"], plain["direct_gold"] + modifiers["eliteCoinBonus"])
        self.assertGreater(weighted["direct_total_hp"], plain["direct_total_hp"])
        del group["elite"]
        data["levels"][0]["rule"] = "reinforce"
        reinforced = audit()
        extra = modifiers["rules"]["reinforce"]["perWave"] * len(data["levels"][0]["waves"])
        self.assertEqual(reinforced["enemies"], plain["enemies"] + extra)
        self.assertGreater(reinforced["direct_gold"], plain["direct_gold"])


if __name__ == "__main__":
    unittest.main()
