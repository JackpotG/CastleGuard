#pragma once

#include <cstdint>
#include <vector>

// 熔岩带的动画模型：纯数据与时间推进，不依赖任何显示对象。
// 熔岩带是一个宽 width、高 height 的矩形（设计单位，原点在左下角，x 向右、y 向上），
// 模型管理四类会动的东西，显示方（UI/LavaView）每帧读出状态摆放精灵：
//   流纹   亮黄色的细长光带，在岩浆面上向右滑动，各行速度不同，像水流的纹理；
//   浮渣   暗红色的硬壳碎块，比流纹慢，叠在流纹上面，让“流动”一眼能看出来；
//   气泡   在岩浆面上鼓起、破裂；破裂时溅出火星；
//   火星   从岩浆面向上飘散、变小、熄灭。
// 随机数用固定种子的小生成器，同样的尺寸和种子得到同样的动画，便于测试。
namespace lava_flow
{
inline constexpr int STRAND_VARIANTS = 3;
inline constexpr int CRUST_VARIANTS = 3;

// 流纹与浮渣在带两端淡入淡出的距离。
inline constexpr float EDGE_FADE = 56.0f;
// 气泡破裂的动画时长（秒）。
inline constexpr float POP_TIME = 0.30f;

struct Strand
{
    int variant = 0;
    float x = 0, y = 0;   // 中心；y 在 baseY 上下轻微起伏
    float baseY = 0;
    float length = 1;     // 相对原稿长度的横向倍率
    float speed = 0;      // 向右，设计单位 / 秒
    float phase = 0;
};

struct Crust
{
    int variant = 0;
    float x = 0, y = 0;
    float baseY = 0;
    float scale = 1;
    float speed = 0;
    float phase = 0;
    float tilt = 0;       // 当前倾角（度），随浮动轻微摆动
};

enum class BubbleStage
{
    Waiting,  // 还没冒出来
    Growing,  // 鼓起：尺寸从小变到满
    Popping,  // 破裂：圆环扩散、渐隐
};

struct Bubble
{
    BubbleStage stage = BubbleStage::Waiting;
    float x = 0, y = 0;
    float size = 1;       // 满尺寸的倍率
    float age = 0;        // 当前阶段已经过了多久
    float duration = 0;   // 当前阶段一共多久
    // 鼓起的进度 0 到 1，破裂的进度 0 到 1（只在对应阶段有意义）。
    float progress() const { return duration > 0.0f ? age / duration : 1.0f; }
};

struct Ember
{
    bool alive = false;
    float x = 0, y = 0;
    float vx = 0, vy = 0;
    float age = 0, life = 1;
    float size = 1;
    float life01() const { return life > 0.0f ? age / life : 1.0f; }
};

class LavaFlow
{
public:
    // 按熔岩带尺寸重建全部元素。尺寸为零则清空。
    void reset(float width, float height, uint32_t seed = 1);
    void step(float dt);

    float width() const { return _width; }
    float height() const { return _height; }
    // 越小的带元素越小，满高（120）时为 1。
    float sizeFactor() const;

    const std::vector<Strand>& strands() const { return _strands; }
    const std::vector<Crust>& crusts() const { return _crusts; }
    const std::vector<Bubble>& bubbles() const { return _bubbles; }
    const std::vector<Ember>& embers() const { return _embers; }

    // 中心在 x 的元素在带两端的透明度：贴着端点为 0，离端点 EDGE_FADE 以上为 1。
    float edgeFade(float x) const;

    // 按带面积决定的元素数量，公开出来方便测试和显示方预先分配精灵。
    static int strandCount(float width, float height);
    static int crustCount(float width, float height);
    static int bubbleCount(float width, float height);
    static int emberCapacity(float width, float height);

private:
    float random01();
    float randomRange(float low, float high) { return low + (high - low) * random01(); }
    void placeBubble(Bubble& bubble);
    void spawnEmber(float x, float y, float upward);

    float _width = 0, _height = 0;
    float _time = 0;
    float _ambientTimer = 0;
    uint32_t _state = 1;
    std::vector<Strand> _strands;
    std::vector<Crust> _crusts;
    std::vector<Bubble> _bubbles;
    std::vector<Ember> _embers;
};
}  // namespace lava_flow
