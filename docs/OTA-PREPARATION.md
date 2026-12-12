# OTA前置评估与恢复边界

<a id="ota-display-handoff-20261210"></a>
## 12/10 手机 OTA 显示衔接

2026112002 的同次 UART 记录依次出现 Product 请求接收器、CO5300 识别与 `display on`、Loader 安装提交、试启动的 CO5300 初始化和 `trial=1`、健康提交、稳定启动再次初始化和 `trial=0`。这是一次进入和升级后的两次复位。原流在主工作树 `artifacts/serial-awake-20261121/phone-001/uart.bin`，记录了串口顺序与整窗开闭时间，缺少各标记时间戳和亮度视频。逐段黑屏时长、是否闪白及残影无法从历史串口确定。锁定 SDK 的 CO5300 初始化含 10／10／50 tick 的复位等待、120 tick 的 Sleep Out 等待和 Display On 后 70 tick 等待；这些是驱动的程序延时，外加读取 ID、清屏、图形提交及系统启动所需时间。原 Loader 在送首帧前已设 80% 亮度，Product 原先在构建 shell 时启用用户亮度。健康检查以原有 3 s 窗口为下限，仍会等 BLE、存储、禁充和 LCD 空闲。详见[原窗口](evidence/2026-11-21/serial-awake.md)与[试启动契约](#ota-display-pair-b13-20261120)。

软件候选在手机 OTA 入口显示「正在准备更新」，保留退出屏障，成功到达复位准备点后才两级调暗。复位未发生时恢复用户当时的亮度与页面。Loader 接管显示后先设零亮度、提交等待页首帧、限时等待 LCD 空闲，再恢复既有 80%；离开 Loader 前由显示线程限时渐暗，显示失败或超时仍按原路径重启。试启动显示「正在完成更新」，稳定版首帧连同经原有回执验证的成功／回退提示送出，再恢复用户亮度。SDK 初始化本身可能已开启面板，显示命令完成与实际光学效果待同窗验证。沿用签名、安装、看门狗、健康、回退、持久化和有线方案。

### 12/10 用户选定方向 A · 中央圆环

接收器沿用官方导出的命名控件和字库，由显示线程按状态排版。等待、已连接和接收使用中央圆环，接收百分比放在中央，状态和操作提示在环下方。断连用大数字显示返回表盘倒计时，校验、安装、重启及异常用短横线标记。长按退出示例在圆环中央显示按压进度，松手可取消。保留 `ota_state`、`ota_progress`、`ota_value`、`ota_peer`、`ota_icon`、`ota_instructions`、`ota_exit`。已连接页省去样张里的 Pixel 8，操作提示与等待页对齐。

Product 使用黑底居中提示。「正在准备更新」「正在完成更新」用蓝色短横线，成功用绿勾和实际版本号，回退用橙色短横线和回退后的实际版本号。正式结果仍在稳定启动验证回执后显示 6.5 秒。全屏提示自身接收触摸和滑动，不再穿透到被遮住的表盘；成功／回退提示轻点即关闭（主会话审查补充，`artifacts/product/20261210-214354-993` 编译通过，未上板）。保留 #390 的亮度衔接、健康确认以及退出和安装保护。

锁定 SDK 的 LVGL 9.4.0 主机渲染覆盖 18 帧，17 帧与方向 A 样张逐像素一致，已连接页的差异限定在示例名和操作提示区域。对照页 `artifacts/ota-display-ring-a/index.html` 和逐像素比较结果 `pixel-comparison.txt` 保存在 `codex-ota-display-ring-a` 工作树。完整 CTest 106/106 通过。

`pwsh -File scripts/Build-Ota-Loader.ps1 -AndroidReceiver` 构建及产物检查通过，冻结的 `main.bin` 与 ELF Flash 加载跨度均为 **518,988 B**。512 KiB 分区余 **5,300 B**，较历史参考 517,572 B／余 6,716 B 的镜像增加 **1,416 B**。构建报告为本工作树 `artifacts/ota_loader/20261210-212320-794/result.json`。

`pwsh -File scripts/Build.ps1 -Example product -Jobs 6` 和 `pwsh -File scripts/Build.ps1 -Example ui_demo -Jobs 6` 均通过编译和产物检查，报告分别为 `artifacts/product/20261210-212628-046/result.json` 和 `artifacts/ui_demo/20261210-213313-462/result.json`。独立工作树首次验证缺少固定 SDK 路径和工具状态，接入主工作树已有的锁定 SDK 与工具后重跑通过。本轮只做主机验证和编译。

上板复验由主会话安排接收器的有线安装。重点观察 Product 到接收器的首帧和离开前渐暗、是否出现绿屏／闪白／残影、实收百分比、传输期间侧键闭锁、断连倒计时和长按退出，以及试启动后显示的成功或回退版本号。

Product [开机动画接入](PM-EVENT-WAKE.md#boot-splash-integration)后，试启动和稳定重启的首帧均为开机动画。动画删除后才创建「正在完成更新」或已验证的成功／回退提示。试启动的 3 s 健康确认窗口从「正在完成更新」首帧提交起算，成功／回退提示的 6.5 s 从其创建起算。该顺序未上板。

<a id="steps-hold-retry-20261212"></a>
## 2026-12-12 计步补存成功后退出仍超时的修复

**缺陷**　关机和 OTA 都先让计步 worker 保存检查点并确认暂停。保存请求事件只消费一次，首次写入失败时 `hold_checkpoint()` 直接返回。存储层约 5 秒后重试并读回成功，但没有人再确认同一次请求，退出协调器等到 14 秒超时，返回保存失败。数据没有丢，再次发起关机或 OTA 可以成功。首次写入失败才会触发，真机尚未见过。

**修复**　worker 记下仍在等检查点的请求编号，后续周期补存完成后重新确认该请求。重试沿用存储层原有的 3 次上限，不重新计数，也不增加写入。检查点未落盘时仍不放行，已撤销的请求不会被后来的保存恢复。停传感器失败时的处理不变。

**验证**　`product_imu_exit_handoff` 新增三种情况：OTA 和关机各一次「首次失败、同一请求内补存成功」，以及撤销后补存。去掉修复时该用例失败，加上后通过。主机 CTest 109/109，Product 编译通过（`artifacts/product/20261212-165556-076`），未上板。

<a id="phone-ota-20261211"></a>
### 12/11 接收器成对更换与手机 OTA 真机结果

以下由 12/12 回读本机串口和安装记录整理，对象是原黄山派（COM5／1-1.1）。

- **成对更换**：`codex-receiver-pair-prep` 工作树的 `device-install-001` 在应用快照处停止，未进入写入。`device-install-002` 于 12:14 完成，读 89 次、写 9 次，`passed=true hardware_verified=true`，稳定槽 A `2026121005`（第 175 代）正文保持。
- **首次进入接收器（13:14）**：`2026121005` 交接成功，等待连接时按侧键返回，回到稳定 A。之后两次交接均报 `handoff refused`，与[下节](#imu-fault-exit-gate-20261211)的退出闸门问题表现相同。原流为 `artifacts/ui-round-acceptance/ota-run-2026121007/`。
- **完整升级（13:21–13:24）**：RTS 复位后重试。13:21:39 交接到接收器，首帧 604 ms；13:22:26 开始接收，13:23:43 收完签名包，13:24:09 写入完成并提交试启动；13:24:17 B 槽 `2026121007` 以 `trial=1` 启动，13:24:21 出现 `handoff_intent=healthy`，13:24:28 重启后为 `trial=0 services=1`，13:24:48 主动查询结果相同。原流为 `artifacts/ui-round-acceptance/ota-run-2026121007-r2/`。
- **候选**：`2026121007` 由主线 `04e8074` 当日构建 `artifacts/product/20261211-130340-978`，正文 3,487,024 B，签名包 SHA-256 `0c5c72531fe0822cbe96bc98ebe934c086ee1a8321d1477cd65e3cfa1c6f9f24`。

**边界**：发起升级的是旧版 `2026121005`，升级后 IMU 传输失败计数为 0，所以本次没有验证 #409 的故障放行和启动重试。试启动和稳定重启后均显示 `RTC=not synchronized`，归入已登记的复位丢时问题。串口不能证明画面，进入时有无绿屏、「正在完成更新」是否持续可见、成功提示能否轻点关闭，仍待操作者回报。#410 的安装器新 boot 准入也还没有经过一次有线安装。

<a id="imu-fault-exit-gate-20261211"></a>
### 12/11 IMU 故障与 Product 退出闸门

原黄山派更换接收器和配套 boot 后，稳定 A `2026121005` 的 `capture-01/uart.log` 在 44.985 s 进入 OTA 退出流程，59.063 s 报 `handoff refused`，无 `handoff_intent`。`capture-02/uart.log` 读到 IMU `phase=4 end=3 counter_valid=0`（FAULT）、无有效今日计数，计步检查点 `verified=1 dirty=0 failed=0`，运行记录已保存且音频空闲。首次 IMU 传输错误是在 1831–1945 ms 写 0x6a 的 0x12 寄存器，返回 0 字节。两份原流位于主工作树 `artifacts/ui-round-acceptance/ota-diag-20261211/`。换件前的 `2026121005` 快照也出现约 1.8 s 的 0x19 读取失败及 FAULT，见 `codex-receiver-pair-prep` 工作树 `artifacts/receiver-pair-prep-20261210/device-install-002/app-before/before-uart.bin`。前一次 `2026121006` 试启动回退缺少该次串口，计步闸门是有源码依据的候选原因。

[退出协调器](../apps/product/src/product_exit.c) 给各服务约 14 s 保存和静默窗口。计步 worker 现在先尝试保存最后有效检查点，再按请求代次确认停在保持点。FAULT、原生计数无效或没有可写检查点时，只要没有未保存的有效检查点即可确认。已有待写或写失败的有效检查点仍会阻止提交。手机 OTA、有线 prepare、试启动健康回执与关机共用这一规则。健康关机仍核对传感器停止，故障时 Hibernate 的提交路径隔离传感器引脚并关闭电源轨，其他传感器／唤醒 IRQ 所有权仍核对。

黄山派的 LSM6DS3TR-C 继续使用片上计步及原生腕部检测。早期供电钩子在 cold/deep 分支拉高 PA30（U15），`prepare_bus()` 再写 PA30 高电平、等待 10 ms，并配置 I2C3 为 100 kHz、HAL timeout 参数 50。首次 WHO_AM_I 扫描前，启动路径先后两次调用 `prepare_bus()`。屏幕首帧送出后启动传感器 worker，后续动画与初始化可以并行。IMU、LTR-303 和 MMC5603NJ 共用同一个 I2C3 worker 串行访问，充电器使用 I2C2。锁定 SDK 的 `i2c_core.c` 用总线互斥锁提交单条 memory message，`drv_i2c.c` 同步路径调用 HAL Mem Read／Write，应用层的返回长度无法区分 NACK、BUSY 和超时。约 1.8 s 是启动后时刻，既没有电源轨／SCL 波形，也没有 HAL 失败分类，无法确定供电、总线或调度哪项触发了传输失败。

首次日常初始化出现已记录的 IMU 传输失败时，同一 worker 退避 20 ms，至多重做一次原有停止／探测／配置流程，随后输出 `[imu-start] retry=1 recovered=…`。重试发生在累计首份原生读数前，沿用同日持久化基线和寄存器校验。共享电源不关断，运行期原有的只读重试及其统计继续独立。硬件能力依据见[器件核查](HARDWARE-CAPABILITIES.md#2026-10-19-有界核查)和[运行期恢复](HARDWARE-CAPABILITIES.md#imu-transient-recovery-20261026)。

试启动期间，主循环原本已禁止进入物理息屏路径并以 `display_active=true` 轮询，但 UI 定时器能把亮度设为零。现提交「正在完成更新」时申请最长 45 s 的亮屏持有，交接返回时释放，试启动 watchdog 仍按 boot 的期限执行。#390／#397 的 3 s 首帧等待、LCD 空闲、复位前渐暗、稳定启动结果提示及全屏触摸处理继续沿用。

主机 CMake／Ninja 和 CTest **109/109** 通过，日志在本工作树 `artifacts/imu-fault-exit-gate/ctest.log`。新增用例覆盖启动瞬时／持续 I/O 失败、计数无效、有效检查点写失败和补存、旧代次撤销及 FAULT 下 OTA／关机提交。

`pwsh -NoProfile -File scripts/Build.ps1 -Example product -DevUsbUart -Jobs 10` 与 `pwsh -NoProfile -File scripts/Build.ps1 -Example ui_demo -Jobs 10` 均通过编译和产物检查，锁定 SDK 为 `421126d9f476ed8e2a6f0b0ca28a9f241c182e65`。本工作树报告分别为 `artifacts/product/20261211-124850-316/result.json`、`artifacts/ui_demo/20261211-125452-461/result.json`。本轮无设备操作。

最小设备复验由主会话授权后执行。冷启动读 `wf_steps status`，并采集从开机开始的 `imu-start`、`imu-io` 和 `imu-recovery`。如果再次自然进入 FAULT，运行 `wf_ota receiver`，捕获 `handoff_intent=receiver` 后让接收器正常退出或进入获准的升级。一次完整手机升级同时录屏和收串口，核对「正在完成更新」保持可见，随后出现 `handoff_intent=healthy` 及目标版 `trial=0 services=1`。同版有线 prepare 和正常关机仍待设备核对。

<a id="receiver-pair-prep-20261210"></a>
## 12/10 新接收器和配套 boot：有线更换准备（未上板）

本轮只准备软件。接收器和普通 boot 从 `main@313f64f` 编译，包含 #390 的首帧零亮度／退出前渐暗及 #397 的方向 A 圆环。本轮没有打开 COM5、查询设备、复位、擦写或恢复，进入手机 OTA 时的绿屏原因仍未证实。现场安装前，先结束普通 Product 有线安装，确保它已回稳；更换工具不把 A `2026121005` 或 B `2026121004` 写死为稳定槽。

### 构建与离线复核

以下相对路径均从本次 D: 独立工作树根目录解析；冻结包不随 Git 分发。先用锁定 SDK `421126d9f476ed8e2a6f0b0ca28a9f241c182e65` 及既定子模块运行 `pwsh -File scripts/Build-Ota-Loader.ps1 -AndroidReceiver -Jobs 8`。再执行 `pwsh -File scripts/Build-Ota-Boot.ps1 -Jobs 8 -ReceiverResult artifacts/ota_loader/20261210-231859-019/result.json -EvidenceDir artifacts/receiver-pair-prep-20261210/boot`（普通 boot，不加 `-TraceStartup`）。独立树最初缺 SDK 环境记录；复用已安装工具和同一锁定 SDK、为本树建立本地环境记录后通过。首次失败和复跑日志为 `artifacts/receiver-pair-prep-20261210/{receiver,receiver-retry,boot}.log`。

| 冻结镜像 | BIN 大小与余量 | SHA-256 | 冻结目录 |
| --- | --- | --- | --- |
| 接收器 | 518,988 B；512 KiB 按 BIN 长度余 5,300 B | `3c919af7d2b26eb07a1a075f0abff4c74dc64a1106de9b1f0b6bed2f9441ba21` | `artifacts/ota_loader/20261210-231859-019/frozen/main.bin` |
| 配套 boot | 57,564 B；60 KiB 擦写区余 3,876 B，FTAB 允许加载 58,496 B、实际余 932 B | `e2335dbec855467bef6c876a5485f889cab97aa725b60c82d2a811436f80e9f0` | `artifacts/receiver-pair-prep-20261210/boot/frozen/main.bin` |

接收器构建报告验证 CO5300、分区和显示线程等约束。`boot/elf-check.json` 验证 RAM 放置，并将 boot 绑定到上表的接收器长度及 SHA-256。`artifacts/receiver-pair-prep-20261210/bundle/pair.json` 封存候选镜像（区尾填 `0xFF`）和旧组合参考。旧参考由 [B13 模型](#ota-display-pair-b13-20261120)替换 11/20 真机 `pair-*.bin` 的 9 个**写后**块得出，SHA-256 `3d2236baf4fff74c0f52f13929694d1588e03daa6b764db13eee78092c9bf1ef`。只用其中的 FTAB 和旧配套镜像作准入；模型里的旧启动记录、A/B 及用户区绝不是当前设备快照或恢复源。

- **源码检查**：沿用官方 RAM stub、COM5／`1-1.1`、连续端点租约、运行记录快照、ADC 及禁充守卫。ROM 中确认无 alias、OTA 请求字为零，使用固件同源 `wf_ota_ab` 选择双记录（两份 CRC、保留字及擦除填充均须有效、最新必须是 STABLE）。用编译进固件的公钥离线核验允许包，再与设备两槽的签名扇区和所选记录里的长度、发布号及正文 SHA-256 对照；稳定槽还须读完物理正文并独立算 SHA-256，与签名和运行中 `wf_ota status` 交叉核对。写后复读 FTAB、双记录和两槽签名扇区，未变才发普通重启。旧动作守卫不变；新动作不依赖历史启动 UART。
- **主机演练**：`artifacts/receiver-pair-prep-20261210/rehearsal-final/` 和同目录 `rehearsal-final.log`。两个 16 MiB NOR 模型都用 11/20 已读回的 FTAB 和旧组合；用正式签名包重建两槽正文、签名和擦除填充。B 模型使用主会话 `2026121005` 有线安装留存的安装前双记录（稳定 B，第 172 代）；A 模型用该次 READY 记录按 TRIED／STABLE 迁移重建第 174／175 代及 CRC，**不是** A 回稳后的物理读回。其余区域沿用历史模型，设置、配对及运行记录不是当前值。A、B 正常交换和恢复分别为 89／88 次读取、各 9 次写入；恢复整片逐字节等于各自前态。另注入「8 块接收器完成，boot 已擦且仅首个 4 KiB 已写，未应答」；恢复先 boot，再接收器，整片恢复一致。篡改 B 签名保护区、稳定 A 正文字节、使双记录处于 READY、以及恢复时改变受保护双记录，均在任何写入意图之前拒绝，整片不变。主机没有模拟现场 USB／电池或显示。离线复现脚本留在本机同目录 `rehearse.py`，执行 `python -B artifacts/receiver-pair-prep-20261210/rehearse.py host-004 <新演练目录名>`；脚本只发起 `simulate`。
- **回归**：首装桥 Rust 11/11、同源 C 解码器及 Release 编译通过，冻结清单 `host-004/result.json`；4 组相关 Python 29 通过、9 跳过（本树缺旧夹具或条件未启用），见 `python-regression.log`。历史 B13 交换／恢复回归各 31 读、9 写，恢复整片原模型（`regression-b13*`）。日常安装器 Rust 10/10 及 Release 编译通过；额外打包时因 SDK junction 解析后不在本树而未生成该工具的冻结清单（`usb-regression/{test,build}.log`），不是本轮配套交换桥的故障。

### 最小设备窗口（待主会话另行授权）

确认是原黄山派、原电池已接、板载 USB `COM5`／`1-1.1` 连接固定，释放其他程序的串口，操作者在旁。必要时短按 KEY1 让表盘亮起；**手机蓝牙保持关闭／与表断开**，不进 OTA 菜单、不拔线、不按键，直到普通启动及串口释放。用一次现场授权覆盖正常流程；若需要恢复，现场确认仍是同一块板、同一线和电池且未经其他 OTA，再取得恢复授权。电脑完成采集；回启后请操作者一次确认表盘、触摸、短按 KEY1。手机完整 OTA 是另一个窗口，先结束本窗及任何必要恢复再启动。

| 步骤 | 是否写入 | 预计时间与停止条件 |
| --- | --- | --- |
| 主机预检 | 不访问设备：校验冻结工具、镜像、包封装、签名及正文摘要 | 数秒；缺任一当前槽包则不启动 |
| Product 前态 | 只读 UART 状态及运行快照；`wf_charger stop` 改当次充电控制状态，不将该动作描述为纯只读 | 历史同类约数秒，应用快照期限 60 s；要求 `trial=0 services=1`、近 30 s `3600 < VBAT ≤ 4350 mV`、USB 正常和禁充回执。未进 ROM 前失败不发 RTS |
| 进入 ROM／前态读回 | 一次 RTS 入口并装载固定 RAM stub（复位、写 RAM，不擦写 NOR）；500 kbit/s 读 FTAB、旧 boot、旧接收器、双记录、两槽签名区、稳定槽正文 | 约 2 分 45 秒：历史约 31 s 的关键区前态，加读稳定正文 53–54 块，历史 64 KiB 约 2.51 s。任何不符停止，不发擦写 |
| 写入与核验 | 最多 8 个接收器块（每块 `0x10000`，绝对地址 `0x12820000` 到 `0x12890000`），随后 1 个 boot 块（`0x12010000`，`0xF000`）。每块先保存意图，再擦写并立即独立读回；最终整对和保护区再读。旧像相同的块不写。绝不写 FTAB、A/B 槽、启动记录、设置、配对和其他用户区 | 历史同类写读约 58 s，新增保护复读数秒；无自动重试擦写 |
| 回到原稳定 Product | 验证全部通过后以 1 Mbit/s 单次 `burn_reset`，被动监听 25 s；无 RTC 校时、无接收器入口写入 | 全窗估计 4 分 15 秒–4 分 45 秒（非实测）。新动作桥内总限时 300 s、外层 315 s，分别覆盖额外的正文读取和收尾；历史动作的 180 s 限时不变 |
| 必要恢复 | 用同窗 `key-*.bin` 备份与已落盘写入意图，复读保护区和稳定正文；先还原旧 boot 再还原旧接收器，只还原有意图且实际不同的块，逐块及整对读回，再普通重启 | 约 4–5 分钟，取决于需写块数。不依赖应用可启动；需保持原供电与端点并取得独立恢复授权 |

PowerShell：从本工作树根目录运行，下列 `$common` 使用本机已有的 Python 环境（如需指定，请先按 [BUILD](BUILD.md#当前机器直接使用) 激活）。`<…>` 均是故意保留的授权占位；**现在不要执行**。只有取得现场授权后，才将安装值替换为 `install-verified-display-pair-restart-stable`，恢复值替换为 `restore-same-window-display-pair-restart-stable`。要换新的尝试，输出目录必须是全新的；恢复 `--prior` 指向实际写过或可能写过的安装目录。

```powershell
$r = 'artifacts/receiver-pair-prep-20261210'
$p = 'D:/MY_Desk/project/wristflow/artifacts/ui-round-acceptance'
$common = @('--build', "$r/host-004/result.json", '--bundle', "$r/bundle",
  '--slot-a', "$p/release-2026121003-A/offline_install.bin",
  '--slot-a', "$p/release-2026121005/offline_install.bin",
  '--slot-b', "$p/release-2026121004-B/offline_install.bin", '--on-site-confirmed')
python -B scripts/ota_display_pair.py capture --action install-display-pair-current @common --out "$r/device-install-001" --authorized '<本次安装授权>'
# 仅在核对原安装窗写入意图后，且确认有必要恢复时另行执行：
python -B scripts/ota_display_pair.py capture --action restore-display-pair-current @common --prior "$r/device-install-001" --out "$r/device-restore-001" --authorized '<本次恢复授权>'
```

若需重建主机工具和冻结包，以下两条是**离线**准备命令（改为新的输出目录，并相应更新上面 `$common`；本机已有 Cargo、缓存和 SDK）：

```powershell
python -B scripts/ota_first_install.py build --out artifacts/receiver-pair-prep-20261210/host-rebuild --cargo .tools/ota-stub-session/rust-1.90.0/bin/cargo.exe --cargo-home .tools/ota-stub-session/cargo-home --target-dir artifacts/receiver-pair-prep-20261210/host-target --cc D:/msys64/ucrt64/bin/gcc.exe
python -B scripts/ota_display_pair.py prepare --receiver-result artifacts/ota_loader/20261210-231859-019/result.json --boot-result artifacts/receiver-pair-prep-20261210/boot/result.json --model D:/MY_Desk/project/wristflow/artifacts/ota-display-stable-b13-bundle-001/stable-b-2026112001.bin --installed-readback D:/MY_Desk/project/wristflow/artifacts/ota-display-stable-b13-device-001/media --out artifacts/receiver-pair-prep-20261210/bundle-rebuild
```

失败首先看 `window.json`、`media-request.json`、`media/media-events.jsonl` 和原始 TX／RX。**没有 NOR 写入意图，不运行 restore**；在 RTS 前应保留原 Product，若已进入 stub，则先根据原流确认停点、NOR 未写和原组合身份，经本次授权决定只做普通复位退出，不盲发命令或重跑。若已有意图（即使无 ACK）且尚未进行后续 OTA，用上述恢复命令；保护区／备份不符则保持供电、保留证据并停，由主会话核对，不能改用 11/20 模型或跳过守卫。若最终读回与重启实证齐全，只是报告失败，先核证据而非直接恢复。日常 `ota_usb_install.py` 目前固定识别旧 boot，换对后不要拿它试写；本轮 Product 有线安装必须先做，之后按独立授权验手机 OTA。

<a id="wired-ab-install-20261202"></a>
## 2026-12-02 黄山派日常有线 A/B 安装

在已安装 11/20 正式 boot 的原黄山派上，独立安装器使用锁定 SDK v2.5.1 的官方 SF52 NOR stub，500 kbit/s 写非活动槽。输入是 `offline_install.bin`、对应 Product 构建结果及当前稳定版的签名包。主机核验签名、板型、正文与构建来源。实读 FTAB、boot、双记录和稳定槽签名头后，确认稳定槽的长度、发布号和 SHA-256。完整稳定正文由 boot 在启动时核验。存储、BLE 配对及板端其他持久区在主机写入范围外。

12/11 接收器成对更换后，安装器也接受新 boot。准入校验从 `0x12010000` 读取完整 **61,440 B**。新 [裸镜像](#receiver-pair-prep-20261210) 为 57,564 B，SHA-256 为 `e2335dbec855467bef6c876a5485f889cab97aa725b60c82d2a811436f80e9f0`。尾部补 `0xFF` 后 SHA-256 为 `50ae289d56489e942073215692dc9f5a890dac03cd8135bdfada5b3061087278`，与 `codex-receiver-pair-prep` 工作树 `artifacts/receiver-pair-prep-20261210/device-install-002/media/boot-00010000.bin` 及封存包的同范围字节一致。11/20 旧正式 boot 继续使用原精确摘要准入，供尚未更换或恢复旧配套的板使用。两代包共用原 FTAB 摘要，其他镜像仍被拒绝。该变化只涉及主机安装器的读回准入，有线安装待同版实机验证。

锁定 Rust 1.90.0 GNU 工具链使用同源 journal codec 运行 `cargo test --locked --offline --target x86_64-pc-windows-gnu --manifest-path scripts/ota_stub_bridge/Cargo.toml --bin wristflow-ota-usb`，含 12/09 串口回执回放，**10/10** 通过。Python `test_ota_usb_snapshot.py` 启用 12/04 和 12/08 原流回放，**15/15** 通过。首次 Rust 命令的 GCC DLL 搜索顺序和 journal codec 依赖按 `ota_stub_build.py` 设置后复跑通过。日志在 `codex-ota-usb-new-boot-sha` 工作树 `artifacts/ota-usb-new-boot-sha/`。

正文以 64 KiB 为上限分块擦写，然后使用 sftool 0.2.5 的 [`burn_verify`](https://github.com/OpenSiFli/sftool/blob/be2adab37bfb0ef4eb623b7e47e7b8693918b1e1/sftool-lib/src/common/write_flash.rs#L37) 做板端 CRC 对照。首块另做字节读回。候选签名扇区最后写入并读回。日常只保存双启动记录和边界扇区，保留既有整片基线。由同源 `core/ota_ab.c` 生成 `READY(g+1)`，只写交替的 8 KiB 单元并回读两份。boot 执行试启动、健康确认和自动回退。应用回稳后校时并复核 `show_date`。

`wf_ota status` 查询当前 Product。`wf_ota prepare <令牌>` 由 shell 排队，UI 线程调用 `wf_product_exit()`，保存设置及运行记录、等候计步检查点和闹钟保存锁、暂停 BLE 并核实禁充后，输出令牌、槽、版本与保存代次，保留 6 秒交接窗口等待主机 RTS。超时恢复持有的服务。`wf_ota receiver` 复用菜单的接收器请求。旧 `2026120202` 首轮仍走已验证的快照和禁充流程。

```text
python -B scripts/ota_stub_build.py --usb-install --out <新工具归档> --cargo <cargo.exe> --cargo-home <缓存> --target-dir <目标目录> --cc <gcc.exe>
python -B scripts/ota_usb_install.py plan --package <候选包> --build <Product-result.json>
python -B scripts/ota_usb_install.py install --package <候选包> --build <Product-result.json> --stable-package <稳定签名包> --host-tools <工具-result.json> --port COM5 --location 1-1.1 --allow-time-sync --authorized <本轮确认>
python -B scripts/ota_usb_install.py status --from <本轮目录>
```

原流、分块操作时间、写入意图、边界及记录读回保存在 `artifacts/ota-usb-install/<时间>-<发布号>/`。首轮旧版使用 `--legacy`。断开验收用 `--pause-after-first-body`，待程序落下 `media/disconnect-boundary` 再拔 USB，保持电池供电。程序在该边界只读等待，最长 15 分钟，退出时停在提交之前。取得覆盖重连恢复的授权后使用 `--recover-from`，仅接受该测试产生且尚无记录写入意图的证据。恢复核对当时双记录和边界扇区，随后重启并校时。其他不确定写入按 [板载救援流程](#first-install-device-20261118) 取得新鲜证据后决定范围。

| 验收层 | 本次结果 |
| --- | --- |
| 源码 | 锁版板端 CRC、槽范围、双记录切换、UI 交接和 RTC 回执已核对。 |
| 构建 | Product `2026120203` 构建报告 `artifacts/product/20261202-200957-396/result.json`，正文明文 3,039,732 B。签名包 `artifacts/wired-ab-2026120203/offline_install.bin`，SHA-256 `72071f45b0126a595713551e1d8b66f24c521e426d4800efca0f7b4330eaf3be`，离线 `plan` 通过。 |
| 主机 | `artifacts/wired-ab-host-05/result.json` 记录锁版 Rust 测试、Release 构建和 C 编解码器构建。模拟覆盖双向换槽、过期前态、短读、CRC 不符、断连、记录撕裂、有写入但无应答和保存令牌。既有 A/B、验签和存储相关 CTest 11 项通过，健康、05 回退及校时 Python 用例 22 项通过。翻转链接地址、签名、正文或包装 CRC 均在本机拒收。 |
| 设备 | [首轮](#wired-ab-first-run-20261202) 正常安装、健康确认及校时回验通过。[第二轮](#wired-ab-rollback-20261202) 保存交接和缺健康回执自动回退通过。[第三轮](#wired-ab-disconnect-20261202) 首块边界断线及重连恢复通过。 |

全套 Python OTA 扫描 `artifacts/wired-ab-ota-tests.log` 超时，日志没有 `unittest` 汇总。验收计入 SDK Python 按文件重跑的 22 项核心用例（健康 5、历史 05 回退 4、快照和校时 13）。`TMP` / `TEMP` 指向本机 `artifacts/wired-ab-round3-host-tmp/`，避开先前系统临时目录的 `os.replace` 权限错误。[对应测试](../tests/test_ota_health_window.py) · [05 回放](../tests/test_ota_rollback_evidence.py) · [快照与校时](../tests/test_device_snapshot.py)。本机复测日志为 `artifacts/wired-ab-round3-python-focused.log`，全套扫描保留为未完成。

<a id="wired-ab-snapshot-interleave-20261204"></a>
### 12/04 安装前快照与异步充电日志交错

四份 `app-before/before-uart.bin` 来自 `20261204-141257-825616-2026120315`、`20261204-142745-880561-2026120315`、`20261204-144726-343730-2026120402` 和 `20261204-144858-212876-2026120402`。前三份的完整 `[power] USB OK` 日志插到了记录行的十六进制中间，旧解码器报 `malformed field`。第四份的样本标签和充电输出相互截断，缺少独立可解析的样本 CRC 行，报 `sample wire data`。这些属于字节级交错，删除可见的完整日志行也不足以可靠恢复原记录。独立充电日志行原本就会被解码器跳过。

主机只在有线安装的 **RTS 前**，同时检测到已知充电日志交错形态及对应解码失败时，在同一串口租约和原 60 秒快照期限内换令牌重读完整 `wf_record` 快照，最多额外两次。重读只用 RAM 快照及缓存查询，重验设备身份，保留每次原流字节范围。`decode_start` 记录最终解码的起点，完整原流仍独立计算哈希。原有长度、字段、CRC、健康状态和屏幕常亮交接余量守卫保持有效。无法确认的破损、重试耗尽或越过 RTS 后的失败仍停止，工具不会重跑安装。旧 `2026120315` 无需更改，固件导出串行化留作独立改进。

仓库测试只提交合成片段，不含手表运行记录。`WF_USB_REPLAY_LOCAL=1 python -B -m unittest discover -s tests -p test_ota_usb_snapshot.py` 可引用现有四份本机原流。修复前四份全部失败，修复后均在原流拒收后通过模拟的干净新读回；独立日志、CRC 破坏、重试上限和启动后不重读均覆盖。完整 CTest 102/102，相关 Python 44 项通过，冻结有线工具 Rust 8/8 和 Release 构建通过。原始测试日志和新主机工具归档在 `artifacts/usb-install-log-interleave/`。下次安装须使用匹配修复后源码的新主机工具清单，本轮没有打开串口或刷写。

<a id="wired-ab-snapshot-interleave-20261208"></a>
### 12/08 充电日志截在十六进制之前

12/08 晚 UI-3 对照共装了四次。有两次在 RTS 前的快照中，`[power] USB OK …` 截断了 `[record-data]` 行的头部，而不是落在十六进制中间：一次是 `token=657060693153[power] …`，截在令牌中间；一次是 `token=1192825477713886977 off[power] …`，截在 `offset` 键中间。行尾残余的十六进制被挤到下一行，开头是 `\x00`。12/04 的规则要求令牌和 `offset=… hex=` 都完整，所以没有识别出来，安装器在 RTS 前停止，没有写入。两次都由人工重试通过。原流位于 `artifacts/ota-usb-install/20261208-220259-995215-2026120809/` 和 `artifacts/wristflow-ui-worktree/ota-usb-install/20261208-220959-629825-2026120810/`。

`ota_rom_backup.power_log_splice` 增加一条识别规则：数据行开头和完整充电日志之间的片段，必须恰好是本次令牌 `token=<nonce> (offset|index)=<n> hex=<hex>` 的前缀，才按交错处理。别的令牌、拼错的键或其他字段都不接受。重读次数、期限、RTS 前限制和其他守卫不变。新增合成用例覆盖：截在令牌中、键中、数字中会触发重读；外来前缀不算交错。两份 12/08 真实原流都能被新规则识别。相关 Python 19 项通过。

修复后用 `ota_stub_build.py --usb-install` 重新冻结主机工具：Rust 测试和 Release 构建通过，清单 `artifacts/usb-install-splice-0809/host-tools/result.json` 为 `passed=true`，其中 `ota_rom_backup.py`／`ota_usb_install.py` 的哈希与提交后的源码一致。之后的有线安装改用这份清单。本轮没有打开串口或刷写。

<a id="wired-ab-charge-log-splice-20261209"></a>
### 12/09 保存回执插行与常亮清理

主工作树 `artifacts/ota-usb-install/20261209-191829-513299-2026120901/` 的 `media/rx.bin` 保留了行首混入 `rger] entry_fault=20 input_qualifie` 的完整 `[ota-usb] ready` 回执（令牌 `726177721`、槽 A、运行版 `2026120810`、保存代次 705）。线事件显示约 60 ms 收完该行，约 6.06 秒收到同令牌 `expired`。32 秒是主机等待上限。工具报 `No matching saved handoff`，未进 RTS 或写入，常亮令牌 `e017855c` 未释放。随后 `20261209-191859-458781-2026120901` 和 `20261209-191923-505226-2026120901` 的前态申请被拒为 `busy`，`20261209-192117-943730-2026120901` 重试成功。

- **Product 源码**　常亮令牌有效期间跳过例行电源采样日志与后台充电状态报告，释放或到期后再按正常触发条件输出。采样、缓存发布、充电控制和显式 `wf_charger` 回执照常执行。故障诊断仍可输出，开始常亮前已在输出的行仍可能交错。
- **主机源码**　Rust 从行内定位 `[ota-usb]`，核对完整行尾、保存令牌、槽、版本和无符号保存代次。状态须匹配绑定版本、稳定态和服务标志。Python 识别记录行被带标签的电源诊断打断的证据，覆盖标签和字段中间。RTS 前采集或解码失败时可在原 60 秒内换令牌重读，总共最多三次。受损原流留档，每次完整读回独立校验长度、偏移、CRC、令牌和复位标记。
- **清理源码**　发起常亮前落盘本次令牌。前后态 worker 优先用现有串口读回释放结果。无回执时，父进程在同一端口租约内确认原 worker 已退出、端点匹配且应用 shell 可应答，再尝试 `wf_awake stop <token>`。结果和失败原因见 `result.json` 的 `awake_cleanup`，补清理原流见 `release-<phase>/rx.bin`。前态的 RTS 意图落盘后按 ROM 边界处理，无从确认原 worker 退出时保持所有权保护。断连、强杀父进程或回执再次损坏时仍可能等到令牌到期。

**12/10 证据状态**　独立工作树清理时，未迁出的 `artifacts/installer-charge-log-splice/`（约 0.56 GB）已删除，包括该目录里的回放输出、冻结工具清单和离线候选副本；这些历史产物路径不再作为取证入口。源提交 `1045d99` 仍在 `origin/codex/installer-charge-log-splice`；[PR #360](https://github.com/e-n-ye/wristflow/pull/360) 以 `5ade840` 合入，核对该提交与原提交涉及的 13 个代码及测试文件内容一致。主线候选沿用已合入版本，不需要再 cherry-pick；只有复原 12/09 历史构建时才检出远端分支上的 `1045d99`。

**12/09 历史结果（不是本次重跑结果）**　原记录为完整 CTest 105/105、Product 编译、离线候选 `2026120999` 的 `plan` 通过（正文 3,152,184 B、SHA-256 `f0f26a86c1de4bf1464d47240f6c91cb0c78cf71f72c31a9a376aa7990d12ef3`）；Rust 全 crate 48/48，安装器测试 10/10、Release 冻结清单 26 项通过；锁定依赖下 Python 全量 492 项通过、60 项跳过。不要用这些历史数字代替新的主机报告或设备回执。

**可重建的最小证据**

- **快照交错（已补跑）**：四份 12/04 的 `app-before/before-uart.bin` 仍在主工作树 `artifacts/ota-usb-install/`（窗口见 `tests/test_ota_usb_snapshot.py` 的 `WINDOWS`），两份 12/08 原流见上节（第二份已移到 `artifacts/wristflow-ui-worktree/`）。只将六份输入复制到隔离工作树 `artifacts/backend-sweep-4f0d20c/installer-replay-20261210/`，按测试所需的 `primary`／`wristflow-ui` 兄弟目录结构暂存。`WF_USB_REPLAY_LOCAL=1 WF_USB_REPLAY_ROOT=<暂存根>/primary python -B -m unittest discover -s tests -p test_ota_usb_snapshot.py` 在 `946c94d` **15/15**；日志 `python-replay.log`。受损原流被拒，换令牌后的完整**模拟**快照可被接受，不是本次重新采集真机原流。
- **完整保存回执（输入仍在，Rust 待跑）**：用上面两次 12/09 失败／成功窗口的 `media/rx.bin`，SHA-256 已重新核对为 `40e78ab5208801842f5f0d4d876416c7ebad866be33f7974422f0b3e1f7fb26e`、`041c5794ca94fbed598557ad397aaaffe56e5ccefc01545f7bff9cdc57900632`。令 `WF_USB_READY_REPLAY_LOCAL=<主工作树>/artifacts/ota-usb-install`，在具备锁定 Rust GNU 工具链的环境跑 `cargo test --locked --target x86_64-pc-windows-gnu --manifest-path scripts/ota_stub_bridge/Cargo.toml --bin wristflow-ota-usb`，核对代次 705／706，并运行错令牌和截断反例。本机未运行这一 Rust 用例。
- **只在需要实际安装器包时**：从准备上板的主线版本重新冻结 `ota_stub_build.py --usb-install` 工具清单、按锁定 SDK 编译 Product，并用新候选和对应构建清单重跑 `ota_usb_install.py plan`。先保留新报告和哈希，再申请设备窗口；不复用已删的候选 `2026120999`，也不把重建旧产物作为 UI 整轮的前置条件。

**建议保留一项有界实机补验，暂不再开代码改动。** 离线回放不能证明真实 USB 插接下的串口和常亮所有权交接。下一次既有有线窗口中，先确认并绑定包含修复的候选、端点和稳定槽，保持 USB 连着；单独获授权后，申请临时常亮，读快照与 `wf_ota status`，只发一次 `wf_ota prepare <新令牌>`。读到同令牌的 `ready` 后不发 RTS，等待同令牌 `expired`；再用原常亮令牌 `stop`，核对 `stopped`、新的常亮可申请并释放、版本及槽位不变。普通充电日志只在自然触发时确认恢复；若无触发则记未观测，不为补日志重复整窗。不运行 `install`、不进 ROM、不写固件；`prepare` 自身会执行原有保存屏障。收到拒绝或回执不全时记录并按同令牌清理，不重发 `prepare`。本轮没有执行任何设备操作。

<a id="wired-ab-first-run-20261202"></a>
### 首轮真机安装 `2026120203`

2026-12-02，操作者确认原黄山派、原电池和板载 USB，并单独授权本轮。执行 `codex/wired-ab-install@5289f45` 及 `artifacts/wired-ab-host-05/result.json` 冻结工具。首次应用前置因电压样本超出 30 秒停在 ROM 之前，证据在 `artifacts/ota-usb-install/20261202-203538-571646-2026120203/`。通过 `serial_awake.py start` 申请 60 秒亮屏并重新取样，得到 4168 mV 和 `REG01=ac` 禁充回执，再从同一授权窗口继续。成功轮原始文件在 `artifacts/ota-usb-install/20261202-203737-034241-2026120203/`，两个应用串口均有关闭完成事件，媒体进程退出 0。

物理读回起点为第 25 代 `STABLE B`。本轮在 `0x12DA2000` 写入第 26 代 `READY A`，读取两份记录确认原第 25 代记录完整。独立复核了 50 次写命令与实际发送字节，包含 47 个正文块、两次槽尾操作和一次记录提交。48 次板端 CRC 和 26 次短范围读回完成。首个 64 KiB 正文块和签名扇区匹配候选，六个边界扇区在提交前后逐字节相同。复位后串口依次出现 A 试启动、`healthy` 交接及 A 稳定启动。最终槽和发布号来自 Product 运行回执，复位后未再进 ROM 读取最终记录。

| 计时边界 | 用时 |
| --- | ---: |
| RTS 至第一条 Flash 写命令，含 ROM 入口和前态读回 | 16.102 秒 |
| 正文首写至正文末块 CRC，含首块独立读回 | 70.935 秒 |
| 正文末块 CRC 至 `burn_reset`，含签名、提交和边界读回 | 18.966 秒 |
| `burn_reset` 至试启动回执 | 4.969 秒 |
| 试启动回执至 `healthy` 交接 | 3.199 秒 |
| `healthy` 交接至稳定回执 | 5.787 秒 |
| 主机媒体阶段开始至校时回验，含启动及末态快照 | **122.239 秒** |

旧版未持久运行尾段 32.190 秒已导出到电脑。已存代次 330→333，累计 2,355,430,396→2,355,435,996 ms，各场景均未倒退。计步检查点第 536 代、日标识 20768、累计 0、小时掩码 `0x07ffff` 在校时前的两次快照一致。与 `2026120202` 上次 OTA 启动原流比对，恢复出的亮度 50、`simple` 表盘、呼吸训练时长 1 分钟和第 56 代三页布局相同。RTC 启动后读到 2000-01-01，单发 `wf_time` 后读回 2026-12-02 12:39:40 UTC。操作者确认 KEY1 唤醒、触摸、表盘和显示时间均正常。

<a id="wired-ab-rollback-20261202"></a>
### 第二轮真机自动回退

历史 05 包的构建清单指向已被后续构建覆盖的本地文件。本轮使用 `Build.ps1 -Example product -Jobs 6 -OtaRollbackTest` 构建专用候选 `2026120204`，只在试启动时打印标记并跳过健康回执。签名包通过 `plan`，安装器要求同时指定 `--expect-rollback`。构建清单在 `artifacts/product/20261202-204946-161/result.json`，签名包 SHA-256 为 `3bb4452a4f3f10e4aae9704cedb5cae029ad0819526874393b25b7a5e3d50ae1`。锁版主机工具构建和 8 项 Rust 测试通过，归档在 `artifacts/wired-ab-host-06/`。

原板稳定 A `2026120203` 返回与本次令牌匹配的 `wf_ota prepare` 回执，确认保存代次 334，随后主机触发 RTS。物理读回第 28 代 `STABLE A`，向 `0x12DA0000` 提交第 29 代 `READY B` 并读回。完成 50 次写入、48 次板端 CRC 和 26 次短范围读回，六个边界扇区比较一致。`burn_reset` 后 4.979 秒收到 B `2026120204` 的试启动回执和专用候选标记，62.394 秒时收到稳定 A `2026120203` 的回执。该段原始 TX 只有最初的 `burn_reset`，期间无额外 RTS。回稳后依据 Product 串口核对最终版本。

从媒体阶段开始至校时回验共 **172.694 秒**。运行记录已存代次 333→336，累计 2,355,435,996→2,356,238,589 ms，各场景均未倒退。计步检查点第 537 代、日标识 20789 和小时掩码 `0x100000` 一致。RTC 回到 2000-01-01 后单发 `wf_time`，回读 2026-12-02 12:55:50 UTC。应用串口关闭、媒体进程退出 0。原流、双记录和快照在 `artifacts/ota-usb-install/20261202-205255-961042-2026120204/`。

<a id="wired-ab-disconnect-20261202"></a>
### 第三轮真机正文块边界断线与重连

操作者授权断开和重连恢复，保留原电池，使用同一板载 CH340／COM5（位置 `1-1.1`）。普通 Product 候选 `2026120205` 通过构建、签名和离线 `plan`。构建清单为 `artifacts/product/20261202-211130-351/result.json`，签名包在 `artifacts/wired-ab-disconnect-2026120205/`，SHA-256 为 `60dfc744f2b3c04fd9319860294135d577b00ca4f5359383c53281a4fbf955b8`。锁版 host 工具、8 项 Rust 测试及断线后的禁止续写模拟见 `artifacts/wired-ab-host-07/`。

稳定 A `2026120203` 回执保存第 337 代运行记录。Flash 写入仅涉及 B 签名扇区清空（`0x1281F000`，4 KiB）与 B 首个正文块（`0x12420000`，64 KiB）。首块的板端 CRC 与独立逐字节读回均通过。到达 `disconnect-boundary` 后，操作者仅拔 USB，看到黑屏。主机记录串口断开错误，进程退出，CH340 枚举消失且端口租约释放。原始 `result.json` 因传输中断返回失败，`ready_write_intent=false`，原流也无提交或复位命令。断开证据在 `artifacts/ota-usb-install/20261202-211418-562349-2026120205/`。

同端点重新插线后屏幕仍黑。`--recover-from` 复读两个 8 KiB 单元和 6 个 4 KiB 边界扇区，均与拔线前逐字节一致。启动记录仍为第 31 代 `STABLE A` 与较早的第 30 代 `TRIED B`。恢复阶段 Flash 写命令共 0 次。发出 `burn_reset` 后约 3.863 秒，Product 回执 `slot=A release=2026120203 trial=0 services=1`。原流与快照在 `artifacts/ota-usb-install/20261202-211844-959166-2026120205/`。

| 计时边界 | 用时 |
| --- | ---: |
| 媒体工具串口追踪开始至首块 CRC 与独立读回完成 | 20.412 秒 |
| 主机媒体阶段开始至断线退出（含等待操作者） | 78.678 秒 |
| 重连后主机媒体阶段开始至稳定启动 | 20.221 秒 |
| 重连后主机媒体阶段开始至校时回验 | **21.643 秒** |

已存运行记录代次 336→338，启动计数 112→113，累计 2,357,350,237→2,357,354,217 ms，各场景均未倒退。计步检查点第 538 代、日标识 20789、累计 0、保存小时掩码 `0x300000` 一致。RTC 初读为 2000-01-01，`wf_time` 后 `show_date` 回验到 2026-12-02 13:19:06 UTC（北京时间 21:19:06）。前后应用串口均关闭，恢复进程退出 0。该轮覆盖电池持续供电下的 USB 块边界断开。正文块写入中、启动记录提交中及整机断电的证据仍为主机模拟或未覆盖。

初始研究为2026-11-07，基线`bee670a`；SDK仍锁`v2.5.1 / 421126d9…`。11/08从该远端主线建立`codex/ota-foundation`，开始路线验证与实施。本页保存版本化证据、候选路线和验收契约，唯一活动项及下一步见[STATUS](STATUS.md#current)。

## 阶段判断

**2026-11-11接续选择**：用户确定投板前完成完整OTA、保持首版A/B自动回滚目标；整机原型／硬件规划另聊并行，预算和旧日期暂不作排序约束。覆盖下方11/08“硬件规划暂缓”的阶段安排；完整范围、授权分工见[共识](BASELINE.md#ota-parallel-20261111)，不自动授权投板或新设备窗口。

**2026-11-08实施更新**：用户在先行规划后明确开始OTA、提交应保存的Git改动，并要求实质取舍先说明和讨论。原规划已提交到本地`codex/wearable-integrated-layout@12bdbb0`（12/02 起改存为标签`archive/wearable-integrated-layout`；本阶段的`codex/ota-mapping-experiment`存为`archive/ota-mapping-experiment`，见[存档标签](../CONTRIBUTING.md#archive-tags)）；本阶段从主线独立开展OTA，硬件规划暂缓，11/07并行硬件准备建议不执行。路线容量、恢复、认证与数据保全先取得证据；部署另核具体版本与现场。

**后续已选范围**：用户在比较成熟工具链和恢复能力后，明确选择首版以A/B自动回滚为目标，先验证映射与独立loader，再冻结分区。原两条SDK路线保留为能力与缺陷参考；不直接部署其默认错误路径。第一闭环见[启动模型与包核验](#ab-foundation-20261108)。

用户明确需要适合长期佩戴的尺寸、电池布局和维护空间，以支撑尚未接入的长期PPG／血氧检测；当前缺少可用电流测量仪器和正常使用电流数据，认为继续在黄山派增加功能价值有限，提出优先OTA。OTA作为现平台的维护能力闭环，同时保留紧凑结构、健康光机电和测量条件这些硬件缺口；不以完成旧功能清单作为OTA的统一前置。

OTA可减少后续封壳后反复连接下载口的维护负担，也能复用现有BLE和升级后的软件资产；首装引导／loader及失效救援仍需可靠入口。它不能提供电流数据，也不能代替贴肤结构、健康算法或长期佩戴验证。

11/07曾建议并行准备分阶段硬件验证；11/08用户决定暂停硬件规划，该建议保留在外壳研究分支。该暂停已由上方11/11并行规划安排覆盖；OTA完成不自动触发整表投板。

长期血氧目前是用户提出的使用方向，采样频率、连续时段、准确度和验收参考尚未确定。依旧先闭合[健康前置](HARDWARE-CAPABILITIES.md#health-prereqs-20261025)中的准确模块、红光／红外输入、贴合与遮光、离腕／运动质量及算法／标定；长期记录数值不能直接证明长期可靠SpO₂能力。现黄山派可保留作台架和日志对照，最小系统／现屏触验证范围仍有效，尚未决定采购板型或自制PCB。

## 旧规划对账

已回读聊天“梳理项目过去现在未来”（`01a17ca8-a1da-7da2-bfc6-9c04d2838adc`）；下表按当前仓库补正其历史状态，不复活旧顺序或设备授权。

| 旧规划 | 已有结果与剩余边界 |
|---|---|
| Flash／EZIP／字库 | [资源闭环](FLASH-CAPACITY.md#2026-10-29-剩余小时图扩展与压缩备选)已有软件与设备记录；普通Product当时BIN3,019,260B、8MiB应用区余5,369,348B。历史“只余32,640B”不再是最新账单，应用余量也不是OTA下载区容量 |
| 最小长期运行记录 | 已实现并有超过24小时的运行／保存证据；[该次报告](evidence/2026-11-01/runtime-24h.json)仍有未恢复fault及event／sample drops，不能称整机稳定全部通过 |
| 普通亮屏／手电筒／OFF观察 | 已做短窗观察及后续低压／曲线实验；完整正常使用电流、能量和续航仍缺，电压差不能换算真实mAh |
| 指南针 | 已有未校准XY航向与相对响应；[安装零点、校准、倾斜补偿](COMPASS.md)未闭合 |
| 闪屏、活动三项真实算法、声音 | [原契约](ARCHITECTURE-REVIEW.md#followup-20261025)保留；原生步数不等于热量／强度／站立，现手电筒不等于闪屏，喇叭资料不等于声音功能完成 |
| 健康／夜间基础记录 | 硬件与算法前置已有整理，产品PPG采样尚未打通；既有首版真实PPG／记录目标不由本轮取消 |
| 产品受控重启 | SDK普通reboot已有分版本记录；统一保存屏障和服务退出协调仍需实现。OTA只纳入进入升级所必需的部分 |
| 真实关机／再次开机 | 独立待办，仍须核电源／按键拓扑与USB影响；不用关屏、休眠或RTS复位代替，不强行并入首个OTA闭环 |

2026-12-02 的候选将 OTA 保存屏障提取为 Product 共用代码。OTA 仍按原有启动记录和标记走软件重启；关机调用方独立处理完整停充、外设清理和 Hibernate。[关机候选与验证边界](PM-EVENT-WAKE.md#hibernate-20261202)

## 已核到的OTA基础与缺口

| 对象 | 静态事实 | 对方案的影响 |
|---|---|---|
| Product当前接入 | [SConstruct](../apps/product/project/SConstruct#L7)加入bootloader、LCPU和ftab，未加DFU子工程；既有Product构建配置未启BLE serial／DFU／DFU V2，既有下载清单为bootloader／main／ftab | 当前不能通过手机执行Product OTA。SDK里有DFU对象名或分区名不证明产品服务已部署 |
| 当前分区 | [Product ptab](../apps/product/project/sf32lb52-lchspi-ulp_hcpu/ptab.json#L7)为8MiB main、384KiB旧DFU代码、1,179,648B下载区、4MiB FS及KVDB；无`DFU_V2_LOADER`标签 | 不是双完整应用镜像。新增V2标签／loader尾部fwinfo或调整容量均需核对地址、原日志和设置保全 |
| 手机工具 | [旧官方例程](../vendor/SiFli-SDK/example/ble/peripheral_with_ota/README.md)列Android工具与Android／iOS示例；V2文档说明复用BLE协议 | 可优先核官方工具推送本地包，尚未验证当前工具与Product适用性；Gadgetbridge未形成项目OTA闭环，不默认需要先写手机升级功能 |
| 项目保护 | Product现有禁充及LCD／charger共享总线是自有覆盖路径；独立loader另有启动与配置 | Product验收不能自动覆盖loader。必须重审黄山派启动默认充电、LCD／引脚和供电行为，不能只启升级协议 |

### 参考路线一：旧offline整包暂存与安装（11/07核查，未选为首版方案）

官方[peripheral_with_ota](../vendor/SiFli-SDK/example/ble/peripheral_with_ota/README.md)演示主程序接收压缩包到备份区，重启进入DFU解压安装。每约10240B分块压缩属于打包／解码颗粒；BLE传输分包也不能取消完整包暂存要求。[dfu_ctrl.c](../vendor/SiFli-SDK/middleware/dfu/dfu_ctrl.c#L332)按擦除粒度处理整包长度，超出下载区会拒绝。

对约3,019,260B的历史普通main，只有main时，1,179,648B下载区也要求包约为原镜像的39%以内，并继续容纳头部与实际安装内容；若包含额外镜像，预算更紧。官方经验系数0.7不是当前镜像实测比率；已有压缩图像也不能保证进一步压缩收益。**当前未生成包，不能断言能放下，也不能直接以main大于下载区断言OTA不可行。** 本轮限定核查未取得通用应用差分安装闭环，不能用差分作空间假设。

### 参考路线二：DFU V2独立loader直写（11/07核查，默认实现不直接部署）

锁定SDK的[dfu_v2.c](../vendor/SiFli-SDK/middleware/dfu_v2/dfu_v2.c#L474)明确无暂存、无解压／解密步骤，loader可以直接写非自身目标分区；这可绕开旧offline完整包暂存限制，但不等于A/B回滚。官方模板给loader预留2MiB，而当前旧DFU区384KiB；本轮未编译，模板预留不证明实际必需2MiB，也不能保证384KiB够用。

**必须先处理的恢复风险（源码静态可达，尚未设备复现）**：

- [loader超时](../vendor/SiFli-SDK/example/dfu_v2/ble/loader/project/board/main.c#L189)在升级未完成时也重启；初始化检查会[清理遗留更新标志](../vendor/SiFli-SDK/middleware/dfu_v2/dfu_v2.c#L479)。[bootloader路由](../vendor/SiFli-SDK/example/boot_loader/project/butterflmicro/board/main.c#L361)依赖更新标志与loader检查，本轮未找到使所有普通main启动都受“升级完整提交”控制的门槛。因此中断后存在进入半写main的风险，不能把例程重启或FlashDB续传称为产品恢复保证。
- 完整性、发布者认证、恢复和回滚分别验收。旧整包CRC或V2传输校验不能自动等同签名认证；V2的BLE路径、引擎条件编译和默认开发密钥必须作为完整链路核查，不能仅因启用mbedTLS宣称可信升级。
- 续传可以重发剩余内容；旧版回滚需要另有完整旧镜像与启动策略。现布局没有第二个完整main，不能承诺升级失败后立即回到旧版。

官网的[DFU V2文档](https://docs.sifli.com/projects/sdk/v2.5.1/sf32lb52x/middleware/dfu_v2.html)和[BLE示例](https://docs.sifli.com/projects/sdk/v2.5.1/sf32lb52x/example/dfu_v2/ble/app/README.html)只作为能力与流程参考；该例程声明的平台为`sf32lb52-lcd_n16r8_hcpu`，不等于黄山派Product已经适配。实现证据以本地SDK锁为准。

<a id="first-bounded-result"></a>
## 阶段成果与验收边界

进入实施时先取得路线与恢复证据；随后用户已选A/B自动回滚。分闭环交付启动模型与主机包核验→项目loader／boot映射原型→真实持久／签名及传输→同版升级、回滚与代表回归。准确loader尺寸和地址、版本／板型／认证、数据保全、保存退出、供电默认态及有线救援继续是后续闭环的进入条件。每次只闭合当前成果，不将主机模型作为上板放行。

已进入OTA实施，首个功能范围沿用：由用户主动发起，手机推送已知本地固件，经明确的升级环境更新整个main，重启后核版本并运行现有代表回归。首轮不自动加入云端版本服务器、PAN、自写手机App、运行中热换UI资源或远程更新bootloader；这些扩展另有收益和风险。SDK锁保持，具体独立子工程／适配所有权须在方案评审中明确。

进入升级所需的受控退出应等待已接受的设置／记录保存，阻止新的冲突Flash写入，停止或移交当前服务责任，并给出失败反馈；不为OTA先重构所有应用。无PPK2不阻塞这项软件评审，但设备实验仍须有已核供电、loader充电行为和恢复入口，不能仅凭估算百分比设安全准入。

| 后续验收情景 | 必须可说明的结果 |
|---|---|
| 已知正常包 | 新版本可识别、核心功能恢复、配置／记录按既定迁移契约保留 |
| 错板型／越界／损坏／未获准包 | 在对应阶段拒绝，解释哪些区域已写入及可恢复状态；不把传输结束当升级成功 |
| 断连／取消／超时／供电中断 | 保持可进入的升级／有线救援路径，不启动半包；未具备旧版回滚时明确使用重传或救援 |
| 新程序有效但业务故障 | 有限失败检测与可用恢复入口；不把镜像校验通过等同于新程序可用 |
| 保存或服务退出失败 | 不进入冲突擦写，反馈原因；不能静默丢弃已接受设置或原日志 |
| 升级后的基础回归 | 屏触、BLE、RTC、提醒、计步／腕事件、保存及息屏恢复按新版本复验；不顺带声称深睡电流或七天续航通过 |

实际获准下一步只回STATUS；11/07的静态结论与11/08的软件结果按下节区分。

<a id="ab-foundation-20261108"></a>
## 2026-11-08 第一闭环：包核验与A/B启动模型

### 真实容量与工具结果

普通Product基线构建`20261108-151740-645`成功，BIN3,028,888B；625源码／29产物逐哈希及完整ZIP读回通过。锁定SDK实际选用`example/boot_loader/project/butterflmicro/ram_v2`，不是另一个sf32lb520启动工程。当前main8MiB、下载区1,179,648B与FS／KVDB地址均未修改。

官方`imgtoolv37.exe gen_dfu --img_para main 16 0 --com_type=0 --offline_img=2`首试失败：打包器调用EZIP的`-gzip`接口，而锁定工具显示2.6.4且帮助中没有该接口，输出convert_num0后缺`temp_com.bin.gz`。失败保留在本机`artifacts/ota-preflight-20261108/offline-main01/`，没有更换SDK或工具。

同工具改用受支持的`--com_type=1`生成zlib包1,557,071B。主机检查CRC32/MPEG-2和296个10KiB块，解压后逐字节匹配原BIN及16字节对齐补零；该包需要`DFU_DECOMPRESS_USING_SOFTWARE`，不能交给默认硬件gzip路径。包超过现下载区377,423B；按[SDK非55x NOR4KiB擦除](../vendor/SiFli-SDK/middleware/dfu/dfu_ctrl.c#L337)向上取整需1,560,576B，超380,928B。此结果用于容量比较，不决定A/B必须使用压缩包。

新增[scripts/ota_preflight.py](../scripts/ota_preflight.py)只读验证现有构建和官方main-only包，复用`lab_check.check_build`／`lab_evidence`；对头部固定值、镜像白名单、精确长度、CRC、受限单流解压、对齐及实际擦除范围分别检查。超容量退出2，格式／构建绑定错误退出1。它不打包、部署或打开设备；legacy包头不在其CRC覆盖内，主机白名单和往返匹配不构成设备端签名认证。审查发现原始相对路径可能重新指向未核BIN，已改从已验证images清单读取绝对路径并复核SHA，补对应回归。

### A/B范围与映射证据

用户已选择自动回滚目标。容量预算为A=`0x12020000`、B=`0x12420000`，各4MiB，可容纳当前普通main，每槽余1,165,416B；FS与KVDB地址优先保持。地址及容量是原型输入，尚未修改正式ptab或冻结分区，也没有实测映射启动。

[实际boot代码](../vendor/SiFli-SDK/example/boot_loader/project/butterflmicro/board/main.c#L166)在NOR非加密路径也先配置alias再跳转。[HAL](../vendor/SiFli-SDK/drivers/hal/bf0_hal_mpi_ex.c#L441)和[52x寄存器字段](../vendor/SiFli-SDK/drivers/cmsis/sf32lb52x/mpi.h#L433)提供1KiB粒度range／offset，静态上可表达B物理地址映射到A链接地址。但[NOR普通读](../vendor/SiFli-SDK/rtos/rtthread/bsp/sifli/drivers/drv_spi_flash.c#L169)走memory copy，B运行时读A可能读到B；不能用它冒充inactive A物理校验。优先评估在独立loader内完成下载／写擦／物理核验，避免应用映射运行期间访问待写槽；仍须核ROM实际链接、缓存、Flash忙期间取指和复位后映射。

默认BLE V2还跳过镜像签名，并在[发送结束转换](../vendor/SiFli-SDK/middleware/dfu_v2/transport/dfu_transport_ble.c#L1428)中用自身累计CRC作期望值；[commit写fwinfo](../vendor/SiFli-SDK/middleware/dfu_v2/engine/dfu_engine.c#L684)禁用。旧offline的安装返回值／状态错误路径也未达到本项目恢复要求。SDK能力可以复用，产品提交门槛与完整验证需由项目适配明确实现，不以配置宏存在代替证明。

成熟工具链参考：[ESP-IDF](https://docs.espressif.com/projects/esp-idf/en/stable/esp32/api-reference/system/ota.html)提供非活动槽、试运行确认及回滚，[MCUboot](https://docs.mcuboot.com/design.html)区分swap、overwrite与direct-XIP等模式。它们是取舍依据，不证明思澈本板已经具备同等机制，本轮不迁移其他平台架构。

### 已实现的软件边界

[core/ota_ab.c/h](../core/ota_ab.h)是纯启动决策模型，拥有128B版本化记录、镜像身份、稳定槽／候选槽及三态，调用者负责同步；没有RTOS、堆、设备I/O、地址常量、擦写或启动调用。板型／长度／哈希／签名等物理镜像验证由后续loader提供，模型输入身份不构成验证实现。

| 状态／动作 | 本模型行为 |
|---|---|
| STABLE → READY | 仅将另一槽的已核身份登记为候选，稳定槽身份保持；真实适配仍须拒绝擦写稳定槽／loader／保留单元 |
| READY → TRIED | 首次试运行前生成更高代次记录，必须精确持久读回后由`resolve()`给出候选槽；失败或旧记录读回则选已核稳定槽 |
| TRIED启动后确认 | 运行槽及完整身份匹配才生成新稳定状态，真实保存成功前不生效 |
| 未确认重启 | 选择旧稳定槽并生成清理候选状态；旧稳定镜像无效则进入恢复 |
| 单条READY存活、另一条损坏 | 保守按TRIED处理并回稳定槽，防止较新试运行记录损坏后反复尝试候选；可能放弃一次尚未完成的升级 |
| 元数据为空／损坏／冲突 | 不自动初始化或默认跳main；首次有线部署需显式可信provision，缺少有效状态进入恢复 |

记录CRC只检测偶发损坏，代次不回绕、相同代次冲突拒绝；两条记录必须由真实适配放在不同擦除单元并保留旧条。模型不证明真实Flash掉电原子性、认证、持久适配、loader充电／BLE行为或实机自动回滚。本轮当前关闭边界仅为这些软件契约与主机验证；下一闭环接项目loader／boot原型，随后再安排具体设备实验。

### 验证与接续

`python -m unittest discover -s tests -p 'test_ota_preflight.py' -v`为11/11通过。`cmake --build artifacts/host-ui-build --target ota_ab`及Release目录`artifacts/flashdb-gc-release`同目标构建后，各运行`ctest --test-dir <目录> -R '^ota_ab$' -V --timeout 60`，Debug／保留断言Release各1/1、2566项检查通过，覆盖候选确认／回退、2048个记录单bit翻转、四种状态提交各129个前缀中断位置，以及空白／短读／代次冲突。

首次只读审查发现“较新TRIED损坏后退选READY再次试启动”的路径，已改唯一READY保守按TRIED处理，补1024项该路径回归；最终定点复核无新阻断。上述是内存记录和纯模型，未操控设备或模拟真实Flash延迟／缓存／供电。

最终普通Product`20261108-154214-928`／UI Demo`20261108-154407-923`均编译通过，627／530源码、29／22产物及完整ZIP读回通过；ELF均不含模型符号。最终main大小仍3,028,888B，重链接字节与基线不同，旧包被精确匹配检查拒绝后按最终BIN重打；最终包1,557,077B，擦除预算不变。首归档命令10秒超时，保留残件并改为新`delivery-*`归档，最终逐项核验。版本、源码哈希、失败及[精简证据](evidence/2026-11-08/ota-ab-foundation.json)一并保存；本轮无设备操作，签名与真实A/B启动仍未接入。

<a id="loader-probe-20261108"></a>
## 2026-11-08 独立只读loader与双记录持久层

本轮从首闭环已合入的`eaba0be`续接，关闭边界为可审阅的软件原型、准确链接容量、受守卫只读入口和双记录故障模型。正式boot路由、RAM解除alias、B槽执行、真实签名／Flash写擦和设备实验各保留后续准入，不能由本轮编译或主机测试替代。

### 所有权、候选地址与启动保护

项目独立工程在`apps/ota_loader`，复用锁定SDK与官方SCons；共享的Product禁充逻辑及core源通过官方VariantDir编译到本工程构建区，避免对象文件落入源目录。独立候选ptab保留A=`0x12020000`、B=`0x12420000`各4MiB，loader=`0x12820000`／384KiB；下载区、FS、BLE和settings地址沿用现布局。现`KVDB_DFU_REGION`仅在该诊断工程候选为两份8KiB元数据单元，原DFU FlashDB被排除；这不是正式分区变更或未知旧数据的格式化许可。

loader以强`BSP_PowerUpCustom`覆盖板级弱实现，保留PA38／PA26／PA30及500μs时序，复用`aw32001_inhibit`设置CEB并核寄存器；禁充失败则读取入口拒绝。warm调用使旧成功状态失效。关闭自动充电、PM、LCD／触摸、音频、BLE、DFU、FlashDB、DFS和FinSH；启动时仅输出一次诊断。SDK禁FlashDB后仍包含FAL，调试shell的`regop`又可任意写寄存器，因此最终直接关闭整个shell，并在配置和ELF中检查。vendor保留的RAM区低层写擦函数可能仍存在；项目不引用它们，也没有journal写回调或可写shell入口。寄存器禁充读回不等于物理充电电流实测。

### 物理读取与映射边界

`physical_read`每次至多256B，只接受四个已限定区域内的偏移，防加法溢出／越界；读取前后均核准入，短读或准入变化会清零结果并冻结该reader。平台端与journal共用busy锁，要求精确NOR ID／16MiB／dual0／4KiB SDK擦除对齐、同一handle、AES关闭，以及`AASAR==AAEAR==AAOAR==0`。8KiB是元数据分配单元，不是单NOR的硬件擦除对齐。该检查复用[既有FS读取的元数据观测](HARDWARE.md#2026-11-01-fs_region读取及普通记录器恢复)，本轮没有重新读取设备。

槽诊断只输出各槽前8B，元数据经`wf_ota_journal_load`解析；前缀不构成镜像完整性／身份认证。映射预算按[HAL实现](../vendor/SiFli-SDK/drivers/hal/bf0_hal_mpi.c#L474)输出B→A的相对起点`0x00020000`、终点`0x00420000`及偏移`0x00400000`，仅打印而不apply；寄存器值本身为低10位对齐的字节地址，不再次左移。

**实际限制**：官方[boot启动路径](../vendor/SiFli-SDK/example/boot_loader/project/butterflmicro/board/main.c#L171)即使源地址等于执行地址，也会设置非零range的identity alias。当前守卫会保守拒绝该状态，不能据本轮构建称实机物理读取已可用。必须进一步在项目自有boot入口／RAM代码中验证解除与切换映射、缓存、B执行及复位路由；不能从正在执行的Flash代码中直接试清映射。当前原型不生成FTAB、bootloader或部署清单，`deployable=false`。

### 双记录持久契约与故障测试

`core/ota_journal`为A/B模型增加平台回调层：两个独占擦除单元、同一锁内重载当前代次及完整身份、只擦写另一单元、全单元空白读回、精确写入／sync／128B读回、旧记录复核与最终重新选择。仅接受模型允许的状态迁移，不允许READY直接确认、伪造稳定镜像身份或代次回绕；任何I/O／超预算错误冻结该实例写入，失败readback清零。首次provision只接受两个全空白单元及generation1稳定状态，不会因加载失败自动擦除。软件预算不能抢占阻塞的底层调用，平台仍须提供有界访问与真实持久语义。

Debug及保留断言Release分别通过：journal17071项检查（164个回调故障、516个编程前缀截断、16388个擦除前缀截断及生命周期／拒绝路径）、物理读取守卫21项、原A/B模型2566项。覆盖四种模型迁移，短读写／假成功、旧记录保全、非法迁移、越界／溢出及读取前后准入变化。实际适配仅绑定journal读取，写擦／sync均未绑定；内存NOR前缀故障模型不证明真实Flash任意位序、缓存或断电持久性。

### 构建、失败与交付证据

`pwsh -NoProfile -File scripts/Build-Ota-Loader.ps1 -Jobs 4`最终`20261108-162953-142`退出0：BIN134344B／SHA`bbe84ad6…`，map中ROM384KiB内占141335B，静态RAM42564B。脚本检查强启动覆盖、必需读取实现、关闭服务／shell、无journal提交／provision／alias设置符号及无部署清单。24份项目输入、7份产物逐哈希和完整ZIP读回通过，归档仅本机`artifacts/ota-loader-prototype-20261108/`保存。

五目标Hello／BLE／Bringup／UI Demo／Product本地基线全过，源码／产物及ZIP读回均通过；普通Product3,028,888B、UI Demo2,719,516B，ELF均排除OTA实现。全量Debug94/94，相关Release3/3；命令为`cmake --build artifacts/host-ui-build`及`ctest --test-dir artifacts/host-ui-build --output-on-failure --timeout 60`，Release配置后构建`ota_physical_read ota_journal ota_ab`并运行`ctest --test-dir artifacts/flashdb-gc-release -R '^ota_(ab|journal|physical_read)$' -V --timeout 60`。固件环境沿用Python3.13.15／ArmGCC14.2.1／SCons4.10.1，SDK及子模块锁保持。

前序额度中断保留三份失败日志；接续修复Kconfig未select自定义map和外部对象落源目录。中间符号检查拒绝SDK保留的低层写擦／可写FAL shell；审查进一步发现regop可绕过guard，最终关闭整个shell。另一审查发现把8KiB分配单元误作4KiB硬件对齐会恒拒绝，已分开表达并复核。最终独立只读复核无新阻断。[精简证据](evidence/2026-11-08/ota-loader-prototype.json)保存基线、哈希、失败与边界；本轮无设备操作，正式分区、真实映射执行、签名与自动回滚均未放行。

<a id="ram-boot-20261108"></a>
## 2026-11-08 项目自有RAM boot软件原型

从PR209／`2381d08`进入本闭环。已确认官方boot整个执行区在片内RAM且`cache_enable`为空，因此把项目映射修改也限定在复位后的RAM boot阶段；loader保持物理读取环境，不在本轮引入运行中的RTOS／XIP直接切换。关闭边界为真实RAM链接、可检查的寄存器窗口、结构计划模型与无镜像启动的诊断入口；B执行及复位恢复仍需设备实验。

### 工程、入口与旧路径隔离

`apps/ota_boot`独立使用官方SCons／NO_OS与板支持，`link.lds`直接包含锁定SDK的RAM boot链接脚本；候选ptab明确分开Flash存储`0x12010000`／64KiB、代码／常量／向量表RAM`0x20020000`／64KiB、数据RAM`0x20040000`／64KiB。栈8KiB和堆3KiB沿用官方脚本，A/B、loader及现FS／KVDB地址沿用候选账单。没有修改Product正式ptab或SDK，也不调用AddFTAB、AddBootLoader、GenDownloadScript。

项目拥有`entry`、`hw_preinit0`、MSP/cache钩子及`boot_error`，通过VariantDir引用官方board／Flash／efuse支持。排除vendor `main.c`，避免旧`boot_images_help/select_boot`的配置写回与自动选镜像；错误只在RAM记录并停止，不自动重启。早期钩子保留官方低版本电源处理和efuse bank0读取，不依赖已初始化全局变量；RESERVE0 RAM hook／resume旁路在该诊断中不支持，不能据此改变现Product的PM契约。

官方`dfu_flash_init()`的switch仍带SD后端链接依赖，因此引用其官方支持源，但entry在调用它之前就拒绝非NOR。**初始化仍要求现有FTAB magic有效**；它会先读旧FTAB再归一化alias，任意继承alias若使FTAB不可读会停止，不是无FTAB依赖的恢复程序。没有新的FTAB或从Boot ROM进入该原型的实际部署证据。boot诊断也尚未完成电气准入，loader的禁充读回不能倒推为boot阶段已有物理保护证明。

### RAM窗口与结构计划

诊断entry先拒绝异常上下文、非零CONTROL、boot RAM外的VTOR及开启的I/D cache；按官方顺序初始化Flash，核16MiB／dual0的NOR handle及AES关闭。`wf_ota_ram_apply`在RAM参数／栈／向量表、无其他Flash使用者的前提下，保存PRIMASK并禁IRQ，DSB／ISB后关闭原range与offset，再设置新值，屏障后精确读回；不一致就停在RAM。该窗口没有日志、回调、HAL调用或Flash常量依赖。本诊断实际只应用全零alias，然后读取loader前两个向量，记录结构计划并停止。

`boot_plan`检查Flash／槽／loader的1KiB对齐、范围／加法溢出、连续且不覆盖的两槽与loader、镜像长度内的Thumb PC和RAM内8B对齐SP。A和loader计划无alias；B仍以A为链接向量地址，生成相对start=`0x20000`、end=`0x420000`、offset=`0x400000`。它只是结构计划，SP／PC看起来合理不构成镜像完整性、签名、板型或健康认证；当前诊断用loader区上限作结构边界，也没有声称知道真实镜像长度。

保留的`wf_ota_ram_jump`只供静态检查：停止SysTick并清SysTick/PendSV pending，按ICTR清所有外部IRQ enable／pending，再设置VTOR、CONTROL／BASEPRI／FAULTMASK／MSPLIM／MSP并分支。它不被诊断入口调用，认证身份、试运行持久化和电气准入均未绑定。启用前仍须验证目标栈与异常帧覆盖、NMI／HardFault、真实外设／LCPU／DMA清理，以及目标初始化行为；结构模型通过不放行跳转。

### 检查与证据

`Build-Ota-Boot.ps1 -Jobs 4`最终`20261108-171758-563`成功：BIN31436B／SHA`24f11089…`，代码RAM占32327/65536B，数据RAM占33880/65536B。`ota_boot_check.py`调用官方nm／objdump，核所有ALLOC／LOAD section、必需符号与数据的RAM放置，拒绝旧选镜像／写配置／shell入口；按nm精确尺寸核映射与跳转函数没有调用、PC相对常量或窗口外分支。最终apply36条、jump41条，均在代码RAM；源码及反汇编未发现诊断路径调用jump。检查器只检查符号化外部引用，不是通用间接控制流证明。

`python -m unittest discover -s tests -p 'test_ota_boot_check.py' -v`为9/9，通过正常叶函数及Flash地址、调用、外部分支、PC literal、嵌入数据、缺屏障和错误跳转尾部的拒绝回归。Debug／保留断言Release的`ota_boot_plan`各1130检查，覆盖A/B/loader计划、SP／PC边界、布局破坏、1023个未对齐偏移及审查发现的Flash基址反例；地址模型采用预期半开窗口，不证明硬件终点比较或MPI内部预取语义。

全量Debug95/95、相关Release4/4（`ota_boot_plan ota_physical_read ota_journal ota_ab`）通过；五目标本地基线全部成功，普通Product／UI Demo ELF排除OTA实现。18份boot项目输入、7份产物及六个目标的源码／产物ZIP完整读回通过，本机归档在`artifacts/ota-boot-ram-20261108/`，[精简证据](evidence/2026-11-08/ota-boot-ram-prototype.json)记录命令、哈希与版本。

首构建因板级charger配置残留、同名board.h及重复efuse声明失败；修正后官方Flash初始化带来的SD链接依赖暴露，补官方源而不增加可选运行路径。检查器随后分别误分类copy/zero启动表、误把jump自身的IRQ循环当外部引用，均按实际section／符号边界修正并增加回归。只读审查另发现Flash基址未对齐会产生错误alias，以及未来jump需清IRQ／SysTick，已修复并定点复核；最终无新源码／构建阻断。

**设备与接续门槛**：本轮没有设备操作，不能声称清alias、B执行、Boot ROM搬运、真实reset范围或自动回滚已通过。SYSRESETREQ不能仅由源码存在就当成MPI／LCPU／DMA归零，冷启动／无其他Flash使用者仍须实验确认。正式分区不冻结；受控A/B执行实验须先形成准确镜像、写入区、供电、ROM有线救援及备份恢复评审包，再讨论部署。活动顺序只回STATUS。

<a id="mapping-experiment-preparation-20261108"></a>
## 2026-11-08 受控映射实验准备（阶段未关闭）

用户继续并确认目前只有原USB串口。主机只运行sftool0.2.5的`--help`、`read_flash --help`及`write_flash --help`，未给端口、未接触设备；公开CLI没有RAM load/run。SDK虽有J-Link和串口现场调试桥说明，它们不证明本机已具备调试连接或ROM冷入口RAM执行。此阶段按USB路线准备，不采购或改接线；当前成果作为同阶段检查点保存，UART观测、执行boot与设备准入未齐，不单独关闭／开PR。

### 最小镜像与固定范围

`apps/ota_slot_probe`复用官方SCons／锁定工具链，拥有专用向量、Reset_Handler与极小linker；不使用SDK SystemInit或C运行期初始化。256项向量都指向明确入口／停止处理器，代码／常量链接A=`0x12020000`；候选部署仅B=`0x12420000`首4KiB。栈固定`0x20001000–0x20002000`、结果`0x20003000–0x20003100`，与RAM boot代码／数据区不重叠。没有.data／.bss初始化依赖，不调用HAL、RTOS、擦写、充电或复位；故障处理在结果首字写故障标记后停止。

运行时预期记录真实PC／SP、VTOR／cache／PRIMASK、alias元组及从A视图实际读取的专用marker，完整写结果后最后提交magic。目前仅留RAM，不含UART结果帧或采集适配，所以尚不能用现有USB工具验收B执行，也不是可部署镜像。后续USB适配需有界发送与机器解析，不能原样复用官方无限TXE轮询；将继续评估共享Console／Journal用于实际多步实验，先模拟操作／取消／恢复。当前仅离线准备，没有启用协作设备窗口。

`Build-Ota-Slot-Probe.ps1 -Jobs 4`最终`20261108-185741-039`通过：BIN1188B／SHA`4b69c59e98a491fbfeb6b8f9e30bc639932b516a095295ea341707a17a71d713`，15份项目输入、7份产物及完整ZIP读回通过。SDK大小表与BIN跨度不同，以实际BIN字节计入擦除账单。检查器核1KiB完整向量表、代码／marker地址、低RAM固定区域和无HAL／C运行库依赖；不生成FTAB、bootloader或下载清单。首版SDK链接参数将入口默认为main，虽向量正确仍可能绕过Reset；已显式绑定Reset_Handler、用readelf与向量交叉检查并移除孤立init/fini片段。相关检查器Python12/12（含原boot9项＋新入口3项），备份检查8/8。

### FTAB长度绑定与恢复依据

锁定SDK从实际bootloader BIN长度生成FTAB镜像头，参见[生成代码](../vendor/SiFli-SDK/tools/build/sdk_resource.py#L1648)；官方RAM启动按[img_hdr长度搬运](../vendor/SiFli-SDK/example/boot_loader/project/butterflmicro/board/main.c#L166)。已核主机Product产物的boot头长度58496B，boot执行地址`0x20020000`，新诊断boot31436B。设备表尚未读回：不能据“新boot小于64KiB”断言可保留旧FTAB直接替换；较大镜像可能截断，较小镜像会多搬尾部。保留旧表／制作精确兼容长度镜像／修改FTAB的取舍，须依据设备表、flags及ROM实测单独评审。此时不预先授权写FTAB。

`ota_backup_review.py`只读两份显式16MiB文件，要求路径不同且全部字节一致；识别锁定SDK的普通未加密FTAB、running指针、boot精确长度／RAM向量／PC后至少2B的取指边界，以及当前8MiB main声明长度未跨入候选B。输出全片及连续覆盖所有区域的SHA。未知magic／指针／布局、加密或异常flags拒绝，报告排他创建，不覆盖备份；任何成功报告仍为`deployment_authorized=false`、`rom_rescue_verified=false`。相同文件只证明字节匹配，不证明真实独立读取、设备身份或坏boot救援。

8项主机测试包含损坏／短文件、指针／flags、main跨B、向量及两份备份不一致的拒绝；只读审查发现PC距声明尾部仅1B会被误接受，已加完整2B边界及反例。另以已逐哈希核过的Product FTAB／boot／main在内存拼接主机fixture，解析长度和向量与生成表一致；这个fixture没有保存成设备备份，也不含设备上的设置／日志证据。

### 建议先做的零Flash擦写窗口（待现场条件与授权）

先核当前固件连续性、完整归档、端点及供电，使用已有runtime导出／device_snapshot保全前态；运行期RAM尾段即使导出到电脑，也不能自动注回原固件。随后一个sftool进程可按公开多文件语法读取两个完整NOR文件：`read_flash <first>@0x12000000:0x1000000 <second>@0x12000000:0x1000000`，使用SF32LB52／nor／500000波特、有限连接次数，结束后回原程序。按无压缩8N1线速，仅32MiB数据约11.2分钟，需预留额外协议时间；不是无需复位的应用层只读查询。

本窗口明确不调用write_flash／erase，不改boot／B／FTAB。ROM连接与RAM stub会中断原应用，可能丢失未持久化的RAM状态、改变RTC及启动计数；校时或恢复写入仍须对应授权。串口与sftool须独占同一端点，保留原始日志和两份文件；失败保留现场，不盲重试。复用既有PortLease／Journal及绑定核验，不绕过端点与清理守卫；实际执行适配尚待按确认的当前版本绑定。

两份一致后离线核FTAB与分区摘要，再确认原程序、显示／触摸及保存末态。正常旧boot仍在时能连ROM，不等于坏boot状态的强制下载入口已经验证；具体黄山派V1.1启动／复位操作还需可复现证据。上述缺口未齐前不进入boot/B写入实验，阶段分支保持；[准备证据](evidence/2026-11-08/ota-mapping-experiment-preparation.json)保存本轮版本和边界，唯一活动项回STATUS。

### 11/08运行记录先行保全

用户确认11/03后未刷机并要求保全有效记录；在新鲜USB／接线固定／人在旁／显示触摸及常亮条件下，已用11/03完整构建归档绑定现设备完成runtime只读导出及CycleLog状态查询。两会话均关闭，原始UART／CRC重解码一致，累计与saved摘要、最近64项／8事件、未持久尾段1732280ms已存电脑；无重启、保存控制、校时或Flash工具。boot由14增至23，用户补充观察时间重置、怀疑触摸／接触相关掉电，根因仍未知；不把历史累计时长当连续运行或用本次查询定位供电故障。

用户确认临时常亮已关、屏触时间正常；[本轮证据](evidence/2026-11-08/runtime-preservation.json)和[硬件记录](HARDWARE.md#2026-11-08-长期待机后的运行记录保全)保存事实。此步骤只完成应用记录复制，尚未进入ROM备份。后续ROM窗口仍须独占／超时／停止与恢复适配、事前模拟及具体授权，执行前再取得新鲜前态，不能复用已过时快照作为复位放行。

<a id="rom-backup-adapter-20261108"></a>
### 11/08 ROM双备份适配与模拟（首版检查点3f4e266）

`scripts/ota_rom_backup.py simulate|capture`复用Console／Journal、PortLease、原runtime快照协议和缓存查询。主适配从应用前态、UART关闭、ROM读取到应用后态连续持有同一端点租约；每次UART打开和ROM启动前重新核工具、原构建完整归档、SDK锁及USB／驱动身份。`runtime_export.request_snapshot`仅抽出原有固定查询顺序和deadline，原独立导出入口行为保持。真实入口要求原固件归档及完整BIN、本轮同板／供电确认与显式`--allow-rom-read-reset`；参数和网页不能代替当次聊天授权。

六步流程为准备确认→新鲜应用前态→自动ROM双读→原程序返回确认→应用后态→关闭常亮及末态确认。前后各最多60秒，只读runtime完整CRC快照、日期、steps／pm缓存及CycleLog状态；记录必须运行、有saved且存储无失败，CycleLog必须无活动／待保存项。前态UART成功关闭且仍在120秒内才可启动ROM。前后原始UART、解码、缓存与事件分别保存，不沿用复位前响应缓冲。读取只生成固定SF32LB52／nor／500000、3次有限连接、`default_reset`／`soft_reset`的单次sftool0.2.5调用，参数仅含两个完整16MiB `read_flash`目标，无自定义stub或写擦入口。

ROM阶段沿用协作页900秒上限，不延长通用Console；32MiB无压缩8N1线速下限约671秒，超时即失败保留，不补第二进程或盲目重试。Windows使用STARTUPINFOEX的JOB_LIST在创建时加入非继承、关闭即终止的Job，明确传递日志／空stdin句柄；挂起创建后才恢复执行。API依据见[微软进程创建属性](https://learn.microsoft.com/en-us/windows/win32/api/processthreadsapi/nf-processthreadsapi-updateprocthreadattribute)及[Job语义](https://learn.microsoft.com/en-us/windows/win32/procthread/job-objects)。取消／超时先终止并确认本次进程树退出，再释放租约；构造期清理失败也保留所有者并报告资源不确定。失败不由适配器追加RTS、复位、重连、校时或Flash恢复；sftool自身失败时的复位行为仍须实机记录。外部不遵守租约的串口软件仍可能竞争端点。

退出0后人工确认原程序可用才重开UART，要求恰好一个新增应用boot、已验证saved代次及累计／场景时长不倒退、RTC相对主机经过时间偏差不超过60秒；偏差则失败交接，不能自动校时。首版把双NOR核验放在后态之后；下述实机遇RTC变化后，独立核双份并修正后续工具：退出0即分别记录逐字节／FTAB／区域SHA结果，继续取得恢复证据，两个结论互不掩盖。所有不完整文件原样保留。机器恢复只覆盖这些运行记录与时间条件；显示／触摸／KEY1及常亮退出另由人工确认，设置及所有历史文件没有逐项恢复证明。`hardware_verified`／`deployment_authorized`／`rom_rescue_verified`仍为false，具体设备结论由证据审阅判断。

首版相关Python61/61通过，其中适配／原生进程16项，含端点变化、未保全／异常启动、取消／超时、单次进程、不一致双份、RTC跳变／保存回退、关闭及构造期清理失败；Windows真实主机子进程测试覆盖正常退出、带空格／中文目录、子孙终止及父进程被强杀。测试没有打开设备。Edge模拟实际点击完成六步，成功页显示4/4；读取阶段确认按钮禁用，取消页显示未完成及资源关闭。首轮发现Console终态误传对象导致`checks.every`异常，已改为验证列表并重演，失败日志不覆盖。首次静态审查发现ctypes结构基类及创建后再加入Job的清理空档，均修正后才运行原生测试。

以上为设备窗口之前的主机软件证据，保存于`3f4e266`，未重编boot／loader／Product，SDK锁与分区保持；该检查点当时未打开COM或复位。完整命令、源码／日志哈希与模拟路径见[适配证据](evidence/2026-11-08/ota-rom-backup-adapter.json)。随后实机与后续工具修正如下，活动及唯一下一步回STATUS。

<a id="rom-backup-device-20261108"></a>
### 11/08 ROM双备份与独立校时恢复（实机）

用户确认同固件、USB／电池接线固定、人在旁且屏触正常，明确授权本次ROM复位与双备份；协作页准备动作确认后执行`3f4e266`工具。仍绑定11/03 CycleLog完整归档及COM5／CH340位置1-1.1，禁Modem握手复核。前态boot23／generation159、saved累计752131934ms、当前753343039ms、保存失败0／活动fault0、CycleLog无活动；未持久尾段1211105ms（20:11.105）及原始UART已保全。用户在读取阶段报告按键不能唤醒，此时原应用已暂停；ROM期间观察不作恢复后KEY1故障结论。

一个sftool进程用时709.366秒（11分49.366秒）／退出0，无追加进程或Flash写擦命令。两份各16777216B，逐字节一致，整片SHA256=`9140bb4e1bb700c8a7b1d06f29f510c3f18b13fb6da86e34b7f453fec639ab74`。离线FTAB识别boot长度58496／flags2、执行`0x20020000`；main长度3055760／flags2、8MiB原声明且未跨入候选B。boot／main／FTAB各自实际长度的字节哈希均与11/03归档一致，补足此次固件字节连续性证据，不冒充芯片唯一身份认证。

用户在页面确认原程序返回后，后态boot24／saved代次160、saved累计752133024ms，保存失败0／活动fault0；持久记录未倒退。RTC却回到`2000-01-01 00:00:00 UTC`，原流程按约定报错、关闭全部资源，没有自动校时；原`backup.json`的失败及当时尚未执行的pair判定保持不改，双份由独立`offline-pair-review.json`补验通过。用户随后明确授权校时，复用`device_snapshot startup`仅单发`wf_time 1794146052`并读回`2026-11-08 13:54:12 UTC`（北京时间21:54:12），无第二次复位或Flash操作。末次runtime只读导出CRC重解码一致：boot24／generation160／flags7／累计752348299ms／保存失败0／活动fault0；用户最终确认显示、触摸、KEY1唤醒及时间正常，临时常亮已关。RTC在本次ROM窗口中重置的事实不解释此前14→23的未知重启，也不定位重置具体发生于ROM进入、stub还是退出。

收尾发现原适配在runtime解码后继续向同一UART文件追加缓存查询，`records.capture_sha256`因而只覆盖runtime前缀。已按Journal的response_span定位前缀，两份前缀CRC重解码与原JSON完全一致，整段UART重解码的所有记录内容也一致，仅capture哈希不同；新增`before/after-full-records.json`，不覆盖原件。后续工具明确另存`*-runtime-prefix.json`，串口关闭后重解码整段并生成最终`*-records.json`；同时独立保存双份核验结果，RTC失败也不再掩盖已验证备份。新哈希反例在旧版复现失败，修正后相关Python62/62（ROM适配／原生进程17项），本次实机仍以`3f4e266`执行源保存，不用新代码回填原流程为通过。

完整双备份、原始失败、前后记录、单次校时、末次导出及精确执行源共57文件封装于本机`artifacts/ota-rom-backup-20261108.zip`，4823500B，逐成员读回与ZIP检查通过；SHA256=`26a8f156f05fd0ee0ffe5879b05f2658c4189108ca867d5b2189fe3b4017d67d`。[精简证据](evidence/2026-11-08/ota-rom-backup-device.json)区分原流程失败、独立备份通过、单独校时及人工末态。

**后续建议，未作为部署决定**：保持原FTAB时，可评估将当前31436B新boot前缀原样保留并增加27060B确定尾填充，形成精确58496B候选；相应RAM搬运区间为`[0x20020000,0x2002e480)`，在候选64KiB代码RAM内。SDK公开boot按头长度搬运，不是芯片掩膜ROM实现的直接证明；本次正常旧boot下读Flash也没有验证坏boot强制入口。尚需USB有界报告、固定镜像白名单、可返回的执行路径、真实B映射及复位域证据；当前未制作兼容部署包，不写boot／B／FTAB，正式分区保持候选。

<a id="execution-review-20261109"></a>
## 2026-11-09 USB观测与固定探针执行软件评审包

本闭环从`f256e7b`接续，关闭边界为两份可审阅实验镜像、完整固定镜像准入、电脑可解析结果、实读FTAB长度兼容及原区域恢复文件。默认boot继续诊断后停止；显式`-ProbeBinding`才编入固定B探针执行路径。新模式没有生产升级、签名／试运行journal或自动回滚入口，探针发送结果后停住，恢复原Product需明确的有线恢复流程。本轮未枚举／打开端点、复位或写入设备；手机传输和完整OTA仍未接通。

`apps/ota_probe_support`独立持有纯帧协议、整份镜像比较与UART适配，仅由boot／slot两个实验工程显式VariantDir引用，普通Product的core通配构建不纳入这些源。白名单是编入RAM boot的完整探针BIN；清alias、缓存关闭且禁IRQ后，每次最多256B读取固定B地址，逐字节比较所有镜像字节，前后核同一MPI2／16MiB／AES关闭／无alias，短读或差异即拒绝。结构计划另限制探针SP=`0x20002000`、PC在A链接镜像内，应用B→A映射后再读向量和marker匹配；专用jump清SysTick／外部IRQ并保持PRIMASK=1。通用jump仍保留且不被默认诊断或探针入口调用。固定字节白名单仅用于这份最小实验镜像，主机SHA为归档标识，生产认证仍保留独立门槛。

原CH340对应的调试发送为USART1／PA19，固定1M／8N1、仅TX；slot继承boot建立的UART，不调用HAL／SystemInit。初始化按锁定SDK52路径配置CR1/CR2/CR3、UE后设置BRR=48及采样位。52没有通用USART1门控枚举，已按官方条件编译路径省略；首次引用该枚举的编译失败保留。帧固定80B、小端、schema1，带128位本包tag、阶段、真实PC／SP／VTOR／CCR／PRIMASK、alias三元组、marker及IEEE CRC32。PREPARED→MAPPED→EXECUTED必须完整且有序；接收器允许非帧UART噪声，拒绝坏CRC／tag、缺失／重复／乱序／错误阶段、上下文或映射不符。发送每帧总计最多200万次flag读取，含最终TC，预算耗尽停止，不依赖中断tick、不重发或自动复位；这是软件工作量上界，实际波特和耗时仍待设备确认。

`scripts/Prepare-Ota-Probe.ps1`只做离线备份复核→构建带tag探针→冻结产物并生成字面白名单→构建可选执行boot→兼容填充／恢复范围／归档。`ota_probe_package.py`复核原构建源与7份产物、冻结副本／result哈希、真实ELF向量与LOAD末端、嵌入完整探针及tag；所有ALLOC段仍受RAM范围检查，切换36条／专用jump40条指令无调用或PC常量依赖。boot和slot的ELF入口均显式指向Reset_Handler，交叉匹配BIN向量；首版boot ELF原入口指向C entry的问题已修正，默认诊断BIN字节仍为原`24f11089…`。默认诊断复构建通过，`probe_execution_bound=false`，执行函数不链接进该模式。

最终包`artifacts/ota-execution-probe-20261108-006`：slot1684B／SHA`d46f4a7d…`，RAM boot34240B／`5c45fe8f…`。在不改FTAB的候选方案下，将该boot精确填充到58496B，前34240B不变、其余24256B为FF；B候选文件填充到4KiB。评审范围仅boot存储`0x12010000..0x12020000`与B首扇区`0x12420000..0x12421000`；按4KiB几何，候选文件名义擦除量分别61440B／4096B，传输工具实际擦除仍待执行前审查。原boot64KiB与B首4KiB直接从已一致的双NOR提取并封存SHA，可精确覆盖恢复；FTAB、A、loader、FS和KVDB均不在提议写入范围。包不含下载脚本或设备命令，`deployable/deployment_authorized/rom_rescue_verified=false`是当前状态声明。

全量Debug96/96、相关保留断言Release5/5及Python68/68通过。发送模型覆盖TXE永不就绪／TC不完成／总预算耗尽，白名单逐一拒绝4096个单字节破坏；C生成的真实80B帧与Python逐字节匹配，解析器覆盖协议及上下文反例，恢复切片与兼容填充均有主机检查。最终ZIP76成员逐项读回，476811B／SHA`62c81356…`。首轮SCons宏tuple格式、52时钟枚举及RAM常量nm类型分类失败留在001–003；004先通过，005将实验协议隔离到专用支持目录，006补齐构建SDK提交绑定反例后最终封存。默认诊断产物也独立冻结，避免后续复构建覆盖证据。[精简证据](evidence/2026-11-09/ota-probe-execution-package.json)保存准确源码／产物／命令与失败。

**设备准入仍未成立**：目前只有正常旧boot下ROM双读证据。写入新boot前还需可绕过故障Flash boot的强制ROM入口、复位／无其他Flash使用者条件、原区域有线恢复步骤与新鲜现场确认；不能从编译、模拟帧或字面白名单推导这些硬件结论。本软件包形成后，活动与唯一下一步仍回STATUS，不自动启用Flash写入。

2026-11-10交付边界复核：上述固定探针构建包、解析器及恢复输入作为独立软件成果交付；默认诊断不跳转，实验入口与普通Product隔离。隔离交付树Python26/26（无跳过）、相关CTest5/5通过，20份既有构建源SHA与交付树一致，固定boot／slot及默认诊断的冻结ELF／BIN再核通过；[交付证据](evidence/2026-11-10/ota-probe-delivery.json)。后续ROM／stub工具和B执行是分别验收的变更，不作为这份软件合入条件。上段设备准入为11/09本包形成时的历史边界，后续现场事实见本专题对应窗口，当前动作仅回STATUS。

<a id="rom-rescue-plan-20261109"></a>
## 2026-11-09 强制ROM入口核查与零Flash写入演练契约

本设计检查点从`07a96af`接续，只核入口机制、证据判据及恢复边界，形成可评审的演练设计。当时没有枚举／打开COM、运行sftool、复位或写入设备；设备末态仍引用11/08已恢复的原CycleLog固件。下列流程在本检查点尚待实现、模拟及现场授权；后续主机实现见[真实时钟适配](#rom-rescue-device-20261109)，现场结论仍待取得。现有`ota_rom_backup.py`不能替代该演练。

### 已核依据与推断边界

- 官方[52串口自动下载设计](https://wiki.sifli.com/hardware/SF32-auto-download.html)说明52通过外部负载开关切芯片电源复位，上电后约2秒可用UART debug接管ROM；[烧录FAQ4](https://docs.sifli.com/projects/solution/7.FAQ/production_line/burn.html)对52给出Sifli_Trace的52X_BOOT流程。56／58的BOOT_MODE管脚方案不直接套到本板，KEY2与ROM入口没有本板证据。黄山派V1.1的具体电源域／负载开关拓扑仍不能由其他版本图纸推定。
- 读取官方sftool **0.2.5标签固定提交`be2adab37bfb0ef4eb623b7e47e7b8693918b1e1`**，不是master。其[52实现](https://github.com/OpenSiFli/sftool/blob/be2adab37bfb0ef4eb623b7e47e7b8693918b1e1/sftool-lib/src/sf32lb52/mod.rs#L91)先RTS true100ms／false100ms，再UART Enter；随后设置DEMCR的复位捕获、写AIRCR请求复位、重新Enter、halt、清捕获，再下载并启动RAM stub。电脑端这条连接／装载路径不调用原Flash boot；这支持救援路线，但源码不证明本板已经在故障boot条件下接管成功。
- `--before no_reset`仍会连接并下载stub；`no_reset_no_sync`才跳过装载，[定义](https://github.com/OpenSiFli/sftool/blob/be2adab37bfb0ef4eb623b7e47e7b8693918b1e1/sftool-lib/src/lib.rs#L83)如此。后者不是公开的ROM寄存器观测命令，也不能当成“绝无复位”的保证。原备份调用的`--connect-attempts 3`在52循环中最多执行4次RTS／Enter，末次结果不再接受；此前“有限连接”事实保持，不能据参数值声称只可能3次复位。新演练应限制为一次入口尝试，不沿用该循环。
- 锁定SDK的[mem_map.h](../vendor/SiFli-SDK/drivers/cmsis/sf32lb52x/mem_map.h#L18)定义HCPU ROM为`[0x00000000,0x00010000)`，并明确bootloader ROM从0开始。没有取得本芯片修订的maskROM Reset_Handler固定地址，应现场读取ROM向量并核PC，不能拿应用的Reset_Handler符号代替。`RESERVE0`是Flash boot／待机恢复钩子；BMR读取、RTC OTA failed状态及PMU reboot均没有足够依据被当作强制maskROM下载开关。
- Arm的[复位捕获说明](https://arm-software.github.io/CMSIS_5/5.8.0/Pack/html/dbg_debug_sqns.html#dbg_debug_sqns_reset)支持在复位入口截停CPU，也要求适配具体设备。sftool在复位后又发halt，因此单独复现其成功日志不足以区分“复位捕获”与“稍后停住”。演练须在复位后的首次显式halt之前保全捕获状态和PC；否则只能保留较弱的位置观测。
- SDK [HAL_RCC_Reset_and_Halt_LCPU](../vendor/SiFli-SDK/drivers/hal/bf0_hal_rcc.c#L1686)显式处理LCPU CPUWAIT及复位；[PMU reboot](../vendor/SiFli-SDK/drivers/hal/bf0_hal_pmu.c#L605)还关闭LDO2处理NOR寻址状态。这些操作与HCPU SYSRESETREQ不等价。HCPU停止不能证明LCPU／DMA或其他Flash使用者静止，本轮不关闭该写入准入项。

### 演练设计：先证明截停与退出，不改变Flash内容

复用现有Console／Journal、连续PortLease、完整构建／工具及端点绑定、`ota_rom_backup.application`前后快照逻辑；新增专用UART debug适配，不把原应用文本白名单放宽为任意二进制命令。默认只提供不枚举COM的模拟；真实入口须等协议／清理审查、故障模拟和网页操作均通过后再开放。相对时限使用主机单调时钟；原始收发、每次控制线／寄存器写入意图与实际完成分开记录。

| 步骤 | 拟定动作与边界 | 接受证据／失败处理 |
|---|---|---|
| 前态 | 当场核同板同固件、固定USB／电池、人在旁、屏触及临时常亮；最多60秒保全runtime／RTC／缓存与CycleLog，确认无活动及待保存项并关口 | 有saved、存储无失败、CRC完整，RAM尾段另存电脑；距关口超过120秒或绑定改变即不复位 |
| 入口 | 固定1M／8N1，按官方52节奏只做一次RTS入口脉冲并发Enter；从RTS释放起1900ms内取得完整Enter响应，否则不继续捕获、不重试 | 原始响应及单调时间线；约2秒是官方描述，1900ms是保守的本实验预算，不是芯片时限保证 |
| 捕获 | 先使能调试并确认HCPU halted；保存调试寄存器、清既有捕获状态并读清旧reset标志，再设置VC_CORERESET，仅一次SYSRESETREQ，重新Enter | 先读DHCSR／DFSR／DEMCR、VTOR、ROM首两字及PC／SP，**不先补halt来制造成功**；AIRCR响应丢失只保留单发意图，以后续读回判断，绝不重发 |
| 停留 | 捕获成立后，在主机计时不少于2500ms的两端重复读状态、PC／SP及向量 | 必须有新的复位／vector-catch证据、S_HALT及debug使能，PC（去Thumb位）对应现场ROM复位向量且位于64KiB ROM，向量／VTOR相符且两端保持；只落在ROM范围或后补halt均不得通过强判据 |
| 退出 | 正常路径仅清本次捕获并读回，再关闭halting debug、Exit并关口，等待原程序；具体写值／顺序在实现与模拟中审查 | 不改PC／SP，不从被改的寄存器值推定恢复。若未恢复或通信失败，停止实验；仅当本轮已授权包含该恢复分支，才允许一次退出RTS脉冲，无连接重试／追加SYSRESETREQ；否则关口保留现场并请求该具体动作 |
| 后态 | 人工确认原程序已返回后重核绑定，最多60秒读取全新runtime与RTC；人工确认显示／触摸／KEY1并关闭临时常亮 | 预期仅一个新增应用boot，saved代次及已保存时长不倒退、保存失败0；RTC变化独立报告，校时仍需单独授权，不自动修复或用后态失败掩盖入口观测 |

拟定ROM自动阶段总上限30秒，命令响应最多1秒、核心寄存器传输有总deadline，不按收到噪声延长；整个协作窗口不超过5分钟，等待人工动作每步最多120秒，各步均取自身上限与全局剩余时间的较小值，不按步骤相加延长总窗。一次入口RTS、一次内部SYSRESETREQ及最多一次有条件的退出RTS是不同动作，授权说明须分别列出；取消、短写、坏帧、失联或超时保留原始流及未恢复状态，停止新增实验动作，只执行已授权且可确认归属的退出步骤。关闭主机串口不等于CPU已恢复。

UART debug操作拟严格白名单：Enter／Exit；只读固定ROM向量及HCPU调试／SCB寄存器；写入仅DHCSR、DEMCR、DFSR清状态、AIRCR单发SYSRESETREQ、DCRSR的PC／SP**读选择**，拒绝DCRDR写、任意RAM／Flash写、Flash控制器／OTP／RTC／BMR／RESERVE0写及任意stub。读取PC也需要向DCRSR写选择器，故应称“零Flash写入”，不称“所有寄存器只读”。协议帧、地址／值和状态顺序在实现中固化；现有官方解析器没有完整校验通道／尾字节，也没有给本演练所需的收包长度／整帧deadline保证，不能原样当成新守卫。

**结论边界**：若上述强判据通过，可记录“本次HCPU在ROM复位入口被截停并退出恢复”，作为绕过Flash boot的现场证据；本次不破坏Flash boot，不声称真实坏boot、LCPU／DMA静止、NOR擦写或恢复写入已验证。若仅UART连接成功、PC快照或原程序返回，分别记录这些较弱事实，不能自动设置`rom_rescue_verified=true`。

### 原区域有线恢复的评审顺序（后续写入窗口专用）

已有006评审包封存原boot64KiB与B首4KiB；恢复前必须重新核这两个文件与双NOR的对应切片及精确哈希，独占ROM／RAM stub并证明所有Flash使用者受控，再核sftool实际擦除粒度和可用的逐区域读回。未来写入实验若获授权，应先写／读回B探针，再最后替换boot，避免半完成B触发执行；恢复则先还原boot并读回，再还原B并读回，全部一致后才退出RAM工具启动原程序。传输失败不启动应用、不追加重试或擦全片，FTAB／A／loader／FS／KVDB不在范围。当前包有恢复文件，但尚无获准的恢复写入入口或经过审查的设备命令；演练成功也不能自动放行这些写入。

官方固定版本源码与本机sftool哈希封存在本机`artifacts/ota-rom-rescue-research-20261109/`；[精简研究证据](evidence/2026-11-09/ota-rom-rescue-plan.json)保存来源、已知事实、设计与未闭合项。本轮仅验证文档／来源快照，没有新增固件构建或硬件结论，阶段分支保持。

<a id="rom-rescue-simulation-20261109"></a>
## 2026-11-09 ROM观测状态机与协作模拟

本闭环从`bedcd1a`接续，实现上节演练的主机模型并完成故障与页面验收。`ota_rom_rescue_lab.py`**仅开放simulate／status**；没有COM参数、端点枚举、真实串口、复位或Flash入口。模型使用显式逻辑协议时钟；2500ms保持和30秒ROM预算是模拟条件，不是设备时序证据。应用前后态复用原runtime／RTC及CycleLog查询、CRC解码与恢复判定，输入是显式模拟fixture；整个六步Console／Journal会话持有同一模拟端点PortLease，业务步骤共享300秒单调时钟预算。

### 协议依据补足及实现边界

本轮补核发现，项目**锁定SDK内已有**[sifli_uart_dap.py](../vendor/SiFli-SDK/tools/sdk_py_actions/sifli_uart_dap.py#L39)，可作为优先依据，不需升级SDK。它定义52 UART Debug IP的ROM逻辑地址映射到A区、核心调试E区映射到F区；[响应解析](../vendor/SiFli-SDK/tools/sdk_py_actions/sifli_uart_dap.py#L265)检查`10 00` marker与末尾`06`。末字节是terminator，不是CRC；[核心寄存器读序](../vendor/SiFli-SDK/tools/sdk_py_actions/sifli_uart_dap.py#L194)使用SP=13、PC=15并等待S_REGRDY。sftool0.2.5的identity映射与此不同，本工具按SDK主机DAP路径实现，不混用两者；此前双备份结果仍保持原工具和证据边界。额外远端官方新版本只作交叉参考，协议实现锚定本地锁定文件。

`ota_rom_protocol.py`只允许ROM首两字及固定调试寄存器，根本不映射Flash地址。写守卫限定一次DHCSR halt、一次DFSR旧状态清除、一次本次DEMCR捕获、一次SYSRESETREQ及PC／SP读选择器；I/O前消耗次数，短写或复位响应丢失不重发。禁止DCRDR写、核心寄存器写位及任意RAM／Flash／RTC／OTP写。收包最多512B，单个响应有固定总期限，检查marker、预期响应种类、单字读长度与terminator，拒绝额外帧及待发送前的孤立字节。Enter／写ACK精确2B是工具的保守准入规则，官方通用实现并未保证所有硬件版本只返回2B；未知形状须保留原始字节并停止，不能由模拟冻结真实响应形状。Exit只记录已发送，不声称得到回执。

`ota_rom_rescue.py`先读取并拒绝已有调试所有者／捕获，清旧sticky后再单发复位；复位后**没有补halt**，首次读取即须有新reset／VCATCH／halt证据，PC与ROM复位向量、SP与ROM栈向量及VTOR=0相符，逻辑等待后再次一致才接受模型观测。核心寄存器传输的100ms总期限传入读操作，不能以循环内单条1秒请求延长。取消／错误后仅清理已取得的本次调试状态；退出失败最多一次已允许的模拟RTS，不重连／继续实验，关闭失败与控制线释放不确定分别保存。观测、调试退出、应用恢复和主机资源状态独立报告；所有真机／部署标志固定为false。

### 主机验收与保存

首轮20项通过；检查进一步发现peer创建应置于raw文件成功打开之后，且Link构造异常也要关闭已取得peer，已调整并加入构造失败及自动阶段实参超时两项回归。最终新增22项，连同现有相关OTA Python为76/76通过；既有SDK Python环境执行26.376秒、退出0。覆盖每处分片、坏marker／terminator／长度、额外帧、越权地址／值／次数、PC／VTOR错误、旧捕获／缺新reset、寄存器不就绪、短写、复位响应丢失、取消、退出RTS上限、关闭失败、预算与异常资源边界。两个只读复审均无剩余阻断；没有固件源变更，不新增固件构建或C设备结论。

Edge实际点击完成准备→自动ROM→返回→后态→末态，成功页4/4；另一会话在自动阶段验证确认按钮不可用并点击取消，结果为cancelled、调试退出／主机关闭通过，模型观测未完成，未伪造应用后态。初次归档检查检出页面运行早于最后的RTS预算守卫，保留原结果；用最终源码重演为`ui-success-final`／`ui-cancel-final`，逐一复核两份绑定的全部适配源哈希。两会话进程退出、浏览器任务页关闭；原始UART、Journal、独立结果和截图在本机`artifacts/ota-rom-rescue-20261109/`，完整包与源码哈希见[本轮证据](evidence/2026-11-09/ota-rom-rescue-simulation.json)。协议结束标记与映射已获源码依据，真实ACK形状、ROM捕获及退出仍待现场证明。

本机模拟命令（fixture路径指本轮本机证据，不是其他机器已具备的输入）：

```bash
python scripts/ota_rom_rescue_lab.py simulate --out artifacts/<new-run> --before-fixture <explicit-before.bin> --after-fixture <explicit-after.bin>
python scripts/ota_rom_rescue_lab.py status --run artifacts/<existing-run>
```

**本检查点边界**：`3f3d0fc`已完成模型闭环；真实时钟、端点与阻塞I/O适配由下节接续。原固件、完整双备份和006实验包保持，真实其他Flash使用者、擦除范围及有线恢复写入仍未准入，活动只回STATUS。

<a id="rom-rescue-device-20261109"></a>
## 2026-11-09 真实时钟UART适配与假串口验收

从`3f3d0fc`及上一对话中断留下的未提交适配接续。本轮完成`ota_rom_device.py simulate|capture|status`及内部worker，默认模拟；`ota_rom_rescue_lab.py`继续保留纯逻辑模型入口。实机capture具备软件入口，但尚未运行，不能据此写实机救援通过；本轮没有枚举／打开COM、复位、校时或Flash写擦，也没有新增固件构建。

父进程复用Console／Journal，连续持有端点PortLease，仅启动一个受Windows Job管理的worker；worker独占全部UART句柄，顺序完成构建／端点绑定、应用前态、ROM及人工返回确认后的后态。绑定完整Build／Flash结果、原构建ZIP、预期main哈希、原记录根与USB位置；每次开口前重核源码／输入／SDK／端点。前态必须在同一worker内成功、CRC及saved／CycleLog无活动检查通过且单调时间距关口不超过120秒；不接收历史快照替代。应用后态仍要求仅一个新增boot、已存时长不倒退和RTC连续，间隔由同一worker的单调时钟传给既有恢复检查器；保留UTC日志，不自动校时。

`ota_rom_transport.py`固定1M／8N1，先以`port=None`构造并关闭DTR／RTS及硬件流控，再赋端口和打开；读10ms／写50ms超时，省去可能无限等待的`flush()`。控制线及开／关口仍可能卡在驱动，故由父进程期限兜底；模拟不证明真实驱动开／关口的电气边沿。ROM共享状态机以单调时钟执行，活动最多22秒、退出最多8秒，合计不超过30秒；请求1秒总deadline包含预读／发送／响应，迟到ACK保留字节但拒绝接受，核心寄存器传输仍限100ms。捕获后至少保持2.5实际主机秒；本轮对端为假串口，仍不是设备时序证据。

整个窗口最多300秒，前／后态各60秒、绑定30秒、人工每步120秒，均取全局剩余期限；末尾预留8秒协作退出及5秒强制终止／确认。取消先通知worker执行所属退出并关口；驱动阻塞则只终止本次进程树，不另开串口补复位。IPC写入或`poll()`异常也在独立`finally`尝试杀进程／回收；无法确认退出时保留租约。强制停止且ROM响应缺失时入口动作标未知，主机资源关闭与设备恢复分别记录，应用后态不伪造。实机明确要求本次一次入口RTS、一次SYSRESETREQ和异常时最多一次退出RTS授权；没有Flash／RTC／任意RAM写入或重试入口。

最终新增16项测试；`python -X utf8 -m unittest discover -s tests -p 'test_ota*.py' -v`共92/92通过，53.385秒／退出0，包含原生Windows Job正常退出、后代终止及父进程死亡回收测试。覆盖假串口开／读／写／关挂起、取消后退出、关闭不确定保留租约、身份变化拒绝ROM开口、输入变化、后态失败保留观测、迟到响应拒绝和活动超时保留退出时间。初轮14项通过，追加两项deadline回归后按最终版本重跑92项。PATH默认Python3.14.3未装pySerial，仅作模拟；复用现有SDK Python3.13.15／pySerial3.5补跑同一92项，60.403秒／退出0，实机入口使用已有SDK环境，无安装或环境变更。审查发现并修正清理前存储／poll异常跳过close，以及主机实时时钟跳变影响本适配RTC判定两处问题；独立只读复审无剩余阻断。

Edge实际点击七阶段成功流程为4/4；另一会话在自动ROM阶段确认按钮禁用并点击取消，worker退出0、调试释放／RTS释放／端口关闭通过，未运行后态且明确需恢复核验。两会话所绑定适配源码均与最终文件逐哈希相符。取消自动阶段截图、成功页截图、原始流、Journal、进程日志及源码快照保存在本机`artifacts/ota-rom-device-20261109/`，完整ZIP逐成员读回；[精简证据](evidence/2026-11-09/ota-rom-device-adapter.json)记录哈希、命令和未验边界。SDK锁／vendor源／Product／UI与006镜像均未改。

```bash
python -X utf8 scripts/ota_rom_device.py simulate --out artifacts/<new-run> --before-fixture <explicit-before.bin> --after-fixture <explicit-after.bin>
python -X utf8 scripts/ota_rom_device.py status --run artifacts/<existing-run>
```

实机调用需按`capture --help`填写当次绑定和授权，历史命令不构成窗口授权。真实ACK形状、ROM捕获、退出与原程序恢复仍待现场；HCPU halt不证明LCPU／DMA或其他Flash使用者停止，擦除／恢复写入、B执行及自动回滚仍是后续门槛。同一受控映射阶段尚未关闭，继续积累在原分支，活动和唯一下一步回STATUS。

<a id="rom-rescue-device-attempt-20261109"></a>
## 2026-11-09 首次现场入口与独立校时恢复

执行源码为`93664cf`。用户当次确认原板原固件、USB／BAT接线固定、人在旁及屏触正常，授权一次入口RTS、一次内部SYSRESETREQ及异常时最多一次退出RTS，最多5分钟、零Flash写入且不自动校时。主机重核11/03 CycleLog原构建／传输／完整ZIP与main哈希、COM5／CH340位置1-1.1及握手配置；使用原SDK Python3.13.15／pySerial3.5，没有重编或更换板上固件。

`capture-001`的准备确认120秒超时，worker未启动、无串口打开或复位。保留该记录；用户随后确认现在可操作，第二窗改为直接在Edge显示准备页。`capture-002`的prepare／return均由用户点击，全窗62.749秒、退出1。前态CRC及saved／CycleLog门槛通过，工具完成一次入口RTS；紧接着在发送首次Enter前的预读取得5B `53 46 42 4c 0a`（`SFBL\n`），触发`Unsolicited bytes before a new request`。**Enter、调试halt、内部SYSRESETREQ及PC／SP／向量观测均未执行**，没有ROM捕获证据。随后只发送一次清理Exit并关口，RTS释放；没有退出RTS、强制终止或复位重试，worker退出0、父进程及租约关闭。`debug_release_confirmed=false`在本次表示尚未进入可确认的调试阶段，不能解读为已取得调试控制后无法释放。

SDK的[UART示例](../vendor/SiFli-SDK/example/rt_device/uart/README_EN.md)记录复位启动输出以`SFBL`开头；封存官方sftool连接路径是RTS后发送Enter，响应接收器会扫描帧头并跳过非帧字节。本次字节与启动文本相符，但没有证明具体发送源、ROM Enter会成功或原程序已经越过不可挽回的时限。本地发送前守卫无条件拒绝任何待收字节，因而首先阻断了本轮；后续修正应有界处理首次入口前的启动文本并保留原流，不能泛化为允许任意旧响应或重发控制命令。

后态完整CRC读回：应用boot24→25、saved代次166→167、已保存总时长826027717→826028807ms、分场景已存时长均未倒退，保存失败0／活动fault mask0，累计fault仍3，CycleLog无活动。复位前71786ms未持久RAM尾段已复制电脑，没有写回设备；跨复位current总时长下降不等于已存数据倒退。RTC从2026-11-09 UTC变为2000-01-01，使恢复检查失败；当日步数随时间无效暂为invalid，但原持久day／generation490仍在。工具总detail显示RTC失败，ROM失败另存`response-2.json`，两项都保持失败，不能只归为校时问题。

用户确认临时常亮已关、显示／触摸／KEY1正常，并另行授权单次校时及日期／步数回验。复用`device_snapshot.py startup --query date --query steps --seconds 30`及同版完整归档绑定，仅发送一次`wf_time 1794220209`，前后`show_date`和`wf_steps status`回读通过，退出0且关口；北京时间2026-11-09 18:30:09，steps valid1／restored1，原day20766／generation490及小时mask恢复。没有追加复位或Flash写擦命令；校时成功不改写原演练的失败结果，也不构成ROM救援通过。

原始前后UART／CRC记录、5B ROM流、控制意图及完成事件、原始退出1报告、独立应用核验、单次校时回验与截图在本机`artifacts/ota-rom-rescue-device-20261109/`；[精简证据](evidence/2026-11-09/ota-rom-rescue-device-attempt.json)记录版本、哈希、命令和边界。此轮没有源码变更／新增固件构建或主机回归；仅文档与证据检查。SDK锁、原三镜像、11/08完整双备份和006评审包保持。

**接续边界**：本次一个入口RTS已执行，窗口结束。先用本次`SFBL\n`及分片／旧帧反例修正首次Enter前的有界预读，并让ROM失败与RTC失败独立展示，完成假串口及取消／deadline回归；之后另开明确的现场复位窗口，不在本次失败后自动重试。正式OTA boot／B写入仍未放行，活动只回STATUS。

<a id="rom-startup-fix-20261109"></a>
## 2026-11-09 首次Enter启动文本与独立错误展示修正

从`bef1ef9`接续，本轮仅修改主机工具及测试，没有枚举／打开COM、复位、校时或Flash命令，也没有新增固件构建。上节失败及校时恢复记录保持，设备末态仍为boot25和18:30校时后的原CycleLog固件。

`Link`仅在有本次入口RTS释放证据、尚无历史请求且不是清理阶段的**一次首次Enter**前，准许一个完整`SFBL\n`或`SFBL\r\n`，分片间空读可等待但不续期；完整后还须一次空读，所有已收字节先保留到raw。准入长度最多6B；未知文本、重复行、NUL／非ASCII、待收旧D1／D2／D3和部分帧头仍在发送前拒绝，第二次Enter及所有读／写／Exit保持原严格预读。失败也消耗首次例外资格；不引入连接重试或控制命令重发。新增[5B原始fixture](../tests/fixtures/ota-rom-entry-sfbl-20261109.uart)与本次实机原流逐字节一致，沿用`.uart`的binary属性保留换行。

释放deadline从RTS拉低调用前取保守单调时间，仅成功返回后保存释放证据，因此驱动／日志延迟不能推迟释放基准。首次响应须在`min(请求起点+1秒, 释放基准+1.9秒, ROM阶段期限)`内完整结束；预读、日志和发送均计入，实际write前再检查期限及取消。半行最多等到固定deadline；持续噪声不能增长前缀或延长窗口。对发送后才到达的迟延旧响应，UART协议本身没有请求nonce，这一因果歧义仍不能靠本次预读规则消除；首次D1也不是ROM截停证据，仍须后续reset／VCATCH／PC／SP／向量及保持判据。

device报告新增按阶段`errors`，收到ROM失败时立即保留；同一UART已关闭且用户独立确认原程序返回后，仍可采后态并独立判定恢复。ROM与RTC同时失败会各自保留原因，总detail汇总，错误存在时不显示末态通过。取消后迟到的完整ROM结果、未知ROM结果及进程清理错误也分别保存。通用Console只增加可选验证项`detail`的`textContent`显示，既有无detail会话保持原样；页面同时列出ROM观测与退出、应用记录与RTC、主机资源及末态，不能以校时成功抹掉ROM失败。

新增17项（首次入口15、真实时钟worker2）；最终SDK Python3.13.15在同一进程运行相关OTA109项及原Console3项，共**112/112**、68.039秒／退出0。覆盖实测LF及CRLF全分片、片间空读、半行超时、持续噪声、旧帧／部分头、首次例外单次及阶段限制、日志耗时／取消、RTS驱动耗时、释放期限边界、取消后所属清理／可选退出RTS，以及ROM与RTC双失败。首轮53项、补审58项通过；第三次全量运行期间主代理把fixture从`.txt`调整为`.uart`，已加载旧路径的单项报文件缺失，该112项失败日志保留；文件名固定后完整重跑112项通过，没有放宽断言。

Edge实际点击三会话：带`SFBL`的完整成功页4/4；启动文本后混旧帧并叠加RTC异常的失败页分别展示两项原因；自动ROM阶段确认按钮禁用、点击取消后进程／租约关闭且未伪造应用后态。取消与双失败进程退出1均为预期结果，成功退出0；三个会话与浏览器页均关闭。两项只读复审无剩余阻断，源码绑定与原流、测试、页面结果已逐哈希核验。完整证据包在本机`artifacts/ota-rom-startup-fix-20261109/`，版本、命令、失败及哈希见[精简证据](evidence/2026-11-09/ota-rom-startup-fix.json)。

**接续边界**：本软件修正已验，真实首个ACK、ROM捕获及退出仍须新的当次同板／同固件／固定USB与BAT／人在旁条件和一次入口RTS、一次SYSRESETREQ、异常时最多一次退出RTS窗口。前轮授权已执行完毕，不自动追加复位；RTC仍可能重置，校时授权独立。OTA boot／B写入及其他Flash使用者／擦除／恢复门槛保持，同一映射阶段继续保留原分支，活动只回STATUS。

<a id="rom-capture-exit-20261109"></a>
## 2026-11-09 HCPU ROM截停实证与退出回包异常

执行源码为`99a3eca`。用户新确认现场条件并授权本次一次入口RTS／一次SYSRESETREQ／异常时最多一次退出RTS，零Flash写入、总窗最多5分钟。`artifacts/ota-rom-rescue-second-20261109/device-001`准备120秒超时，worker未启动、无开口或复位；浏览器窗口控制也因无法可靠识别URL而停止。用户随后要求继续并确认临时常亮已开，沿用未执行的授权，经新鲜原构建／完整ZIP／传输记录及COM5端点核验后，直接链接协作页启动`device-002`，没有借准备超时追加设备动作。

本窗完成一次入口RTS、初次Enter、一次初始halt、一次SYSRESETREQ及其后重新Enter；总共两个Enter分别属于初连和内部复位后的接管，没有连接重试或reset后补halt。首次前缀`SFBL\n`按新守卫保留并接受，实际D1／D2／D3格式在原始流中取得。HCPU首次DHCSR=`0x02030003`、末次=`0x00030003`，新RESET／HALT／DEBUG与DFSR=8的VCATCH证据成立；两端DEMCR=1、VTOR=0，现场ROM向量PC=`0x7D5`、实际PC=`0x7D4`，SP及向量SP均为`0x20001020`。两端单调时间相隔**2.9621724秒**，满足既定至少2500ms保持判据。原始流、事件及独立只读审查支持“本次HCPU在ROM复位入口被截停并保持”；不把它写成LCPU／DMA静止、真实坏boot或完整救援通过。

退出先将DEMCR从1清为0，并收到D3及D2读回0确认。随后发送一次DHCSR=`0xA05F0000`关闭调试，接收流offset`[429,437)`为完整D3 ACK `7e7902001000d306`，紧随的`[437,442)`为`SFBL\n`。严格解析器因同段额外启动文本报`Extra bytes/frame cannot become a later reply`，并非混入第二个协议帧。关闭调试命令及原始ACK已取得，但没有后续DHCSR读回，Exit尚未发送，故`debug_release_confirmed=false`。清理按当次授权仅做一次退出RTS后释放并关口；没有追加SYSRESETREQ或进一步重连／复位。本次需要区分捕获成功、关闭调试命令已发送、退出确认失败和随后原应用恢复这四项事实。

用户在协作页确认原程序已返回后，完整后态CRC读回：boot25→26、saved代168→169，已存总时长828871111→828872201ms，分场景已存时长未倒退、保存失败0／活动fault0、累计fault仍3，CycleLog无活动。前态343072ms RAM尾段仅保全到电脑，未写回设备。RTC回到2000年，恢复检查独立失败；两项原因均在结果页和JSON中保留。全窗88.886秒／父退出1，worker退出0，无强杀，串口及租约均关闭。HCPU捕获的通过证据不因总窗退出1丢弃，也不把本窗记成整套ROM救援通过。

用户确认临时常亮已关、屏触及KEY1正常，并另行授权本次单次校时和日期／步数回验。第一次只读`show_date`无字节超时，尚未发送`wf_time`且关口，不能记为校时已执行；用户重新点亮并开启临时常亮后，新窗口成功单发`wf_time 1794223437`，前后日期及步数回验通过，北京时间2026-11-09 19:23:57、steps valid1／restored1、原day20766／generation491／小时mask`0x0fffff`。原应用同时记录preferences GC59ms后alarm保存成功，保留原日志，不扩大为存储排障。最终用户确认常亮已关、时间／显示／触摸／KEY1正常，主机会话全关；没有更换固件或发送Flash写擦命令。

本机`artifacts/ota-rom-rescue-second-20261109/`保存准备超时、实际ROM442B原流、控制意图与完成、全部应用前后态／CRC、原始双失败报告、独立观测与应用核验及两次校时入口记录；[精简证据](evidence/2026-11-09/ota-rom-capture-exit.json)记录版本、哈希和剩余边界。两个只读复核分别检查了ROM／退出字节及应用／资源，结论与上述分项一致。此轮没有源码变更／新增固件构建或主机回归，只检查受影响文档与证据；SDK锁、原三镜像、11/08双备份和006评审包保持。

**接续边界**：本次入口与有条件退出RTS均已执行，窗口结束。先核对官方关闭调试／Exit顺序，用本次D3 ACK＋`SFBL\n`尾段及旧帧／分片反例修正退出处理，保留独立状态确认、无重试与清理期限，完成主机模拟后再开明确的新现场窗口。当前HCPU ROM捕获已有实证，正常退出确认仍未闭合；OTA boot／B写入、其他Flash使用者／擦除和有线恢复写入仍未放行，活动只回STATUS。

<a id="rom-release-fix-20261109"></a>
## 2026-11-09 关闭调试ACK与启动尾段主机修正

从`2826ed6`接续，只修改主机适配和回归；未枚举／打开COM、复位、校时或发送Flash写擦命令，没有新增固件构建。上节真实HCPU截停、退出失败及校时恢复证据保持；本轮模拟不改变设备末态，也不自动取得新现场窗口授权。

锁定SDK的[sifli_uart_dap.close](../vendor/SiFli-SDK/tools/sdk_py_actions/sifli_uart_dap.py#L118)只发Exit再关口，没有定义“清DEMCR→关闭DHCSR调试→独立读回→Exit”的顺序；[write32](../vendor/SiFli-SDK/tools/sdk_py_actions/sifli_uart_dap.py#L171)只核D3种类，[发送及接收](../vendor/SiFli-SDK/tools/sdk_py_actions/sifli_uart_dap.py#L231)会清输入缓冲并跳过非帧字节，不能直接替代本实验的原流保留与因果检查。本项目仍保留所属状态清理及独立读回判据；SDK没有证明关闭debug后UART DAP必然不可读，真实可用性仍须新窗口取得。SFBL的目标发送源没有新增独立证据。

新增`DebugReleaseReply`仅用于已拥有调试控制的cleanup、单次`DHCSR=0xA05F0000`精确事务。它从首字节核完整8B D3 ACK，可选紧接一个`SFBL\n`或`SFBL\r\n`，最多14B；分片或半行空读不续期，完整后须一次空读才结束。ACK与尾段各有原流偏移事件，尾段不转作后续响应。首次Enter、其他写／读及所有发送前预读保持原守卫；重复行、旧帧、未知字节和半行超时失败。关闭事务例外资格与写次数在I/O前消耗，不重发。

cleanup分别报告`debug_release_acknowledged`、`debug_release_readback`及`debug_release_confirmed`。完整ACK或SFBL不能单独确认释放；随后单发DHCSR读取，强制帧头严格模式，在响应期也拒绝前导文本；完整合法D2且HALT／DEBUG均清零才confirmed，再发Exit。无读回、状态仍置位或错误仍失败，仅执行当次已授权的最多一次退出RTS，保留原观测并关口。单请求1秒、cleanup最多8秒及ROM总窗30秒保持，剩余清理时间还会进一步截短请求。UART协议没有请求nonce，对发送后迟到且形状完全匹配的旧D2仍不能给出协议层因果保证。

新增13B[真实尾段fixture](../tests/fixtures/ota-rom-release-sfbl-20261109.uart)，与现场442B原流`[429,442)`逐字节一致。新增14项定向及2项worker回归；最终SDK Python3.13.15／pySerial3.5执行`python -X utf8 -m unittest discover -s tests -p 'test_ota*.py' -v`，**125/125通过，79.495秒／退出0**。覆盖全分片、LF／CRLF、无尾段、片间空读、ACK损坏、重复行／旧帧、半行／无响应、迟到ACK／空读、下一预读及读回响应期迟到文本、独立读回失败、取消、单发和剩余250ms清理期限。未更改固件工程、SDK锁或vendor；本变更只影响主机工具，没有对应固件构建目标。

Edge实际点击最终源码三会话：带尾段成功页4/4；DHCSR仍有HALT／DEBUG的反例保留ROM保持成功、ACK已接收但释放失败，页面2/4且应用后态与资源通过；自动ROM阶段确认按钮禁用、取消后worker0／资源关闭且没有伪造后态。独立复审发现普通响应解析会跳过响应期迟到文本，已将独立释放读回收紧并补测；复审最终文件无剩余阻断。首版123项及成功页通过后新增上述收紧；中间一次日志偏移局部编辑误用`Reply.ACK`被定向测试检出并纠正。一次全量进程缺结束记录，保留不完整日志后重跑取得125项最终结果。首批失败／取消页面准备超时、worker未启动，保留原记录并逐个重开验收。

原流、配置／源码绑定、测试日志、页面结果及截图封存在本机`artifacts/ota-rom-release-fix-20261109/`；[精简证据](evidence/2026-11-09/ota-rom-release-fix.json)保存来源、版本、归档哈希及边界。正式映射阶段仍未关闭，不按本轮小修单独创建PR。下一步仅由STATUS指定；新窗应复核同板同固件、固定USB／BAT、人在旁与临时常亮，限一次入口RTS／一次SYSRESETREQ／异常时最多一次退出RTS、总计最多5分钟且不写Flash。RTC仍可能回到2000年，校时继续单独授权。

<a id="rom-release-device-20261109"></a>
## 2026-11-09 独立释放实证、SP期限拒收与分窗接续决定

用户确认现场条件并授权本次演练，执行主机`ab0a479`、板上保持11/03原CycleLog固件。重核最终源码哈希、原构建／完整ZIP／传输记录及COM5位置1-1.1；准备与原程序返回分别由操作者在页面确认。全窗63.6009218秒，父退出1、worker0，无强杀，端口及租约关闭。一共一次入口RTS、一次初始halt、一次SYSRESETREQ、两个分别属于初连和内部复位后的Enter、一次Exit，没有reset后补halt或退出RTS。

ROM318B原流中，新DHCSR=0x02030003／DFSR8／DEMCR1／VTOR0、ROM PC向量0x7D5、实际PC0x7D4及向量SP0x20001020均已取得。首次SP选择DCRSR=13后，ready读回成立；原流`[249,261)`保存完整D2 `7e7906001000d22010002006`，SP=0x20001020正确。但工具把ready与最终DCRDR读取共用100ms硬deadline，在raw保存／flush后检查时已越界，抛出`Response arrived after the transaction deadline`，没有将结果交给parser，因此`observations={}`，本窗首次快照与2.5秒保持未完成。日志没有即时read返回时刻，不能分离设备、驱动、调度和取证开销，也不能把它说成设备返回错误或响应慢。

锁定SDK[_read_core_register](../vendor/SiFli-SDK/tools/sdk_py_actions/sifli_uart_dap.py#L194)仅在进入ready轮询时检查100ms；ready成立后DCRDR走[_read_response](../vendor/SiFli-SDK/tools/sdk_py_actions/sifli_uart_dap.py#L241)独立3秒预算，没有最终100ms返回检查。项目额外收紧整段期限的语义并非官方设备约束。工具潜在修正可把ready窗口与单发DCRDR事务预算分开，并记录read即时返回时刻；本轮用户决定优先继续OTA，不把这项主机工具修改或重复整窗设为前置，未改代码／新增测试。

本窗清理取得完整独立证据：DEMCR从1恢复0并读回；DHCSR关闭写后的`[293,301)`为精确D3 ACK，`[301,306)`为`SFBL\n`，专用尾段守卫通过；单独发送DHCSR读取，`[306,318)`为合法D2=0x05000000，HALT／DEBUG均为0，`debug_release_confirmed=true`。Exit单发完整write完成，不要求ACK；随后ROM串口关闭。它补足上一窗的正常释放缺口，不能因SP观测总失败丢弃该分项结论。

应用前后原始CRC独立重解码一致，boot26→27、saved170→171、已存总时长835795459→835796550ms，已存分场景均未倒退、保存失败0／活动fault0、累计fault仍3，CycleLog无活动；193872ms RAM尾段仅保全到电脑。RTC由2026-11-09 UTC变为2000-01-01，使恢复判定独立失败；steps暂invalid，原day20766／generation493／小时mask0x3fffff仍在。原ROM窗口没有校时或Flash写擦命令；后续独立校时如下，原失败保持。

用户指出正确数据可用于继续实验，明确接受不因工具总标志反复演练。**本轮接续决定覆盖“须再完成同窗全通过才继续”的旧下一步**：保留原失败报告，独立采用上一窗2.962秒ROM保持与本窗释放读回／Exit证据，转向其他Flash使用者、精确擦除和原区域有线恢复的离线审查；不把分窗组合改写成单次完整救援通过，不跳过boot／B写入准入与新设备动作授权。

RTC原因按已有[软件reboot与RTS对照](PRODUCT-RUNTIME.md#2026-10-12-rtc-软件重启与-rts-对照)及本轮源码复核判断：Product启动只读RTC，SDK冷启动／备份标记决定NORMAL或SKIP，而`HAL_RTC_Init`不写日期时间；无century标记的年份0解释为2000。首个11/09窗口仅入口RTS、未执行SYSRESETREQ已丢时，内部SYSRESETREQ不是必要条件；RTS关联供电复位路径最符合证据。本板RTC轨及开关实装未测，当前已接BAT，不能套用旧USB-only缺电池解释。该已知有线实验副作用与软件OTA保时、B执行分别验证，不扩成新的供电排障前置。

本机`artifacts/ota-rom-release-device-20261109/`保留原报告、318B ROM流、独立SP／释放及应用CRC核验、执行源与时序；[精简证据](evidence/2026-11-09/ota-rom-release-device.json)保存版本、哈希和用户决定。源码检查、125项旧主机证据、本次设备分项和完整OTA／坏boot恢复的未验范围分开记录；SDK锁、Product／boot／B均未改变，阶段分支保持。

用户随后确认已亮屏，独立授权本次单次校时与日期／步数回验，最多30秒、不复位。复用`device_snapshot.py startup --query date --query steps --seconds 30`及同一原构建／完整ZIP／传输／端点绑定；仅依次发送`show_date`、`wf_time 1794231231`、`show_date`、`wf_steps status`。1.105秒／退出0，回读UTC13:33:51、北京时间2026-11-09 21:33:51，steps valid1／restored1、day20766／generation493／小时mask0x3fffff、verified1／dirty0／failed0，串口关闭。原应用伴随普通alarm保存generation1263，原日志保留；无追加复位或Flash写擦命令，不改变ROM原失败。[独立校时证据](evidence/2026-11-09/ota-rom-release-clock-recovery.json)及本机11成员ZIP已读回一致；后续接续时用户明确确认“已关闭，时间／显示／触摸／KEY1 正常”，补齐本窗人工末态，原采集报告中的待确认字段保留为当时状态。无源码变更／新增构建或设备操作。

### 后续写入范围核查（固定官方工具，只读）

本轮按用户决定转查实际写入影响，版本保持sftool0.2.5／`be2adab37bfb0ef4eb623b7e47e7b8693918b1e1`，没有运行sftool或新增设备动作。主代理抽查固定提交的[写入路径](https://github.com/OpenSiFli/sftool/blob/be2adab37bfb0ef4eb623b7e47e7b8693918b1e1/sftool-lib/src/common/write_flash.rs#L74)与[stub选择](https://github.com/OpenSiFli/sftool/blob/be2adab37bfb0ef4eb623b7e47e7b8693918b1e1/sftool-lib/src/ram_stub.rs#L5)，只读研究结论如下。

- SF52按CLI文件顺序逐个执行，先比较目标原地址／长度的CRC，相同则跳过；不同就将同一地址／长度发给`burn_erase_write`，`--verify`执行CRC校验。没有主机侧地址对齐或邻区备份／恢复，文件之间没有事务回滚。失败经`?`返回，CLI末尾的正常after reset不会执行；连接阶段的RTS重试是独立路径，`--connect-attempts 1`也不能声称只会一次入口。
- [read_flash](https://github.com/OpenSiFli/sftool/blob/be2adab37bfb0ef4eb623b7e47e7b8693918b1e1/sftool-lib/src/common/read_flash.rs#L80)检查传输CRC与末尾OK后生成文件，可作为独立导出后逐字节／SHA核验入口；`--verify`本身不等于取得邻区字节证据。`--after no_reset`及已运行兼容stub下的`--before no_reset_no_sync`可表达保持工具态，但后者不是冷ROM入口，不能直接照搬执行。
- 固定树给出SF52 NOR的132816B `ram_patch_52X.bin`，本轮未取得该bin对应的可审阅C源／构建映射。实际擦除对齐、MPI2选择及LCPU／DMA处理在stub内；主机源中的“4KB sector”是超时估算，不足以证明本次只擦4KiB。主机装载段只显式处理HCPU、BKP0R及PA21，再运行stub；SDK具备LCPU CPUWAIT／复位接口，不代表该stub调用了它。
- 这些是**指定区域外数据可能被改变、其他总线主设备是否访问Flash**的核心写入问题，影响下一物理动作；缺少stub C源本身不等同官方工具不可用，不把完整逆向工具另设为默认目标。后续最小方案应在固定工具／stub身份基础上，选择有边界的来源核验或目标与保护邻区的前后读回等直接证据，明确可接受擦除包络、备份与恢复，不重做已证明的ROM保持／释放。

006已封存原boot64KiB `[0x12010000,0x12020000)`与B首4KiB `[0x12420000,0x12421000)`恢复文件。候选操作顺序仍为B探针先、boot最后；恢复为boot先、B后，每处读回一致才进入下一动作。当前只完成主机路径核查与下一方案所需缺口定位，未批准写擦、扩大擦除范围或运行恢复命令，活动仍只回STATUS。

<a id="write-recovery-review-20261109"></a>
## 2026-11-09 最小写入与恢复命令离线审查

本检查点从`09de899`接续，关闭边界是固定文件复核、工具会话语义及有条件的命令评审表；不关闭受控映射阶段。实际仅运行无端口的`--help`与`write_flash --help`、离线字节／来源检查，没有枚举或打开设备。完整结果见[精简证据](evidence/2026-11-09/ota-write-recovery-review.json)，可复核材料在本机`artifacts/ota-write-recovery-review-20261109/`。

### 固定输入与保护范围

双16MiB备份重新逐字节一致，仍为`9140bb4e…`；006四份候选／恢复文件的长度、SHA及原区域切片均通过。boot兼容文件58496B、B候选4096B保持，原boot末7040B均为FF。**B不是空白区**：原B首4KiB有3895个非FF字节，后续60KiB `[0x12421000,0x12430000)`有53547个非FF字节，下一64KiB也有61170个非FF字节。这些是旧备份中的真实字节，不据此推定它们当前被Product使用；仍须保全，不能以当前main长度未跨B为由擦掉。

候选写入包络仍仅boot64KiB和B首4KiB。若按4KiB向上取整，boot58496B对应61440B擦除长度，余下4096B位于该假设包络外；实际边界仍待闭合。即使以完整64KiB处理boot也没有越出原提议范围。B若向64KiB扩大擦除，会影响提议范围外的53547个非FF字节，原4KiB恢复文件也不足以恢复它们。因此**4KiB与64KiB擦除差异实质影响B操作，须在执行前闭合**，本轮不扩大B写入范围。

固定sftool提交的SF52 NOR stub与锁定SDK `tools/uart_download/file/ram_patch_52X.bin`按Git blob及SHA核对相同：132816B／`d4db9c27…`；Impeller同名stub不同，不能混作证据。固定工具本机哈希仍为`1ccc425e…`。后续可用本机已支持的`--stub`显式指定上述原版bin以消除选择歧义，不修改stub。它与SDK同身份不证明本机EXE可复现构建或所有调用路径已知。

对SDK `rt_nor_erase_rom`的源码及stub字符串作了有界核查，前者有sector对齐及在剩余长度内选择64KiB／sector的实现，但没有该bin的构建映射。现存Product ELF中LCPU复位函数84B、`rt_flash_erase`432B在stub均无完整字节匹配，静态`rt_nor_erase_rom`无独立符号；这既不建立调用证据，也不证明stub缺少同等功能。未继续完整逆向。LCPU／其他DMA及具体擦除包络仍未由本轮离线检查关闭。

### 会话与命令的评审结论

固定[构造入口](https://github.com/OpenSiFli/sftool/blob/be2adab37bfb0ef4eb623b7e47e7b8693918b1e1/sftool-lib/src/sf32lb52/mod.rs#L244)每次以1M打开串口，并主动设置RTS=false；`no_reset_no_sync`只跳过stub装载，不保证串口重开没有线路变化。[速度设置](https://github.com/OpenSiFli/sftool/blob/be2adab37bfb0ef4eb623b7e47e7b8693918b1e1/sftool-lib/src/common/speed.rs#L11)先向stub发送换速命令，再改变电脑波特率。因此不能把原双备份的500000波特直接沿用到跨进程、保留500000状态的stub：新进程先以1M发送命令，双方可能不在同一速度。

推荐后续适配维持**一个受管进程、一个已确认归属的1M stub会话**，逐项写入、独立导出与主机比较。原CLI可表达下表的命令语义，但多进程重开与RTS行为尚未验证；表格不是可直接运行的恢复入口。共同参数为`-c SF32LB52 -m nor -b 1000000 --before no_reset_no_sync --after no_reset --compat false`，仅在已经确认同一原版stub正在1M运行、端点独占及Flash使用者受控时才有意义；冷ROM入口另有复位／装载动作，不能用该参数替代。

| 顺序与条件 | 固定命令后缀／地址 | 主机放行条件 |
|---|---|---|
| 候选B，最先执行 | `write_flash --verify probe-b-sector.bin@0x12420000` | 导出B首4KiB与候选逐字节一致，保护区无变化后才讨论boot |
| 候选boot，最后替换 | `write_flash --verify boot-compatible-58496.bin@0x12010000` | 导出完整boot64KiB，前58496B匹配候选、末7040B匹配原FF；保护区一致 |
| 恢复boot，先于恢复B | `write_flash --verify restore-boot-64k.bin@0x12010000`；`read_flash boot-restored.bin@0x12010000:0x10000` | 完整65536B与原备份切片一致，才进入恢复B |
| 恢复B | `write_flash --verify restore-b-first4k.bin@0x12420000`；`read_flash b-restored.bin@0x12420000:0x1000` | 完整4096B与原备份切片一致，保护区一致，才允许明确的启动动作 |

相应文件全部绑定006精确SHA，命令表不允许替换成目录、其他BIN、`erase-all`或整片恢复。设备输出文件须使用当次新目录，不覆盖旧证据。`--verify`是stub CRC，不替代独立导出与字节比较；固定读路径有传输CRC及末尾OK检查。目标相邻4KiB的短读回可作快速哨兵，**不能独立证明实际擦除只限4KiB**。首次物理边界验证应以同一stub内的新鲜完整NOR前后读回比较所有目标外字节；FS／KVDB等可变区以当次前态为基准，不能拿11/08全片哈希要求运行一天后的设备相同。即使前后未变，也只证明该窗字节保持，不自动证明所有总线主设备始终静止。

固定CLI的正常after动作只在命令成功返回后执行；普通写入失败不会自动走该末尾reset，但串口重开、连接重试、构造异常和stub自身状态不能由此推定安全。失败／取消保留原始流及目标状态，不跳过比较、不自动重试／启动／扩大擦除。恢复后最终启动是单独受控步骤，仍有RTC丢时副作用；不在恢复命令中隐含校时。

### 相关上游报告与尚未闭合项

[issue55](https://github.com/OpenSiFli/sftool/issues/55)报告固定0.2.5在SF32LB52原始数据传输中遇到Debug IP字节组合后不完成，关联[PR56](https://github.com/OpenSiFli/sftool/pull/56)核查时仍开放。这是贡献者的另一设备证据，不能直接当成本板故障。四份固定候选／恢复文件已按完整连续字节扫描`7e79`／`4072`／`4077`，包括内部块边界，全部零命中；该特定已知payload风险不新增为这四份固定文件的阻断，也不据此宣称任意固件传输已解决。未采用PR补丁、压缩或自行编码协议，SDK锁保持。

本次离线审查已给出准确输入、保护字节、恢复顺序及命令条件；执行准入仍缺**同一stub会话中的其他Flash使用者控制与物理擦除包络**。应先形成只覆盖这些缺口的会话／观测适配和模拟，明确原版stub的控制来源、单次入口及异常收尾，再评审最小设备窗口；不重做已证明的HCPU ROM保持／释放，不先替换boot来验证工具。真实写擦、恢复写入、B执行及A/B自动回滚均未新增验证，阶段分支继续保留，活动顺序只回STATUS。

<a id="stub-observer-20261110"></a>
## 2026-11-09至10日 原版stub单会话观测软件与最小现场合同

用户要求以首版A/B自动回滚OTA为目标，持续自主推进到确需协作。从`22f8537`接续，本轮成果是可评审的**零Flash写入观测入口**，为写入方案补充原版stub运行时的LCPU／DMA事实及稳定读回证据；不重复HCPU ROM保持／释放，不把已完成的正确原流再跑成同窗全通过。真实擦除包络、写入／恢复、B执行和完整OTA仍分别保留门槛。[软件证据](evidence/2026-11-10/ota-stub-observer-software.json)记录准确输入、源码、构建、模拟及失败。

### 固定实现与输入

`scripts/ota_stub_bridge`是主机Rust入口，直接调用固定官方`sftool-lib 0.2.5`／`be2adab3…`的SF52装载、调试读及NOR读取API，不实现另一套线协议或自制stub。原CLI config仅能选一种操作，不能表达逐项读回后的主机门槛，因此这里维持同一次串口open及同一个工具实例；原库内部复制句柄仍属该次连接，不重新开端口。固定1M／8N1，显式DTR=false，不换速；原版132816B stub按`d4db9c27…`核验并冻结到本次新目录。Cargo.lock保留原依赖serialport4.7.0；初次新解析因该版本已撤回而拒绝，沿用原锁后构建成功。DTR显式设置不依赖该版本的默认高电平；没有升级SDK、替换stub或声称CH340实际线态已验。

`ota_stub_build.py`只构建主机程序，显式锁定GNU target，执行Rust测试与Release构建，构建前后重核源码，再复制冻结EXE及SHA；不产出固件、下载清单或设备命令。`ota_stub_observe.py simulate|capture|status`复用`ota_rom_device.py`的固定stub-observe profile、Console／Journal、连续PortLease与外层Windows Job；普通ROM profile仍为原300秒契约。capture另须原Product构建／Flash／完整归档／BIN／端点绑定、新鲜现场条件、ROM复位／原版stub观测／返回原程序及有条件退出授权。两个原NOR备份、主机EXE／源码／SDK锁／stub与寄存器头文件均纳入哈希绑定；缺件、源变更、未知参数或任意用户地址在开设备前拒绝。

### 采集与证据强度

入口为一次主动RTS脉冲，随后调用原库NoReset装载路径，只单发一次SYSRESETREQ。该库`attempts=1`在初连失败时仍最多发送两次Enter，第二次结果不再接受；它不新增RTS重试，失败后不重开端口或重跑整窗。装载沿用官方DEMCR／DHCSR／RAM／PC／SP及BKP0R=`0xA640`、PA21设置，运行的仍是原版RAM stub；所以称“零Flash写入”，不称“全部寄存器只读”或“绝无RTC寄存器写入”。

stub ready后及两份NOR读取后各做一次有限快照：`LPSYS_AON.PMR`／CPUWAIT、`LPSYS_RCC.RSTR1`，DMAC1和DMAC2各8通道的CCR／计数／传输端点，以及EXTDMA同类寄存器。地址／位／数量来自锁定SDK头文件；DMA传输方向按CCR解释，UART1与RAM端点只作线索。LP访问失败、缺字、非法形状或未知通道不会补零；CPUWAIT=1与复位位清零可以并存，单次DMA EN=0不证明此前或之后一直静止。**不要求所有DMA全零，也不自动置`all_flash_users_controlled=true`。** 这些快照不能穷尽全部总线主设备或替代真实写擦准入。

读取地址仅固定NOR `[0x12000000,0x13000000)`，分别取得两个16MiB文件；原库核传输CRC及末尾OK。第一份先核原FTAB／boot／A／B首扇区等固定输入，才请求第二份；FS／KVDB可变内容不与11/08旧全片哈希硬比。第二份须与同窗第一份逐字节一致；父worker再独立解析文件及核SHA。寄存器失败、CRC错误或固定区变化会中止后续采集并保留已有流，不开放写擦、任意地址、通用指令、换速、自动重连或校时入口。

原始TX意图、实际write返回的字节及RX分别保存，单调时间／偏移与复制句柄事件另记。日志失败形成共享sticky fault：已经发出的字节仍向BufWriter返回已消费长度，避免析构重发；之后拒绝新的协议I/O和入口高电平，仍允许已授权的清理RTS及释放低电平。取消／总预算在开口及入口前同步检查；正常退出单发`burn_reset`，失败或取消在确认本次入口已尝试且当次授权包含时，最多一次退出RTS。阻塞OS调用由内层watchdog回收Rust子进程，外层Job继续兜底；回收不能证明CPU已返回，仍须操作者实际确认后才读应用后态。损坏／异形结果把入口保留为未知，不伪称未操作设备。

应用保存记录与RTC分项判断：RTC回到2000年时，合法stub观测／NOR数据与保存记录仍可采用，失败独立保留；本入口不自动校时。有限观测或双读成功不会放行B写入，也不把邻区未变改写成擦除包络已验。

### 软件验收与现场协作边界

最终主机包为本机`artifacts/ota-stub-observer-build-20261109-005`，Rust1.90.0／GNU target的4项守卫测试及Release构建通过，源码／冻结EXE哈希一致。OTA相关Python **138/138**通过，包含新13项：CRC、固定区／双份变化、LP访问失败、LCPU仍运行、挂起及回收、取消、坏结果形状、任意地址拒绝和RTC分项；原ROM profile回归保持。浏览器实际点击四条模拟流程：成功5/5，RTC单项失败4/5，寄存器失败3/5，自动阶段取消1/5但进程与租约关闭；确认按钮在自动阶段禁用。失败／取消如实保留，没有伪造物理确认。构建／依赖下载／模拟唤醒空行／测试目录冲突等开发失败留在本机日志；没有新增固件构建、COM枚举、设备操作或硬件结论。

拟议实机窗口总上限15分钟，stub阶段最多600秒，准备／返回／末态每次人工确认最多120秒，前后应用快照各最多60秒；共享总期限及退出余量，不按分段相加延长。1M下双16MiB的8N1纯数据约5分36秒；建议现场预留完整15分钟，实际读取速率仍待观测。必须当场确认原板原CycleLog固件、USB／BAT接线固定、人在旁、显示触摸正常，开启临时常亮供前后态读取；RAM尾段只保全到电脑。此次需要授权的具体动作是：**一次主动入口RTS、一次SYSRESETREQ、固定原版RAM stub装载及上述寄存器观察、双NOR读取、单发burn_reset返回原程序，异常时最多一次退出RTS；零Flash写擦，RTC变化后的校时另行确认。** 旧窗口授权已用完，准备页确认不能替代新的当次授权。

这个窗口的核心问题是“本板原版stub能否保持单次1M会话并取得可归属的状态／稳定读回”，不是重新验证ROM捕获或提前替换boot。取得有效数据后按独立事实审阅，只补影响下一写入动作的最小缺口；不要求为总`passed`重复整窗。当前阶段保留同一分支，实际协作／活动顺序只回STATUS。

<a id="stub-observer-device-20261110"></a>
## 2026-11-10 原版stub实机有限状态、接收缺字及独立收尾

### 当次授权与动作

检查点`dce2748`，用户明确“现场条件满足，授权本次观测”，范围沿用上节，绑定原11/03 CycleLog完整归档、main `10560604…`、原双NOR及主机包`ota-stub-observer-build-20261109-005`。预检COM5／CH340位置1-1.1、disable_modem=1通过。`device-001`准备120秒超时，worker_started=false／entry_attempted=false，无开口或复位；用户答“现在可以，重开准备页”后在`device-002`实际确认。父／worker命令、配置SHA与原始流见[实机证据](evidence/2026-11-10/ota-stub-observer-device.json)，本地两次目录及执行源码另归档，旧失败保持。

实际只一次1M开口对象、DTR=false，一次主动入口RTS及一次SYSRESETREQ，运行同SHA原版RAM stub。ready快照完整：PMR=0x4／CPUWAIT=1，RSTR1=0；DMAC1通道7的CCR@0x50081080=0x10AF、CNDTR=32362、源0x50084024→目的0x2004396C，其他16个采样通道EN=0。该端点为UART1 RDR→RAM配置；不能由此认定DMA已归属stub或LCPU／全部总线主设备持续静止。

### 首份载荷不足与核心证据

唯一`burn_read 0x12000000 0x01000000`请求后，RX offset1578开始载荷，16778642开始完整`CRC:0x6b38d8a5\r\nOK\r\nmsh >`尾文。载荷16777064B，比16MiB少152B；官方同参数CRC为0xCF4AD786，与设备0x6B38D8A5不符。最后16KiB块剩16232B载荷，工具继续把25B尾文纳入数据，仍差127B，最终在0x12FFC000等待10秒超时。这是实际捕获不完整，不是只缺报告或附加时间戳；不能据尾文、放宽期限或旧备份补齐而采纳完整NOR。

1037285条RX事件offset连续，累计16778667B；实际TX与意图134200B完全一致。它们只证明已返回给记录器的字节连续保存，152B丢在设备、驱动或上层读取的哪一层仍未知。捕获前0x421000B与11/08备份逐字节一致；首个差异在0x503D60，后段无法用单个152B删除对齐全部旧数据，且旧片CRC不同。首份最终BIN未生成，第二份及after寄存器未开始。ready有限值和退出证据独立保留，稳定双读不记通过。

从entry开始196.085秒，已授权的唯一fallback RTS high／low完成；未发正常burn_reset，未追加重连或整窗重跑。子进程退出1、外层worker0，无强杀；串口与租约关闭。原程序返回及应用保存记录通过：boot28→29、saved174→175，保存时长及场景未倒退，保存失败0／活动fault0／累计fault仍3，CycleLog无活动，571.213秒未持久尾段仅在电脑。前次boot27到本窗前28的来源未知，不能算成本窗复位。

### RTC与人工末态

RTC再次回到2000年，用户自行通过手机连接校时；主机没有执行后续校时命令，也没有补读手机校时后的UTC／步数。用户最终明确“常亮已关，时间／显示／触摸／KEY1正常”，本窗收尾完成。用户确认RTC本身不阻塞OTA，与升级核心结果分项处理；不会为RTC总失败重复ROM演练。

本机disable_modem=1保持。用户所引官方说明描述“打开串口意外触发RTS复位”的规避；本窗是程序显式RTS复位，不能据此判旧设置失效或要求重设。已有软件reboot保时／RTS丢时对照，且11/09未SYSRESETREQ已丢时，仍指向RTS关联复位／供电路径；具体RTC电源轨未测。设备内OTA的重启与RTC保持另按实际路径验收。

<a id="stub-buffered-20261110"></a>
## 2026-11-10 接收证据记录缓冲与缺字回归

实机约103万次RX返回常为1／31B，每次在互斥锁内同步写原始文件及JSON事件，再继续串口读取。该热路径存在明确小块写盘开销，但不足以把它认定为152B丢失根因。本轮只改项目主机记录层：三类二进制缓冲各64KiB、事件256KiB，总容量448KiB；逐次原始字节、offset、长度和时间仍保留，未更改官方库／stub、串口读策略、1M、块大小或CRC规则。

TX意图在发送前刷新，实际发送后日志失败仍返回已消费长度并锁存错误；阶段事件、下一协议操作及最终退出显式刷新全部流，失败则阻止新协议及正常入口RTS，保留一次已授权清理及low释放。所有复制句柄共用记录器。`trace.flushed=true`表示刷新成功交给OS，不等于掉电持久；强制回收可丢缓冲尾部，不能作为完整流证明。

主机包`ota-stub-observer-build-20261110-001`的Rust7/7／Release与OTA Python140/140（125.580秒）通过。实际固定库的完整双16MiB分片模拟通过，事件／RX底层文件write为1215／678次；负例在正确CRC计算后删152B并保留CRC／OK，仍在最后块超时、未生成NOR文件，按模拟授权fallback且关闭资源。新增缓冲满／最终flush失败守卫及原TX析构不重发、日志恢复不能重开入口均通过；只读审查未见阻断。[软件证据](evidence/2026-11-10/ota-stub-buffered-software.json)保存源码、精确EXE、日志、正负例及逐成员回读包。本软件轮没有设备动作；原四类浏览器交互证据复用，UI流程未改。

实际写擦准入仍需核明固定bin的DMA归属与擦除范围。本地限定目录未取得同版源码／ELF／map；官方[驱动映射](https://github.com/OpenSiFli/SiFli-Wiki/blob/main/source/en/faq/peripherals/flash.md)及[下载流程](https://docs.sifli.com/projects/solution/7.FAQ/production_line/burn.html)也只给驱动选择／调用流程，不能用来证明该SHA bin内部擦除包络。后续采用有界固定bin核验，保留核心证据，不把相似SDK HAL代码当作同版实现。

有界固定bin核验已按原库装载基址0x2005A000定位命令表：`burn_erase_write`指向0x20065068，消费者0x20068A04把长度按运行时粒度取整，再调用0x2006E164；bin自身字符串标识该函数为`rt_nor_erase_rom`。其sector为`4096 << byte(handle+0x24)`，block为`65536 << byte(handle+0x24)`，仅满足长度与地址条件时选block；不能据4096请求直接宣称64KiB擦除。主代理抽查sector构造指令，与只读审查结果一致。

实际地址映射还取决于特殊句柄0x200007AC／范围0x200007E8、五个72B句柄`[0x20041FF4,0x2004215C)`及后备索引0x20000464。命令表指针为`word[handle+0x0c]`，索引27／41对应`T+0x103`／`T+0x181`各9B，opcode再写入控制器；运行时具体值尚未读得。UART1与1M初始化在bin内可见，ready的DMA7仍只由端点间接支持，不能声称已证明写擦期间所有权。下一适配只为固定RAM配置短窗补这类具体缺件；旧ROM／双备份证据继续复用，未授权写擦。

<a id="stub-geometry-20261110"></a>
## 2026-11-10 固定RAM配置短窗软件与现场合同

从`bb785e3`接续，核心问题缩小为本板原版stub的Flash句柄、命令表和UART RX DMA绑定。采用同一原库、原stub及1M单会话，`--geometry-only`跳过两份NOR及after寄存器，只补缺失的运行时配置。[固定bin依据](evidence/2026-11-10/ota-stub-geometry-static.json)与[软件证据](evidence/2026-11-10/ota-stub-geometry-software.json)分别保存，旧152B失败不改写为成功。

### 固定范围及判定

- ready寄存器280B沿用原快照。固定RAM共568B：五个72B句柄、特殊句柄72B、后备索引及共享状态各8B、UART对象120B。
- 仅当UART对象的DMA指针4B对齐且位于`[0x20000000,0x20059FC0]`时，再读一个64B结构。核其Instance／Parent／三回调与先前ready通道、UART RDR及RX目标的关系；结果是顺序采样时的配置绑定，不证明之后持续静止。
- 六个句柄各读命令27／41；每项取覆盖9B记录的对齐12B窗口，合计最多144B，仅接受完全位于原stub镜像`[0x2005A000,0x2007A6D0)`的地址。保存opcode与原镜像逐字节比较；越界、空指针或未选中句柄如实保留未知，不追读其他地址。
- 以上采样最多1056B；装载／调试协议和原stub既有寄存器设置仍按原合同，不把采样字节数解释为总线流量或全部只读。主机独立复核原始块、整数形状、指针和命令索引，并报告目标B地址匹配的句柄、NOR字段及条件sector值；所有结果保持`all_flash_users_controlled=false`及`physical_erase_envelope_verified=false`。

### 软件验证与保全

本机`artifacts/ota-stub-geometry-build-20261110-002`绑定7个项目构建源，Rust1.90.0／GNU target的8项测试与Release通过；冻结EXE为`86cc7c37…`。OTA Python145/145、134.930秒通过，新增固定RAM正例、坏指针拒绝解引用、结果形状与IPC有界读取负例；原双NOR及ROM profile回归保持。正例不产生NOR请求或BIN，正常返回命令单发；坏指针仍保留完整固定块而不生成写入许可。

浏览器已实际点击RAM计划的RTC异常和自动阶段取消：前者RAM／保存记录／资源关闭／模拟末态4项通过，RTC单项失败；后者自动阶段禁用确认，取消后child回收、串口／租约关闭。该页面证据的执行源码已冻结，之后仅`ota_rom_device.load`加入PermissionError的250ms只读重试，页面／动作状态机未变；新版本由145项回归覆盖。原142项回归出现一次Windows文件拒绝访问，不能确定锁持有者；发布本已采用临时文件原子替换，未改成重发请求。中断回归及失败目录均保留，最终完整日志另存。本软件轮没有COM枚举、串口打开、复位或新固件构建。

### 待当次确认的最小设备窗口

总窗上限300秒，stub阶段60秒，bind30秒、前后应用各60秒、人工准备／返回／末态各60秒；这些阶段共享总期限，不相加延长。建议现场预留5分钟，原板原CycleLog固件、USB／BAT接线固定、人在旁、显示触摸正常，关闭其他串口工具，开启临时常亮供前后态读取。

待授权动作精确为：**一次主动入口RTS、一次SYSRESETREQ，装载同SHA原版RAM stub（含原BKP0R／PA21设置），读取上述ready与固定／有界RAM配置，单发burn_reset返回；异常时最多一次退出RTS。** 没有NOR读取或Flash写擦，不自动校时；RTC变化独立记录，升级核心判定不以RTC连续性为前置。应用RAM尾段只保全到电脑，返回后由人确认原程序，再读保存记录并确认末态、关闭常亮。旧观测窗已结束，新短窗尚未授权。

完成条件是取得可校验的固定配置原始值与本板句柄／命令表、UART DMA关系；未知项明确指出对下一写入动作的影响。若核心数据有效，即使RTC或辅助报告失败也按独立事实继续审阅；不为双NOR总passed重复整窗。随后仍须结合其他Flash使用者及真实写擦／恢复准入审查，采样本身不放行boot或B写入。当前活动和唯一下一步回STATUS。

### 本窗实绩与选址修正（合同已执行、窗口已关闭）

上述待确认合同由用户对`2c5dafb`明确授权后执行，002包在原CycleLog上运行2.703秒；ready280B、固定RAM568B及MPI2命令记录24B，共218次读取／872B。主代理从TX中逐一取固定DAP地址、按RX偏移还原全部响应，与报告每个word一致；TX意图与实际相同、RX／TX偏移连续。B目标匹配`0x2004203c`／MPI2`0x50042000`，容量16MiB，`H+0x23=0`／`H+0x24=0`，表`0x200751d4`的命令27为`0x20`，命令41全0且原bin字节一致。容量恰为16MiB时sector函数选27，4096B长度小于65536B不进入block分支，**固定bin＋本板配置支持4KiB sector路径**；本窗没有实际擦除，不能写成物理邻区已验。[现场原始流及复核](evidence/2026-11-10/ota-stub-geometry-device.json)。

本次读取的UART对象`0x20000ad8`有1M／UART1配置但DMA指针0。进一步核固定bin：`0x20062528`初始化该对象，`0x2006673c`用于调试发送；ISR`0x2006250c`及RTOS配置路径使用另一个对象基址`0x20042260`。此前选址把调试对象当成RTOS接收对象，属适配错误；因此DMA绑定未成立，不能把零指针解释为无活动DMA。003包仅把采样和主机复核改为RTOS对象、显式记录／检查对象地址，未扩大字节上限；Rust8/8、Release和对应Python17/17通过，后续全OTA146/146通过。现场002源码已独立冻结，旧证据和错误解释保持可追溯，没有重采设备。

单发burn_reset返回，无fallback RTS；boot29→30／saved176→177，已存时长与场景未倒退，保存失败0／活动fault0／累计fault仍3，206.081秒RAM尾段仅保全电脑。worker／child均退出0，无强杀，串口／租约关闭；操作者在页面确认返回及关闭常亮、显示／触摸／KEY1正常。RTC重置独立记录，主机未校时。该设备窗口结束；后续规则纠偏指令没有新增设备授权。

<a id="ota-delivery-20261110"></a>
## 2026-11-10 交付收敛与下一设备成果边界

用户指出把长期阶段当作单个PR边界，导致软件长期积累，并反复围绕观测／模拟／工具修正推进。此次同步AGENTS、CONTRIBUTING及DOCUMENTATION-WORKFLOW，按可独立审查、验证和回退的变更及时交付；达到有限边界即交付，新目标进入后续变更。[PR211](https://github.com/e-n-ye/wristflow/pull/211)规则修订、[PR212](https://github.com/e-n-ye/wristflow/pull/212)固定探针软件包已分别合入，ROM／stub主机工具及已有现场证据另作一个变更；不等待B执行或完整OTA，不按旧18个检查点机械拆PR。

有效成果分三类使用：11/08双16MiB及原boot／B恢复切片是当时备份；11/09 ROM进入／2.962秒保持／正确SP原流／独立释放和原程序恢复按各自窗口成立，不伪称同窗连续；11/10原版stub有限快照及本板MPI2／命令表配置支持条件擦除路径。首NOR少152B且CRC不符是真实数据缺失，仍不能作为完整新备份。缓冲、IPC短暂拒绝访问和UI报告问题作为辅助工具事实；RTC单独处理。交付审查发现的损坏ROM响应误报无动作及旧备份退出未知释放租约影响软件集成安全，已定点修复／负例验证；不借此扩展观测工具。[最终主机交付证据](evidence/2026-11-10/ota-host-delivery.json)。

**写擦控制的有界判断**：现有快照不足以证明整个写擦期间持续受控；修正UART对象再拍一次也不能独自回答持续性。本轮不再采样。后续离线评审只覆盖固定SHA bin中①运行入口对LCPU／其他主设备的控制来源，②UART RX DMA实际调用／端点及写擦期间访问范围，③每条写擦前后控制和异常退出。输出必须落成单会话、无重连／重试、原程序停止、明确其他Flash访问者控制、精确地址／长度及只执行一次恢复的可执行合同；不能把“DMA全零”当统一条件，也不能把端点线索当全部所有权证明。

**离线停止条件**：上述路径／必要控制来源可以由固定bin与已有有效值闭合时，完成合同和对应软件故障验证；若存在不能定位的运行时所有者、未知总线访问者或控制调用，则列明它将影响哪条写入及缺少的控制，并结束这轮判断。此时替代路线是单独评估可审阅、可构建且显式控制这些参与者的官方RAM下载程序或自有受控写入适配；需SDK／路线取舍时先提供证据与代价讨论，不暗改锁。禁止以不断增加类似短窗延长本次交付。任何新观测提案必须同时给出“缺哪个值／它改变什么决策／哪种结果足以结束”；回答不了则不增加采样。

**下一个设备成果的有限验收边界**：建议只验证B首4KiB`[0x12420000,0x12421000)`的候选写入→独立完整读回一致→恢复同窗新鲜原4KiB→再独立读回一致，并比较后60KiB保护区前后逐字节不变；B后60KiB含53547个非FF字节，不能扩大擦除。保留原boot／FTAB／A／loader／FS／KVDB，不在这一步更换boot。结束时原程序返回、保存记录不倒退、资源关闭及人工末态确认；RTC不参与核心通过判定。该合同必须先闭合写擦控制和异常恢复，再取得具体当次授权；本页只是验收边界，不是执行授权。成功后获得首个真实写入／读回／恢复结果，B启动／boot替换及自动回滚分别进入后续可验收变更。

以上为PR213交付时的评审边界。随后有限审查及用户已选官方路径见下一节；其余设备范围保持，持续控制证明的具体使用方式按后续选择收敛，不据本节恢复自有下载器或新增快照任务。

当前活动和唯一下一步只回STATUS；本节不建立第二任务队列。测试数量、工具完善和检查点提交仅支撑结论，OTA主线以设备写入、启动、恢复和回滚结果推进。

<a id="b-sector-admission-20261110"></a>
## 2026-11-10 B首4KiB准入合同与控制评审停止点

从已集成`ae11347`继续，本轮仅完成有限离线控制判断及下一设备结果的合同，不增加观测工具／设备实验。[证据](evidence/2026-11-10/ota-b-sector-admission.json)绑定同SHA原stub、原库源、五个限定反汇编窗口和候选／恢复文件。源码检查与既有设备值分别使用；本轮未构建固件或操作串口。

本节保留`6a9e832`合同交付时的状态；其中“缺执行包／没有可执行写入入口”已由下方[软件执行包](#b-sector-package-20261110)接续。设备写入／恢复仍待当次授权和实证，旧合同及历史证据不改写为已验。

### 固定stub的控制判断

`0x20060D54`确实有LCPU控制代码：读取`0x40040000`，bit2未置时于`0x20060D64`置CPUWAIT位、`0x20060D68`写回`0x40040000`，随后于`0x20060D76`写复位寄存器`0x40000000`。本轮记录了三个调用点，但限定范围没有建立“RAM向量入口每次必经”的完整链；原库装载源本身只显式持有HCPU调试／SYSRESETREQ／PC／SP。既有ready的CPUWAIT=1可继续采纳为该时刻事实，不能由helper存在补成全程控制。

4KiB擦除分支的外围调用为`0x2006AD06 → 0x20060110 → 0x2006AE44`。外围函数分别转到原bin自标识的`rt_flash_lock`（`0x2006E34C`）及`rt_flash_unlock`（`0x2006E498`）；前者受`RAM[0x20000470]`、`RAM[0x2004168C]`位图及句柄索引条件控制，可以直接返回。直接被调锁函数的IRQ保存／恢复叶为`0x2005A5E8`的`MRS PRIMASK; CPSID i`与`0x2005A5F0`的`MSR PRIMASK`；锁成功路径在返回写擦调用者前已恢复PRIMASK。**这是条件RTOS同步，不是贯穿擦除的禁IRQ或全部总线排他合同。** 限定路径未建立DMA停止或持续所有权依据。

DMA7在既有快照中是UART RDR→RAM，没有直接NOR端点；不能仅因EN=1认定会与Flash冲突。真正未闭合的是写擦期间配置、缓冲／回调及其他总线主设备由谁控制、由何代码保持。再次取得RTOS UART指针或锁开关的某个值，仍不能证明持续性，故不以它们申请新采样。

**离线结论及停止点**：本轮没有建立原stub对所有参与者的全程排他证明，也没有证明原工具实际失效。限定核查到上述函数及其直接锁动作即停止，不扩大为全bin逆向。已有4KiB条件擦除路径、双备份、ROM保持／退出及应用恢复证据保留，不重跑总passed。用户随后明确选择沿用已工作的官方RAM下载程序；据此保留原工具及具体未知，用受支持下载流程、精确范围、独立读回／恢复和有限失败收尾组织下一实验，不把“重新证明厂商内部所有排他机制”变成无限前置，也不伪称全程排他已验。当前仍未放行设备写入：缺的是符合本合同的受控主机执行包及当次设备授权。

**选择依据及对比边界**：本板11/03由官方`sftool0.2.5`以500000波特执行boot／main／FTAB的`write_flash --verify`退出0，随后原CycleLog固件有运行／恢复证据。这支持复用成熟工具，不代表本次B首4KiB及邻区恢复已经验过。当前单会话桥调用固定原库／同SHA原stub，以1M执行，主机记录层属于项目适配；不能把它与既有500000波特官方CLI直接视为同一完整验证条件。历史官方EXE未在本轮核出完整连续的同SHA stub字节，故不声称两者嵌入镜像已逐字节证明相同；不因未匹配继续展开二进制研究。后续执行包必须明确采用的官方库／程序、原stub及会话参数，新增主机守卫单独验证。首NOR少152B／CRC不符是实际读取失败，仍不构成擦写错误或替换目标端下载器的证据。

### 下一设备成果的固定输入、顺序与失败边界

合同目标只为B首4KiB完成一次候选写入和原字节恢复。候选为已构建`ota-execution-probe-20261108-006/probe-b-sector.bin`，4096B／SHA`14102c47…`；旧恢复文件SHA`154ff4e9…`。旧B首4KiB含**3895个非FF字节**，不是空扇区，必须恢复实际原字节。旧备份作为身份门槛，同窗新鲜前态是当次恢复输入；B后60KiB有53547个非FF字节，继续受保护。

| 顺序 | 操作与进入条件 | 足以结束该步的结果 |
|---|---|---|
| 1. 绑定与保全 | 固定原板／CycleLog构建、SDK锁、候选及双备份；新鲜应用记录，保全RAM尾段；同一端点租约／进程；当次具体设备授权 | 来源／SHA可核，原程序保存记录无失败，未知变化在首写前停止 |
| 2. 进入官方下载流程 | 沿用固定SF52／NOR官方ROM装载和原RAM stub，不从运行中Product直接擦写；主机持有整轮端点租约，执行来源／参数冻结，沿用既有ready快照判据 | 来源／模式与限定值异常在首写前停止；DMA启用本身不拒绝，也不要求全零；遇到直接NOR端点或未解释状态先停止。有限快照不声明全程控制，不再为补这种声明追加采样 |
| 3. 同窗新鲜前态 | 只读`[0x12420000,0x12430000)`64KiB，核精确长度／传输CRC／完整终结；与绑定旧B及保护区比较 | 保存首4KiB原字节和后60KiB保护字节及SHA；不匹配则停止，不覆盖用户未知变化；候选必须与前态不同，避免CRC相同跳过被误当写入实证 |
| 4. 候选写入 | 仅地址`0x12420000`、恰4096B，最多一次候选擦写；无整片擦除、范围对齐扩大或任意地址入口 | 目标完成状态与主机原始字节完整；CRC仅作协议检查，尚不算读回通过 |
| 5. 独立读回 | 同一受管会话重新读上述64KiB，完整CRC及逐字节比较 | 首4KiB等于候选，后60KiB等于前态；任一差异形成失败，不进入B启动或boot操作 |
| 6. 原字节恢复 | 只用本窗已封存的首4KiB，恰同一地址／长度；最多一次恢复擦写 | 不使用全片恢复、旧目录文件替代或无界重试；协议状态必须明确可执行，不能在超时后的未知接收状态盲发恢复命令 |
| 7. 恢复复核与退出 | 再独立读64KiB，随后按所选路径的明确退出方案回原程序 | 全64KiB等于新鲜前态，应用已存时长／场景不倒退，串口／进程／租约关闭，人工确认显示／触摸／KEY1及关闭常亮；RTC单独记录 |

首写前错误只清理所属会话。首写可能已发生后，只有控制／协议状态仍可信且恢复已获当次授权时才进入一次恢复；通信、日志或目标状态未知则停止新协议、按所属清理合同收尾，保留“B可能改变／未证恢复”及原4KiB文件，不能因原程序返回就记恢复通过。若需要重新进入ROM恢复，那是另一次明确范围的恢复窗口，不在本合同中自动重开／复位。所选实现必须先给出有限命令等待、总窗和清理余量并通过故障验证；当前没有可执行写入入口，不能把表中的顺序直接交给旧capture执行。

本步不写boot／FTAB／A／loader／FS／KVDB，不运行B探针，不验证掉电自动回滚。邻后60KiB相等只证明该保护区的前后结果；物理擦除包络还须结合已核命令路径判断，不能由未变化字节推断每个物理扇区从未被擦过。

### 控制路径选择（用户已选择官方路径）

| 路径 | 内容与代价 | 对推进的影响 |
|---|---|---|
| 已选：沿用官方RAM下载程序 | 保留固定官方库／原stub的Flash算法和下载流程，只补本合同所需的主机地址／输入／会话／取消／独立读回／恢复守卫；不增加自有目标端写入程序 | 复用同板已有官方工具写验经验，新增代码较少；厂商内部持续控制仍有未证明部分，薄主机适配及局部恢复尚须模拟／设备验收；不能把它们计为已通过 |
| 备选：项目自有受控RAM入口 | 复用现有NO_OS RAM工程和锁定SDK的MPI／NOR HAL，显式控制参与者，另做最小目标程序和主机会话；只有出现原官方流程无法满足本合同的具体缺陷时才重新评估 | 源码及控制责任可审查、可复用到loader；同时新增初始化、时序、RAM放置、协议及恢复代码的风险，开发和首验成本更高，不能天然视为更安全；重新选择须给出具体依据和代价 |

用户原文为“沿用已经工作的官方RAM下载程序，我感觉会更好”。本轮最初偏重可审查性而推荐自有入口，没有充分权衡新增代码风险；现已按用户选择和同板官方写验依据收敛，保留自有入口为有具体理由时才讨论的备选。锁定SDK已有LCPU控制和MPI／NOR能力，不因缺原stub的完整C源就替换已有工具。下一软件变更的有限交付边界是“默认不触设备、只调用原官方写擦路径的B首4KiB执行包及故障验证”，不等完整手机OTA后交付。官方RAM下载程序服务于电脑UART首装／救援；未来手机OTA由板上loader／DFU服务处理，二者不是二选一的无线升级架构。

### 距离OTA上板的实际差距

以下是成果差距说明，不是第二个活动任务队列；当前唯一动作回STATUS。

| 要取得的设备成果 | 已有基础 | 尚需完成 |
|---|---|---|
| 首次受控Flash写入／恢复 | 下方本次B首4KiB候选／独立读回／原字节恢复实证已完成，后60KiB保持；双备份与原程序恢复继续复用 | 本次有限边界已关闭；不扩大为整片NOR或全部物理擦除行为结论 |
| B程序真正启动 | 固定探针、可选执行RAM boot及三阶段tag／CRC结果协议已构建 | 设备上从B执行、boot映射／启动与原boot恢复；当前B首4KiB实验不包含这项 |
| A/B自动回滚 | 纯启动模型、双记录持久模型与只读loader原型 | 冻结实际分区；真实双擦除单元写回／provision、镜像核验与启动路由、应用确认；设备上验证未确认重启、损坏记录及断电恢复 |
| 手机推送整包并升级Product | 现有BLE、官方DFU参考与整包检查 | loader当前显式禁BLE／DFU／写入；接入传输、完整性／发布者认证、保存退出屏障、loader供电保护和数据兼容，跑通正常包及拒绝／断连／取消等失败路径 |
| 首版OTA可用 | 上述软件组件与实验依据 | 同版升级后版本可识别、配置／记录保全及代表功能回归，失败可恢复／回滚；RTC相关问题单独处理，不把整轮工具passed当设备结论 |

手机端优先保持官方DFU协议兼容，使用思澈SiFli BLE／OTA工具选择手表及本地升级包；不要求首版先开发手机App。锁定SDK的[说明](../vendor/SiFli-SDK/example/ble/peripheral_with_ota/README.md#手机app和demo工程获取使用)列出Android安装入口及[Android示例](https://github.com/OpenSiFli/SiFli_OTA_APP)、[iOS示例](https://github.com/OpenSiFli/SiFli_OTA_APP_IOS)；本轮只核到这些入口，没有验证最新安装包或其与自有A/B loader的端到端兼容。Android例程对应“SiFli-SDK OTA”，iOS例程明确写“Nor Offline”，不能直接把旧offline示例当作已选A/B路径。正式接传输时要核所选协议／包格式并验证官方手机端能完成传输；如不兼容，再提出手机SDK适配的具体代价。日常连接与OTA工具可分别使用，Gadgetbridge升级集成为后续可选项。当前Product和loader未接通OTA服务，安装手机工具本身不能使现版手表升级。

<a id="b-sector-package-20261110"></a>
## 2026-11-10 官方路径B首4KiB执行包（软件交付）

按用户已选官方路径，从`6a9e832`完成一个有限软件成果：新增独立主机二进制`wristflow-ota-b-sector`和`ota_b_sector.py`，直接复用固定官方库`be2adab3…`的装载、`WriteAndErase`／`send_data`和CRC读回API，运行的仍为同SHA原版RAM stub；没有目标端代码、Flash算法或SDK修改。[执行包证据](evidence/2026-11-10/ota-b-sector-package.json)绑定源码／EXE／输入、故障矩阵及模拟页面。原只读observer保持独立入口，拒绝写入计划或写入授权字段。共用快照与RTS函数原样提取到`common.rs`，原ROM／只读profile回归覆盖。

### 固定行为与失败状态

输入同时绑定完整原双NOR、固定4096B候选SHA`14102c47…`、原Product完整构建／Flash记录和归档、SDK锁、原stub、冻结EXE及源码。Rust配置拒绝未知字段／地址／模式，真实模式只接受canonical COM及当次入口／装载／寄存器观察／B写入／原字节恢复／返回授权；主机父进程在创建输出或worker前检查写入与恢复双授权。simulate不导入／打开真实串口，只用synthetic peer驱动实际原库。

单次1M／DTR=false会话沿用原ROM装载：一次入口RTS、一次SYSRESETREQ及官方BKP0R／PA21，ready采样后要求CPUWAIT=1、没有直接NOR DMA端点。允许已知DMAC1通道7的UART1 RDR→RAM，不要求DMA全零；其他启用通道或形状未知时在首写前拒绝。此守卫只是有限前态筛查，不声明整个擦写期间全参与者受控。

正常事务严格执行：①读`0x12420000..0x12430000`64KiB并核CRC／末尾OK／旧B对应字节；②把本窗首4096B写为新恢复文件并`sync_all`；③固定候选4096B擦写一次；④独立读64KiB并比较候选／后60KiB；⑤用本窗原4096B恢复一次；⑥再独立读64KiB，全部等于前态才证明恢复；⑦正常单发burn_reset。原库的增量CRC相等跳过路径不用于本实验；候选等于前态时首写前拒绝，避免把未实际写入当成写入实证。

每个写意图先把“可能改变”状态保存到新的`state-NNN.json`并`sync_all`；候选标记在第一条变更命令前持久化，最终报告缺失仍保留这些文件。主机从文件重新比较本窗前态、恢复文件、候选及恢复后的64KiB，拒绝与报告布尔不符、外来／缺失／异形结果；缺报告或拒收时入口、Flash写入和B改变状态保持未知，不能称“未操作”。首写以后未证恢复，即使原程序和保存记录返回正常也保持`recovery_required=true`。

完整CRC读回若仅比较不符，协议仍同步，执行一次原首扇区恢复并保留原失败；后60KiB若已改变，不扩大写入恢复它们。任何协议、CRC、取消、全局预算、记录／checkpoint失败均停止新协议，不盲发恢复／重试／重连。只有完整执行且最终状态成功持久化、全部64KiB恢复匹配时，才允许正常返回命令；其他情况仅在本次授权允许时最多一次退出RTS并释放低电平，清理成功不等于Flash恢复成功。持久报告、raw流和本窗原4KiB全部保留，未恢复需要另一次明确恢复窗口。

父进程复用Console／Journal、连续PortLease、外层Windows Job及唯一worker，Rust子进程有取消／180秒监控；驱动挂起时内层终止并回收，外层Job兜底，退出无法确认继续保留lease。总窗600秒，bind30／前后态各60／stub180／grace10秒，人工准备／返回／末态每次120秒，共用总期限及清理余量，不相加延长。界面分列候选、原字节恢复、应用保存、进程租约、人工末态和RTC；RTC失败与核心写入／恢复分开，不自动校时。

### 验证与设备准入边界

Rust写入程序8项及只读程序8项测试／两程序Release通过，覆盖持久记录最终失败后禁止burn_reset、Trace故障锁存／不重发和ready筛查。Python执行包正负例覆盖完整／1与31B分片、前态变化／CRC失败、候选比较失败后恢复、邻区损坏、恢复不符、写命令／数据超时、读回CRC错、恢复协议失败、候选等于前态、输入注入／双授权、RTC单项、取消及驱动挂起强制回收；全OTA回归与最终源码对应的数量／耗时见证据。

实际浏览器点击三条模拟：成功6/6；写开始失败4/6，应用返回仍明确显示“B可能改变／未证恢复”；自动阶段取消1/6但资源关闭、未伪造末态或恢复。success／unknown-write用002包时的执行源另存SHA快照，之后仅补入口高电平意图的保守回填和Python写入EXE文件名核验，页面与正常／写开始失败路径不变；003包另验取消。完整失败日志保持：首次故障测试过早在TX文件刚创建时取消，得到可信“首写未尝试”而使测试预期未知失败；将等待条件改为实际TX事件后通过，没有扩大或绕过设备守卫。初次截图等待使用了不存在的页面文案，改读实际页面后保存结果，未重跑设备。

本轮只编译主机程序、模拟及检查文件，无COM枚举、串口打开、复位、Flash写擦或校时。软件包可独立合入，不等实机写入结果。下一设备窗仍需按精确包版本、原板原CycleLog／固定USB＋BAT／人在旁及原程序交互状态重新确认，并明确授权一次入口RTS／SYSRESETREQ、候选／恢复各一次、三次64KiB读取、正常返回及条件退出RTS；取消可能留下B未恢复的事实应同时说明。实际写入／邻区保护／恢复、B执行、手机传输和自动回滚均不由模拟通过替代；活动及下一步只回STATUS。

<a id="b-sector-device-20261110"></a>
## 2026-11-10 B首4KiB实机写入／读回／原字节恢复闭环

从已合入[PR215](https://github.com/e-n-ye/wristflow/pull/215)的`c990b93`接续，用户当次明确“现场条件满足，授权本次B首4KiB写入与恢复”。固定执行包004、原库／原stub、原板11/03 CycleLog构建归档及COM5／CH340位置1-1.1绑定，按上节合同只运行一个设备窗；没有重做ROM保持／双NOR或增加类似配置采样。[现场精简证据](evidence/2026-11-10/ota-b-sector-device.json)记录授权、命令、源码、原始字节偏移、CRC和全文件归档。

### 实际动作及核心结果

父窗96.846秒，stub阶段8.032秒；一次入口RTS及一次AIRCR=`0x05FA0004`的SYSRESETREQ，原stub沿用BKP0R／PA21。ready为PMR4／CPUWAIT=1、RSTR1=0，17个DMA中仅已知通道7 UART1 RDR→RAM启用；未以有限快照声明持续控制。保持同一1M会话，实际TX142545B与意图逐字节相同，RX199035B，全部事件偏移连续完整。

| 顺序与实读文件 | 实际操作／独立核验 |
|---|---|
| 新鲜`before-b64k.bin` | 一次`burn_read 0x12420000 0x00010000`；65536B与旧备份对应切片相同，传输CRC`e79f1a1b`／OK通过；封存本窗原4KiB |
| 固定候选及`candidate-b64k.bin` | 一次`burn_erase_write 0x12420000 0x00001000`，恰4096B候选，RX_WAIT／OK；独立读64KiB，CRC`04f43682`／OK；首4KiB匹配SHA`14102c47…`并实际改变3921B，后61440B不变 |
| 本窗原字节及`restored-b64k.bin` | 同地址恰4096B恢复一次，payload逐字节等本窗文件、SHA`154ff4e9…`，RX_WAIT／OK；第三次64KiB读回CRC`e79f1a1b`／OK，全部等于前态，SHA`8f65b59b…` |
| 退出 | 单发`burn_reset`并收到OK；没有退出RTS、重连或补写 |

独立只读复审按TX／RX文件和事件偏移重新定位两写三读、实际payload及三块CRC，不依赖工具总passed。最后`b_may_be_changed=false`有全64KiB逐字节依据；只限本窗读回范围，不声称窗口外NOR未变、物理扇区从未擦过或所有Flash使用者全程受控。没有boot写入、B探针执行、坏boot救援、自动回滚或手机DFU结果。

### 应用、资源与RTC末态

原程序boot30→31，saved代178→179、累计时长859228314→859229405ms及各场景未倒退；保存失败0、活动fault0、累计fault仍3。前态152.145秒RAM尾段保存在电脑；当前实时累计值下降125.702秒符合未持久尾段未恢复，不能说全部实时记录无损。前后UART记录由原解码器重新校验nonce／完整性，应用端口均关闭。

worker／child退出0，无强杀或保留租约；关闭后内核端点租约重新取得成功，此核对不打开串口。协作页中操作者实际确认返回及关闭临时常亮、显示／触摸／KEY1正常；准备点击沿用已明确给出的现场条件，不代替后两项物理确认。

RTC前后日期都为`Sat Jan 1 00:00:00 2000`、记录UTC0。工具以60秒差值容差给出`rtc_continuity=true`，这不能证明时间有效或时钟保持；页面6/6及其“软件流程通过”、generic `hardware_verified=false`原样留证，由独立原流核验给出限定B硬件结论。RTC问题继续独立处理，不为完善工具标签重复设备窗，不自动校时。

本合同要求的首次B首扇区写入／恢复成果已取得，应随证据及时交付。下一设备成果转向固定B探针真正启动及原boot／B恢复；先复用现有探针／兼容boot包，形成有限执行合同与软件验证，范围与新授权分别确认。当前窗已结束，活动及唯一下一步只回STATUS，不从历史命令自动运行boot替换。

<a id="b-execution-package-20261110"></a>
## 2026-11-10 固定B启动及原boot／B恢复执行包

本软件变更从已集成[PR216](https://github.com/e-n-ye/wristflow/pull/216)`dd3ce1e`接续，有限交付边界是：复用006固定目标镜像和原官方RAM下载流程，交付可审阅的主机安装／三阶段结果／顺序恢复及显式恢复入口，通过软件故障验证。没有新目标Flash算法、Product／boot固件构建或设备动作；新设备结果仍须当次具体授权。[软件证据](evidence/2026-11-10/ota-b-execution-package.json)保存精确源、构建、原输入、故障及页面版本，不等待完整OTA成功才交付。

### 固定输入、正常路径与验收

本节表格保存PR217原版行为；其中FTAB只比较前4KiB的准入覆盖不足，已由[完整启动元数据守卫](#b-ftab-metadata-guard-20261111)修正为12KiB。候选安装、启动和原区域恢复范围继续沿用本节，其余原软件证据不改写。

独立`wristflow-ota-b-execute`仅接受006的4096B候选`14102c47…`及58496B兼容boot`db747d90…`、完整原16MiB备份`9140bb4e…`、固定原stub`d4db9c27…`；拒绝未知字段／地址／任意镜像。`ota_b_execute.py`再核原双备份、冻结ELF／BIN／清单、源快照及同tag／marker；源仅换行变化时正文必须完整相同，原字节保留。默认构建及原observer仍只读，原B扇区profile的边界保持。

| 顺序 | 有限操作与放行条件 |
|---|---|
| 绑定／前态 | 原板原CycleLog完整构建／传输归档、端点及现场确认；连续PortLease／唯一worker／外层Job，读取新鲜应用原流，保全未持久尾段 |
| 第一次入口及新鲜原字节 | 一次RTS／SYSRESETREQ，装载固定原stub／BKP0R／PA21；ready筛查及MPI2 alias三字必须为零。读取FTAB4KiB、boot64KiB、B64KiB并与原备份切片完全相同；原boot末7040B须FF；保存并sync本窗原boot64KiB／B4KiB |
| 安装B，boot最后安装 | 仅B`0x12420000/4096B`一次擦写，独立64KiB读回：候选相同、后60KiB不变；通过后才向boot`0x12010000`写恰58496B一次，再读64KiB：前缀匹配候选、末7040B保持。FTAB／A／loader／FS／KVDB无写入入口 |
| 启动B及结果 | 单发`burn_reset`并要求OK；同一1M端口保留应答及后续全部RX，不清接收缓冲。最多15秒／1MiB接收（capture固定10秒），完整固定tag／IEEE CRC、PREPARED→MAPPED→EXECUTED恰三帧，按原解析器复核PC／SP／VTOR／cache／PRIMASK／alias／marker／1684B长度；齐全后保留250ms接收余量以拒绝额外帧 |
| 第二次计划入口 | 结果采集结束后，按该窗已明确授权的第二次RTS／SYSRESETREQ及同原stub重入；无失败重试或额外退出RTS。再次ready及alias全零，读取boot／B各64KiB，须等于本次已安装并读回的字节，避免覆盖执行期间未知变化 |
| 顺序恢复及退出 | 只用本窗原boot64KiB擦写一次并独立读回完全相同，才恢复B首4096B一次并读完整64KiB相同；全部恢复且最后checkpoint成功后才单发burn_reset／OK回原程序。核应用保存记录、资源关闭及人工显示／触摸／KEY1／关闭常亮；RTC独立 |

正常上限为两次计划入口RTS／SYSRESETREQ、两次burn_reset（启动候选／启动原程序）、四次固定写入和九次固定读取；总窗600秒、子进程180秒、准备／返回／末态各120秒，复用共同期限与退出余量。boot58496B是传输长度，名义4KiB擦除取整61440B，准入保护范围仍为完整boot64KiB；独立64KiB读回不被写入CRC代替。

新增读取都对应明确决策及停止条件：原版**FTAB前4KiB**比较只覆盖配置表项，未覆盖后方boot镜像头及running指针，不能据此完整放行搬运长度／路由，修正见后文12KiB守卫；**alias三字**决定后续Flash地址是否可按物理范围解释，每次ready只读`0x5004206C/70/74`三个整字，全部零才结束，任一非零或读取失败立即停止Flash访问。不会为证明“持续排他”继续增加相似采样。

### 失败关口与独立恢复入口

完整CRC读回只有字节比较失败时，协议仍同步：B比较不符就恢复B且不安装boot；boot比较不符则按原boot先、B后恢复，不启动探针，保留原失败。启动命令返回OK后，缺帧／坏CRC或tag／乱序是有限结果失败，可按已授权的第二入口恢复；接收I/O、写入协议、取消、期限、日志或checkpoint故障则停止所有新命令。新strict快照及alias读取失败后不发送DAP Exit；既有observer语义保持。

一旦boot可能被改写，额外RTS可能再次启动探针，因此该profile**没有fallback RTS**。未证明原boot／B恢复时，即使资源已关闭或应用看似返回也保留`recovery_required`；缺失／拒收报告将两区域状态保持未知。所有写意图在第一条变更命令前保存新的append-only状态并sync；取消可能留下未恢复区域，不能把释放租约记为原字节恢复。

`--recovery-from <先前执行窗>`是另一次明确授权的固定恢复模式：要求先前执行请求／原构建输入、可重解码应用原流及本窗封存的原boot64KiB`f59f948f…`／B4KiB`154ff4e9…`；不依赖先前总passed或完整最终报告，不递归接续恢复窗。恢复前态明确复用旧应用基线，不尝试打开当前停住的探针应用；一次原stub入口及零alias筛查后核FTAB／B后60KiB保护字节，按原boot→B恢复和读回，不重装候选／启动B。恢复后再读真实应用原流，比已存基线不倒退；不推断精确boot差或RTC连续性。模式不由失败自动启动，仍绑定新现场、授权、端点租约和Job。

第二次入口后alias是否会被实际复位为零，尚无本板已映射探针下的设备证据；原官方host下载链没有明确清alias调用，不据此推定原stub隐含行为。软件遇非零即停止且不自写清alias；该具体风险及可能无法在同窗恢复须在设备授权前说明。若确实发生，另行选择有依据的复位／清alias恢复方案，不盲写、不展开无界逆向。本包软件隔离和失败守卫可独立审阅，硬件未知不改写为已通过。

### 软件验收与后续边界

原库实际调用在synthetic UART上验证固定安装／三阶段／恢复、1／31B分片、FTAB变化、安装比较不符、缺／坏／截断／额外帧、初／二次寄存器与alias读取失败、第二入口alias非零、写入／恢复／启动ACK失败、取消与挂起回收，以及显式恢复模式。Rust测试／Release、OTA Python回归及浏览器模拟的最终数量和版本见证据；失败日志保持，源变化后的旧通过不冒充最终验证。

本profile将RTC有效性及连续性独立展示：2000年零点即使差值在60秒内也不算有效时钟；不参与B执行／原字节恢复核心结论、不自动校时。本轮没有串口枚举、打开、设备复位或Flash动作；只证明主机软件和固定输入准备完成，B真实执行／重新进入ROM及原boot恢复、自动回滚和手机传输分别保留硬件验收。唯一活动及下一步回STATUS。

<a id="b-execution-device-20261111"></a>
## 2026-11-11 首次固定B执行在FTAB读取前置失败及独立返回

从[PR217](https://github.com/e-n-ye/wristflow/pull/217)已合入的`7897429`接续，原writer006／目标006／官方库和stub不变。用户当次授权固定执行包，并通过原协作页确认现场。110项输入绑定、55项源码哈希、原CycleLog625项源及29项产物归档复核通过；沿用175项Python、Rust测试／Release和模拟证据，无新固件构建。本次结果及完整本机归档见[精简证据](evidence/2026-11-11/ota-b-execution-device.json)。

### 实际停止点与原流结论

只执行第一次RTS／SYSRESETREQ和原stub装载，初始ready的alias三字全0。唯一Flash命令为`burn_read 0x12000000 0x00001000`，其后没有TX；13.553秒stub阶段结束，报`timeout while waiting for CRC response`。**没有发出Flash擦写、B启动、第二入口或burn_reset**，因此本次没有需要恢复的已写boot／B字节，也没有B执行或映射后重入结果。用户屏幕无法点亮并取消；进程及端点资源关闭，原程序当时尚未启动。

RX总5733B：`start_trans\r\n`位于`[1617,1630)`，载荷`[1630,5708)`仅4078B，随后`[5708,5733)`为完整`CRC:0xb65a4fec\r\nOK\r\nmsh >`。设备CRC等于原4096B的`b65a4fec`；实际4078B计算为`45faaba3`（原库反射算法init／xorout均0）。固定库先按4096B收满再解析CRC，因此把18B CRC／OK文本收入载荷，剩余CRLF／无换行提示符导致后续超时。这解释报错，不能把短数据改判通过。所收字节等于原前4078B，原末18B全零；零区中的丢字位置仍无法确定，禁止补零推成完整FTAB。

限定源码及旧成功流对照未发现主机缓存吞字路径：标志／行读取逐字节调用ReadFile，载荷阶段按大块请求累计短返回；项目RX日志已缓冲，没有逐字节flush。本窗和11/10成功的B64KiB读取均有大量1／31B返回，读取开始后均无clear；不能将这种模式直接归为原因。设备发送、UART／USB／驱动或主机接收哪层短收仍未知。扩大区域、延长超时或预读缓存优化均不能冒充已定位的修复。

### 独立授权返回、末态与交付范围

原包禁止异常后的额外RTS，故先保留停止状态；用户另授权一次100ms RTS及返回后只读核验。该恢复只脉冲RTS、不发串口数据命令，复用既有端点、租约、串口及Job守卫，不重跑实验、不写Flash／RTC。用户确认返回后，一次只读快照及原流CRC核得boot31→32／saved195→196，已存时长937033810→937034900ms、各场景未倒退、保存失败0；320.828秒RAM尾段只在电脑保全。所有进程和端点关闭、租约复取通过，最终用户确认临时常亮关闭、显示／触摸／KEY1正常。RTC回2000年独立记录。

离线汇总第一次使用不存在的单调时间字段，改用现有快照`closed_ns`后完成比较；证据首次导出缺日期目录，补目录后从已完成结果导出。两项辅助失败均没有追加设备读取。原页面保守的“恢复未证”标签、原始失败与取消报告完整保留，以原流无写入事实及另窗返回结论限定解释；不为补标签重做设备窗口。本机101文件ZIP逐成员读回一致。

本变更只交付真实失败、准确停止点和独立返回证据，不改变固定库、SDK锁、正式分区或目标镜像。B三阶段执行、映射后第二入口及原boot恢复仍待实机；接收完整性是再次安装前的具体门槛。实际下一步和授权只回STATUS，不自动追加原窗。

<a id="ftab-receive-check-20261111"></a>
## 2026-11-11 FTAB单次接收完整性软件闭环

从[PR218](https://github.com/e-n-ye/wristflow/pull/218)`90bb58c`接续，用户要求继续解决读取完整性。本轮有限成果是：在现有只读observer增加同一FTAB4KiB的单次检查、读取前后Windows接收错误位、独立原流复核和故障模拟，形成可审阅的最小设备补证包。源码检查、主机编译／测试和设备缺口分别保留；[软件证据](evidence/2026-11-11/ota-ftab-receive-software.json)绑定最终源码、原流回放、构建及交互版本。

### 固定行为、原生能力与判定

`ota_stub_observe.py --ftab-only`复用原`stub-observe` profile及Console／Journal／PortLease／Windows Job，和`--geometry-only`互斥。总窗300秒、stub≤60秒、人工准备／返回／末态各≤60秒；保全应用前后态，不改Product或目标固件。实际串口仍为原生1M／同一端点，原sftool-lib`be2adab37…`及原SF52 NOR stub不变。

正常路径仅一次入口RTS／SYSRESETREQ及原stub的BKP0R／PA21设置；strict读取ready及MPI2 alias三字，核CPUWAIT、已知UART→RAM DMA条件和零alias。任一alias非零或寄存器／协议未知立即停止Flash访问；读失败后不补DAP Exit。以上关口通过才向原官方库发一次`burn_read 0x12000000 0x00001000`，没有任意地址、boot／B安装、重读或擦写入口。原库长度／CRC成功、全部4096B等于绑定原备份且主机错误位干净才记通过；正常显式要求单发`burn_reset`返回OK。

新增能力是Windows原生`ClearCommError`及`COMSTAT`：只在该计划读取前后各采一次，保留全部错误位和RX／TX队列长度，解码接收队列溢出、字符overrun、奇偶、帧及break标志；未知位也保留。查询会确认清除驱动错误位，**不清空接收数据、不改变驱动设置或波特率**。使用原已打开COMPort的一个duplicate handle读取状态；主读口及状态handle均关闭后才记录端点drop。读取前已有错误或查询失败不发FTAB请求；读取后的状态即使官方读取报错也保留，错误／不可用不被填成零。

错误位非零可说明Windows驱动报告过相应接收问题；全零不能排除USB、设备端或未上报的丢字，也不能由此证明短收根因已修复。原库、串口依赖和算法不替换；Cargo仅直接引用既有锁定的winapi0.3.9来取得该原生状态。

Python在封存的本次FTAB RX范围内，按准确4096B边界、原CRC算法和原字节独立复核成功声明。提前出现的CRC／OK仅用来诊断短收，不能作为成功分隔符；数据自身含marker／CRC文字也不改变合法边界。缺字、坏CRC、内容变化或元数据矛盾均拒收，不补零、不忽略CRC、不追加协议。原11/11真实失败流离线回放仍明确拒绝4078/4096B，CRC为`45faaba3`而非报告的`b65a4fec`。

### 失败返回与验证边界

本计划从不改Flash，现场合同可明确包含：协议／CRC／取消／日志失败后停止新数据命令，仅用当次已授权的**最多一次退出RTS**返回原boot；不以新命令探测失步协议。正常路径只发一次burn_reset，两条返回路径不互相重试。启动命令返回非OK也失败停止并按同一有界退出RTS处理；没有授权则不复位。该准入不延续到会改boot的执行profile，原执行包仍保持无fallback RTS。

最终GNU构建的三binary Rust9／8／9项及Release通过，所有OTA Python183/183、302.446秒通过。新检查覆盖正常／1与31B分片、少18B但CRC／OK完整、CRC错、原字节变、非零alias／alias读取失败、CPUWAIT失败、主机错误前／后及状态不可用；故障分别验证不发Flash请求或不追加协议，并保留返回和资源关闭事实。原只读双NOR／RAM、扇区writer和B执行／独立恢复回归均保持。没有目标固件构建或设备打开／枚举／复位／校时。

浏览器实际模拟点击：正常5/5；少18B时FTAB拒收、返回／应用记录／资源／末态仍完成，预期4/5。初次准备及返回确认超时、一次浏览器点击等待期限均保留；最终有效模拟另有明确目录，不重写先前失败。真实丢字层和Windows状态尚待设备补证；活动项及新的设备授权只见STATUS。

<a id="ftab-receive-device-20261111"></a>
## 2026-11-11 FTAB单次完整读取与主机状态实证

本窗从[PR219](https://github.com/e-n-ye/wristflow/pull/219)`8c7b102`接续，用户当次授权≤300秒只读检查及有界返回；沿用observer002，未构建或改变任何源码／固件。24项输入、39项源哈希及原CycleLog归档通过；同COM5／位置1-1.1／禁Modem握手1，现场原板原固件和USB／BAT固定。精确输入、授权、原始失败与独立结论见[设备证据](evidence/2026-11-11/ota-ftab-receive-device.json)。

两次准备页到期都未启动worker，设备无动作。一次Bash heredoc误用于PowerShell的启动命令在解析前失败，未启动Python或设备访问；随后使用明确的本机Python launcher。用户聊天确认“设备已准备，可以重开协作页”后，launcher只把这项已有人工作出的准备确认提交给Console，并记录来源和代理提交者；没有自动确认返回或末态。有效实际窗口是`device-003`，不是三次设备尝试。

### 核心原流与原生状态

唯一入口RTS／SYSRESETREQ和固定原stub后，strict ready及alias关口通过。stub阶段3.5427788秒，只发一次`burn_read 0x12000000 0x00001000`；RX中marker在`[1617,1630)`，载荷`[1630,5726)`恰4096B，等于绑定原备份。完整CRC／OK位于`[5726,5746)`，设备报告及独立计算均`b65a4fec`，SHA`2d32df11790d85c9a06a5af060351f80aa42038459053cd2e7e4c824e96626d9`。原流长度／事件偏移、TX与意图流及原文件均独立复核。

Windows真实ClearCommError／COMSTAT前后错误位均0，前队列RX0／TX0，后RX5／TX0。后5B为仍待读取的`msh >`提示符，后续原口RX尾段保留`msh >burn_reset\r\nOK`。正常单次burn_reset得到OK，无fallback RTS，没有Flash擦写、boot／B安装或校时。这是一次完整FTAB与驱动未报告错误的设备结果；不能排除旧故障所在的USB／设备／未上报层，也不宣称永久修复短收。

### 返回、记录及工具关口

返回页60秒确认超时，原报告保持2/5／timeout及资源关闭；不为补工具总passed重跑核心读取。用户另在聊天确认原程序已返回、显示／触摸／KEY1正常和临时常亮后，补齐原授权范围内缺少的单次只读后态，没有新复位或FTAB读取。前后原流CRC重解码一致，boot32→33／saved198→199，已存时长941391105→941392195ms及场景未倒退、保存失败0，CycleLog无活动。1088.267秒未持久RAM尾段仅保全电脑，不能称全部运行记录无损。

worker／child均退出0、无强杀；串口／原生状态handle及外层租约关闭，后态结束后内核租约复取通过。最终用户在聊天确认临时常亮已关、显示／触摸／KEY1正常。前后均2000年／UTC0，时刻由01:30:44归零，RTC无有效时间或连续性结论、未校时。本机96文件ZIP逐成员读回一致，准备超时、返回超时、launcher及人工来源均保留。

本次核心完整性条件已取得设备证据，不再追加相似读取以补标签。完整B执行包仍须每次新鲜FTAB／原区域CRC及逐字节核验，任何失步照原守卫停止；该单次成功不削弱后续失败处理。固定三阶段B执行、第二入口alias及原boot恢复留给新的精确写入／启动／恢复窗口；本次只读授权已使用并关闭，实际下一步只回STATUS。

<a id="b-ftab-metadata-guard-20261111"></a>
## 2026-11-11 B执行包完整启动元数据守卫

在[PR220](https://github.com/e-n-ye/wristflow/pull/220)`13fe7da`完成4KiB读取及返回证据交付后，复核下一写入包发现：原执行包只比较FTAB前4096B，却用它表述完整boot长度／路由准入。锁定布局的镜像头从偏移4096开始，原boot头实际在4608（`0x12001200`），boot running指针在11268、main running指针在11272；原FTAB产物11288B。这些关键字段在原4KiB比较之外。缺口属于主机准入覆盖，不影响PR220实际4096B完整读回，也不改变首版A/B路线。

本轮有限修正是：B执行／显式恢复入口的首次FTAB请求固定为`0x12000000/12288B`，覆盖原11288B表及对齐尾部，原官方库核长度／CRC后，全部12KiB须等于绑定原备份才继续。输出改为`before-ftab12k.bin`，Python对普通安装的新鲜前态及显式恢复的写入前态作同范围独立复核。地址／长度仍是主机白名单，不能退回4KiB或任意传参；FTAB没有写入口。

该范围修正用于覆盖启动元数据；此前少18B的根因仍未知，短收／CRC错继续停止，不能用较大读取掩盖。正常路径仍四次固定写入、九次读取、两次计划入口／启动及原boot→B恢复；只有首个读取由4KiB变为12KiB。B4KiB、boot58496B／原boot64KiB、B恢复4KiB／保护64KiB、目标006 tag／镜像、原stub／库／SDK锁、总600秒／child180秒、零alias及无fallback RTS均保持原合同。

新增真实布局故障注入：改变boot头长度或running指针，保持前4KiB完全相同并给出有效传输CRC；普通安装与显式恢复四种组合均在第一份12KiB比较处拒绝，未读后续boot／B、未发任何写入或启动、未追加入口。正常模拟另核首次请求恰12288B，其他四写九读和三阶段／恢复回归保持。主机构建、最终全量回归和冻结版本见[软件证据](evidence/2026-11-11/ota-b-ftab-metadata-guard.json)；没有设备操作或目标固件构建，旧4KiB读回不冒充新12KiB准入已上板。

当前有效执行包由本节证据绑定的metadata-guard001及目标006组成；PR217原包、PR219执行companion002及其源／证据保留对应版本，不再作为新写入的完整元数据准入。新的设备窗口仍需当次范围授权，实际活动及下一步只回STATUS。

<a id="b-metadata-device-stop-20261111"></a>
## 2026-11-11 完整FTAB通过、原boot64KiB短收及独立返回

从[PR221](https://github.com/e-n-ye/wristflow/pull/221)`3f989a5`接续，用户新授权固定B／boot安装、启动和原区域顺序恢复，并在聊天确认现场。沿用metadata-guard001／目标006、原库及stub，111项绑定及原固件归档通过。无新构建、测试或源码改动。本轮[设备证据](evidence/2026-11-11/ota-b-metadata-device-stop.json)保存授权、两份前态、原流、独立复位及完整101文件本机ZIP。

### 前态与实际ROM停止点

第一应用前态`device-001`的样本39行token为`158650118352`，与快照头`15844385246650118352`不符，少8位数字；`export session changed`拒收。没有应用启动标志、ROM阶段请求或执行child，设备命令限只读前态；进程及端点已关闭。损坏流保留，未补数字或忽略会话检查；在原授权的B／ROM动作尚未发生时重新取得完整前态一次，实际ROM窗口为`device-002`。

唯一入口RTS／SYSRESETREQ后ready及alias三字全0。第一请求`burn_read 0x12000000 0x00003000`成功：RX marker`[1617,1630)`、载荷`[1630,13918)`恰12288B，CRC`d31e1907`及全部字节等于原备份；这是新12KiB元数据守卫的本次设备读取结果。随后唯一原boot请求`burn_read 0x12010000 0x00010000`失败，stub总15.5129849秒，报等待`0x1201C000`数据超时。

boot marker`[14077,14090)`之后载荷`[14090,79600)`仅65510B，少26B；尾段`CRC:0xdb7cf2d9\r\nOK\r\nmsh >`完整。设备CRC与原65536B均`db7cf2d9`，所收数据CRC`3df927a3`。对齐结果可由原boot删除`[19648,19662)`的14B和`[29934,29946)`的12B精确得到；这是字节缺失表示，不是USB／UART物理丢字位置或时刻的证明。原库没有输出可信完整boot文件，不能凭完整CRC文本接受数据，也不能靠延长超时补回已缺字节。

TX原流／意图及全部事件偏移独立核验，最后两条数据命令就是上述两次读；没有B区域读取、任何擦写、候选安装、启动、第二入口或burn_reset。B执行尚未到达，不能把这次失败归为映射、boot恢复或自动回滚失败。执行profile没有采本次boot传输的Windows接收错误位，上次4KiB observer全零不证明本次主机层没有错误。

### 独立返回与结论

主代理依据已知失败取消原返回关口，原通用`Operator cancelled`标签保持，但不是用户作出“应用已返回”的物理确认。worker退出0／child退出1、无强杀、串口／租约关闭。按无fallback RTS合同停住后，用户另明确授权一次100ms RTS及只读核验；该动作不发串口数据命令，不重跑boot读取或B实验。用户确认原程序返回、显示／触摸／KEY1正常并开临时常亮后，单次后态核得boot33→34／saved200→201，已存时长944685333→944686425ms及场景未倒退、保存失败0、CycleLog无活动。356.684秒RAM尾段仅保全电脑；前后均2000年／UTC0，RTC独立记录、未校时。进程、端点及租约关闭、复取通过，最终用户确认常亮已关、显示／触摸／KEY1正常。

本次主机模拟和184项旧通过证明协议／完整性／失败停止控制，不证明真实芯片发送、CH340／USB、Windows驱动和主机调度下的稳定接收；本次无写入即体现拒绝坏流的守卫行为。4KiB的一次成功、12KiB完整及历史64KiB成功均不能排除间歇性缺字，旧少18B及本次26B保持无效。下一步先用现有证据限定接收路径和同次原生状态采集方案，停止直接重复完整B安装实验；新的设备补证需新具体窗口，活动只回STATUS。

<a id="boot-receive-rate-20261111"></a>
## 2026-11-11 缺字归因与固定64KiB接收速率对照软件

从[PR222](https://github.com/e-n-ye/wristflow/pull/222)`ff720e6`接续。本轮交付有限诊断能力及已有原流归因，尚不把降速、日志或模拟包称为根因修复；[证据](evidence/2026-11-11/ota-boot-receive-rate-software.json)绑定源码、编译、测试和原件。全部既有设备窗口已关闭，本轮没有打开、复位或读取设备。

### 已证事实与候选解释

既有失败包括16MiB少152B、FTAB4KiB少18B和boot64KiB少26B；应用文本也缺过数字，不能只归于二进制CRC解析。最近boot原流与原备份删除两段后精确一致；接收载荷中的两个缺口起点19648／29920均为32倍数。应用token缺口相对本次响应1376B也是32倍数。这提示分块传输边界相关，但没有USB抓包，不能把32B直接认作某层FIFO、包长或丢失位置。

原流事件时间记录的是主机read完成时刻；最近boot负载期间相邻RX最大间隔约1.4ms，没有“长时间主机停顿”的直接证据，也不能据此排除主机调度或底层缓存。锁定原库累积实际短读，Windows串口依赖返回ReadFile实际长度，失败载荷期间没有clear。日志已有64KiB／256KiB缓冲与sticky fault；未发现主机代码明确吞掉这些字节的证据，仍不等于整条主机路径被排除。

WCH CH340数据手册§5.4第7页建议：单向1Mbps及以上、双向500Kbps及以上使用CH343并启用自动硬件流控。来源为[厂商手册镜像](https://docs.sparkfun.com/SparkFun_RTK_Facet_mosaic/assets/component_documentation/CH340DS1.PDF)，本机218695B原件SHA见证据。本板已知CH340、当前1M且无流控，使高速接收余量成为优先候选。旧官方CLI在500K读满两份16MiB，但工具路径也不同，不构成只改变速率的因果对照；没有依据立即替换硬件或断言CH340损坏。

### 同路径对照与停止条件

现有只读observer增加互斥参数`--boot-receive-baud 1000000|500000`，对应固定`boot64k-1m`／`boot64k-500k`；与FTAB／geometry计划互斥，不进入B写入／启动profile。沿用同一原sftool-lib、stub、端点、Console／Journal／PortLease／Job。每窗均以1M进入／下载原stub，strict ready及零alias准入。500K计划只在载荷前调用原官方`set_speed(500000)`：`burn_speed 500000 10`→等待50ms→同一主机口切速→clear→取得新`msh >`。禁止直接以500K下载stub、跨进程继承速率或读失败后切速救场。

只读固定`0x12010000/65536B`，同一所选速率下最多三份计划样本。每份读取前后采同口duplicate handle的ClearCommError／COMSTAT，即使原库报错也保留后状态及原流范围；查询确认清除错误标志，不purge数据。原库长度／CRC、原备份逐字节比较及Python独立原流复核全部通过才记样本有效。任一失败立即停止后续样本，不重试、不补零、不放宽CRC、不切速、不追加失步协议。

总窗≤300秒、stub≤60秒、人工关口各≤60秒。正常仅单发burn_reset并要求OK；异常仅按当次具体授权最多一次退出RTS，另核原应用及保存记录。没有Flash擦写、boot／B安装或校时；原应用后态仍以新1M会话读取。这个诊断范围和fallback许可不延伸到会改变boot的B执行包。

若1M复现缺字、500K三份有效，可支持速率相关和采用保守接收速率的后续修正，但不定位到芯片内部；任一同次Windows错误位可进一步收窄到驱动报告的问题。若两档都通过，间歇性问题仍未复现；两档都失败则降速不足；错误位为零也不能排除USB／设备端或未上报错误。按这些结果结束本次对照，不自动重复B实验或无界增加样本。

### 软件验证

最终002包Rust三binary9／8／9项及Release成功，全量OTA Python190/190、422.035秒通过；新增进程级用例覆盖两档正常／分片、原缺26B、CRC／原字节变化、前后错误位及状态不可用、切速失败、物理准入、取消和阻塞驱动资源回收。浏览器实际模拟500K正常5/5；1M缺26B明确拒收，返回、记录、资源及末态保持4/5。浏览器对应001；随后仅将FTAB Rust文件换行统一为Git检出格式，避免主线切换后的源码绑定失配，重建002并完整重验。首轮全量因主代理中途修改提示而被源码守卫拒绝的后态失败、后续001的190项成功均保留。92文件ZIP逐成员读回一致，完整回归和失败记录见本节证据；源码检查、主机构建和设备稳定接收分别判断，真实速率对照仍待本聊天新授权。

<a id="boot-receive-exit-boundary-20261111"></a>
## 2026-11-11 接收对照首窗的调试退出回包错配

从[PR223](https://github.com/e-n-ye/wristflow/pull/223)`63a6982`接续，用户在原聊天授权1M／500K两个独立只读窗及各一次有界返回，并确认原板原固件、固定USB／BAT、人在旁与临时常亮。1M窗ready成功后、首次alias读取处报`invalid input: invalid response`；尚无boot读取、切速或Flash写擦。按本次授权完成一次退出RTS并关闭串口／租约；原返回页60秒到期保留，用户另在聊天确认返回后补齐尚未执行的单次只读后态：boot34→35、已存记录未倒退、失败0，RTC不连续、未校时。

原RX末28B完整为D0 Exit `7e7902001000d006`、D1 Enter `7e7902001000d106`及D2零值 `7e7906001000d20000000006`；TX最后依次Exit、Enter、读`0x5004206c`。锁定原库`debug_command_impl`发送Exit后直接返回，不收D0；下一Enter可先取到D0而调用方未检查类型，随后MEMRead取得D1被拒绝。这能解释本次载荷前停止，**不能解释旧18／26／152B载荷缺字**。原模拟器只在Exit产生shell提示符，没有D0，故未覆盖真实迟到回包；此前模拟通过不适用于这个边界。

本轮修正限定于只读boot接收诊断：在ready快照Exit后、alias Exit后，各经原SerialIo精确接收一个8B固定D0，1秒无活动期限并受原全局取消／期限保护；只接受上述完整帧，不clear、不跳过未知字节、不发额外协议。缺失、损坏或其他帧即停止，原地址／次数／写擦禁止及fallback上限保持。receive-diagnostic模拟器改为产生真实D0；两档正常／分片进程回归核两处完整消费，Rust逐字节变更、截断及额外数据反例验证严格边界。原库／SDK锁及B执行路径没有更换或放宽。

500K第一次准备读取仅发一条快照请求，RX0B超时，worker正常退出、资源关闭；未进入ROM或消耗第二窗入口。用户重新确认临时常亮后，保留旧失败原件，先完成上述软件修正与模拟，再沿用尚未使用的500K入口授权。实际结果以本轮精简证据及STATUS为准，不从原1M载荷未开始的窗口推断速率相关性。

修正后的500K准备002取得16865B，但`[record-data] offset=256`的hex仅58／64字符；原件拒收，无入口。限定补取一次的准备003取得17174B，样本52的hex仅50／64字符，同样拒收、无入口。两次worker退出1但无强杀、资源关闭；没有500K切速、boot样本或新的复位，不能把这些1M应用文本失败当成500K读取失败。最终结束本轮，不再补取或增加设备窗；用户确认常亮关闭、显示／触摸／KEY1正常。原授权收尾关闭，500K入口实际未用，不自动延续为下一实验许可。

最终exit001三binary Rust9／8／10项、Release、定向Python6项及全量OTA190/190（420.894秒）通过；源码、原流、后态重解码及149文件ZIP逐成员读回见[本轮证据](evidence/2026-11-11/ota-boot-receive-rate-device.json)。原返回确认超时、0B准备及两份损坏样本均保留，没有改写为成功；修正版ROM路径没有硬件结果，目标固件未构建或更换。1秒是接收无活动判定，单次驱动阻塞和全局进程预算仍沿用既有限制，不作为硬实时1秒承诺。

<a id="usb-boot-readback-20261118"></a>
## 2026-11-18 原板载 USB 三次读回原 boot

对 11/11 两份 1M 应用原流，使用实际 pySerial Windows 读取代码和模拟 Win32 调用，以两组分片重放。两份的 11 个响应区间均完整复现，解码仍拒收 002 短 6 字符的摘要和 003 短 14 字符的样本；完整对照通过。此前 D0 修正版主机模拟在 500K 的三次分片读回通过，注入短 26 字节时首样停止。缺字归因仍待独立观测。

这次复用 11/11 已构建的只读 observer，在原板、原 CycleLog、固定 BAT／USB 上运行。首准备目录因旧端口缺席止于绑定。换回原口后，应用前态完整解码才进入 ROM。在 1M 下先后精确收到 ready 和 alias 的 D0（各 8 字节），映射三字均为零；经原库切至 500K。地址 `0x12010000` 的三份原流各含 65,536 字节，逐份重算协议 CRC 均为 `db7cf2d9`，文件与 11/08 双备份的 boot 切片逐字节相同。每次读取前后 Windows 查询的错误位均为零。该结果验证了本次固定读回，1M 与 500K 对缺字的因果比较仍无结论。

正常启动命令成功，原应用返回，保存代 209→210，已存时长 1,529,990,734→1,529,991,823 ms，保存失败 0。RTC 回到 2000 年；383.744 秒未持久尾段保全于电脑。末态页面超时保留，用户在聊天确认临时常亮已关及显示、触摸、KEY1 正常。此次仅准许只读诊断。B 探针、重新进入 ROM 后的顺序恢复及无线升级仍待实机。[版本、原流区间、两次准备结果及归档](evidence/2026-11-18/ota-usb-boot-readback.json)

<a id="b-usb-execution-20261118"></a>
## 2026-11-18 固定 B 探针实启、二次 ROM 入口与顺序恢复

主机工具 `3db1878` 复用已上板的完整 D0 接收及原库速率握手。两次入口都在 1M 下核 ready 和零 alias，再以 500K 读写固定区域。安装验证完成后在 stub 内切回 1M 并取得新提示符，才发送启动命令；从启动应答至三阶段采集结束保留同口原流。初次切速失败停在写入前；候选启动前切速失败或二次入口协议异常时，工具保留尚待恢复的原区域状态并停发。显式恢复也使用同一套入口与读回。主机模拟另外覆盖这四个故障点。

用户在新窗口授权两次计划入口和四次固定写入。真实 TX 逐段拼接与两份安装镜像、两份同窗原件匹配。九次读取从原始 RX 的定长边界重算协议 CRC，逐份与对应文件及预期字节比较。FTAB 完整 12 KiB 通过；B 首 4 KiB 安装后后方 60 KiB 相同，随后安装兼容 boot 58,496 字节且末 7,040 字节相同。收到三帧固定 tag 和 CRC，第三帧执行 PC `0x12020404`，VTOR `0x12020000`。重入 ROM 后 alias 三字均为零，boot 和 B 仍与安装读回一致。原 boot 先恢复并读回完整 64 KiB，随后恢复原 B 首 4 KiB 并核完整 64 KiB；两块均与窗前逐字节相同。

主机执行／恢复子进程 30.949 秒，原应用返回。保存代 210→211，保存总时长 1,529,991,823→1,529,992,914 ms，失败 0。110.544 秒未落盘尾段保全于电脑；RTC 无效且未校时。操作者实看确认关闭临时常亮及显示、触摸、KEY1 正常。这次验证了运行固定 B 后能通过原板载 USB 有线恢复；损坏 boot、任意断电点、签名 Product 试启动、自动回滚和手机传输仍有各自的验收窗口。[原流范围、已写字节、三帧与原始归档](evidence/2026-11-18/ota-b-usb-execution.json)

<a id="signed-release-20261118"></a>
## 2026-11-18 签名发布包与 loader 只读验签

项目公钥在首次有线部署时随 loader 安装。发布者在当前 Windows 用户的 Microsoft Software Key Storage Provider 中以 RSA-2048／PKCS#1 v1.5／SHA-256 签发，编译公钥 SPKI 指纹为 `919b16d940e5ac7c505b963f6ff7c37a45f05dda441cb843ba196787d8b250eb`。主机按完整构建清单重新核实普通 Product 的 main、分区与 SDK 锁，签入的板型、版本和镜像身份见下表。丢失私钥时需恢复该密钥或通过有线流程换公钥。

| 位置 | 格式与放行依据 |
|---|---|
| 手机文件 | 原版 `imgtoolv37 gen_dfu --img_para hcpu 0 0 --offline_img=2` 生成 `offline_install.bin`。只取 v1、单 HCPU、无压缩的 18 字节 FCES 外头。发布工具逐字节检查外头、实际长度、CRC32/MPEG-2 和内层载荷 |
| 内层清单 | 前 80 字节依次为 `WFR1`、LE32 格式 1、24 字节零填充板型、LE32 镜像种类 1、固定链接地址、精确长度、非零版本、32 字节镜像 SHA-256。其后为清单签名 256 字节和原始 main.bin。包中不能选择物理写地址 |
| 目标槽 | 原始向量位于槽首，固定槽尾 336 字节保存清单与签名，两者间禁止重叠。独立 loader 复用受守卫的物理读取，核清单字段及签名后按声明长度重算镜像 SHA-256，全部匹配才返回 A/B 模型需要的身份。空槽、短读或验证失败均不给出身份 |
| 实现边界 | 板上哈希使用 SF32LB52 原生 SHA 接口，RSA 使用锁定 SDK 的 mbedTLS。主机测试链接相同 RSA/解析源码和物理读取入口，用软件 SHA 代替片上引擎。只读 loader 启动探测已有接入，BLE 服务、持久写入、初装和启动决策另验 |

首个软件样本来自 11/08 的 3,028,888 字节普通 Product，发布号 2026111801；Android 文件 3,029,242 字节。主机正例完整通过，336 处逐字节变更、错误容量、空槽及末尾正文单字节损坏均拒收。板上 loader 编译为 155,432 字节。用户已在 Android 打开 SIFLI BLE；尚无手机传输和设备验签结果。现版官方客户端公开示例调用单文件 NOR Offline，此类文件只交给 WristFlow 升级接收端解析，旧例程的默认整包暂存及原位覆盖流程不用于 A/B。[本轮证据](evidence/2026-11-18/ota-signed-release.json) · [Android 示例入口](https://github.com/OpenSiFli/SiFli_OTA_APP/blob/3e3a89533502e25550b18bcf9756c7836fed1538/app/src/main/java/com/sifli/sifliapp/modules/debug/pushsdkfile/PushSDKFileV2Activity.java#L132-L167)

<a id="android-receiver-20261118"></a>
## 2026-11-18 Android 单文件接收、非活动槽写入与试启动提交

单独构建的 receiver 使用原生 SiFli GATT Serial 类别 1，按 NOR Offline 消息 38/40/42 处理 START/DATA/END；回执 39/41/43。每包 2,048 字节，末包精确取余，检查消息长度、连续包号、包数、逐包 CRC-32/MPEG-2 及外头的完整载荷 CRC。首包需含完整签名清单。本适配在 START 协商逐包确认（间隔 1），每次重连从首包重传。断开、取消或接收超时使未完成进度失效。新会话由独立 worker 拥有，蓝牙回调仅复制有界消息。

整份文件暂存在板载 PSRAM。END 完成外层及正文的完整性和签名验证后，先回答手机“文件收到”，再在本地安装；此后手机正常断开不影响完整文件的安装。全量验证前不会擦候选槽。确认初始 STABLE 和已签稳定槽后仅擦写另一槽，先使旧候选尾签名无效，最后写入新尾签名，按物理读回重新验签并核正文后才提交 READY。每 64 KiB 随写、写前和提交前读取现有 Product ADC，用本版保守入口 3,600 < mV ≤ 4,350；这是写入策略，尚无本版真机电压验收。RTC、FS 及用户设置均不参与写入。loader 以易失 NVDS 后端运行，正常 Product 的配对库不作为升级会话存储。用户选定保留原 CycleLog A 正文，初装及实际回滚待验。

主机使用实际 Android 文件逐包回放，验证中途断开、索引／单包 CRC 错、传输 CRC 均正确但正文已变，以及正确文件在回执后仅安装一次。目标链接验证 radio、物理写入、双记录提交、336 字节槽尾签名及 PSRAM 区域对应源码与配置。默认只读 loader 另行重建。手机已安装 SIFLI BLE，硬件仍在原 CycleLog。[构建、失败记录与回放证据](evidence/2026-11-18/ota-android-receiver.json)

<a id="trial-boot-20261118"></a>
## 2026-11-18 RAM boot 的试启动与恢复选择

显式构建参数 `-ReceiverResult` 绑定已验证的 Android 接收器构建记录。boot 按绑定长度重算物理接收器的 SHA-256，检查向量后才交出执行。应用路径在零映射下核对槽的签名、完整正文和物理向量。稳定槽身份失配或元数据不可用时进入绑定的接收器。默认诊断及固定 B 探针继续使用各自独立的入口。

boot 在 RAM 内向另一份 8 KiB 元数据区提交并读回 TRIED，核实 WDT1 已启动且整机复位和 PMU 唤醒位生效，再映射候选。下次启动消费 RTC 的 OTA 专用备份字，将健康回执与本代、本槽和重新验证的候选匹配后才提交 STABLE。缺回执、回执过期、槽身份或向量失配时选回已验证的稳定槽。两份 Product 构建的 HCPU 均关闭 RT-Thread WDT 驱动。实机在常亮及深睡下的看门狗时间、RTC 备份字跨复位保持、真实元数据提交及回滚仍待测。[编译与主机回放](evidence/2026-11-18/ota-trial-boot.json)

首次回滚对象是 11/03 CycleLog。归档 ELF 的最后一个加载段止于 `0x1230A090`，原版正文为 3,055,760 字节。两份原机备份显示，A 末尾计划登记签名的 336 字节中有 330 字节非空，B 的 4 MiB 中有 3,801,333 字节非空。原分区表将两处划入旧 main 的 8 MiB 程序区，无法由此确定旧字节来源。用户选择有线首装保留整个 A 槽，将该原版的签名另存于升级器预留区，B 使用前另存整槽。以下一轮独立登记适配和同窗原字节校验落实此决定。

<a id="original-a-enrollment-20261118"></a>
## 2026-11-18 在升级器中登记原版 CycleLog

`ota_release.py --enroll-original-a` 同时核对 11/03 构建归档、已验证的写入记录、两份原机整片备份及唯一正文摘要。专用发布密钥签发角色 2 的独立清单，版本为 `2026110301`。接收器自身的只读区携带该记录。引导程序的构建检查从已绑定的接收器中定位唯一副本，并与 ELF 符号地址交叉核验。初装无需写入 A 槽。

校验 A 时优先读取正常槽尾签名。遇到原 A 的旧内容时，从上述只读区取出独立清单，核角色、板型、链接地址、原版身份和签名，再从 A 首按声明长度重算完整 SHA-256。手机入口与 B 槽只接受普通发布角色。主机用归档的完整 A 成功回放，正文单字节变化、签名变化、错误槽与普通包冒充独立登记均被拒绝；此前的普通 Android 文件仍通过回放。目标 boot 选用锁定 mbedTLS 的小体积 SHA-256 实现，镜像正文使用片上 HASH。[构建与原始输入摘要](evidence/2026-11-18/ota-original-a-enrollment.json)

<a id="product-health-20261118"></a>
## 2026-11-18 Product 健康回执和主动进入升级环境

普通 Product 比对 MPI2 映射、双份元数据、逻辑槽尾清单和 RTC 备份字。试启动还要求 WDT1 处于运行态。设备完成 LCD、触摸和 KEY1 初始化，提交首帧并确认 LCD 空闲，BLE 达到已广播、已连接或长续航暂停的预期状态后，软件才尝试健康交接。RTC 日期可独立失效。触摸和 KEY1 的实际响应仍须现场验收。

交接前收集 UI 中已接受的设置，冻结新的设置和布局请求；已有任务必须完成验证。运行记录持有一次新世代检查点，正在写的旧代无法满足请求。IMU 原有工作线程确认原生计步运行、完成需要的保存后暂停。闹钟持有已发布版本，待发布的提交标记会阻止重启。BLE 停止广播或连接，充电工作线程核实禁止位，数据库和物理 Flash 互斥锁排除未完成写入。超时或故障会退出交接；若已经暂停本轮自动充电，沿用原充电器单次插入周期的停止策略。

确认后的新版在“关于”显示签发编号，在“系统操作 → 固件升级”确认后进入接收器。原 A 沿用 11/03 CycleLog，首次进入由有线流程安排。新版普通 Product 保留常规运行摘要，该构建未启用独立的 CycleLog 实验采样。现场验收前必须保全原数据。手机验收 ZIP 中 01 至 04 是板型、地址、签名与正文破坏样本，05 是无健康回执的旧普通 Product，06 是正式候选。[版本、签名包及测试](evidence/2026-11-18/ota-product-health.json)

<a id="first-install-20261118"></a>
## 2026-11-18 原黄山派的有线首装和独立恢复

Android 手机已解压六个文件。01 至 04 和 06 的电脑原件各为 3,033,926 字节，05 为 3,029,242 字节，文件管理器均显示 3.03 MB。首次有线安装期间手机保持断开，以观察接收器在空闲时自动返回原 A。

首装包从两份原机整片备份、封存 boot 和已登记的接收器生成。设备侧相同的 C 验签、状态初始化和编码逻辑生成的原 A 首条记录，与工具生成的整个 4 KiB 扇区逐字节相同。三个写入范围和顺序如下。

| 用途 | 物理起点 | 字节数 |
|---|---|---:|
| 含原 A 签名的接收器 | `0x12820000` | 360,448 |
| 初始稳定 A 记录 | `0x12DA0000` | 4,096 |
| 启动程序 | `0x12010000` | 61,440 |

操作台持有原 COM5 的连续租约。首装先保全运行快照、核对近期有效 ADC 样本及停充回执，再用板载 CH340 和锁定的官方 RAM stub 读完整 NOR，核实原字节并单独保存整个 B。每个写入意图先落盘，写入应答和同区间独立读回通过才开始下一块。复位前用第二份整片读回核对预期的 16 MiB。独立恢复从同一块板的首装前态取启动区原字节，以救援当时的用户配置和记录为保留基准。B 槽变化需单独授权才可恢复已知安装范围。

离线演练覆盖首装、首装后再次请求进入接收器、boot 部分写入、设置和记录在首装后变化、普通恢复遇到已变 B 拒绝写入，以及保留 B 两写区之间的旧数据。主机操作台也分别跑通首装和救援。原始运行记录回放所用的 PM 时刻和停充回执为模拟值。[产物及验证记录](evidence/2026-11-18/ota-first-install.json)

首装真机窗口在原板上测得 4,161 mV，停充后 REG01 为 `ac`。最初的主机工具在 500 kbps 下一次请求整片。两端标记之间的主机 RX 流仅有 16,775,972 字节，比声明长度少 1,244 字节，即使板端输出了 CRC 和 OK 也无法作为整片备份。最后发出的命令是 `burn_read`，Flash 擦写命令数为零。缺失发生的层级尚未确定。随后在独立授权下向当前 RAM 程序发送一次 `burn_reset`，收到 OK，用户实看原表盘返回。首次人工确认抵达时原操作台已超时，续用只读后态步骤取得快照，未再次复位。原应用保存代递增、已存时长与场景计数均未回退，用户确认关闭常亮及显示、触摸、KEY1 正常。手机没有发送文件。

改进后的工具将整片读取分为 256 份，每块独立记录命令、长度、CRC 和原始文件。某块读取失败后，只有实际收到该次传输的 CRC、OK 和完整 shell 提示符且串口无待收字节，才可在原地址重读一次，每次整片最多补读四块。各块均通过后才生成完整映像。

在原机上实测每块约 2.52 秒。Flash 只读窗口先完成 221 块，主机原定的 560 秒到期。操作者单独授权后重开同一 COM5，沿用当前 RAM 程序，接续最后 35 块。两段原流独立核对了块地址、长度、CRC 和归档字节。完整 16 MiB 的 SHA-256 为 `c394f46d…`，A、B 全槽与旧备份分别相同，单独的 B 已保存。用此次新鲜 A 重跑目标同源验签和初始记录比对通过。原程序启动计数 38→39、保存代 215→216，911.992 秒未落盘尾段留在电脑。RTC 为 2000 年。用户实看确认关闭常亮，显示、触摸和 KEY1 正常。依据实测速率，后续只读和首装／救援的媒体阶段分别预留 800 秒和 1,750 秒。

<a id="first-install-device-20261118"></a>
## 2026-11-18 有线首装写入通过，首次启动黑屏

原程序快照读到 4,166 mV、停充 REG01=`ac`，773.807 秒未落盘记录留在电脑。临时常亮在快照时剩 1,103.592 秒。复位后整片读写由官方 RAM 程序执行，常亮倒计时只涉及复位前和原程序返回后的应用读数。

首装工具从原 COM5 先保全新鲜整片 `b728af0d…` 和独立 B，再完成 8 块、425,984 字节的固定写入。原始 UART 核对每块地址、载荷、RX_WAIT、OK 及读回，520 次读取均无重试。写后整片 `9572efe0…` 与预期逐字节相同，A、B、设置及记录区保留。OTA 专用备份寄存器由 0 写入 `0x57464f54` 并读回，正常复位有 OK。155 秒内仅收到 `SFBL`，无广播或空闲返回标记，现场短按 KEY1 仍黑屏。另行授权的普通复位也只收到 `SFBL`，操作者再次确认黑屏并要求有线恢复。救援前的整片与首装后完全相同。[原流、同窗备份和握手](evidence/2026-11-18/ota-first-install-device.json)

此结果没有定位停机指令。冻结 BIN 的向量和全部加载段在原 FTAB 搬运范围内，普通 boot 的错误码只留在 RAM。为区分 C 入口、Flash 初始化、RTC 请求、接收器哈希、选槽、映射和交接，另编译了显式开启的串口追踪版本。它复用固定 B 探针上已验证的 PA19 和帧 CRC，用不同标签关联接收器摘要；最后一条 `T` 只表示目标向量已经核对。追踪输出失败后继续原启动路径。该版本仍待真机定位，本次首装和恢复均未部署它。

黑屏现场通过原 COM5 重新进入官方 RAM 程序。独立救援以该窗新读整片为保留基准，从首装前备份恢复原 boot、接收器区和启动记录区，共 438,272 字节。8 块均逐块读回，完整 16 MiB 与首装前逐字节相同。正常复位后，原程序报告布局代 56、存储就绪及原设置已恢复。操作者确认原表盘返回，boot 计数 39→40、保存代 216→217，已存累计时长由 1,543,739,355 增至 1,543,740,444 ms，各场景均未回退。RTC 读到 2000 年。关闭临时常亮后，用户实看显示、触摸和 KEY1 正常。

<a id="ordinary-a-trace-20261118"></a>
## 2026-11-18 普通 A 的首个可见拒绝区间

原版恢复时两个启动记录和接收器内的独立签名已清除。为测普通 A，按用户确定的三个范围临时写入 4 KiB 原 A 签名扇区、4 KiB 稳定 A 记录、60 KiB 追踪 boot，每次写后独立读回。未置 OTA 请求。恢复时先还原 boot，再还原签名和记录，读取原 boot 完整 64 KiB、签名扇区 4 KiB 和启动记录区 16 KiB，比对同窗原件及允许写区以外的尾部。两段串口原流分别核出三写八读。[收发与版本证据](evidence/2026-11-18/ota-ordinary-a-trace.json)

| 真机观察 | 对普通启动的含义 |
|---|---|
| `P E F N J(0)` | 到达 C 数据初始化前的钩子、C 入口和启动选择。Flash 初始化及映射归零已通过，普通启动请求字为零。 |
| `S(0) V(0xffffffff)` | 已读到有效启动记录并检查原 A，结果为恢复模式。两帧末字节的主机收包时间相隔约 1.106 秒。现有标记覆盖了镜像验证、准备向量和与稳定身份比对这几步，无法从时间差判断其中哪步拒绝。 |
| `R D(256) B(256) !H` | 进入接收器回退路径，读取并处理完指定范围后发现摘要不匹配。本窗只放入一个签名扇区，因此符合预期。这个错误码来自接收器的摘要比较。 |

将本窗读回的扇区和向量覆盖到先前的整片备份，同源主机 C 验证器通过原签名、3,055,760 字节正文、稳定 A 身份和向量计划，SP 为 `0x20002000`，Reset 为 `0x1202baa1`。主机使用文件读取和软件 SHA；目标使用启动期 NOR 读和片上 HASH。本次窗口未重读整段 A，也未执行 A 跳转。完整接收器在前一次首装时的黑屏仍无单独定位。

设备操作 82.8 秒，含 30 秒诊断监听和 12 秒恢复监听。原版恢复后串口报告原表盘设置和存储就绪。操作台等待人工确认到期，原始报告保留 `restored=true`、`ordinary_a_verified=false`、`window_complete=false`。操作者在同一聊天中独立确认原表盘、触摸、KEY1 正常并已关闭常亮，本轮收尾。

<a id="a-hash-diagnosis-20261118"></a>
## 2026-11-18 原 A 正文的片上 HASH 分块续算

沿用同一板、原 A 登记、稳定记录和三个临时写区。追踪版本在每次片上 HASH 读取 SRAM 缓冲区前，用锁定 SDK 的 mbedTLS CPU 实现更新一份独立摘要。认证决策仍只使用生产路径的结果。发布版 boot 重建与既有二进制逐字节相同。主机 C 回放用正确原件和三个反例实测了清单结果偏差、正文结果偏差和正文偏移 256 处读短后的拒绝行为。

原 COM5 收到 49 个构建标签与 CRC 均正确的帧。引导程序依次读了槽尾和独立登记；公钥解析和 RSA 验签返回值均为 0。80 字节清单的两份摘要都与电脑相同。3,055,760 字节原 A 正文的 CPU 摘要与签名清单逐字节相同，片上分块结果不同。程序明确发出正文摘要不匹配 `x(6)`，随后选入恢复。该窗接收器区按计划只装一个签名扇区，后续的 `!H` 属于另一次比较。此次拒绝发生于启动向量检查之前。[实际摘要、二进制和原始串口](evidence/2026-11-18/ota-a-hash-diagnosis.json)

所用包将已处理字节数交给每次 `HAL_HASH_init`。锁定 SDK 的通用镜像验签实现 `middleware/boot/secboot.c` 在中间块恢复 IV 时传 0，仅在末块装入累计字节数。冻结 ELF 还表明该目标的 HAL 用字节版 `memcpy` 回装 32 位 IV 寄存器。现有帧不能区分两者的影响。后续适配验证应比较已知输入的一次计算和续算，并读回装载的状态、核对已签原 A。片上 HASH 保留为待修路径。

原字节已按 boot、签名、启动记录的顺序恢复并核对，原版随后报告存储就绪。设备部分共 83.1 秒，现场确认及操作台收尾完成。手机保持断开。

<a id="hash-resume-20261118"></a>
## 2026-11-18 修正 HASH 状态写入，签名原 A 实启

SF32LB52 原板、锁定 SDK v2.5.1、RAM boot。取原 A 开头 656 字节，一次计算得到已知 SHA-256。分块输入固定为 256、256、144 字节。首块计算后，各组中间状态均与电脑的 SHA-256 压缩状态一致。SDK HAL 回装状态时调用的 `memcpy` 在本目标内链接为逐字节读写；第二块前读回八个 IV 寄存器，八个都不符。两种累计长度时机得到相同的错误摘要。对齐写入八个 32 位状态字后，两种时机的短输入都正确。保留片上连续状态也通过短输入，对每个状态字手工换端序则失败。[条件、状态字和摘要](evidence/2026-11-18/ota-hash-resume.json)

采用原字序的 32 位写入、末块装入已处理字节数，先得到完整原 A 的预期摘要，再走普通验证路径。独立登记的 RSA 返回 0，正文的片上 SHA、CPU SHA 和签名清单逐字节相同。启动目标 A、SP `0x20002000`、Reset `0x1202baa1`，跳转后收到 Product 存储就绪日志。两次现场实看分别发生于诊断启动原 A 后，以及恢复同窗原字节并再次启动后。共 194.0 秒，包含两次人工确认。手机保持断开。

boot、接收器校验 Android 包和安装后回读共用修正的 HASH 适配。正式接收器 359,788 字节，登记记录移至 `0x1286c44c`，仍保存原版的同一份签名。普通 boot 57,308 字节，原 FTAB 余 1,188 字节。主机首装只接纳成对的修正镜像，旧镜像可用于对应的历史恢复。正式接收器的无线启动和推送仍待真机验证。

<a id="receiver-first-install-20261119"></a>
## 2026-11-19 正式首装与接收器广播

使用 11/18 修正的普通 boot 与完整 Android 接收器，在原 COM5 和电池供电下执行有线首装。复位前从原 CycleLog 保存了 108.035 秒未落盘的记录，实测电压为 4,168 mV，停充回读通过。电脑留存本窗完整 16 MiB 和单独 4 MiB 原 B。依次写入接收器、首份启动记录和 boot，共 8 块，每次均读回。将三处预期内容覆盖到窗前备份，再与复位前实读的全部 256 块逐字节比较，完全相同。原 A、B、设置及记录区均在写入范围外。[本机版本、写入范围与摘要](evidence/2026-11-19/ota-receiver-first-install.json)

置一次性 OTA 启动字并复位后，板端报告 `advertising=0 name=WristFlow OTA`。Windows 主动扫描从同一蓝牙地址收到载有思澈 128 位服务 UUID 的广播和载有完整名称的扫描响应。手机保持断开。

两次端点名称的切换同时得到空中和串口证据。首末两份接收器名称间隔 120.293 秒，最后一份之后 5.693 秒收到原 Product 名称 `Bangle.js WristFlow`。板端依次报告空闲返回、重新启动、原表盘布局及存储恢复。原 CycleLog 的已存总时长从 1,595,278,067 增至 1,595,279,157 ms，各场景均未回退，保存失败数为 0。RTC 前后均为 2000 年。操作者两次实看，最终确认临时常亮已关，显示、触摸和 KEY1 正常。本窗含现场确认共 25 分 23 秒，串口已关闭，正式 boot 和接收器留在表上。Android 包传输和试启动需要另做真机验收。

<a id="android-board-check-20261119"></a>
## 2026-11-19 Android 错板包验收

11/03 原 A 没有 OTA 菜单。首装工具已有固定的 `enter-receiver` 动作，核对原 A、已装 boot、接收器和稳定 A 启动记录后请求一次接收器。使用正式首装的整片读回演练，原生程序报告稳定 A 通过、有线 Flash 写入数为 0。协作页沿用原表前态、停充、连续串口租约、原表盘返回和后态核对。手机阶段由接收器的实际广播回调触发。该阶段的空口发送由操作者在 SIFLI BLE 进行。

手机 ZIP 中 `01-bad-board.bin` 与正式包 `06` 的长度和正文相同。两者只有板号首字节和四个外层 CRC 字节有差异，各自的文件 CRC 均正确。取原件在主机用接收器同源代码处理，START 成功，第一份 DATA 得到错误码 1、重试位 0、已收块数 0，安装回调未执行。已装固件的串口仅打印请求号、结果、已收块数和送入发送队列的长度。现场需同时核对所选文件、START、DATA 和原表盘返回；串口通用错误码单独无法区分错板与首包 CRC 错。

实机用原板 COM5，快照保全 1,041.188 秒未落盘记录。首装后再次读回 16 MiB，256 个块均完成，原始收发复核无补读、无有线 Flash 写入。与首装复位前不同的两页在 NOR 偏移 `0xda8000` 和 `0xda9000`，原 A、B、接收器、boot 和启动记录均相同。一次性请求后，串口记录两次广播成功、空闲返回、重新引导及原 Product 存储就绪。没有 START 或 DATA 的应答，也没有安装日志。原生工具退出 0，协作页的现场返回确认到时，控制器退出 1。这一窗只能证明有线入口和自动返回，不能据此判断手机是否选过文件或为何没有传包。[版本、原流与校验](evidence/2026-11-19/ota-android-board-window.json)

操作者随后确认选了 01。手机截图记录 14:19:02 取得文件 URI 并调用 `connectGatt`，14:19:09 报 `fail to find target uuid` 和退出码 102。电脑本地协作页 14:13:48 观测到接收器广播，14:15:54 已确认原 Product 存储就绪。按两台设备显示的时间，手机开始 DFU 连接时已晚约 3 分 08 秒。此次没有接收器活动期间的 GATT 服务枚举，无法从 102 单独判断哪项服务或特征缺失。将来使用本地协作页的准备和广播两项实时提示，保留同窗时间用于区分。

操作台到时后，依据现场确认单独执行只读后态，未再次复位。原 CycleLog 启动计数 45→46、保存代 225→226，已存时长及各场景未回退，RTC 仍为 2000 年。用户确认临时常亮已关，显示、触摸及 KEY1 正常。

冻结接收器含 SDK Serial 主服务 `00000000-0000-0000-6473-5f696c666973`，数据特征为 `00000000-0000-0200-6473-5f696c666973`，带通知描述符 0x2902。接收器调用 SDK 的 `ble_serial_tran_init()` 后配置广播。该接口返回 void，广播成功回调本身不能证明 Android 在连接后能发现这些属性。截图未指明手机查找失败的是哪一项。

<a id="gatt-discovery-20261119"></a>
## 2026-11-19 有效窗口内再次出现 102，Windows 实测接收器属性

本地协作页在 14:39:30 提示手机准备，14:40:32.526 收到广播回调。操作者选定同一份 01，手机截图记录 14:41:04 调用 `connectGatt`，14:41:11 服务发现失败并退出 102。串口原始接收时间表明，空闲复位在首次广播后 120.426 秒，Product 存储就绪在 123.805 秒。按两台设备的本地时间，本次发现失败发生在接收器仍活动时。没有 OTA 请求应答或安装标记。原表保存代 226→227，用户确认常亮关闭、显示、触摸和 KEY1 正常。[手机、板端时序与快照](evidence/2026-11-19/ota-discovery-102.json)

另经现场授权，电脑先核既有整片救援备份、独立 B 和已装版本参考，保全新快照并停充。原 COM5 读取 FTAB、boot、A 首 4 KiB、接收器和两份启动记录首扇区，共 11 段、488 KiB；此次入口未重新读取 A 正文或 B 整槽。只有上述读回全部匹配才请求一次接收器。手机保持断开，Windows 从实测接收器地址同时收到本轮名称及服务 UUID，要求系统绕过缓存枚举属性。14:53:29 返回主服务（handle 16）、配置特征（17）、支持读、写、无应答写与通知的数据特征（19），以及其下的 CCCD（21）。三项关键 UUID 与冻结接收器的 SDK 定义一致，主机随即释放会话。原表返回 CycleLog，保存代 227→228，记录无回退。用户确认常亮已关、显示、触摸及 KEY1 正常。

随后使用另一个 USB 口，通过 ADB 只读取 SIFLI BLE（1.7.3，DFU 1.1.38）已经保留的同窗日志和手机时钟。手机连接地址与封存原表地址一致。DFU 客户端连接状态成功，刷新返回 true，服务发现回调状态 0。随后 App 逐项查找 `00000000-0000-0200-6473-5f696c666973`。日志列出了标准特征及原 Product 的 NUS RX／TX 两项，没有列出已在原表接收器上实测的目标特征，最终退出 102。首次文件数据和板型校验均未开始。两客户端的设备角色共用地址，日志足以确认手机取得了原 Product 的服务表；具体缓存层和修复效果仍待验证。取得这段日志未复位手表，也未再次推包。

<a id="receiver-identity-20261119"></a>
## 2026-11-19 升级接收器独立静态地址候选

接收器读取 SF32LB52 的 16 字节芯片 UID，将固定的随机命名空间和 UID 交给已有片上 SHA-256，生成同板可重复的升级地址。静态随机地址最高两位为 11，剩余 46 位排除全零、全一。命名空间是公开的固件兼容参数。SDK 在首次广播前读取 RAM 后端的 `SIF_APP` 地址标签（0x91）。工作线程核对 GAP 回报的地址字节和类型，并检查地址与公开地址不同，成功后才启动 Serial 服务和广播。升级名仍是 `WristFlow OTA`。此配置仅在接收器镜像内运行。[地址格式](https://www.bluetooth.com/wp-content/uploads/Files/Specification/HTML/Core-61/out/en/low-energy-controller/link-layer-specification.html) · [构建及回放](evidence/2026-11-19/ota-receiver-identity.json)

锁定 SDK 的接收器、绑定其摘要的普通 RAM boot 及原只读 probe 均构建成功。新接收器 360,572 字节，按扇区补齐为 364,544 字节，相比首装多覆盖 NOR 偏移 `0x878000` 处一页。原 A 的独立登记记录摘要不变，新址 `0x1286c72c`。主机在新组合的模拟 NOR 上验签并选择原 A，恢复两处后与原始快照逐字节相同。首次广播地址、跨接收器启动的稳定性、Android 服务发现和首包拒绝需要真机核实。

切换工具绑定旧组合的完整参考读回及新组合的两个摘要。它把接收器额外一页也纳入前态，11 段共 503,808 字节通过后才允许写。接收器六块、boot 一块各自立即读回，启动前再核两处完整内容。恢复动作独立核之前窗口的原字节和写入意图，先还原旧 boot，再还原旧接收器及扩展页。主机以含新用户记录的 NOR 演练了正常切换、恢复、部分擦写和受保护区变化。模拟恢复得到整片原 SHA-256。[工具和演练](evidence/2026-11-19/ota-identity-window.json)

<a id="identity-device-20261119"></a>
## 2026-11-19 独立地址真机首启，Android 错板包首包拒绝

原 COM5 和电池供电，保全运行记录、核电压及停充后核实 11 段关键区，再切换到独立地址组合。逐块读回和启动前整对读回均通过，原始串口复核共 7 写、25 读、无补读。新增的接收器末页属于本次已核对和归档的范围。新组合留在表上，当前表盘继续使用 A 槽的原 CycleLog。

接收器首次广播前回报静态随机地址，地址与原 Product 不同。Windows 空口记录中的完整名称和服务 UUID 分别有 20 份，两者的地址与板端回读、手机实际连接地址均相同。安卓找到此前缺失的数据特征。操作者确认只选了一次 01，App 的启动请求注明文件大小 3,033,926 字节。启动应答成功，第一份 DATA 得到错误码 1、重传 0、完成块数 0；表端也记录接受块数为 0，未触发安装。手机显示的退出码 0 出现在错误回执之后。已知板型错误的包在这块表上得到预期拒绝。[时序、手机回执与原始摘要](evidence/2026-11-19/ota-identity-device.json)

首包应答约 120.45 秒后接收器空闲复位，原 Product 报告设置恢复、存储就绪。启动计数 48→49，保存代 229→230，已存时长与各场景无回退，保存失败为 0。窗前 53.551 秒未落盘尾段已保存在电脑，RTC 仍为 2000 年。操作者确认临时常亮已关，显示、触摸及 KEY1 正常。该窗只验收 01；跨启动地址稳定性和其余包的行为留给后续窗口。

<a id="link-address-device-20261119"></a>
## 2026-11-19 接收器拒绝 Android 发来的错链接地址包

已分发的 02 与正常包 06 逐字节比较，仅链接地址低字节和包装 CRC 不同。02 声明 `0x12020001`，黄山派 Product 要求 `0x12020000`。同源主机回放证明首包在计算清单摘要之前就被拒绝。该样本覆盖固定链接地址检查，物理目标槽仍由安装器选择。

同版真机经板载 USB 读取 11 段共 503,808 字节，零有线写入。接收器第二次启动，完整地址与首次相同。手机 16:08:39 收到首包错误 1、重传 0、完成 0，表端也记录接受 0 块。操作者单独确认只选了一次 02。120.457 秒后接收器空闲复位。原 CycleLog 已存时长与各场景无回退，临时常亮已关。[文件对应、串口原流与手机日志](evidence/2026-11-19/ota-link-address-device.json)

## 2026-11-20 正常发布包从安卓安装到非活动槽

原黄山派从 05 自动回滚后的稳定 A 出发。06 首次传输在手机显示 13% 时断开，手表空闲返回 A，物理读回核实候选页与启动记录相同。再次选包后，B 试启动并完成健康交接，第 7 代 STABLE B 已持久化，普通重启后仍为发布版 2026111802。升级前后核对持久化偏好、布局、已发布闹钟和运行记录。该窗口使用固定供电下的数据传输中断；安装写入时的实际掉电保留独立验证边界。[关键区、设置、手机与启动原流](evidence/2026-11-20/ota-06-operator.md)

随后从稳定 B 的菜单进入接收器，在同一条连接上分别验证协议取消和静默超时。取消后及静默 65 秒后的数据请求均收到状态 4、已收 0 块，超时前 45 秒的对照仍获成功应答。工具只发送前两块，手表空闲返回同版 B。[现场边界与原始通知](evidence/2026-11-20/ota-cancel-timeout.md)

<a id="ota-acceptance-close-20261120"></a>
## 2026-11-20 本轮 OTA 验收收尾

按用户确认的范围完成黄山派 A/B OTA 交付。手机通过 SIFLI BLE 推送本地签名包，原表保留已验收的稳定 B 版本 **2026111802**。

| 验收项 | 真机结果与证据 |
| --- | --- |
| B 启动与有线救援 | 固定探针从 B 执行，有线恢复原 boot、B 并独立读回。早期 05 黑屏时亦通过板载 USB 救回原表盘，完整 16 MiB 与该次试验前逐字节一致。[B 启动与读回](evidence/2026-11-18/ota-b-usb-execution.json) · [黑屏现场与救援](evidence/2026-11-19/ota-05-device.json) |
| 01–04 拒收 | 01 错板、02 错链接地址、03 错 RSA 签名均在首个 DATA 被拒，完成块数为 0。04 正文损坏，手机传到 100%，表端在 END 拒绝。四例均未进入安装。[01](evidence/2026-11-19/ota-identity-device.json) · [02](evidence/2026-11-19/ota-link-address-device.json) · [03、04](evidence/2026-11-19/ota-paired-device.json) |
| 05 自动回滚 | 修正 boot 后，候选从 B 试启动，未确认健康时约 63 秒自行回到原 A。两次启动之间没有主机命令或复位，读回第 3 代 TRIED B、第 4 代 STABLE A。[自动回滚与物理读回](evidence/2026-11-19/ota-05-dma-finished.json) |
| 06 断连、重传与持久升级 | 首次在手机显示 13% 时断开，手表回 A，B 相关页和启动记录核回相同。从头重传 1,482 块后安装到非活动 B，正文摘要匹配，试启动后完成健康确认。独立读回第 7 代 STABLE B，普通重启仍进同版 B。[手机、串口、镜像与启动记录](evidence/2026-11-20/ota-06-operator.md) |
| 跨版本数据 | 两版恢复的偏好、布局、4 个已发布闹钟一致，已存总时长及各场景时长无回退，保存失败为 0。未落盘尾段另存电脑，RTC 有效时间未获验证。[设置与运行快照](evidence/2026-11-20/ota-06-operator.md) |
| 主动取消与接收超时 | 电脑在同一 BLE 连接上发送协议取消和定时数据，取消后计数归零；静默 45.031 秒仍接受第二块，再静默 65.000 秒后拒收且计数归零。手表空闲返回稳定 B。[原始通知与串口](evidence/2026-11-20/ota-cancel-timeout.md) |

**暂缓、未做真机验证**　用户决定本轮暂缓实际擦写固件或提交启动记录期间的供电中断；不计入验收通过项。表端 OTA 界面留待后续单独立项，本次仅记录收尾。

<a id="ota-display-budget-20261120"></a>
## 2026-11-20 表端 OTA 界面容量验证

用户确认黑底、中央圆环的两态图稿。等待页显示蓝牙标志及 `WristFlow OTA`，接收页让数字与蓝弧同步反映已验收并写入 RAM 的字节。进入前沿用 Product 的固件升级确认页。进入接收器后，手机选择文件和控制传输，表端只显示。后续需按接收器实际执行阶段显示校验、安装、重启及可行动的失败信息。成功和回退需要对应到本次更新的持久证据。

容量试验以主线 `d52f15b`、SiFli-SDK `421126d9` 和 390×450 CO5300 为输入。官方 LVGL Pro Editor 2.0.1 导出可具名绑定的标签和 `lv_arc`，预览及锁定 SDK 实际 LVGL 版本均为 9.4.0。两个 390×450 主机快照由同一份生成 C 渲染，46% 是预览输入。XML、导出 C、裁剪字库、主机快照与构建记录留在本机 `artifacts/ota-display-budget/`。接收环的正式接线仍需使用 `min(accepted × 2048, total)`，以最后一块实际长度封顶，按协议取消、断连和超时的原有状态清零。

| 构建 | Flash 加载跨度 | 384 KiB 分区余量 |
| --- | ---: | ---: |
| 同源基线接收器 | 360,572 B | +32,644 B |
| 增加 CO5300 驱动 | 383,404 B | +9,812 B |
| SDK 默认 LVGL 渲染路径，含生成页面和字形 | 638,340 B | −245,124 B |
| LVGL 仅保留所需的绘制能力 | 492,620 B | −99,404 B |

同源基线命令为 `pwsh -NoProfile -File scripts/Build-Ota-Loader.ps1 -AndroidReceiver`，结果在本机 `artifacts/ota_loader/20261120-154327-031/result.json`，BIN SHA-256 为 `29bd1f163f4ee7a171b5b35ce2fca9452b1c3b2a49980e7edf9c0a3b30d94925`。容量试验从同一锁定环境在 `apps/ota_loader/project` 运行 `scons --board=sf32lb52-lchspi-ulp wf_android_receiver=1 -j16`。分区上限来自现有 ptab，溢出量以链接器和映射文件交叉核对。试验记录保留了 SDK 图形包对 shell 调试变量的编译依赖、导出头文件路径和 EPIC 符号缺失等中间错误。没有启用 shell 或更改 SDK。

LVGL 已链接的单个 RGB565 绘制缓冲为 18,720 B（390×24×2），不分配整屏 LCD 帧缓冲。接收缓存仍在 PSRAM，为 4,194,324 B。该数字来自链接图，动态堆峰值、LCD DMA 与 BLE 或写入并行、亮度和真机状态仍待验证。

用户选择将接收器扩大至 512 KiB。接收器从 NOR 偏移 `0x820000` 到 `0x8a0000`（开区间尾部），旧 DFU 暂存区从 `0x8a0000` 到 `0x9a0000`，占 1 MiB。A/B、FS、设置及双单元启动记录继续按既有地址工作。现用 Android 签名包仍在 PSRAM 接收。boot 继续绑定接收器的精确长度、摘要和原 A 登记位置。

正式 XML 在 [ui/ota_receiver](../ui/ota_receiver/)。接收链路只发布状态和值，低优先级线程每 80 ms 读取最近状态并使用 CO5300 显示。START 成功后显示 0%，成功保存 DATA 后按实收长度计算整数百分比，末包按真实长度计入。错误索引或 CRC 请求重传时保留上一次有效进度。协议取消、断连和 60 秒接收超时清零，空闲返回沿用 120 秒门槛。完整 END 进入校验，验签通过并交付应答后进入本地安装，提交启动记录后显示即将重启。

本次升级结果仅在 boot 成功提交 `TRIED → STABLE` 后发布。原板为 NOR，boot 使用 SDK 留给 NAND OTA 的备份字传递单次结果，原 OTA 启动请求及健康 cookie 使用原寄存器。能显示结果的 Product 必须核对本次 cookie、相邻两份启动记录和当前签名清单，再显示健康确认后的真实发布号或回退版本。旧 Product 可照常启动，并可再次进入升级接收器。

| 正式构建 | 主工作树本机证据 | 结果 |
| --- | --- | --- |
| Android 接收器 | `artifacts/ota_loader/20261120-161158-230/result.json` | 513,804 B，512 KiB 分区余 10,484 B，SHA-256 `a78b15b9…` |
| 配套 boot | `artifacts/ota_boot/20261120-163413-478/elf-check.json` | 57,564 B，原 FTAB 搬运限额余 932 B，SHA-256 `4293a5e6…`；原 A 登记 `0x1288a520` |
| 只读探针 | `artifacts/ota_loader/20261120-164143-941/result.json` | 通过默认只读构建守卫 |
| Product | `artifacts/product/20261120-163422-738/result.json` | 普通构建通过，签名包 `artifacts/ota-ui-release-2026112001/offline_install.bin` |

主机 CTest OTA 9 项和包预检 Python 11 项已通过。CNG 原发布密钥签发候选 2026112001，主机用接收器同源代码回放新包。实机接收器显示、BLE 进度与新版结果提示待核验。

<a id="ota-display-first-board-20261120"></a>
### 配套镜像交换与恢复

从稳定 B 第 7 代模型准备配套包 `artifacts/ota-display-pair-001/pair.json`。原生工具沿用锁定官方 stub、COM5 端点检查、连续串口租约、500K 读写及 1M 返回握手。模拟交换和恢复各完成 30 次读取、9 次写入，恢复后的 16 MiB 与稳定 B 模型逐字节相同。把旧 DFU 区起点的一字节设为意外值后，模拟先于任何写入意图拒绝。将新组合放进模型后，同源验签确认原 A 登记及已安装 B，普通启动计划选择稳定 B。记录位于本机 `artifacts/ota-display-pair-host-002` 及 `artifacts/ota-display-pair-sim-{install,restore,refuse}-001`。

有线窗口需现场确认原黄山派接原电池及板载 USB、接线固定、操作者在旁。程序先保存运行快照、核对供电和禁充回执，再通过 ROM 和官方 stub 读取 FTAB、配套镜像、启动记录及稳定 B 的签名页。前态匹配才按接收器 → boot 的顺序写入并逐块读回，最后再读整对并普通重启。唯一写入范围为 `0x12820000–0x1289ffff` 和 `0x12010000–0x1201efff`。待确认现有 2026111802 表盘、触摸和 KEY1。

如果交换后无法正常启动，在本窗口原始记录及备份可核的条件下，用板载 USB 独立进入 ROM，经同一原生工具按 boot → 接收器的顺序恢复两处原字节，逐块读回，再试普通重启至稳定 B。恢复脚本对照首次写入前备份及原写入意图。手机升级会改变非活动槽与启动记录，因此先闭合配套镜像窗口，再进行手机传输窗口。

手机窗口沿用 SIFLI BLE 的 NOR DFU → OFFLINE。原计划先在约 10% 时关闭手机蓝牙，再重传 2026112001。[实际顺序和结果](#ota-display-phone-20261120)记录在下方。实际擦写断电仍列于暂缓范围。

原黄山派的首次有线交换已完成。第一窗运行快照的 hex 块损坏，停在 ROM 入口前。第二窗完整保存启动计数 66、保存代 253 的运行快照并通过禁充门槛。两份镜像共 9 次写入、30 次读回，按原始串口流逐项核过。一次普通复位后运行稳定 B 2026111802，`trial=0 services=1`，用户在聊天确认表盘、触摸和短按 KEY1 均正常。原件在本机 `artifacts/ota-display-pair-device-001` 和 `artifacts/ota-display-pair-device-002`。模拟断裂组合也已恢复到 16 MiB 原模型。

用户约定采快照、写入、读回、重启及等待由程序在后台执行并写日志。上述有线工具按聊天已经确认的现场条件运行，把表盘、触摸和 KEY1 的观察留在聊天。手机试验也用后台被动监听，操作时机由聊天协调。

<a id="ota-display-phone-20261120"></a>
### 2026-11-20 手机完整升级

用户在原黄山派通过 SIFLI BLE 完整发送 `WristFlow-2026112001.bin`（SHA-256 `81a4e56f8c24d76a3ed6dd530cd5c621dd503b860d9c5d7cccc1ca3b5b8cd518`）。在机接收器接受 1,482 个数据包，安装 3,034,028 字节的已签名正文并提交试启动。被动串口先读到 A 槽 `release=2026112001 trial=1 services=1`，再读到健康交接及同版 `trial=0 services=1`。存储恢复日志显示亮度 50、diffusion 表盘、呼吸动画开启和 4 个闹钟。

用户确认接收时表端百分比持续变化，重启时未观察屏幕。升级结果提示仍待目视确认。原始记录在本机 `artifacts/ota-display-phone-partial-001/uart.bin` 第 169–175、272、343、391 和 458 行。监听器沿预设中断结尾等到超时，保存了完整升级的原始串口流，未发送指令并关闭了串口。中途断开在后续窗口实测。

用户在本次传输中要求把接收器的默认面板亮度调到 40%。用上述 512 KiB 接收器和配套 boot 的构建入口重建，产物分别在本机 `artifacts/ota_loader/20261120-170638-699/result.json` 和 `artifacts/ota_boot/20261120-ota-ui-brightness40/elf-check.json`。接收器仍为 513,804 B，和在机镜像相比只有默认亮度对应的一字节由 12 改为 40，SHA-256 为 `058c321c58f2eb6f1d372c5c02225437312327ca566a6bbf91bce986b922e185`。配套 boot 仍为 57,564 B，只有 32 字节的接收器摘要变化，SHA-256 为 `f13ff2503b83841fc12b6c956e672f79430652bc81c6c8a5f873cfd0b75b6d21`。两项构建及绑定检查通过，40% 组合尚未上板。已有手机包只更新 Product，第一次有线工具只接受稳定 B 前态，下一次窗口需按现有稳定 A 前态重新核验。

<a id="ota-display-interruption-20261120"></a>
### 2026-11-20 手机中途断连与返回倒计时

原黄山派稳定 A 2026112001 再次进入首次安装的 12% 接收器。手机用同一签名包开始发送，传输中用户关闭系统蓝牙并在表上看到“手机连接已断开”。被动串口依次收到 START 成功、接收器再次广播、空闲退出、普通启动和稳定 A `release=2026112001 trial=0 services=1`。窗口内未收到完整 END、安装或试启动记录。原始串口在本机 `artifacts/ota-display-phone-interrupt-a-001/uart.bin` 第 41–42、81–88 和 154 行。COM5 关闭，电脑未发送命令。

断连会丢弃 RAM 中的部分接收状态。接收器仍在广播时可重连并从头发送，下一次 START 显示 0%。空闲返回后需再次从手表进入固件升级。用户要求提示自动返回表盘的时间。断连页面沿用官方导出的提示标签，在“重新连接后请从头发送”下显示剩余时间，从最近数据活动起按既有 120 秒空闲时限更新。倒计时进入新接收阶段后移除。

用户将默认亮度从未上板的 40% 候选改为 80%。80% 和倒计时的接收器与配套 boot 均通过锁定 SDK 构建及绑定检查。接收器 513,956 B，512 KiB 分区余 10,332 B，SHA-256 `9456f88615cc0ff5406db548fdd8bbbf659562ecbc3618001261e10f2ab7d7d9`。boot 57,564 B，SHA-256 `177a7625a3ad9e6a7619d6936a6550051a3665085cbbd9c931711a3339f3c308`，登记地址 `0x1288a5b8`。报告位于本机 `artifacts/ota_loader/20261120-172022-973/result.json` 与 `artifacts/ota_boot/20261120-ota-ui-countdown80/elf-check.json`。

OTA 主机 CTest 9 项通过。使用同一显示线程、生成控件和 LVGL 9.4.0 渲染断连页面，验证 02:00、01:49、00:00、时钟回卷时仍连续计时、重连后 0% 以及传给面板的 80 值。390×450 渲染在本机 `artifacts/ota-display-countdown-host/disconnected.png`。新组合尚未上板。

<a id="ota-display-side-key-20261120"></a>
### 2026-11-20 接收器侧键退出

用户发现进入接收器等待连接后只能等两分钟，选择沿用长续航模式的三秒长按。这一决定更新初稿的“表端只显示”。等待手机、连接后未传输、断连及失败页面提示“长按侧键3秒退出”。按住时中央环反馈进度并提示“松开取消”。接收、校验、安装及自动重启阶段屏蔽表端退出，穿过这些阶段的按压必须松手后重按。空闲超时继续兜底。

接收器复用锁定 SDK 对本板 KEY1 的消抖及 `core/endurance` 的持续按压判定。按键回调只记录状态，与传输串行的接收器线程判定退出。退出要求读到 STABLE 启动记录，再通过普通复位交给 boot 验证并选择原稳定程序。启动失败页面也允许长按退出。

LVGL Pro Editor 2.0.1 以 LVGL 9.4.0 导出页面和增补字形。主机验证使用实际生成控件，390×450 渲染核对等待、按住及断连三态的提示、圆环、闭锁及倒计时，快照在本机 `artifacts/ota-exit-host/`。使用设备适配的按键处理代码及假 SDK 事件核对 2999 ms 松手、满三秒、时钟回卷、跨传输按压作废、无 STABLE 记录及等待蓝牙初始化时退出。首次模拟因桩函数成功值不符未进入按键路径，修正桩后通过。OTA 和长续航 CTest 共 11 项通过。

锁定 SDK 的接收器通过 `Build-Ota-Loader.ps1 -AndroidReceiver`，产物为 **517,572 B**，512 KiB 分区余 **6,716 B**，SHA-256 `3f0be5b319096065398348ec94a9dce14a1d40377203f9ad41110c9745beb9a8`。使用该结果执行 `Build-Ota-Boot.ps1 -ReceiverResult <result.json>`，绑定检查通过。boot 为 **57,564 B**，原 FTAB 限额余 **932 B**，SHA-256 `e66bacd98d02c025ce4e8bb43cd4830b55f08921349eec7266e724204475a9f6`。本机报告为 `artifacts/ota_loader/20261120-191209-960/result.json` 和 `artifacts/ota_boot/20261120-191428-222/elf-check.json`。默认只读探针及 Product 构建也通过，报告分别为 `artifacts/ota_loader/20261120-191456-741/result.json` 和 `artifacts/product/20261120-191509-647/result.json`。

候选未上板。下一次有线交换先核对稳定 A 2026112001 前态及恢复范围。上板后先看等待页亮度，短按和提前松手均应留在接收器，长按满三秒应回到稳定表盘。再验证传输期间侧键不会退出及断连后的倒计时、重新长按退出。

<a id="ota-display-pair-a-20261120"></a>
### 2026-11-20 稳定 A 配套镜像交换

这段记录的是首次试装前的软件准备。随后真机拒绝该前态，活动流程改用[第 13 代稳定 B](#ota-display-pair-b13-20261120)。

以稳定 B 第 7 代模型和首次上板的镜像实读为基础，逐块对照 FTAB、旧 boot、旧接收区、启动记录和 B 槽签名页。再按已安装签名包 `WristFlow-2026112001.bin` 重建 A 槽正文与签名页，按原提交逻辑编码第 9 代 TRIED 及第 10 代 STABLE A。得到 16 MiB **主机模型** `f242e48a6df6215e215461ec36137fa82aa3a98c0b68f7a9e8ad4eceaa59003b`。此前断连窗口的普通启动串口记录独立证明稳定 A 2026112001。当前模型中的运行记录和设置字节是历史值，现场工具不以其作为恢复源。

[有线适配](../scripts/ota_display_pair.py) 的 `install-display-pair-a` 和 `restore-display-pair-a` 将授权、前态摘要和回启版本绑定到稳定 A，保留原稳定 B 动作。重用连续 COM5 租约、原应用快照与禁充守卫，以及锁定 SDK 的官方 RAM stub。写入前逐字节核对 A/B 签名页、FTAB、启动记录和原镜像。写入范围只有 `0x12820000–0x1289ffff` 和 `0x12010000–0x1201efff`。安装先接收器后 boot，异常停止后仅按明确的恢复授权用同窗前态恢复 boot 和接收器，逐块读回再普通启动。

软件证据在本机 `artifacts/ota-display-stable-a-{host-002,bundle-001,checks}`。用 `ota_first_install.py build` 离线重建原生工具，Rust 11 项通过，Python OTA 健康证据 5 项、首装回归 8 项通过，旧原 A 跟踪夹具缺失项跳过。用 `ota_display_pair.py prepare` 绑定上一节的冻结接收器和 boot。A 安装、破损配套镜像恢复各完成 9 次写入和 31 次读回的模拟，恢复保留另外修改的设置字节。改动 A 签名页、启动记录或原 boot 时均在第一次写入前拒绝，旧 B 动作模拟通过。使用固件同源验签、启动记录及向量检查验证安装后模型选中第 10 代稳定 A。第一次原生测试编译发现遗漏的新动作枚举分支，修正后重建通过。

<a id="ota-display-pair-b13-20261120"></a>
### 2026-11-20 实读第 13 代稳定 B 与无写入返回

原电池和板载 USB 同接，操作者在旁确认允许安装和必要恢复。首次窗口保存运行快照，VBAT 回执为 4,169 mV，禁充、USB 输入和周期锁定均通过。FTAB、旧 boot、旧接收区与前态相同，工具在验证启动记录 `0x12da0000` 时中止。原始发送记录在降至 500 kbit/s 后只含 11 个固定区域的读取命令，没有擦写、计划重启或写入意图。

两份记录 CRC 均有效，旧记录是第 12 代 TRIED B，新记录是第 13 代 STABLE B。A/B 都登记为 2026112001，正文摘要均为 `3716dc447d881c1fa5df186bf07caa6702c3b029cda5e1f9afc09380da24afbc`。用已经授权的单次 `burn_reset` 退出 RAM stub，不恢复 Flash 字节。串口确认设置恢复及 `slot=B release=2026112001 trial=0 services=1`，租约释放。本机记录为 `artifacts/ota-display-stable-a-device-001` 和 `artifacts/ota-display-stable-b13-return-001`。

用本窗完整的 16 KiB 启动记录与两槽已登记的签名包重建第 13 代稳定 B 模型，SHA-256 `df93ea035e8ff9527caa98d1d320017e716cb46a468c703813089497d551685e`。新动作 `install-display-pair-2026112001` 和 `restore-display-pair-2026112001` 同时核对 A/B 签名页、启动记录和旧配套镜像，恢复锚定同窗实读。待上板镜像、可写地址与有线交换顺序和上一节相同，重启及恢复均以当前 B 2026112001 为准。

第 13 代安装和破损配套镜像恢复模拟分别完成 9 次写入、31 次读回。恢复保留新增设置变化。变更任一签名页、启动记录或原 boot 均在首次写入前拒绝。用固件同源验签和向量检查确认模型中的两槽签名有效，普通启动选择第 13 代稳定 B。Rust 11 项、Python 健康证据 5 项通过。首轮模拟发现数字后缀在 Rust 默认序列化时缺少连字符，显式绑定动作名后重建并通过全套。最终产物在本机 `artifacts/ota-display-stable-b13-{host-002,bundle-001,checks/runs-002}`。

用户按新前态授权安装及必要时恢复。真机窗口 `artifacts/ota-display-stable-b13-device-001` 先保存运行快照，VBAT 回执 4,168 mV，禁充核对通过。FTAB、两槽签名页、启动记录和旧配套镜像均与第 13 代模型相符，随后完成 9 次写入、31 次读回。独立核对原始 UART 命令、CRC、逐块读回和配套镜像全范围读回，写址只覆盖接收器和 boot。普通复位确认设置恢复及 `slot=B release=2026112001 trial=0 services=1`，串口关闭。短时显示与侧键交互另按已装版本验证。

同版等待页窗口 `artifacts/ota-display-stable-b13-waiting-device-001` 被动捕获接收器广播、`side key, returning to boot selection`、普通启动标记及稳定 B 2026112001。串口没有发送命令，捕获结束后关闭。用户确认等待页亮度正常、提前松手时圆环取消、持续按住约 3 秒返回表盘。80% 是固件设置值，未测量面板实际光强。

同版中断窗口 `artifacts/ota-display-stable-b13-interruption-device-001` 使用同一个签名包进入接收。用户确认传输中长按侧键没有退出，关手机蓝牙后看到断连倒计时，再次长按后回到表盘。串口顺序是 START 成功、断连后重新广播、侧键退出、普通启动、稳定 B 2026112001，没有完整 END、安装或试启动记录。电脑只被动采集，未发送命令，串口已关闭。本窗验证了接收期间的侧键保护。校验和写入期间的侧键锁定来自软件检查，升级成功提示仍待完整升级后目视确认。

### 2026-11-21 完整升级后的成功提示

本次从稳定 B 经手机更新 Product 至 2026112002。串口依次记录 A 槽试启动、健康交接和同版稳定启动。用户在选择框中确认看到表盘底部的“更新成功，版本 2026112002”，补齐上节的目视验收。[版本、签名包与真机记录](evidence/2026-11-21/serial-awake.md)
