---
name: castleguard-project-management
description: Manage CastleGuard task order, scope, and verification evidence. Use at the start of EVERY task in the CastleGuard repository - progress and commit reviews, documentation, environment setup, implementation, art, audio and animation asset generation, milestone closeout - and before reading docs/00. First syncs all same-named skill copies so rules changed in another development environment are not missed.
---

<!-- derived-from: tools/codex-skills/castleguard-project-management/SKILL.md sha256=c3759c730b14506070559cadfa4b133cbaf41de2ed18e50d6093a906ec182c6c -->

# CastleGuard 项目管理（Claude Code 版）

本文件派生自仓库内 Codex 版 `tools/codex-skills/castleguard-project-management/SKILL.md`。除本标题、本段说明和“校验和推进”里的状态检查命令外，其余内容与 Codex 版相同，“开工前同步”一节两边保持同一段文字。上面的 `derived-from` 记录的是最近一次对齐时 Codex 源的哈希，由 `tools/sync_skills.py` 维护，不要手改。

## 开工前：同步所有同名 skill（先于一切）

同一个 skill 在多处各有一份：仓库的 Codex 源（`tools/codex-skills/`）、Claude Code 版（`.claude/skills/`）、本机的 `~/.codex/skills/`、可能存在的 `~/.claude/skills/`，以及其他 git 工作树。其他开发环境改了其中一份并推送后，本机不拉取、不刷新，就会按旧规则做事。因此：

1. 每个会话的第一步，在读 `docs/00` 之前，从仓库根目录运行 `python3 tools/sync_skills.py`（Windows 用 `python`）。它先 `git fetch`，再比对所有同名副本，并检查 Claude 版是否落后于 Codex 源。长会话中途如果执行过 `git pull`、切换分支或有人说过 skill 改了，再运行一次。
2. 按输出处理，退出码非 0 时不得带着可能过期的规则继续实现：
   - `BEHIND`：远端有未拉取的 skill 改动。先 `git status`；工作树无冲突才执行 `git pull --ff-only`，然后重读 skill 再继续。有本地改动或不能快进时停下，问 Stark。
   - `DRIFT`：Codex 源在上次对齐后变了。读它的新规则（`git diff` 或直接读文件），把变化合并进 Claude 版，保留其独有的标题与说明，再运行 `python3 tools/sync_skills.py --stamp` 记录新哈希。
   - `OUTDATED` 中标 `STALE` 或 `MISSING` 的已安装副本：运行 `python3 tools/sync_skills.py --apply`。脚本只覆盖能证明是历史旧版的副本。
   - 标 `DIVERGED` 的副本含有仓库历史里没有的改动，可能是别处尚未提交的编辑。不要覆盖，把比对命令的结果交给 Stark 决定。
   - 其他工作树的副本只报告，不由脚本改写。
3. `git fetch` 失败（离线）时告诉 Stark 规则可能不是最新，用 `--no-fetch` 继续本地比对，等联网后补跑。
4. 自己修改任一同名 skill 文件时，在同一次改动里更新所有副本：先改 Codex 源，再同步 Claude 版，运行 `--stamp`，需要时运行 `--apply` 刷新本机已安装的副本，最后重跑脚本直到 `RESULT: 所有同名 skill 副本一致`。改动提交和推送前，其他环境都看不到它，收尾时提醒 Stark 提交推送，提交仍须 Stark 明确授权。
5. 修改同步脚本 `tools/sync_skills.py` 本身也走同一流程。

## 从当前请求出发

从仓库根目录读 `AGENTS.md` 和 `docs/00-项目状态与任务索引.md`。任务和范围按用户最新明确决定、`docs/00`、`docs/03` 的同编号条目、对应设计、README 摘要依次取准。发布顺序按项目约定串行推进。

- 查看进度或提交范围时，核对文档、暂存区、未暂存改动和未跟踪文件。Git 状态和测试结果各自取证。提交、暂存和推送依据用户的明确授权。
- 整理文档或搭环境时，按本次请求验收。启动流程见 `docs/configuration/项目启动指南.md`，工具链背景、排雷和实测记录见 `docs/04`。
- 实现主线时，从唯一的 `NOW` 找到 `docs/03` 同编号条目及其设计。开工前说明编号、验收条件和受影响的依赖。涉及 `MainScene` 或 `GameData` 的职责调整时，查阅 `docs/11`。
- Stark 的概念性问题按 `AGENTS.md` 的格式归档到 `docs/05`。

## 主动同步策划配置工作台

- 新增或修改玩法、成长、经济、关卡、内容或发布开关时，先核对哪些参数会由策划调整。新功能、原型、独立维护和后续补改都要核对，无需等 Stark 另行提醒。记录可调参数、固定机制、玩家存档与只读结果的归属。
- 当次完成源表、游戏解析执行、工作台入口与控件、草稿与保存校验、旧数据兼容及测试。养成树进入「技能树配置」，与游戏共用节点布局和关系定义，按同尺寸画面对照位置、连线含义和分支切换。灰度和版本分组进入「发布配置」并独立保存。多个入口编辑同一数据时共用草稿。自动机数值沿用游戏侧声明生成表单。
- 状态检查同时检查配表登记和钟楼字段，安装 Node 后还会检查表单覆盖。涉及工具时在临时副本改值、保存、重载并验证游戏消费。未验证项要明确列出。不得只凭已有接口或局部测试通过断言同步完成。

## 素材生成与入库

生成或新增图片、图集、声音、动画、视频、画稿时执行，废稿和落选方案同样适用。`AGENTS.md` 的「生成素材统一入口：generated/（强制）」是硬性规则。完整路径表和登记方法见 `docs/configuration/个人素材库.md`。

1. 所有素材原件只放 `generated/`，生成前按用途确定子目录。

   | 用途 | 路径（从仓库根目录算起） |
   | --- | --- |
   | 游戏使用的图页、图集、声音 | `generated/game/` 下的 `kingdom/`、`atlas/`、`audio/`，由 `publish.py` 写入 |
   | 未进游戏的定稿及源文件 | `generated/定稿/<主题>/` |
   | 废稿、落选方案、试音 | `generated/废稿/<主题>/` |
   | 尚未决定 | `generated/待定/<主题>/` |
   | 实拍、分镜、对照和试听 | `generated/references/<主题>/` |
   | 中间稿、草稿 | `generated/temp/<主题>/` |
   | 其他新类型 | `generated/<类型>/` |

   画稿代码和合成脚本属于源码，放 `tools/kingdom-art/`。
2. 文件名用 `日期_来源_名称`，例如 `2026-12-30_unit-knight_concept.png`。新版加 `_v2` 另存，不覆盖、不移动、不删除已提交的原件。
3. 提示词、模型和参数写进同目录的 `.md`，写明对应的文件名。
4. 游戏素材用 `python3 tools/asset-library/publish.py <文件或目录> --family <kingdom|atlas|audio> --source <来源> --how "<提示词、模型和参数>"` 发布。它保存新原件，更新 `generated/game/current.json`，再复制进 `code/axmol/CastleGuard/Content/`。`export.cjs`、`game-sounds.cjs` 和 `score.py` 已自动调用。不要直接改 `Content/` 里的图页、图集和声音。
5. 只能输出到临时目录的工具，当次把成品和废稿存进上表路径。没有用到的素材不进 `Content/`，以免打进安装包。
6. 在 `tools/asset-library/` 的 `art.json`、`audio.json`、`motion.json` 或 `themes.json` 补中文名和用途。数量由程序统计，不写固定数字。换用引擎时，同一任务内更新 `publish.py` 的发布目录、测试和路径表。
7. 交付前运行 `python3 tools/asset-library/publish.py --check`，打开素材馆确认能搜到且没有新提醒，并列出素材路径。

## 文档归类

按文档的主要用途选位置。项目背景、决策、设计、进度和里程碑验收进入 `docs/` 下的编号序列。安装依赖、换机、启动、构建、打包和工具配置的操作说明进入 `docs/configuration/`，标题和文件名使用无编号的主题名。项目记录可以保留必要的验收证据，并链接到可复用的配置步骤。移动文档时同步更新 README、AGENTS、skill 和受影响的交叉链接。

## 校验和推进

从仓库根目录运行 `python3 tools/codex-skills/castleguard-project-management/scripts/check_project_state.py`（Windows 用 `python`）。检查器校验唯一当前任务和详细清单的顺序，Claude 版不另存一份副本，直接用这个脚本。

按任务验收条件记录日期、命令、实际结果和待验证项。配表功能的证据应覆盖编辑器、游戏解析与执行、校验测试和旧数据兼容。已经有配表数量或设计稿的项目，仍按对应验收条件记进度。

完成当前任务时，在 `docs/00` 记录证据并推进唯一的 `NOW`，同步 `docs/03` 勾选项和 README 的当前任务摘要，再跑状态校验。单独的审查、维护或环境请求继续沿用原任务指针，除非用户明确改顺序或该任务已经达到验收条件。
