#pragma once

#include "UI/CityStories.h"
#include "UI/CityPerson.h"
#include "axmol.h"
#include <vector>

class KingdomDistrict;

// 迎接只借用街区门槛。临时出迎的居民、门扇和翼徽都在同一个可撤销的演出层上。
class CityWelcome
{
public:
    static constexpr float duration = 5.85f;
    void begin(ax::Node* parent, const KingdomDistrict& district, CityStory story);
    void sample(float time);
    void clear();

private:
    using Role = CityPerson::Role;
    struct Resident
    {
        CityPerson person;
        ax::Vec2 door, destination;
        float delay, walkTime, departure;
        ax::Sprite* entrance;
        bool turnHome;
        void perform(float t, CityStory greeting);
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
