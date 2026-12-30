#pragma once

#include "Oath/OathBattle.h"
#include <array>
#include <optional>

// 每场只有一条神迹路线，追击立即接替前一段。状态读战斗对象，秒数只用于表现。
struct MiracleMotion
{
    using Effect = oath::Miracles::Effect;
    static constexpr float strikeLife = .56f;
    static constexpr float blockLife = .32f;
    static constexpr float transferLife = .23f;

    Effect effect = Effect::None;
    float age = 0, blockAge = blockLife, transferAge = transferLife;
    float heading = 0, width = 0, slowDuration = 0, slowLeft = 0, targetRadius = 0;
    ax::Vec2 origin{}, center{}, previous{};
    MonsterInstanceId target = 0;
    std::optional<float> blockX;
    int shield = 0;
    bool heavy = false, lastStand = false, rescued = false;
    // 命中由战斗逐个确认。密集时限制次要碎光，射线和齐射边界始终完整。
    std::array<ax::Vec2, 12> impacts{};
    size_t hitCount = 0;

    void play(Effect event, ax::Vec2 bow, ax::Vec2 focus, float direction,
              const oath::OathTuning& tuning, const oath::Miracles& powers);
    void hit(ax::Vec2 point);
    void block(std::optional<float> x);
    void relayout(ax::Vec2 mount);
    void advance(float dt, const oath::Miracles& powers, ax::Vec2 focus, float radius);
};
