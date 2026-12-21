"""Default encounter cadence for the campaign and future offline generation."""


def encounter_kind(stage):
    if stage < 1:
        raise ValueError("Stage must be positive")
    boss_interval = 25 if stage <= 100 else 10
    if stage % boss_interval == 0:
        return "boss"
    if stage % 5 == 0:
        return "resource_horde"
    return "normal"
