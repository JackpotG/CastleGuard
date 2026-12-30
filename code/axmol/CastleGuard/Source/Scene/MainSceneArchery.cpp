#include "Scene/MainScene.h"

#include <algorithm>

void MainScene::aimAndFire()
{
    const auto& tuning = _archer.tuning();
    _aim.reset();
    if (tuning.assist || tuning.guide)
    {
        for (const auto& m : _monsterPool)
        {
            if (!m.interceptsArrows()) continue;
            const auto pos = m.node->getPosition();
            const float travel = m.state == MonsterState::Walk
                ? m.reach.travel((m.targetPos - pos).length())
                : (m.wanderTarget - pos).length();
            _aim.add({pos + ax::Vec2(0, m.bodyR), m.velocity, travel, m.bodyR, m.guard.needsMagic() && !_oath.miracles.breaksShield(m.instanceId)});
        }
    }
    const auto stats = currentCombatStats();
    const auto volley = _archer.plan(_aim, _continuousFire.target(), stats);
    if (tuning.guide && tuning.arrowGravity == 0 && volley.speed > 0)
        _archeryView.guide(volley, _oathBow.captionBounds());
    else
        _archeryView.hideGuide();
    if (fireVolley(volley, stats))
    {
        const bool repeated = _continuousFire.recordVolley();
        _tutorial.shot(repeated);
        if (repeated) _guide.accept(GuideTarget::Hold);
    }
}

bool MainScene::fireVolley(const ArrowVolley& volley, const PlayerCombatStats& stats)
{
    // 只在离弦时读取控制权。飞行中交接不能重涂这一轮已经发射的箭。
    const bool divine = !_oath.automatic;
    if (!_archer.fire(volley, stats, divine)) return false;
    _oath.recordShot(volley.count);
    // 手动和自动共用出箭事件。多重箭只响一次，后台补算不能重放离线期间的出箭声。
    if (_battleRoot->isVisible() && !_oathView.monitoring())
        _oathBow.release(_archer.heading(), _archer.reloadDuration(), divine);
    return true;
}
