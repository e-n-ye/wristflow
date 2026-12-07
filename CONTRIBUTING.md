# WristFlow 工作流

仓库：https://github.com/e-n-ye/wristflow ，公开。首次基线为 `27ee4d1`。

## 一次变更

1. 从最新 `main` 建立 `codex/<主题>` 聚焦变更分支，先定义一个能独立审查、验证和回退的变更及有限验收边界，按下节粒度推进；同一长期阶段可以包含多个PR。
2. 修改项目文件并验证受影响行为：源码变更运行相关主机测试及对应的 `WristFlow: Build ...` 任务；修改构建入口、SDK 锁或公共配置时验证完整基线。纯文档变更检查 UTF-8、链接和差异，不新增固件编译或上板实验。
3. 按 [文档同步工作流](docs/DOCUMENTATION-WORKFLOW.md) 检查本次行为、决策和验证证据的记录；短小更新由主代理直接完成。审阅代码与文档差异后，提交明确范围的文件并推送分支。不要提交 `.tools/`、日常 `artifacts/`、构建目录或凭据。
4. 创建面向 `main` 的 PR，按模板记录源码检查、编译证据、硬件验证及剩余风险。
5. 主代理审阅 PR 最终差异、最新 head 与验证证据；验证必须对应实际源码版本。CI 不随 PR 或 push 自动运行，无 Checks 是日常 PR 的正常状态。需要干净环境证据时，在 Actions 的 `Firmware` 工作流中选择分支手动运行 `Build baselines`，把对应提交和结果写入 PR，并在该次检查成功后合并；其他独立工作可继续。源码在验证后改变时，重新验证受影响行为。
6. 主代理在本次交付中执行 Rebase and merge，并用已审阅的 head 限定合并对象。PR 为草稿、验证失败或有真实阻断时先处理；无法处理则写明版本、原因及下一步。不能只创建 PR 就宣布完成，也不能为收尾忽略阻断。
7. 合并后从 GitHub 回读 `state=MERGED`、`mergeCommit` 和 `mergedAt`，再 fetch 并确认远端 `main` 包含合并提交及预期变更；随后按[本地主线同步](#local-main-sync)快进主工作目录的本地 `main`，核对它与 `origin/main` 相同且工作树干净。向用户报告 PR、合并提交、本地同步结果和剩余验收；同步受阻时单独交接原因，不把远端已合入写成本地已同步。Rebase 后提交号可能改变，核对实际差异，不能只看本地旧 head。PR 创建、合并和硬件通过是三个不同状态。
8. 按文档同步工作流保留交接记录，再从最新 `origin/main` 开下一项分支。存在未提交改动时保留原工作树并在隔离工作树继续。不直接向 `main` 推送日常修改，不强推。合并收尾时按[本地主线同步](#local-main-sync)删除已合入的本地主题分支；不删除用户工作树，也不删除未合入的分支。

首次基线初始化是上述分支流程的唯一初始例外。main 仍要求通过 PR，禁止强推和删除；不再要求自动 CI 状态，因为工作流只响应手动触发。个人项目不要求额外审批人数，但合并前仍须检查差异。

<a id="change-granularity"></a>
## 变更粒度与提交时机

**PR按一个能独立审查、验证和回退的变更划分，不以整个长期阶段结束为前提。** 开始时写清有限的成果、检查及验收边界；达到边界后及时完成审阅和交付，后来出现的新目标进入后续变更，不能不断追加完成条件。

同一变更的小修、讨论、照片、参数及证据一起提交，避免按单张照片、单个参数或聊天轮次拆分碎片PR。本地检查点只用于保存工作；既不能代替PR交付，也不要求每个检查点对应一个PR。

已验证的软件成果可以先交付，PR明确记录软件版本、验证证据及硬件待验范围。只有影响该变更正确性或集成安全的具体缺口才阻塞合入；例如实验入口缺少地址守卫属于阻断，尚未执行B探针硬件验收本身不阻塞一个默认停止、隔离充分的软件构建包。

分支持续积累新的独立职责，或明显增加审查负担时，必须重新判断交付边界并按实际依赖拆分或收敛。不能只以“阶段未完成”延期；具体阻断须写明版本、影响和最小下一步。未完成或其他任务的工作保持原样，按STATUS准确交接，不强推或丢弃。

完成后继续执行本页既有的PR审阅、Rebase合并、远端回读及本地主线同步流程。不设置每天一次PR、固定提交数或固定行数等机械指标。

2026-09-21 最初私有仓库分支保护请求返回 HTTP 403 套餐限制；用户随后明确选择公开，已切换并成功启用保护，未升级套餐。

## VS Code 日常入口

左下角分支名称可创建或切换分支；源代码管理视图查看差异、暂存、提交和推送。构建仍使用现有任务，`Ctrl+Shift+B` 仍为 Hello。PR 和 Actions 可在仓库网页查看，无需新增 VS Code 扩展。

新电脑使用 `git clone --recurse-submodules https://github.com/e-n-ye/wristflow.git`，安装 Git、PowerShell 7、uv 后执行 `scripts/Install-Sdk.ps1`。本机已有环境不重装。VS Code 当前任务的 PowerShell、Git、uv 路径是本机配置，迁移时按 `docs/VSCODE.md` 调整。

## 本机 GitHub CLI

2026-09-23 核验：Bash 的 `gh` 不在 PATH，但项目内 `.tools/github-cli-2.101.0/bin/gh.exe` 可用，`--version` 返回 2.101.0，`auth status` 确认认证有效。此前任务已使用该路径，后续却因 `gh: command not found` 转到浏览器；命令不在 PATH 不等于未安装。

从仓库根目录执行以下 Bash 命令，优先复用项目工具，再检查 PATH；两处均无可用工具才评估安装。变量仅作用于当前 shell，新 shell 需重新解析，不改全局 PATH。

```bash
gh_bin='./.tools/github-cli-2.101.0/bin/gh.exe'
if [ ! -x "$gh_bin" ]; then gh_bin="$(command -v gh)"; fi
if [ -z "$gh_bin" ]; then
    printf '%s\n' 'GitHub CLI not found in the recorded location or PATH' >&2
    exit 1
fi
"$gh_bin" --version
"$gh_bin" auth status
```

认证失败应处理登录，不重复安装。PR 使用 `"$gh_bin" pr create --base main --head <branch> --title '<title>' --body-file <UTF-8文件>`；正文通过文件传递，避免多层 shell 转义。创建后查询最新 head 与检查；需要云端证据时手动 dispatch，并确认成功结果对应实际源码后继续合并。不要输出或保存认证令牌。

### PR 收尾命令

下面的编号、head 和 merge SHA 由实际查询填写，不照搬历史值。查询最终状态和差异后再执行合并；`--match-head-commit` 防止审阅后 head 被更新却仍合入旧审阅结论。

```bash
"$gh_bin" pr view <编号> --json url,state,isDraft,headRefOid,baseRefName,mergeable,reviewDecision,statusCheckRollup
"$gh_bin" pr diff <编号>
"$gh_bin" pr merge <编号> --rebase --match-head-commit <已审阅head>
"$gh_bin" pr view <编号> --json url,state,mergedAt,mergeCommit,headRefOid
git fetch origin main
git merge-base --is-ancestor <回读的mergeSHA> origin/main
git show --stat <回读的mergeSHA>
```

回读不是 `MERGED`、祖先检查非零或变更不符时，交付仍未完成，定位后继续处理。远端核对通过后继续完成下节本地同步。若远端基线前进导致冲突，在主题分支 merge 最新 `origin/main`，解决冲突、审阅并补齐受影响验证后正常 push；不用 force-push。合并记录补入 PR 描述或最终交接，不为回填每个合并状态再创建一个文档 PR。

本节变更只做文档检查和 CLI 只读核验，不新增本机固件编译或硬件证据。下一次 PR 沿用解析后的路径，验证创建及最新提交检查查询；`.tools/` 二进制不提交，其他机器不假设拥有此版本目录。

<a id="local-main-sync"></a>
### 本地主线同步（PR 收尾必做）

远端合并不会自动移动本地 `main`。每次 PR 收尾都先用 `git worktree list --porcelain` 定位主工作目录，核对该目录的分支、HEAD、全部未提交改动及本地 `main` 独有提交。仅当目录干净、`main` 可快进，且该目录已检出 `main` 或本轮已合并且无未推送工作的主题分支时，才在该目录切回 `main` 并快进；不切换其他任务的分支或工作树。

完成远端回读和 fetch 后，以下命令中的路径替换为实际主工作目录；切换前须完成上述分支归属检查。任一步失败就停止同步并保留现场：

```bash
primary_worktree='/absolute/path/to/primary/worktree'
test -z "$(git -C "$primary_worktree" status --porcelain=v1)" || exit 1
git -C "$primary_worktree" merge-base --is-ancestor main origin/main || exit 1
git -C "$primary_worktree" switch main || exit 1
git -C "$primary_worktree" merge --ff-only origin/main || exit 1
test "$(git -C "$primary_worktree" rev-parse main)" = "$(git -C "$primary_worktree" rev-parse origin/main)" || exit 1
test -z "$(git -C "$primary_worktree" status --porcelain=v1)" || exit 1
git -C "$primary_worktree" status --short --branch
git -C "$primary_worktree" rev-parse HEAD
```

以本地 `main == origin/main`、检出分支为 `main` 且工作树干净作为成功证据；不是只执行 fetch 或看到“Already up to date”就算同步。若有未提交改动、本地独有提交、其他任务占用或快进失败，不自动 stash、丢弃、reset、强制移动分支或删除工作树。记录目录、分支、HEAD、远端 SHA、阻塞及下一步，明确“远端已集成，本地同步受阻”；后续有必要的独立工作从最新 `origin/main` 使用隔离工作树。同步结果或例外写入本轮 PR 描述或最终交接，不另开回填 PR。

**删除已合入的本地分支**（2026-12-02 用户决定）。GitHub 已开启合并后自动删除远端分支；本地分支在同步成功后由主代理删除。条件是：本地 `main` 已与 `origin/main` 相同，该分支没有在任何工作树中检出，且 `git cherry origin/main <分支>` 没有 `+` 开头的行，即全部提交都已进入 main。Rebase 合并会改写提交号，所以不能用 `git branch --merged` 判断。

```bash
branch='codex/<主题>'
git worktree list --porcelain | grep -q "branch refs/heads/$branch$" && exit 1
test -z "$(git cherry origin/main "$branch" | grep '^+')" || exit 1
git branch -D "$branch"
git fetch --prune origin
```

有 `+` 行时保留分支，并在交接中写明原因。只作参考、不再合入的分支，先打 `archive/<名称>` 附注标签并推送，再关闭 PR 和删除分支。

<a id="archive-tags"></a>
### 存档标签

2026-12-02 清理时，未合入但仍被文档引用的分支改为标签保存。删除分支后，用 `git checkout <标签>` 或 `git log <标签>` 查看原内容。

| 原分支 | 标签 | 内容 |
|---|---|---|
| `codex/b-r2-full-routing` | `archive/b-r2-scheme1-full-routing` | B-R2 方案一整板布线，PR #275 草稿已关闭 |
| `codex/b-r2-pin-assignment` | `archive/b-r2-scheme2-pin-assignment` | B-R2 方案二换脚与分区布局对照，PR #276 草稿已关闭 |
| `codex/b-r2-scheme3` | `archive/b-r2-scheme3` | B-R2 方案三逐网重布，PR #277 草稿已关闭 |
| `codex/wearable-integrated-layout` | `archive/wearable-integrated-layout` | 11/07 外壳布局研究与规划检查点（`12bdbb0`），从未推送 |
| `codex/ota-mapping-experiment` | `archive/ota-mapping-experiment` | 11/08–11/10 OTA 映射实验阶段分支（`264945d`），从未推送 |
| `codex/double-draw-buffer` | `archive/double-draw-buffer` | 渲染候选 1 双绘制块对照，未采用（`3784893`） |
| `codex/menu-round-fill-o2` | `archive/menu-round-fill-o2` | 渲染候选 4 单列菜单圆底 `-O2` 对照，PR #301 已关闭（`314f407`） |
| `codex/ui-prism-samples` | `archive/ui-prism-samples` | UI-2 棱镜时字试样与字体候选，已收尾（`dbd41f2`） |
| `codex/speaker-min-beep` | `archive/speaker-min-beep` | TD1511-C PR-A 原分支（PR #293），含短音降帧对照时的 `product_audio` 版本（`5e6a0b7`） |
| `codex/ppk2-second-window-record` | `archive/ppk2-second-window-record` | 12/06 PPK2 第二窗原始记录，main 由 `8b98e0c` 改写收录（`9b12527`） |

12/07 用户同意清理远程分支：上表后五个先存标签再删。`codex/dev-usb-uart-idle`、`codex/ui-design-tokens`、`codex/speaker-volume-preview` 的新增行 97–100% 已在 main（分别由 `c2d01e2`、`3bc3d74`、`5639fba` 等合入），直接删除。

`codex/lab-second-callers` 和 `codex/lab-snapshots` 的内容已分别通过 #155 和 `12b707e` 进入 main，直接删除，没有打标签。其余 156 个本地分支的提交都已进入 main（逐个用 `git cherry` 核对），也已删除。同日还丢弃了两个 10 月的 stash，内容是 `.vscode` 设置和早期上板文档的几行修改，均已过时。

两个 B-R2 工作树中被忽略的过程文件已移到主目录：`artifacts/b-r2-pin-assignment-worktree/` 和 `artifacts/b-r2-scheme3-worktree/`。其中方案三最终版的 KiCad 工程在 `artifacts/b-r2-scheme3-worktree/s3-night/nov29-vcc-east/`。这些文件只在本机，不在仓库中。

## 最小云端检查

`.github/workflows/build.yml` 只响应 `workflow_dispatch`，在 Windows Server 2022 runner 上递归取得固定 SDK，安装 uv 0.11.21，调用官方 SDK 安装包装器，再编译 Hello、BLE、Bringup、UI Demo、Product 五个目标及执行 PC UI 主机测试。

`Build baselines` 是按需的完整基线，不是 PR 的必需状态检查。它用于 SDK、工具链、公共构建入口变更和阶段验收；日常文档与 UI 迭代不因没有云端运行而阻塞。文档内容是否与实现同步仍需主代理审阅。

新 runner 每次安装需要网络；安装后的构建步骤沿用已安装 Python 的离线检查与环境导出，本机日常构建复用现有环境。暂不缓存整个 SDK 环境，避免依赖安装路径的状态文件跨机器复用。完整基线单次作业限时 45 分钟，证据 artifact 保留 14 天；固件本体不自动发布，记录包含固件哈希、配置及版本。

这只验证安装与编译链接，不执行烧录，也不证明显示、BLE、休眠或续航。本轮使用 GitHub 托管标准 runner，不启用付费或修改账单。

不搬迁旧 F411 容器、CMake、签名发布和模拟器。后续只有出现明确需要时再增加检查。

首次本地与云端验证、具体产物、已处理失败和下一项实验见 [工作流证据](docs/WORKFLOW-EVIDENCE.md)。
