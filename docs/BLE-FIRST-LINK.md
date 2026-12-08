# Product BLE 实验与队列契约

<a id="idle-link-default-20261208"></a>
## 2026-12-08 熄屏连接间隔转为日常默认（源码与编译，待日常版验收）

依据：12/08 `2026120803` 在 CN3 5-6 电池净电流下，已连接黑屏从 0.6061 降到 0.4814 mA（−0.125 mA，−20.6%），手机接受 120 ms／延迟 2，亮屏回到 30 ms。连续 10 条通知全部收到，节奏正常。[实测](../hardware/handoff/b-r2/ppk2-paired-20261206.md#results-20261208)

策略移到可在主机测试的 `core/link_policy.c`。`product_ble.c` 只负责在中断保护下喂事件，并由 `wf_ble` 工作线程提交 SDK 请求。release、development 和普通 `power_baseline` 默认开启。`paired` 诊断默认关闭，保留手机链路作为对照基线，选中 “BLE idle interval” 行后开启。这次补齐了[审阅暂缓项](../hardware/handoff/b-r2/ppk2-paired-20261206.md#diag-0803-20261208)中的代码部分：

- **归属**：请求 `LOW_POWER` 后，只有当手机回报的参数落在 80–100 且延迟为 2 时，才认定这是本机的低速链路；手机回了别的参数就视为手机自己的选择，本次熄屏不再请求。超时之后才到的 LOW 回报仍归本机。本机持有的 LOW 被手机改走后，归属随之失效。亮屏只撤销本机持有的 LOW。SDK 返回 `SAME`（链路本来就在 LOW 档）时不认领。
- **快速链路**：当前间隔低于 `BALANCED` 下限（24 × 1.25 ms，即 30 ms）时不请求，例如 DFU 或手机高优先级的快速链路。等手机放宽后，由参数回报事件重新判断。OTA 接收在另一个镜像中运行，不与本策略同时存在。
- **失败与超时**：`BLE_GAP_UPDATE_CONN_PARAM_CNF` 失败，或请求超过 61 s 没有回报（SDK 自身 60 s 定时器），都记为失败，按 2、4、8 s 退避，封顶 60 s。每个熄屏周期最多失败 3 次，之后不再请求，直到下一次熄屏。撤销失败时保留归属，按同样的退避重试。
- **限速**：重试时间由策略决定。通知包唤醒工作线程不会增加 SDK 请求，`CM_PARAMETER_UPDATING` 时每秒最多一次。每次提交打印一行 `[ble-link] request=… result=…`。
- **控制唤醒**：亮灭屏、参数回报、CNF 失败和诊断开关改用不分配序号的 `PACKET_WAKE` 控制包，直接写入同一个消息队列（只发 528 B 包的头部），并做合并。队列满时丢弃这个唤醒包，不会标记手机数据流断档；工作线程处理任何包时都会重新判断。修订 [D8 契约](#queue-d8)中“失败控制包也保守标记断流”的范围：`PACKET_RADIO` 等既有控制包仍按 D8 规则分配序号，本次未改。

构建：源码基于 `main@0dc4ec9`。`Build.ps1 -Example product -ProductProfile release -Jobs 8` 生成 `artifacts/product/20261208-192544-658`，`-ProductProfile power_baseline -PowerDiagnostic paired` 生成 `20261208-192141-815`，本次改动的文件均无编译警告。完整主机 CTest **105/105**。中途停掉的一次 paired 编译让 SCons 记录与目标文件不一致，导致一次 release 链接失败（缺 `lv_sysmon_*`）；等 paired 完整跑完后，release 重编通过，与本次改动无关。尚无真机证据。

主机：`link_policy` 覆盖归属往返、手机自选、`SAME`、快速链路、归属丢失、忙重试、CNF 失败、超时、3 次上限、迟到确认、撤销失败、换代结果作废、诊断开关和时间回绕。<a id="idle-link-acceptance-20261208"></a>
**日常版验收（12/08 晚）**：`2026120805`（development 配置，源码 `main@37d29ae`，构建 `artifacts/product/20261208-193113-993`，签名包 `artifacts/ble-idle-default/WristFlow-2026120805.bin`，SHA-256 `0470a70c3b7223634472c0aea68728fa814f6693094ce964a47336febbffd7d2`），电池供电，USB 只接 CH340 串口做只读记录。

- 串口（COM14，日志在主目录 `artifacts/ble-idle-default/acceptance/`，不入库）：熄屏状态下重连后立即请求 LOW，约 0.5 s 后手机回 96 × 1.25 ms（120 ms）／延迟 2，`state=2`。亮屏后请求 `BALANCED`，1.6–2.4 s 内回到 24（30 ms）／延迟 0，`state=0`。共 3 次熄屏、2 次亮屏，均一次提交成功，没有重试、拒绝或断连。重连后天气（7 天预报）和时间同步正常。打开 COM14 时手表重启了一次：这个端口没有设置“禁用 Modem 流控”，见 [FLASHING](FLASHING.md)。
- 操作者回报：熄屏和亮屏收通知都很快，体感几乎没有差别；熄屏时刷新天气、手机关开蓝牙后重连，都没有问题。另报一个旧问题：通知偶尔一开始不推送，打开手机上红米 Watch 的配套 App 后才开始推送。这发生在手机侧的通知使用权服务，手表端此时也没有收到通知事件，与本次改动无关。
- 仍待做：日常佩戴观察（断连、漏通知、亮屏卡顿），以及在日常固件上复核约 0.125 mA 的收益（可选）。

<a id="idle-link-interval-20261208"></a>
## 2026-12-08 熄屏连接间隔候选（仅 paired 诊断；已由[日常默认](#idle-link-default-20261208)取代）

显示进入熄屏或 AOD 时，`wf_ble` 工作线程用锁定 SDK 连接管理器的 `CONNECTION_MANAGER_INTERVAL_LOW_POWER` 请求连接参数：80–100 × 1.25 ms（100–125 ms），从机延迟 2，超时 6 s。亮屏时只撤销自己的请求，改请求 `BALANCED`（30–50 ms，延迟 0），不改手机自选的快速链路（如 DFU）。上一次更新仍在等手机回复或 60 s 超时时，SDK 返回 `CM_PARAMETER_UPDATING`，工作线程每秒重试。新连接从手机参数开始。参数由 SDK 的 `BLE_GAP_UPDATE_CONN_PARAM_IND` 回读，诊断行显示熄屏期间最后被接受的参数（`idle`）和当前参数（`now`）。

日常 release 中该策略编译为关闭，只保留亮灭屏挂钩和参数回读，不发请求。12/06 分解估算连接事件约 0.155 mA。是否改为默认，等 `2026120803` 在 CN3 5-6 电流表下的已连接黑屏对照、手机接受情况和通知延迟体感后再定。改为默认前还须补齐[审阅暂缓项](../hardware/handoff/b-r2/ppk2-paired-20261206.md#diag-0803-20261208)：参数归属确认、失败与超时补偿、重试限速及出站回复验收。[构建与测量计划](../hardware/handoff/b-r2/ppk2-paired-20261206.md#diag-0803-20261208)

## 2026-12-07 快慢广播默认策略

日常 Product 从启动或断连开始以 100 ms 可连接广播。30 秒快档超时后，由锁定 SiFli SDK 的广播停止事件触发 1.5 s 慢档。重连、连接参数、GATT 与长续航暂停继续使用现有链路。普通 `power_baseline` 和 `sensor` 诊断将随日常版走快慢档，`-PowerDiagnostic advertising` 保留为原候选的构建入口。`paired` 的 Baseline 仍固定 100 ms，在已连接时选择 `BLE fast > slow` 后于下一次断连应用。

12/07 同会话 `2026120673` 未连接黑屏为固定 100 ms 0.6724 mA、慢档稳态 0.4787 mA。操作者报告重连体感约 3–5 s，偶尔略慢。日常默认版的切档、慢档重连及成功率由组合版验收。[配对配置](../hardware/handoff/b-r2/ppk2-paired-20261206.md)

<a id="queue-d8"></a>
## 2026-10-09 D8 多生产者入队契约

最终源码 `83a6bd2d8954b69e3e8536b0f249efb169381e7e`，工作树 `D:/MY_Desk/project/wristflow`、分支 `codex/weather-d1`；队列/parser 行为与 `055eb28` 一致，最终仅修串口输出截断。本轮仅修 BLE 回调与 UI/串口天气请求共用队列的排序/失帧契约；通知快照复制、连接管理架构及生产协议注入不在范围。活动项只见 [STATUS 当前区](STATUS.md#current)。

**源码检查**：`phone_queue.c/.h` 为 Product 和主机共用实现。先捕获连接代次并复制输入，再用保存/恢复 PRIMASK 串行序号分配、非等待 `rt_mq_send` 和 drop 计数；失败尝试仍占号，防止缺失 RX 字节被前后片段拼成消息，失败控制包也保守标记断流。队列仍为 32 项、包仍 528 B / 512 B 载荷。临界区内包含 RT-Thread 的整包复制及队列/调度记账，不声称已测得很短或没有复制。当前 Product 未启用 SMP；公开源码/config 未发现启用的发送相关 hook，预编译 BLE 库内部及实际中断延迟未验证。

worker 对每个已消费包推进全局序号；旧连接包仅累计 stale、保留真正的缺口标记，不切回旧 peer、不重置新连接半帧。下一当前代次包处理待定 gap；新连接 reconnect 清除前代半帧和 pending gap。本轮增加串口 `gaps`、`stale` 计数，计数为累计分类次数，不代表每个被丢失包。`055eb28` 首段采集发现日志缓冲截断，最终拆短行修复；不能把首段未完整输出的 stale 声称为零。常规日志继续不输出通知正文。

**主机验证**：18/18 通过，最终受影响用例 1/1。直接编译生产 send/receive 函数并调用真实 parser，覆盖复制期间生产者交错、插入期间延迟调度、原有 IRQ mask 恢复、队列 32 项满/第 33 次失败、缺字节及失败控制包后的换行恢复、旧代次乱序不清新半帧、旧代次携带真缺口延后处理、新代次清 pending gap、512 B 上界/NULL/无队列、序号与连接代次的 `UINT32_MAX→0` 回绕。测试 shim 不是完整 BLE worker 或真实 RTOS；无真机并发复现结论。

**编译**：Product/UI Demo 成功并重哈希；首次 Product 漏官方硬件头文件的失败及最终命令/镜像见 [BUILD](BUILD.md#2026-10-09-d8-队列契约构建)。两份只读审查未发现明确新缺陷；代次回绕缺口已补测试。SDK 与 UI 生成物未改。完整哈希和设备阶段结果由[精简证据](evidence/2026-10-09/queue-d8.json)绑定；候选仍未合入。

**USB 验证**：COM5 同一 CH340、已确认仅 USB 不接电池；两版 manifest/三镜像 dry-run、写入/verify 均退出 0，未写 settings 或整片擦除。`055eb28` 的 180 秒采集有连接代次 1→断开 reason=19→重连代次 3、MTU=131、手机校时 result=0，重连缓存有效、received_utc=1791520562。用户反馈“断开后，天气界面还是有数据，重连后刷新显示刚刚接收”；此版 stale 截断，不声称完整零计数。

最终 `83a6bd2` 的 100 秒复位采集有连接/订阅/校时；用户回复“打开后，没有同步按键，应该是自动同步了，退出后进入正常”。新鲜 READY/IDLE 数据隐藏重试符合现有源码，不把用户推测的自动同步当成独立请求日志。两新版本启动均恢复第 37 代三页布局；这是本轮启动证据，不改写旧 D3 版本的恢复范围。

多条息屏期间发送的诊断没有执行回执，不记作已执行/失败入队。用户确认 KEY1“已点亮”后，最终版追加 24 秒无复位采集：5 秒主动天气请求 `queued=1`，17/21 秒 `connected=1 subscribed=1 generation=1`，收到新的 `received_utc=1791521279`、缓存有效、请求回到 IDLE/remaining_ms=0；两次 `dropped=0 gaps=0 stale=0`，解析 rejected/unknown 均为零。三段采集退出 0 并关闭串口。该短样本不证明目标板并发压力、PRIMASK 延迟、完整同版矩阵或功耗；用户未单独回复卡住/异常重启项，不扩大其返回正常反馈。

## 首个 BLE 实验 A1（2026-09-27 历史记录）

日期：2026-09-27。沿用用户已确认的 [下一阶段计划 PR #24](https://github.com/e-n-ye/wristflow/pull/24)：先在同一 Product 上完成手机连接、校时及真实通知链路，再尽早做 PM/事件唤醒，随后接完整通知 UI。手机为用户确认的 iQOO Neo9S Pro+，截图型号代码 V2403A、软件版本 `PD2403B_A_14.0.12.2.W10.V000L1`；用户随后确认 Gadgetbridge 已安装。黄山派用 USB，未接新电池。

## 当前结果与范围

源码已接入标准 Nordic UART Service，广播名 `Bangle.js WristFlow`。Product 的 UI、RTC、设置持久化与 BLE 共存；PM 仍关闭。本轮先通过串口诊断验证数据，不显示通知浮窗或息屏预览，也未实现勿扰、通知亮屏和振动。

主机 13/13 测试通过，Product 官方 SCons 编译与产物校验通过。手机发现问题通过改为通用可发现广播解决；Android 陪伴关联/添加流程曾失败，清除本设备绑定、强行停止并重新打开 Gadgetbridge 后选择“不配对”，14:32 主界面出现已连接设备卡片。板端确认 **connected=1、subscribed=1、MTU=131，手机校时写入/读回 result=0**。随后真实 QQ 中文通知、手机撤回、本地删除不清手机通知、六次手动重连及一次蓝牙开关后的自动恢复均取得证据，用户确认 KEY1 唤醒后界面正常。最终解析拒绝、未知帧和队列丢包均为零。同 ID 替换已通过主机测试，尚无手机同 ID 更新样本；远离返回与后台长期重连未验。历史 UI 真机结果不自动覆盖本固件；见 [机器可读记录](evidence/2026-09-27/ble-a1.json) 和 [脱敏硬件摘录](evidence/2026-09-27/ble-a1-hardware.txt)。

## 协议与实现

- 官方 Gadgetbridge 稳定版 [0.94.0](https://codeberg.org/Freeyourgadget/Gadgetbridge/releases/tag/0.94.0)，安装主线 `gadgetbridge-0.94.0.apk`。源码 `BangleJSDeviceSupport.java` 的 NUS 初始化、分包发送、JSON-ish 编码、校时和通知撤回已核对。中文使用 `\uXXXX`；设备设置中 **Text as Bitmaps 保持关闭**。
- NUS 服务 UUID 为 `6e400001-b5a3-f393-e0a9-e50e24dcca9e`；手机写入 `...0002...`，手机订阅 `...0003...`。名称匹配 Gadgetbridge 的 Bangle.js 识别规则。
- BLE 回调只投递消息队列，独立线程按换行组帧并处理 `GB({...})`。不执行 Espruino 脚本，只提取合法 `setTime` UTC 秒并写入/读回 RTC；显示仍沿用 UTC+8。
- RAM 最多保存十条通知，同 ID 更新并移到最新位置；手机 `notify-` 撤回后移除；本地删除不向手机发送清除指令。重连保留本地消息，但丢弃残帧；队列丢包后舍弃到下一换行，避免损坏帧误入库。
- 帧上限 8191 字节；来源/标题/正文 UTF-8 上限 160/320/1600 字节，超限整条拒绝，不截断半个字符。支持常见 JS 字符转义和 Unicode 代理对；`atob(...)`、位图、任意表达式及嵌入 NUL 拒绝。关闭位图后普通中文有文本路径，但不承诺完整 Bangle.js 协议兼容。
- GATT 使用实验用无认证权限，未验证绑定、加密、白名单及隐私边界；本轮只用测试通知。常规串口日志只列 ID/计数，主动 `list` 才输出正文。

```text
wf_ble status
wf_ble list
wf_ble remove <id>
wf_ble clear
```

## 构建与证据

工作树 `C:/Users/13984/.codex/worktrees/ble-first-link/wristflow`，分支 `codex/ble-first-link`，基础 `e5cdd7b4cef531e6bb59313f66eb0d2f9489c91a`。复用原项目已注册 SDK 环境，SDK junction 指向相同锁定源码，未改 SDK。Python 3.13.15、SCons 4.10.1、Arm GCC 14.2.1。

```text
cmake -S tests -B artifacts/host-ble -G Ninja -DCMAKE_BUILD_TYPE=Debug -DCMAKE_C_COMPILER=D:/msys64/ucrt64/bin/gcc.exe
cmake --build artifacts/host-ble --parallel 6
ctest --test-dir artifacts/host-ble --output-on-failure
pwsh -NoProfile -ExecutionPolicy Bypass -File artifacts/build-isolated.ps1 -Example product
```

前三项退出 0，13/13 通过，包括所有双分片位置、逐字节分片、中文与代理对、更新/撤回/本地删除、时间边界、畸形/超限/丢包恢复、十条淘汰及既有 UI 回归。日志 `artifacts/ble-validation/host-ble.txt`。本机辅助 PowerShell 只加载已安装环境并调用本工作树公共 `scripts/Build.ps1`；普通检出直接使用公共入口，均不烧录。

首轮 Product 构建因 GATT 属性表缺 `SERIAL_UUID_16` 宏失败，记录 `artifacts/product/20260927-133727-242/result.json`。补宏后重编译成功，记录 `artifacts/product/20260927-134512-469/result.json`；这是广播修正前的历史产物。下方最终修正版记录为 `artifacts/product/20260927-141319-544/result.json`，264 个工程源哈希与最终源码逐项一致。保留 SDK 既有 RWX、newlib/finsh 告警；源码检查与编译不能替代运行验证。

| 镜像 | 字节 | SHA-256 |
|---|---:|---|
| main.bin | 3560760 | `1dbb32dc0ecfb092c78649f2b77d13017ef3bfa759ab8cdfd18d33edd1e180af` |
| bootloader.bin | 58496 | `e59d70db44367d524fbb46a8a014ce0092462e86959d101a8e2e00ad27bb5e21` |
| ftab.bin | 11288 | `56b3681a2c150f755a689cc9acedc48420a583448b967abb2572615e0a78a200` |

镜像目录 `apps/product/project/build_sf32lb52-lchspi-ulp_hcpu/`；生成清单只列 bootloader `0x12010000`、main `0x12020000`、ftab `0x12000000`，无设置区或整片擦除。烧录前再次核对三个 BIN 哈希；CH340 COM5 的设备 ID 为 `USB\VID_1A86&PID_7523\6&A8355E6&3&1`。在上述目录执行：

```text
D:/MY_Desk/project/wristflow/.tools/sifli/tools/sftool/0.2.5/sftool.exe -p COM5 -c SF32LB52 -m nor -b 500000 --connect-attempts 3 --after soft_reset write_flash --verify bootloader/bootloader.bin@0x12010000 main.bin@0x12020000 ftab/ftab.bin@0x12000000
```

退出 0，原始烧录日志 `C:/Users/13984/.fastctx/jobs/j-53y083/output.log`。串口助手 `artifacts/ble-validation/serial_session.py` 以 1000000 baud、8N1、无流控打开 COM5，首段日志 `C:/Users/13984/.fastctx/jobs/j-8jmpmj/output.log`、原始字节 `artifacts/ble-validation/serial-a1.bin`。打开时错过上电广播日志；该段记录息屏、KEY1 唤醒及串口响应，初始堆已用 120504/329508 B、峰值 128220 B、BLE 线程栈峰值 13%，均只是尚未传通知的采样。

用户报告手机扫描不到后，先正常关闭首个串口会话，再用助手 `--reset` 在同一次新连接内发出 150ms RTS 复位并持续读取。第二段日志 `C:/Users/13984/.fastctx/jobs/j-sxztbw/output.log`；启动恢复原有三页布局和亮度 47，RTC 仍需手机重新校时，随后记录广播启动成功。没有修改或重复烧录固件。手机开启“发现未支持的设备”并重启应用用于诊断；不需要开启 Pebble 专属 LE 选项，也暂未更改重连策略。

手机复扫仍未发现。Windows 通过 Bleak 3.0.2 主动扫描 15 秒，在 22 个设备中捕获 `5C:FD:52:80:0F:D1`、`Bangle.js WristFlow`、NUS UUID，RSSI -52dBm；日志 `C:/Users/13984/.fastctx/jobs/j-a3l2c5/output.log`，仅打印目标设备详情。扫描依赖安装在忽略目录 `artifacts/ble-validation/scan-tools`，未修改 SDK Python 环境。SDK `bf0_sibles_advertising.c:158` 的弱函数默认返回 `GAPM_ADV_MODE_NON_DISC`，初始化在 :208 覆盖传入模式；项目改为实现官方扩展点 `sibles_advertising_disc_mode_get()` 返回 `GAPM_ADV_MODE_GEN_DISC`，并补地址日志。

上述修正版构建记录 `artifacts/product/20260927-141319-544/result.json`，退出 0、264 个源哈希一致、SDK 无改动；上表为修正版镜像。使用同一端口/地址/命令重新写入与 verify 退出 0，日志 `C:/Users/13984/.fastctx/jobs/j-qvpsuf/output.log`。新串口会话 `C:/Users/13984/.fastctx/jobs/j-jf0x8c/output.log` 捕获受控复位和通用可发现广播启动。解析器与主机测试源码未改，13/13 结果仍适用其对应模块；GATT 适配层修正用目标重新编译和真机广播核验。

手机端随后出现“陪伴设备”关联，选择后报 `discovery_timeout`，选择否也未完成添加；取消系统中本设备绑定后，选择“不配对”返回空主界面。官方 0.94.0 `BondingUtil.java:485` 的 companion 回调直接显示该超时错误，这个报错本身不能证明 NUS 服务发现失败。板端手机连接仍停在 subscribed=0。

用户临时关闭手机蓝牙后，电脑用 Bleak 独立连接并强制不使用服务缓存：实际枚举 NUS 服务、002 写入特征、003 通知特征及 2902 CCCD，MTU=527；订阅成功收到版本 JSON，再写入 `is_gps_active` 收到 `gps_power/status=false`。日志 `C:/Users/13984/.fastctx/jobs/j-80dppy/output.log`，命令为 SDK Python 执行本地 `artifacts/ble-validation/gatt_probe.py`，退出 0 并断连。这证明板端 GATT 双向通信可用，**不是 Gadgetbridge 初始化、真实中文通知或手机校时通过**。已提示手机恢复蓝牙并强行停止/重启 Gadgetbridge 后再试。

随后手机按上述步骤完成添加，用户截图显示已连接；同一串口连续记录 generation=7、MTU=131、`RTC synchronized: UTC=1790490758`、`phone time ... result=0`，诊断 subscribed=1、rejected=0、dropped=0。generation=5 的连接属于电脑独立检查，不能计作手机重连次数。此时消息数仍为零，后续要单独验证通知权限、中文内容及增删改。

用户随后提供微信通知栏“中文测试123”的截图，但板端仍 messages=0/rejected=0/dropped=0。Gadgetbridge `notifications_preferences.xml:18` 和 `NotificationListener.java:1338` 表明默认不转发亮屏时的一般通知；应用内路径为“设置→通知和来电→通知使用权”，联调可开启“即使屏幕开启时也通知”，或在手机锁屏后产生新通知。设备特殊设置截图已确认“发送通知”开启、“作为位图的文本”关闭、“允许高 MTU”开启。手机能显示 Gadgetbridge 自身通知不代表它已获得读取其他应用通知的使用权。

用户确认通知使用权允许、开启亮屏转发，并在后续确认手机勿扰已关闭。板端收到六条调试 NotificationSpec（正文“通知链路456”）和真实 QQ 通知 `1790491687`（正文 `QQ:中文测试456`）。后续 `1790491688` 正文为 `QQ:中文测试789`，UTF-8 原始串口字节与用户截图一致。对前者执行 `wf_ble remove 1790491687` 后，用户确认手机通知仍在；随后手机发出这两个 ID 的 `notify-`，后者从板端移除，已本地删除的前者重复移除无副作用。QQ 这两条使用不同 ID，不能拿它们证明同 ID 更新去重。未采集 Android 过滤日志，不能把早期未转发唯一归因于勿扰；权限、亮屏选项和勿扰均在实验中变化。

常规日志不显示正文；`wf_ble list` 仅在本次受控测试时主动使用。原始 SDK 串口还含绑定调试信息，仅保留本机忽略目录；公开证据不包含绑定密钥、联系人或完整通知截图。

## 重连与收尾结果

手机关闭/开启蓝牙后，用户手动连接共六轮。板端 generation 为 9、11、13、15、17、19；对应 UTC 校时秒为 1790492285、1790492296、1790492311、1790492323、1790492334、1790492346，每轮 MTU=131、校时 result=0。第六轮后收到 ID `1790491689`、正文 `QQ:中文重连终测`，原始 UTF-8 字节确认完整。generation=19 的状态为 connected=1、subscribed=1、rejected=0、unknown=0、dropped=0。这些不能称为六次自动重连。

设备级“自动重新连接到设备”此前已开启但未解决手机蓝牙开关后的自动恢复。官方 0.94.0 的 `BluetoothStateChangeReceiver.java:57–79` 在蓝牙关闭时主动断开，开启时另检查全局 `general_autoconnectonbluetooth`（默认关闭）。用户在主界面菜单的全局设置开启“当蓝牙打开时连接到 Gadgetbridge 设备”后，再关闭/开启一次蓝牙、不点击卡片，确认自动恢复。板端 generation=21、MTU=131、UTC=1790492657、校时 result=0，最终状态 connected=1、subscribed=1、messages=4、added=14、updated=0、removed=7、rejected=0、unknown=0、dropped=0；总计数含调试消息和后续通知，不等于独立测试案例数量。

用户确认 KEY1 唤醒后界面正常。本轮没有逐条通知与屏幕状态的时间对齐测量，也未完成 30–60 分钟联合压力验收。BLE 线程 8192 B 栈峰值的一次采样为 40%；当时系统堆已用 120780/329508 B、峰值 158976 B，只记作该次样本。PM 未启用，无休眠状态、电流或续航结论。

15:11 通过 stop 文件正常结束串口助手，日志确认 `CLOSED COM5`，后台作业退出 0；未重新打开串口或复位板卡。公开摘录仅保留连接/计数、测试正文和用户确认，隐藏联系人标题并排除 SDK 绑定材料。

收尾只修改文档与精简证据，固件源码仍为 `df97360b43e45b66b492786315bded1c7e6d5694`。264 个构建源哈希、12 个增量源码/测试快照及三个镜像哈希重新核对一致；SDK 无修改。变更文件 UTF-8、JSON、相对链接及 `git diff --check` 通过，本机检查记录为 `artifacts/ble-validation/closeout-check.json`。本轮未再编译相同源码，也未运行云端完整基线；PR #25 保持 draft，未合并。

## 下一次有界实验与预算

首轮连接与真实通知链路已有工作结果，继续沿用 A → 尽早 P → 完整通知 UI B 的顺序。下一实验在同一 Product 中先核对官方黄山派 PM、BLE 与显示/触摸电源流程，设置可回退配置；分别采集空闲、熄屏、BLE 事件到达与 KEY1 唤醒的实际状态，再决定启用方式。取得实际状态证据前，不声称低功耗已通过；完整通知 UI 和振动不在 A1 中追加。

剩余 BLE 样本为手机同 ID 更新去重、远离返回和长期后台恢复；后续按对应场景采样，不重复本次已完成的安装/添加访谈。安全绑定与隐私验证仍属产品化未完成项。

Gadgetbridge 总投入上限仍是累计 8 小时，包括此前协议研究。历史用时未精确登记，不能按零计算。本次会话约北京时间 12:57 起，至 15:11 停止硬件采集约 2 小时 14 分钟，包含采购；本轮暂按 2.5 小时预算记账，包含文档收尾余量。历史另预留 2 小时（预算预留，不是已测量历史工时），目前按 4.5 小时占用、3.5 小时剩余管理。后续若核实历史超出预留或本轮超出记账，应继续扣减，不能重置；遇到完整脚本/位图兼容需求先停在有界结论。
