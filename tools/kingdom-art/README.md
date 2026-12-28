# 王城与圣弓分层原稿

`artwork.cjs` 以宽 720 的设计坐标绘制城防、王城、手记和战场。坐标从左上角向下递增。地面、住宅、城门、钟楼、圣弓、机架、光翼和光效可以分别出图。文字、资源、玩家指令和动画时序由游戏控制。怪物立绘和动作部件由游戏内 `Battle/MonsterArt.cpp`、`Battle/MonsterActionArt.cpp` 出图，魔封的光流和浮动咒印随本目录的图层生成。

## 复现与核对

使用 Node.js 和 `package.json` 指定的依赖。首次在本目录运行 `npm install`，随后按需执行下列命令。

| 命令 | 用途 |
|---|---|
| `npm run check` | 在内存中重绘并与现有 PNG、图层索引、王城布局和三份射击音频逐字节比较，不写入游戏目录 |
| `npm run build` | 生成 `code/axmol/CastleGuard/Content/kingdom` 下的 15 个图页、`layers.json`、`district.json` 和 `Content/audio` 下的三份射击音频 |

`court-art.cjs` 复用王城画笔，绘制书阁、关卡匾、金色光球、指引与弹窗。图页 `court.png` 与 `light.png` 将大小悬殊的图层穿插排列。`guide-hand.cjs` 绘制教学手套，指尖与游戏点击点重合。15 个图页共 301 层。

## 只改圣弓

交互分镜和游戏图集共用 `oath-paint.js` 中的画笔。`bow-art.cjs` 分开导出弓臂、弦、箭镞、杆、尾羽、金印、风痕和操弓者字样。游戏用 `UI/BowMotion` 计算运动，分镜页中的慢放和跟拍不参与游戏运行。

在本目录运行 `node prepare-bow.cjs`。它核对原稿、字体和已生成的图层，必要时执行 `node export.cjs --bow`，只写圣弓图页、图层索引和 `bow-build.json`。运行 `node export.cjs --bow --check` 可逐字节复核。Windows 的 F5 自动执行增量出图。更新画稿时一并保留这些产物。

- `gate-foot.cjs` 绘制城内墙脚、门槛、车道、灌木和投影。原点在城墙内沿，向上压住立面，向下接王城道路。活动闸门和车队画在其上。
- `shot-art.cjs` 复用圣弓原画，拆分三对光羽、三帧空弦回振，绘制弦光、离弦光弧、箭尾和命中碎光。整翼 `wings` 原稿与九张拉弦帧均保留。城内墙脚与射击演出合用新增的 `light.png`。
- `divine-shot.cjs` 用单次拨弦和逐次衰减的弦振动生成 `divine-shot.wav` 与 `divine-salvo.wav`。单发 165 毫秒，连射 95 毫秒。两份共用起音，均为 32000 Hz 单声道 16 位 PCM。在本目录运行 `node --test test-divine-shot.cjs` 检查游戏资源、格式、起音和尾音衰减。保留 `shot-sound.cjs` 及其生成的早期弦响 `bow-release.wav`，供单独调用。
- `city-architecture.cjs` 画屋顶、进深、背光面和窗灯，`city-grove.cjs` 画树干、树冠与灌木。`district-art.cjs` 沿用中轴、河渠与广场，生成 `town-ground`、`district`、`town-vigil` 和布局。老版 `town`、`night` 与独立建筑仍可创建。
- `district.json` 的 `pieces` 按脚底纵坐标从小到大排列。每项为 `[图层名, 脚底横坐标, 脚底纵坐标, 比例]`。夜景用相同顺序遮住后排窗光，`windows` 记录每户祈愿光点的位置。移动建筑或调整街巷时改 `city-streets.cjs`，移树、路灯和围栏时改 `district-art.cjs`，再一起导出。
- `city-streets.cjs` 的 `courts` 定义 8 片共用院地，院内的 `homes` 逐户保存坐标、比例、商铺标记和侧墙方向。20 户民居与商铺共享街巷。巷道在 `lanes` 中单独绘制，河埠街前场直接接入横街。侧墙填 `-1` 或 `1`，正门不随屋顶偏转。窗灯、天窗和祈愿点共用房屋朝向。
- `check-streets.cjs` 在出图和核对时检查路面。每院至少两户，门阶要落在所属院地内。脚本比较建筑、树木、树篱、路灯与围栏的落脚点和路缘，再从城门沿街巷与院地搜索每户门前的短阶。如果出现 `[OathTower][Art]` 报错，按所列位置检查街道轮廓或门前接道。

撤下场景图标时保留画稿和索引。书本、太阳、月亮仍分别可由 `diary`、`sun`、`moon` 创建。导出前会比较已有索引，发现缺失图层时在写出图页前报出名称。

重绘使用固定种子。改稿后请一起保留原稿、图页和索引。变更分组或移除图层时另查旧图页是否仍有引用，导出器不会主动删除文件。跨平台的字体光栅化和图像编码依赖可能导致字节差异，先确认依赖版本并查看实际出图。

## 对齐原则

- 单个图层保存为 `[图页, 左, 上, 宽, 高, 原点X, 原点Y, 密度]`。坐标和尺寸按图页像素记录。透明边缘在排版时被裁掉，原点可以落在裁剪矩形之外。
- `Source/UI/KingdomArt.cpp` 还原锚点和缩放。替换色调、装饰或轮廓时保留对应的原点。切勿按裁剪后的图片中心重新定位。
- 城墙上沿和弓心见 `Source/Scene/KingdomLayout.h`。弓身与光翼同向，舱门和底座固定。攻击起点见 `Source/Battle/BowPose.h` 和 `Source/Battle/ArrowAim.h`，改动后需复测满弦、侧射、接管和贴墙敌人。
- 旧版 `physicalBow` 保留为独立组件。新圣弓的弓梢、箭尾和拉距由 `UI/BowMotion` 与分镜对照。神明形态的三层光羽共用同侧弓臂的转轴，羽根取弓心局部坐标 (17.3, −10)，左右镜像。瞄准角度和状态字的显隐不改变羽长。箭镞风痕从箭尖定位，尾羽风痕和羽光从弦槽定位。两处风痕共用帧序列，按 `WindPose` 错开。命中碎光沿本帧箭的实际飞行方向旋转。
- 城墙边界与操作区测试见 `Tests/UI/KingdomLayoutTest.cpp`，实机对照见[守誓钟楼的实现记录](../../docs/24-守誓钟楼与神迹系统讨论稿.md#11-城门关牌与钟楼传令2026-12-25)。
