# 首页素材说明

<a id="host-renders-20261210"></a>
## 2026-12-10 起：全部改用主机渲染

用户 12/10 决定 README 不再展示实机照片，改用电脑端主机 LVGL 渲染；开机动画也由渲染生成。下表 8 个文件是 README 现在引用的全部界面素材，由 [`scripts/readme_media.py`](../../scripts/readme_media.py) 从主线 `fdbe1db` 的主机测试输出生成：每块屏幕都是 390×450 原始像素，只是贴在 `#1C1E21` 底色上排列，没有缩放、裁切或修饰。动图来自 `boot_splash_ui <renders> <frames>` 按 40 ms 逐帧导出的 38 帧（0–1480 ms），末尾加 700 ms 黑帧后循环；保持段相同的相邻帧由 Pillow 合并为一帧并累加时长，成品 28 帧，总时长不变；GIF 每帧量化为 128 色，渐变边缘可能有轻微色阶。OTA 一组来自 #397 的固件代码主机渲染（`*-i.png`，本机 `artifacts/worktree-evidence-20261210/codex-ota-display-ring-a/`）。各源文件的 SHA-256 记录在 [manifest.json](manifest.json) 的 `renders_20261210`。

画面中的时间、步数、天气、航向、通知等是测试夹具或演示输入，不是设备读数；渲染不证明设备上正在运行这一版本。12/10 第三轮验收时操作者拍的实机照片只留在本机 `artifacts/readme-photos-20261210/` 作参考，不进入仓库。

| 文件 | 内容 | 源渲染 |
|---|---|---|
| [watchfaces.png](watchfaces.png) | 四款表盘：大字、栈、刻、简洁 | `apps_large`、`apps_stack`、`apps_mark`、`apps_simple` |
| [boot-splash.gif](boot-splash.gif) | 开机动画，约 1.5 s，版本号为测试值 `2026121005` | `boot_splash_ui` 逐帧 |
| [home-cards.png](home-cards.png) | 主页卡片：演示数据的步数半屏、倒计时和呼吸卡；无数据的默认第 1、3 页。步数目标为测试值，Product 目前没有目标来源 | `home_cards_steps_countdown_breathing`、`product_cards_1`、`product_cards_3` |
| [control-notify.png](control-notify.png) | 控制中心、通知分组列表和详情；找手机、排水图标不代表已实现 | `navigation_control_center`、`notify_grouped_list`、`notify_detail` |
| [menus.png](menus.png) | 网格菜单、列表菜单、设置首页 | `product_grid`、`product_list`、`settings_root` |
| [apps.png](apps.png) | 天气、活力、呼吸、倒计时、秒表、闹钟、指南针、2048；指南针 0° 为演示输入，设备当前取不到有效方向 | `weather_current_sunny`、`activity-overview`、`breathing_inhale_large`、`countdown_running`、`stopwatch_paused_laps`、`alarm_list`、`compass_north`、`2048-play` |
| [aod.png](aod.png) | 息屏三种样式：大字描边、栈、刻 | `aod_resident_large`、`aod_resident_stack`、`aod_resident_mark` |
| [ota.png](ota.png) | 接收器等待连接、接收 46%，以及 Product 的升级成功提示 | `wait-i`、`receive-i`、`success-i` |

复现：先用 `cmake -S tests -B <build> -G Ninja` 构建并跑 CTest 得到 `<build>/renders`，再运行 `<build>/boot_splash_ui.exe <build>/renders <frames>` 导出逐帧，最后运行

```powershell
uv run --no-project --with pillow==11.3.0 python scripts/readme_media.py --renders <build>/renders --frames <frames> --ota <ota png dir> --out docs/media
```

`b-r2-thin-section.png` 仍由 README 的硬件段引用，说明见下方原表。下方其余照片和截图是 10/25–12/02 的历史素材，README 已不再引用，文件暂留以保持旧提交和外部链接可追溯。

## 2026-10-25 首版与 12/02 补充（历史）

本目录保存 README 直接展示的精选素材。2026-10-25首版使用用户当日提供的5张原型照片及已有7张WristFlow主机 LVGL／UI Demo 渲染截图，未引入第三方项目照片、Redmi参考图或个人通知。PNG副本逐字节复制；JPEG发布副本仅移除APP1／APP13／注释元数据，原始编码图像扫描字节保持一致，没有裁切、缩放、合成或修饰画面。原分辨率JPEG原件保留在本机`artifacts/showcase-20261025/photo-originals/`，不依赖临时剪贴板路径接续。

| 文件 | 内容与类型 | 所属记录 |
|---|---|---|
| [watchface-device.jpg](watchface-device.jpg) | 表盘实拍，保留USB／原型接线和`~100%`估算显示 | [用户照片记录](../REPOSITORY-SHOWCASE.md#photos-20261025) |
| [control-center-device.jpg](control-center-device.jpg) | 控制中心实拍，图标存在不表示所有快捷功能已实现 | 同上 |
| [activity-device.jpg](activity-device.jpg) | 活动页面实拍，步数0、其他未提供项显示未知 | 同上 |
| [countdown-device.jpg](countdown-device.jpg) | 倒计时运行实拍，00:02:55为画面状态 | 同上 |
| [aod-device.jpg](aod-device.jpg) | AOD实拍，USB在接；不据此推算电流和续航 | 同上 |
| [control-center.png](control-center.png) | 控制中心三状态主机渲染，示例时间／未知电量；找手机和排水图标不代表已实现 | [2026-10-22控制中心记录](../evidence/2026-10-22/control-center-hardware.json)中的render_local |
| [activity.png](activity.png) | 活力总览，UI Demo演示数据；不是真实健康指标 | [2026-10-19活力页面](../ACTIVITY.md) |
| [steps.png](steps.png) | 步数与小时图表，UI Demo演示数据；截图不是设备计步测量 | [活力数据边界](../ACTIVITY.md#数据边界) |
| [countdown-picker.png](countdown-picker.png) | 2026-10-25同版倒计时预设，灰色时间盘，主机LVGL渲染 | [本轮证据](../evidence/2026-10-25/ui-alignment.json) |
| [countdown-running.png](countdown-running.png) | 同轮倒计时运行，左灰右蓝，示例时间 | 同上 |
| [brightness.png](brightness.png) | 2026-10-23亮度页面主机渲染，自动模式演示状态；截图本身不证明光感效果 | [亮度软件记录](../evidence/2026-10-23/brightness-page.json) |
| [compass.png](compass.png) | 2026-10-24指南针主机渲染，305°为演示输入，保留未校准提示 | [指南针软件记录](../evidence/2026-10-24/compass-live-data.json) |
| [ota-waiting.png](ota-waiting.png) | 2026-11-20 OTA 接收器等待连接，主机LVGL渲染，侧键退出版 | [接收器侧键退出](../OTA-PREPARATION.md#ota-display-side-key-20261120) |
| [ota-disconnected.png](ota-disconnected.png) | 同轮断连页，主机LVGL渲染；02:00 是倒计时初值，不是设备计时观察 | 同上 |
| [b-r2-thin-section.png](b-r2-thin-section.png) | 2026-11-25 B-R2 减薄闭盖装配的两个 X–Z 剖面，名义 CAD 几何，非实物；没有公差、实物装配或佩戴证据 | [减薄装配](../../mechanical/b-enclosure/2026-11-25/B-thin-assembly/README.md) |

[manifest.json](manifest.json)记录文件大小、像素尺寸、当前及原始SHA-256、原本机路径、素材类别和相关证据。原始路径仅作本机追溯，不是GitHub可用链接。既有截图未逐图保存捕获源码提交；新照片拍摄时也未独立读取板上身份，因此capture_source_commit明确为null。相关软件／硬件记录只作语境，不能当作每张图的精确BIN身份。首版明确区别实拍与主机渲染，不把照片收集当作新的功能验收。12个发布素材共23,948,151B，JPEG保留原3072×4080分辨率；首版以原画面可追溯为先，未生成缩略图或重新有损编码。

25日用户指出首页倒计时蓝图与实机观感不一致，并在实施轮确认运行按键“左键灰、右键蓝，与新秒表一致”。两张PNG已由当前官方输出的真实LVGL快照替换，PPM转PNG不改像素；旧SHA及来源保留于manifest的history，原发布字节也可从`ba2dba2`追溯。本轮截图以源码指纹绑定，捕获时尚无最终提交号，不虚填capture_source_commit。照片偏蓝不能作为全局配色标准；新截图不证明设备上已运行此BIN。

2026-12-02 用户从候选中选定三张，均逐字节复制自本机 artifacts，没有裁切、缩放或重新编码，合计 92,689 B；目前 15 个发布素材共 24,040,315 B（首版 12 个之后，两张倒计时 PNG 已重渲染替换）。两张 OTA 图是 11/20 侧键退出版提交前的工作树快照；该版接收器随后安装到原黄山派，真机验收见 OTA 专题，但截图本身不是设备照片。剖面图由减薄装配脚本以默认参数生成，B-R2 尚无实物。各图的 capture_base_commit 记录捕获后紧接的主线提交，capture_source_commit 仍为 null。关机确认页和充电画面这次没有补图。

这些界面使用项目内字体和图片，原有来源与许可见[字体说明](../../ui/xml/fonts/README.md)及[图片说明](../../ui/xml/images/README.md)。本轮未对照片／截图或自有代码新增再授权声明。用户已明确视频后置，未来单独规划完整功能演示；参考[拍摄计划](../REPOSITORY-SHOWCASE.md#capture-plan)，不作为首版图片交付的阻断。
