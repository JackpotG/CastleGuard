#include "Battle/CombatEffectPool.h"

#include "Battle/BattleArt.h"
#include "Battle/BattleFrames.h"

#include <algorithm>

using namespace ax;

namespace
{
constexpr int POOL_SIZE = 12;
constexpr float MIN_SCALE = 0.01f;  // 缩放到 0 会让精灵的变换矩阵退化，留一个极小值

// 给一个图集精灵部件设置颜色和透明度。部件是白色烘焙的，颜色靠运行时着色。
void tone(IconView* part, float r, float g, float b, float alpha)
{
    part->setColor(Color3B(static_cast<uint8_t>(r * 255.0f + 0.5f), static_cast<uint8_t>(g * 255.0f + 0.5f),
                           static_cast<uint8_t>(b * 255.0f + 0.5f)));
    part->setOpacity(static_cast<uint8_t>(std::clamp(alpha, 0.0f, 1.0f) * 255.0f + 0.5f));
}
}  // namespace

void CombatEffectPool::init(Node* battleRoot)
{
    // 特效专用层：集中管理"活几秒就消失"的图形，层级在箭矢（3）之上、HUD（5）之下
    _layer = Node::create();
    battleRoot->addChild(_layer, 4);

    _effects.reserve(POOL_SIZE);
    for (int i = 0; i < POOL_SIZE; ++i)
    {
        Effect fx;
        fx.node = Node::create();
        fx.node->setVisible(false);
        fx.body = IconView::create();
        fx.ring = IconView::create();
        fx.body->setVisible(false);
        fx.ring->setVisible(false);
        fx.node->addChild(fx.body, 0);
        fx.node->addChild(fx.ring, 1);
        _layer->addChild(fx.node);
        _effects.push_back(fx);
    }
}

// 特效由两个图集精灵部件拼成，播放动画 = 每帧改缩放、颜色和透明度，不再重画矢量图形。
// 圆盘和圆环是白色烘焙的通用部件，按半径缩放（圆环分三档，选最接近的一档）。
void CombatEffectPool::spawn(int kind, const Vec2& pos, float radius, float duration)
{
    for (auto& fx : _effects)
    {
        if (fx.active)
        {
            continue;
        }
        fx.active   = true;
        fx.kind     = kind;
        fx.radius   = radius;
        fx.duration = duration;
        fx.age      = 0.0f;
        fx.node->setPosition(pos);

        fx.body->setVisible(false);
        fx.ring->setVisible(false);
        fx.body->setScale(1.0f);
        fx.ring->setScale(1.0f);
        switch (kind)
        {
        case 0:  // 爆炸：圆盘 + 圆环
        case 1:  // 冰冻区
        case 4:  // 治疗波
            fx.body->show(BattleFrames::FX_DISC, radius);
            fx.ring->show(BattleArt::ringFrameFor(radius), radius);
            break;
        case 3:  // 雷电：折线 + 落点光圈
            fx.body->show(BattleFrames::FX_LIGHTNING, radius);
            fx.ring->show(BattleArt::ringFrameFor(radius), radius);
            break;
        default:  // 箭雨落痕
            fx.body->show(BattleFrames::FX_STREAK);
            break;
        }
        fx.node->setVisible(true);
        return;
    }
}

void CombatEffectPool::update(float delta)
{
    for (auto& fx : _effects)
    {
        if (!fx.active)
        {
            continue;
        }
        fx.age += delta;
        const float t = fx.age / fx.duration;  // 播放进度 0→1
        if (t >= 1.0f)
        {
            fx.active = false;
            fx.node->setVisible(false);
            continue;
        }
        if (fx.kind == 0)
        {
            // 爆炸：圆盘半径 0.3→1 扩散并渐隐，圆环半径 0→1 扩散并渐隐
            fx.body->setScale(0.3f + 0.7f * t);
            tone(fx.body, 1.0f, 0.55f, 0.15f, 0.55f * (1.0f - t));
            fx.ring->setScale(std::max(t, MIN_SCALE));
            tone(fx.ring, 1.0f, 0.85f, 0.40f, 1.0f - t);
        }
        else if (fx.kind == 1)
        {
            // 冰冻区：半透明蓝圆常驻，边缘描亮（持续整个减速时间），亮度随时间略降
            tone(fx.body, 0.35f, 0.75f, 1.0f, 0.18f);
            tone(fx.ring, 0.50f, 0.85f, 1.0f, 0.7f * (1.0f - t * 0.5f));
        }
        else if (fx.kind == 3)
        {
            // 雷电：从高空劈落的锯齿折线（自带白芯黄边）+ 落点光圈扩散，整体渐隐
            tone(fx.body, 1.0f, 1.0f, 1.0f, 1.0f - t);
            fx.ring->setScale(0.4f + 0.6f * t);
            tone(fx.ring, 1.0f, 0.95f, 0.50f, 1.0f - t);
        }
        else if (fx.kind == 4)
        {
            // 治疗波：绿色圆环向外扩散 + 淡淡的填充（生命感 = 绿）
            fx.body->setScale(std::max(t, MIN_SCALE));
            tone(fx.body, 0.35f, 0.90f, 0.45f, 0.20f * (1.0f - t));
            fx.ring->setScale(std::max(t, MIN_SCALE));
            tone(fx.ring, 0.45f, 1.0f, 0.55f, 0.9f * (1.0f - t));
        }
        else
        {
            // 箭雨落痕：一支从上方扎下来的白亮短线，长度收缩并快速淡出
            fx.body->setScale(1.0f, std::max(1.0f - t, MIN_SCALE));
            tone(fx.body, 0.95f, 0.95f, 1.0f, 0.9f * (1.0f - t));
        }
    }
}

void CombatEffectPool::clear()
{
    for (auto& effect : _effects)
    {
        effect.active = false;
        effect.node->setVisible(false);
    }
}
