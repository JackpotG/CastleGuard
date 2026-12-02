#include "Battle/CombatEffectPool.h"

using namespace ax;

namespace
{
constexpr int POOL_SIZE = 12;
}

void CombatEffectPool::init(Node* battleRoot)
{
    // 特效专用层：集中管理"活几秒就消失"的图形，层级在箭矢（3）之上、HUD（5）之下
    _layer = Node::create();
    battleRoot->addChild(_layer, 4);

    _effects.reserve(POOL_SIZE);
    for (int i = 0; i < POOL_SIZE; ++i)
    {
        Effect fx;
        fx.node = DrawNode::create();
        fx.node->setVisible(false);
        _layer->addChild(fx.node);
        _effects.push_back(fx);
    }
}

// 图形内容按 age 每帧重画，播放结束后回池。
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
        fx.node->clear();
        if (fx.kind == 0)
        {
            // 爆炸：半径扩散 + 透明度衰减（DrawNode 动画的本质 = 每帧重画）
            fx.node->drawSolidCircle(Vec2::ZERO, fx.radius * (0.3f + 0.7f * t), 0.0f, 24,
                                     Color4F(1.0f, 0.55f, 0.15f, 0.55f * (1.0f - t)));
            fx.node->drawCircle(Vec2::ZERO, fx.radius * t, 0.0f, 28, false,
                                Color4F(1.0f, 0.85f, 0.40f, 1.0f - t), 4.0f);
        }
        else if (fx.kind == 1)
        {
            // 冰冻区：半透明蓝圆常驻，边缘描亮（持续整个减速时间）
            fx.node->drawSolidCircle(Vec2::ZERO, fx.radius, 0.0f, 28,
                                     Color4F(0.35f, 0.75f, 1.0f, 0.18f));
            fx.node->drawCircle(Vec2::ZERO, fx.radius, 0.0f, 32, false,
                                Color4F(0.50f, 0.85f, 1.0f, 0.7f * (1.0f - t * 0.5f)), 3.0f);
        }
        else if (fx.kind == 3)
        {
            // 雷电：从高空劈落的锯齿折线（每次重画都随机抖一下，模拟电弧闪烁）
            //       + 落点光圈扩散。白亮芯 + 黄边双层线
            const float alpha = 1.0f - t;
            const float h     = fx.radius * 2.6f;  // 从多高处劈下
            Vec2 p0(0, h), p1(-fx.radius * 0.22f, h * 0.66f), p2(fx.radius * 0.18f, h * 0.33f), p3(0, 0);
            const Color4F bolt(1.0f, 0.95f, 0.55f, alpha);
            fx.node->drawLine(p0, p1, bolt, 7.0f);
            fx.node->drawLine(p1, p2, bolt, 6.0f);
            fx.node->drawLine(p2, p3, bolt, 5.0f);
            fx.node->drawLine(p0, p1, Color4F(1, 1, 1, alpha), 3.0f);
            fx.node->drawLine(p1, p2, Color4F(1, 1, 1, alpha), 2.5f);
            fx.node->drawLine(p2, p3, Color4F(1, 1, 1, alpha), 2.0f);
            fx.node->drawCircle(Vec2::ZERO, fx.radius * (0.4f + 0.6f * t), 0.0f, 24, false,
                                Color4F(1.0f, 0.95f, 0.5f, alpha), 3.0f);
        }
        else if (fx.kind == 4)
        {
            // 治疗波：绿色圆环向外扩散 + 淡淡的填充（生命感 = 绿）
            fx.node->drawSolidCircle(Vec2::ZERO, fx.radius * t, 0.0f, 26,
                                     Color4F(0.35f, 0.90f, 0.45f, 0.20f * (1.0f - t)));
            fx.node->drawCircle(Vec2::ZERO, fx.radius * t, 0.0f, 30, false,
                                Color4F(0.45f, 1.0f, 0.55f, 0.9f * (1.0f - t)), 3.5f);
        }
        else
        {
            // 箭雨落痕：一支从上方扎下来的白亮短线，快速淡出
            const float len = 120.0f * (1.0f - t);
            fx.node->drawSolidRect(Vec2(-2.0f, 0), Vec2(2.0f, len),
                                   Color4F(0.95f, 0.95f, 1.0f, 0.9f * (1.0f - t)));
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
