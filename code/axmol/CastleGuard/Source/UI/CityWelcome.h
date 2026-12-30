#pragma once

#include "UI/CityStories.h"
#include "axmol.h"
#include <vector>

class KingdomDistrict;

// 迎接只借用街区门槛。所有活动人物、门扇和翼徽都在同一个可撤销的演出层上。
class CityWelcome
{
public:
    static constexpr float duration = 5.85f;
    void begin(ax::Node* parent, const KingdomDistrict& district, CityStory story);
    void sample(float time);
    void clear();

private:
    enum class Role { Neighbor, Greeter, Child, Keeper, Reader, Smith, Standard, Sentinel };
    struct Resident
    {
        Role role;
        ax::Vec2 door, destination;
        float delay, walkTime;
        ax::Node *root, *body;
        ax::Sprite *head, *arm, *left, *right, *item, *entrance;
        int flagFrame = -1;

        void perform(float t, CityStory greeting);
        void salute(float t, float bow, float stride);
        void carry(float t, float bow, float stride, float hand);
    };
    void placeResident(Role role, ax::Vec2 door, ax::Vec2 destination, float delay, float scale, bool doorway);
    void neighbors(const KingdomDistrict& district);
    void honorGuard();
    void insignia(float t);

    CityStory _story = CityStory::None;
    ax::Node* _root = nullptr;
    ax::Sprite *_seal = nullptr, *_halo = nullptr;
    std::vector<Resident> _crowd;
};
