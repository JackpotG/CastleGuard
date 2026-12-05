---
name: castleguard-project-management
description: Manage CastleGuard task order, scope, and verification evidence. Use for CastleGuard progress and commit reviews, documentation, environment setup, implementation, and milestone closeout.
---

# CastleGuard Project Management

## 从当前请求出发

从仓库根目录读 `AGENTS.md` 和 `docs/00-项目状态与任务索引.md`。任务和范围按用户最新明确决定、`docs/00`、`docs/03` 的同编号条目、对应设计、README 摘要依次取准。发布顺序按项目约定串行推进。

- 查看进度或提交范围时，核对文档、暂存区、未暂存改动和未跟踪文件。Git 状态和测试结果各自取证。提交、暂存和推送依据用户的明确授权。
- 整理文档或搭环境时，按本次请求验收。启动流程见 `docs/configuration/项目启动指南.md`，工具链背景、排雷和实测记录见 `docs/04`。
- 实现主线时，从唯一的 `NOW` 找到 `docs/03` 同编号条目及其设计。开工前说明编号、验收条件和受影响的依赖。涉及 `MainScene` 或 `GameData` 的职责调整时，查阅 `docs/11`。
- Stark 的概念性问题按 `AGENTS.md` 的格式归档到 `docs/05`。

## 文档归类

按文档的主要用途选位置。项目背景、决策、设计、进度和里程碑验收进入 `docs/` 下的编号序列。安装依赖、换机、启动、构建、打包和工具配置的操作说明进入 `docs/configuration/`，标题和文件名使用无编号的主题名。项目记录可以保留必要的验收证据，并链接到可复用的配置步骤。移动文档时同步更新 README、AGENTS、skill 和受影响的交叉链接。

## 校验和推进

从仓库根目录运行 `python tools/codex-skills/castleguard-project-management/scripts/check_project_state.py`，macOS 可用 `python3`。检查器校验唯一当前任务和详细清单的顺序。在空白机器上先按启动指南安装 Python，随后再运行检查。

按任务验收条件记录日期、命令、实际结果和待验证项。配表功能的证据应覆盖编辑器、游戏解析与执行、校验测试和旧数据兼容。已经有配表数量或设计稿的项目，仍按对应验收条件记进度。

完成当前任务时，在 `docs/00` 记录证据并推进唯一的 `NOW`，同步 `docs/03` 勾选项和 README 的当前任务摘要，再跑状态校验。单独的审查、维护或环境请求继续沿用原任务指针，除非用户明确改顺序或该任务已经达到验收条件。
