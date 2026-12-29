#pragma once
#include "Oath/OathProgress.h"
#include <algorithm>
#include "Battle/ArrowAim.h"
#include "Battle/CombatDamage.h"

namespace oath
{
struct Contact
{
    MonsterInstanceId id;
    MonsterType type;
    AimTarget target;
    float distance, hp;
    bool claimed = false;
};
struct Aim
{
    ax::Vec2 point;
    MonsterInstanceId id = 0;
    bool release = false;
};

class Drive
{
public:
    void engage(float heading) { *this = {}; _angle = heading; }
    Aim advance(float dt, const Machine& machine, Policy policy, const std::vector<Contact>& contacts,
                ax::Vec2 origin, float scale, float speed, float reload, bool strained);
    float interval(const Machine& machine, float normal) const;
    float heading() const { return _angle; }
private:
    float _angle = 0, _speed = 0, _scan = 0, _hold = 0;
    MonsterInstanceId _lock = 0;
    ax::Vec2 _velocity;
};

class Rite
{
public:
    // A sacrificed charge is committed at preparation, mana only on release.
    int advance(float dt, const Progress& p, int towers, int readySlot);
    void cancel() { _slot = -1; _remaining = 0; }
    void onKill(const OathTuning& t = {}) { _energy = std::min(t.energyCap, _energy + 1); }
    bool busyTower() const { return _slot >= 0 && !_sacrifice; }
    bool strained() const { return _strain > 0; }
    float remaining() const { return _remaining; }
    bool sacrificed() const { return _sacrifice; }
    bool overloaded() const { return _overloaded; }
private:
    int _slot = -1, _energy = 0;
    float _remaining = 0, _strain = 0;
    bool _sacrifice = false, _overloaded = false;
};

class Miracles
{
public:
    enum class Effect { None, Slow, Pierce, Shield, Mark, Volley, Escort, Recall };
    Effect invoke(const Faith& faith, MonsterInstanceId target, int wall, int maxWall, bool away, const OathTuning& tuning = {});
    int absorb(int damage, int hp);
    bool breaksShield(MonsterInstanceId id) const { return _expose && id == _marked; }
    bool marked(MonsterInstanceId id) const { return _marked && id == _marked; }
    void killed(MonsterInstanceId id, MonsterInstanceId successor);
    void advance(float dt);
    float timeScale() const { return _slow > 0 ? _scale : 1; }
    bool used() const { return _used; }
    bool followUp() const { return _followUp; }
    int protection() const { return _protection; }
private:
    bool _used = false, _followUp = false, _lastStand = false;
    bool _expose = false, _transfer = false, _heavy = false;
    int _shield = 0, _protection = 0;
    float _scale = 1, _slow = 0, _markTime = 0;
    MonsterInstanceId _marked = 0;
};
struct Battle
{
    Drive drive;
    Rite rite;
    Miracles miracles;
    Outcome result;
    MonsterInstanceId commanded = 0;
    float commandDelay = 0;
    bool automatic = false, alarm = false;
    void begin(Attendance reason, const Progress& progress, bool continueControl, float heading);
    bool canDelegate() const { return _attendance == Attendance::Free; }
    bool needsFirstShot() const { return !canDelegate() && !result.manualShot; }
    void require(Attendance reason) { _attendance = reason; result.manualShot = false; }
    void recordShot() { if (!automatic) result.manualShot = true; }
    void coordinate(float delta, const Machine& machine, MonsterInstanceId target);
    void engage(float heading);
    bool takeOver(bool crisis);
    bool coordinates(const Progress& p) const { return automatic && p.machine.functional(Command); }
private:
    Attendance _attendance = Attendance::Free;
};
}
