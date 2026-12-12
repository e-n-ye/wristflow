<div align="center">

**简体中文** | [English](README.en.md)

# WristFlow

**从界面交互到板载传感器，逐步做一块可运行的智能手表。**

基于立创黄山派与 LVGL 的个人手表原型，探索日常交互与低功耗。

[界面一览](#gallery) · [快速开始](#start) · [硬件平台](#hardware) · [工程结构](#structure) · [开发进展](#milestones)

<img src="docs/media/watchfaces.png" width="100%" alt="四款表盘：大字、栈、刻、简洁，主机 LVGL 渲染">

四款表盘 · 大字、栈、刻、简洁

</div>

WristFlow 从表盘与组件开始，逐步接入手机通知、天气、计时应用、原生计步、翻腕亮屏、AOD、自动亮度和指南针页面，又补上了 A/B 双槽固件升级、开机动画与日常关机、开机。2026年12月，所有可见页面按同一套颜色、页头、列表和卡片规范完成了统一改版。软件运行在立创黄山派开发板上，也提供 Windows PC 界面模拟器。

目前是持续迭代的原型。源码、编译和实机结果分别记录；电量显示是按实测放电曲线换算的电压估算，黄山派台架电流已[用 PPK2 实测](hardware/handoff/b-r2/ppk2-paired-20261206.md#final-0808-20261208)，实际佩戴续航仍待验证。指南针日常页面目前取不到有效数据；找手机、排水等占位项目见下方说明。自研手表 B-R2 的主板设计已于12月6日暂停，结构方向重新考量，详见[硬件平台](#hardware)。

<a id="gallery"></a>
## 界面一览

本页图片全部来自项目自身的主机 LVGL 渲染，与固件使用同一份界面代码和官方导出；时间、步数、天气、航向等是测试或演示输入，不是设备照片，也不表示所有显示指标已有真实算法。点击可看原图，来源见[素材说明](docs/media/README.md)。

<p align="center">
  <img src="docs/media/boot-splash.gif" width="30%" alt="开机动画：黑底 WristFlow 字样渐显，蓝色细线从中间展开，下方为版本号，约1.5秒后淡出，主机 LVGL 逐帧渲染">
</p>

<p align="center"><b>开机动画 · 每次开机播放约1.5秒</b></p>

<p align="center"><a href="docs/media/home-cards.png"><img src="docs/media/home-cards.png" width="100%" alt="主页组件卡片：步数半屏卡与倒计时、呼吸卡（演示数据），以及没有数据时的默认第1页和第3页"></a></p>

<p align="center"><b>主页组件 · 左右滑动的可编辑卡片页；左为演示数据，中、右为无数据时的默认页</b></p>

<p align="center"><a href="docs/media/control-notify.png"><img src="docs/media/control-notify.png" width="100%" alt="控制中心九宫格、通知分组列表和通知详情"></a></p>

<p align="center"><b>控制中心 · 通知列表 · 通知详情（表盘底边上滑、顶边下滑进入）</b></p>

<p align="center"><a href="docs/media/menus.png"><img src="docs/media/menus.png" width="100%" alt="网格菜单、列表菜单和设置首页"></a></p>

<p align="center"><b>网格菜单 · 列表菜单 · 设置</b></p>

<p align="center"><a href="docs/media/apps.png"><img src="docs/media/apps.png" width="100%" alt="天气、活力指标、呼吸训练、倒计时、秒表、闹钟、指南针和2048，均为演示输入"></a></p>

<p align="center"><b>天气 · 活力指标 · 呼吸训练 · 倒计时 · 秒表 · 闹钟 · 指南针 · 2048</b></p>

<p align="center"><a href="docs/media/aod.png"><img src="docs/media/aod.png" width="100%" alt="三种息屏样式：大字描边、栈和刻"></a></p>

<p align="center"><b>息屏（AOD）· 跟随表盘的三种样式</b></p>

<p align="center"><a href="docs/media/ota.png"><img src="docs/media/ota.png" width="100%" alt="固件升级：接收器等待手机连接、正在接收46%，以及升级完成后的成功提示"></a></p>

<p align="center"><b>固件升级 · 等待连接 · 接收进度 · 完成提示</b></p>

## 能做什么

| 功能 | 已有内容与当前边界 | 进一步了解 |
|---|---|---|
| 表盘与组件 | 四款表盘；表盘左右循环的组件页可编辑模板和卡片，新装时默认三页，含步数、天气、倒计时、呼吸等卡片；布局与设置保存；数据缺失显示未知 | [交互与应用](docs/UI-APPS.md)、[组件编辑](docs/COMPONENT-EDITOR.md)、[布局保存](docs/PRODUCT-SETTINGS.md) |
| 手机连接 | 基于 Gadgetbridge 的有界测试扩展，接收通知、时间和天气；通知只展示实际收到的内容 | [连接与协议](docs/BLE-FIRST-LINK.md)、[通知界面](docs/NOTIFICATION-UI.md) |
| 计时与提醒 | 闹钟、倒计时、秒表，以及呼吸引导、手电筒、2048等独立页面；闹钟和倒计时到点有提示音（默认50%音量）和按设置的振动 | [闹钟](docs/ALARM.md)、[倒计时](docs/COUNTDOWN.md)、[呼吸](docs/BREATHING.md)、[2048](docs/GAME-2048.md) |
| 活动与计步 | 原生计步、今日总量、小时分布及保存；卡路里、站立和活动强度等算法仍待接入 | [活力与计步](docs/ACTIVITY.md) |
| 显示与唤醒 | 控制中心与通知中心（从屏幕边缘起滑进出）、翻腕亮屏、AOD、长续航模式和自动亮度，已有分版本实机记录；[台架实测](hardware/handoff/b-r2/ppk2-paired-20261206.md#final-0808-20261208)已连接黑屏约0.27 mA、AOD约5.3 mA | [控制中心](docs/CONTROL-CENTER.md)、[AOD](docs/AOD.md)、[长续航](docs/ENDURANCE.md)、[亮度](docs/PRODUCT-SETTINGS.md#automatic-brightness-20261024) |
| 指南针 | 操作者反馈日常页面目前取不到有效数据，原因待查。在此之前只有未校准的相对航向，精度未经验证。校准、安装零点和倾斜补偿待完成 | [指南针](docs/COMPASS.md#operator-feedback-20261202) |
| 电量与充电 | 表盘、电池页和充电画面共用一套电压估算，2026年11月3日起改用实测放电得出的经验曲线；显示带`~`，充电段只是粗估。运行中插入 USB 时弹出一次充电画面 | [电量估算](docs/BATTERY-ESTIMATE.md#usable-curve-20261103)、[电池页](docs/BATTERY-PAGE.md)、[充电画面](docs/CHARGING-UI.md) |
| 固件升级 | A/B 双槽：手机用 SiFli 的 SIFLI BLE 应用推送本地签名包，表端接收器以中央圆环显示等待、接收进度和断连倒计时，可长按侧键3秒退出；新版本试启动后未确认健康会自动回到原版本，重启后提示成功或回退后的实际版本号。黄山派真机已验证错板、错签名和正文损坏的拒收、自动回退、断连后重传及跨版本保留设置；写入或提交启动记录期间断电尚未验证 | [OTA验收](docs/OTA-PREPARATION.md#ota-acceptance-close-20261120)、[表端进度](docs/OTA-PREPARATION.md#ota-display-phone-20261120) |
| 有线开发安装 | 已装项目 A/B 启动程序的黄山派，经板载 USB 写入空闲槽，逐块做板端 CRC 校验，再走同一套试启动和自动回退。真机已验证正常安装、自动回退和正文块边界拔线后的恢复 | [有线A/B安装](docs/OTA-PREPARATION.md#wired-ab-install-20261202) |
| 关机与开机 | 设置 → 系统操作 → 关机，保存数据并确认停充后进入 Hibernate；长按 KEY1 约2秒或插入有效充电线开机，每次开机先播放约1.5秒开机动画。关机期间闹钟和倒计时不提醒。停充失败路径待专用构建验收；黄山派关机电流[实测](hardware/handoff/b-r2/ppk2-paired-20261206.md#final-0808-20261208)约97 µA | [关机与开机](docs/PM-EVENT-WAKE.md#hibernate-20261202) |

控制中心的**找手机、排水**目前只有图标；**静音**目前只关闭开机提示音，闹钟和倒计时提示音按设计不受静音和勿扰影响；音乐播放等其他音频业务尚未接入。心率、血氧、压力、睡眠卡片目前显示`--`，健康与睡眠相关布局也不能据界面推断真实测量能力。各版本的实际验证条件见对应专题，完整状态入口为 [STATUS](docs/STATUS.md#current)。

<a id="start"></a>
## 快速开始

### 先在电脑上查看界面

当前主机入口面向 Windows。先按[模拟器说明](docs/SIMULATOR.md#启动)准备 PowerShell 7、CMake、Ninja、UCRT64 GCC 和锁定的 SDK，再在仓库根目录运行：

```powershell
pwsh -NoProfile -ExecutionPolicy Bypass -File .\scripts\Simulate.ps1
```

脚本会构建主机程序、运行 CTest，再打开可用鼠标交互的模拟器。UI Demo 使用演示数据；传感器、BLE和电源行为仍由目标板验证。详细依赖和路径设置见[模拟器说明](docs/SIMULATOR.md)，VS Code 入口见[任务说明](docs/VSCODE.md)。

### 在黄山派上开发

1. 参考[构建说明](docs/BUILD.md#当前机器直接使用)准备固定 SDK 和官方 SCons 环境；已有环境直接复用。
2. 编译日常产品固件：

   ```powershell
   pwsh -NoProfile -File .\scripts\Build.ps1 -Example product -Jobs 4
   ```

3. 按[硬件与供电说明](docs/HARDWARE.md)核对实际板屏和接线，再进入[下载流程](docs/FLASHING.md#current-flash-entry)：按原厂清单整套下载用 `Flash.ps1`；已运行项目 A/B 启动程序的板，日常开发用[有线A/B安装](docs/OTA-PREPARATION.md#wired-ab-install-20261202)。构建脚本不会下载到设备，构建与下载分开执行。

### 从一个小改动开始参与

先读[项目规则](AGENTS.md)，再由[任务索引](PROJECT_INDEX.md)找到目标模块。可以从文档与素材、UI交互、主机回归或板载器件适配开始；验证和 PR 流程见[贡献说明](CONTRIBUTING.md)。

<a id="hardware"></a>
## 硬件平台

| 项目 | 当前平台 |
|---|---|
| 开发板 | 立创黄山派 SF32LB52-ULP，板型由 [SDK锁](sdk.lock.json)固定 |
| 显示与触控 | 390×450 AMOLED，CO5300／FT6146 |
| 已接入的板载能力 | 原生计步与腕部事件、LTR-303环境光、MMC5603NJ地磁、AW32001E充电管理 |
| 供电 | 已有原电池独立供电及 USB 条件下的分版本记录，接线与实际条件见[硬件文档](docs/HARDWARE.md) |
| 固件与界面 | 锁定的 SiFli-SDK、官方 SCons、LVGL 9.4.0；项目固件经 [boards/](boards/sf32lb52-lchspi-ulp/) 中的薄板卡选用官方黄山派 `_base`；项目自有 A/B 启动程序与升级接收器；UI设计源使用官方 XML 编辑／导出流程 |

现在的软件验证全部在黄山派开发板与现成屏幕上进行。音频、TF等资源的后续路线见[板载资源规划](docs/BOARD-RESOURCES.md)。

### 自研硬件：B-R2 已暂停，首版范围收窄

2026年12月6日，B-R2 主板设计暂停：当前做法方向不对，结构方向重新考量，屏座不一定沿用主板背面的位置。随后首版硬件范围收窄为 SF32LB52 模组、AMOLED 触摸屏、IMU、马达、喇叭、电池、充电、一个侧键和 BLE，不做旋转表冠、PPG、麦克风、光感和地磁。软件先在黄山派上按有限清单收尾，功耗优化持续进行。见[暂停决定](docs/BASELINE.md#b-board-pause-20261206)与[首版范围](docs/BASELINE.md#v1-scope-20261206)。

| 项目 | 现状 |
|---|---|
| 四块电路板 | 主板、后盖柔板、表冠立板和表冠水平触点板，12月1日起曾交给人类硬件工程师定稿，现已暂停；源文件、KiCad 母版、评审和交接资料保留作参考。见[硬件设计](hardware/README.md)与[交接资料](hardware/handoff/b-r2/README.md) |
| 外壳结构 | FreeCAD 参数化研究，包括减薄闭盖装配、居中表冠和后盖开盖复验，均为名义几何回读。光固化试装件用作结构实验，为重新设计收集依据。见[结构研究](mechanical/b-enclosure/README.md)与[试装记录](mechanical/b-enclosure/2026-12-01/B-fit-print-pack/TRIAL-LOG.md) |

<p align="center"><a href="docs/media/b-r2-thin-section.png"><img src="docs/media/b-r2-thin-section.png" width="80%" alt="B-R2 减薄闭盖装配的两个 X–Z 剖面，标出屏、主板、电池和表冠的层叠，名义 CAD 几何，非实物"></a></p>

<p align="center"><b>B-R2 减薄装配剖面 · 名义 CAD 几何，非实物</b></p>

B-R2 没有电路板样板、上板或试戴证据，上面的设计内容都不代表已验证的硬件能力。

<a id="structure"></a>
## 项目放在哪里

```text
apps/                    固件与模拟器入口
  product/               日常产品固件
  ui_demo/               固定数据的界面演示
  bringup/               板级诊断
  simulator/             Windows界面模拟器
  ota_boot/              项目自有 A/B 启动程序：验签、试启动与自动回退
  ota_loader/            独立升级接收器及表端进度界面
  ota_slot_probe/ 等     OTA 阶段的实验探针
boards/                  项目内黄山派薄板卡：复用锁定 SDK 官方 _base，wristflow_board.h 集中板级信号定义
core/                    平台无关的模型、协议与状态逻辑
ui/                      界面设计与交互
  xml/                   XML设计源与官方生成输出
  runtime/               手写的数据绑定、路由和生命周期
integrations/gadgetbridge/ 手机端上游的小补丁及测试构建入口
scripts/                 构建、模拟器、OTA 打包与安装、实验采集与离线回放工具
tests/                   主机测试与回放夹具
docs/                    硬件、功能、工程地图及验证记录
hardware/                自研 B-R2 四板设计源、评审与交接资料
mechanical/              外壳 FreeCAD 研究与试装包
vendor/SiFli-SDK/        固定版本的厂商SDK及其依赖
```

找具体代码及修改边界时使用[工程地图](docs/ENGINEERING-MAP.md)，按任务查资料使用[PROJECT_INDEX](PROJECT_INDEX.md)。XML和官方生成 C 分工见[界面工作流](docs/UI-DEMO.md)。

## 各部分怎样配合

| 部分 | 负责什么 |
|---|---|
| 界面 | XML描述页面，手写适配层处理交互并绑定数据 |
| 核心逻辑 | 维护计时、配置、协议与状态规则，提供主机可验证的逻辑 |
| 产品固件 | 连接 RTC、保存、传感器、BLE与电源等板端服务 |
| 手机端集成 | 基于 Gadgetbridge 测试扩展传入通知、时间与天气 |
| 启动与升级 | 自有启动程序按双启动记录选槽、验签并执行试启动与自动回退；BLE 接收器和有线安装器都写空闲槽，复用同一套记录 |
| 验证工具 | 主机测试、模拟器、历史字节回放及有界实机记录分别提供证据 |
| 硬件与结构 | B-R2 电路板源文件、交接资料和外壳 CAD 与固件分开维护 |

更详细的设计见[产品入口](docs/PRODUCT-RUNTIME.md)、[UI运行框架](docs/UI-RUNTIME.md)、[OTA前置与验收](docs/OTA-PREPARATION.md)和[目标架构](docs/ARCHITECTURE.md)。

<a id="milestones"></a>
## 持续迭代

以下是已发生的阶段记录，当前任务与下一步统一在 [STATUS](docs/STATUS.md#current) 维护。

| 阶段 | 代表进展 |
|---|---|
| 2026年9月 | 固定SDK与构建基线，完成界面演示和Windows模拟器入口 |
| 10月上旬 | 通知与天气、闹钟、倒计时、呼吸等功能逐步集成 |
| 10月中旬 | 电池页面、充电显示、原生计步保存及翻腕亮屏 |
| 10月22–25日 | 控制中心、长续航、AOD、自动亮度和未校准指南针；实验工具收敛为可复用入口 |
| 10月26日–11月3日 | 计步实机验收、常用汉字字库裁剪与官方 EZIP 图片压缩；持久运行记录和完整放电日志，并据实测放电改用电量经验曲线 |
| 11月上旬 | 可佩戴外壳尺寸研究；OTA 路线验证：包核验、A/B 启动模型、自有启动程序与有线恢复 |
| 11月18–21日 | A/B OTA 真机验收：签名包、错包拒收、自动回退、Android 推送和断连重传；表端进度接收器；充电画面只在运行中插线时弹出 |
| 11月下旬 | 自研 B-R2 四板设计与外壳减薄、表冠居中研究 |
| 12月1–2日 | B-R2 交给人类硬件工程师，生成光固化试装包；日常关机与开机（[#287](https://github.com/e-n-ye/wristflow/pull/287)）；有线 A/B 开发安装（[#288](https://github.com/e-n-ye/wristflow/pull/288)） |
| 12月3–8日 | 板载喇叭接入，闹钟和倒计时提示音；PPK2 功耗实测整理为首版约束；B-R2 主板暂停，首版硬件范围收窄 |
| 12月9–10日 | 全部可见页面统一改版：公共颜色与部件、八批页面、呼吸、指南针、2048、息屏以及栈、刻两款表盘重做；主页新卡与默认三页；OTA 中央圆环；开机动画；控制中心与通知中心改为边缘起滑 |

完整变更可查[提交记录](https://github.com/e-n-ye/wristflow/commits/main/)与[已合并PR](https://github.com/e-n-ye/wristflow/pulls?q=is%3Apr+is%3Amerged)。实际佩戴续航、OTA 写入期间断电、指南针校准、B-R2 实物以及更多板载资源仍有待验证或实现。

## 许可与致谢

仓库自有代码的许可证尚待明确。第三方代码与资源各自保留原许可：SiFli-SDK根许可证为 Apache-2.0，所用 LVGL core 为 MIT，Noto与Font Awesome字体子集的来源和OFL说明见[字体说明](ui/xml/fonts/README.md)，图像资源来源见[图片说明](ui/xml/images/README.md)。SDK内其他组件也应查看各自许可文件。

手机端基于 Gadgetbridge 上游维护有界测试扩展，介绍和来源见[集成说明](integrations/gadgetbridge/README.md)。LVGL编辑器许可与图形库许可分别说明在[编辑器文档](docs/LVGL-PRO.md)。

感谢 SiFli-SDK、LVGL、Gadgetbridge 及字体／图标项目。展示组织参考 InfiniTime、SmartKnob、wasp-os、ElectronBot、X-TRACK 和 Monica 等项目，取舍与来源保存在[展示记录](docs/REPOSITORY-SHOWCASE.md)；本页图集均来自 WristFlow 自身的主机渲染。
