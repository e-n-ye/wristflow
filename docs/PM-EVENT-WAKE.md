# Product PM／事件唤醒实验 P1

<a id="hibernate-20261202"></a>
## 2026-12-02 黄山派日常关机与开机

设置 → 系统操作 → 关机，确认后保存并停充。关机期间闹钟与倒计时不提醒。12/02 第 2 组验收后，用户将 KEY1 开机改为长按约 2 秒，重新插入有效充电线仍可开机。PR1 使用锁定 SDK v2.5.1 的 `HAL_PMU_EnterHibernate()`。普通息屏与 DEEP 沿用自己的运行期策略。船运是单独的 PR2，按 STATUS 接续。它也从「系统操作」进入，单独二次确认并默认取消，要求拔线及按键松开。约 2 秒的按键退出和插线退出都由 AW32001E 硬件处理，插线退出不依赖固件。[已定供电决策](../hardware/handoff/b-r2/power.md)

- **保存与清理**　Product 关机和 OTA 使用共同退出屏障。设置、运行记录本次代次、最终计步检查点和闹钟写入排空，BLE 暂停。关机另外等待传感器 worker 停机、触摸 BSP 停机回执、LCD 空闲及关屏回执、电机低电平和供应租用释放。PA09 复位低，触摸与显示线置断电安全状态。充电总线归还时先撤 PA10／11 上拉。最后将传感器总线置高阻，再关闭 PA30 和 PA38。SDK 和生成 UI 不改。
- **确认禁充**　充电 worker 先阻止新会话，验证芯片 ID、CEB=1、WATCHDOG=00 及输入代次。AW32001E V1.4 第 26 页和第 30、35 页对看门狗超时后 CEB 值表述不一致。关闭看门狗并读回是关机准入条件。失败时保留电源与 IDLE、显示“未能确认停充，手表仍在监控。请拔下充电线后重试。”后息屏，worker 复查。晚到的回执不会触发已取消的关机。故障注入仅允许主机测试或专用验收构建。
- **唤醒槽**　黄山派 PA34 高有效，PMUC 槽 0 用高电平，进入前确认松手。UM5201 V0.8.8 表 3-3（印刷第 31、38 页）定义独立的两个 16 位计数字段及 PMUC 低速时钟选择，锁定 BSP 选择 LRC32，SDK 低功耗指南明确用 `WKUP_CNT` 设置外部信号持续门限。槽 0 配 64,000 拍，按标称 32 kHz 约 2 秒。硬件在 CPU 唤醒前完成资格判定，启动链和首帧耗时不进入长按累计。PA44 仍为上升沿、5 拍，板级两个输入保持无内部上下拉。插线启动先出正常首帧，然后按现有资格检查评估自动充电。KEY1 若仍按住则等松手再启用运行期按键。开机振动等黄山派电机线接回或 B-R2 实物，留作后续。从 Hibernate 恢复按冷启动读取 NOR，RTC 以实测连续性为准。
- **提交关口**　诊断输出在屏蔽中断前完成，屏蔽后重新检查保存和禁充回执。固定 Product 控制台 `uart1` 仅 RX 用 DMA，串行 TX 轮询 TC，可能等待硬件，已移出关中断区。GPIO／复用 HAL 使用查表和寄存器访问。失败时恢复六个相关 pad 的复用及上下拉、RTC `PAWK1R/2R` 和 PMUC `CR/WER/WKUP_CNT`。锁定的 52x 没有 `PAWK0R`，`HAL_PMU_SelectWakeupPin` 的该写入由宏排除；GPIO 方向和电源轨切换仅在所有可失败检查通过后进行。

**真机验收**　原版两组结果见下文。长按修订版只复验①，仅电池关机后短按应保持黑屏，长按约 2 秒才正常启动，核槽 0、RTC 与保存记录。②保留 `2026120201` 的带线组证据，修订只改变槽 0 门限和失败回退，槽 1 的上升沿、5 拍及 USB 启动策略沿用。③停充失败的真机组仍待专用验收构建。写入、烧录、进 Hibernate 均单独取得授权，按键、插拔及目视通过问题对话框确认。[操作者流程](HARDWARE-TEST-WORKFLOW.md#operator-confirmation)

**本地验证**　`scripts/Simulate.ps1 -BuildOnly` 通过 100 项，含确认页字形与取消／提交、看门狗写后回读失败、锁释放后的复查和 I²C 上拉先于共享电源切换。初版普通 Product 主镜像 3,038,744 B，SHA-256 `a2d7972eb83c7e77f096700fb51ec5e8066a1dca45a595c78a0f030ace9e4c3a`，本机构建报告 `artifacts/product/20261202-184647-206/result.json`。ELF 反汇编确认触摸停机线程调用项目 BSP 回执包装。长按修订后主机仍为 100/100，`scripts/Build.ps1 -Example product -Jobs 6` 构建通过，报告 `artifacts/product/20261202-190831-216/result.json`。主镜像 3,038,960 B，SHA-256 `24a4a2647a9fa9a8cccd5470259db17e52844b8af78a214ae582a9cc0e08115f`，OTA 签名候选 `2026120202`，包 SHA-256 `332e2fb27b49eb3775ff609f6d31e45a9998ce935138040d8c27cb3c518a0bcd`。

**救援**　低电时 KEY1 可能达不到有效电平，只能靠插入有效 USB 唤醒或恢复供电。若应用未进入表盘，优先核对板载 USB，获准后沿用 CH340／RTS、Boot ROM 与官方下载程序，备份后只恢复受影响区并读回。若仍无法恢复，取得操作者确认后，先拔下黄山派电池插头，再接回电池或只插 USB 冷启动。RTS 或全掉电后核对 RTC 有效性。船运插线退出由 AW32001E 硬件完成。现有有线证据来自 OTA；Hibernate、船运和当前候选的救援边界仍待核。PPK2 定量与续航另验。[OTA 有线救援](OTA-PREPARATION.md#ota-acceptance-close-20261120)

<a id="hibernate-hardware-20261202"></a>
### 2026-12-02 同版真机证据

原黄山派、原电池、板载 CH340 COM5／1-1.1。逐项重哈希确认 `3b588d2` 构建和签名包 `2026120201`，包 SHA-256 `1501866ae0dda9f0d3c1252117693c4945b0ecbe6bd32cc96e9d873b4079c67b`。安卓发送 1,484 块，固件提交 3,038,744 B，串口确认 A 槽先试启动、再稳定启动，用户看到相同版本更新成功。

| 验收 | 现场观察 | 串口证据 |
|---|---|---|
| ① 仅电池 | 拔线并从界面关机，等黑屏后短按 KEY1，进入简洁表盘，触摸正常。该旧候选的短按行为已被后续长按决定取代 | 恢复后 PMU 模式 2、WSR `0x08`（槽 0），运行记录 boot 102→103、保存代 317→319、失败 0。已落盘计步仍为第 536 代，日标识 20768、小时掩码 `0x07ffff`。RTC 04:07:55→04:10:09，主机间隔 133.6 秒。前后均为 2000 年未校准日期，确认这段走时连续，未验证有效日期下的今日计步呈现 |
| ② 充电中带线 | 留线约 10 秒无重启，拔线约 10 秒不醒，插回直接进入表盘 | 前态 PG=1、`REG01=0xa4`、`REG08=0x52`、VBAT 约 3.935 V。关机前读回 `REG01=0xac`、`REG05=0x1c`，触摸及 LCD 停机回执齐全，提交保存代 320、PMUC `CR=0x000a2901 WER=0x0000001e`。返回后模式 2、WSR `0x10`（槽 1），boot 104、保存代 321、失败 0。RTC 到 04:12:12，与间隔约 123 秒一致 |

串口在第一组物理拔线前主动关闭，第二组拔线使被动监听按预期结束。各段串口和临时亮屏租约已释放。原流存本机 `artifacts/shutdown-hibernate-device-20261202/` 的 `ota`、`group1-before`、`group2-before-and-shutdown`、`group2-after`。停充失败的设备组留待专用验收构建，电流留待 PPK2。

#### 长按修订候选 2026120202

同一原板接收 1,485 块，3,038,960 B 正文进入 B 槽，串口看到试启动、健康交接和稳定启动。操作者确认显示 2026120202 更新成功。

第一次仅电池试验，短按保持黑屏。操作者事后确认，随后长按时一直按住 KEY1，期间没有松手。串口模式 0、WSR `0x40` 确认为持续按住触发的 PWRKEY 复位。复位后表盘和触摸正常。RTC 从 04:34:20 到 04:37:09，仍为未校准日期，运行记录 boot 106→107、保存代 325→327、失败 0，旧计步检查点第 536 代仍在。

同版只补查槽 0。操作者用手机秒表按约 2.2 秒后松手，恢复正常表盘后接回 USB。串口模式 2、WSR `0x08`，确认由 Hibernate 槽 0 唤醒。RTC 从 04:39:00 到 04:40:24，主机间隔 84.5 秒。运行记录 boot 107→108、保存代 327→329、失败 0，旧计步检查点第 536 代和小时掩码 `0x07ffff` 均保留。首次持续按住的时长没有计量，无法从这两次观察确定复位阈值。日期在整个验收前后都未校时。

本机原流为同目录下 `longpress-ota`、`longpress-before`、`longpress-after`、`longpress-timed-before`、`longpress-timed-after` 各自的 `uart.bin`。末次 SHA-256 `41f4ec758800d8383e74b851eff15d1510c7cb25264e8a0e4245bcd1929d63cd`。采集结束已释放临时亮屏并关闭 COM5。PA44 保留原版证据，修订版没有再做带线关机。

#### 12/10 KEY1 唤醒的首帧和反馈

黄山派 KEY1 为 PA34 高有效。PMUC 槽 0 已用高电平模式和 64,000 拍持续门限，资格判定发生在 CPU 运行前。PA34 持续高还有单独的 PWRKEY 强制复位路径。两者分别对应已有真机的 `WSR=0x08` 与 `0x40`。同版历史只证明「按约 2.2 s 后松手」可从槽 0 唤醒，以及另一轮未计时长按触发了复位。是否在合法短窗内按住即可检测到 CPU 启动、复位阈值及面板何时实际变亮，需同窗测量。[SiFli 52x 低功耗指南](https://docs.sifli.com/projects/sdk/latest/en/sf32lb52x/app_note/low_power.html) · [PA34 强制复位 FAQ](https://wiki.sifli.com/en/faq/mcu/system.html)

12/10 首帧修复版以表盘占位。Product 检出槽 0 唤醒后，在常规服务收尾和充电资格检查前提交首帧，限时等 LCD 空闲再恢复设置亮度。随后非静音尝试播放一次 300 ms、50% PCM 峰值提示音。无声音请求且振动允许时尝试一次 100 ms 脉冲。

<a id="boot-splash-integration"></a>
#### Product 开机动画接入

- 长按 KEY1 由 Hibernate 模式且 `WSR.PIN0` 判定，保留首帧提交、限时 LCD 等待、恢复亮度、提示音或振动的顺序。Product 从原曲线的 60 ms 处开始播放，首帧字样约 43% 不透明，细线已展开一小段，帮助用户在听到声音前看到松手提示。播放窗口仍为约 1.5 s。
- 插 USB 由 Hibernate 模式且 `WSR.PIN1` 判定，动画结束后使用 [一次性充电画面规则](CHARGING-UI.md#charging-hibernate-usb-wake)。复位、掉电后的冷启动、硬件船运退出后重新供电，都走 Product 公共开屏路径。船运入口仍按原计划另行交付。
- OTA 试启动和稳定重启各播放一次。版本取与「关于」相同的已验证映射版本，缺少版本时隐藏该行。动画删除后才创建 OTA 全屏提示，试启动的健康确认仍从「正在完成更新」首帧提交起等待至少 3 s。
- 首帧亮起后，电源、计步和充电 worker 继续启动。动画期间 UI 线程处理 LVGL 帧，业务事件留待交接后消费。触摸被丢弃至首次松开，KEY1 也在动画结束且检测到松手后才启用。普通息屏计时从交接时起算。

**PWRKEY 强制复位门限**　UM5201 V0.8.8 表 3-3（印刷第 38 页）给出 `PWRKEY_CNT.RST_CNT` 默认 `0x186a`，PA34 高电平保持 `RST_CNT × 16` 个 `CLK_WDT` 周期触发复位。表 2-5 给出 `PMUC.CR.SEL_LPCLK` 的时钟选择。锁定 SDK `421126d9` 的黄山派 BSP `sf32lb52-lchspi-ulp_base/bsp_init.c` 选 LRC32，52x `HAL_PMU_EnterHibernate` 保留它。检查黄山派板级、52x 启动加载器源码和 Product 后，未发现对 `PWRKEY_CNT` 的配置写入。按标称 32 kHz 推算默认门限为 **约 5 s**，从 PA34 拉高起计。官方 FAQ 的通用 10 s 说明和 SDK 部分其他板卡的 10 s 显式配置不能作为黄山派的默认值。原板约 2.2 s 松手成功和未计时长按复位与推算一致。Boot ROM、实际寄存器值和 LRC 偏差仍待实测，本轮保持 PMUC 门限。[52x 用户手册](https://downloads.sifli.com/user%20manual/UM5201-SF32LB52x-%E7%94%A8%E6%88%B7%E6%89%8B%E5%86%8C%20V0p8p5.pdf#page=51) · [SiFli FAQ](https://wiki.sifli.com/en/faq/mcu/system.html)

**最小门限复验（待授权，未上板）**　原黄山派仅电池进入 Hibernate。若现场已有只读寄存器采集能力，先回读 `PWRKEY_CNT` 与 `CR.SEL_LPCLK`。用同一时基记录 PA34 上升、屏幕首个可见帧及启动标记。先按到动画亮起立即松手，预期一次 `WSR=0x08` 启动。重新关机后再做一次持续按住，从按下开始计时，看到第二次启动即松手，最长 7 s。随后核对第二次 `WSR=0x40` 和复位时间。若在上限内未观察到复位，记录实际窗口并结束，留待核查寄存器和时钟。历史证据只用于解释门限，当前固件的首帧、输入、充电和 OTA 时序均待上板。

<a id="boot-splash-builds"></a>
**软件验证**　基线 `1917acb`，候选 `f5aad14`，同一工作树、锁定 SDK 与 Arm GNU 14.2.1。UCRT64 GCC 的新 Ninja Debug 构建目录执行 `cmake -S tests -B <新目录> -G Ninja -DCMAKE_BUILD_TYPE=Debug -DCMAKE_C_COMPILER=<UCRT64 gcc>`、`cmake --build <新目录> --parallel 10` 和 `ctest --test-dir <新目录> --output-on-failure`，107/107 通过。覆盖可见首帧、普通带线启动无请求、USB 唤醒满电展示及一次性消费。首次主机构建目录过长导致 GCC 无法写入依赖文件，改用较短的新目录后通过。

| 固件命令 | 基线 `main.bin` | 候选 `main.bin` | 同一工作树本机报告 |
|---|---:|---:|---|
| `pwsh -NoProfile -File scripts/Build.ps1 -Example product -DevUsbUart -Jobs 10` | 3,469,144 B | 3,470,496 B（+1,352 B） | `artifacts/product/{20261210-215733-684,20261210-220005-247}/result.json` |
| `pwsh -NoProfile -File scripts/Build.ps1 -Example ui_demo` | 3,105,780 B | 3,105,780 B（+0 B） | `artifacts/ui_demo/{20261210-215901-722,20261210-220125-658}/result.json` |

两个目标均编译及产物检查通过，候选主镜像和报告中的源码哈希已重核。首次固件构建因独立工作树缺少已锁定 SDK 路径而停在环境检查，接入已有锁定 SDK 和已安装工具后重建。未上板。

<a id="dev-usb-uart-idle"></a>
## 2026-12-03 黄山派开发版带线息屏串口

原版板载 CH340N 无 DTR，RTS# 接复位。HCPU UART1 使用 PA18／PA19，PA18 超出锁定 SDK 的专用 HPAON 唤醒脚范围。开发版复用 `WF_BOARD_CHARGE_PRESENT_PIN` 的启动采样及双沿 GPIO／AON 检测，将 VBUS 纳入 Product 持有 `PM_SLEEP_MODE_IDLE` 的条件。无论是否在充电，VBUS 高电平都维持 IDLE 请求，供电线或墙充也会触发。充电资格仍由 AW32001E 的 PG 等条件判定。拔线释放 VBUS 条件，亮屏或 `wf_pm hold` 仍可独立保持。既有 KEY1、显示策略、Hibernate 和 AW32001E 配置沿用原路径。`wf_pm status` 的 `[pm-usb]` 行的 `vbus_hold` 字段只在开关启用时输出，值随 VBUS 条件变化。[板卡资料](https://wiki.sifli.com/board/sf32lb52x/SF32LB52-%E9%BB%84%E5%B1%B1%E6%B4%BE.html) · [构建口径](BUILD.md#dev-usb-uart-idle)

`wf_ota status` 在串口命令线程直接回执。`wf_ota prepare <token>` 到达息屏 UI 循环时，只有有线请求进入原有保存交接流程。该入口使用一次串行化的实际 VBAT 读数，保留原电压、保存与停充守卫，跳过 LVGL 刷帧。六秒交接窗内如果没有 RTS，原流程释放占用并回 `expired`。支持情形限于运行期开发版，主机等待唤醒与常亮续期按 [STATUS 当前区](STATUS.md#current) 接续。

同版实机验收分两段。先在原黄山派接电池及板载 USB，关闭 AOD 和临时常亮，确认 PG 有效且无活动充电，等待自然息屏。用串口状态、PM 计数及有线 `prepare` 的同令牌 `ready`／`expired` 验证，保持 KEY1 未按下。然后关串口并让设备拔线继续息屏，留足观察时间后接回，用串口复核 Deep 计数或补偿 ticks 增量与恢复时的 VBUS 请求。必要时记录充电画面自动点亮与计数的时序。PM 计数只记录 SDK 路径。电流与续航用关闭此开关的功耗基线另测。

<a id="current-power-system"></a>
## 2026-10-14 当前系统与低功耗说明

2026-10-23 AOD增量：[独立驻留](AOD.md)在用户时段内保持面板供电和IDLE保护，按分钟提交并有限像素位移。样式按需求使用已有服务：居中时间／日期不请求电量；左上电量样式复用现有power worker，在AOD开始／墙钟分钟各显式异步请求一次，完成事件只更新AOD内容，不唤亮正常页、不形成下一采样请求。无新增采样timer／线程，普通黑屏仍停止并清缓存；计步／腕／充电安全服务沿自身契约。新值服从原15秒有效性，失败显示`--%`，不把上一分钟缓存当成新测量。8%为亮度请求，物理深睡及功耗仍未知。

2026-10-20至21日腕增量：[原生AWT亮屏](HARDWARE-CAPABILITIES.md#native-wrist-wake)默认关闭，保存开启后PA31上升沿IRQ／AON索引7通知原IMU worker，完整清源验证后发独立事件128；main专用唤屏不复用KEY导航，KEY同批优先。持续等待不持本owner的IDLE，不新增100ms周期；失败停用继续保留责任。精确`751de5f5…`已有[实际LCD息屏→IRQ→亮屏、关闭不亮及普通reboot恢复](evidence/2026-10-21/native-wrist-wake-hardware.json)的有界设备结果；该轮PM enter／exit／deep_ticks均0且SDK IDLE仍1，不能写成物理DEEP或深睡腕唤醒通过，更不推导电流／续航。下方基线与旧C2边界保留原版本。

2026-10-19计步增量：[原生今日步数接口](ACTIVITY.md#native-daily-steps)使IMU在Product启动后持续执行片上计步，HCPU亮屏约1秒／息屏约60秒恢复I2C读取；事件timeout使用锁定SDK tickless定时路径。仅准备／读取／清理序列持本服务IDLE，正常等待释放；未确认停止保留FAULT责任，计数更新不主动点亮屏幕。此项覆盖下文旧基线“没有使用IMU”的运行状态，不等于新负载下已实测DEEP计数连续性或省电；硬件及增量电流仍待本版验证。

10-15 状态梳理：下文机制核验与旧设备结果保留原版本；最近已确认 BIN `0794fb9d…` 还有仅电池页面／KEY1 及短时双电源禁充回读，见[同接记录](CHARGER-PREFLIGHT.md)。用户当前确认电池连接，屏幕 `USB` 仍是缺失数据占位。没有新增长时、驻留、电流或续航测量。无任务轮询／退出清理等软件改进可以独立推进，其省电收益在具备仪器后另验；完整 H2／功耗基线不作为普通功能开发的统一前置，分层方法见[验收说明](ACCEPTANCE.md#validation-20261015)，当前任务仍只见 STATUS。

本节 PM 机制说明沿用 `e194d06` 的源码核验；后续 PR #59 的 PSRAM 修复已合入 `e31c8c5`，本轮该基线上的默认禁充镜像 `3c2985b4…` 已构建／write／verify，并取得 USB 启动回读及仅电池页面／KEY1 有界反馈，完整版本见[充电前置](CHARGER-PREFLIGHT.md)。没有测流。后续历史 P1 的“默认 hold”“BLE 永久等待”不能覆盖本节。用户已决定延期正式功耗测量，前序 [粗测操作单](ACCEPTANCE.md#first-power-session) 留作历史方法；活动项只见 STATUS。

**成熟度说明：目前完成的是基础休眠／恢复接入，整机低功耗优化与实测闭环尚未完成。** 停 UI、关显示和释放阻睡请求已有实现；后台唤醒频次、所有外围供电／时钟／引脚、BLE 实际参数及唤醒来源尚未完成系统性优化；原保存线程100ms轮询的当前更正见下方保存线程说明。BLE 保持连接所需的无线活动是必要负载，优化目标是满足体验下减少其占空比；不能把所有唤醒一概视为无效，也不能由 Deep 计数宣称达标。

### 系统怎样工作

```mermaid
flowchart TD
    Phone[手机 Gadgetbridge 测试版：时间、通知、天气] <-->|BLE| Ble[BLE 队列与解析线程]
    Ble --> Data[真实数据缓存与有效性]
    Data --> UI[Product 主线程：LVGL 界面、导航、显示策略]
    UI --> Store[异步保存：设置、布局、闹钟配置]
    Clock[RTC 日历时间／单调计时] --> Timer[闹钟与倒计时后台服务]
    Timer --> Event[事件邮箱]
    Ble --> Event
    Key[KEY1 按键] --> Event
    Imu[内置AWT / PA31 IRQ，用户开关] --> ImuWorker[原IMU worker：配置与清源验证]
    ImuWorker --> Event
    Event --> UI
    UI --> PM[应用休眠许可]
    PM --> SDK[RT-Thread 与固定 SiFli SDK：驱动、BLE、PM]
    SDK --> HW[黄山派：主控、AMOLED、触摸、Flash 等]
```

这张图是职责和数据流，不是完整线程清单。`apps/product` 是实际产品，`ui_demo` 是固定数据演示，`bringup` 是诊断目标。板载 RTC 提供日历时间，手机可校时；倒计时使用持续时间／截止状态。FlashDB 保存设置、布局和闹钟配置；通知历史当前在 RAM，不能承诺重启保留。界面有真实通知归组与最多十条消息历史、天气／AQI、秒表、倒计时、闹钟和呼吸引导；具体设备结果按各专题版本记录。心率／血氧等未接入能力仍表示不可用；画出了卡片不等于存在传感器数据。`USB` 是开发条件标记，不是电源自动识别或电池百分比。

### 已经实现的基础休眠机制

| 机制 | 实际行为与来源 |
|---|---|
| 自动变暗、息屏 | [display_policy.c](../core/display_policy.c) 按设置推进显示状态；手电筒、临时常亮及呼吸训练等亮屏申请有独立条件。测量要记下这些状态 |
| 息屏停止 UI 定时处理 | [main.c](../apps/product/src/main.c) 的 `screen_off()` 停 LVGL timers，等 LCD 空闲，关闭触摸／显示，主线程阻塞等待事件；不是继续每 20ms 刷一遍黑画面 |
| 自动放开深睡限制 | [product_pm.c](../apps/product/src/product_pm.c) 为 `allowed = true`；基础条件为 `!allowed || !display_off`，亮屏及恢复首帧期间持有 idle 请求。息屏后的最终选择还取决于其他服务的请求及[开发版 VBUS 条件](#dev-usb-uart-idle) |
| KEY1 与事件恢复 | KEY1 配为 AON 唤醒；手机后台事件、闹钟、倒计时可唤醒处理。事件发生不必亮屏：是否预览由通知／勿扰／当前会话决定。需亮屏时先持锁、恢复显示触摸、画完首帧再提亮 |
| 后台计时不依赖画面刷新 | [product_countdown.c](../apps/product/src/product_countdown.c) 与 [product_alarm.c](../apps/product/src/product_alarm.c) 使用独立 RT 软 timer 和权威状态；息屏仍可到期，再投递事件给 UI |
| 减少无意义重画 | 亮屏主循环仍有 1–20ms 事件等待、250ms 数据检查，但时间等字段未变化时不因此重画静态页；息屏不走这个亮屏循环 |
| 可做 PM 对照 | `wf_pm hold` 暂时阻止应用放行深睡，`wf_pm allow` 恢复；`status`／一次性 `sample` 只提供诊断。它们不是电流表 |

Product 的 [proj.conf](../apps/product/project/proj.conf) 开启 `BSP_USING_PM`、`PM_DEEP_ENABLE` 和 BLE。这里的 Deep 是 SDK 的模式名称：许可打开、软件路径执行、实际驻留、低电流，是不同层次的证据。

KEY1 有效输入还受板级供电条件影响：官方设计按钮 SW1 接 PA34 与 VBAT。本轮无电池 USB-only、CEB=1 时 KEY1 无响应；禁止 DEEP 后也复现，串口及软件唤醒正常。用户切换为仅电池后，页面和两次自然息屏 KEY1 正常。实物节点电压未测，不能把该条件描述为 PM 全部失效或充电通过；具体限制见充电前置。

### 仍然会唤醒或耗电的部分

- **当前保存线程已按事件／期限等待**：2026-10-29接入核算按`76b1d2a`复核，[product_settings_store.c](../apps/product/src/product_settings_store.c)的`wf_store`无任务时无限等待，有任务按保存／重试期限等待；不再是旧`product_services.c`的100ms轮询。闹钟和计步另有保存拥有者，统一FlashDB互斥；Flash写入／GC仍是实际负载。旧版本100ms观察保留在下方历史，不作为当前源码事实；尚无测流结果证明降低了多少功耗。
- **BLE 保持连接仍要收发无线包**：Product worker 等消息队列，等候上限由天气请求剩余时间或三小时检查期限决定（[product_ble.c](../apps/product/src/product_ble.c)）；这不等于无线电每三小时才活动。断连时也可能继续广播，应把状态记为“未连接／广播”，不能写“蓝牙关闭”。
- **后台日程仍有定时检查**：运行中的倒计时按最长五分钟分段；闹钟调度即使没有有效到期项也有最长五分钟等待（[alarm_schedule.c](../core/alarm_schedule.c)）。这些是软件等待上限，不是整板连续睡眠时长。
- **板级电源有额外负载与联动**：USB 转串口、供电转换及板载器件可能耗电；锁定 SDK 的 LCD 上／下电还操作 3.3V、传感器相关供电和音频 PA。没有测量前不能断言这些器件已全部进入最低电流状态。
- **未完成整机省电收尾**：没有 MAX30102 采样／LED 关断服务，没有已接入的电机提醒，没有电池充电安全闭环和电量标定；抬腕 C2 未合入本主线，单击触摸唤醒未开放。不能因为没有使用 IMU 就断言其芯片物理断电；BLE 参数、全部驱动约束及常驻负载还未逐项做功耗优化。

### 哪些已经在板上验证，哪些没有

历史 P1 的 USB 实验确认过 PM allow／hold 对软件计数的影响、息屏接收通知、KEY1 多轮恢复；后续通知／倒计时／闹钟／呼吸专题各有其版本的有界 USB 结果，本轮禁充镜像取得仅电池页面与两次自然息屏／KEY1 用户反馈。**尚无电流、脉冲能量、精确深睡驻留、整套当前版本长测或电池续航数据**。PM enter／exit／deep_ticks 含 SDK 准备和恢复路径，不能换算成微安或睡眠占空比。

正式测量恢复时需能记录电流随时间、睡眠小电流与唤醒／电机峰值，并同时掌握供电电压、测量压降、采样条件和事件标记；采用固定夹具与可重复运行的场景，测量窗口避免依赖临时串口操作。先自动运行还是事先设定后断开调试链路，由仪器和供电方式确定；不在本轮采购或预设型号。需要回答的仍是亮屏／息屏差额、allow／hold 对照、事件能量和退出后恢复。USB 分轨用于定位，电池端测量用于整机能量预算；自制 PCB 仍需供电、PPG 原始信号、驱动与尺寸证据。

## 2026-10-10 倒计时截止与事件

下方 P1 为 2026-09 历史版本；现版 PM 启动默认允许息屏自动深睡，亮屏 / 首帧恢复仍持有应用 idle 请求，配置与实现以 `product_pm.c` 为准。本轮新增 `WF_EVENT_COUNTDOWN`，邮箱接收掩码同步纳入；事件只提示主线程读取权威服务状态，不传递“这个位出现几次”的任务计数。

独立一次性软 timer 在线程上下文推进倒计时，与 LVGL handler 无关；长任务按安全的最长 5 分钟等待段重算，SDK / 时钟证据、旧 callback 竞争与 getter 不推进状态的验证见 [COUNTDOWN 第二轮](COUNTDOWN.md#round2)。屏幕关闭期间，新待交付到期事件经覆盖宿主准备暗屏首帧并唤醒；30 秒后的已交付提醒保留，旧事件不重复唤醒，KEY1 再次展示。没有新硬件操作，真实 LPTIM / Deep 唤醒、计时误差、压力和电流仍须同版设备验证；已知存储 100ms worker 本轮保留，不能把等待段直接等同于整板连续休眠时长。

2026-09-27。用户确认第二批采购全部下单，并继续昨天的 A → P → B 顺序。A1 已取得真实手机链路；本轮只在同一 Product 核验 PM 和事件恢复，完整通知 UI 随后接入。沿用 PR #24 中 P 首轮最多 4h 的有界定位范围，USB 供电，未接电池，无电流或续航结论。

## 实现与可回退边界

- 工作树复用 `C:/Users/13984/.codex/worktrees/ble-first-link/wristflow`，新分支 `codex/product-pm-wake` 基于 BLE 记录 `8df22c3`；原目录用户改动保留。SDK 及子模块仍锁定，源码零修改。
- Product 开启 `BSP_USING_PM` 与 `PM_DEEP_ENABLE`，保留 BLE；不开启 Standby、触摸唤醒、GUI_APP_PM 或高频 PM_DEBUG 输出。锁定 SDK 的 HCPU Deep 策略门限为 30ms。
- 新增 `product_pm.c/.h` 统一 KEY1、手机事件及一次性采样事件。启动默认禁止深睡；亮屏和恢复首帧期间持有应用的 `PM_SLEEP_MODE_IDLE` 请求。`wf_pm allow` 只在屏幕已关闭时放开该请求，`wf_pm hold` 可撤回，重启再次默认禁止。其他 SDK 驱动自己的请求保持原样。
- KEY1 配置 PA34 对应的 AON 双边沿唤醒。手机事件由 BLE worker 完成解析，再通知主线程；息屏主线程处理后台事件后继续等待，不因此亮屏或导航。通知 UI 的预览／浮窗／勿扰将在 B 增量接入，不在 P1 中伪造。
- LCD 关闭前等待 busy 清除，关闭 API 为同步；触摸关闭为异步，但驱动持有自身 idle 请求并在 deinit 时删除 FT6146 100ms timer。唤醒恢复显示前应用重新持锁，仍等待首帧完成才提亮。
- `wf_store` 无工作时每 100ms 醒一次，本轮先保留这项已知睡眠扰动条件，不同时改持久化协议。BLE worker 阻塞等待消息队列。单次测量不能代表连续长睡或长期稳定性。

```text
wf_pm status
wf_pm allow
wf_pm hold
wf_pm sample
wf_pm wake
wf_ble status
```

`allow` 自动安排 5 秒后的一次采样，`sample` 也只安排一次；没有常驻采样线程。`wake` 是诊断唤醒，必须与真实 KEY1 的证据分开。串口本身可能扰动运行，原始日志只留本机忽略目录。P1 初版放开 PM 后，串口 `sample/status` 命令曾未收到响应；未启用 UART AON 唤醒，不保证深睡时输入串口能被接收。诊断先按 KEY1 让界面亮屏、应用持锁，再执行命令；不要把串口不响应直接当作 BLE 失联或复位。

## 证据含义

`rt_pm_notify_set` 在关中断上下文中仅更新计数，线程上下文才打印。`enter/exit` 记录尝试和返回；`deep_elapsed/deep_ticks/max_ticks` 记录 SDK Deep 路径返回后的补偿 tick，可能包含驱动 suspend、WFI 前后准备与恢复耗时。待处理中断导致 WFI 立即返回也可能出现正 tick，因此这些值不等于精确硬件驻留时间或功耗。结合 SDK 路径、唤醒源和事件功能验证描述软件休眠路径，硬件功耗另测。

独立审查未发现确定的应用 idle 请求泄漏或同批 PHONE/KEY 丢键；不覆盖真实线程压力、驱动异步时序或 WFI 驻留。主机测试直接编译实际 PM 适配器，使用 RTOS/PM mock 核对重复 allow/hold、十轮开关屏请求配对、混合事件、tick 回绕及回调无 I/O。

## 构建与当前验证

主机配置、Ninja 构建和 CTest 退出 0，14/14 通过；记录 `artifacts/ble-validation/pm-host-result.json`，日志 `pm-host.txt`，产物 `artifacts/host-pm/`。Product 命令仍为 `pwsh -NoProfile -ExecutionPolicy Bypass -File artifacts/build-isolated.ps1 -Example product`，底层官方 `scons --board=sf32lb52-lchspi-ulp -j6`；构建不烧录。

首版 Product 构建记录 `artifacts/product/20260927-155232-915/result.json`：退出 0、产物校验通过，266 个工程源哈希一致。首版主 BIN 3571600 B，SHA-256 `ae000f347bfae6f5f43889be92b9e4700fc92207c51dd968599450bc77ffd7d0`。上板发现诊断行超出 SDK `RT_CONSOLEBUF_SIZE=128`，尾部截断；现拆成短行，并在主机测试用最大 uint32 计数验证每次打印长度小于 128 字节。

修正版主机 14/14 再次通过，日志 `artifacts/ble-validation/pm-host-final.txt`。最终构建 `artifacts/product/20260927-161624-537/result.json` 退出 0、校验通过、266 个源哈希一致。main.bin 3571648 B，SHA-256 `60d2ad2d050ff19c909af307bdd10406f6c5a4eb0172ba27870ca770e9dc72e4`；bootloader 58496 B，`e59d70db44367d524fbb46a8a014ce0092462e86959d101a8e2e00ad27bb5e21`；ftab 11288 B，`7aa8fe564a0adf3025c718f28319a64d7b1e933cc9e5a5365e7fe5fc5c22bec0`。版本沿用 Python 3.13.15、SCons 4.10.1、Arm GCC 14.2.1。SDK 既有告警未抑制。

## 初版硬件发现（日志修正前）

COM5 CH340 的三镜像烧录/verify 退出 0，作业 `j-uqql98`；地址仍为 ftab `0x12000000`、bootloader `0x12010000`、main `0x12020000`，未写设置区或整片擦除。串口作业 `j-hb2djo` 从 16:10:49 至 16:17:55，正常关闭退出 0；一次受控 RTS 复位 150ms，1Mbps 8N1。启动恢复原有三页布局、亮度 47，手机自动连接／订阅、MTU=131、校时 result=0。

用户确认默认禁止深睡时显示／触摸正常，并关闭手机蓝牙。16:13:31 未连接、屏幕关闭时 hold 状态 enter/exit=0；`allow` 后 own_idle/sdk_idle=0，5 秒采样 enter/exit=54、deep_elapsed=49、deep_ticks=4997、max_ticks=104。尾部 wake 字段被日志缓冲截断，不能补猜。16:15:39 KEY1 唤醒，先重新持锁、随后完成首帧并亮屏；用户确认显示／触摸正常，再恢复蓝牙。重新连接 MTU=131、校时 result=0。后续串口 sample/status 无响应，SDK Deep 路径内 UART 行为按上方限制处理。

这些未连接结果仅对应首版；修正版对应结果如下。日志修正未改变 PM 决策，但不把旧记录自动当作新固件全部验收。

## 修正版硬件结果

最终三镜像写入／verify 作业 `j-2bs3v5` 退出 0，地址与首版相同。串口作业 `j-y5nyta` 于 16:20:33 打开 COM5，受控 RTS 复位 150ms；16:20:50 手机自动连接、MTU=131、RTC 校时 UTC=1790497249/result=0，重新订阅成功。

- **已连接、息屏对照**：16:21:22 hold 状态 enter/exit=0、own_idle/sdk_idle=1、off=1。放开后 5 秒采样 enter/exit=67、deep_elapsed=48、deep_ticks=4956、max_ticks=118、wake=0x4，own_idle/sdk_idle=0，屏幕仍关闭。
- **息屏事件**：16:22:20 和 16:22:38 接收 QQ ID `1790491718/1790491719`；用户确认手机通知到达、板屏仍黑。主动 list 的原始字节均包含指定文本 `PM中文测试456`，公开只保存该测试标记，不保存标题或正文的其他部分。恢复前 phone_off/background 由 2 增至 4，中间没有 screen-on 日志。该计数还包括初始校时／查询，不能全算作通知条数。
- **KEY1 与界面**：用户明确确认五轮自然熄屏／KEY1 唤醒及触摸正常；串口实际记录七轮 allow=1 下的 KEY1 恢复，均有先 own_idle=1、后 screen-on 的顺序。恢复样本 wake=0x40002/0x40006，其中 PIN10 位为 `0x40000`，与板端 KEY1 AON index=10 对应；5 秒采样的 `0x4` 为 LPTIM1。位定义来自 SDK `drivers/cmsis/sf32lb52x/hpsys_aon.h:285–329`。不把这些样本扩大为长期压力验收。
- **撤回**：16:24:40 已执行 hold；用户随后又按 KEY1 配合确认重复 hold 无副作用。16:27:09 再次息屏、allow=0、own_idle/sdk_idle=1，enter/exit 仍为 1947、deep_elapsed 仍为 1261，与撤回时相同，证明运行时门锁阻止后续 Deep 尝试。最终 BLE connected/subscribed=1，messages=2、added=2、updated=0、removed=0、rejected=0、unknown=0、dropped=0。

最后保留运行时 hold 状态，手机连接不主动断开，串口助手通过 stop 文件正常退出并关闭 COM5。本轮通过的是 USB 下 SDK 休眠路径、息屏后台事件和 KEY1 恢复；没有证明精确硬件驻留、休眠电流、电池续航、触摸唤醒或 30–60 分钟联合压力。已知 100ms 保存线程轮询后续可按数据优化。

脱敏硬件摘录和源码／镜像清单见 [pm-p1-hardware.txt](evidence/2026-09-27/pm-p1-hardware.txt) 与 [pm-p1.json](evidence/2026-09-27/pm-p1.json)。下一增量按已确认契约接完整通知中心、详情、亮屏浮窗、息屏预览和勿扰；底层保留后台处理与点亮屏幕的区分，继续使用可回退 PM gate。P 首轮在 4h 时间盒内完成，未扩展传感器负载或无界调功耗。
