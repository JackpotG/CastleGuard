<!-- 由 tools/sync_rules.py 从 AGENTS.md 生成，请改 AGENTS.md。sha256=2fc5f56e764e34f4f445723a38ed337a5a0705e72ad1d8f34eb87272aa645929 -->

# Global Code Work

- For every CastleGuard task, use the installed `castleguard-project-management` skill. The repository source at `tools/codex-skills/castleguard-project-management/SKILL.md` is authoritative if the local installation is absent or out of date.
- Read `docs/00-项目状态与任务索引.md` first. It is the only authority for the current task and task ordering; `docs/03-第一阶段-Cocos开发清单.md` holds the matching detailed checklist.
- 新增或修改玩法、成长、经济、关卡、内容与发布开关时，主动核对策划配置工作台。可调数据须在同一任务内完成配表、入口、编辑、保存校验、游戏读取执行、旧数据兼容和测试。养成树进入「技能树配置」，节点布局、连线含义与分支切换对照游戏实机核验。灰度只进「发布配置」并独立保存。新增技能树、分支、字段或配表时，同时更新工作台和同步检查。运行 `python3 tools/config-editor/check_workbench.py --require-node` 及项目状态检查，记录覆盖证据。仅属玩家存档、战报或固定行为的内容说明归属，不提供无效开关。
- 设计、实现或审查闯关模式的画面、文案、声音和操作反馈前，先读[闯关模式开发基准](../docs/27-闯关模式开发基准.md)，选同类实拍和组件作对照。新界面优先用物件、图标、数值和简短的动作名称。普通弹窗不得靠整页说明或成排纯文字按钮传达信息。动效要看清起因、受力和结果，不能阻挡操作或虚报状态。
- 全项目所有后续游戏动画，包括新增、修改、复用和跨引擎移植，设计、实现、审查前必读[全项目动画开发规范](../docs/28-全项目动画开发规范.md)。覆盖全部玩法、角色、场景、特效、界面、教学、转场、剧情及尚未列出的类型。先明确表现目的、同类参照、时间依据、结束与中断状态，再按该规范验收。圣弓只是一项武器案例。
- 生成或新增美术、声音、动画素材时，遵守下面的[强制条款](#生成素材统一入口generated强制)，位置见[素材路径表](../docs/configuration/个人素材库.md#新素材放在哪里)。交付时列出素材路径，确认素材馆能看到且没有新提醒，并补上中文名。数量由程序统计，代码和页面不写固定数字。
- 交付时按相应基准核对。界面给出同尺寸画面对照，动效给出原速片段或关键帧和中断结果，文案说明说话人和出现时机。写清有意差异、依据和未验证项。改变基准须有明确的设计决定，并同步更新文档与参照，不能把一次临时实现当成新惯例。
- Give each class and method one coherent reason to change. Move related state and behavior together behind an intentional API.
- 已经确认的 UI 组件必须保留为可独立创建、布局和显示的代码组件；调整主城摆放或合并入口时，只移除场景实例，不删除旧样式。建筑组件入口见 `Source/UI/CityBuildingView`（游戏工程内），复用说明见 `docs/11-代码职责划分.md`。
- For a comprehensive structural refactor, inventory responsibilities, complete the named boundaries, verify them, and explicitly report anything unfinished.

- 项目规则只改本文件。`CLAUDE.md`、`GEMINI.md`、`.cursor/rules/castleguard.mdc` 和 `.github/copilot-instructions.md` 由 `python3 tools/sync_rules.py` 生成，不要手改。提交时钩子会自动更新它们。

# 生成素材统一入口：generated/（强制）

适用于本仓库所有工具和 AI 生成的图片、图集、声音、动画、视频及其源文件，废稿和落选方案同样适用。

1. 生成的素材只能放进 `generated/`，禁止散落在 `assets/`、`docs/`、`archive/` 或临时目录。
2. 新类型在 `generated/` 下建子目录，不建在仓库根目录。
3. 文件名带日期与来源，例如 `2026-12-30_unit-knight_concept.png`。多版用 `_v2` 递增，不覆盖旧版。
4. 提示词、模型和参数写在同目录的 `.md` 里，不能只留图。
5. 定稿后复制进 `assets/` 使用，不移动、不删除原件。本仓库的 `assets/` 对应 `code/axmol/CastleGuard/Content/`，用 `python3 tools/asset-library/publish.py` 登记原件并复制，不直接改 `Content/` 里的素材。
6. `generated/` 只增不删，`generated/temp/` 同样受保护。

改动素材后运行 `python3 tools/asset-library/publish.py --check`。提交钩子会拦下违反条款的改动。目录分工见 [generated/README.md](../generated/README.md)。

# CastleGuard —— 项目指令（迁移自 Kimi Chat 项目）

本项目是以复刻优化《Defender II》为主线的游戏开发学习项目，按 Axmol（微信小游戏）→ Unity → UE 三引擎串行推进。请始终以 `docs/00` 的当前任务和 `docs/03` 中带稳定 ID 的首个未勾选任务为准；回答侧重"教会我"而非替我做完，代码要解释关键概念。

## 知识点归档（铁律）

Stark 的概念性提问（"X 是什么意思""为什么要这样"等）说明他需要学习这个点：
解答后必须把问答整理进 `docs/05-知识点手册.md`（问题 → 一句话答案 → 详解要点 →
关联代码/文档 → 日期 → 延伸可学），按主题分类归档，并在提交代码时一并提交。

## 项目资料位置（均以本仓库根目录为基准）

- `docs/00-项目状态与任务索引.md`：当前状态、唯一任务指针、规范化任务队列与完成规则
- `README.md`：项目总览、三条铁律、当前状态摘要
- `docs/01-项目上下文.md`：原作分析、优化方向、MVP 范围、合规红线、技术路线备忘
- `docs/02-学习路线图.md`：三引擎阶段规划、渲染学习路径、里程碑
- `docs/03-第一阶段-Cocos开发清单.md`：第一站历史完成记录与带稳定 ID 的当前执行清单
- `docs/04-环境搭建与工具链.md`：M0 搭建记录（工具链讲解、常用命令速查、排雷档案）
- `docs/05-知识点手册.md`：概念问答知识库（Stark 的提问 = 学习点，解答后必须归档，见下方铁律）
- `docs/configuration/项目启动指南.md`：配置文档，覆盖空白环境安装、构建、运行、验证和 skill 同步
- `generated/`：全部素材原件，包括游戏素材的各个版本、实拍、定稿、废稿和草稿
- `engine/axmol/`：Axmol v2.11.5 引擎源码与自包含工具链（**不入库**，按启动指南准备。macOS 纯 CLT 构建需按 `docs/04` 打本地补丁）
- `code/axmol/CastleGuard/`：当前游戏工程（C++ 竖屏，包名 dev.stark.castleguard）
- `code/cocos/01-hello-world/`：旧 Cocos Creator 路线残留，仅留档勿用
- `tools/wechat/`：微信转换工具 wx-transformer v1.0.35 与能力 SDK v1.0.3（二进制不入库）

## 环境要点

- 技术路线（2026-11-13 定稿）：**Axmol（Cocos2d-x C++ 裸引擎）+ WASM → 微信小游戏**，不用 Cocos Creator。如文档与旧表述冲突，以文档为准。
- macOS 桌面端用 CLT + Ninja；Windows 桌面端用 VS2022/MSVC + Ninja。WASM 端统一用 emsdk **3.1.73**（3.1.51/3.1.53 缺 `AL/alext.h`，不可用）。
- 微信小游戏产物由 wx-transformer 生成，导入开发者工具时须从**「小游戏」标签页**导入；运行依赖官方 WXGameKit 插件（wxe5a48f1ed5f544b7），**测试号无法授权插件，必须用正式小游戏 AppID**（当前 wx4aa6e6f072d866eb）；产物内 `wx-game-kit/config.json` 的 appID、project.config.json 的 appid、源转换配置的 appID 三处必须一致。
- wx-transformer v1.0.35 对 Cocos2dx 适配不全，产物需打补丁（rawData 时序、matchMedia、createWindow 分辨率、appID 对齐等）：每次重跑转换器后执行 `python3 tools/wechat/apply-wx-patches.py`（幂等，`--check` 可校验），锚点失效时对照 docs/04 排雷 13/16/17 人工复核。
- macOS 微信开发者工具 Stable 2.02.2609250 arm64 包的自检绕行方案见 docs/04；Windows 使用已安装的微信开发者工具，首次转换后仍须按同一清单核对插件、AppID 与产物补丁。
