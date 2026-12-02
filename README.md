<div align="center">

**简体中文** | [English](README.en.md)

# WristFlow

**从界面交互到板载传感器，逐步做一块可运行的智能手表。**

基于立创黄山派与 LVGL 的个人手表原型，探索日常交互与低功耗。

[实机图集](#device-gallery) · [界面设计](#gallery) · [快速开始](#start) · [硬件平台](#hardware) · [工程结构](#structure) · [开发进展](#milestones)

<img src="docs/media/watchface-device.jpg" width="380" alt="WristFlow 原型表盘实拍，保留开发板接线与估算电量显示">

WristFlow 原型实拍 · 表盘

</div>

WristFlow 从表盘与组件开始，逐步接入手机通知、天气、计时应用、原生计步、翻腕亮屏、AOD、自动亮度和指南针页面，又补上了 A/B 双槽固件升级与日常关机、开机。软件运行在立创黄山派开发板上，也提供 Windows PC 界面模拟器。下一版自研手表 B-R2 的四块电路板和外壳仍在设计，尚无实物。

目前是持续迭代的原型。源码、编译和实机结果分别记录；电量显示是按实测放电曲线换算的电压估算，物理深睡电流与整机续航仍待测量。指南针日常页面目前取不到有效数据；找手机、排水等占位项目见下方说明。

<a id="device-gallery"></a>
## 运行在实际设备上

下面是2026年10月25日提供的原型照片，展示控制中心、活动页面、倒计时和AOD。照片保留实际接线、`0`与`--`等显示；`~100%`是电压估算值。

<p align="center">
  <a href="docs/media/control-center-device.jpg"><img src="docs/media/control-center-device.jpg" width="45%" alt="控制中心实拍，原型连接USB供电"></a>
  <a href="docs/media/activity-device.jpg"><img src="docs/media/activity-device.jpg" width="45%" alt="活动页实拍，步数0，其他未提供指标显示未知"></a>
</p>

<p align="center"><b>控制中心 · 活动页面</b></p>

<p align="center">
  <a href="docs/media/countdown-device.jpg"><img src="docs/media/countdown-device.jpg" width="45%" alt="倒计时运行状态实拍"></a>
  <a href="docs/media/aod-device.jpg"><img src="docs/media/aod-device.jpg" width="45%" alt="AOD实拍，显示时间日期和估算电量"></a>
</p>

<p align="center"><b>倒计时 · AOD</b></p>

<a id="gallery"></a>
## 界面设计

下面是项目自身的主机 LVGL／UI Demo 截图，点击可看原图。时间、活动数值、图表和305°航向属于演示输入；画面不是设备照片，也不表示所有显示指标已有真实算法。

<p align="center"><img src="docs/media/control-center.png" width="100%" alt="控制中心三种主机渲染状态"></p>

<p align="center"><b>控制中心状态与提示</b></p>

<p align="center">
  <a href="docs/media/activity.png"><img src="docs/media/activity.png" width="45%" alt="活力指标总览，三色进度环和示例数据"></a>
  <a href="docs/media/steps.png"><img src="docs/media/steps.png" width="45%" alt="步数详情与小时分布，示例数据"></a>
</p>

<p align="center"><b>活力指标总览 · 步数与小时分布</b></p>

<p align="center">
  <a href="docs/media/countdown-picker.png"><img src="docs/media/countdown-picker.png" width="45%" alt="倒计时预设选择，包含自定义入口"></a>
  <a href="docs/media/countdown-running.png"><img src="docs/media/countdown-running.png" width="45%" alt="倒计时运行界面，停止和暂停按钮"></a>
</p>

<p align="center"><b>倒计时预设 · 运行与暂停</b></p>

两张倒计时截图于2026年10月25日按当时的官方导出重新渲染：灰色时间盘，运行页按键左灰右蓝。截图不代表设备上正在运行的版本。

<p align="center">
  <a href="docs/media/brightness.png"><img src="docs/media/brightness.png" width="45%" alt="自动亮度设置界面"></a>
  <a href="docs/media/compass.png"><img src="docs/media/compass.png" width="45%" alt="指南针界面，305度示例及未校准提示"></a>
</p>

<p align="center"><b>自动亮度设置 · 指南针（演示输入，不代表设备当前读数）</b></p>

<p align="center">
  <a href="docs/media/ota-waiting.png"><img src="docs/media/ota-waiting.png" width="45%" alt="OTA 接收器等待手机连接，提示在 SIFLI BLE 中选择此设备，可长按侧键3秒退出，主机渲染"></a>
  <a href="docs/media/ota-disconnected.png"><img src="docs/media/ota-disconnected.png" width="45%" alt="OTA 接收器手机连接已断开，提示重新连接后从头发送并显示返回表盘倒计时，主机渲染"></a>
</p>

<p align="center"><b>固件升级：等待连接 · 断连倒计时（主机渲染）</b></p>

照片与截图的来源和适用范围见[素材说明](docs/media/README.md)。

## 能做什么

| 功能 | 已有内容与当前边界 | 进一步了解 |
|---|---|---|
| 表盘与组件 | 滑动组件、表盘与布局选择、设置保存；数据缺失显示未知 | [交互与应用](docs/UI-APPS.md)、[布局保存](docs/PRODUCT-SETTINGS.md) |
| 手机连接 | 基于 Gadgetbridge 的有界测试扩展，接收通知、时间和天气；通知只展示实际收到的内容 | [连接与协议](docs/BLE-FIRST-LINK.md)、[通知界面](docs/NOTIFICATION-UI.md) |
| 计时与提醒 | 闹钟、倒计时、秒表，以及呼吸引导、2048等独立页面 | [闹钟](docs/ALARM.md)、[倒计时](docs/COUNTDOWN.md)、[呼吸](docs/BREATHING.md)、[2048](docs/GAME-2048.md) |
| 活动与计步 | 原生计步、今日总量、小时分布及保存；卡路里、站立和活动强度等算法仍待接入 | [活力与计步](docs/ACTIVITY.md) |
| 显示与唤醒 | 控制中心、翻腕亮屏、AOD、长续航模式和自动亮度，已有分版本实机记录；省电收益仍待测量 | [控制中心](docs/CONTROL-CENTER.md)、[AOD](docs/AOD.md)、[长续航](docs/ENDURANCE.md)、[亮度](docs/PRODUCT-SETTINGS.md#automatic-brightness-20261024) |
| 指南针 | 操作者反馈日常页面目前取不到有效数据，原因待查。在此之前只有未校准的相对航向，精度未经验证。校准、安装零点和倾斜补偿待完成 | [指南针](docs/COMPASS.md#operator-feedback-20261202) |
| 电量与充电 | 表盘、电池页和充电画面共用一套电压估算，2026年11月3日起改用实测放电得出的经验曲线；显示带`~`，充电段只是粗估。运行中插入 USB 时弹出一次充电画面 | [电量估算](docs/BATTERY-ESTIMATE.md#usable-curve-20261103)、[电池页](docs/BATTERY-PAGE.md)、[充电画面](docs/CHARGING-UI.md) |
| 固件升级 | A/B 双槽：手机用 SiFli 的 SIFLI BLE 应用推送本地签名包，表端接收器显示进度环和断连倒计时，可长按侧键3秒退出；新版本试启动后未确认健康会自动回到原版本。黄山派真机已验证错板、错签名和正文损坏的拒收、自动回退、断连后重传及跨版本保留设置；写入或提交启动记录期间断电尚未验证 | [OTA验收](docs/OTA-PREPARATION.md#ota-acceptance-close-20261120)、[表端进度](docs/OTA-PREPARATION.md#ota-display-phone-20261120) |
| 有线开发安装 | 已装项目 A/B 启动程序的黄山派，经板载 USB 写入空闲槽，逐块做板端 CRC 校验，再走同一套试启动和自动回退。真机已验证正常安装、自动回退和正文块边界拔线后的恢复 | [有线A/B安装](docs/OTA-PREPARATION.md#wired-ab-install-20261202) |
| 关机与开机 | 设置 → 系统操作 → 关机，保存数据并确认停充后进入 Hibernate；长按 KEY1 约2秒或插入有效充电线开机。关机期间闹钟和倒计时不提醒。停充失败路径待专用构建验收，关机电流未测 | [关机与开机](docs/PM-EVENT-WAKE.md#hibernate-20261202) |

控制中心的**找手机、排水**目前只有图标；**静音**保存独立偏好，音频业务待接入。健康与睡眠相关布局也不能据界面推断真实测量能力。各版本的实际验证条件见对应专题，完整状态入口为 [STATUS](docs/STATUS.md#current)。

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

### 下一版：自研 B-R2（尚无实物）

| 项目 | 现状 |
|---|---|
| 四块电路板 | 主板、后盖柔板、表冠立板和表冠水平触点板。2026年12月1日起交给人类硬件工程师，从黄山派 V1.2 官方原理图改出的起点开始定稿；仓库中 AI 生成的源文件、KiCad 母版和评审只作参考。见[硬件设计](hardware/README.md)与[交接资料](hardware/handoff/b-r2/README.md) |
| 外壳结构 | FreeCAD 参数化研究，包括减薄闭盖装配、居中表冠和后盖开盖复验，均为名义几何回读。已生成光固化单件试装包和检查表，尚无打印件。见[结构研究](mechanical/b-enclosure/README.md)与[试装包](mechanical/b-enclosure/2026-12-01/B-print-runner/README.md) |

<p align="center"><a href="docs/media/b-r2-thin-section.png"><img src="docs/media/b-r2-thin-section.png" width="80%" alt="B-R2 减薄闭盖装配的两个 X–Z 剖面，标出屏、主板、电池和表冠的层叠，名义 CAD 几何，非实物"></a></p>

<p align="center"><b>B-R2 减薄装配剖面 · 名义 CAD 几何，非实物</b></p>

B-R2 没有任何样板、上板或试戴证据，上面的设计内容都不代表已验证的硬件能力。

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

完整变更可查[提交记录](https://github.com/e-n-ye/wristflow/commits/main/)与[已合并PR](https://github.com/e-n-ye/wristflow/pulls?q=is%3Apr+is%3Amerged)。电流与续航、OTA 写入期间断电、指南针校准、B-R2 实物以及更多板载资源仍有待验证或实现。

## 许可与致谢

仓库自有代码的许可证尚待明确。第三方代码与资源各自保留原许可：SiFli-SDK根许可证为 Apache-2.0，所用 LVGL core 为 MIT，Noto与Font Awesome字体子集的来源和OFL说明见[字体说明](ui/xml/fonts/README.md)，图像资源来源见[图片说明](ui/xml/images/README.md)。SDK内其他组件也应查看各自许可文件。

手机端基于 Gadgetbridge 上游维护有界测试扩展，介绍和来源见[集成说明](integrations/gadgetbridge/README.md)。LVGL编辑器许可与图形库许可分别说明在[编辑器文档](docs/LVGL-PRO.md)。

感谢 SiFli-SDK、LVGL、Gadgetbridge 及字体／图标项目。展示组织参考 InfiniTime、SmartKnob、wasp-os、ElectronBot、X-TRACK 和 Monica 等项目，取舍与来源保存在[展示记录](docs/REPOSITORY-SHOWCASE.md)；本页图集均来自 WristFlow 自身记录。
