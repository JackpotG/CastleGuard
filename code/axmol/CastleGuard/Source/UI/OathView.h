#pragma once
#include "UI/GuideSpot.h"
#include <map>
#include "Oath/OathBattle.h"
#include "UI/UpgradeVisuals.h"

const char* oathStopText(oath::Stop reason);

class IconView;
class PanelArt;
class UpgradeDetailPanel;
struct DetailContent;

class OathView
{
public:
    enum class Command { None, Close, Decline, Edit, Advance, Repeat, Watch, Rescue, Stop, RecallCargo, Toggle, Invoke, ReturnCity,
                         Page, Part, Branch, Miracle, Stage, Prayer, Route, Tactics,
                         Answer, History, DismissReceipt, Summon, Review, Growth };
    struct Input
    {
        Command command;
        oath::Action action = oath::Action::Auto;
        int item = 0;
    };
    void init(ax::Scene* scene, std::function<void(Input)> callback);
    void layout(ax::Rect viewport);
    GuideSpot spot(GuideTarget target) const;
    void open(const oath::Progress& p, const EconomyModel& wallet, int next);
    void show(const oath::Progress& p, const EconomyModel& wallet, int next, const std::string& note = "", bool report = false, bool success = false);
    static std::string feedback(oath::Action action, int item);
    void close();
    struct WatchStatus
    {
        int stage, wave, wall, backlog, regroup, elapsed;
        bool crisis;
    };
    void monitor(const oath::Progress& p, const WatchStatus& status);
    void cargoDelivered(int amount);
    void summons(Attendance reason, int stage);
    void receipt(const oath::OfflineJournal& journal, int index, bool arriving, const WatchStatus* watch = nullptr);
    void review(const oath::WatchHistory& history, int index);
    bool modal() const { return _modal; }
    bool monitoring() const { return _monitor; }
    bool opened() const { return _panel->isVisible(); }
    Input touch(ax::Vec2 point) const;
    void hud(bool playing, const oath::Progress& p, const oath::Battle& battle, bool crisis, bool canReturn);

private:
    using State = UpgradeVisuals::NodeState;
    struct Control { ax::Node* root; IconView* icon; ax::Label* text; Command action; };
    std::array<Control,3> _controls{};
    ax::Node *_panel = nullptr, *_pageRoot = nullptr, *_hud = nullptr;
    PanelArt* _frame = nullptr;
    UpgradeDetailPanel* _details = nullptr;
    ax::Label *_status = nullptr, *_progress = nullptr;
    std::function<void(Input)> _send;
    std::map<GuideTarget, ax::Rect> _targets;
    int _growth = -1, _availableStage = 1;
    int _page = 0, _branch = 0, _part = oath::PartCount, _node = 0, _repeat = 0;
    enum class WatchMode { Battle, CatchUp, Regroup, Rescue };
    WatchMode _watchMode = WatchMode::Battle;
    bool _cargoReady = false;
    bool _monitor = false, _prayer = false, _modal = false;
    bool _repeatMode = false, _tactics = false;
    void dialog(float height);
    void activate(Input input);
    void target(ax::Vec2 center, ax::Size size, Input input);
    void label(const std::string& text, float x, float y, int size, ax::Color4B color = UpgradeVisuals::TEXT);
    void button(const std::string& text, float x, float y, float w, Input input,
                const std::string& icon = "", bool enabled = true);
    void card(ax::Vec2 center, const std::string& name, const std::string& frame, Input input, bool selected,
              State state, bool affordable, const std::string& badge = "", float scale = 1);
    void link(ax::Vec2 a, ax::Vec2 b, bool active, bool joint=true);
    void orders(const oath::Progress& p, const EconomyModel& wallet, int next);
    void drawBoard(const struct TowerBoard& board,const oath::Progress& p,const EconomyModel& wallet);
    void growthDetail(const oath::Progress& p,const EconomyModel& wallet);
    void machine(const oath::Progress& p, const EconomyModel& wallet);
    void miracles(const oath::Progress& p, const EconomyModel& wallet);
    void report(const oath::Progress& p);
    void purchase(const oath::Progress& p, const EconomyModel& wallet, DetailContent content, oath::Action action, int item);
};
