#include "Campaign/ChallengeTracker.h"

void ChallengeTracker::begin(const ChallengeSpec& challenge)
{
    _spec = challenge;
    _spells = 0;
    _commanderAtWall = false;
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
    case ChallengeKind::CommandFirst: return _commanderAtWall;
    default: return false;
    }
}
