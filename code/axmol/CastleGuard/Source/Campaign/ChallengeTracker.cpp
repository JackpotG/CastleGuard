#include "Campaign/ChallengeTracker.h"

#include <algorithm>

void ChallengeTracker::begin(const ChallengeSpec& challenge)
{
    _spec = challenge;
    _spells = 0;
    _elapsed = 0.0f;
    _commanderAtWall = false;
}

void ChallengeTracker::advance(float seconds)
{
    _elapsed += std::max(0.0f, seconds);
}

void ChallengeTracker::recordSpell()
{
    ++_spells;
}

void ChallengeTracker::recordCommanderAtWall()
{
    _commanderAtWall = true;
}

bool ChallengeTracker::failed() const
{
    switch (_spec.kind)
    {
    case ChallengeKind::SpellLimit: return _spells > _spec.target;
    case ChallengeKind::TimeLimit: return _elapsed > static_cast<float>(_spec.target);
    case ChallengeKind::CommandFirst: return _commanderAtWall;
    default: return false;
    }
}
