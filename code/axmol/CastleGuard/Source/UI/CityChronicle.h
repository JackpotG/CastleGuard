#pragma once

#include "UI/CityWelcome.h"
#include "axmol.h"

class KingdomDistrict;

class CityChronicle
{
public:
    void init(ax::Node* city, KingdomDistrict* district, ax::Vec2 wallet);
    void begin(CityStory story, bool replay, const CityBowOrder& order);
    bool sending() const { return _story == CityStory::Bell && !_replay; }
    float elapsed() const { return _elapsed; }
    void reset();
    void advance(float dt);
    bool previewMachine() const;
    bool blessing() const { return lanterns() && _elapsed >= 3.5f; }
    bool lanterns() const { return _story == CityStory::Prayer; }
    bool welcoming() const { return isWelcome(_story); }
    bool active() const { return _story != CityStory::None; }

private:
    void showCaption();
    void signal();
    void pray();
    void openGate(float amount);
    void convoy();
    CityWelcome _welcome;
    ax::Node* _root = nullptr;
    KingdomDistrict* _district = nullptr;
    ax::Sprite *_gate = nullptr, *_cart = nullptr, *_wave = nullptr, *_orb = nullptr;
    ax::Vec2 _wallet;
    std::array<ax::Sprite*, 18> _lights{};
    std::array<ax::Sprite*, 7> _coins{};
    int _gateFrame = -1;
    float _elapsed = 0;
    CityStory _story = CityStory::None;
    bool _replay = false;
    ax::Node* _caption = nullptr;
    ax::Label *_heading = nullptr, *_line = nullptr;
    float _cueTime = 0;
};
