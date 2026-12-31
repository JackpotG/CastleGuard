"use strict";
const fs=require("node:fs");
const path=require("node:path");
const Sound=require("./sound-design.cjs");
const bow=require("./divine-shot.cjs");

function effects(emit) {
  for (const variant of [0,1,2]) {
    const suffix=variant ? "-"+(variant+1) : "";
    emit("divine-shot"+suffix+".wav",bow(false,variant));
    emit("divine-salvo"+suffix+".wav",bow(true,variant));
  }
  emit("bow-release.wav",bow(false,0,true));
  emit("bow-ratchet.wav",bow(true,1,true));

  function render(name, seconds, build, room=.11) {
    let seed=118;
    for (const c of name) seed=Math.imul(seed,31)+c.charCodeAt(0);
    const s=new Sound(seconds,seed);
    build(s);
    s.room(room);
    emit(name+".wav",s.wav(Math.min(seconds*.25,.115)));
  }

  // 木键、翻页和短促的金属扣。交易结果用不同音程。
  const key=(s,f)=>{s.air(0,3200,1100,1900,.001,.012,.75); s.tone(0,f,.001,.018,.75);};
  render("touch",.082,s=>key(s,896));
  render("close",.115,s=>{key(s,545);s.air(.011,1700,380,720,.009,.024,.7)});
  render("leaf",.225,s=>{
    s.air(0,4600,1000,2400,.021,.043,.68);
    s.air(.04,900,3800,1100,.044,.027,.78);
    s.fragments(.012,.083,11,1900,.18);
  });
  render("denied",.19,s=>{key(s,435);s.tone(.061,329,.004,.03,.57)});
  render("equip",.31,s=>{key(s,730);s.shimmer(.043,1174,.45,.073)});
  render("coin",.205,s=>{s.shimmer(0,1568,.68,.042,.001);s.shimmer(.046,2349,.48,.041,.001)});
  render("aim",.245,s=>{s.air(0,500,3100,500,.036,.034,.75);s.shimmer(.013,880,.54,.052)});
  render("gate",.65,s=>{
    s.air(0,410,1450,870,.12,.128,.74);
    s.thump(.108,82,.75,.107);
    s.fragments(.107,.08,12,1150,.39);
  });

  function light(s,notes,step,life,level=1) {
    notes.forEach((f,i)=>{
      s.shimmer(.008+i*step,f,level*.48,life,.009);
      s.tone(.01+i*step,f/2,.042,life*1.1,level*.37);
    });
  }
  render("upgrade",.85,s=>{s.thump(0,150,.49,.036);light(s,[587,880,1175,1760],.067,.16)});
  render("reward",.91,s=>{light(s,[740,1109,1480],.088,.19);s.fragments(0,.21,21,2650,.19)});
  render("prayer",1.48,s=>{s.air(0,560,2400,720,.21,.35,.31);light(s,[440,659,880,1318],.126,.31,.7)},.22);
  render("welcome",1.62,s=>{s.air(0,1840,480,1400,.29,.33,.26);light(s,[294,440,587,659,880],.14,.31)},.26);
  render("mount",.52,s=>{
    for (const t of [0,.073,.19]) {
      s.fragments(t,.022,8,1930,.52);s.thump(t,171,.72,.034);s.tone(t,709,.001,.035,.28);
    }
    s.air(.015,660,2110,820,.116,.05,.39);
  });
  render("ascend",.92,s=>{
    s.air(0,480,3510,1270,.144,.143,.62);s.thump(.06,91,.62,.14);
    light(s,[440,880,1175,1760],.069,.175,.75);
  },.19);

  // 击中和击杀独立于发射。盾牌的阻截与碎裂有两种不同材质。
  render("impact",.154,s=>{
    s.thump(0,144,.95,.032);s.air(0,2960,680,1810,.001,.021,.99);s.fragments(.001,.019,7,1420,.45);
  });
  render("critical",.326,s=>{
    s.thump(0,101,1,.073);s.air(0,3100,620,1700,.001,.024,1);
    s.fragments(.003,.045,12,2240,.52);s.shimmer(.006,1760,.28,.073);
  });
  render("fall",.28,s=>{
    s.air(0,860,95,460,.008,.062,.89);s.fragments(0,.068,8,950,.48);s.thump(.009,92,.51,.061);
  });
  render("block",.18,s=>{
    s.thump(0,225,.64,.027);s.fragments(0,.021,8,1060,.82);s.tone(.002,517,.002,.033,.67);
  });
  render("seal",.245,s=>{s.air(0,3400,1900,1300,.001,.027,.65);s.shimmer(.002,1561,.44,.054);s.shimmer(.002,1270,.34,.051)});
  render("shatter",.49,s=>{
    s.air(0,2300,450,1800,.003,.053,.89);s.fragments(0,.159,37,3120,.54);s.thump(.003,130,.69,.074);
  });
  render("tower",.256,s=>{s.air(0,2510,900,620,.014,.048,.99);s.shimmer(.001,1318,.35,.047);s.tone(.001,490,.003,.043,.37,994,.026)});
  render("spark",.172,s=>{s.fragments(0,.053,14,2250,.63);s.air(0,2400,430,1130,.003,.032,.94)});
  render("embers",.39,s=>{s.air(0,3300,750,2550,.038,.084,.77);s.fragments(.026,.14,21,1310,.32)});
  render("wall",.37,s=>{s.thump(0,78,1,.089);s.air(0,1340,310,740,.002,.052,.94);s.fragments(.008,.089,17,905,.48)});
  render("claw",.17,s=>{s.air(0,2550,420,1240,.012,.029,.93);s.tone(.002,351,.012,.026,.42,536,.013)});
  render("bolt",.246,s=>{s.air(0,1050,3650,600,.039,.042,.73);s.air(.019,660,220,420,.012,.04,.6)});
  render("heal",.69,s=>{light(s,[523,698,1046],.066,.132);s.air(0,1470,2510,460,.094,.106,.47)});
  render("summon",.66,s=>{s.air(0,240,1280,460,.123,.109,.93);s.tone(.015,178,.057,.16,.52,-90,.12)});
  function blast(s,t,size) {
    s.thump(t,75/size,1,.161*size);
    s.air(t,1650,212,628,.003,.089*size,1.04);
    s.air(t,510,83,158,.014,.18*size,.81);
    s.fragments(t,.18*size,28,1460,.38);
  }
  render("blast",.72,s=>blast(s,0,.92));
  render("crown",.71,s=>{blast(s,0,.66);s.air(.006,380,2900,470,.09,.119,.94);s.tone(0,146,.017,.122,.66)});
  function brass(s,at,hz,life,amount) {
    for (let n=1;n<=9;++n)
      s.tone(at,hz*n,.036+.002*n,life/(1+.089*n),amount/Math.sqrt(n),-hz*.071*n,.044);
  }
  render("wave",.85,s=>{s.thump(0,104,.9,.113);brass(s,0,146.83,.24,.39);brass(s,.16,220,.21,.28)});
  render("boss",1.45,s=>{blast(s,0,1.32);brass(s,0,73.42,.52,.72);brass(s,.062,110,.53,.44)},.2);
  render("victory",2.1,s=>{
    [146.83,220,293.66,369.99].forEach((f,i)=>brass(s,i*.117,f,i===3?.66:.28,.41));
    s.thump(.343,73,.86,.31);light(s,[587,880,1175,1480],.119,.42,.89);
  },.23);
  render("defeat",1.98,s=>{
    s.thump(0,72,.91,.32);brass(s,0,146.83,.32,.54);brass(s,.28,130.81,.27,.36);
    brass(s,.59,73.42,.48,.48);s.air(.28,870,134,470,.3,.31,.35);
  },.2);

  // 施放、首段、后续段由战斗分别触发。后续段只使用短声部。
  render("cast",.37,s=>{s.air(0,420,3650,1050,.08,.074,.78);s.fragments(.014,.128,15,2690,.32)});
  for (const [tier,seconds] of [.52,.79,1.22].entries()) {
    const size=.63+tier*.33;
    render(["fireball","meteor","armageddon"][tier],seconds,s=>{
      blast(s,0,size);
      s.air(.009,760,2100,1280,.052,.16*size,.71);
      if(tier) s.fragments(.02,.27*size,58,3290,.31);
      if(tier===2) {brass(s,.024,110,.29,.39);s.shimmer(.051,880,.25,.23)}
    });
    render(["spike","nova","ice-age"][tier],seconds,s=>{
      s.thump(0,165/size,.91,.083*size);
      s.fragments(0,.19*size,45,3280,.68);
      s.air(.001,5700,1960,2450,.006,.093*size,.89);
      light(s,[1568,2349,1975,3136].slice(0,2+tier),.026,.16*size,.72);
      if(tier===2) {s.air(.06,380,2210,1210,.146,.244,.72);s.shimmer(.04,587,.44,.29)}
    });
    render(["strike","storm","ragnarok"][tier],seconds,s=>{
      s.air(0,6700,1340,4500,.001,.04,1.02);
      for(const t of [0,.037,.083])s.fragments(t,.02,12,2070,.49);
      blast(s,.023,size);
      if(tier) s.air(.086,250,135,120,.05,.172*size,1.1);
      if(tier===2) {s.shimmer(.017,1175,.39,.23);brass(s,.043,73.42,.36,.63)}
    });
  }
  render("slow",1.06,s=>{s.air(0,2200,140,640,.063,.185,.74);light(s,[1760,1175,880,440],.096,.185,.79)},.22);
  render("pierce",.61,s=>{s.thump(0,93,.92,.099);s.air(0,5820,490,1710,.012,.092,1);light(s,[1175,1760,2349],.017,.119,.72)});
  render("shield",1.12,s=>{s.thump(0,110,.62,.13);light(s,[294,587,880,1175],.049,.24);s.air(.01,310,2060,950,.14,.21,.45)},.2);
  render("mark",.63,s=>{key(s,1054);s.shimmer(.013,880,.47,.103);s.shimmer(.058,1760,.46,.134)});
  render("volley",.95,s=>{blast(s,0,1);s.air(0,5800,970,2880,.019,.11,.96);light(s,[1175,1760,2349],.044,.19,1.01)});

  // 结算页评级星落位：低沉的一击托住亮铃，三颗星音高依次升高（A5、C#6、E6），第三颗多一层余晖。
  const landing=(s,f,tail)=>{
    s.thump(0,118,.58,.05);
    light(s,[f,f*1.5],.04,.2,.92);
    s.fragments(.008,.09,14,2800,.3);
    if (tail) light(s,tail,.058,.3,.68);
  };
  render("star-1",.62,s=>landing(s,880));
  render("star-2",.7,s=>landing(s,1109));
  render("star-3",.98,s=>landing(s,1319,[1976,2637]),.16);
}
module.exports=effects;

if (require.main===module) {
  const files=new Map();
  effects((name,bytes)=>files.set("audio/"+name,bytes));
  require("./publish.cjs")(files,"game-sounds","node tools/kingdom-art/game-sounds.cjs");
}
