#pragma once

namespace sound
{
// 音量、同类最小间隔、压低配乐的时长。频繁事件不占用重要提示的声音位置。
struct Cue
{
    const char* path;
    float gain;
    float gap = .065f;
    float duck = 0;
};

inline constexpr Cue
    touch{"audio/touch.wav", .18f}, close{"audio/close.wav", .19f}, page{"audio/leaf.wav", .23f},
    denied{"audio/denied.wav", .22f, .16f}, equip{"audio/equip.wav", .23f},
    upgrade{"audio/upgrade.wav", .31f}, reward{"audio/reward.wav", .33f},
    coin{"audio/coin.wav", .095f, .24f}, gate{"audio/gate.wav", .33f},
    prayer{"audio/prayer.wav", .31f}, welcome{"audio/welcome.wav", .29f},
    bell{"audio/oath-bell.wav", .46f, .95f, .58f}, alarm{"audio/oath-bell.wav", .74f, 1.f, 1.f},
    mount{"audio/mount.wav", .34f}, ascend{"audio/ascend.wav", .39f},
    aim{"audio/aim.wav", .21f}, impact{"audio/impact.wav", .35f, .092f},
    critical{"audio/critical.wav", .44f, .136f}, fall{"audio/fall.wav", .25f, .19f}, block{"audio/block.wav", .39f, .12f},
    seal{"audio/seal.wav", .34f, .15f}, shatter{"audio/shatter.wav", .49f, .15f},
    tower{"audio/tower.wav", .25f, .13f}, spark{"audio/spark.wav", .24f, .13f},
    embers{"audio/embers.wav", .16f, .64f}, wall{"audio/wall.wav", .38f, .17f},
    claw{"audio/claw.wav", .21f, .19f}, bolt{"audio/bolt.wav", .22f, .2f},
    heal{"audio/heal.wav", .24f, .34f}, summon{"audio/summon.wav", .3f, .32f},
    blast{"audio/blast.wav", .42f, .24f}, crown{"audio/crown.wav", .45f, .26f},
    wave{"audio/wave.wav", .29f, .9f}, boss{"audio/boss.wav", .49f, .9f, .53f},
    victory{"audio/victory.wav", .49f, 1.f, 1.5f}, defeat{"audio/defeat.wav", .47f, 1.f, 1.5f},
    cast{"audio/cast.wav", .31f}, fireball{"audio/fireball.wav", .46f},
    spike{"audio/spike.wav", .4f}, strike{"audio/strike.wav", .45f},
    meteor{"audio/meteor.wav", .48f}, nova{"audio/nova.wav", .47f}, storm{"audio/storm.wav", .48f},
    armageddon{"audio/armageddon.wav", .55f, .15f, .53f},
    iceAge{"audio/ice-age.wav", .51f, .15f, .62f}, ragnarok{"audio/ragnarok.wav", .56f, .15f, .53f},
    slow{"audio/slow.wav", .44f, .14f, .41f}, pierce{"audio/pierce.wav", .5f},
    shield{"audio/shield.wav", .45f, .14f, .42f}, mark{"audio/mark.wav", .41f},
    volley{"audio/volley.wav", .51f, .14f, .48f},
    // 结算页评级星落位，三颗星音高依次升高。
    star1{"audio/star-1.wav", .4f, .1f}, star2{"audio/star-2.wav", .42f, .1f}, star3{"audio/star-3.wav", .46f, .1f};

// 第 index 颗星（0 起）的落位提示音。
constexpr Cue star(int index)
{
    return index <= 0 ? star1 : index == 1 ? star2 : star3;
}

constexpr Cue guard(bool broken, bool wooden)
{
    return broken ? shatter : wooden ? block : seal;
}

// 场景接收已确认的界面动作，组件不保存播放句柄。
void interfaceCue(Cue cue);
}
