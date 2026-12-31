#pragma once

#include <cstddef>
#include <vector>

// 结算页的星落位时间线。只管“什么时候、什么姿态”，不依赖 Axmol，也不判定、不入账：
// 星有没有拿到由结算已提交的评级决定，这里只把它演出来。见 docs/30 第 5.3 节。
//
// 一颗本局新得的星：先从上方落下并显形（FALL），落位的瞬间光环与碎光迸出、“新”标记出现，
// 星体回弹一下（REBOUND）。保留的星和没拿到的星不演，从第一帧起就是终态。
namespace star_reveal
{
inline constexpr float LEAD = .35f;     // 面板出现到第一颗新星开始落下
inline constexpr float STEP = .38f;     // 相邻两颗新星开始落下的间隔
inline constexpr float FALL = .16f;     // 落下用时，终点即落位
inline constexpr float REBOUND = .26f;  // 落位后的回弹用时
inline constexpr float EFFECT = .45f;   // 光环与碎光的持续时间
inline constexpr float FROM_SCALE = 2.2f;
inline constexpr float PULSE = .18f;    // 回弹时多出的最大缩放

struct Pose
{
    float scale = 1;
    float alpha = 1;
    float halo = -1;   // 光环进度 0 至 1，负数表示没有
    float burst = -1;  // 碎光进度 0 至 1，负数表示没有
    bool tag = false;  // “新”标记是否已出现
};

// 一颗新星相对自己开始时刻 u（秒）的姿态。u 为负时还没开始，完全透明。
Pose poseAt(float u);

class Timeline
{
public:
    // isNew[i] 表示行内第 i 个槽是不是本局新得。没有新星时立即结束。
    void begin(std::vector<bool> isNew);
    // 推进时间，把这一步里落位的槽记下来，供播放落位音。
    void advance(float dt);
    // 跳到终态。没来得及落位的星不再补发落位音。
    void finish();
    bool done() const { return _time >= _length; }
    float duration() const { return _length; }
    float time() const { return _time; }
    Pose pose(std::size_t slot) const;
    std::vector<std::size_t> takeLanded();

private:
    std::vector<float> _start;  // 每个槽开始落下的时刻，不演的槽为 -1
    std::vector<std::size_t> _landed;
    float _time = 0, _length = 0;
};
}  // namespace star_reveal
