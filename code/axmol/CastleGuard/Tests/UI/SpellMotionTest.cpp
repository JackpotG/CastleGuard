#include "UI/SpellMotion.h"
#include "UI/JudgmentMotion.h"
#include "doctest/doctest.h"
#include "rapidjson/document.h"

#include <cmath>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <set>

namespace
{
using Id = ResearchSpellId;
using Pose = SpellMotion::Pose;
const ax::Rect field{0, 230, 720, 1050};
const ax::Vec2 bow{360, 156};

const SpellMotion::Layer* findPart(const Pose& pose, std::string_view key)
{
    for (size_t i = 0; i < pose.count; ++i)
        if (key == pose.layers[i].key) return &pose.layers[i];
    return nullptr;
}

SpellBurst spell(Id id, float radius)
{
    return {id, {90, 22, radius, 10, 2, 12, 3, .65f, .4f}, {240, 765}};
}
}

TEST_CASE("spell reticle and first impact use the damage circle, including custom radii")
{
    for (float radius : {37.f, 75.f, 135.f, 580.f, 10000.f})
    {
        const auto burst = spell(Id::IceAge, radius);
        const SpellMotion motion(burst, field);
        Pose aim, impact;
        motion.aim(aim, 1.4f);
        motion.impact(impact, 0);
        const bool full = radius == 10000;
        CHECK_EQ(motion.fieldWide(), full);
        for (const auto* pose : {&aim, &impact})
        {
            const auto* rim = findPart(*pose, "spell-rim");
            if (full)
            {
                CHECK_FALSE(rim);
                continue;
            }
            REQUIRE(rim);
            CHECK_EQ(rim->position.x, burst.position.x);
            CHECK_EQ(rim->position.y, burst.position.y);
            CHECK_EQ(rim->sx*100, doctest::Approx(radius));
            CHECK_EQ(rim->sy, rim->sx);
            CHECK(burst.covers({rim->position.x+radius, rim->position.y}));
            CHECK_FALSE(burst.covers({rim->position.x+radius+.1f, rim->position.y}));
        }
    }
}

TEST_CASE("fireball uses actual time to impact for both casters and never outlives its damage")
{
    for (auto source : {CombatSource::Player, CombatSource::Machine})
    for (float delay : {0.f, .07f, .4f, .81f})
    {
        ResearchSpellCasts casts;
        auto b = spell(Id::Fireball,75);
        b.stats.pulses = 1;
        b.stats.castDelay = delay;
        REQUIRE(casts.schedule(b.id,b.stats,b.position,source));
        if (delay > 0)
        {
            const SpellMotion motion(casts.pending()[0].burst,field);
            Pose start, middle, nearEnd;
            motion.prepare(start,bow,casts.pending()[0].remaining);
            REQUIRE(findPart(start,"spell-orb"));
            CHECK(findPart(start,"spell-orb")->position == bow);
            CHECK(casts.advance(delay*.5f).empty());
            motion.prepare(middle,bow,casts.pending()[0].remaining);
            REQUIRE(findPart(middle,"spell-orb"));
            CHECK_GT(findPart(middle,"spell-orb")->position.y, (bow.y+b.position.y)*.5f);
            const float remaining = casts.pending()[0].remaining;
            CHECK(casts.advance(0).empty());
            CHECK_EQ(casts.pending()[0].remaining, remaining);
            motion.prepare(nearEnd,bow,delay*.0001f);
            REQUIRE(findPart(nearEnd,"spell-orb"));
            CHECK_LT((findPart(nearEnd,"spell-orb")->position - ax::Vec2(240,765)).length(),.13f);
        }
        auto impacts = casts.advance(delay*.5f);
        REQUIRE_EQ(impacts.size(),1);
        CHECK_EQ(impacts.front().source, source);
        CHECK(casts.pending().empty());
        Pose contact;
        SpellMotion(impacts.front(),field).impact(contact,0);
        CHECK_FALSE(findPart(contact,"spell-orb"));
        CHECK(findPart(contact,"spell-flame"));
    }
}

TEST_CASE("storm pulse identity survives catch-up, pause and reuse")
{
    auto b = spell(Id::ThunderStorm,135);
    ResearchSpellCasts casts;
    b.stats.castDelay = 0;
    REQUIRE(casts.schedule(b.id,b.stats,b.position));
    auto first = casts.advance(0);
    REQUIRE_EQ(first.size(),1);
    CHECK_EQ(first[0].pulse,0);
    REQUIRE_EQ(casts.pending().size(),1);
    CHECK_EQ(casts.pending()[0].burst.pulse,1);
    CHECK_EQ(casts.pending()[0].remaining,b.stats.pulseInterval);
    auto tail = casts.advance(2);
    REQUIRE_EQ(tail.size(),2);
    CHECK_EQ(tail[0].pulse,1);
    CHECK_EQ(tail[1].pulse,2);
    CHECK(casts.pending().empty());
    REQUIRE(casts.schedule(b.id,b.stats,b.position));
    CHECK_EQ(casts.pending()[0].burst.pulse,0);
    casts.clear();
    CHECK(casts.advance(1).empty());
    CHECK(casts.pending().empty());
}

TEST_CASE("nine spell silhouettes use valid atlas parts at 15, 30 and 60 fps, then clear")
{
    std::ifstream file(std::filesystem::path(__FILE__).parent_path().parent_path().parent_path() /
                       "Content/kingdom/layers.json");
    const std::string data{std::istreambuf_iterator<char>(file),{}};
    rapidjson::Document atlas;
    atlas.Parse(data.c_str());
    REQUIRE(atlas.IsObject());
    std::set<std::string> frames;
    for (int n = 0; n < static_cast<int>(Id::Count); ++n)
    {
        const auto id = static_cast<Id>(n);
        auto b = spell(id,n<3 ? 75 : n<6 ? 135 : 10000);
        for (int fps : {15,30,60})
        {
            CAPTURE(n); CAPTURE(fps);
            for (int i = 0; i <= fps*1.1f; ++i)
            {
                const float age = float(i)/fps;
                b.pulse = i%3;
                SpellMotion motion(b,field);
                Pose windup, impact, sky, aim;
                if (motion.judgment())
                {
                    JudgmentMotion(b,field,0).sky(sky,age);
                    motion.aim(aim,age);
                }
                motion.prepare(windup,bow,b.stats.castDelay-age);
                motion.impact(impact,age);
                if (age == 0) CHECK_GT(impact.count,0);
                if (age >= motion.duration()) CHECK_EQ(impact.count,0);
                if (age >= b.stats.castDelay) CHECK_EQ(windup.count,0);
                for (auto* pose : {&windup,&impact,&sky,&aim})
                {
                    CHECK_LT(pose->count,pose->layers.size());
                    bool valid = true;
                    for (size_t j = 0; j < pose->count; ++j)
                    {
                        const auto& layer = pose->layers[j];
                        frames.insert(layer.key);
                        valid &= std::isfinite(layer.position.x + layer.position.y + layer.angle + layer.sx + layer.sy)
                                 && layer.opacity > 0 && layer.opacity <= 1;
                    }
                    CHECK(valid);
                }
            }
        }
    }
    for (const auto& key : frames)
    {
        CAPTURE(key);
        REQUIRE(atlas.HasMember(key.c_str()));
        CHECK_EQ(std::string(atlas[key.c_str()][0].GetString()),"spells");
    }
}

TEST_CASE("residual spell effects follow each survivor and leave on expiry or pool reuse")
{
    ResearchEnemyStatus status;
    status.burn(2, .35f);
    status.freeze(.64f);
    status.lightning(.98f);
    Pose full, moved, ice, shock, clear, reset;
    SpellMotion::status(full, status, {50,650}, 26, .2f);
    SpellMotion::status(moved, status, {50,600}, 26, .2f);
    REQUIRE_EQ(full.count, 7);
    REQUIRE_EQ(full.count, moved.count);
    for (size_t i = 0; i < full.count; ++i)
    {
        if (full.layers[i].plane == SpellMotion::Plane::Air)
            CHECK_GT(full.layers[i].position.y, 650+26);
        CHECK_EQ(full.layers[i].position.y - moved.layers[i].position.y, doctest::Approx(50));
    }
    status.advance(.4f);
    SpellMotion::status(ice, status, {}, 26, 1);
    CHECK_FALSE(findPart(ice, "spell-flame"));
    CHECK(findPart(ice, "spell-ice"));
    status.advance(.3f);
    SpellMotion::status(shock, status, {}, 26, 2);
    CHECK_EQ(shock.count, 2);
    CHECK(findPart(shock, "spell-arc"));
    status.advance(.3f);
    SpellMotion::status(clear, status, {}, 26, 2);
    CHECK_EQ(clear.count, 0);
    status.burn(12, 2);
    status.reset();
    SpellMotion::status(reset, status, {}, 26, .1f);
    CHECK_EQ(reset.count, 0);
}

TEST_CASE("only a full-field final tier summons the winged sky")
{
    for (int n = 0; n < static_cast<int>(Id::Count); ++n)
    {
        const auto id = static_cast<Id>(n);
        CHECK_FALSE(SpellMotion(spell(id,135),field).judgment());
        CHECK_EQ(SpellMotion(spell(id,10000),field).judgment(), n >= 6);
    }
}

TEST_CASE("each judgment changes every lane between casts and pulses without moving in flight")
{
    for (const auto id : {Id::Armageddon, Id::IceAge, Id::Ragnarok})
    for (const ax::Rect living : {field, ax::Rect(71,219,720,1304), ax::Rect(-17,150,600,787)})
    for (auto source : {CombatSource::Player, CombatSource::Machine})
    {
        ResearchSpellCasts casts;
        auto b = spell(id, 10000);
        b.stats.pulses = id == Id::IceAge ? 1 : 3;
        b.stats.castDelay = id == Id::Armageddon ? .4f : 0;
        std::array<ax::Vec2, JudgmentMotion::sites> previous{};
        for (int rep = 0; rep < 4; ++rep)
        {
            const auto next = casts.nextCastId();
            REQUIRE_FALSE(casts.schedule(Id::None,b.stats,b.position,source));
            REQUIRE(casts.schedule(id,b.stats,b.position,source));
            for (int wave = 0; wave < b.stats.pulses; ++wave)
            {
                const auto pending = casts.pending().front();
                REQUIRE_EQ(pending.burst.castId, next);
                REQUIRE_EQ(pending.burst.pulse, wave);
                const auto preview = JudgmentMotion(pending.burst,living,2428);
                const auto hits = casts.advance(pending.remaining);
                REQUIRE_EQ(hits.size(),1);
                const auto& burst = hits.front();
                CHECK_EQ(burst.castId, next);
                CHECK_EQ(burst.pulse, wave);
                const JudgmentMotion arrived(burst,living,2428);
                Pose fall, touch;
                const SpellMotion spellMotion(burst,living,2428);
                spellMotion.prepare(fall,bow,.00001f);
                spellMotion.impact(touch,0);
                int contact = 0, rocks = 0;
                for (size_t k = 0; k < touch.count; ++k)
                {
                    const auto& layer = touch.layers[k];
                    if (std::string_view(layer.key) != "spell-edict") continue;
                    REQUIRE_LT(contact, JudgmentMotion::sites);
                    const auto p = arrived.site(contact);
                    CHECK(layer.position == p);
                    CHECK(p == preview.site(contact));
                    CHECK(living.containsPoint(p));
                    CHECK(burst.covers({p.x,p.y}));
                    CHECK_EQ(int(3*(p.x-living.getMinX())/living.size.width),contact%3);
                    CHECK_EQ(int(3*(p.y-living.getMinY())/living.size.height),contact/3);
                    if (rep || wave) CHECK_GT((p-previous[contact]).length(),living.size.width*.08f);
                    previous[contact++] = p;
                }
                REQUIRE_EQ(contact, JudgmentMotion::sites);
                for (size_t k = 0; k < fall.count; ++k)
                {
                    const auto& layer = fall.layers[k];
                    if (std::string_view(layer.key) == "spell-meteor")
                        CHECK_LT((arrived.site(rocks++)-layer.position).length(),.12f);
                }
                CHECK_EQ(rocks,id == Id::Armageddon ? JudgmentMotion::sites : 0);
            }
            CHECK(casts.pending().empty());
            casts.clear();
        }
    }
}

TEST_CASE("the crown holds across pulses and releases at the end of the last afterglow")
{
    for (auto id : {Id::Armageddon,Id::IceAge,Id::Ragnarok})
    {
        auto b = spell(id,10000);
        b.stats.pulses = id == Id::IceAge ? 1 : 3;
        b.stats.castDelay = id == Id::Armageddon ? .4f : 0;
        Pose first, final;
        JudgmentMotion(b,field,36).sky(first,0);
        CHECK(findPart(first,"spell-diadem"));
        CHECK(findPart(first,"spell-veil"));
        b.pulse = b.stats.pulses-1;
        const SpellMotion motion(b,field);
        JudgmentMotion(b,field,36).sky(final,motion.duration());
        motion.impact(final,motion.duration());
        CHECK_EQ(final.count,0);
    }
}

TEST_CASE("overlapping judgments keep nine contacts, no duplicate sky and no stale sprites")
{
    for (const auto id : {Id::Armageddon, Id::IceAge, Id::Ragnarok})
    {
        const auto b = spell(id,10000);
        const JudgmentMotion scene(b,field,42);
        Pose preview, residual, end;
        scene.aim(preview,.1f);
        scene.afterglow(residual,0);
        scene.afterglow(end,SpellMotion(b,field).duration());
        CHECK_EQ(end.count,0);
        CHECK_FALSE(findPart(residual,"spell-veil"));
        CHECK_FALSE(findPart(residual,"spell-edict"));
        CHECK_LE(residual.count,3*JudgmentMotion::sites);
        for (const auto* pose : {&preview,&residual})
        {
            int flashes = 0;
            for (size_t i=0; i<pose->count; ++i)
            {
                const auto& p = pose->layers[i];
                if (std::string_view(p.key) == "spell-glint")
                {
                    REQUIRE_LT(flashes,JudgmentMotion::sites);
                    CHECK(p.position == scene.site(flashes));
                    ++flashes;
                }
            }
            CHECK_EQ(flashes,JudgmentMotion::sites);
        }
        if (id == Id::Armageddon)
        {
            Pose primary, eclipsed;
            scene.prepare(primary,.18f,.4f);
            scene.afterglow(eclipsed,-.18f);
            size_t k = 0;
            for (size_t i=0; i<primary.count; ++i)
                if (std::string_view(primary.layers[i].key) == "spell-meteor")
                {
                    REQUIRE_LT(k+1,eclipsed.count);
                    CHECK(primary.layers[i].position == eclipsed.layers[k+1].position);
                    k += 2;
                }
            CHECK_EQ(k,JudgmentMotion::sites*2);
        }
    }
}
