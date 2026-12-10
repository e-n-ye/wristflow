# WristFlow UI 设计规范

2026-12-03。改版采用 WristFlow 自有的克制风格。纯黑底、系统交互使用蓝色、中性灰文字，应用图标保留各自的识别色。范围与历史决定的覆盖关系见 [BASELINE](BASELINE.md#ui-redesign-20261203)，执行顺序见 [STATUS](STATUS.md#current)。

## 色板

| 用途 | 目标令牌 | 色值 |
|---|---|---|
| 屏幕背景 | `bg_black` | `#000000` |
| 列表行与卡片、次级面板与中性按钮、按下态 | `bg_surface`、`bg_surface_subtle`、`bg_surface_pressed` | `#191C20`、`#25292E`、`#30353C`（12/09 R6 定稿，取代 `#1A1A1A`／`#262626` 草案） |
| 柔和危险按钮 | `bg_danger` 底、`fg_danger` 字 | `#262626`、`#FF4D4F` |
| 主文、次文、辅助、禁用 | `fg_primary`、`fg_secondary_neutral`、`fg_muted_neutral`、`fg_disabled` | `#FFFFFF`、`#A3A3A3`、`#6B6B6B`、`#3F3F3F` |
| 交互强调、选中、开关 | `accent_system` | `#008CFF` |
| 成功、警示、危险 | `status_success`、`status_warning`、`status_danger` | `#22D3A6`、`#FF9F1A`、`#FF4D4F` |
| 2048 游戏内强调 | `game_teal` `#29BDB0` | 12/09 UI-6 定为品牌青明度阶梯 `game_tile_2`…`game_tile_max`，详见 [UI-6](#ui-6-2048-20261209) |

纯黑、系统蓝和中性文字方向已确认。表面三档与文字灰阶已在 12/09 R6 定稿，并自第 1 批进入 `globals.xml`；状态色的精确值仍是实施草案，实际应用前按对应页面审核。UI-0 只在 [globals.xml](../ui/xml/globals.xml) 做等值迁移。共享的既有令牌沿用原值，按色值命名的 `legacy_rgb_*` 只作过渡，12/09 [UI-7](#ui-7-small-fixes-20261209) 已全部改为语义名。

后续各批按受影响页面逐项改用语义令牌，包括系统强调 `accent_system`、两级表面色、三级文字色、成功／警示／危险色和各指标的数据色。一个旧色值可按使用场景拆成不同语义。每批核对 XML 引用，迁完最后一处引用就删除对应的 `legacy_rgb_*`，再由官方编辑器重新导出。指标状态同步用文字、符号或形状表达。

## 排版和布局

| 档位 | 像素 | 用途 |
|---|---:|---|
| 辅助 | 20 | 说明、单位、页头时间 |
| 正文／标题 | 24 | 常用文字和关键操作 |
| 数值 | 36 | 短数值 |
| 主指标 | 56 | 页面主读数 |
| 时钟 | 80 | 常规大时间 |
| 表盘展示 | 112–140 | 粗体大数字，按字宽和有效区验证 |
| 通知正文 | 22 | 独立常用字库 |

- 表盘大时间采用 Noto Sans SC Bold 700，用于 UI-8「大字」「栈」等新表盘的大号时间数字。现有表盘、应用内数字及固定界面沿用 WristFlowSans Regular，消息文本使用独立通知字库。[UI-1 选型与样张](#ui-1-bold-samples-r2)
- 画布 390×450 px。左右／顶部／底部安全边 24／24／20 px。角落另查实际遮挡，物理圆角尺寸待测。建议 4 px 栅格，间距 4、8、12、16、24 px。常规行 72 px，卡片内边距与组间距 16 px。
- 通用页头建议高 64 px，左侧返回与标题，右侧时间。设备时间无效时隐藏页头时间，12/09 [UI-7](#ui-7-small-fixes-20261209) 已用于全部应用页头。跨页应用前按页面审阅。
- 圆角三档为直角 0 px、小件 12 px、胶囊（短边的一半）。滚动区域优先直角色块。沿用现有组件槽位和可点击区域，图标绘制尺寸与触控区域分别核对。

## 图标和动效

- 应用图标采用 C：`#1A1A1A` 圆底与彩色符号烘焙为黑底不透明 RGB565 EZIP，分别为列表、三列制图。审阅起点为 56／88 px，符号约占圆底直径的 55%。按下态圆底已确认采用 `#303030`，实施时检查黑色底图边界。行内小图标可沿用仓库的图标字体子集。
- 分色从 r2 的 20 色起步。活力指标三环取页面进度色。二十图及按下态见 [UI-3 图标定稿](#ui-3-icon-samples-20c)。步数青绿与电池绿在两种实际尺寸下对照轮廓与色差。
- 页面过渡建议不超过 200 ms，以平移和减速收尾为主。优先使用小范围、短时动画。表盘静止时停止动画，隐藏、变暗或息屏时停止非必要刷新。呼吸训练沿用前台生命周期。
- 复杂静态造型优先预渲染。需要缩放时先核对 EZIP 路径。少用阴影、大面积圆角、整屏半透明、旋转变换与层叠圆弧。片上 EZIP 路径目前覆盖不透明 RGB565，透明、旋转效果须另有对应证据。

## 12/03 已确认的页面方向

参考图均位于本机 `D:/MY_Desk/project/wristflow-ui-review/artifacts/ui-mockups/`，下表路径相对该目录。当前截图另见同工作树的 `artifacts/ui-review-shots/` 与 `artifacts/ui-review-sheets/`。按文档工作流，原图和拼图留在忽略的审阅产物目录。表格与色值保留可复用的设计依据，后续各批只入库必要的实际渲染证据。效果图用于确认视觉方向。

| 页面 | 已确认方向 | 参考图 |
|---|---|---|
| 呼吸 | W2，3–4 圈暗青闭合涟漪，由内到外由粗亮到细暗，吸气扩、呼气收。少量预渲染 EZIP 环缩放。结果沿用训练前、训练后、时长三行对齐。 | `r2/R2-2-water-W2-{home,inhale,exhale}.png`、`P1-2-breathing-A-result.png` |
| 应用图标 | C 深色圆底和彩色符号。替换 80×80 运行时圆底软件填充，接续渲染候选 2。 | `r2/R2-3-icons-C.png`、`r2/R2-3-icons-palette.png` |
| 指南针 | B 横向航向带。无数据时显示「暂时无法读取方向」「请远离金属，或在设置中校准」。校准入口由 [STATUS](STATUS.md#current) 的专项决定，开放前先隐藏按钮，最终须用户拍板。 | `P1-4-compass-B-{normal,empty}.png` |
| 2048 | 品牌青明度阶梯。空格、2、4 可分，32 起用深色数字。结束态使用不透明底部面板，「重来」用青色。 | `r2/R2-4-2048-teal-play.png`、`r2/R2-4-2048-teal-over-teal.png` |
| UI-8 新表盘 | 「栈」蓝强调和「刻」，均带专属 AOD 变体。先补表盘自带 AOD 样式注册能力。 | `P2-1-stack-main.png`、`P2-1-stack-AOD.png`、`P2-2-mark-main.png`、`P2-2-mark-AOD.png` |
| UI-8 新表盘「大字」 | 接替原棱镜改版项，与「栈」「刻」同批。小时与分钟以超大粗体数字上下叠放，使用单一强调色，AOD 使用描边版。采用 UI-1 选定的 Noto Sans SC Bold 700，本批按实际字号导出，实际外观须经用户看图确认。「大字」上线时，由用户决定现有扩散表盘保留为可选项还是移除。 | `P2-5-large-main.png`、`P2-5-large-AOD.png` |

图标分色基准如下，活力指标按 [UI-3 的 12/04 决定](#ui-3-icon-samples-r5)采用页面三道半环的配色。

| 应用 | 符号色 | 应用 | 符号色 |
|---|---|---|---|
| 呼吸训练 | `#4B9AAF` | 倒计时 | `#F5B048` |
| 秒表 | `#79A5FF` | 活力指标 | 页面三环色，从外到内为卡路里橙 `#F97316`、步数黄 `#E2DB48`、中高强度蓝 `#38BDF8` |
| 心率 | `#FF597D` | 电池 | `#46D88D` |
| 手电筒 | `#FFDA66` | 设置 | `#A8AFBF` |
| 血氧 | `#E85BC6` | 压力 | `#B58AF4` |
| 步数 | `#4BC9B4` | 天气 | `#59B8FF` |
| 睡眠 | `#8077EB` | 闹钟 | `#FF884A` |
| 指南针 | `#4878DA` | 2048 | `#C9A574` |
| 表盘 | `#DBDFE7` | 卡路里 | `#F4584C` |
| 站立 | `#9BCF7A` | 中高强度活动 | `#E887AE` |

其余外观变化先出图确认。表盘日期、电量缺失处理、天气黑底、公共页头和小修范围按实际批次确认。

<a id="ui-review-choices-20261208"></a>
## 12/08 UI 选样记录

本轮记录用户看图后的取舍，供下一轮细化。用户截图原样保存在本机 `D:/MY_Desk/project/wristflow/artifacts/ui-redesign-review-20261208/`，下表的截图文件名相对该目录。主页卡片第二轮样张留在同一工作树的 `artifacts/ui-mockups-r3/cards/`。

| 页面 | 用户选择与约束 | 对照截图 |
|---|---|---|
| UI-4 呼吸训练 | 训练中的「吸气／呼气」中文放在动画之外，参考旧图放在环下。沿用现有交互，训练开始后在动画页与操作页之间左右滑动，切页继续计时，操作页提供「结束／重新开始」，训练中无暂停按钮。[现有交互契约](BREATHING.md#已确认契约2026-10-11q1q12) | `breathing-new-feedback.png`、`breathing-old-training.png` |
| UI-4 训练结果 | 采用新版结果页的视觉方向。实际心率与时长显示沿用现有契约。 | `breathing-new-result.png` |
| UI-5 指南针 | 优先沿用旧图的视觉方向。校准入口仍按既有专项决定处理。 | `compass-old.png` |
| UI-6 2048 | 方块内数字参考旧图的字样。 | `2048-old-tile-type.png` |
| UI-8 表盘 | 「栈」用旧图方向，「大字」用新图方向，「刻」用旧图方向。 | `watchface-stack-old.png`、`watchface-large-new.png`、`watchface-mark-old.png` |
| 主页四环 | 用户满意第二轮新默认三页和新增卡片的整体视觉。这里指从表盘左右滑动时可循环、可编辑的组件页。默认三页依次是步数／卡路里／电池／闹钟，活力半卡／站立／中高强度，天气半卡／倒计时／呼吸。四项新增样张为倒计时 1/4、天气 1/4、步数 1/2、呼吸 1/4。 | `artifacts/ui-mockups-r3/cards/` 中的 `README.md` 和第二轮 A/B 样张 |

主页卡片的 A/B 圆角和各卡显示细节待下一轮确认。效果图中的示例数值只用于评审布局。

<a id="ui-unify-overview-20261209"></a>
## 12/09 全页面统一：总览与发现

用户 12/09 决定把改版范围从 12/03 选定的几页扩大到所有能看到的页面，并选择先做全页面总览，再统一公共部件，最后完成 UI-4～UI-8 与主页卡片。12/08 的各页选样保持有效。

- **快照来源**　`583ee63`（已含 UI-3）主机 CTest 105/105 通过，GCC 15.2.0、LVGL 9.4.0，生成 295 张 390×450 快照。原图与 PNG 留在本机 `artifacts/ui-unify-overview-20261209/`，属于电脑端渲染，不代表真机显示。
- **静态统计**　52 个 XML 页面、183 个组件。圆角出现 27 种取值，规范只有 0／12／胶囊三档。`legacy_rgb_*` 过渡色仍有 145 处引用，分布在 48 个文件中。规范中的 `surface_primary` 等令牌尚未进入 `globals.xml`，现行卡面为 `bg_surface` `#191C20`。运行时 C（如 `apps.c`、`control_center.c`、`activity_view.c`）也直接设置样式，统一时需一并核对。
- **主要不一致**　强调蓝有两种：闹钟、倒计时、呼吸用 `accent_system` `#008CFF`，设置、通知、控制中心和确认组件用 `accent_blue` `#38BDF8`。确认按钮有三种画法。卡面灰有 `#191C20`、`#252525` 两种，规范为 `#1A1A1A`。闹钟、倒计时页头没有返回箭头。天气是唯一整屏彩底的应用。倒计时预设页使用独有的虚线圆环。设置首页的小图标仍是旧图标字体。
- **逐区标记**　按功能分 18 区，标记页为 [全页面总览](https://claude.ai/artifact/4N6vhmoBC8w27jeTkYSfR2)（私有）。选项为保持、统一颜色和部件、重新出图、按已有选样。用户 12/09 标记结果如下。
  - **保持**：应用菜单；待接入占位与手电筒。菜单和主页卡片上的图标样式保持同步。
  - **按已有选样**：主页四环、表盘／息屏／充电、呼吸、指南针、2048。另需新增长续航页参考，插入充电页重新出图。
  - **统一颜色和部件**：组件编辑、闹钟、秒表、通知、控制中心、设置、电池与续航、确认弹窗。设置首页彩色小圆图标改成 UI-3 菜单图标风格。电池页「电压估算」那行小字位置不合适，改位置或删除。
  - **重新出图**：天气、活力指标、倒计时。
  - **新增需求**：手电筒改成上下两页，上页保持全白，下页为全白／全黑交替闪屏，闪烁频率待定。
- **出图流程**　用户 12/09 决定先出图确定方向，再规划实现，最后分批以 XML 上板。R4 出图交 GPT-6.2-Sol（high）执行，输出到本机 `artifacts/ui-mockups-r4/`，沿用 R3 和 UI-3 的两步法：先用生图模型探索方向，交付图由脚本用真实字体和 UI-3 成品图标按像素合成。主会话审图后才交用户确认。
- **R4 用户选择（12/09）**　R4 共 121 张，主会话审过后交 [R4 选图页](https://claude.ai/artifact/PrXwN7b62UgUyh599u7HMt)（私有）。
  - **通过**：公共部件，以及控制中心、通知、秒表、确认弹窗。
  - **方向**：天气选 A 纯黑底，活力选 A 大半环；倒计时运行、暂停、结束页选 A。
  - **待 R5 修改**：
    - 列表行和行距回到旧版节奏，设置和闹钟受影响；秒表间距保持。
    - 设置图标比较圆底可见与圆底同行底两种。
    - 电池页删除「电压估算」小字，电压卡和两个续航入口用同一种框，并收紧间距。
    - 组件选择器保留彩色满底款，彩色卡上的图标去掉突兀的圆底。
    - 倒计时预设页保留原虚线圆环造型。
    - 插入充电 A、B 都不采用，需出新方向。
    - 长续航退出页回到原圆形进度，表盘页沿用 R4。
    - 手电筒去掉「开始」键：上滑即闪屏，每秒 2 次；左侧中部两个竖排页点；「上滑到闪屏」只在首次进入时提示。
    - 「开始」和「关机」按钮放进实际页面对比。
  - **天气图标现状**：只有晴、云、雨（水滴）三种。2xx 雷雨、6xx 雪、7xx 雾霾在预报中无图标，R5 补全整套。
- **R5 用户选择（12/09）**　见 [R5 选图页](https://claude.ai/artifact/So2RQX8SJEG5Fcx9EKNYqg)（私有）。
  - **已定**：
    - 设置首页图标选 Y，圆底与行底同色、只见符号。
    - 组件选择器的彩色卡用白色符号。
    - 按钮用柔和版，危险操作用灰底红字。
    - 列表间距回到旧版节奏。
    - 倒计时预设保留虚线圆环。
    - 长续航退出回到原圆环样式。
    - 手电筒：上滑即闪屏，每秒 2 次，左侧竖排页点，首次进入时提示。
    - 天气七类图标：晴、少云、阴、雨、雷雨、雪、雾霾。
  - **R6 修改**：
    - 列表行和卡面底色改回旧版 `bg_surface` `#191C20`。用户认为比 `#1A1A1A`／`#262626` 舒服，此项取代色板中的表面草案值。
    - 电池页的电压移出列表，改为百分比旁的小字。
    - 插入充电 C／D／E 都不采用。R6 改出三个与表盘或整体风格关联的方向：F 长续航圆环、G 跟随当前表盘、H「大字」。
- **R6 用户选择（12/09）**　R6 共 36 张，本机目录 `artifacts/ui-mockups-r6/`，见 [R6 选图页](https://claude.ai/artifact/XAzgk51iYk1FK76teAaAqC)（私有）。
  - **表面色定稿**：
    - 主表面 `#191C20`，用于列表行、通知卡、秒表计次和主页四格。
    - 次级表面 `#25292E`，如关机确认的取消胶囊。
    - 按下态 `#30353C`。
    - 危险按钮 `#262626` 底、`#FF4D4F` 红字。
  - **电池页选 P2**：百分比居中，状态在下，再下一行小字合排电压与 USB 状态，例如「3.96V · USB 输入有效」。故障态保留「通信失败」。
  - **插入充电**：F／G／H 都不采用，改回 R5 的 C 边框分段（`artifacts/ui-mockups-r5/r5-charge-c-*.png`）并加流动效果。
    - 用户原意：充电时亮段沿边框流动；流动结束后，亮段要停在当前电量对应的位置。
    - 这改变了 [充电覆盖层契约](CHARGING-UI.md) 中「画面无定时动画」一条，实现批次需同步更新契约。
    - **用户 12/09 已确认以下规则**：
      - 仅在亮屏且处于「充电中」时运行，息屏即停。
      - 每轮从 0 段逐段点亮到当前电量段，停留数秒后再开始下一轮。
      - 已充满、充电异常、电量未知不流动。
      - 每步只重绘单个分段的小区域，段图预烘焙。
      - 速度、停留时长和亮屏耗电以真机 `wf_bench` 和观察为准。
  - 至此全页面方向定稿。
- **分批实现计划（用户 12/09 确认顺序）**　每批一个独立 PR。
  - **每批流程**：
    - 主会话修改 XML，用户在官方 Editor 执行 Ctrl+B 导出。
    - 核对导出结果，主机快照与效果图对照，编译 Product／UI Demo，不烧录。
    - 涉及大圆角、弧线或图标绘制的批次加做 `wf_bench` A/B。
    - 真机观感另行确认。
    - 每批只清理自己触及的 `legacy_rgb_*`。
  - **批次**：
    1. 颜色令牌与公共部件：表面三档、危险按钮、强调色统一为 `#008CFF`、页头、列表行、按钮、开关、单选、弹窗。
    2. 设置首页 Y 图标位图、各设置子页、电池页 P2。
    3. 闹钟、通知、秒表、控制中心、确认弹窗的页面级残余样式。
    4. 天气 A 与七类图标映射。
    5. 活力 A 与主页四格，须测帧率，现约 27.8 FPS。
    6. 倒计时 A 与预设环图片、组件选择器白色符号、长续航表盘与退出页。
    7. 手电筒两页与 2 Hz 闪屏。
    8. 插入充电 C 边框流动，同步修改充电契约并测亮屏耗电。
- <a id="ui-unify-batch1-20261209"></a>**第 1 批实现（12/09，分支 `codex/ui-unify-batch1-components`）**　由主会话修改 XML。
  - **令牌**：
    - `globals.xml` 新增 `bg_surface_pressed`、`bg_danger`、`control_off`（`#3F3F3F`）和 `fg_danger`。
    - `fg_secondary` 由 `#A7ADB5` 改为 `#A3A3A3`，`fg_muted` 由 `#64748B` 改为 `#6B6B6B`。
    - 新增只含勾、叉的 `icons_34`，生成 C 共 8,367 B。
  - **部件**：
    - `settings_entry`／`settings_row`／`settings_choice` 圆角 22→12，增加按下态 `#30353C`，文字左距 16。
    - 单选改用 `accent_system`。试过 28 px 后，用户 12/09 选回原 42 px（白点 18 px）。
    - `settings_switch` 改为 64×34、中性灰轨、系统蓝、24 px 圆钮。
    - `app_header` 箭头靠左，标题移到 x=54。
    - `component_confirm` 改为 148×64 胶囊，取消 `#25292E`、确认 `#008CFF`，使用 34 px 勾叉。
    - `choice_confirm` 改为 342×64 次级胶囊。
  - **留给后续批次**：
    - 危险按钮样式需要由运行时按对话框选择，留到第 3 批。
    - 其他 `accent_blue` 引用（通知来源、亮度条、布局勾选等）按页面在第 2、3 批迁移；活力数据色 `#38BDF8` 不改。
  - **验证**：
    - 用户在官方 Editor 2.0.1 导出并报告编译成功。生成 C 只在上述 7 个部件、字体清单和 `wristflow_ui_gen.*` 有内容变化，其余为行尾差异。
    - 主机 CTest 105/105 通过。295 张快照与 `583ee63` 基线比，112 张不变、183 张变化。变化可归为三类：文字灰阶、使用页头的页面标题位移，以及上述部件页面。
    - `scripts/Build.ps1` 编译 Product（`artifacts/product/20261209-181551-044/`）与 UI Demo（`artifacts/ui_demo/20261209-181816-862/`）均通过，未烧录。
    - 按下态只经生成代码核对，没有快照覆盖。
    - 用户 12/09 看过电脑端前后对照，判定本批改动小，不需要真机验收。
    - 本机证据在 `artifacts/ui-batch1-host/`。
- <a id="ui-unify-batch2-20261209"></a>**第 2 批实现（12/09，分支 `codex/ui-unify-batch2-settings`）**　第 1 批已由 PR #356 合并。本批由主会话修改 XML，用户用官方 Editor 导出。
  - **设置首页 Y 图标**：
    - 新增 `scripts/generate_settings_icons.py`，生成 10 组 56×56 RGB 位图，常态底 `#191C20`、按下底 `#30353C`。其中 8 组与 R6 交付图逐像素一致。
    - R6 未出现「勿扰模式」和「按键设置」两行，本批补画：月牙用 `#8077EB`，实体按键圆环加圆点用 `#FF884A`。用户看过后判定「效果可以」。
    - 「按键设置」先隐藏（12/09 用户决定）：该页只有一段 KEY1 短按说明和灰掉的「长按唤出助手 — 暂未开放」，没有可改选项。首页去掉这一行，删除它的两张图标；`WRISTFLOW_SURFACE_KEY_SETTINGS` 说明页代码保留，等长按唤助手落地时再放出入口和补图标。设置首页由 10 行变为 9 行。用户官方导出后，手动移除导出器留下的两个孤立 `settings_keys_56*_data.c`；主机 CTest 105/105，Product（`artifacts/product/20261209-185049-818/`）与 UI Demo（`artifacts/ui_demo/20261209-185319-312/`）编译通过，未烧录，`main.bin` 各再减 1,920 B（3,150,440／2,795,484 B）。
    - `settings_entry` 去掉字体图标和色圈，改为 56 px 图标位，标题 x=88。运行时沿用 UI-3 菜单做法：行开启 `STATE_TRICKLE`，按状态绑定常态图和按下图。
    - 设备构建经 SConscript 将 `settings_*` 并入官方 EZIP。
  - **电池页 P2**：
    - 百分比居中，改用 `metric_56`。下方依次是状态行，以及「电压 · USB」灰色小字合排（flex 行）。
    - 状态颜色：充电 `#22D3A6`（新增 `status_success`）、异常 `#FF4D4F`、其余为中性灰。
    - 删除环形徽记和电压卡片，以及「电压估算，仅供参考」「暂无法估算电量」两句。UI Demo 仍显示「演示数据」。
    - 两个续航入口改为 96 px 列表行，带右箭头和按下态。信息按钮保留在滚动末尾。
    - 不再使用的 `battery_80` 字体（生成 C 134,474 B）和 `legacy_rgb_d4b641` 已删除。导出器不会删除孤立生成文件，`fonts/battery_80_data.c` 手动移除。
  - **设置子页**：应用布局勾选和亮度条改用 `accent_system`。应用布局两行改为 12 px 圆角、16 px 内距。
  - **验证**：
    - 主机 CTest 105/105。`product_ui` 新增图标绑定和按下切图断言；电池页断言改为 P2 结构与状态色。
    - `scripts/Build.ps1` 编译 Product（`artifacts/product/20261209-183453-393/`）和 UI Demo（`artifacts/ui_demo/20261209-183633-036/`）均通过，未烧录。20 枚 `settings_*` 都经官方 EZIP 处理。与第 1 批相比，`main.bin` 分别由 3,157,664／2,802,716 B 降到 3,152,360／2,797,404 B（各 −5,304／−5,312 B），即新增图标后仍因删除 `battery_80` 而净减。
    - 两枚新图标已由用户确认。
    - **真机（12/09，通过）**：原黄山派 COM5（1-1.1）有线 A/B 安装签名包 `artifacts/ui-batch2/release-2026120901/offline_install.bin`（SHA-256 `f1591085…8fb46`，构建 `artifacts/product/20261209-185049-818/`），从稳定 A `2026120810` 装到稳定 B `2026120901 trial=0 services=1`。READY 回读、试启动、运行记录保留和校时通过，写入到校时 126.7 秒。主机工具因 12/08 后脚本更新而过期，重冻结到 `artifacts/ui-batch2/host-tools/`。前三次尝试均未写入：第 1 次 `wf_ota prepare` 的 `[ota-usb] ready` 回执行被 `[charger]` 日志插断，令牌过期；第 2、3 次因第 1 次遗留的 120 秒临时常亮被拒为 `busy`。证据在 `artifacts/ota-usb-install/20261209-19*-2026120901/`。用户在设备上检查设置首页九行图标、按下态和电池页 P2，判定「没问题」。设备末态为 B `2026120901`。
    - 本机证据在 `artifacts/ui-batch2/`。
- <a id="ui-unify-batch3-20261209"></a>**第 3 批实现（12/09，分支 `codex/ui-unify-batch3-pages`）**　第 2 批已由 PR #357 合并为 `53fd945`。本批由主会话修改 XML，用户用官方 Editor 导出。
  - **危险确认**：
    - `component_confirm` 的确认键在 `LV_STATE_USER_1` 下改用 `#262626` 底、`#FF4D4F` 勾，取消键加按下态。运行时用 `WRISTFLOW_CONFIRM_DANGER`（`wristflow_ui.h`）选择。
    - 用于关机、删除闹钟、删除小组件。重启升级、退出秒表、结束呼吸、持续亮屏等非破坏操作保持系统蓝。
  - **闹钟**：
    - 列表页也显示返回箭头，页头几何与 `app_header` 一致（箭头 x=25、标题 x=54）。倒计时页头同样补箭头。
    - 闹钟卡片、编辑卡片和重复选项改为 `#191C20`、12 px 圆角、16 px 内距，加按下态；开关改用公共 `settings_switch`，单选改用 42 px 系统蓝圆点。
    - 编辑页「时间设置」的值改为灰色小字，与「重复」一致。删除键改为次级胶囊 `#25292E`。
    - 状态文字改用 `fg_danger`／`fg_secondary`；时间滚轮未选中项改用 `fg_muted`。
  - **秒表**：计次行改为 70 px 高、12 px 圆角、`#191C20`，旗标灰色，行距 78 px。「开始」和重置键改为 `#25292E`，重置键加按下态。
  - **通知**：卡片、横幅、预览改为 12 px 圆角，来源名改为系统蓝；横幅去掉描边。左滑删除按 R5「危险操作灰底红字」规则改为 `#262626` 底、红色垃圾桶（R4 参考图为红色实底）。
  - **控制中心与提示**：圆形按钮底改为 `#25292E` 并加按下态，开启态仍为系统蓝；电量框改为胶囊；蓝牙未连接改为 `fg_muted`。提示气泡改为 `#25292E`、去描边。
  - 删除不再使用的 `legacy_rgb_44484e`、`legacy_rgb_4b5563`、`legacy_rgb_666666`。
  - **验证**：
    - 主机 CTest 105/105。新增断言：删除闹钟和关机确认处于危险态且为灰底红勾，升级确认不是危险态；秒表初始按钮色改为 `#25292E`。
    - `scripts/Build.ps1` 编译 Product（`artifacts/product/20261209-195124-464/`）和 UI Demo（`artifacts/ui_demo/20261209-195325-887/`）均通过，未烧录。`main.bin` 分别为 3,150,960／2,796,012 B（+520／+528 B）。
    - 前后对照在本机 `artifacts/ui-batch3/`（`before-*.png`、`after-*.png`）。
    - **真机（12/09）**：签名 `2026120902` 经有线 A/B 一次装入稳定 A，READY、试启动、运行记录和校时通过（`artifacts/ota-usb-install/20261209-195801-061839-2026120902/`）。用户判定本批外观没有问题。
    - 用户报告新建闹钟时确认键偏右。原因是新建时删除键隐藏，确认键仍在原位，属原有问题。已把两键放进居中的 flex 行，隐藏删除键时确认键自动居中；新增主机断言和快照 `alarm_settings_new`，重新导出、编译 Product（`artifacts/product/20261209-201134-309/`）与 UI Demo（`artifacts/ui_demo/20261209-201347-572/`），`main.bin` 3,151,072／2,796,116 B。此修正未再上板。
    - 设备上的「FPS／CPU」角标是开发版默认开启的 LVGL 性能监视，不属于 UI。
- <a id="ui-unify-batch4-20261209"></a>**第 4 批实现（12/09，分支 `codex/ui-unify-batch4-weather`）**　第 3 批已合并为 `2e78cf0`。本批由主会话修改 XML，用户用官方 Editor 导出。
  - **黑底天气 A**：五页和无数据状态统一为黑底，不再随晴／多云切换亮蓝 `#0bb9f2`／灰蓝 `#687f91`。删除令牌 `weather_blue`、`weather_cloudy`、`weather_dot_dim`；未选分页点改用 `fg_muted`。新增 `status_warning #FF9F1A`、`weather_sky #59B8FF`、`weather_sun #F5B048`。
  - **七类图标**：`scripts/generate_weather_icons.py` 画晴、少云、多云、雨、雷雨、雪、雾 7 类，各 48／32 px，共 14 张 RGB565 PNG，设备构建走 EZIP。`core/weather.c` 按 OWM 代码映射：800 晴；801–802 少云；803–804 多云；2xx 雷雨；3xx／5xx 雨；6xx 雪；7xx 雾；其他不显示图标。当前天气新增 `icon` 字段。小时列和每日行的图标由字体字形改为图片。
  - **页面**：
    - 小时、每日、指数、日升日落四页改为带返回箭头的页头，去掉页头时钟（标签保留并隐藏）。小时页按钮名为 `app_back`，其他三页按钮把点击转发给它。
    - 当前页加 48 px 图标，更新时间和高低温改为灰字，过期时更新时间为橙色 `status_warning`。空气质量值改用 `value_36`；值含中文（如「优」）时回退到 `notification_22`。
    - 重试按钮改为 148×64 系统蓝胶囊。重试按钮出现在当前页时，空气质量收成一行「空气质量 xx」，放在按钮下方。
    - 指数页改为 4 张 `#191C20` 圆角卡，左侧彩色图标，右侧值。值为短 ASCII 时用 `value_36`，否则用 `notification_22`。
    - 每日行加 1 px 分隔线；日升日落贴图改为蓝色日弧加实线灰地平线，去掉地平线下的延伸。太阳点和日出图标改为暖黄。
    - `title_24` 缺「来升落质对湿风紫外线晴」等字，天气中文标题和标签继续用 `notification_22`。
  - **验证**：
    - 主机 CTest 105/105。`weather_ui` 改为断言黑底与 `fg_muted` 分页点，逐个 OWM 代码断言图标图片，断言过期橙字、空气质量紧凑行与字体回退、三个返回键转发，以及新日弧贴图像素。`weather_service` 断言 800 映射为晴。
    - `scripts/Build.ps1` 编译 Product（`artifacts/product/20261209-203450-860/`）和 UI Demo（`artifacts/ui_demo/20261209-203625-833/`）均通过，未烧录。`main.bin` 分别为 3,162,752／2,807,724 B（较第 3 批修正版 +11,680／+11,608 B，主要是 14 张图标）。
    - 快照总览在本机 `artifacts/ui-batch4/`。未上板。
  - PR #361 已合并为 `6256364`。用户决定本批先不上板，留待后续批次一起装。
- <a id="ui-unify-batch5-20261209"></a>**第 5 批实现（12/09，分支 `codex/ui-unify-batch5-activity`）**　本批由主会话修改 XML，用户用官方 Editor 导出。
  - **范围（用户 12/09 决定）**：只做样式，即活力 A 和现有主页卡片的外观。R3 第二轮选样中的新默认三页，以及倒计时、天气、呼吸 1/4 和步数 1/2 四种新卡，需要新增“下一次闹钟”“今日呼吸次数”等数据来源，另开后续 PR，和 UI 完成后的后端排查一起交 GPT。
  - **活力总览**：去掉三枚大图标。每行左侧为彩色名称（`title_24`），下方为灰色单位；右侧为右对齐的「当前 / 目标」，两段同一字号。数值超过 99999 时两段一起改用 `title_24`。行间加 1 px `#25292E` 分隔线。
  - **活力详情**：卡片圆角 24 改为 12。图标去掉着色圆底，改为 34 px 彩色符号（`icons_34` 补 4 个字形）。图表底改为 `#25292E` 直角，网格线改为 `#30353C`，柱子改为直角。「数据说明」入口圆角改为 12。
  - **数据说明**：正文改为灰字，标题与正文紧排，各段之间留 14 px。
  - **主页卡片**：1/4 和 1/2 卡圆角 28 改为 12，整卡改为直角（R4 规则）。运行时卡底和说明文字改用 `BG_SURFACE`／`FG_SECONDARY` 令牌（说明灰由 `#A7ADB5` 统一为 `#A3A3A3`）。用户选的彩色满底卡和卡上的字体图标暂不变；彩色卡白色符号属于第 6 批。
  - **令牌**：新增 `activity_steps`、`activity_stand`、三条总览暗轨和三条主页卡暗轨，删除 10 个只在活力页使用的 `legacy_rgb_*`。
  - **验证**：
    - 主机 CTest 105/105。`activity_ui` 新增断言：「当前 / 目标」同字号且右缘对齐 x=365，详情卡圆角为 12。
    - `scripts/Build.ps1` 编译 Product（`artifacts/product/20261209-204641-589/`）和 UI Demo（`artifacts/ui_demo/20261209-204815-120/`）均通过，未烧录。`main.bin` 分别为 3,165,536／2,810,508 B（各 +2,784 B）。
    - 快照总览在本机 `artifacts/ui-batch5/after.png`。
    - **帧率待真机**：本批卡片圆角变小，活力半卡的三道弧没有改动，预计首页横滑不会变慢。按计划需用 `wf_bench` 与约 27.8 FPS 的基线对比，待上板时一起测。
  - PR #362 已合并为 `7da651e`。
- <a id="ui-unify-batch6a-20261209"></a>**第 6a 批实现（12/09，分支 `codex/ui-unify-batch6-countdown`）**　第 6 批拆成两个 PR：6a 为倒计时 A 与长续航；6b 为组件卡图标，即深色卡用 UI-3 成品图标、彩色卡用白色去底符号，同时影响选择器和主页卡片，且步数、卡路里、电池、蓝牙、站立、中高强度需新画 UI-3 图标。本批由主会话修改 XML，用户用官方 Editor 导出。
  - **预设圆盘**：保留虚线圆环（R5 决定），由运行时 `lv_scale` 改为两张预烘焙的 104×104 RGB565 位图，设备端走 EZIP。`scripts/generate_countdown_dials.py` 生成：常态为 `#191C20` 底、灰刻度；按下态为 `#30353C` 底、蓝刻度，通过按钮 `pressed` 态的 `bg_image_src` 切换。数字为系统蓝，`min` 改为灰字。
  - **倒计时各页**：页头时钟改为 20 px 灰字。「自定义」改为 342×64 的 `#25292E` 胶囊，加按下态。操作键统一为 148×64 胶囊，图标由 44 px 改为 34 px（`icons_34` 补播放、暂停、停止、重复 4 个字形）。次级键改为 `#25292E` 并加按下态。滚轮未选中项改为 `fg_muted`，结束页原时长改为灰字。
  - **长续航**：表盘的日期、电量、状态、步数改为灰字，时间保持白字。退出圆环暗轨改为 `#3F3F3F`（`control_off`），进度色改用 `ACCENT_SYSTEM` 令牌。R4 表盘稿的时间为 Noto Sans SC Bold 700，但 UI-1 用户决定粗体只用于 UI-8 新表盘，故继续用 Regular `clock_80`。
  - 删除 `legacy_rgb_7895b3`、`legacy_rgb_202124`、`legacy_rgb_737980`、`legacy_rgb_303030`。`legacy_rgb_252525` 仍被呼吸页使用，保留。
  - **验证**：
    - 主机 CTest 105/105。`countdown_ui` 新增断言：预设常态与按下态位图、自定义键尺寸、34 px 图标字形，并新增快照 `countdown_picker_pressed`。
    - `scripts/Build.ps1` 编译 Product（`artifacts/product/20261209-205928-735/`）和 UI Demo（`artifacts/ui_demo/20261209-210104-201/`）均通过，未烧录。`main.bin` 分别为 3,171,248／2,816,220 B（各 +5,712 B）。
    - 快照总览在本机 `artifacts/ui-batch6/after.png`。未上板。
  - PR #363 已合并为 `404528d`。
- <a id="ui-unify-batch6b-20261209"></a>**第 6b 批实现（12/09，分支 `codex/ui-unify-batch6b-card-icons`）**　组件卡图标按 R5 白色方案实现。本批由主会话修改 XML，用户用官方 Editor 导出。
  - **图标**：`scripts/generate_card_icons.py` 复用 `scripts/data/menu-icons/` 的 UI-3 原稿，为 11 个可作卡片的应用（心率、电池、血氧、压力、步数、站立、卡路里、中高强度、天气、睡眠、闹钟）各生成两张 56×56 RGB565 位图，共 22 张，设备端走 EZIP。
    - 深色卡用 UI-3 成品（`#1A1A1A` 圆底加彩色符号），烘焙在卡面 `#191C20` 上。
    - 彩色卡用白色去底符号，最长边 35 px，烘焙在应用卡色上。卡色与 `app_registry.c` 的 `color` 同步，脚本内注明。
  - **组件**：`card_container`、`metric_half`、`product_metric_full` 各加 `icon_image` 槽。运行时 `components.c` 按应用和样式选图，有图时隐藏字体图标，没有图的应用和 UI Demo 模板继续用字体图标；不可用卡隐藏图片。选择器和主页卡片共用同一绘制路径。编辑页缩略卡是另一组件，本批未改。
  - **RGB565 取整**：官方 Editor 导出 RGB565 时按 `floor(v×max/255)` 取整，LVGL 填充卡面时按位截断，`#191C20` 和部分卡色会差一档，烘焙图标外圈出现淡方块。脚本先把每个像素换成导出后与 LVGL 截断结果相同的值，真机上图标底与卡面逐位一致。第 2 批的设置图标也有这一档差（真机已验收），本批未改。
  - **验证**：
    - 主机 CTest 105/105。`component_editor` 新增断言：心率深色卡和彩色卡分别使用对应位图且字体图标隐藏；两张位图左上角的 RGB565 值分别等于卡面和卡色；不可用卡没有显示图片。
    - `scripts/Build.ps1` 编译 Product（`artifacts/product/20261209-211053-928/`）和 UI Demo（`artifacts/ui_demo/20261209-211231-810/`）均通过，未烧录。`main.bin` 分别为 3,188,424／2,833,388 B（各 +17,176 B）。
    - 快照在本机 `artifacts/ui-batch6b/after.png`。未上板。
- <a id="ui-unify-batch7-20261209"></a>**第 7 批外观（12/09，分支 `codex/ui-unify-batch7-flashlight`）**　手电筒按 R5 上下两页实现外观。本批由主会话修改 XML，用户用官方 Editor 导出。用户 12/09 决定：本批只做外观，运行时逻辑等 UI 全部完成后，与后端排查一起交给 GPT 收尾。
  - **页面**：`screen_flashlight.xml` 保持全白照明底。左侧两颗 6 px 页点 `flashlight_dot_light`、`flashlight_dot_strobe`，左边界 x=24，中心 y=218、232。白底当前点 `#1A1A1A`，黑底当前点 `#FFFFFF`，未选中点 `#6B6B6B`。闪屏页复用同一根对象，白帧和黑帧由运行时切换底色。
  - **提示胶囊**：`flashlight_hint` 位于 (109, 361)，尺寸 172×50，圆角 25，底色 `#262626`，默认隐藏。上箭头图标字体中没有，由 `scripts/generate_flashlight_chevron.py` 烘焙为 20×12 RGB565 小图，并按第 6b 批的 RGB565 取整办法预量化。表盘无衬线字体缺「滑」「闪」，提示文字改用 `notification_22`，字形比设计稿略粗、略大，用户已看对照页接受。
  - **待运行时（交 GPT）**：
    - 上滑进入闪屏页，下滑返回照明页。
    - 闪屏白帧、黑帧各 250 ms，每秒 2 个完整周期。进入闪屏页即开始，离开页面或熄屏时停止。
    - 切页时同步两颗页点的颜色。
    - 首次进入时短暂显示提示胶囊。
    - 保留现有的单击返回、亮度 100%、常亮和实验守卫逻辑。
    - 「首次进入」按开机后第一次还是按持久记录计，由收尾时决定。
  - **验证**：
    - 主机 CTest 105/105。`ui_apps` 新增断言：页点坐标和颜色、提示默认隐藏，以及胶囊的位置和尺寸。另外渲染首次进入、白帧和黑帧三张外观快照。
    - 照明页、白帧、黑帧与 R5 设计稿逐像素一致；首次进入页只有胶囊内文字不同。
    - 对照页本地文件 `artifacts/ui-batch7/compare.html`，用户已验收通过。
    - 主机按 RGB888 渲染时，箭头小图外圈与胶囊底差 6 级灰；设备上两者都量化为 RGB565 (4, 9, 4)，不会出现。
    - `scripts/Build.ps1` 编译 Product（`artifacts/product/20261209-212822-117/`）和 UI Demo（`artifacts/ui_demo/20261209-212952-727/`）均通过，未烧录。`main.bin` 分别为 3,189,632／2,834,596 B（各 +1,208 B）。未上板。
- <a id="ui-unify-batch8-20261209"></a>**第 8 批外观（12/09，分支 `codex/ui-unify-batch8-charging-c`）**　插入充电覆盖层按 R5 C 实现静止外观。本批由主会话修改 XML，用户用官方 Editor 导出。和第 7 批一样，流动动画按用户决定在 UI 完成后交 GPT 收尾。
  - **页面**：`charging_panel.xml` 删掉圆角环和闪电底框，改为以下元素：
    - 24 个分段 `charging_seg_0`～`23`，从左上角起顺时针，上、右、下、左各 6 段。横段 38×5，竖段 5×41。
    - 四个对称的 12×20、2 px 静态角标，颜色 `fg_muted`。
    - 闪电图片位于 (172, 66)。时间 `clock_80`，电量 `metric_56`，状态和提示用 `notification_22`。
    - 不再使用的 `legacy_rgb_00dfc0`、`legacy_rgb_163b38` 已删除。
  - **闪电**：`scripts/generate_charging_bolt.py` 按 R5 稿量出的七点轮廓，在黑底上超采样烘焙两张 50×62 RGB565 图（成功绿和危险红）。与设计稿轮廓的 IoU 为 96.5%。
  - **运行时**：`charging_view.c` 删除了逐帧画环的 `draw_progress`，改为调用 `wristflow_charging_view_lit_segments()` 计算点亮段数并给分段上色。
    - 计数规则：电量有效时四舍五入，1%–2% 至少亮 1 段；有效 FULL 亮 24 段；异常或电量无效亮 0 段。
    - 异常时换红色闪电，状态字变红。
    - 未校时时钟留空。
    - 契约已同步，见 [CHARGING-UI](CHARGING-UI.md#charging-c-20261209)。
  - **字体**：表盘字体缺「满」「异」「估」「算」，状态和提示两行继续用 22 px 消息字体，设计稿为 24／20 px。用户已看对照页接受。
  - **待运行时（交 GPT）**：
    - 按 12/09 已确认规则实现充电中流动。
    - 同步修改契约中的「画面本身无定时动画」。
    - 测量亮屏耗电和 `wf_bench`。
  - **验证**：
    - 主机 CTest 105/105。`charging_ui` 改为断言以下内容：
      - 24 段的位置；
      - 0/1/25/50/59/99% 分别点亮 0/1/6/12/14/24 段，且亮段从第 0 段起连续；
      - FULL 全亮，失效时全暗；
      - 异常时用红色闪电和红色状态字；
      - 未校时时钟留空。
    - 四张状态快照与 R5 稿对照：边框只有角标对称化造成的 1 px 差异，文字位置一致，字形略有不同。
    - 对照页本地文件 `artifacts/ui-batch8/compare.html`，用户已验收通过。
    - `scripts/Build.ps1` 编译 Product（`artifacts/product/20261209-214127-443/`）和 UI Demo（`artifacts/ui_demo/20261209-214301-874/`）均通过，未烧录。`main.bin` 分别为 3,206,080／2,847,100 B（+16,448／+12,504 B），主要是两张未压缩的闪电图。
    - 未上板。
- **性能口径**　统一过程中凡改动大圆角卡片、运行时弧线或图标绘制的批次，沿用 `wf_bench` 同条件 A/B 口径验收。现有已知最慢处是首页活力半高卡横滑，约 27.8 FPS。

<a id="ui-4-8-20261209"></a>
## UI-4～UI-8 实现（12/09 起）

八批统一完成后，用户要求以目标模式连续完成 UI-4～UI-8。每批由主会话改 XML，用户用官方 Editor 导出，然后用对照页验收外观。原 12/03 的 R2／P1 样张目录已不在本机，依据为 `artifacts/ui-redesign-review-20261208/` 中的 12/08 选样截图和本文档的文字决定。

- <a id="ui-4-breathing-20261209"></a>**UI-4 呼吸（分支 `codex/ui-4-breathing`）**
  - **涟漪**：`scripts/generate_breathing_ripple.py` 在黑底上烘焙一张 220×220 RGB565 图片，三道闭合涟漪带 3 次和 5 次谐波起伏。三道由内到外为：
    - `#4B9AAF`，7 px；
    - `#2F6778`，4 px；
    - `#1D434F`，2.5 px。
  - **图片格式**：文件名不在 EZIP 匹配规则内，保持未压缩 96,800 B，以便运行时缩放。
  - **组件**：`breathing_ring` 由三层 `lv_arc` 改为一个居中对齐的 `lv_image`。首页以缩放值 209 显示为 180 px。
  - **运行时**：训练环沿用原 smoothstep 尺寸 140–220 px，用 `lv_image_set_scale` 缩放到对应尺寸，并保留 10-12 用户决定的旋转（吸气顺时针、呼气逆时针，每段一圈）。
    - 一度误删旋转，读到 [BREATHING](BREATHING.md#ui-4-20261209) 的旧决定后已恢复，用户已知情。
    - 注意：`inner_align="stretch"` 时 LVGL 会把旋转强制为 0，所以改用居中对齐，自行计算缩放值。
  - **页面**：
    - 页头加返回箭头。
    - 开始、完成为 `bg_surface_subtle` 胶囊，带按下态。
    - 时长确认和重新开始为 `accent_system`，结束为柔和灰底白图标。
    - 页点未选中为 `fg_muted`。
    - 结果页依次为 UI-3 呼吸菜单图标、「训练完成」，以及训练前、训练后、时长三行，标签灰色居左，值居右。
    - 新图里的训练倒计时和暂停键不采用（12/08 决定沿用现有交互）。
  - **清理**：删除 10 个只被呼吸页使用的 `legacy_rgb_*`：`0065ff`、`58e7ff`、`252525`、`164e80`、`444444`、`ff714d`、`00cabf`、`143d63`、`60656c`、`f43f8d`。
  - **验证**：
    - 主机 CTest 105/105。`breathing_ui` 的旋转断言改为读取图片旋转值，原有的 359／0 边界和连续性断言不变，另加缩放值与尺寸一致的断言。
    - 对照页本地文件 `artifacts/ui-4/compare.html`。
    - `scripts/Build.ps1` 编译 Product（`artifacts/product/20261209-220140-122/`）和 UI Demo（`artifacts/ui_demo/20261209-220259-353/`）均通过，未烧录。`main.bin` 分别为 3,302,592／2,943,620 B（+96,512／+96,520 B），几乎全是未压缩的涟漪图。若需省 Flash，可在上板确认 EZIP 能缩放、旋转后改用 EZIP。未上板。
    - 真机需用 `wf_bench` 测涟漪图片每帧缩放加旋转的帧率。

- <a id="ui-5-compass-20261209"></a>**UI-5 指南针（分支 `codex/ui-5-compass`）**
  - **页面**：`screen_compass.xml` 改为页头（返回、标题、时间）加 `compass_dial`。`compass_dial` 内依次是：
    - 342×52 的 `compass_tape`；
    - 中央红色 `compass_index`（`fg_danger`）；
    - 56 px 度数和 `title_24` 灰色方位；
    - 无数据标题 `compass_unavailable`（表盘字体缺「读」，用 `notification_22`）和原因 `compass_status`；
    - 底部未校准提示。
    校准面板未改。
  - **运行时**：`compass_view.c` 在 `compass_tape` 的绘制事件中按航向画线和标签：4 px／度，±42°，每 5° 一个刻度，15° 处为长刻度；30° 的倍数标数字，45° 的倍数标字母。航向存在 tape 的用户数据中（航向加 1，0 表示未知）。新增 `wristflow_compass_clock()`，设备时间无效时隐藏页头时间。
  - **清理**：删除旧的双弧环、北向弧、两张指针和旋转的 N/E/S/W 标签，以及 `legacy_rgb_b9ddff`、`56595e`、`ff354f`、`71b9ff`。不再引用的 `compass_pointer` 图片、声明和生成脚本中的对应输出也一并删除。[COMPASS](COMPASS.md#ui-5-20261209) 已同步。
  - **验证**：
    - 主机 CTest 105/105。`compass_ui` 改为断言：14 个航向下 tape 存储的航向值、中央指示显示、无数据时度数和指示隐藏且显示「暂时无法读取方向」。
    - 对照页本地文件 `artifacts/ui-5/compare.html`。
    - `scripts/Build.ps1` 编译 Product（`artifacts/product/20261209-221238-945/`）和 UI Demo（`artifacts/ui_demo/20261209-221417-583/`）均通过，未烧录。`main.bin` 分别为 3,299,240／2,940,252 B，比 UI-4 各少约 3.4 KB。未上板。

- <a id="ui-6-2048-20261209"></a>**UI-6 2048（分支 `codex/ui-6-2048`）**
  - **方块**：按 12/03 品牌青明度阶梯和 12/08 旧图数字选样取色。
    - 空格为 `bg_surface_subtle`。
    - 2→2048 为 `game_tile_2`…`game_tile_2048`（`#1B5F5C` → `#52EBD6`），更大的数共用 `game_tile_max` `#8CF3E4`。
    - 2–16 白字，32 起深色字 `game_digit_dark` `#0B2523`。
    - 三位数以内用 `value_36`，四位数以上用 `title_24`。
    - 字重仍为 Regular，遵守 [UI-1 决定](#ui-1-bold-samples-r2)。若要旧图那样的粗体，可在 UI-8 引入粗体字库后另行决定。
  - **页头与结束态**：
    - 「重来」为 `bg_surface_subtle` 胶囊、`game_teal` 字。得分白字，最高灰字。
    - 确认、达成、结束三种提示不再整屏压暗，改为底部 366×202 不透明面板 `bg_surface`，比空格方块深，叠在棋盘上能分清边界。
    - 「返回／继续」柔和灰，「重来」青底深字。
    - 交互、动画、计分和触摸契约不变。
  - **清理**：删除 18 个只由 2048 使用的 `legacy_rgb_*`。菜单图标沿用 UI-3 砂金色。
  - **验证**：
    - 用户官方导出两次。第二次把面板从 `bg_surface_subtle` 改为 `bg_surface`，因为第一次面板与空格同色。
    - 主机 CTest 105/105。`game_2048_ui` 新增断言：阶梯首末级、32 深色数字、面板不透明、整屏不压暗。
    - 对照页本地文件 `artifacts/ui-6/compare.html`。
    - `scripts/Build.ps1` 编译 Product（`artifacts/product/20261209-222518-842/`）和 UI Demo（`artifacts/ui_demo/20261209-222655-015/`）均通过，未烧录。`main.bin` 分别为 3,300,112／2,941,124 B，比 UI-5 各增 872 B。未上板。

- <a id="ui-7-small-fixes-20261209"></a>**UI-7 已确认小修（分支 `codex/ui-7-small-fixes`）**　「其余已确认小修」没有逐条清单。主会话核对规范和代码后列出三项候选，用户 12/09 全部选中。
  - **页头时间**：按 12/03 页头规则，设备时间无效时隐藏，不再显示 `--:--`。
    - 新增 `ui/runtime/header_clock.h` 的 `wristflow_header_clock()`，呼吸、倒计时、闹钟、秒表、设置、活力、天气四页、电池、控制中心状态行和指南针统一调用。
    - `wristflow_weather_screen_set_time()` 改为接收快照。
    - 表盘、息屏、长续航和插入充电的大时间沿用各自规则。
    - [电池页](BATTERY-PAGE.md)、[天气](WEATHER-UI.md)原有 `--:--` 契约已标注被取代。
  - **过渡色**：最后 22 个 `legacy_rgb_*` 按用途改名，色值不变。
    - 示例卡用 `card_cyan`／`card_pink` 及其字色；菜单预览色用 `menu_tint_*`；另有 `thumbnail_border`、`grab_handle`、`calibration_text` 等。
    - `globals.xml` 已无过渡色。
  - **表盘充电色**：扩散、简洁表盘的电量字，充电中／已满由 `#00DFC0` 改为 `status_success`，异常由 `#F87171` 改为 `fg_danger`，与充电页、电池页一致。
  - **验证**：
    - 用户官方导出一次，主机 CTest 105/105。闹钟、电池、活力、天气四个测试改为断言页头时间隐藏。
    - 与 `433937c` 的 299 张主机快照逐像素对比：仅 26 张变化，均在右上角页头时间区（x 328–366，y 33–55）及扩散表盘电量字；过渡色改名零像素变化。
    - 对照页本地文件 `artifacts/ui-7/compare.html`。
    - `scripts/Build.ps1` 编译 Product（`artifacts/product/20261209-224847-964/`）和 UI Demo（`artifacts/ui_demo/20261209-225033-077/`）均通过，未烧录。`main.bin` 分别为 3,300,528／2,941,532 B，比 UI-6 各增 416／408 B。未上板。

- <a id="ui-8a-large-face-20261209"></a>**UI-8a 大字表盘**
  - 用户决定移除「扩散」，由「大字」作为默认表盘。已保存的扩散选择迁移到大字，简洁表盘的编码与选择保留。息屏新增「跟随表盘」的决定、以及「栈」使用青绿的决定，分别留给 UI-8b／UI-8c。
  - 「大字」使用系统蓝、216 px Noto Sans SC Bold 700、上下两排 24 小时制数字和日历行。未校时时显示两排 `--` 并隐藏日期。日期与倒计时提示错开。选择器显示两排 80 px 缩略数字，「大字」标题复用消息字体中的字形。
  - 旧扩散图片的原稿和历史导出留作历史证据，当前官方源清单和 SCons 构建均不链接。可选资源探针的图像档位改验现有 88 px EZIP 菜单图标，并保留通知字体、缩略图、退出与超时检查。
  - 官方 Editor 2.0.1、LVGL 9.4.0 导出／预览编译成功。主机 `ctest --test-dir artifacts/ui-8a/host --output-on-failure -j 6` 105/105，核对旧设置迁移、24 小时制、2026-12-08 10:08 日期、未校时、选择器与倒计时提示。主机渲染检查确认两排数字与日期不重叠、不裁切。
  - `scripts/Build.ps1` 构建 Product（`artifacts/product/20261209-231759-599/`）及 UI Demo（`artifacts/ui_demo/20261209-231927-708/`）通过，`main.bin` 分别为 3,301,856／2,942,812 B，比 UI-7 分别增 1,328／1,280 B。未上板。
  - 全页面新旧审阅网页位于主工作树 `artifacts/ui-full-comparison-20261209/index.html`。用 `583ee63`（含 UI-3）与当前候选配对，含独立采集的插入充电覆盖层。共 312 个条目，其中 305 个双侧对照。Chromium 验证分类、搜索、筛选、拖动对比与窄屏布局。
  - 用户查看总览后确认其它外观，要求控制中心左上电池轮廓恢复旧形状。恢复 6 px 圆角后官方重新导出，`navigation_control_center` 主机快照仅在电池框的 68×28 px 区域变化，框及小端子与 `583ee63` 逐像素一致。完整 CTest 105/105。[控制中心](CONTROL-CENTER.md)
  - 恢复轮廓后，两目标均用 `scripts/Build.ps1` 重新构建通过。Product 构建记录为 `artifacts/product/20261209-233559-453/result.json`，UI Demo 为 `artifacts/ui_demo/20261209-233719-778/result.json`。Product 候选 `2026120903` 已签名，正文 3,301,856 B，离线安装校验通过（`artifacts/ui-8a/plan-2026120903.json`）。真机安装、触摸和显示验收待现场窗口。

- <a id="ui-8b-aod-follow-20261210"></a>**UI-8b 跟随表盘与大字息屏**
  - 按 12/09 用户决定，默认息屏样式改为「跟随表盘／居中数字／左上数字」三项。新装默认跟随。「大字」使用自带描边息屏，简洁表盘没有自带样式，跟随时回退居中。已保存的居中、左上选择不变。[AOD 专题](AOD.md#aod-follow-20261210)
  - 设置记录升 v13，byte9 的 bit1–2 保存样式，新增值 2 为跟随。早于 v11 的记录取新默认。旧固件不认 v13，回退旧槽时设置恢复默认。[设置专题](PRODUCT-SETTINGS.md#automatic-brightness-20261024)
  - LVGL 的文字描边只支持矢量字库，位图字库不能用。`scripts/generate_display_outline_font.py` 用 skia-pathops 0.9.2 给大字 Bold 字形描边，生成 `WristFlowDisplay-Outline.ttf`（10 字体单位，216 px 约 2 px）和 `WristFlowDisplay-OutlineThumb.ttf`（18 单位，80 px 约 1.5 px）。官方 Editor 导出为 `display_outline_216`／`display_outline_80`，4 bpp。
  - 大字息屏两排数字与主表盘同位，日期沿用主表盘位置和 `body_20`。未校时显示两排短横线并隐藏日期。描边和日期用 `fg_secondary`（#A3A3A3），比选样的约 #5A5A5A 亮，原因是息屏只有 8% 亮度。颜色与线宽待用户看图和上板确认。
  - 驻留改按解析后的画面工作，只有左上数字请求电量。串口日志增加 `layout=` 字段。
  - 官方 Editor 导出两次，第二次把缩略图两排数字下移，避开日期。主机 `ctest --test-dir artifacts/ui-8b/host --output-on-failure -j 6` 105/105，覆盖 v13 编解码、旧版本迁移、三槽拖动与应用、跟随缩略图、大字息屏与未校时。与 UI-8a 的 300 张快照逐像素比较，只有选择器首屏 1 张变化，另新增 3 张。
  - `scripts/Build.ps1` 构建 Product（`artifacts/product/20261210-140338-000/`）和 UI Demo（`artifacts/ui_demo/20261210-140605-013/`）通过。`main.bin` 分别为 3,410,920／3,050,996 B，比 UI-8a 分别增 109,064／108,184 B，主要是 216 px 描边字库。未烧录，未上板。对照页为本机 `artifacts/ui-8b/compare.html`，用户 12/10 验收通过，描边保持 #A3A3A3，真机亮度随下次上板查看。

<a id="ui-3-icon-samples-20261203"></a>
### UI-3 首批图标样张（12/03，历史）

活力指标、站立、步数、电池和血氧沿用 r2 分色，分别以阶梯柱、立姿人物、双足迹、电池外框与触点、带 O₂ 的水滴区分轮廓。常态圆底为 `#1A1A1A`，按下态试用 `#303030`。按设计审阅尺寸绘制列表 56 px 和三列 88 px，分别在现有 80／100 px 图标槽中居中。用 390×450 px 黑底画面对照 r2 原样、重绘常态和按下态，并附 56 px 灰度对照。

本机样张目录为 `D:/MY_Desk/project/wristflow-ui/artifacts/ui-3-icons-c/`。`comparison.png` 为总览，`list-56.png`、`grid-88.png` 为布局对照，`shapes-56.png` 为灰度对照。六张 PNG 两次生成逐字节一致。样张绘制使用本机 `draw.py`，制图数据和图像仅保存在本机。

<a id="ui-3-icon-samples-20261204"></a>
### UI-3 第二轮图标样张（12/04，历史）

- 用户反馈首批细描边和缩小的符号在 56 px 下难辨，双足迹和 O₂ 水滴尤为明显。活力指标和血氧的反馈指向功能识别。第二轮自行绘制，回到大块实心，最长边约占圆底直径 55–60%。通用功能用具象符号，抽象功能用页面主图形作缩略。站立试画「从椅子起身」与「直立＋向上箭头」，前者暂用于主对照。步数用单个带鞋跟的足印，电池用带触点和余量缺口的实心外形，血氧用带镂空 O₂ 的实心水滴。沿用 C 版黑底、`#1A1A1A` 圆底及分色，按下态继续试用 `#303030`。
- 活力指标样张采用同心四环。当前总览有三道半环，站立另有指标卡。样张由外到内采用卡路里橙 `#F97316`、步数黄 `#E2DB48`、站立青绿 `#10D6B0`、中高强度活动蓝 `#38BDF8`。橙、黄、蓝取现有进度环的前景色，青绿取 `activity_standing` 的卡片强调色补成第四环。[进度环样式](../ui/xml/components/activity_rings.xml) · [站立指标卡](../ui/xml/screens/screen_activity.xml) · [令牌色值](../ui/xml/globals.xml)
- 本机样张位于 `D:/MY_Desk/project/wristflow-ui/artifacts/ui-3-icons-r2/`。`list-56.png`、`grid-88.png` 各并排放置三张 390×450 px 原尺寸黑底画面，依次为 r2 原样、首批重绘、第二轮样张。另有含按下态的总览 `comparison.png`、56 px 灰度对照 `shapes-56.png`、站立候选 `standing-variants.png`。Python 3.13.14 与 Pillow 13.0.0 下，在样张目录执行 `python -B draw.py`，再执行 `python -B draw.py --verify` 重绘，五张 PNG 逐字节相同，摘要见 `checksums.txt`。用户看图决定见下节。

<a id="ui-3-icon-samples-r3"></a>
### UI-3 第三轮合并样张与用户决定（12/04）

- **已决定的造型**　用户看过第二轮后，选定活力指标为三道同心全环。环数、外内顺序和配色对应活力页的三道半环：卡路里 `accent_orange`、步数 `legacy_rgb_e2db48`、中高强度 `accent_blue`。第三轮用连续整环和均匀留缝，使 56 px 下三环易分辨。站立沿用 r2 直立人形，步数用 r2 单足印，电池用 r2 三格造型，血氧用 r2 镂空 O₂ 水滴。第二轮四环及站立 A／B 候选均未采用。[活力页环样式](../ui/xml/components/activity_rings.xml) · [页面色值](../ui/xml/globals.xml)
- **重绘与像素差异**　r2 图标集的生成记录指向 PNG。依据 `R2-3-icons-C.png` 的符号轮廓、边缘覆盖和镂空重绘四图，按分色表填实色，统一使用 C 版 `#1A1A1A` 圆底和纯黑背景。与同尺寸的 r2 原图裁片相比，符号轮廓的交并比为 98.29–99.90%，整块 RGB 每通道平均绝对差为 4.48–5.45（0–255）。差异包括均色、统一圆底和抗锯齿，逐项见 `pixel-diff.csv`。
- **样张**　本机目录 `D:/MY_Desk/project/wristflow-ui/artifacts/ui-3-icons-r3/`。`comparison.png` 对照两种尺寸并附 `#303030` 按下态一行。`list-56.png`、`grid-88.png` 各并排放两张 390×450 px 原尺寸黑底画面，`shapes-56.png` 为灰度对照。用 Python 3.13.14、Pillow 13.0.0 执行 `python -B draw.py` 和 `python -B draw.py --verify`，四张 PNG 两次生成逐字节一致，摘要见 `checksums.txt`。本轮之后的决定见下节。

<a id="ui-3-icon-samples-r4"></a>
### UI-3 第四轮活力指标样张（12/04，历史）

- **已确认**　用户看过第三轮后确认按下态圆底 `#303030`，站立、步数、电池、血氧保持第三轮重绘。活力指标改用页面式三道上半环，第三轮全环未采用。卡路里橙、步数黄、中高强度蓝由外到内排列，圆头进度各不相同，仅作示意。暗底轨沿用 `legacy_rgb_492819`、`legacy_rgb_3d3b1a`、`legacy_rgb_163847`。半环组向下移动弧心以实现视觉居中，组宽约为圆底直径的 59–60%。[活力页环样式](../ui/xml/components/activity_rings.xml) · [页面色值](../ui/xml/globals.xml)
- **变体**　A 等粗，进度 82%／57%／36%。B 外环最粗，进度 72%／48%／83%。C 细环宽间距，进度 48%／84%／64%。整屏样张使用 A。用户后续选定 A 并要求放大，见下节。
- **样张**　本机目录 `D:/MY_Desk/project/wristflow-ui/artifacts/ui-3-icons-r4/`。`comparison.png` 并排展示 r2 原样、第三轮全环和三种半环，保留 56／88 px 原尺寸。`list-56.png` 与 `grid-88.png` 为 390×450 px 黑底画面，其余四个图标直接复用第三轮同尺寸像素。Python 3.13.14 与 Pillow 13.0.0 下执行 `python -B draw.py` 和 `python -B draw.py --verify`，三张 PNG 两次生成逐字节一致，摘要见 `checksums.txt`。

<a id="ui-3-icon-samples-r5"></a>
### UI-3 第五轮活力指标放大样张（12/04，用户已确认）

- **用户已确认首批五个**　12/04 用户看过合排后回复「图标可以」。活力指标定稿为约占圆底 69% 的 A 等粗半环放大版，示意进度由外到内为 82%／57%／36%。站立、步数、电池、血氧定稿为 r2 原样重绘。按下态圆底采用已确认的 `#303030`。
- 以图形 50% 覆盖边缘量测，56 px 活力指标组宽 38.58 px（68.89%），每环约粗 3.77 px。88 px 组宽 60.70 px（68.98%），每环约粗 5.93 px。圆头、环间距比例、页面前景色及暗底轨沿用 A。
- 本机目录 `D:/MY_Desk/project/wristflow-ui/artifacts/ui-3-icons-r5/`。`comparison.png` 对照两种原尺寸，`list-56.png` 与 `grid-88.png` 为使用放大版的 390×450 px 五图合排，其余四个图标直接复用第四轮像素。Python 3.13.14 与 Pillow 13.0.0 下执行 `python -B draw.py` 和 `python -B draw.py --verify`，三张 PNG 两次生成逐字节一致，摘要见 `checksums.txt`。

<a id="ui-3-icon-samples-20"></a>
### UI-3 二十图合排样张（12/04，初版）

- 首批已确认的五图直接复用第五轮两个尺寸的像素。其余十五图中，十三图按 r2 原样的轮廓和镂空重绘，符号最长边目标约为圆底的 58%。呼吸训练改用 W2 四道闭合涟漪，从内到外由粗亮到细暗，呼应首页与训练页中央的呼吸环。2048 将 r2 的四方块改为棋盘缩略，示意 `2／2／4／空格`，让它与通用网格区分，应用图标仍用分色表的砂金色。[呼吸首页](../ui/xml/components/breathing_home.xml) · [呼吸训练页](../ui/xml/components/breathing_training.xml) · [2048 棋盘](../ui/xml/screens/screen_game_2048.xml)
- 压力页目前是占位，r2 仪表暂以指针位置表达压力等级。表盘保留带表带的腕表轮廓，对应表盘预览入口。中高强度活动保留跑动人形，突出活动强度，现有卡片以分钟读数呈现。卡路里沿用详情卡的火焰隐喻。指南针保留 r2 航向带与固定指示，呼应已确认的 UI-5 页面方向。多色半环与站立绿人形已自然区分。步数青绿和电池绿在合排中仍接近，灰度下也可用斜足印和横向三格轮廓区分，此轮沿用两者已确认的颜色。[健康卡片](../ui/xml/screens/screen_product_health.xml) · [表盘预览](../ui/xml/screens/screen_face_picker.xml) · [活力详情](../ui/xml/screens/screen_activity.xml)
- 本机目录 `D:/MY_Desk/project/wristflow-ui/artifacts/ui-3-icons-20/`。`overview.png` 标注全部二十图的沿用或改款，改款附 r2 原样，另有按下态一行。`shapes-56.png` 为灰度对照。390×450 px 的 `list-56-01` 至 `04` 和 `grid-88-01` 至 `02` 按 Product 菜单顺序展示十四项。带 `other` 的两张列表和一张三列图单独展示设置中的表盘与电池，以及四项活力卡片入口。Python 3.13.14 与 Pillow 13.0.0 下执行 `python -B draw.py` 和 `python -B draw.py --verify`，十一张 PNG 两次生成逐字节一致，摘要见 `checksums.txt`。本轮验证为静态样张。[应用注册顺序](../ui/runtime/app_registry.c) · [Product 菜单筛选](../ui/runtime/apps.c)

<a id="ui-3-icon-samples-20b"></a>
### UI-3 指南针与呼吸训练图标修订（12/04，历史）

- 用户看图后指出 r2 的短刻度和小三角难以辨认指南针。改用通用的圆盘和双色菱形针，符号色仍为 `#4878DA`，直径约为圆底的 59%。A 用实心蓝盘和深色菱形镂空，B 用粗蓝圆环和独立的实心双色指针。合排暂用 B，56 px 下圆环与指针间有明确留白，两端用蓝色和中性灰分辨。该决定只涉及图标样张，UI-5 页面方向见上文。
- 这一轮按反馈将呼吸训练涟漪减到三道并加粗，采用平滑闭合圆环，由内到外由粗亮到细暗，最亮环为 `#4B9AAF`。用户看图后的决定见下节。
- 本机目录 `D:/MY_Desk/project/wristflow-ui/artifacts/ui-3-icons-20b/`。`focus.png` 按 56／88 px 对照指南针 r2、A、B 和呼吸前后两稿，`overview.png` 为更新后的总览，列表与三列仍按 Product 菜单顺序分屏。Python 3.13.14 与 Pillow 13.0.0 下执行 `python -B draw.py` 和 `python -B draw.py --verify`，十一张 PNG 两次生成逐字节一致，摘要见 `checksums.txt`。

<a id="ui-3-icon-samples-20c"></a>
### UI-3 二十个图标与按下态定稿（12/04，用户已确认）

- **用户已确认二十图**　沿用 r2 重绘的十六图为倒计时、秒表、心率、表盘、电池、手电筒、设置、血氧、压力、步数、站立、卡路里、中高强度活动、天气、睡眠、闹钟。另外确认活力指标 A 半环放大版、指南针 B 原样（粗蓝圆环与斜向蓝灰双色菱形针）、2048 数字棋盘缩略以及呼吸训练三道加粗水波版。常态圆底 `#1A1A1A`，按下态圆底 `#303030` 均已确认。
- **呼吸训练定稿**　采用三道加粗的闭合水波涟漪，沿用 W2 水波动画方向的轮廓起伏，由内到外由粗亮到细暗。其余十九图沿用上一轮像素。
- 样张仅存于本机 `D:/MY_Desk/project/wristflow-ui/artifacts/ui-3-icons-20c/`。`focus.png` 按 56／88 px 对照四道水波、三道平滑加粗和已选的三道水波加粗。`overview.png` 为定稿总览，列表和三列合排延续 Product 菜单顺序。以 Python 3.13.14、Pillow 13.0.0 执行 `python -B draw.py` 与 `python -B draw.py --verify`，十一张 PNG 两次生成逐字节一致，摘要见 `checksums.txt`。定稿为静态样张，EZIP 烘焙和性能验收进入后续实现批次。[菜单热点与验收入口](BUILD.md#render-menu-round-fill-20261203)

<a id="ui-3-icon-host-preparation"></a>
### UI-3 菜单实现（12/05）

- [生成入口](../scripts/generate_menu_icons.py) 从仓库内的灰度轮廓、数字覆盖图和绘图几何生成 RGB PNG。默认生成 Product 菜单十四项，`--all-icons` 另含设置与活力入口六项。抗锯齿和圆底随图烘焙。导入来源及 SHA-256 见 [sources.json](../scripts/data/menu-icons/sources.json)。用定稿 `overview.png` 的对应位置裁片逐像素校对，40 张常态和可直接核对的 4 张按下态全部一致。其余按下态按相同造型规则用新圆底色重绘，镂空和与圆底相邻的抗锯齿也随之更新。
- **用户决定采用独立烘焙按下态。** 源图圆底按定稿使用 `#303030`，符号实色不变。24／255 白色圆形叠加也能把源图圆底由 RGB 26 提到 48，但会提亮符号并压低饱和度。RGB565 模型中 56 px 呼吸图标与烘焙版相差 960 像素，最大单通道差 25／255。两套原尺寸按下态图较叠加方案增加 39,172 B 离线 EZIP 载荷。链接后按下态资源节为 40,974 B，Product 整体净增 80,560 B。两种状态都只提交一张同尺寸图。[Flash 与主机叠加成本](FLASH-CAPACITY.md#ui-3-ezip-host-preparation)
- 本机 `D:/MY_Desk/project/wristflow-ui/artifacts/ui-3-icons-host/` 下的 `{56,88}-{top,tail}-pressed-comparison.png` 从左到右并排展示常态、圆形叠加和独立烘焙。每块离线合排为 390×450 px。实际 LVGL 快照位于其 `lvgl-snapshots/` 子目录，分别展示列表、三列各自的常态、按下、拖动取消和尾部。定稿裁片校验 `pixel-verification.json` 和离线对照脚本 `compare.py` 保存在父目录。
- 官方 Editor 的 RGB565 转换保留所有纯黑像素。56 份输出按位扩展到 RGB888 后，相对源图最大单通道差为 8／255。常态和按下态平坦圆底在主机约为 `#181818`／`#292C29`。EZIP 以这份官方导出像素为输入。[导出与验证](BUILD.md#ui-3-editor-handoff)

<a id="external-ui-references"></a>
## 外部参考与许可

用户在 12/03 看过 Helios、OSW Faces、InfiniTime、AsteroidOS、ZSWatch 与 Wear OS 的截图，仍觉得红米 Watch 4 的画面最简洁。继续优化 WristFlow 自有克制风格，沿用纯黑底与现有色彩和排版方向。外部资源用于比较布局密度、AOD 描边、刻度对比和通用图标轮廓。商业表盘和品牌素材仅用于观察。外部截图、预览、源文件和字体原件留在本机。

| 参考 | 许可边界 | WristFlow 用法 |
|---|---|---|
| [Helios UI](https://github.com/fbiego/helios_ui) 与 [Helios SF32](https://github.com/fbiego/helios-sf32) | 未查到明确的仓库级再分发许可 | 观察 390×450 圆角屏的布局密度、页面结构和表盘注册。 |
| [OSW Faces](https://github.com/fbiego/osw_faces) | 上游原创 XML 为 [MIT](https://github.com/fbiego/osw_faces/blob/master/LICENSE)，随附资产须单独核对 | 参考时间、日期及小指标槽位与绑定组织。 |
| [InfiniTime 表盘](https://github.com/InfiniTimeOrg/InfiniTime/blob/main/doc/gettingStarted/Watchfaces.md) 与 [ZSWatch](https://github.com/ZSWatch/ZSWatch) | GPL-3.0 | 观察表盘主读数、应用菜单和附加信息的层级。 |
| [AsteroidOS 社区表盘](https://github.com/AsteroidOS/unofficial-watchfaces) | 社区素材逐件授权，Launcher 为 BSD 三条款并含 MIT 上游部分 | 观察表盘信息密度、刻度对比和状态层级。 |
| [Wear OS AOD](https://developer.android.com/training/wearables/always-on#recommendations_for_ambient_mode)、[表盘槽位](https://developer.android.com/training/wearables/wff/complications) 与 [watchOS HIG](https://developer.apple.com/design/human-interface-guidelines/always-on) | Wear OS 文档按 [Android 内容许可](https://developer.android.com/license) 默认 Apache-2.0，套件另核。Apple 公开指南用于观察 | 参考 AOD 保留时间锚点、减少发光面积、使用固定指标槽位的原则。 |
| [Tabler](https://tabler.io/icons)、[Lucide](https://lucide.dev/icons/) 与 [Phosphor](https://github.com/phosphor-icons/core) | [Tabler MIT](https://github.com/tabler/tabler-icons/blob/main/LICENSE)、[Lucide ISC 与 Feather 派生项 MIT](https://github.com/lucide-icons/lucide/blob/main/LICENSE)、[Phosphor MIT](https://github.com/phosphor-icons/core/blob/main/LICENSE) | 对照通用符号的轮廓、线重和留白。C 版首批形状自行绘制。 |
| [LVGL 9.4 样式](https://github.com/lvgl/lvgl/blob/v9.4.0/examples/styles/lv_example_style_1.c) 与 [SiFli EZIP](https://docs.sifli.com/projects/sdk/latest/en/sf32lb52x/example/multimedia/lvgl/ezip_v9/README.html) | [LVGL MIT](https://github.com/lvgl/lvgl/blob/v9.4.0/LICENCE.txt)、[锁定 SDK 源码 Apache-2.0](https://github.com/OpenSiFli/SiFli-SDK/blob/421126d9/LICENSE) | 工程上参考局部控件样式、按下态和 RGB565 资源路径。 |

<a id="prism-closeout-20261203"></a>
## 12/03 棱镜试样收尾

用户在七轮试样后决定放弃棱镜折射风格的扩散改版，原话是「一的顶太平了，容易和 7 混，8 的顶有点突」「2 的底部不平是个问题」「感觉这效果都不行，也许放弃这个风格的表盘才是比较合理的，我们做不出那个效果」。主会话判断，几何量测已足以支持试样，差距主要来自参考表盘为折射专门设计的数字字形。通用字体在相同投影下仍有辨识度和笔画形状问题，重做整套字形的投入与收益不成正比。早期方向图 `r2/R2-1-prism-D3-expand-2.png` 留作历史参考。棱镜样张 PR 已关闭，未合并，分支 `codex/ui-prism-samples` 停在 `dbd41f2`，仅供追溯。[PR #307](https://github.com/e-n-ye/wristflow/pull/307)

- 将 1–12 点照片的屏幕直边延长至四角，用四点单应变换校正到 390×450 px，再以灰度提取轮廓、估计条界并反投影拟合。后期样张统一采用固定五条窗，屏幕接缝中心约 x=65／130／262／326 px，净缝 2 px。圆弧与直笔／两位数使用两组变换。十二张统一仿射拟合的平均轮廓差为 6.84 px，角点扰动的坐标误差 90 分位约 3–4 px。照片只量几何，原图和含照片的对照图均留在本机。[第六轮量测表和误差](https://github.com/e-n-ye/wristflow/blob/dbd41f2f9b970c4aaae9850c6f33ec85ce4c916e/docs/evidence/2026-12-03-prism-project-hours.md)
- 已交付离线样张，现用 13 张小时图保持原样。生成入口保存在样张分支的 `scripts/Generate-Ui-Assets.py`，棱镜生成在 `scripts/Generate-Diffusion.py`，第七轮字体对照在 `scripts/Generate-Prism-Font-Samples.py`。[归档脚本](https://github.com/e-n-ye/wristflow/tree/dbd41f2f9b970c4aaae9850c6f33ec85ce4c916e/scripts) · [第五轮量测与复现](https://github.com/e-n-ye/wristflow/blob/dbd41f2f9b970c4aaae9850c6f33ec85ce4c916e/docs/evidence/2026-12-03-prism-fit.md)
- 第七轮候选为 Manrope 4.505、DM Sans 4.004 和 Urbanist 1.303，均为 SIL OFL 1.1，允许随软件嵌入和再分发，分发时保留版权与许可。字体和许可原件保存在本机样张工作树的 `artifacts/ui-2-prism-r7-fonts/`。[版本、上游链接与复现](https://github.com/e-n-ye/wristflow/blob/dbd41f2f9b970c4aaae9850c6f33ec85ce4c916e/docs/evidence/2026-12-03-prism-font-candidates.md)
- 若以后重新立项，从样张分支的固定五条几何和量测记录接续，自绘专用数字字形，再按整套读数检查「1／7」区分、「2」的底边、「8」的顶弧与两位数字距。

各轮总览位于本机 `D:/MY_Desk/project/wristflow-ui/artifacts/`，路径相对该目录。

| 轮次 | 样张总览 |
|---|---|
| 1 | `ui-2-prism-samples/comparison.png` |
| 2 | `ui-2-prism-r2-pick/comparison.png` |
| 3 | `ui-2-prism-r3-pick/comparison.png` |
| 4 | `ui-2-prism-r4-pick/comparison.png` |
| 5 | `ui-2-prism-r5/samples/comparison.png` |
| 6 | `ui-2-prism-r6/review/comparison.png` |
| 7 | `ui-2-prism-r7/review/comparison.png` |

## 工程验证

- 使用锁定 SDK 的 LVGL 9.4.0，按 [工程地图](ENGINEERING-MAP.md#xml资源与生成输出)从官方 Editor 预览并导出。静态资源生成与 XML 导出各走已有入口。
- 对同名 LVGL 主机快照逐像素比较。UI-0 要求所有快照像素一致。Product 与 UI Demo 独立编译，使用 [Flash 账单](FLASH-CAPACITY.md#核算口径)记录链接后的变化。
- 真机用有线 A/B 安装器，在授权窗口由操作者看画面。相关 `wf_bench` 场景每侧三组，逐对比较，至少两组不差。UI-3 额外覆盖 `menu`、`menu-images`，按[菜单热点交接](BUILD.md#render-menu-round-fill-20261203)检查替换收益。

<a id="ui-1-bold-samples-20261203"></a>
### UI-1 粗体数字选样（12/03）

- **源码核对**　选样基于 `main@9b7deef`。候选为 Manrope 4.505 与 DM Sans 4.004，均实例化为 700 字重，DM Sans 使用 `opsz=18`。两款均为 SIL OFL 1.1，来源见[棱镜收尾](#prism-closeout-20261203)。子集为 `0123456789:%°~-./` 加空格，共 18 个码位。现有 WristFlowSans Regular 使用 555/1000 em 的等宽数字。Manrope 选用上游 `tnum`（1240/2000 em）。DM Sans 原字体的数字进位宽度不同，样张把进位统一为 707/1000 em，轮廓在各自扩展的进位内居中。候选字库和样张工具均保存在本机。
- **主机编译与快照**　GCC 15.2.0、锁定 SDK `421126d9` 的 LVGL 9.4.0 编译主机 UI 库及选样工具。两次运行的 33 张 390×450 快照逐字节一致。三套字体在 12 个试样字号上逐个检查 18 个码位与数字等宽，并遍历 1440 个 `HH:MM`，每款每字号的文本宽度均保持固定。简洁、2048、指南针使用现有页面，活力使用现有指标卡。「大字」和「栈」是选样用布局草样。14 px 的符号仍可区分，20–24 px 的百分号和小数点更容易看清。
- **排版边界**　「栈」的 342 px 时间区在 112 px 时，Manrope 和 DM Sans 分别占 314 和 344 px。正常对照统一使用 104 px，分别占 296 和 322 px。2048 的 74 px 方块在 24 px 时，两款候选的五位数字进位合计分别为 75 和 85 px。正常对照将候选五位数降到 20 px，分别占 60 和 70 px。现有 Regular 使用页面原字号。两组原字号压力样张也保留。
- **Flash 估算**　`lv_font_conv` 1.5.3 的 4bpp 无压缩 `.bin` 含字体数据表，逐字号字节数在 `font-report.json`。样张的通用字号 20／24／36／56／80 px 分别合计 30,056 B（Manrope）和 31,464 B（DM Sans）。另计「栈」104 px 的 25,860／27,300 B 和「大字」216 px 的 109,300／114,836 B。第一轮数据仅作历史对照，正式引入安排见第二轮选型。

本机证据位于 `D:/MY_Desk/project/wristflow-ui/artifacts/ui-1-bold/`。`comparison.png` 是六个场景的总览，`sheets/` 是原尺寸并排图、跳时图、小字号图与压力图。子集生成入口为 `prepare.py`，主机入口为 `render-host.sh`，测量与验证记录为 `metrics.csv`、`font-report.json`、`config.log`、`build.log` 与 `determinism.log`。

<a id="ui-1-bold-samples-r2"></a>
### UI-1 粗体数字第二轮选样与决定（12/03）

- **用户决定**　采用现有 WristFlowSans 同家族的 Noto Sans SC Bold 700，范围限于新表盘「大字」「栈」等的大号时间数字。现有表盘、指南针度数、活力大数值、2048 方块及其他应用数字继续使用 Regular。Medium、Manrope 与 DM Sans 淘汰。数字子集 TTF、字号声明及官方 LVGL Editor 导出都在 UI-8 按实际使用的码位和字号引入，届时检查显示并用 `flash_audit` 核计链接后的 Flash 增量。

- **用户反馈**　第一轮用户认为「现有 Regular 和 Manrope 700 好点，可能还是更喜欢现在的」，DM Sans 淘汰。第二轮五列顺序为现有 WristFlowSans Regular 400、同族 Noto Sans SC Medium 500／Bold 700、Manrope Bold 700／ExtraBold 800。
- **源码与许可**　现有 Regular 与本轮 Noto Sans SC 的字库版本均为 `2.004-H2`。锁定 SDK 提供 Regular，另从 Google Fonts 取可变字重原件及 SIL OFL 1.1 许可，原件 SHA-256 为 `a3041811a78c361b1de50f953c805e0244951c21c5bd412f7232ef0d899af0da`。Manrope 4.505 沿用第一轮原件，SHA-256 为 `3ae11c49db0455a3cc33e37d380f20fdb8c7f8b41dc07625c177e3d87a9d6ae6`，同为 SIL OFL 1.1。[固定版本 TTF](https://github.com/google/fonts/blob/a3ce071dcb9e6fee84b92523b8064a9eee8742ad/ofl/notosanssc/NotoSansSC%5Bwght%5D.ttf) · [OFL 1.1 许可](https://github.com/google/fonts/blob/a3ce071dcb9e6fee84b92523b8064a9eee8742ad/ofl/notosanssc/OFL.txt) · [Manrope 固定来源及许可](https://github.com/google/fonts/tree/a3ce071dcb9e6fee84b92523b8064a9eee8742ad/ofl/manrope)
- **主机编译和快照**　从 `main@9b7deef` 的主机 UI 库链接 GCC 15.2.0 选样工具，使用锁定 SDK `421126d9` 的 LVGL 9.4.0。五列各 13 个字号恰好覆盖 `0123456789:%°~-./` 加空格的 18 个码位。Regular／Noto 500／700 的默认数字等宽进位为 555／570／590／1000 em，两档 Manrope 均映射原生 `tnum` 为 1240／2000 em。每列每字号的 1440 个 `HH:MM` 宽度固定。`--:--` 沿用普通连字符，字串较短，「大字」用上下各两个连字符。两次运行的 265 张 LVGL 快照逐字节一致，「大字」150 张数字安全边与分行检查通过。
- **排版与估算**　「栈」112 px 的 `HH:MM` 宽 279／289／300／314／316 px，均放入 342 px 时间区。2048 在 74 px 方块内使用 24 px 时，五位数宽 65／70／70／75／75 px，正常样张中的 Manrope 五位数用 20 px，宽 60 px。`lv_font_conv` 1.5.3 生成的无压缩 4bpp `.bin` 含字体表，各字号字节数见 `font-report.json`。固定 80／112／128／140／216 px 的「大字」对照中，Regular 在 140／216 px 清晰，轮廓细、留白感强。

第二轮 18 码位、无压缩 4bpp 字库估算，单位为 B。表内字号用于对照，UI-8 的实际字号待布局确认。

| 字号（px） | Regular 400 | Noto 500 | Noto 700 | Manrope 700 | Manrope 800 |
|---:|---:|---:|---:|---:|---:|
| 14 | 840 | 864 | 872 | 824 | 844 |
| 20 | 1,380 | 1,404 | 1,476 | 1,304 | 1,328 |
| 24 | 1,812 | 1,840 | 1,984 | 1,764 | 1,796 |
| 32 | 2,948 | 2,984 | 3,208 | 2,896 | 2,944 |
| 36 | 3,600 | 3,716 | 3,980 | 3,496 | 3,528 |
| 48 | 6,088 | 6,256 | 6,636 | 5,916 | 6,028 |
| 56 | 8,104 | 8,364 | 8,936 | 7,912 | 8,092 |
| 80 | 16,048 | 16,644 | 17,612 | 15,580 | 15,968 |
| 104 | 26,544 | 27,692 | 29,224 | 25,860 | 26,424 |
| 112 | 30,684 | 31,864 | 33,776 | 29,948 | 30,664 |
| 128 | 39,852 | 41,540 | 43,664 | 39,016 | 39,784 |
| 140 | 47,512 | 49,400 | 52,096 | 46,252 | 47,340 |
| 216 | 112,112 | 117,028 | 123,380 | 109,300 | 111,896 |

本机证据位于 `D:/MY_Desk/project/wristflow-ui/artifacts/ui-1-bold-r2/`。`comparison.png` 为六场景总览，`sheets/` 为原尺寸对照与字号图。复现用 `prepare.py`、`render-host.sh`、`sheets.py` 与 `verify.py`。度量、字体来源哈希和验证分别见 `metrics.csv`、`font-report.json` 与 `verification.json`。

### UI-0 等值迁移验证

- **源码**　以 `main@d006e55` 为基线，52 份页面与组件 XML 的 224 个颜色字面量改为等值引用。Editor 2.0.1 Community 运行官方导出与预览编译，输出 `Project compiled successfully`，预览为 LVGL 9.4.0。检查 113 份导出 C，展开颜色宏并统一十六进制写法后与基线一致。SDK 锁和图像、字库资源保持原样。
- **主机**　在 `wristflow-ui` 的 `artifacts/ui-0-before/` 和 `artifacts/ui-0-after/` 独立配置。使用 `cmake -S tests -B <目录> -G Ninja -DWRISTFLOW_SDK_ROOT=<锁定SDK路径> -DCMAKE_C_COMPILER=<GCC路径>`，按 CTest 测试名选取界面及关联目标构建，再用 `ctest --test-dir <目录> -R "^(.*_ui|ui_.*|component_editor|component_picker_capacity|resource_probe|storage_notice)$" --output-on-failure -j 6`。GCC 15.2.0，SDK `421126d9`，两侧均为 24/24。299 张同名 LVGL 快照 SHA-256 逐张一致，汇总在本机 `artifacts/ui-0-after/snapshot-comparison.json`。前后测试记录各在相应目录的 `Testing/Temporary/LastTest.log`。
- **固件与容量**　纳入 `main@ecf4f59` 后，`64cfb01` 的 Product、UI Demo 各自通过官方 SCons 构建，板卡 `sf32lb52-lchspi-ulp`，SDK `421126d9`，Arm GCC 14.2.1。构建输出和日志均在 `wristflow-ui`。构建和核算清单分别为 `artifacts/product/20261203-220028-958/result.json`、`artifacts/ui_demo/20261203-220452-380/result.json`、`artifacts/ui-0-firmware/flash-{product,ui_demo}.json`。`python -B scripts/flash_audit.py --result <构建清单> --readelf <Arm GCC 的 readelf> --output <核算报告>` 复核时校验了全部记录的源码和产物，两份复核报告与原报告逐字节一致。
- **容量结果**　Product 在 8 MiB 应用分区内使用 3,070,240 B，剩余 5,318,368 B。主 BIN 的 SHA-256 为 `174c2ea68b3a60fa49fe38116df45e0efba066f3d30dfce1d3b27b0cb36d572d`，与 [CO5300 候选 `2026120311`](BUILD.md#co5300-te-product-20261203) 的 Product 正文一致。UI Demo 使用 2,720,596 B，剩余 5,668,012 B，主 BIN 的 SHA-256 为 `881e3cea9ef2bb54bfbbff8d7de426983e61fe69ade63e9e5436b87bd9462c3d`。
- **接续复核**　`64cfb01` 的 299 张快照哈希仍与等值迁移基线一致，汇总在 `artifacts/ui-0-firmware/host-snapshots.json`。重新运行 Flash 核算时通过临时目录联接读取锁定 SDK 并调用现有 `readelf`，结束后移除联接，核对共享 SDK 环境状态文件 SHA-256 前后一致。标准 SDK `export` 会写环境状态，设备线占用主目录时须另行确认构建窗口。
- **真机**　操作者目视及相关 `wf_bench` 待主会话安排。UI-0 的主机像素对照覆盖已保存的测试画面。
