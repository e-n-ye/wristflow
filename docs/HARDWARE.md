# 黄山派选型复评

## 当前验证平台与下一版目标板

当前验证平台为用户手中的黄山派，已记录的固件、接线、供电和实机验收均以各条证据指定的版本为准。自研目标为 [WristFlow V1 单主板](../hardware/v1/README.md)，尚无实物样板，禁止投板、上电和充电。黄山派的固件和实测结论不能直接沿用。[B-R2 四板方案](../hardware/README.md)已暂停，见[首版范围](BASELINE.md#v1-scope-20261206)。

用户反馈 [R06 假板](../mechanical/v1/README.md#r06)已上螺钉，板框与四孔试装未见问题，屏已粘好。表带首次插入沿途掉屑，磨合后较顺。假板锁紧时侧键帽仍左右、上下晃动并倾斜。线束曾挡住后盖螺钉，合盖需镊子拨线。另有自攻螺丝拆装数次后锁不紧，尚未确定是哪组螺丝。配套磁吸头能贴合，真实板端座尚未可靠固定，带端子线束未完成合盖和开盖验证。[R07 局部候选](../mechanical/v1/README.md#r07)已建模，未打印或试装。上述观察限于无源结构，实物互配、针序、载流能力和极性仍待核对。

首版沿用两线 KXW 503030，实物标签 3.7 V、450 mAh。[商家答复与缺项](../hardware/v1/BATTERY.md#kxw-d05)仅供设计筛查。外部测温、独立断电和故障后禁止自动续充均未实测，保持断电。

已验证的最低 EDA 版本为嘉立创 EDA 专业版 **4.1.105** 和 KiCad CLI **10.0.8**。恢复评审版时按硬件入口核对本地系统库哈希。

<a id="dev-usb-uart-device-20261203"></a>
## 2026-12-03 Product 带线息屏串口候选

原黄山派接原电池和板载 USB，操作者在场并授权有线安装 `2026120313` 及一次插拔对照。`COM5 / 1-1.1` CH340 和禁 Modem 握手 `1` 已核对。旧版首轮在应用快照阶段 6 秒收到 0 字节，端口正常关闭，未触发 RTS 或写 Flash。操作者短按 KEY1 后，串口取得 300 秒临时常亮用于安装前态。随后从稳定 B `2026120311` 安装至稳定 A `2026120313`，READY、试启动、稳定启动 `trial=0 services=1`、校时及运行记录保留通过。媒体启动至校时用时 125.278 秒。两次原始记录在本机 `artifacts/ota-usb-install/20261203-223638-199713-2026120313/` 和 `artifacts/ota-usb-install/20261203-224221-518404-2026120313/`。

新版启动后等待自然息屏，查询得到 `off=1 allow=1 own_idle=1 vbus_hold=1`。息屏时 `wf_ota prepare` 回同令牌 `488767387` 的 `ready`，保存代为 444。约六秒后回 `expired`。初次查询时正在自动充电，`prepare` 沿用既有停充交接。随后充电服务回读 `state=inhibited busy=0`、`REG01=ac`、`input_valid=1 good=1`，再查 `wf_pm status` 和 `wf_ota status` 均回执。`sdk_idle=1`、`deep_elapsed=0`、`deep_ticks=0`，息屏计数 1，复亮计数 0。该窗口未发送 RTS 或常亮命令，COM5 已关闭。原流与报告为本机 `artifacts/dev-usb-uart-idle/cabled-01/`。[构建与签名](BUILD.md#dev-usb-uart-idle)

操作者保持电池连接，拔 USB 约 30 秒，期间未按 KEY1。接回后看到屏幕亮起。随后串口仍回稳定槽 A `2026120313`、`trial=0 services=1`。对照前后，`enter/exit` 从 `0/0` 到 `5/5`，`deep_elapsed` 从 `0` 到 `5`，`deep_ticks` 从 `0` 到 `41515`，最后一次 `wake=0x10000002` 对应 AON PIN20（VBUS）和 GPIO1。这组结果满足仅电池期间恢复进入 SDK Deep 路径的验收。补偿 tick 包含休眠准备及恢复，拔线时长为人工估计。接回复测时屏幕已再次息屏，`off=1 vbus_hold=1`，COM5 已关闭。原流与报告为本机 `artifacts/dev-usb-uart-idle/reconnected-01/`。

<a id="co5300-te-candidate-device-20261203"></a>
<a id="serial-wake-20261203"></a>
## 2026-12-03 `2026120314` 等待 KEY1 唤醒

原黄山派连接 USB 与电池。关闭 USB 串口保活的 `2026120314` 经有线 A/B 安装进入稳定槽 B。首次安装的后快照被 BLE 日志插行打断，独立回读确认 RTC 与运行记录。为了复现带线 Deep，验收前暂停充电并回读 `state=inhibited busy=0`。

首次等待超时，COM5 关闭。第二窗由协作页计时，提示后原流记录 `wake event=KEY1` 和 `screen on`。主机在首批 UART 数据后提交常亮申请，板端回 `wwwwf_awake: command not found.`。首次申请未执行，清理回 `inactive`，COM5 关闭。本机原始证据在 `artifacts/serial-wake-session/key1-wake-02/`。

行同步补验沿用 `2026120314`，主机使用 `a505e9d`。协作页提示后约 1.23 秒收到首批 431 字节，包含 `[product] wake event=KEY1`。空行同步约 84 毫秒后取得 `msh />`。板端记录 `screen on`，常亮申请 8 秒回 `active` 和 `renew=1`，续期 120 秒回 `renewed`，结束回 `stopped`，三个回执均为令牌 `42807d0d`。应用回读 `slot=B release=2026120314 trial=0 services=1`，随后 COM5 关闭。原始 UART 及字节跨度见本机 `artifacts/serial-wake-session/key1-wake-03/`。

同一授权内通过有线 A/B 恢复普通开发版 `2026120313`。READY 核对通过，稳定槽由 B 切到 A，启动原流依次确认 `trial=1 services=1`、`trial=0 services=1`。复位后 RTC 回到 2000 年初，按授权校时后读回 `Thu Dec  3 15:40:21 2026` UTC。运行记录保存代次 449 → 453，累计记录时长保持递增。从启动 ROM worker 到应用回读及 RTC 核对用时 125.401 秒。恢复后的常亮令牌 `5a65cc6d` 取得 `active` 和 `stopped`，最终读回 `dev_usb_uart=1 vbus_hold=1`，COM5 已关闭。原流见本机 `artifacts/ota-usb-install/20261203-233814-796091-2026120313/` 和补验目录的 `main-health/`。

## 2026-12-03 Product CO5300 候选上板

操作者确认原黄山派的板载 USB 和电池连接、本人在场，并授权本窗口。使用 `COM5 / 1-1.1` 和已核验的 `wired-ab-host-lf` 工具从稳定 A `2026120305` 安装到稳定 B `2026120311`，`trial=0 services=1`，READY 回读、试启动、健康、RTC 及运行记录检查通过。安装至校时共 125.428 秒，证据在本机 `artifacts/ota-usb-install/20261203-210900-165679-2026120311/`。安装前与稳定启动后分别取得 1,200 秒临时常亮，后者用于滚动测量和亮屏页面检查，两次续接成功。交接时先回读候选仍在稳定 B，21:48:42 得到常亮 `stopped` 回执，COM5 已关闭。回执和状态在本机 `artifacts/product-co5300-vsync/device-01/` 的 `visual-stop-3/` 与 `pre-display-transition/`。[同版滚动结果和目视清单](BUILD.md#co5300-te-product-20261203)

<a id="td1511c-preview-preflight-20261204"></a>
## 2026-12-04 TD1511-C 分档试听安装前中止

操作者在场，确认 TD1511-C 已绝缘固定、CN2 插头与线束已固定、板载 USB 与原电池双接、电机空闲。主控转达当次授权，覆盖原黄山派 `COM5 / 1-1.1`、签名候选 `2026120315`、四档单次试听，以及状态允许时恢复 `2026120313`。使用已安装的 SDK Python 3.13.15 和 pyserial 3.5。主机通过只绑定本机的等待页 `http://127.0.0.1:8765/` 显示安装状态和 KEY1 提示入口。本次 UART 直接应答，未要求短按 KEY1。

从主工作树通过本机状态页转发器 `artifacts/speaker-pr-b/relay.py` 执行以下安装命令，实际 `--authorized` 参数保存在该窗口的 `binding.json`。

```bash
python -B scripts/ota_usb_install.py install \
  --package artifacts/speaker-pr-b/release-2026120315/offline_install.bin \
  --build artifacts/product/20261203-235312-741/result.json \
  --stable-package artifacts/dev-usb-uart-idle/2026120313/release/offline_install.bin \
  --host-tools artifacts/serial-wake-session/host-tools-line-sync/result.json \
  --port COM5 --location 1-1.1 --allow-time-sync --authorized '<主控转达的当次授权>'
```

执行目录为本机 `artifacts/ota-usb-install/20261204-141257-825616-2026120315/`。`result.json` 记录 `Application before query failed`，安装退出 1，`ready_write_intent=false`、`ready_verified=false`，未启动 ROM worker。`job-before/sftool.log` 记录快照解码报 `malformed field`。18,179 字节的 `app-before/before-uart.bin`（SHA-256 `f0b3fc99de0d2fd5a94d2a4d713c91ea59060a131c8c192a83132bfdc8262f81`）保留了被打断的原行，`[power] USB OK voltage_valid=1 VBAT=4158mV; estimate_valid=1 SOC~99%` 插在 `offset=384` 的 `[record-data]` 十六进制内容中。此时快照完整性守卫尚未通过，设备未进入 RTS、试启动、RTC 核对或校时。

UART 原流有 `be91df0e` 的 `active` 和 `stopped` 回执，`app-before/events.jsonl` 有 `serial_close_complete` 和 `transport_closed`，原流未见启动标记。最后一次明确读回仍是 12/03 稳定 A 槽 `2026120313`。12/04 本窗未独立重读槽位、固件版本或 RTC，未触发恢复安装。实机协作页未启动，5%、15%、30%、50% 均无播放、听感、显示与复位观察或试听 VBAT，最低提醒档未选。下一步先离线复现 UART 输出交错并核验前态守卫，再决定新授权窗口所需的最小补验。[分档试听](BOARD-RESOURCES.md#td1511c-preview-20261203)

<a id="td1511c-preview-retry-20261204"></a>
## 2026-12-04 TD1511-C 新窗口安装通过，试听确认超时

主控转达操作者选择「现在重试一次」，现场固定和双供电条件不变。本窗口允许在同类异步日志插入、且尚无 RTS 或写入时重试同一安装命令，最多再两次。实际仅执行一次候选安装，沿用[前窗命令](#td1511c-preview-preflight-20261204)及冻结包，换用本窗口授权记录。`2026120315` 完成 READY 回读和试启动，从稳定 A `2026120313` 切至稳定 B `trial=0 services=1`。运行记录保留。RTC 由 2000 年初校至 `2026-12-04 06:20:34 UTC`，从启动 ROM worker 到 RTC 核验耗时 125.298 秒。证据在主工作树 `artifacts/ota-usb-install/20261204-141827-210189-2026120315/` 的 `result.json`、`media/rx.bin` 与 `app-after/after-snapshot.json`。

等待页转发器发布本机实机页 `http://127.0.0.1:65265/`，同时写入 `artifacts/speaker-pr-b/operator-url.txt`，本机 GET 确认已展示该入口。以下命令由 SDK Python 3.13.15 执行，本机包装脚本沿用 `speaker_preview.py` 的设备路径，只为完成四档后增加最低提醒档的页面问题及记录。

```bash
python -B artifacts/speaker-pr-b/attended_preview.py \
  --package artifacts/speaker-pr-b/release-2026120315/offline_install.bin \
  --build artifacts/product/20261203-235312-741/result.json \
  --install artifacts/ota-usb-install/20261204-141827-210189-2026120315 \
  --port COM5 --location 1-1.1 --out artifacts/speaker-pr-b/attended-20261204-141827 \
  --authorized '<主控转达的本窗口授权>'
```

5% 档在 90 秒内未收到确认，`result.json` 为 `Operator confirmation expired`，`levels=[]`。`events.jsonl` 无 `wf_audio beep`。5%、15%、30%、50% 均无播放、听感、失真、屏闪、操作者复位观察及三点试听 VBAT，`reminder-choice.json` 未选档。`uart.bin` 回读 `slot=B release=2026120315 trial=0 services=1`，无启动标记，`d1438a8b` 常亮令牌收到 `stopped`，传输关闭。后台充电服务的 `4160–4163 mV` 仅为等待时的 VBAT。所有试听日志均在主工作树 `artifacts/speaker-pr-b/attended-20261204-141827/`，`uart.bin` SHA-256 为 `43e35c1de6fd4d54cc69aaa2814b6078f8e268e782bdff1838529f8d8b412991`。

按当次授权从隔离工作树 `D:\MY_Desk\project\wristflow-speaker-restore-2026120313` 执行一次恢复。候选包来自主工作树，恢复清单已重定位到隔离工作树，原包与源码及产物核验守卫保持一致。

```bash
main_root=D:/MY_Desk/project/wristflow
python -B scripts/ota_usb_install.py install \
  --package "$main_root/artifacts/dev-usb-uart-idle/2026120313/release/offline_install.bin" \
  --build artifacts/dev-usb-uart-idle/2026120313/result.relocated.json \
  --stable-package "$main_root/artifacts/speaker-pr-b/release-2026120315/offline_install.bin" \
  --host-tools artifacts/serial-wake-session/host-tools-line-sync/result.json \
  --port COM5 --location 1-1.1 --allow-time-sync --authorized '<主控转达的本窗口恢复授权>'
```

恢复耗时 125.665 秒，READY 回读、试启动、稳定 A 槽 `2026120313 trial=0 services=1`、运行记录保留均通过，保存代次 481 → 485，启动计数 159 → 161。RTC 读回 `2026-12-04 06:25:00 UTC`，无需校时。恢复后令牌 `48042b3f` 收到 `stopped`，COM5 关闭。原始证据在隔离工作树 `artifacts/ota-usb-install/20261204-142253-715361-2026120313/`。主控后续转达操作者要求若尚未进入 RTS 则保留候选继续试听，消息到达时恢复已完成，设备停在日常版，未重新安装候选。

<a id="td1511c-preview-command-20261204"></a>
## 2026-12-04 TD1511-C 5% 已确认，播放前预览命令缺失

最新授权允许重装签名 `2026120315`、逐档试听，结束保留候选，不恢复 `2026120313`。复用[首窗安装命令](#td1511c-preview-preflight-20261204)和冻结产物，`--authorized` 换为本窗口授权。两次尝试都在主工作树 `artifacts/ota-usb-install/`，独立 `binding.json`、`result.json` 和 UART 原流如下。

| 尝试 | 执行目录 | 结果 |
| --- | --- | --- |
| 1 | `20261204-142745-880561-2026120315/` | RTS 前 `malformed field`。`app-before/before-uart.bin` 的 `[record-sample-data]` 行被 `[power] USB OK` 插入，SHA-256 `9549a7e70530db70895874c7c87ffa6f31a83c322b88db53a9d3fb506be04366`。无 ROM worker、无写入，令牌 `d70a3b44` 收到 `stopped`，COM5 关闭。 |
| 2 | `20261204-142808-984362-2026120315/` | 原样重跑通过。READY 回读、试启动、稳定 B `2026120315 trial=0 services=1` 和运行记录检查通过。RTC 读回 `2026-12-04 06:30:14 UTC`，无需校时，启动 ROM worker 至 RTC 核验 124.984 秒。安装后常亮有释放回执。 |

沿用[前窗试听命令](#td1511c-preview-retry-20261204)，`--install` 改为第 2 次成功目录，`--out` 改为 `artifacts/speaker-pr-b/attended-20261204-142808` 并绑定本窗授权。实机页 `http://127.0.0.1:59671/` 通过 `8765` 等待页、`operator-url.txt` 和 `progress.json` 发布。5% 的确认由协作页记录。对应 `events.jsonl` 显示先查询 `wf_ota status`，再发 `wf_audio preview`，没有 `wf_audio beep`。UART 偏移 1599 后立即得到 `wf_audio beep | status | stop`，没有预览状态，主机以 `No complete response before deadline` 停止升档。`uart.bin` SHA-256 为 `f2e2d488da3ede8957df4652409623eac536b1c2ebb03e237cf9d8ee82ab8ed3`。5%、15%、30%、50% 均未播放，响度、失真、屏闪、操作者复位观察和试听 VBAT 三点均未采得，最低提醒档未选。

离线核对 [Product 音频命令入口](../apps/product/src/product_audio.c#L288)，`wf_audio` 仅分派 `beep`、`status` 和 `stop`，`preview` 落到用法行。候选主镜像 SHA-256 与原清单一致，镜像含该用法行，缺少 `[audio-preview]` 和 `[audio-vbat]` 字符串。UART 无启动标记，常亮令牌 `f0037eef` 收到 `stopped`，`transport_closed` 与 `port_closed=true` 确认 COM5 关闭。按授权停在稳定 B `2026120315`，未二次擦写。等待页保留停止原因。

<a id="td1511c-0402-listening-20261205"></a>
## 2026-12-05 转接板纠正后 `2026120402` 四档试听

主控转达新窗口授权。操作者确认[转接板更正](#huangshan-heiyt-orientation-20261205)、三根跳线补通、USB 与电池同接、持续亮屏和喇叭固定。主机沿用 [#315 的安装参数](#td1511c-0402-wake-sync-20261205) 和冻结工具 `artifacts/usb-install-log-interleave/host-tools/result.json`。固定协作页收到安装就绪确认后，仅启动一次安装。UART 空行同步取得 `msh />`，首份快照通过，额外重读和安装重试均为零。

从稳定 B `2026120315` 安装到稳定 A `2026120402`，READY 回读、试启动、健康及运行记录保留通过。稳定回执 `trial=0 services=1`，保存代次 522 → 526，启动计数 173 → 175。RTC 从 2000 年初校至 `2026-12-05 07:58:57 UTC` 并读回，从 ROM worker 启动至 RTC 核对 125.404 秒。`result.json`、`app-before/`、`media/rx.bin` 和 `app-after/` 保存在本机 `artifacts/ota-usb-install/20261205-155650-873893-2026120402/`。

操作者用同一协作页逐档确认，5%、15%、30%、50% 各发送一次 `wf_audio beep <档位>`，每次短音 300 ms。四档结束均为 `end=1 active=0 pa_on_latch=0 fault=0`，序号 1 → 4，UART 无启动标记。以下电压为三次 `bat1` CH7 **VBAT** 有效读数，单位 mV。VSYS 未进行仪器测量。

| PCM 峰值 | 听感响度 | 清晰度 | 屏幕与复位观察 | 播放前／PCM 提交约 150 ms 后／关断后 VBAT |
| --- | --- | --- | --- | --- |
| 5% | 未听见 | 无法判断 | 画面正常 | 4164／4163／4163 |
| 15% | 偏轻 | 清晰 | 画面正常 | 4162／4163／4163 |
| 30% | 偏轻 | 清晰 | 画面正常 | 4164／4164／4163 |
| 50% | 合适 | 清晰 | 画面正常 | 4163／4163／4163 |

操作者选定 **30%** 为适合用作提醒的最低档。完整协作记录在 `artifacts/speaker-pr-b/attended-2026120402-20261205-155439-618929/`，包括 `result.json`、`events.jsonl` 和 14,005 B 的 `uart.bin`，SHA-256 `19d874b83ca50cdf2aa1855993e19c2501cb59a70eea100168cafd1f891388c3`。各档状态回读均确认稳定 A `2026120402`，安装后及四次试听的串口常亮令牌均有 `stopped` 回执，`port_closed=true`。末态保留候选，COM5 已关闭，未恢复日常版。

<a id="huangshan-heiyt-orientation-20261205"></a>
## 2026-12-05 heiyt 转接板方向纠正

用户查明此前转接板旋转 180° 插反。H2 丝印 21／22／27／28 的四个公共 GND 针落在官方 CN3 的 SPI、UART_RXD、KEY2 信号针上，把四根信号短接在一起。当时 USB 接入后手表显示充电异常，主机发出的 UART 同步空行未收到应答，设备仍能主动向主机输出日志。见[插反期间原流](#td1511c-0402-awake-retry-20261205)。

用户已按正确方向重插。**H2 丝印针号 = 31 − 官方 CN3 针号**，H2 21／22／27／28 分别落在官方 GND 10／9／4／3。三根杜邦线按下表补通，官方 6 脚对应 H2 P25。

| 官方 CN3 跳帽位 | 正确方向的 H2 丝印 |
| --- | --- |
| 5–6 | P26–P25 |
| 7–8 | P24–P23 |
| 11–12 | P20–P19 |

重插后用户确认表盘、触摸和 KEY1 正常，插 USB 时充电异常显示消失。新试听窗口开始前用户确认电池和板载 USB 均已接、持续亮屏已开。此记录针对现场这块转接板及其装配方向。PPK2 首轮测点仍按官方 CN3 编号，接入仪器前按计划断电复核导通和源侧、负载侧。[PPK2 计划与官方针号](../hardware/handoff/b-r2/ppk2-measurement.md#首轮使用-cn3-跳帽) · [转接板工程核对](#候选转接板不能按原工程认定可直插)

<a id="huangshan-ppk2-second-20261206"></a>
## 2026-12-06 黄山派 PPK2 对照、OTA 与同会话复测

用户授权在 PPK2 双 USB 供电下进行一次 3.90 V 源表冷启动。VOUT 接官方 CN3-6，GND 接转接板地，CN3-5 悬空，7–8、11–12 保留跳线，实物电池和手表 USB 拔除。沿用 [PPK2 采集工具草稿 #321](https://github.com/e-n-ye/wristflow/pull/321) 的 `0e1ac93` 和独立环境 `ppk2-api==0.9.2`。获授权的单次启动脚本先创建原流窗口再发输出开启命令。Nordic 指南列源表最大 600 mA，这次启动是单次现场授权。[Nordic 最大允许电流](https://docs.nordicsemi.com/r/bundle/ug_ppk2/page/ug/ppk/ppk_max_dut_current.html)

| 窗口 | 结果 |
|---|---|
| 单次冷启动 | 14:22:19 发送开启输出，前后 15 秒共 1,500,000 点，无检测到缺样。归档峰值约 1050 mA，只有 1 点达到 600 mA。峰值附近最高量程有两个原始 ADC 码连续为 2047，真实峰值无法定量。整段过 400 mA 的最长连续区间为 6 点（60 µs），未触发 100 ms 持续过流保护。协作页提示在手表上核对 `2026120402` 和测试条件，操作者点了继续。没有串口或照片回读，版本按推定处理。 |
| 旧版自然黑屏 | 稳定 60 秒后取得 360 秒、36,000,000 点。均值 **0.690038 mA**、峰值 29.250 mA、电荷 0.069004 mAh。未检测到计数缺口，主机与样本时差 8.32 ms，原流重解码的 SHA-256 与归档一致。脚本按预设 0.653–0.663 mA 条件于 14:32:05 停在 OTA 前，末状态为已发送开启输出，退出时未发关闭命令。 |
| OTA 前续段 | 操作者确认对照差异和手机就绪。14:36:55 重新打开采样口，模式仍是源表，3900 mV 为设定值。首秒均值 **0.000153 mA**，脚本在发出 OTA 操作提示前停止并释放端口。操作者反馈短按 KEY1 无响应或观察到掉电。未尝试第二次上电。 |

与 12/05 GUI 四个黑屏窗加权值 0.658443 mA 相比，本窗高 0.031595 mA（4.8%）。复用同一事件口径（1 mA 阈值、20 ms 合并，主脉冲峰值大于 5 mA 且净电荷 10–60 µC），主脉冲折算从 0.207001 mA 增至 0.235832 mA，本窗主脉冲间隔中位 104.91 ms。脉冲间平台从 0.445591 mA 变为 0.447845 mA。主脉冲周期与源码中的 BLE 广播周期相符，日间差异集中在脉冲电荷。绝对精度不能代替同机重复性，现有证据不足以判断差异由运行状态、USB 供电条件还是采集路径引起，也不足以确定 CH340 倒灌。工具保留原计划条件失败，归档完整性独立通过。源表复开前后缺少连续 VOUT 电压记录，无法定位负载何时及为何掉电。[Nordic 精度表](https://docs.nordicsemi.com/r/bundle/ug_ppk2/page/ug/ppk/ppk_measure_accuracy.html)

主工作树证据目录为 `artifacts/ppk2/huangshanpai/20261206-2026120501-smu-3900mV/`。`01-cold-start/` 与 `02-compare/` 保留原始 USB 块、分块索引、归档及统计，两个采集段的 `events.jsonl` 记录操作与停止，`analysis/comparison-summary.json` 保留同口径分析。旧版对照归档 SHA-256 为 `203e5380fd1f2cea50c32083dd1a5f37bb12508ec4abf3ba204a058778b4f4e8`。主机执行版本和计划在 `binding.json` 中。12/06 为释放 D 盘空间，经用户确认，已删除本目录（含 `baseline-continuous/` 与 `analysis/input-links/`）全部 `raw-usb.bin` 与 `.ppk2` 归档。保留各窗的 `summary.json`、`chunks.csv`、`events.jsonl`、`monitor.csv`、`result.json`、`binding.json` 和 `analysis/` 结果，以及上述哈希。波形已不能回看，也不能重新分析。

`2026120501` 的既有构建记录 `artifacts/product/20261205-185640-043/result.json` 为 `power_baseline`、`dev_usb_uart=false`、退出码 0。签名手机包 `WristFlow-2026120501.bin` 的 SHA-256 为 `20a12cc9281445c61d742312046bf5c66ca0073bdac09a83100db9c21aca6ec7`，与离线计划一致。上述首次采集在安装前停止。

### 同一串口会话续测

用户确认保留首次 0.690038 mA 对照作参考，当天不重测，并授权在相同双 USB 接法下额外冷启动一次。工具 [PR #321](https://github.com/e-n-ye/wristflow/pull/321) 的 `89ab5cd` 新增 `baseline-from-cold`，离线 23/23，通过单连接覆盖冷启动、人工确认、OTA、基线复测和长续航。真机原流在本机目录 `baseline-continuous/`，由一次 `run --builtin baseline-from-cold` 产生。

- `01-cold-start` 保存 15 秒、1,500,000 点。归档最高显示约 1361 mA，峰值附近最高量程有 ADC 码 2047，实际峰值无法定量。原流和归档的会话哈希一致，未触发持续过流保护。用户确认正常启动和旧版 `2026120402` 后进入 OTA 准备。
- `02-ota-baseline` 从手机操作提示之前开始采集，同一连接保留 160.2816 秒、16,028,160 点。均值 20.4194 mA、电荷 0.909126 mAh、峰值 515.447 mA，无检测到缺样，无样本达到 600 mA，原流回放哈希一致。操作者在手表确认 `2026120501` 成功提示和表盘。该窗验证此次手机 OTA 暖重启期间电流连续，未单独测 VBAT 电压。

`2026120501` 普通模式复测使用扩散表盘、手动亮度 50%、静止、BLE 未连接且广播，自动亮度、抬腕亮屏、AOD 关闭。七窗共 246,000,000 点，每窗均无检测到计数缺口，时钟偏差均在工具容差内。

| 状态 | 每窗均值（mA） | 时长加权均值（mA） |
|---|---|---:|
| 亮屏 60 秒 × 3 | 12.805010、12.779226、12.801056 | 12.795097 |
| 普通黑屏 6 分钟 × 3、20 分钟 × 1 | 0.685095、0.684794、0.684931、0.685140 | 0.685045 |
| 长续航黑屏 6 分钟 × 2 | 0.461028、0.460554 | 0.460791 |

普通黑屏与 12/05 GUI 四窗加权值相差 +0.026602 mA（+4.0%），相对 12/06 旧版脚本参考窗相差 −0.004993 mA。复用上述事件口径，基线主广播脉冲为 0.230683 mA，占普通黑屏均值约 34%，各窗的主脉冲间隔中位为 104.40–105.43 ms。平底为 0.448237 mA，接近当天旧版 0.447845 mA。在两版都无手表 USB 供电时，没有观察到可归因于开发开关关闭的平底下降。旧版仅一组脚本窗，且旧版与新版测量经历不同的上电窗口，不能将小差值单独归因于开关。

<a id="huangshan-ppk2-day-delta-20261206"></a>
**比 12/05 高 4% 的来源（12/06 分析会话）**。+0.0266 mA 中 +0.0237 mA（89%）来自广播脉冲，平底只差 +0.0026 mA（+0.6%），亮屏 12.724 → 12.795 mA 也只差 +0.56%。脉冲是整体平移：每次净电荷中位 20.0 → 21.4 µC，p10 19.4 → 20.8 µC，峰值中位 22.25 → 22.97 mA，每秒次数不变。新增扫描应答或连接尝试应表现为拖尾，这里不是。当天旧版同样偏高，旧版窗口在冷启动后约 3 分钟，12/05 各窗在 19–84 分钟，所以开关和上电时长都可排除。解码口径的影响也有限。按工具公式独立解包原流，复现归档均值到 6 位。黑屏约 95% 样本在量程 2，广播平台和亮屏都在量程 3。若量程 3 增益不一致，亮屏会同幅变化。关闭尖峰滤波只让黑屏升 1.5%，而且方向是变高。广播电荷升高的物理原因仍不能确定，候选为温度、天线附近摆放和 PPK2 供电条件，两天均未记录温度。12/05 GUI 原档不含量程位，不能用脚本重解同一窗口。

长续航两窗各 36,000,000 点，无检测到缺样。相对普通黑屏降低 0.224254 mA（32.7%），两窗中未见约 105 ms 的周期脉冲。原流中量程 3 占时从 1.19% 降到 0.03%，换档从每秒 71.5 次降到 3.2 次。事件筛选仅检出 3 个零散同量级事件，合计折算约 0.000048 mA。平底约 0.451807 mA，普通模式与长续航的平底相差约 0.0036 mA。模式对照和脉冲消失共同支持常态 BLE 广播约占 0.22–0.23 mA 的估计。12/05 由脉冲推算为 0.207 mA，日间浮动约 10%。剩余约 0.45 mA 平底的支路构成仍是假设，候选和最小核对实验见 [首批结果](../hardware/handoff/b-r2/ppk2-measurement.md#first-results-20261206)。

按 300 mAh 留 20%，可用 240 mAh（旧口径；12/06 起改为 [360 mAh](../hardware/handoff/b-r2/ppk2-measurement.md#battery-basis-20261206)，天数乘 1.5 换算）。用亮屏静止 12.795097 mA、普通黑屏 0.685045 mA 或长续航黑屏 0.460791 mA，按每天亮屏时长加权。长续航亮屏未测，沿用普通模式亮屏值。条件为黄山派开发板整板、3.90 V 源表、未接实电池、无心率、BLE 仅广播未连接。滑动、通知净电荷及 PPG 没有纳入测量。此表只作台架推算。

| 剖面 | 亮屏／日 | 日消耗（mAh） | 推算天数 | 12/05 GUI 推算天数 | 长续航日消耗（mAh） | 长续航天数 |
|---|---:|---:|---:|---:|---:|---:|
| 轻度 | 30 分钟 | 22.50 | 10.67 | 10.99 | 17.23 | 13.93 |
| 日常 | 45 分钟 | 25.52 | 9.40 | 9.66 | 20.31 | 11.82 |
| 重度 | 90 分钟 | 34.61 | 6.94 | 7.08 | 29.56 | 8.12 |

同会话结果为 11/11 窗有效、335,528,160 个归档样本。日志只记录一次元数据接管、一次采样开启、一次输出开启，无供电中断或持续过流停止。整段有一次 16 点的计数缺口，位置为 533,212,672，晚于最后一窗结束位置 533,202,688，已保留在窗外会话日志。分析脚本沿用首轮扫描器独立解包，每窗样本数及 `session.raw` 哈希与归档记录一致。

16:22 操作者确认退出长续航并选择当时页面的「保持源表输出开启」。程序未发送关闭输出命令，随后停止采样并释放串口。脚本退出前输出为开（`output_state=on_sent` 只表示发过开启命令）。操作者看到 PPK2 绿灯，随后用户实测短按 KEY1 不能亮屏，手表已无供电。

<a id="ppk2-release-power-loss-20261206"></a>
**释放串口后掉电，两次一致**。首次运行退出后新进程重开串口，首秒电流即近零；同会话结束时选择保持输出、释放串口后，手表同样断电。两次都没有发送关闭输出命令，操作者都看到 PPK2 绿灯，机理未查明，可能在关闭串口时或之后。采集工具的「保持源表输出开启」选项在释放串口后实际不能保持手表供电。后续测量若要不断电，必须让同一采集会话持续占用串口，否则接受重新冷启动。该现象发生在全部采集结束后，不影响已归档窗口。末次确认的固件为 `2026120501`，保持 PPK2 原接线。UI-3 性能对照需要手表 USB 和实物电池，另开现场窗口。

<a id="huangshan-ppk2-breakdown-20261206"></a>
## 2026-12-06 晚 黄山派整板功耗分解

接线与供电同上一节：3.90 V 源表接官方 CN3-6，CN3-5 悬空，7–8、11–12 保留跳线，无实物电池、无手表 USB，电机未接。18:44 起一次 `power-breakdown` 运行，同一采集进程和串口连接覆盖冷启动、`2026120501` 关机／KEY1 开机，以及手机 OTA 安装 `0640–0645`。28 窗共 706,817,632 点，完整性检查通过，窗内无缺样。冷启动归档峰值 1228 mA，量程饱和，真实峰值不能定量；过 400 mA 最长连续 60 µs。结束时释放串口，未发关闭输出命令，之后是否掉电未回读。

| 状态 | 实测均值（mA） |
|---|---:|
| Hibernate（关机） | 0.0961 |
| 普通黑屏 100 ms 广播（四次复测） | 0.6743–0.6868 |
| 关 U15 传感器支路 | 0.2970 |
| 关 U15、UART 高阻、长续航 | 0.0823 |
| 1.5 s 慢广播 | 0.4790 |
| Gadgetbridge 已连接黑屏（去掉一次 5 s 亮屏） | 0.6017 |
| AOD 居中时间／日期 | 9.620 |
| 亮屏静止／滑动 | 14.81／27.42 |
| 普通黑屏 3.70／3.90／4.15 V | 0.6773／0.6868／0.6918 |

U15 传感器支路约占普通黑屏的 0.377 mA，100 ms 广播约 0.21 mA，UART 两脚改高阻未分辨出贡献，剩余底电流约 0.09 mA。Hibernate 比最低运行态高 0.014 mA，原因未证。分项、不确定度、源码证据、台架续航和下一轮实验见[分解结果](../hardware/handoff/b-r2/ppk2-measurement.md#power-breakdown-results-20261206)。所有数据均为黄山派开发板整板、源表供电的台架结果。

<a id="td1511c-0402-awake-retry-20261205"></a>
## 2026-12-05 手动持续亮屏后再试，停在 RTS 前

主控转达同日新的试听授权。heiyt 转接板、CN3 三根杜邦线、原电池与板载 USB 保持原接法。用户准备通过手表 UI 保持亮屏，并在固定 `8765` 页确认安装就绪。沿用[前窗冻结工具、签名包和安装参数](#td1511c-0402-wake-sync-20261205)。本窗口授权同一命令在 RTS 前只读失败时最多重跑两次。实际执行两次，第一轮失败后按原命令重跑，第二轮完成关闭串口后按主控叫停，未执行第三轮。

| 尝试 | `artifacts/ota-usb-install/` 执行目录 | 行同步与原流 |
| --- | --- | --- |
| 1 | `20261205-152858-646937-2026120402/` | 收到 98 B，只有 ADC 和 `[power] USB OK` 状态。空行同步后无 `msh />`，SHA-256 `29d7c6d292517c2f2a1d8af134918f2fc88db738ae0fe42733f0d66b162210b4`。 |
| 2 | `20261205-152931-723944-2026120402/` | 收到 29 B，只有空行同步前的 `ch[7]voltage=41053;20546.48`，空行同步发出后零字节，SHA-256 `f1be34d141c0d5679df0c6073f85bdbee61c834a13e79feb48e119fba489001e`。 |

两次均记录 `serial_close_complete`，无 `wf_awake`、快照命令、ROM worker、RTS、写入、试启动或校时。12/04 的成功对照 `20261204-142808-984362-2026120315/app-before/` 在空行同步偏移 12 至 24 收到两个 `msh />`，随后才申请常亮。新窗可收到设备主动输出，但未见设备对主机空行的可辨认应答。该现象与主机至设备的 RXD 路径异常相符，原流无法确认转接板将 RXD 接地。证据分别保存在各目录的 `app-before/before-uart.bin`、`events.jsonl` 及 `job-before/sftool.log`。

末次明确读回仍为稳定 B `2026120315`，两次均未重新查询槽位、版本或 RTC。COM5 已关闭，本窗未申请串口常亮。四档均未进入试听，无操作者听感、屏幕观察、试音 VBAT 三点或最低档选择。`progress.json` 已标注用户叫停。

<a id="td1511c-0402-wake-sync-20261205"></a>
## 2026-12-05 `2026120402` 有线安装停在唤醒行同步

操作者在场并授权本窗口。原黄山派的 TD1511-C 喇叭本体绝缘固定，CN2 插头和线束固定。原电池经 heiyt 转接板供电，转接板与 CN3 引脚位置一一对应，三根杜邦线代替跳帽，补通 5–6、7–8、11–12。板载 USB 同接，电机空闲，本窗口未改接线。以上接线条件来自操作者确认。

从 `codex/speaker-volume-preview-linear@93b08fb` 使用 SDK Python 3.13.15 启动 `scripts/speaker_preview.py` 的合窗模式。`--package` 为 `artifacts/speaker-pr-b/release-2026120402/offline_install.bin`，`--build` 为 `artifacts/product/20261204-143951-662/result.json`，`--stable-package` 为 `artifacts/speaker-pr-b/release-2026120315/offline_install.bin`，`--host-tools` 为 `artifacts/usb-install-log-interleave/host-tools/result.json`，并传入 `--port COM5 --location 1-1.1` 和当次授权。工具 26 项哈希及离线计划通过。操作者在固定 `8765` 页确认安装，子进程参数与页面动作保存在 `artifacts/speaker-pr-b/attended-2026120402-20261205-152341-817744/events.jsonl`。

仅执行一次安装。CH340 身份和 USB 位置 `1-1.1` 匹配，Modem 握手禁用。等待页提示短按 KEY1 后，原流收到 `[product] wake event=KEY1` 和屏幕初始化、复亮日志，行同步窗口内未取得 `msh />`。安装器在申请临时常亮前以 `唤醒后未收到 MSH 提示符，未申请常亮` 停止，尚未发运行记录查询。此故障位于 #314 的快照重读入口之前，额外重读和安装重试均为零。

原始记录在 `artifacts/ota-usb-install/20261205-152418-182516-2026120402/`，包括 `result.json`、`job-before/sftool.log` 和 `app-before/`。`before-uart.bin` 1,335 B，SHA-256 `d836b208e3d84edf8cce5082f68ce1d08ba62231d4c4b432433b0c52e2ee42df`。事件日志确认 `serial_close_complete` 和 `transport_closed`，无临时常亮令牌，无 ROM worker、RTS、写入、试启动或校时。末次明确版本读回仍为此前稳定 B `2026120315`，本窗未重新读回槽位、版本或 RTC。5%、15%、30%、50% 均未进入试听，无各档观察、三点 VBAT 或最低提醒档选择。页面与 `progress.json` 保留停止状态，设备窗口结束。[分档试听](BOARD-RESOURCES.md#td1511c-preview-20261203)

<a id="td1511c-0402-preflight-20261204"></a>
## 2026-12-04 `2026120402` 有线安装前态中止

操作者在场，主控转达「授权，含重试」。设备为原黄山派 `COM5 / 1-1.1`，末次明确读回为稳定 B `2026120315`。用 SDK Python 3.13.15 启动 `scripts/speaker_preview.py`，固定协作页 `http://127.0.0.1:8765/`。主机调用 `ota_usb_install.py install`，传入签名包 `artifacts/speaker-pr-b/release-2026120402/offline_install.bin`、构建清单 `artifacts/product/20261204-143951-662/result.json`、稳定包 `artifacts/speaker-pr-b/release-2026120315/offline_install.bin`、主机工具 `artifacts/serial-wake-session/host-tools-line-sync/result.json` 以及 `--port COM5 --location 1-1.1 --allow-time-sync --authorized <当次授权>`。完整子进程参数在两个协作目录的 `events.jsonl` 中。

| 尝试 | 本机 `artifacts/ota-usb-install/` 执行目录 | 结果 |
| --- | --- | --- |
| 首次 | `20261204-144726-343730-2026120402/` | `Application before query failed`，`malformed field`。原流的运行记录十六进制行被 `[power] USB OK` 插入。`before-uart.bin` SHA-256 `91d468d52479924e32ea3d21e745183568887d97abc15e156f5279d9a16c8ee6`。常亮令牌 `7fb4cb74` 已释放，COM5 关闭。 |
| 第一次重试 | `20261204-144858-212876-2026120402/` | 按授权原样重跑安装命令，无需重复点安装确认。再次 `Application before query failed`，解码报告 `sample wire data`；原流可见 `[power]` 与运行记录输出交错。`before-uart.bin` SHA-256 `c4b737cfac85884dc6ca5352290f37fac1b5f57e7f07c06e3e864dbfc71634d0`。常亮令牌 `8f6aca37` 已释放，COM5 关闭。 |

两次原流均在各自的 `app-before/before-uart.bin`，解析栈在 `job-before/sftool.log`，均未启动 ROM worker，`ready_write_intent=false`、`ready_verified=false`。用户随后决定「先修吧」，终止本窗口，未执行第二次重试。两次协作证据分别在 `artifacts/speaker-pr-b/attended-2026120402-20261204-144707-480401/` 和 `artifacts/speaker-pr-b/attended-2026120402-20261204-144854-825588/`。等待页与 `progress.json` 已显示「本轮已由用户叫停，待修复安装前快照问题」。

本窗口未发 RTS、未写入、未复位或校时，四档均未播放，无试听 VBAT 或最低档选择。设备末态沿用最后一次回读的稳定 B `2026120315`，本窗口未重新读取槽位、版本和 RTC；两次传输均有关闭证据。安装前态快照修复等待另行安排，本窗口未实施修复。[候选构建](BUILD.md#td1511c-preview-build-20261204)

<a id="td1511c-huangshan-20261203"></a>
## 2026-12-03 黄山派 TD1511-C 接线

官方 V1.2 核心板 AUDIO 页标 U6 为 **NS4150B**。PCB 回读确认 CN2 1 脚为 `SPK_OUTN`，2 脚为 `SPK_OUTP`；喇叭跨接两个 BTL 输出，端子均与地分开。单只喇叭的红黑互换只改变电声相位。[官方 EDA 包出处](../hardware/handoff/b-r2/schematic/README.md) · [立创板卡音频接口](https://wiki.lckfb.com/zh-hans/hspi-sf32lb52/hardware/board.html#音频接口)

用户 12/03 补拍确认喇叭两针插头已插入核心板右侧 **SPK／CN2**，线束用胶带固定。照片中电池在左侧 BAT，USB 已接。12/03 用户确认 V1.1 是屏板丝印，核心板无版本号，U6 实装型号尚未由丝印核实。静态拉高 CTRL 是官方 V1.2 NS4150B 的使能方式；从低到高后保持的动作也与锁定 AW8155 模式 1 的单脉冲逻辑一致。[播放契约](BOARD-RESOURCES.md#td1511c-playback-20261203) · [喇叭结构实测](../mechanical/b-enclosure/2026-12-01/B-retainer-fastening/README.md#parts-observation-20261203)

<a id="td1511c-first-window-20261203"></a>
### PR-A 有线安装与首次短音

用户授权本轮上板且人在现场，确认 USB、电池、喇叭均已接好并固定。电机线脱落，电机回归不可测。完整主机 CTest 101/101 后，为 PR #293 的 `656d610` 构建签发 `2026120301`，正文 SHA-256 `7c77f516b8ff8318addd71daeb345c5443daf2f5f766c6f1b8584fbb6622d2df`，包 SHA-256 `1f611a77796692e107f312bd62800f720ad76e59b13ed73ef7c6e7b3d3653182`。签名包离线 `plan` 通过，COM5／`1-1.1` 与上次同端点。首个 `install` 使用旧工具清单，在主机输入哈希处拒绝且未进 ROM。改用已核验的 `artifacts/board-pin-table/wired-ab-host-lf/result.json` 后完成本轮唯一一次设备写入。[构建和主机结果](BUILD.md#td1511c-build-20261203) · [有线安装命令](OTA-PREPARATION.md#wired-ab-install-20261202)

`status` 回读从稳定 B `2026120206` 切到稳定 A `2026120301`，串口依次取得 `trial=1`、`handoff_intent=healthy saved_generation=372` 和最终 `slot=A release=2026120301 trial=0 services=1`。READY 回读、RTC 和运行记录保留核对均通过，写入至校时共 125.431 秒。原始报告在本机 `artifacts/ota-usb-install/20261203-142526-940765-2026120301/`，辅助日志在 `artifacts/speaker-pr-a/hardware/`。

同版首次提交 `wf_audio beep`。板端前态 `ready=1 active=0 pa_on_latch=0 fault=0 end=0`，结束回读 `active=0 pa_on_latch=0 fault=0 end=1`。临时常亮已释放，COM5 已关闭。原始串口及摘要在本机 `artifacts/speaker-pr-a/hardware/beep-01/`。操作者当时没留意，该窗只计板端回读。

用户确认就绪后，同版以相同参数补播一次。操作者靠近喇叭，清楚听到、偏轻（PCM 5%、固定低档，喇叭未装入腔体），无爆音或杂音，结束后立即安静。回读 `active=0 pa_on_latch=0 fault=0 end=1`，临时常亮已释放，COM5 已关闭。证据在本机 `artifacts/speaker-pr-a/hardware/beep-02/`。锁存回读只代表软件状态，输出功率、峰值电流和温升待仪测。

显式停止首窗黑屏时，串口在查固件状态阶段超时，只发出 `wf_ota status`，COM5 已关闭。操作者确认原本黑屏，短按 KEY1 后亮起。第二窗重新确认稳定 A `2026120301` 后申请短时常亮，播放中发出 `wf_audio stop`。立即回读 `active=1 pa_on_latch=0 fault=0 end=2`，随后 `active=0 pa_on_latch=0 fault=0 end=2`，该窗口内无重播。临时常亮已释放，COM5 已关闭。证据在本机 `artifacts/speaker-pr-a/hardware/stop-01/` 和 `stop-02/`。操作者无法分辨截短、停止后静默及爆音，按用户决定以板端关断和清理作为核心证据，本项结束。

用户报告安装 `2026120301` 后所有页面明显变慢，安装前没有同等程度的降帧。当前是同机主观反馈，FPS、CPU 及原因待对照。PR #293 暂停合并，本轮到显式停止为止，亮屏后的触摸和按键回归留待修复版。

<a id="td1511c-fps-fix-device-20261203"></a>
### PR-A 短音降帧修复复测 2026120304

原黄山派接 USB 和电池。操作者在场授权 RTS、写非活动槽、校时、一次低音量短音和一次自然息屏后的短按 KEY1。先用串口申请临时常亮。签名候选从 `2026120303` 稳定槽 A 安装到 `2026120304` 稳定槽 B，回执 `trial=0 services=1`。写入至校时共 124.781 秒，试启动、健康、RTC 和运行记录检查通过。安装原始报告归档于本机 `artifacts/speaker-pr-a/fps-fix/worktree-archives/wristflow-fps-293-fix.zip`，包内路径为 `artifacts/ota-usb-install/20261203-161316-725712-2026120304/result.json`。[构建和签名](BUILD.md#td1511c-fps-fix-20261203)

安装后 UART 一度无回执，经操作者另行同意并短按 KEY1 后，串口临时常亮回执成功。只触发一次 300 ms 短音，板端确认接受及清理 `end=1 active=0 pa_on_latch=0 fault=0`。短音前后 HCLK／MPI1／MPI2 均为 240／144／72 MHz、PM 均为 High Speed。操作者分别对照表盘横滑和单列菜单滚动，两组在短音前后都约 30 FPS，无明显卡顿。未提供 CPU 百分比。两份回读及 UART 在主目录 `artifacts/speaker-pr-a/fps-fix/` 的 `clock-before-beep-02/` 和 `beep-clock-2026120304/`。

常亮释放回执为 `stopped`。释放前 PM 记录 `allow=1 off=0 own_idle=1 sdk_idle=1`，累计 `enter=4 exit=4 deep_elapsed=4 deep_ticks=198776`。释放后的 45 秒采集未见息屏日志。其后操作者确认自然黑屏，约 10 秒后短按 KEY1，画面正常亮起。唤醒后 `wf_pm status` 与有界临时常亮申请都没有收到 UART 字节，故本次息屏的 PM 计数增量和唤醒后的 HCLK／MPI 回读仍缺。设备末次确认稳定槽 B，无已确认生效的临时常亮申请，串口已关闭。原始记录在同一目录下的 `sleep-before-key1/`、`after-key1/` 和 `after-key1-awake/`。

## 2026-11-21 带线启动的充电页修正版

原表经安卓签名包更新到稳定 B 2026112101。板载 USB 在 OTA 试启动和健康确认重启之间持续连接。操作者看到表盘两次出现、中间短暂黑屏及最终成功提醒；两次串口启动记录分别为同一 B 版 `trial=1` 和 `trial=0`。[充电展示验证与原始记录](CHARGING-UI.md#2026-11-21-带线启动与运行中插线)

## 2026-11-21 Product 2026112002 与串口常亮验收

原黄山派使用板载 USB 和原电池，安卓将签名包经 BLE 发送到手表。接收器启动时读到 4157 mV，安装后的串口记录为稳定 A、发布号 2026112002。用户看到升级成功提示。此供电条件下的串口亮屏及恢复结果见[现场记录](evidence/2026-11-21/serial-awake.md)。

## 2026-11-19 修正 boot 后 05 在 B 执行并自动回原 A

安卓发送一次 05，表端接收 1,480 块并提交。提交后 5.470 秒 B 版触摸驱动注册，随后存储恢复，操作者看到屏幕亮起。没有主机复位或串口命令介入，62.959 秒时原 A 版触摸驱动注册，原 CycleLog 存储恢复。独立读取 59 块，核对了 B 正文、槽尾签名、第 3 代 TRIED B 及第 4 代 STABLE A。核对后普通启动回原 A，已存运行记录无回退，显示、触摸、KEY1 正常。[构建、串口和物理读回证据](evidence/2026-11-19/ota-05-dma-finished.json)

## 2026-11-19 启动记录写完后 DMA1 第 2 通道仍启用

第 5 版诊断在同一次写调用前后各取一次样。选 B 和回 A 的写入均返回 128，两次写后 DMA 剩余计数均为 0，MPI2 DMAE、BUSY 均为 0，DMA1 第 2 通道 EN 均为 1。两次均在映射前被原有所有权检查拦住。恢复窗口完成 51 次写入、161 次独立读取，最终核回 3,112,960 字节。原 CycleLog 启动计数 55→56、保存代 237→238，记录无回退；表盘、触摸、KEY1 正常，临时常亮已关。[关键区范围、成对寄存器和现场确认](evidence/2026-11-19/ota-05-journal-dma.json)

## 2026-11-19 05 两次启动均停在 DMA 所有权检查

诊断 boot 先启动接收器，发送 05 后选择了 B，下一次启动选择了 A。两次都在进入映射前报告错误 A，当时 DMA1 第 2 通道的 EN 为 1；同窗进入接收器时为 0。板载 USB 已恢复现用 boot、稳定 A 记录和原 B，16 MiB 与窗前逐字节相同。原表盘启动计数 53→54，保存代 235→236，已存各场景时长无回退。操作者确认已关闭临时常亮，显示、触摸、KEY1 正常。[阶段帧、故障整片和恢复记录](evidence/2026-11-19/ota-05-handoff-device.json)

## 2026-11-19 05 已安装并写回稳定 A 记录，黑屏后有线恢复

05 的完整 B 槽与预期 SHA-256 相同，两份有效启动记录分别为 TRIED B 和 STABLE A。提交后黑屏，按键无法唤醒；串口仅收到两次 SFBL，未观测到两个 Product 的启动标记。随后由板载 USB 恢复稳定 A 记录和原 B，整片读回与发包前逐字节相同。原 A 启动后报告存储恢复，保存代 234→235，保存失败为 0，现场确认表盘、触摸及 KEY1 正常。[故障备份和救援验收](evidence/2026-11-19/ota-05-device.json)

## 2026-11-19 签名与正文拒绝的手机合窗验收

原黄山派入窗 4,169 mV，板载 USB 只读一次关键区。手机连续手选 03、04，03 在首包被拒，04 进度到 100% 后在 END 被拒。接收器在 04 结束约 120 秒后返回稳定 A，原程序报告设置和记录存储恢复。已存时长和各场景无回退，操作者确认临时常亮已关，显示、触摸和 KEY1 正常。[截图摘要、手机与串口记录](evidence/2026-11-19/ota-paired-device.json)

## 2026-11-19 第二次接收器启动与链接地址检查

同一接收器再次启动，串口、空中广播和手机连接均复现首次启动的地址。操作者确认从安卓选择 02，首包应答为错误 1、重传 0、完成 0。接收器约两分钟后返回原 A，CycleLog 保存失败为 0，操作者确认显示、触摸和 KEY1 正常。[原包、两端回执和返回记录](evidence/2026-11-19/ota-link-address-device.json)

## 2026-11-19 独立升级地址解决本机 Android 发现错误

更新原板接收器与绑定 boot 后，GAP 回读地址、Windows 空口地址和手机 DFU 连接地址一致，均不同于普通 Product。Android 找到预期数据特征，发送错板包 01，收到首包拒绝、重传 0、完成 0。板端没有启动安装，随后空闲返回原 CycleLog。入窗 4,167 mV，原记录未回退，操作者确认常亮关闭、屏触及 KEY1 正常。[写入读回、空口与手机回执](evidence/2026-11-19/ota-identity-device.json)

## 2026-11-19 手机在接收器活动期报 102，电脑发现完整升级属性

原表使用原 COM5 和电池，手机在接收器首次广播后约 32 秒请求连接，约 39 秒时报告 UUID 发现失败。板端 120.426 秒后才空闲复位。另开只读窗口，复位前 4,167 mV，保全快照、停充，核对 488 KiB 关键区。Windows 未缓存枚举实得思澈 Serial 服务、配置与数据特征，以及数据特征下的 CCCD。没有订阅通知、发送 OTA 命令或更换固件。原表返回，启动计数 47→48、保存代 227→228，已存记录未回退，用户确认常亮已关，显示、触摸和 KEY1 正常。[截图时序、属性表和读回](evidence/2026-11-19/ota-discovery-102.json)

## 2026-11-19 已首装原表的一次性接收器入口

原板 COM5、USB 和电池，入窗 4,168 mV，原程序停充回读通过。主机在官方 RAM 程序中读完 256 块，原始收发复核无有线 Flash 写入、无补读。与首装后的读回相比，原 A、B、boot、接收器和启动记录逐字节相同。一次性请求启动后收到两次广播成功回调，随后接收器空闲复位，原 CycleLog 报告存储和表盘布局恢复。本窗 UART 没有 OTA 请求应答，尚无手机首包拒绝的真机证据。[设备原流和软件回放](evidence/2026-11-19/ota-android-board-window.json)

按手机截图及电脑的本地时间，Android 在表回到原程序三分多钟后才开始 DFU 连接，报 UUID 发现失败（102）。单独补读原应用后态，保存代 225→226，无保存失败。操作者确认原表盘、触摸及 KEY1 正常，临时常亮关闭。

## 2026-11-19 首装后收到 OTA 广播，空闲自动返回原 A

原黄山派使用板载 CH340／COM5 和电池，复位前 4,168 mV，已确认停充。写后完整 16 MiB 读回与窗前备份加三处预期改动逐字节一致。Windows 从同一地址收到 118 份 `WristFlow OTA` 名称和 126 份思澈服务 UUID 广播。接收器报告空闲并复位，随后电脑收到原 Product 广播，串口报告原布局和存储恢复。操作者确认原 CycleLog、显示、触摸和 KEY1 正常，临时常亮已关。当前保留已装的普通 boot 和接收器，RTC 仍未校时。本次手机保持断开，使用板载串口与电脑蓝牙完成了验收。[真机快照与广播记录](evidence/2026-11-19/ota-receiver-first-install.json)

## 2026-11-18 原 A 签名启动通过

原 COM5、电池和 USB，复位前 4,165 mV。板载串口收到 275 个带构建标签和 CRC 的帧。按 32 位宽度恢复 HASH 状态后，新 boot 校验了原 A 的全部 3,055,760 字节及 RSA 签名，跳到 `0x1202baa1`。原 CycleLog 报告存储就绪，用户实看原表盘和触摸正常。中间快照启动计数 42→43、保存代 220→221，保全窗前及中间的 RAM 记录尾段。三处临时写入已按顺序恢复并读回，操作者再次确认原表盘、触摸和 KEY1 正常，临时常亮已关。[真机收发与对照](evidence/2026-11-18/ota-hash-resume.json)

## 2026-11-18 原 A 正文的双摘要实测

原板载 COM5、USB 和电池接好。快照电压 4,165 mV，保全 RAM 记录尾段 5.324 秒。对同一块 SRAM 的同批数据，80 字节清单的片上和 CPU SHA-256 相同，3,055,760 字节正文的两份摘要不同，CPU 结果与原版签名清单相同。三处固定写区均恢复并读回，设备操作 83.1 秒；原系统报告存储就绪，用户确认原表盘、触摸和 KEY1 正常，临时常亮关闭。[真机原流和版本](evidence/2026-11-18/ota-a-hash-diagnosis.json)

## 2026-11-18 普通 A 启动的三处诊断与恢复

原黄山派接原板载 CH340／COM5 和电池，手机断开。复位前读到 4,165 mV，停充后 REG01 为 `ac`。普通复位后从 PA19／1 Mbaud 收到 11 个带构建标签和 CRC 的阶段帧，已能观测到 A 被检查后选入恢复模式。再次进入 ROM，恢复 boot、签名扇区和首个启动记录扇区，分别读回。原 CycleLog 报告存储就绪和设置恢复。用户确认原表盘、触摸和 KEY1 正常，临时常亮关闭。设备操作耗时 82.8 秒，末次人工确认在聊天中收到。此窗只读指定范围，完整 16 MiB 对照来自此前的首装救援。[本轮证据](evidence/2026-11-18/ota-ordinary-a-trace.json)

## 2026-11-18 首装后两次黑屏与独立有线救援

原 COM5 完成首装和整片读回，原 A、B 及用户区保留。OTA 请求复位后 155 秒只见 `SFBL`。短按 KEY1 和另行授权的普通复位均未返回原表盘。使用首装同窗备份独立进入官方 RAM 程序，先恢复 boot，再恢复接收器区与启动记录区。复位前完整 16 MiB 与首装前逐字节相同，原程序随后报告恢复了布局和原有设置。运行记录保存代 216→217，无保存失败。用户确认常亮关闭、显示、触摸和 KEY1 正常。两次黑屏的停机位置未知，本轮未接逻辑分析仪，未进行手机传包。[收发与恢复证据](evidence/2026-11-18/ota-first-install-device.json)

## 2026-11-18 原板载 USB 分块读取整片 NOR

COM5／1-1.1，固定 USB 和电池。单次请求整片时主机 RX 少 1,244 字节，首装在第一条擦写命令前停止。改用 500 kbps 分块后，原 RAM 会话先取得 221 块，到主机时限后单独获准重开同一端口，接续 35 块。每块 64 KiB 的地址、长度和 CRC 均通过，整片及独立原 B 已落盘，A、B 完整摘要与原备份相同。返回后原 CycleLog 启动计数 39、保存代 216，RTC 仍为 2000 年。用户确认临时常亮已关，显示、触摸及 KEY1 正常。本轮沿用板载 CH340，未接逻辑分析仪。[真机收发和备份](evidence/2026-11-18/ota-first-install.json)

## 2026-11-18 B 探针实启及原 boot／B 有线恢复

原黄山派、原 CycleLog、BAT 和板载 COM5／1-1.1，用户在旁确认并单独授权。固定 006 探针的三帧均通过，映射后的实际 PC 为 `0x12020404`。再次进入 ROM 时映射三字为零。原 boot 64 KiB、B 首 4 KiB 顺序恢复，两次独立 64 KiB 读回均与窗前相同。正常返回原程序，运行记录未倒退，操作者确认常亮已关及屏触、KEY1 正常。RTC 显示 2000 年。两次计划入口、两次正常启动，无额外退出 RTS；该结果适用于本板本次固定探针。[实机证据](evidence/2026-11-18/ota-b-usb-execution.json)

## 2026-11-18 原板载 USB 的 500 kbps 原 boot 读回

原板仍运行 11/03 CycleLog，电池已接。首次绑定时原 COM5 缺席，枚举到的 COM7／1-1.4 未配置禁 Modem 握手，工具在开口前停止。用户将线的电脑端换回原口，COM5／1-1.1／禁握手 1 复核通过。整窗使用原板载 USB，未接逻辑分析仪。三次原 boot 读回均与封存原件相同，一次正常启动返回，无额外退出 RTS。实机设置与记录兼容性仍待真正升级验收。[原始证据摘要](evidence/2026-11-18/ota-usb-boot-readback.json)

## 2026-11-11 接收速率对照被载荷前协议与应用坏流阻断

用户在原聊天授权两档独立只读窗并确认原板原CycleLog、固定USB／BAT、人在旁和临时常亮，COM5／位置1-1.1／禁Modem握手1复核通过。1M窗在alias读取前因完整D0退出回包未消费导致应答错配停止，无boot载荷请求／Flash写擦；仅使用本窗一次退出RTS，用户确认原应用返回。单次只读补后态核boot34→35／saved202→203、已存总时长950212580→950213670ms及场景未倒退、保存失败0，415.412秒RAM尾段仅保全电脑；RTC仍2000年且不连续、未校时。

500K准备依次出现0B无响应、hex58／64和50／64字符坏流；全部在应用前态阶段停止，未执行第二次入口、切速或boot读取。中途D0修正仅经主机测试，本轮没有修正版ROM设备结果。原始超时／坏流保留，所有端点／租约关闭，用户最终确认临时常亮关闭、显示／触摸／KEY1正常；本轮设备操作结束，不追加尝试。故没有有效1M／500K样本对照，也没有降速修复结论。[本轮证据](evidence/2026-11-11/ota-boot-receive-rate-device.json)与[软件边界](OTA-PREPARATION.md#boot-receive-exit-boundary-20261111)分别记录。

## 2026-11-11 B执行前态缺字、FTAB12KiB通过及原boot短收停止

用户对`3f989a5`／metadata-guard001的固定B／boot安装、启动及顺序恢复新窗口明确授权，并在聊天确认原板原固件、USB／BAT固定、人在旁、显示触摸正常和临时常亮。COM5／位置1-1.1／禁Modem握手1及111项输入复核通过。第一次应用前态的样本39 token由`15844385246650118352`收到`158650118352`，少8位数字，解码拒绝；没有ROM请求、复位或写擦，原流保留、端点关闭。在同一尚未执行B／ROM动作的授权下重新取得完整前态，没有补推损坏token。

实际ROM窗口仅一次入口RTS／SYSRESETREQ，初始alias三字0、ready通过。15.513秒stub阶段先完整读取FTAB12KiB，CRC`d31e1907`及全部字节等于原备份；再读原boot64KiB时超时。原流仅65510/65536B，少26B，完整设备CRC`db7cf2d9`等于原64KiB，所收数据CRC`3df927a3`；可表示为原偏移19648起14B及29934起12B缺失，不证明物理丢字层。TX到boot读取命令截止，**无任何Flash擦写、B／boot安装、探针启动、第二入口或burn_reset**。本profile没有本次64KiB的Windows错误位，旧4KiB干净状态不能代替。[原流与独立核验](evidence/2026-11-11/ota-b-metadata-device-stop.json)。

主代理在确认失败后取消返回关口，原报告通用`Operator cancelled`标签保留；没有假确认原程序已返回。worker退出0／child退出1、无强杀，端点关闭。用户另授权一次100ms RTS及返回后只读核验；仅脉冲RTS、不发串口数据命令，用户确认原应用后的一次只读后态核得boot33→34、saved200→201，已存时长944685333→944686425ms及场景未倒退、保存失败0、CycleLog无活动。356.684秒RAM尾段只保全电脑。串口／租约关闭且复取通过；最终用户确认常亮已关、显示／触摸／KEY1正常。RTC仍2000年并重置，未校时，两次授权均已使用并关闭。

## 2026-11-11 FTAB单次4KiB完整读回与原程序返回

用户对`8c7b102`／只读observer002的新窗口明确授权。两次准备页超时均未启动worker或打开串口；随后用户在聊天确认设备准备，记录launcher只代为提交该准备事实，实际返回／末态由用户另行观察确认。原板原CycleLog、USB／BAT固定、COM5／CH340位置1-1.1及禁Modem握手1复核通过；只执行一次入口RTS／SYSRESETREQ及原stub，ready为CPUWAIT=1、已知UART→RAM DMA7，MPI2 alias三字全0。

stub阶段3.543秒，唯一FTAB读取为`0x12000000/4096B`；全部4096B等于原备份，SHA`2d32df11…`、原库与独立原流CRC均`b65a4fec`。Windows原生错误位前后均0，队列前RX0／TX0、后RX5／TX0；5B未读提示符随后在同口返回应答中保留。正常单发burn_reset／OK，无退出RTS、Flash写擦、boot／B安装或校时。[原流、窗口与独立核验](evidence/2026-11-11/ota-ftab-receive-device.json)。

返回确认页超时后按程序关口，没有重跑FTAB或复位。用户在聊天确认原应用返回、显示／触摸／KEY1正常并保持临时常亮后，补齐原授权内尚未执行的一次只读后态：boot32→33、saved198→199，已存时长941391105→941392195ms及各场景未倒退、保存失败0、CycleLog无活动；1088.267秒RAM尾段仅保全电脑。worker／child均退出0、无强杀，串口／租约关闭且复取通过。最终用户确认临时常亮关闭、显示／触摸／KEY1正常，本窗结束。

前态已为2000年01:30:44，后态同日零点、两份记录UTC均0；不是有效时间或保时证据，未校时。本次只证明同一4KiB的一次完整读取及驱动未报错，不能据此定位前窗少18B的原因或保证后续永不短收；B执行／映射后重入／原boot恢复仍没有设备结果。

## 2026-11-11 固定B执行在首次FTAB读取前置失败，独立复位返回

用户对`7897429`／writer006的固定B执行和原boot／B恢复窗口明确授权，并在协作页确认原板原CycleLog、USB／BAT固定、人在旁及临时常亮；COM5／CH340位置1-1.1、禁Modem握手1和原固件归档匹配。第一次入口RTS／SYSRESETREQ及原stub完成，初始MPI2 alias三字均0、CPUWAIT=1，仅已知UART→RAM DMA7启用。随后唯一FTAB4KiB读取在13.553秒stub阶段内报CRC等待超时；原流仅4078B载荷，完整CRC／OK尾段不能补足缺少的18B。TX截止于该读取命令，没有任何Flash擦写、B启动、第二入口或burn_reset。[原流、CRC和版本证据](evidence/2026-11-11/ota-b-execution-device.json)。

用户报告屏幕无法点亮并取消；原应用没有被重新启动，主机按无额外RTS守卫停止，worker退出0／child退出1、无强杀，串口及租约关闭。原程序不能因页面步骤“已完成”或资源关闭而算已返回。原流证明没有发出Flash变更命令，未做新的整片不变证明，也未取得B执行／原boot恢复或第二入口alias结果。

另获“授权这一次复位及返回后只读核验”后，只执行一次100ms RTS脉冲，不发任何串口数据命令；复用端点核验、PortLease、BoundedSerial和Windows Job，退出0、无强杀，资源关闭且租约复取通过。用户确认原程序返回、显示／触摸／KEY1正常并开临时常亮后，只读原流核得boot31→32、saved195→196，已存累计时长937033810→937034900ms及场景未倒退、保存失败0、CycleLog无活动。320.828秒RAM尾段仅保全电脑。RTC由2026年回2000年，未校时；最终用户确认临时常亮已关闭、显示／触摸／KEY1正常。两窗均已结束，不延续设备授权。

## 2026-11-10 B首4KiB候选写入、读回与原字节恢复

用户按`c990b93`／执行包004新确认原板原CycleLog、USB／BAT固定、人在旁及显示触摸正常，授权固定B扇区窗口。COM5／CH340位置1-1.1、禁Modem握手1、原固件归档及输入SHA均通过；协作页完成准备、返回和末态确认。本窗96.846秒，其中原stub阶段8.032秒；仅一次入口RTS／SYSRESETREQ、三次B首64KiB读取、候选及本窗原4096B各一次擦写，正常单发burn_reset，无退出RTS、boot写入、B执行或校时。[原始证据与独立核验](evidence/2026-11-10/ota-b-sector-device.json)保留执行来源、协议偏移、CRC和完整归档。

候选首4KiB逐字节相符，实际改变3921B；后60KiB保持。用本窗封存首4KiB恢复后，全部64KiB等于新鲜前态，SHA`8f65b59b…`；三块传输CRC及OK均独立重核。ready仍为CPUWAIT=1、仅已知DMA7 UART→RAM启用。这证明本次64KiB范围内的写入／恢复结果，不扩成整片NOR未变、物理擦除包络或全程总线排他证明。

原程序boot30→31，saved代178→179、总时长859228314→859229405ms，已存场景未倒退，保存失败0／活动fault0／累计fault仍3。152.145秒未持久RAM尾段仅在电脑，不能称全部运行时长无损。worker／child退出0、无强杀，串口关闭、租约释放且关闭后内核租约可重新取得；操作者确认关闭常亮、显示／触摸／KEY1正常。

前后日期均为`Sat Jan 1 00:00:00 2000`、记录UTC0；工具60秒容差把RTC一项标true，不构成有效时间或保时成功。页面“6/6／软件流程通过”及generic `hardware_verified=false`原样保留，由逐字节原流复核限定建立本次B硬件结论。RTC独立处理，不补整窗、不校时。该设备窗已关闭，本次授权不延续到boot／B启动或后续设备实验。

## 2026-11-10 固定RAM短窗与已关闭末态

检查点`2c5dafb`、主机包`ota-stub-geometry-build-20261110-002`，用户当次确认同板原CycleLog、USB／BAT固定及人在旁后授权。2.703秒stub会话执行一次入口RTS／SYSRESETREQ及单发burn_reset，未用退出RTS；没有NOR读取或Flash写擦。原始218次读取／872B逐字回核：B地址匹配MPI2句柄`0x2004203c`，容量16MiB、NOR字段／移位均0、sector命令27为`0x20`，表字节与固定stub相同；支持4KiB条件路径，未验证物理擦除。

ready仍为CPUWAIT=1、仅DMAC1通道7启用且UART RDR→RAM；本次UART对象选址错误，读取的是调试对象`0x20000ad8`，DMA指针0不能证明没有DMA。固定bin离线已区分RTOS对象`0x20042260`，软件修正／模拟单独记录，没有追加设备窗。

原程序返回，boot29→30／saved176→177，已存累计时长845329941→845331030ms、各场景未倒退，保存失败0／活动fault0／累计fault仍3；206.081秒RAM尾段仅保全电脑。worker／child退出0、无强杀、串口和租约关闭；操作者在协作页确认原程序返回、关闭临时常亮及显示／触摸／KEY1正常。RTC重置，主机未校时，保持用户决定的独立分项。[现场及原始流核验](evidence/2026-11-10/ota-stub-geometry-device.json)。本窗已结束，后续纠偏／交付指令不授权任何新设备动作。

## 2026-11-10 原版stub有限状态与NOR接收缺字

用户新确认原板原CycleLog固件、固定USB／BAT、人在旁、显示触摸正常及临时常亮，并授权原版stub零Flash写擦观测。检查点`dce2748`预检COM5／CH340位置1-1.1、disable_modem=1及原归档通过；首准备页120秒超时，worker未启动、串口未打开。用户要求立即重开并实际确认页面后，第二目录完成应用前态、一次主动入口RTS及一次SYSRESETREQ，运行固定原版stub。

ready实读PMR=4（CPUWAIT=1）／RSTR1=0；17个采样DMA仅DMAC1通道7启用，CCR=0x10AF、计数32362、源0x50084024（UART1 RDR）→0x2004396C（RAM）。这只是有限配置值，尚未绑定stub所有权或证明持续静止。唯一NOR请求在最后0x12FFC000块超时；原始流只有16777064B载荷、少152B，设备CRC=0x6B38D8A5与捕获CRC=0xCF4AD786不符，虽有完整CRC／OK尾文也不能作完整NOR。未开始第二份及after快照，未发burn_reset。

196.085秒后按当次授权仅用一次退出RTS，原程序返回；boot28→29、saved174→175，已存时长及场景未倒退、保存失败0／活动fault0／累计fault仍3，CycleLog无活动。571.213秒RAM尾段只保全电脑，子进程退出1／worker0，无强杀，串口与租约关闭。RTC回2000年；用户自行在手机连接中校时，主机未发送校时，并最终确认常亮已关、时间／显示／触摸／KEY1正常。前次已记录boot27到本窗前boot28的来源未知，不能归入本次复位。

用户引用“禁用modem流控”说明；本机该设置仍启用，此前已解决的开口自动复位与本窗显式RTS动作分开。已有软件reboot保时／RTS丢时证据保持，具体RTC电源轨未测；用户确认RTC本身不阻塞OTA。新主机缓冲包仅离线验证，未追加设备动作或固件更换。[实机证据](evidence/2026-11-10/ota-stub-observer-device.json)／[后续软件](evidence/2026-11-10/ota-stub-buffered-software.json)／[观测与缺件](OTA-PREPARATION.md#stub-observer-device-20261110)。

## 2026-11-09 独立调试释放与SP超时窗口

用户新确认原板原固件／USB与BAT接线固定／人在旁／屏触与临时常亮，并授权一次入口RTS、一次SYSRESETREQ及异常时最多一次退出RTS；主机执行`ab0a479`。本次只用一次入口RTS及一次SYSRESETREQ，取得新RESET／VCATCH／PC0x7D4、向量PC0x7D5／SP0x20001020／VTOR0。SP完整D2值也为0x20001020，但项目额外100ms共同期限在主机保存后拒收，因此首次快照与保持未完成；不是设备寄存器值错误。退出DEMCR清零读回、关闭调试ACK＋SFBL及独立DHCSR=0x05000000（HALT／DEBUG清零）、Exit单发成立，无退出RTS。主机63.601秒／父退出1／worker0，串口与租约关闭。

用户在页面确认原程序返回；boot26→27、saved170→171，已存时长及分场景未倒退、保存失败0／活动fault0／累计fault仍3，CycleLog无活动。193.872秒RAM尾段只保全到电脑；RTC回到2000年使steps暂invalid，原day20766／generation493／小时mask0x3fffff仍在。随后用户确认亮屏并独立授权单次校时；仅发送一次`wf_time 1794231231`，日期回读北京时间21:33:51，steps valid1／restored1及原日记录恢复、verified1／dirty0／failed0，串口关闭，无追加复位。用户在后续接续中明确确认临时常亮已关闭、时间／显示／触摸／KEY1正常，补齐本窗末态。未更换固件或发送Flash写擦命令。[设备证据](evidence/2026-11-09/ota-rom-release-device.json)／[独立校时](evidence/2026-11-09/ota-rom-release-clock-recovery.json)／[分窗接续决定](OTA-PREPARATION.md#rom-release-device-20261109)。

RTC的软件reboot保时／RTS丢时已有对照；Product启动不主动设2000，SDK初始化不写日期时间，首个11/09窗口未SYSRESETREQ已丢时。证据指向RTS关联供电复位，但具体RTC电源轨与本板开关未测；当前USB＋BAT接线固定，不能以旧USB-only无电池解释。用户接受正确原流与分窗证据继续OTA，暂不重复零Flash整窗，不把供电排障扩大为映射前置。

## 2026-11-09 HCPU ROM截停与退出回包异常

用户新授权同板同固件／固定USB与BAT／人在旁的零Flash写入窗口，执行源码`99a3eca`。准备首窗超时无设备动作；用户确认临时常亮后新开窗口，一次入口RTS、一次SYSRESETREQ和reset-catch后两端观测符合ROM向量：PC=`0x7D4`／向量`0x7D5`、SP=`0x20001020`、VTOR0，新RESET及VCATCH／HALT／DEBUG成立并保持2.962秒，未在内部复位后补halt。只证明本次HCPU ROM入口截停，不证明LCPU／DMA静止或真实坏boot救援。

退出已清DEMCR并读回0；关闭调试DHCSR写后收到完整D3 ACK，紧跟`SFBL\n`令解析失败，没有DHCSR后读或Exit。工具按当次授权仅用一次退出RTS后关口，原程序返回；boot25→26、saved168→169，已存时长未倒退，保存失败0／活动fault0、累计fault仍3，CycleLog无活动。343.072秒RAM尾段只保全到电脑。RTC回到2000年，演练两项错误独立保留，父退出1／worker0、主机资源及租约关闭。

用户另行授权单次校时；第一条只读日期无响应，未发送校时即关口。用户重新点亮并开启临时常亮后，新窗单发校时／读回通过，北京时间11/09 19:23:57、steps valid1／restored1及原日记录恢复；原应用preferences GC59ms后alarm保存成功，原日志保留。最终用户确认常亮已关、时间／显示／触摸／KEY1正常，主机会话全部关闭，无固件更换或Flash写擦命令。[现场证据](evidence/2026-11-09/ota-rom-capture-exit.json)／[捕获与退出边界](OTA-PREPARATION.md#rom-capture-exit-20261109)。

## 2026-11-09 ROM入口演练与校时恢复

用户当次确认同板同固件、USB／BAT接线固定、人在旁及屏触正常，授权一次入口RTS／内部SYSRESETREQ和异常时最多一次退出RTS，零Flash写入。首准备页未确认超时，无设备动作；用户确认可操作后新开窗口，绑定11/03原构建归档与COM5。一次入口RTS后取得`SFBL\n`，主机守卫在首次Enter发送前停止；未执行内部SYSRESETREQ、调试halt或ROM上下文观测，无故障boot救援通过结论。清理只发一次Exit并关口，无追加RTS或重试；程序已返回，主机资源／租约关闭。

前后完整记录为boot24→25、saved代166→167，已存总时长及分场景未倒退，保存失败0／活动fault0、累计fault仍3，CycleLog无活动；复位前71.786秒RAM尾段仅保全到电脑。RTC回到2000年令原演练退出1，不能解释此前14→23未知重启来源。

用户确认临时常亮已关、显示／触摸／KEY1正常，并独立授权单次校时及回验。`wf_time 1794220209`仅发送一次，UTC／步数回读通过，北京时间11/09 18:30:09、steps valid1／restored1、原day20766／generation490及小时mask恢复，串口关闭。没有更换固件或发送Flash写擦／追加复位命令；原演练失败保留。[现场证据](evidence/2026-11-09/ota-rom-rescue-device-attempt.json)／[入口阻断及后续边界](OTA-PREPARATION.md#rom-rescue-device-attempt-20261109)。

## 2026-11-08 ROM双备份与校时恢复

用户新确认同板同固件、USB／BAT接线固定、人在旁、屏触正常，授权一次ROM复位及双NOR备份。绑定11/03归档与COM5／CH340位置1-1.1，先保全boot23／saved代次159、保存失败0／活动fault0及20:11.105的RAM尾段。单个sftool进程读取两份完整16MiB，用时709.366秒、退出0、逐字节及SHA一致；设备boot／main／FTAB与原归档对应字节哈希一致，无Flash写擦命令。正常旧boot下ROM读取可用，不等于坏boot强制救援已验。

读取期间用户报告KEY1无法唤醒，此时原应用暂停；返回程序后boot24／saved代次160，持久记录未倒退且保存失败0／活动fault0。RTC回到2000年，使原流程失败并关口，原始失败保持。用户另行授权后仅单次校时并读回北京时间21:54:12，随后只读runtime仍boot24、UTC有效、保存失败0／活动fault0。最终用户确认显示、触摸、KEY1、时间正常且临时常亮已关；主机会话全部关闭，无追加复位／烧录。此ROM窗口不定位此前未知重启根因。

完整双备份、原始前后记录、独立校时及执行源码共57文件ZIP已逐成员读回；本机`artifacts/ota-rom-backup-20261108.zip`，SHA`26a8f156…`。[本轮证据](evidence/2026-11-08/ota-rom-backup-device.json)及[OTA专题](OTA-PREPARATION.md#rom-backup-device-20261108)区分备份、RTC恢复、人工末态与后续部署门槛。

## 2026-11-08 长期待机后的运行记录保全

用户确认11/03后未重新刷固件、设备长期待机；本轮原USB串口连接、接线固定且人在旁，显示／触摸正常并开启临时常亮后授权只读导出。主机核11/03 CycleLog构建`20261103-115740-843`的源码／产物ZIP及原三镜像传输记录，绑定main`10560604…`；COM5／CH340位置1-1.1、禁Modem握手1重核通过，不把当前已重编的Product产物冒充板上版本。

runtime快照token`11473780485207420299`的原UART17345B与解码JSON／manifest及样本CRC通过；记录时间为北京时间19:19:00。boot23、generation156、累计记录744934259ms（8天14:55:34.259），比11/03末次快照新增436125887ms（5天1:08:45.887），其中OFF场景占新增99.79%；这是跨启动的软件场景记录，不是完整墙钟、物理睡眠、电流或续航证明。当前boot已记录1733372ms，最近同boot持久检查点为1092ms，未持久尾段1732280ms已复制电脑，没有发保存或记录控制命令。

保存尝试／成功／失败为134／134／0，当前known0x18／mask0；累计fault3（11/03为1）不表明已知重启根因。64项变化触发环形样本跨度407462ms，56项ADC有效、8项无效均原样保留；不能重建完整五天曲线。另一次`wf_cycle status`显示state0／session0、没有活动采集；没有mount、probe、init、arm或重读旧文件，既有已归档实验文件保持原证据。

用户补充确实观察到时间重置，猜测触摸或其他接触可能导致短路／掉电。事实与猜测分别保存：boot由14增至23与重启观察相容，触发条件尚未复现，供电与软件复位等原因未定位；保存失败0不能排除瞬时掉电。两次主机会话各开／关一次，共12条只读命令，无复位／校时／PM或器件控制／Flash工具。用户最终确认临时常亮关闭、显示／触摸／时间正常。原始流、摘要与工具28文件ZIP已逐项读回，[精简证据](evidence/2026-11-08/runtime-preservation.json)及本机`artifacts/runtime-preserve-20261108.zip`保全；未做ROM全片备份或OTA实验，旧低压窗口不恢复。

## 2026-11-07 原版固定方式补充（用户确认）

用户根据装配视频截图确认原模型固定结构用于屏幕板，原版装配不使用主板背面外伸的金色铜柱；并允许设计由壳体替代这些外伸柱的方案。两板之间原支承及FPC继续保留。后续CAD不再把外伸柱7.34mm当必须占位，以下早期“保留金色柱／职责未知”仅为当时快照，以本段为准。未实际拆柱、改接线或操作设备；现板V1.1孔距、原盖接触Z和承力仍未实配确认。[A0 CAD研究](WEARABLE-PREPARATION.md#cad-a0-20261107)不提升任何腕戴／充电验收阶段。

## 2026-11-07 电池厂家公差与背面位置补证（资料及草图）

用户转交LP902030商品参数图，长32±2／宽20±1／厚9±1mm，500mAh、约9.5g。布局对图中所标本体按上限34×21×10mm，保留11/03当前单体厚8.92mm；图注明带封装尺寸略大，线长／线径以实物为准，故不是完整安装包络或电池安全证明。背面正照已取得：顶部印制天线、中央模组、下部CN3与跳帽、左USB／BAT、右按键／SPK和四角铜柱；只确认相对功能区，不从照片推毫米坐标。全景可见BAT接线及胶带包覆段，不能确认接续质量或当前供电／固件状态，旧11/03设备快照不冒充今日连续性。

[布局草图与条件厚度](WEARABLE-PREPARATION.md#layout-draft-20261107)按中央独立电池托架、下部喇叭、喇叭侧边壳体固定电机初筛；原壳配准／局部元件高度未知，未决定后盖深度。仅电池＋喇叭本体并排34×41.2mm，加侧置电机的该排列零间隙约40.2×41.2mm，不能当原壳内腔可装。所有照片仅本机保存，[精简证据](evidence/2026-11-07/wearable-layout-draft.json)记录来源；主代理未操作设备、打印／采购，铜柱和佩戴／充电门槛保持。以下11/03段落为当时资料快照，已补齐项以本节为准。

同日后续用户提供中央模组侧照，估计厚约2mm；记录为目测，基准／误差和是否包含整个贴装叠层未确认，不从照片读毫米。若电池覆盖区最高点确为主板背面上方2mm且可下沉托架，主体＋该凸高＋电池的估算和为现单体22.24mm／电池上限23.32mm，未含托架、绝缘、间隙及后盖。铜柱顶端承托情景不变；正式确定托架前需核整个电池投影区，现有全局电子凸高4.78mm及保守草图不由该估计覆盖，无新硬件操作或安全放行。

同日[预建模结构评审](WEARABLE-PREPARATION.md#structure-review-20261107)从原STL识别外角壳盖定位与内部梯形四孔柱两套结构（窄／宽排距22.375／30.755、排距30.309mm）；原始顶点抽查相符，但未配准实物PCB／铜柱，孔柱作用及主板背面Z仍未知。建议保留前框界面作为参考、设计独立托盘与可拆后附件舱，优先在CAD比较电机／喇叭错层及后盖局部外扩两案；本轮按用户要求停在需要3D装配与模型修改处。现有实物支承／FPC／铜柱未拆，未生成打印定稿、启动设备或提升腕戴／充电阶段；模型4.704mm高差仍不等于电池净空。

## 2026-11-03 喇叭结构基准与用户板屏实测反馈

用户补电机商品图：直径10mm／厚2.7mm／约1g，额定3–3.7V、68–110mA；无公差／启动上限及背胶／焊点包络实测。随后以四色侧照报告并确认：玻璃最外表面至主板背面板面A=11.32mm，至最高电子元件16.10mm，至金色铜柱末端18.66mm；两PCB相对板面净距4.84mm。由差值算电子元件凸高4.78mm、铜柱凸高7.34mm，均非独立测量；当前保留铜柱的B=7.34mm、T=18.66mm。电池厚更新8.92mm，覆盖此前约9mm反馈。量具型号／准确度、重复性及测量时供电状态未报告；不能由小数位认定精度或由照片认定断电。

本轮结构尺寸基准选微雪SKU27859／8Ω 2W Speaker (B)：厂家尺寸图30±0.2×20±0.2mm、工作高度6.8±0.3mm，刚性本体上限30.2×20.2×7.1mm；固定／出线另留。现板SPK接头配对、声音／功耗／温升未验、未采购。官方V1.2配置及模组图仅作参考；[专题](WEARABLE-PREPARATION.md#dimension-baseline-20261103)和[证据](evidence/2026-11-03/wearable-dimension-baseline.json)区分来源。主板后叠电池时，主体加电池的理想下限20.24mm，不能当成品厚度。仍需背面正照与电池完整长宽／出线包络才能排三个器件；不拆铜柱或挤压电池取得薄度。主代理无设备操作，用户测量反馈不复活原供电／固件窗口，也不提升试戴／充电阶段。

## 2026-11-03 模型文件与电池厚度补证（离线）

用户提供STL压缩包、`黄山派打印.3mf`，并报告现电池最大厚度接近0.9cm（约9mm）；更新此前只有型号推断的状态，仍为近似反馈，固定／出线完整包络未独立测量。3MF确认毫米单位、6件与STL相符、100%缩放、P1S／0.4喷嘴／PETG／0.08层高／2墙／15%／树状支撑，未执行切片或打印。主壳＋底盖保留原坐标的外廓约41.60×48.02×16.00mm，含按钮宽约43.31mm，未含屏幕玻璃／表带。

底盖中央内面到最高螺柱顶面的模型高差约4.70mm；若核心板由柱顶定位，9mm电池不能按评论图原样叠放合盖，还未计元件／绝缘／余量。缺实际板屏安装坐标，不能认定确定干涉量或直接按差值加深。建议原版只作空壳／无电仿形适配样件，真实电池不压入；表带照片支持滑入连接头，但尺寸组／防脱未闭合。详见[几何证据](evidence/2026-11-03/wearable-model-inspection.json)及[本地模型检查](WEARABLE-PREPARATION.md#local-model-20261103)。源文件／内附照片不公开再分发，设备供电／版本和关闭窗口保持。

## 2026-11-03 外壳与实物补充（资料轮）

用户报告现板V1.1；这是新实物口述，核心板／屏幕板各自丝印、充电IC和相对官方V1.2工程的装配差异仍未分别核实，不覆盖旧图纸的适用边界。新增电池正面图可辨902030／3.7V和约20×30mm正面，9mm厚度仅为型号惯例推断；保护板／封边／出线最大包络和尺寸公差仍待实测。沿用原ZCLP500身份，不把图片当实物保护／容量或温度证据。

用户另给社区装配照片：电池上叠主板、长条喇叭在后盖内侧，电池标签约3.8V／0.70Wh，非本机500mAh尺寸证据；不能由照片认定电池固定／绝缘／合盖不受压。模型页浏览器核到PETG／0.08mm／2墙／15%及底M2×9、侧M1.7×10；下载入口需登录，未取得几何文件。用户还需表带，喇叭以壳内提醒优先。完整[调查与分级门槛](WEARABLE-PREPARATION.md)保留待核表带槽、SPK接口及电池净空；本轮无打印／采购、硬件操作或新增测量，下节设备末态保持。

## 2026-11-03 经验电量曲线新版本

用户授权将已拟合曲线上板，并明确充放电共表、充电暂作粗估；新确认同一黄山派屏／原ZCLP500／固定接线、原电脑USB、显示触摸正常及临时常亮。临下载旧runtime boot13／代次118／3722mV／旧3%／充电中／保存失败0／活动fault0，RAM尾段966,784ms已在电脑保全；下载只恢复持久检查点，未将主机尾段说成设备无损续计。

新CycleLog候选`10560604…`三镜像write＋verify成功，不改SDK／分区／充电寄存器参数，无FS probe／init／format或新ARM。用户页面3.73V／约61%／充电中；只读snapshot RTC真实、无需校时，0步／检查点358 verified clean，腕／自动光感关闭保持。新runtime boot14／代次119，末3729mV／61%／充电中，保存失败0／活动fault0。首次快照串口sample行损坏，保留失败原文；新nonce完整快照校验通过，不补字符。

短暂纯电池页，用户报告3.65V／51%，回USB3.72V／约60%；有效BAT记录11条跨度47.750秒，3662→3647mV／53→51%，充电末3722mV／60%，boot14不变、保存失败0／活动fault0。首个BAT模式新鲜样本后20条实际输入在当前C重放，估算有效性／百分比全部匹配；不把9个百分点跳变解释成短时充入9%容量。6次实际RecordedSession均已关闭，用户确认自然息屏／KEY唤醒、显示触摸时间正常、无保存失败，临时常亮关闭、USB保持连接及新版保留。这里只验映射接入和交互，未测充电精度／电流／容量／真实停流／正常待机；无新低压实验。[本轮证据](evidence/2026-11-03/battery-usable-curve.json)，实际活动仍回STATUS。

## 2026-11-02 独立低压终点与完整文件回读

session2026110202留下2299行／147,136B，完整导出及整文件CRC`018b6592`通过，1个START／2251样本／47事件，没有END。2237个有效BAT样本覆盖3时15分41.639秒，最大样本间隔6秒；2229个手电筒样本。末条为设备缓存北京时间22:33:46／raw3240mV／ADC年龄204ms／BAT／手电筒100，此前约58秒3277→3240mV。用户确认查看3.44V／0%后返回手电筒，随后不能点亮，具体黑屏时间未知；回USB后显示触摸恢复，后见3.55V。用户接受整机可用终点已满足，约3.3V作为系统下限参考；该条不是精确失败时刻或电芯耗尽证据。LDO解释尚无本窗同步电源轨测量。[结束证据](evidence/2026-11-02/low-voltage-end.json)。

前两次export及首次recover、逐行export先后因串口缺字／回执与电压日志交错而停止；原始UART保留。prefix扫描file=prefix147,136B／damaged_tail0；最终仅只读页有限重读30次，前后manifest一致、逐行及整文件CRC通过，未补字符。数据文件已全取回，不把传输失败写成数据丢失；无END后的失效过程仍未知。层级根因未定位，单次减到1行仍见缺字。电脑端新增显式分页及有限重读，无固件重编／下载／重启／校时／format／充电参数改变。

恢复后runtime boot13（准备时12）／代次109／保存失败0／活动fault0、旧累计fault1；支持曾发生重启，不确定电源或复位原因。最新3652mV／充电中，RAM尾段1,368,030ms已保存在主机，不称已写入Flash；RTC只读合法，7步／检查点343 verified clean、腕／光感偏好关闭。11次本轮前后UART窗口均关闭；用户最终确认常亮关闭、显示／触摸／时间正常、无保存失败，AOD已恢复或未改，保持USB回充，测试版保留。

## 2026-11-02 独立低压候选与循环交接

用户选择包含OFF每约5秒记录，在手电筒后反复开启20分钟临时常亮：正常到期可KEY唤醒就续一轮，物理KEY不能点亮立即回USB；仪器暂不在手边，不以电芯耗尽为目标。新确认同板屏／原电池与接线、USB／常亮且未自行重启重刷；旧boot11／代次101／保存失败0／活动fault0、RAM尾段65,302ms已导出。候选`7721eac2…`三镜像write＋verify，用户确认显示／触摸正常及页面3.78V；startup RTC正常未校时，boot12／代次102／保存失败0／活动fault0，最新3788mV／充电中。只mount已有FS，不probe／init／format，不改SDK／分区／充电参数。

会话2026110202／`cycle-78c3fcfa.bin`显式arm-low，在USB保持连接时先自然OFF20秒、KEY唤醒并设置20分钟常亮，用户确认交互。读回ARMED2／low1／inhibit0、accepted=saved42／queued=dropped0，13样本中5个新鲜OFF、28事件，常亮剩余1,193,706ms；只有该资格通过才允许关口后拔线。操作者19:17:33确认拔USB与手电筒白屏、19:18:14确认循环及及时回USB。7次实际采集均关闭，主机准备退出；这是有限资格和人工交接，尚无全程RUNNING／物理终点／END导出结论。[本轮证据](evidence/2026-11-02/low-voltage-lab.json)。

新模式不按3.6V／退出手电筒／ADC陈旧主动压黑，持MCU IDLE、逐条sync以支持OFF记录，增加实验负载；不是正常待机或容量测量。最后ADC／KEY事件／提交可能早于真实失效，不能把最后一条冒充失败瞬间。若为OFF核验临时关闭AOD，结束时恢复原值；后续实际状态只见STATUS。

## 2026-11-02 3.6V LOW结果与USB黑屏恢复

本轮session2026110201以LOW2正常结束，2540行162,560B／CRC`19e55e49`完整导出、accepted=saved2540且queued=dropped0。START软件FULL100／4166mV；2538个有效新鲜BAT手电筒100样本覆盖3时31分25秒，raw4142→3601mV，END新鲜3600mV／旧2%。END设备缓存时间18:08:01；用户未观察准确黑屏时间，发现后KEY不能点亮，回USB等15秒仍黑。UART仍活、inhibit1、runtime充电中；源码可达guard／OFF无电源PG缓存的循环依赖，与现象一致，不能仅据黑屏认定整板掉电／电池耗尽。[结束证据](evidence/2026-11-02/cycle-low-end.json)。

用户明确许可单次SDK reboot；完整cycle与新鲜runtime已先保全，受限工具只发送一次并捕获单次正常Product启动。用户确认屏幕触摸恢复、充电中；仅mount已有FS，再导同session162,560B与前逐字节一致，SHA`739ffb1d…`。boot10→11，runtime按旧saved累计247,467,091ms精确恢复，原RAM尾段1,388,474ms仅在主机保留；末代次100／保存失败0／活动fault0、7步／检查点339 clean、RTC只读正常。10次实际UART采集全关闭，无刷机／校时／probe／init／format／参数改变。用户最终确认显示／触摸／时间正常、无保存失败、常亮关闭，测试版保留；软件恢复缺陷仍未修复。

后续用户将目标明确为整机可用终点，而非电芯耗尽：先手电筒逼近3.3V以下，再实体KEY检查亮屏、可亮则普通亮屏待机直到不能点亮。可调源约3.3V旧观察不补成连续运行／保存或电芯下限验证；当前测量仪器不在手边。用户准备拔USB避免多回充，已告知串口关闭、可拔后普通自然息屏等待，不开启手电筒／新测试。现版仍3.6V主动压黑且OFF采样有限，新独立低压模式尚未实施／上板；已回充的尾段不能当原连续放电，实际进度只回STATUS。

## 2026-11-02 FULL完整放电新窗口交接

用户另开今天完整放电窗口，确认同板屏／原ZCLP500／接线固定、能及时回充、固件与启动连续性保持。先因98%／充电中只读导出runtime：44条有效电压4166～4168mV；无实测电流，不据此确认恒压收尾。随后用户确认已充满、USB／常亮6秒及显示触摸正常；新快照boot10／代次92／保存失败0／活动fault0，最新100%／FULL／4165mV。复用候选`10086d00…`的完整构建归档和原三镜像传输记录，SDK／分区／充电参数保持，不重刷／重启／校时／mount／初始化。

新session`2026110201`单发ARM并回读ARMED2／accepted=saved1／queued=dropped0；沿用既有挂载，按新命名规则`cycle-78c3fcf9.bin`创建，旧文件不覆盖。协作页先关串口，操作者本地14:36:39确认拔USB／手电筒白屏、14:37:12确认交接说明。5次实际UART采集均关闭，准备进程退出；这里只证明持久起点和人工准备，不证明全程RUNNING或完整放电。白屏自行关闭须及时回USB，读显式session的LOW／末raw≤3600mV及完整保存结果；其他停止也会黑屏，不能视作整机关机。中途退出查看电量同样结束会话，重进不续录。[本轮证据](evidence/2026-11-02/cycle-full-handoff.json)；活动项只见STATUS。

## 2026-11-01 晚间提前回连及首次退出记录

用户下班前要求提前回USB，确认先退出手电筒等待10秒再回连、设备正常。匹配session2026110104回读DONE5／LOAD4、850行54,400B／CRC`1e6e0b19`完整导出，saved=accepted850／queued=dropped0；末raw3903mV、旧50%，未到3.6V。随后用户说明早先为查看电量退出过又重进；runtime事件对应23:07:19首次退出及23／35／48秒切换，cycle在首次退出就关闭，之后重进不会自动续记。[完整证据](evidence/2026-11-01/cycle-early-end.json)／[补充尾段范围](BATTERY-ESTIMATE.md#cycle-early-end-20261101)。

已保存runtime仅能补充23:07:48／23:20:39两个端点及23:35:08～23:39:49的64条尾部观测（含USB回连，其中10条为BAT手电筒），不能还原整个07～36分连续曲线。旧短测1728B／smoke448B逐字节保持；末boot10／代次87／保存失败0／旧faults1／活动fault0、0步／检查点318 clean。6次只读采集全关闭，无重刷／初始化／校时或控制STOP。用户确认显示／触摸／时间正常且无保存失败，临时常亮关闭；测试版保留，本窗口结束。真实LOW／低压保存及功耗仍未验。

## 2026-11-01 新会话候选与完整放电交接

用户要求短测正常后继续完整放电、后续保留测试版，并授权必要单次校时。新刷前普通显示／触摸正常、USB／原电池／FULL／常亮再次确认；最新boot9／代次83／保存失败0／旧faults1／活动fault0尾段已保全。候选`10086d00…`三镜像write＋verify后用户确认正常／FULL／常亮；一次UTC同步读回13:52:39UTC，仅mount既有FS，无probe／init／format。新版下旧短测1728B及smoke448B均重导逐字节一致。[本轮证据](evidence/2026-11-01/cycle-sessions.json)。

新session2026110104的START回读accepted=saved1、queued=dropped0后关串口；操作者于本地21:56:45确认拔USB／手电筒白屏，21:57:32确认停止表现与及时回USB说明。新文件`cycle-78c3fc98.bin`，7次本轮UART采集全关闭。交接事实不证明全程RUNNING、LOW或完整曲线，低压断载／保存与掉电／功耗仍未验；白屏自行关闭后及时回USB查原因。后续不例行恢复普通版，实际当前状态只见STATUS。

## 2026-11-01 纯电池手电筒120秒短窗

同板屏／原ZCLP500／固定接线且在旁，USB及页面已充满已确认；复用CycleLog候选`eef7981b…`三镜像write＋verify，已有FS仅mount，无probe／init。协作页人工确认拔USB与手电筒白屏、程序计时120.013s、人工先退出负载再回USB；25个BAT／100亮度样本覆盖120,048ms，raw4156→4125mV。session2026110103以LOAD4结束，27行1728B／CRC`954dea72`完整保存导出、无丢弃／积压；旧smoke448B逐字节保留。START是软件FULL100／4165mV，UTC无效，非物理停流或容量依据。[完整证据](evidence/2026-11-01/cycle-short.json)／[解释边界](BATTERY-ESTIMATE.md#cycle-short-20261101)。

首mount主机采集被10秒外层期限误杀，后续status遇驱动拒绝访问，新只读窗READY确认挂载，无重发初始化。用户提出后续不刷普通版时，本次恢复已启动并完成；普通`91e68338…`回读boot9／代次83／保存失败0，旧faults1／活动fault0及偏好保留，RTC2000未校时。后续按用户要求保留测试版。真实3.6V断载／保存、3.4V准入及整轮放电仍未验；自动黑屏也可由异常触发，看到白屏自行关闭后及时接USB查原因，不视作整机关机。

## 2026-11-01 完整cycle日志首次写擦与USB上板

用户授权同板屏／原电池＋电脑USB／固定接线且在旁、候选`eef7981b…`：保全旧记录→刷诊断→首4KiB擦除／256B编程读回／恢复空白→全4MiB确认FF后显式初始化`[0x129A0000,0x12DA0000)`→USB30秒smoke与导出→一次SDK reboot后只mount重读→普通恢复及必要校时。不以代码／BLE／settings为测试目标，无整片擦除或裸Flash／scfg命令；SDK单次操作无硬截止限制已告知。[完整证据](evidence/2026-11-01/cycle-log.json)／[解释边界](BATTERY-ESTIMATE.md#cycle-log-20261101)。

候选三镜像write＋verify、probe及一次init成功；首smoke资格result-6拒绝，关口后用户唤醒常亮6秒，新窗session20261101为7条／448B、30,006ms、saved7／dropped0／LIMIT，raw4165–4166mV／percent98。全部flashlight=false／USB valid good，UTC2000原值但valid0；只支持USB采样／持久化，不是FULL／手电筒放电。CRC`c0647547`，单次SDK reboot后不format重挂，第二次导出448B完全一致。FS区和smoke文件保留，未创建正式cycle文件或启动整轮放电。

普通`91e68338…`三镜像恢复成功；首startup零字节且未校时，用户唤醒常亮后新窗单次校真实UTC并回读，boot7／代次80／保存失败0，0步／检查点315 verified clean、腕／光感关闭偏好保持。旧faults1等累计保留；刷机恢复只取检查点、RAM尾段在电脑，不称无损。15会话各开关一次，用户确认常亮关闭、自然OFF约5秒／KEY1、显示／触摸／时间／偏好正常，无保存失败提示，设备窗口结束。

用户确认本版新鲜raw≤3.6V实验停止；3.4V仅后续分段低压验证目标，验证前不启用。真实低压保存／3.6V断载、3.4V准入、物理掉电／功耗及寿命仍未验，结束后及时回充，不以黑屏当整机断电；原充电参数保持。

## 2026-11-01 FS_REGION读取及普通记录器恢复

用户新确认同板屏／原电池＋电脑USB／固定接线且在旁，上次SDK重启后未再重启或重刷，授权记录保全→诊断下载→单命令双遍扫描→普通恢复。COM5 CH340位置1-1.1、禁Modem流控1与完整构建归档重验。诊断`056710fb…`和恢复普通`2655b930…`均三镜像write＋verify成功，SDK／分区不变，本轮未重编固件。候选4MiB两遍各读满／全FF、CRC`7d5b6975`、各1024ms、guard0；SDK返回ID`0018400b`／16MiB／dual0／erase alignment4096。上述为读取及SDK元数据，不提升为所有权、实体容量或实擦除几何验证，也未格式化或擦写FS_REGION。[原始证据索引](evidence/2026-11-01/fs-region-hardware.json)／[解释边界](BATTERY-ESTIMATE.md#fs-region-hardware-20261101)。

两次下载后RTC均回2000；初次单次校时用于诊断启动，普通恢复只读发现再归零后，用户另行授权补一次校时并读回，总计两次，不能宣称下载保时。旧版前RAM尾段已导出，普通boot4／代次75／自动记录及保存失败0；恢复种子比前saved多1,800,005ms，较新周期检查点仅作间隔推断，不称无损恢复。0步／检查点313 verified clean、腕／光感关闭偏好保持。用户最终确认临时常亮关闭、自然息屏约5秒及KEY1唤醒、显示／触摸／时间／偏好正常，无保存失败提示；七会话全关闭，本轮设备动作结束。完整放电日志、低电停止、功耗及续航未验，未启动放电。

## 2026-11-01 完整放电观测前置与新增通用参数图

用户选择首轮固定手电筒、实际亮度100，目标是从软件FULL起点观察到较低电量、导出时间／电压／旧百分比并再拟合；本轮未启动实验。新图为中顺芯ZONCELL通用技术参数：放电截止2.75V/串、最低储存3.7V/串并要求低于储存值及时充电；连续放电0.5C（10℃以下0.1C）、最大放电1C（10℃以下0.2C），充电4.2V/串，最大充电0.5C（20℃以下0.2C），并注明保护板／特殊系列按更小或单体参数。原图已按字节保全于本机忽略目录`artifacts/battery-cycle-preflight-20261101-001/battery-parameters-generic.jpg`，SHA及路径见[前置证据](evidence/2026-11-01/battery-cycle-preflight.json)。品牌与标签一致，但图未标明ZCLP500或实际保护板的精确切断／恢复条件，不提升为本机电气验证。

既有BAT可调源约3.3V按键不能点亮屏幕的现象继续保留，不能当整板掉电或电芯下限，也不能据黑屏认定停止耗电。首轮结束条件须在本机可稳定记录／保存的范围内确定并留余量，2.75V不直接作为目标；显示10%仅旧算法输出。先补完整日志及存储准入，低电段结束后及时回充，不以低电状态存放。不改现有充电参数，不新增采样／唤醒或硬件动作；SDK／分区／固件保持。

## 2026-11-01 单次SDK重启的检查点恢复补验

用户明确授权只做一次普通SDK reboot的记录恢复，确认同板屏／原电池＋电脑USB／固定接线且在旁，刷新常亮后进行前快照。原普通`0fc781bf…`及SDK／分区保持，不编译或下载、不拉RTS、不拔电池、不发save／RTC／PM／传感器控制。新电脑端适配先9项主机与模拟通过、独立审阅无阻断，16份工具／测试源码ZIP保全读回；首轮主机测试在C:临时目录写progress原子替换遇WinError5，日志保留，测试改用仓库artifacts后通过，底层锁原因未定位。

前runtime boot2／saved代次69／累计159,656,294ms，RAM累计161,091,663ms、尾段1,435,369ms；已完整导出并告知尾段约23分55秒未落Flash。一次`reboot`后被动采集20秒，6,090B含一次Product storage启动，storage／layout restore=yes、亮度50、diffusion表盘、呼吸1分钟，闹钟恢复4条。用户确认启动正常后才重新开启常亮并用原工具读后态，五会话各开／关1次，无控制重发。

后runtime boot3／代次70／累计159,749,240ms、本次记录92,946ms，两者差159,656,294ms精确匹配旧saved；自动记录／新启动检查点／保存失败0及场景非负检查通过。旧payload成功67、重启前RAM68、重启后RAM68符合写入前计数与本次保存；步数0／检查点311 restored verified clean、腕requested0／光感enabled0保持。旧故障累计1仍保留，known／mask在新boot重置而非已证指南针恢复。

启动先报告RTC=in range，随后直接捕获`[ble] phone time UTC=1793520923 result=0`。主机无校时命令，设备发生手机自动校时，因此本次不能认证无校时的精确保时，也不能归因前24小时的3次校时。用户确认最终显示／触摸／走时及偏好正常、无保存失败提示，全部关口后不再设备动作。支持这次SDK重启从已保存位置恢复；导出尾段未进入种子，前快照到重启间还有未观测时间，不能把23分55秒当精确总损失。非产品保存／停服务／失败反馈闭环、非真实关机或物理掉电试验。[证据](evidence/2026-11-01/runtime-reboot.json)。

## 2026-11-01 超过24小时同版记录回读（含保留发现）

用户准备好同板屏／原电池＋当前电脑USB的只读回读，报告期间未充电、未断电／重启，未手动改时间；曾打开指南针但校准失败。沿用普通`0fc781bf…`，先完整runtime导出，再读取RTC／steps／wrist／light／PM，因fault_mask2补一次指南针缓存。三会话各开／关1次，无复位／校时／PM／传感器／记录控制，不启动自检或校准；已有构建／源码ZIP／SDK锁及端点按原入口复核，未编译或下载。

对照10月31日OFF末次导出，记录累计增加86,564,555ms＝24小时2分44.555秒，主机开口间隔86,564.482秒，boot2保持；generation27→67、成功26→66、周期保存25→65、失败0、当前尾段195,470ms。当前RTC回执合法，今日0步／检查点309 verified clean，腕／自动亮度仍为测试时关闭状态，用户确认显示／触摸／走时正常、无保存失败提示。只支持本窗的运行／保存及读取证据，不认证计步精度或实际休眠电流。

指南针故障累计0→1、mask0→2；当前缓存停用／valid0／selftest0／fault0／cleanup0，属于没有后续健康证明的保留位，不断言当前硬件损坏或已恢复。clock_revision1→4支持3次服务校时尝试，来源／结果未能由8事件尾环定位；手机同步为源码入口之一，不归咎于用户手动改时。24小时记录和保存进展通过，但严格整机无新增故障条件不满足。[本窗证据](evidence/2026-11-01/runtime-24h.json)。

接USB前最近有效BAT样本14:42:28为3976mV／64%；USB充电14:44:32为4043mV／70%，14:45:36为4063mV／79%。用户随后看到89%，未追加设备读取，因此无该瞬间的电压样本。只保留电压估算跳升，不称为真实充入25%或容量／续航校准。所有串口已关闭，固件和记录保留，后续动作只回STATUS及新授权。

## 2026-10-31 手电筒及OFF各15分钟闭环

用户新确认同一黄山派＋屏幕、原电池＋电脑USB、固定接线且人在旁，昨晚以来未重启／断电／重刷，允许剩余手电筒和OFF各15分钟；保留测试设置。原普通`0fc781bf…`继续运行，无下载／复位／校时。准备缓存和手电筒长期前态已取得：boot2、generation26、failures0、fault_mask0；昨天session1冻结RAM已逐值比对并保全，随后单次启动今天session2，关闭串口后按页面拔USB。

手电筒程序计时900.0024秒，长期手电筒计数增加910,005ms、ON增加96,653ms（含准备／回连），五项记录检查通过，boot2／generation26保持、保存失败未增，RAM尾段1,285,968ms。session2已EXPIRED／186条完整导出；offset100坏页原字节保留，冻结身份复核后一次只读重取成功。亮度请求／确认均100，辅助BAT电压4120→4050mV，不解释为耗电量或SOC精度。

OFF程序计时900.0042秒，OFF累计增加905,896ms，ON增加74,532ms、DIM5,000ms、UNKNOWN6ms（含准备／回连）；五项检查通过。boot2保持、自然保存1次，generation26→27，当前成功26／失败0、周期保存25、尾段269,074ms。session3 EXPIRED／18条完整导出；OFF首尾辅助电压4100→4095mV是亮屏／KEY1唤醒观测，不是息屏曲线或物理DEEP证明。9次会话均有transport_closed，程序退出0，用户页面确认设备正常、无保存失败提示并保留设置；不再追加设备动作，不推测临时常亮手动关闭。记录器持续运行；本轮不证明24小时稳定性、掉电恢复、SOC精度、功耗或续航。[本窗证据](evidence/2026-10-31/runtime-scenes.json)，活动项回STATUS。

## 2026-10-30 普通亮屏15分钟完成后暂停

同板屏／原电池＋电脑USB／固定接线且人在旁、未重刷获新确认，用户允许三组各15分钟。普通组亮度请求／确认50、关闭自动亮度／腕／AOD并开启勿扰；关口后拔USB，程序计时900.0106秒，回连后B1 session1 EXPIRED／183条完整导出，长期前后快照同boot2、ON累计差978,763ms、无新增／活动故障或保存失败。4157→4143mV仅辅助电压观察，计数差含准备／回连；不作为SOC、耗电或精确隔离时长验证。

随后手电筒准备的旧RAM保护读取被后台电源日志混行打断，严格拒收并关口，尚未发第二次start；手电筒／OFF计时都未开始。用户要求今天结束、明天继续，并选择保留当前测试设置、确认设备正常；不再追加任何设备命令，不推测临时常亮手动关闭状态。所有真实采集端口已关闭，第一次RAM诊断到期且数据已存盘，长期记录器和同版普通固件保留，无下载／重启／校时。[暂停证据](evidence/2026-10-30/runtime-scenes.json)；当前软件修正及明日唯一下一步见STATUS。

## 2026-10-30 记录器同版KEY1被动流与末态回读

用户新确认同板屏／原电池＋电脑USB／固定接线且人在旁、未重刷普通`0fc781bf…`。自然息屏后先打开COM5再提示一次KEY1，约30秒被动收到1,358B含KEY1／PM／screen on，无发送命令；用户确认显示、触摸、时间正常。随后重新开启临时常亮，单次时间查询、一次完整记录导出及末态缓存均通过。本窗无下载／复位／校时／PM或记录控制，SDK、固件和接线不变。

记录器boot2保持、generation3→5，当前保存成功4／失败0、周期保存3／启动保存1，已保存位置和RAM尾段分开校验；0步／检查点266 verified clean、腕及自动亮度健康。用户最终确认临时常亮关闭、显示／触摸／时间正常且无保存失败提示，端口／租约已关，保留当前固件及记录，设备窗口结束。[补验证据](evidence/2026-10-30/runtime-uart-wake.json)／[专题](BATTERY-ESTIMATE.md#runtime-uart-wake-20261030)。

下方旧零字节失败及原始字节继续保留；这次TX及命令回读成功不证明已定位或修复旧原因。首版短窗／末态缺口已补齐，受控场景、24小时以上稳定性、掉电恢复、精确长睡计时、功耗和续航仍未验；活动顺序回STATUS。

## 2026-10-30 最小记录器短窗与UART末态缺口

同板屏／原电池＋电脑USB／固定接线且人在旁先后获确认。普通`feea9383…`和另获授权修复版`0fc781bf…`各三镜像write＋verify通过，未扫描容量或改写分区。首版串口格式化失败后保留原UART；修复版startup在用户唤醒后完成必要单次校时，旧0步／检查点264 verified clean、腕及自动亮度正常。完整记录导出显示boot2／generation3、恢复有效检查点、启动和周期保存各1、失败0；这是本窗有限证据，不代表长期可靠性。

用户确认自然OFF约30秒／KEY1后显示、触摸、时间正常，但末态导出0字节超时。本次接续重新确认现场和亮屏，新nonce导出及独立show_date仍各0字节；COM5 CH340位置1-1.1／禁Modem流控1重验匹配，主机写出命令，无接收字节，资源均关闭。未作复位、再次烧录、校时或记录控制；不能仅由零字节认定息屏、记录器保存失败或具体串口根因。

用户最终确认时间继续走、触摸正常、无保存失败提示，临时常亮已关闭。保留板上修复普通固件及记录，本轮设备动作结束；末态缓存和长测尚未验收。[短窗证据](evidence/2026-10-30/runtime-recorder-hardware.json)／[记录器专题](BATTERY-ESTIMATE.md#runtime-recorder-20261030)，活动顺序只回[STATUS](STATUS.md#current)。

## 2026-10-29 8KiB修正版容量读取成功

新现场同板屏／原电池＋电脑USB／固定接线且人在旁再次确认，允许修正版一次扫描及普通恢复。板前普通`a11b5b74…`回读0步／检查点241 verified clean、腕与自动亮度启用。归档诊断`0cfa7942…`三镜像write＋verify成功，startup回执完整、RTC未需重写；唯一扫描读满16KiB、实际8192B×2／guard0，coherent1，无未知／CRC错误／重复／额外有效键。

现场live2015B／stale5585B／物理擦除尾8752B，其中sector0完整EMPTY8176B、sector1 USING尾576B；总header32B。仅表明空间／元数据前置通过，首个545B对象预计触发SDK GC，写入及故障恢复仍须后续验证。mode4／raw0不用于复位原因分类，复制报告1ms不是功耗／通用延迟结论；[证据](evidence/2026-10-29/storage-8k-hardware.json)。

随后归档普通`0bc211f9…`三镜像write＋verify恢复，RTC／缓存完整回读且未需校时，0步／检查点241 verified clean、腕／自动亮度正常。用户确认临时常亮关闭、自然息屏约5秒／KEY1、显示／触摸／时间与偏好正常；端口／租约已关，设备窗口结束。没有新增固件编译、记录器或长期稳定性／续航结论，原4KiB拒绝证据继续保留。

## 2026-10-29 设置分区诊断失败与普通版恢复

用户新确认同板屏、原电池＋电脑USB、固定接线且人在旁，授权一次诊断下载／容量扫描／普通版恢复及必要单次校时。COM5／CH340位置1-1.1、禁Modem流控1、两版完整源码／产物ZIP和三镜像DryRun已核。首次板前查询0字节超时且关口，用户唤醒并临时常亮后新窗口取得当天0步／代次236 verified clean、腕／自动亮度开启。

诊断BIN`552779f5…`三镜像write＋verify退出0；RTC2000后单次校真实UTC并读回，同日0步及代次236恢复。唯一一次`wf_storage scan`完整返回`mode=4 raw=00000000`、`bytes=0 calls=0`、`result=2 complete=0 coherent=0`，即适配前置条件不满足，未复制分区；主机严格报失败并关闭资源，未重发、未修复／GC，也未获得真实sector余量。mode/raw只作SDK缓存原值，不据此分类复位原因。

随后按约恢复普通BIN`a11b5b74…`，三镜像write＋verify退出0；RTC2000后单次校时读回，0步／代次236 verified clean，腕requested／armed／owned均1、自动亮度enabled／active／valid均1且fault0。用户确认关闭临时常亮、自然息屏约5秒／KEY1唤醒、显示／触摸／时间／偏好正常，设备动作结束。两版归档与Flash绑定复核通过；[精简证据](evidence/2026-10-29/storage-metadata-hardware.json)保留失败回执及恢复，不把正常恢复写成容量诊断通过。

## 2026-10-29 全部小时图显示验收与普通版恢复

用户重新确认同板屏、原电池＋电脑USB、固定接线且人在旁，授权烧录及必要校时。板前普通`4c4ac661…`的date／steps／wrist／light回执取得，0步／代次234 verified clean、腕与自动亮度启用。诊断`a97a864b…`三镜像write＋verify成功，RTC2000后单次真实UTC校正并读回，恢复同日0步及代次234。

十张新增小时图和10点171×141缩略图均获人工确认：首窗确认八张后，11点status原字节`start`缺`st`，严格拒收并匹配停止；第二窗初始status零字节、未启动视图且关口。用户说明屏幕一直亮着；独立快照完整，原因仍未知。仅电脑端增加新会话接续和回执1→3秒等待，未盲重发控制或修补原字节；第三窗补11／12／缩略图通过。匹配stop／末次active0 pending0、端口和租约已关；不把流程passed扩为UART完全可靠。物理60秒到期、帧时／CPU／功耗未测。

普通Product`a74592d3…`三镜像write＋verify恢复，ELF无资源探针。普通版startup完整取得RTC／步数／腕／光感回执，按授权单次校真实UTC并读回，0步／代次234 verified clean、腕／自动亮度健康；用户最终确认关闭临时常亮、自然息屏约5秒／KEY1唤醒、显示／触摸／时间及偏好正常。设备动作结束。[精简证据](evidence/2026-10-29/all-hour-ezip.json)保留两次失败、完整绑定与归档；长期记录本轮仅规划。

## 2026-10-28 三图EZIP与常用字库显示验收

27日晚用户确认同板屏／原电池＋电脑USB／接线固定且人在旁，授权本轮下载及必要校时。板前10步／day20753／检查点194 verified clean、抬腕和自动亮度开启，地磁探针停止；第一次实际只读窗无字节，重新唤醒后的完整快照已保存并关口。诊断Product`16a6c8cd…`三镜像write＋verify成功，RTC2000后单次校真实UTC并读回。此时本地已跨28日，day20754总0与前日10步分开，不宣称同日持久化验收。

六步协作页先模拟后实机；用户确认1点／7点／未知图完整与切图，以及通知常用字、ASCII／标点、三个BMP外二级字与缺字占位。四窗在60秒内匹配停止，active0／pending0，端口和租约关闭；UART一条touch buffer overwrite警告，无assert或冷启动标记，不能扩成全机无故障。未逐字验6500字，未实测帧率／负载／电流／续航或自动60秒到期。

随后普通Product`4c4ac661…`三镜像write＋verify成功，ELF不含资源诊断实现。用户最终确认临时常亮关闭、自然息屏约5秒、KEY1唤醒、显示／触摸／时间正常及抬腕／自动亮度偏好保持。普通版启动回读两窗均无字节超时、未发送校时、资源已关闭；人工观察与未完成的RTC／缓存回读明确分开，不继续设备动作。下次新窗口先唤醒并做一次date／steps／wrist／light快照。[精简证据](evidence/2026-10-28/resource-display-hardware.json)保存构建／下载／归档及失败指纹。

## 2026-10-27 指南针板端候选观察

用户明确暂不发issue、先上板，并确认同板屏／原电池＋电脑USB／松线固定且人在旁。新版Product`810c96eb…`三镜像write＋verify成功，SDK锁／端口CH340 COM5位置1-1.1及禁Modem流控1、retained钩子／DryRun先核；旧586源码／29产物完整ZIP已复核保留。首次只读回执超时后用户唤醒常亮，前读今天0／native48／检查点182 clean；新版RTC2000校真实UTC读回，0／native0／代次183 clean及腕开启恢复，无额外RTS或普通reboot。

静止短窗9帧／drop0验证实际库输出；首六面因用户边缘理解有误取消，重做210帧／drop0支持acc轴，并得出mag候选。首旋转27帧后误触离页，用户确认；UART没有串口断开错误，记录CANCELLED及地磁停止，已读回／关口。最终重开旋转窗226帧／drop0，可靠RAM参数更新一次，freeze后86帧质量等级3；同帧校正磁场模长波动明显收窄，数值与未知项见[专题](COMPASS.md#device-probe-20261027)。这不是磁北／倾斜精度或持久化验证，日常页面仍未校准XY。

用户完成末态确认，所有探针停止、端口／租约关闭；末次完整只读缓存腕／自动亮度健康、日常指南针合法活动、worker6KiB栈水印21%、堆最大105,364B。计步10／已保存8／代次184 dirty1，非走步精度测试；后续查询无完整回执且已关闭，不宣称保存完成或判定超时原因。来源、命令、失败和本机原始日志见[精简证据](evidence/2026-10-27/compass-device-probe.json)。本轮动作到此结束，不追加设备试验。

## 2026-10-26 瞬态恢复版下载与电池走动验收

用户新确认同板屏、原电池＋电脑USB、接线固定且人在旁，允许精确Product`b48b4426…`下载及计步／腕／自动亮度验收。旧板先保护0步／小时maskffff／检查点157 verified／clean；核586源码／29产物、SDK锁、COM5 CH340位置1-1.1／禁Modem流控1、DryRun和retained钩子后，标准Flash三镜像write／verify于15:27:29退出0。未重编固件；新启动RTC2000后仅一次校真实UTC并读回，原0步／小时mask／检查点157恢复，无额外RTS或普通reboot。

首个准备窗口超时且未开口，第二窗取得健康0步基线后等待走动超时；端口／资源已释放。用户说明连线不便走动、错过时间，故改用先关闭串口再拔USB的六步协作流程，不将前两次超时判作计步故障。新增电池流程先通过11项主机检查、浏览器六步模拟及断线取消；实机前后各核绑定／端点，原始UART分存，不自动重连。

16:26–16:28用户完成六步及末态确认。只读UART十份完整快照：native／daily从0→48，16时桶0→48、其他已知小时保持0；接回初期保存7／代次159／dirty1，随后自然保存48／代次160／verified1／dirty0／failed0。start1573不变，sample和UTC与主机间隔相符，支持本窗连续性但非唯一启动证明。腕请求／armed／owned开启、自动亮度有效无fault；腕累计3→5属于非受控动作，不当作新增受控腕测试。重试／恢复及IMU传输失败计数均0，未复现原0x20，真实瞬态恢复仍未验。

用户在协作页确认临时常亮关闭、显示／触摸／KEY1／时间正常、腕与自动亮度开启；最后串口及租约关闭，本窗无save、重启、补时、PM或传感器控制。走约40步是动作提示，48不作精度误差率；无非零重启恢复、逐小时存储字节、物理DEEP、功耗或续航新增结论。[精简证据](evidence/2026-10-26/imu-recovery-hardware.json)与主目录忽略的`artifacts/imu-recovery-hardware-20261026/`保留分版本结果及失败。

## 2026-10-25 集中UI验收与传感器故障现场

用户要求先验已交付①②③，再做磁校准与闪屏；新确认同板屏／原电池＋电脑USB／接线固定且人在旁并允许下载。复用精确Product`80bd40fe…`，无固件源码修改或重编。586源码（37仅Git换行）／29产物、SDK锁、COM5 CH340位置1-1.1／禁Modem流控1、三镜像DryRun及retained钩子核对后，21:18:55–21:21:49三镜像write＋verify退出0。无额外RTS，启动RTC2000后校真实UTC并读回；总0／检查点138、已保存腕／自动亮度偏好恢复，用户确认新版显示／触摸／KEY1／时间正常。

复用Console／Journal／RecordedSession并先验七步模拟及取消。21:26:51–21:33:39实机窗口仅首末12条缓存查询，中间被动UART；温度组件、倒计时、呼吸、50条秒表／短睡、电池、天气分页及收尾均获人工确认。端口／租约正常释放，原始UART26,515B保留。页面流程passed只证明上述人工确认及流程完成，不自动证明整机健康。用户后补充曾在续航优化页点按、记得调整过抬腕；源码该页只关抬腕／临时常亮，腕requested0→1存在人工设置混杂，具体开关次数／时点未复原，不单独作为腕故障。

独立核验发现I2C日志`errcode=20`为十六进制0x20／TIMEOUT；驱动已执行reset＋9时钟。末态IMU phase4／end3／io_errors1、stop_verified1、counter_valid1，日常valid0；LTR本身errors0／CANCELLED／owned0／restored1，auto fault1／cleanup0，符合IMU失败后光感连带fail-closed的源码路径，不证明光感原发失败。0步／小时和0、保存generation138 verified／clean保留；UI缓存mismatch0、RTC当前，PM无物理DEEP新增证据。具体失败寄存器及原始超时原因未知，未认定接线、芯片损坏或新XML是根因。当前活动及经批准的有界恢复见STATUS；原始证据在主目录忽略的`artifacts/ui-alignment-hardware-20261025/`，不得把本段页面确认概括为整轮通过。

**另准有界恢复已结束**：用户了解`wf_steps retry`会重建基线后，选择一次普通SDK reboot；RTC21:48:40→21:48:53，无RTS／补时／PM控制，storage／检查点138／总0／小时mask3fffff恢复，IMU RUNNING／io_errors0／valid1及腕armed1。启动备用0x6b探测失败单列，不冒充运行期故障。用户重新开启自动亮度后21:52:17–21:52:47采约30秒，6份缓存均有效／无fault／cleanup，session1 seq20→45，样本首末跨26.005秒。21:52:50最终缓存IMU有效0／io_errors0、腕请求／armed1、auto seq54／valid1／fault0，21:52:57关闭COM5，内核租约可重获／释放。用户确认常亮关闭、显示／触摸／时间正常，腕和自动亮度均开启；关闭常亮后未追加设备操作。[精简证据](evidence/2026-10-25/ui-alignment-hardware.json)保留原故障与恢复分别判定，本次恢复不代表原始超时已修复。

## 2026-10-25 未校准指南针同BIN验收

用户隔夜接续后重新确认同板屏／原电池＋电脑USB／接线固定且人在旁，允许烧录及相对转向、离页、短息屏检查。复用Product`3b78180c…`，无固件源码修改或重编；566源码（4仅Git换行）／29产物、SDK锁／COM5 CH340位置1-1.1／禁Modem流控1、DryRun和retained钩子核对后，13:20:34–13:23:26三镜像write＋verify成功。无额外RTS／reboot／PM控制；启动RTC2000，以真实UTC校正读回。总0／小时mask3fff／检查点130及腕／自动亮度已保存开启恢复，用户确认显示、触摸、KEY1及时间正常。

Console／Journal只读适配先模拟5/5及取消，首次准备等待超时未开端口；用户要求新开后，13:32:42–13:34:43实机窗人工动作／末态确认完成。UART独立核对有效新帧、原生PASS和相对角变化，完整离页停止／再入及一次sleep／AOD→KEY1→新有效会话；阶段按钮与实际停止时点不一一对应，最终交错stop行原样保留，后续完整回读确认mag session6／phase2／end2／owned0／stopped1／after10／errors0，cache无fault／cleanup。自动亮度最终开启且有效、腕服务及计步检查点保留；13:34:43关闭COM5，用户末态确认正常。见[指南针专题](COMPASS.md#hardware-20261025)及[设备证据](evidence/2026-10-25/compass-live-hardware.json)。本窗口结束，校准／安装零点／倾斜补偿及磁北精度仍待完成；无物理DEEP、电流、续航或非零计步保留新增结论。

## 2026-10-24 指南针前相对旋转／显式停止

用户要求下一轮直接做指南针UI再接入，必要测试本轮集中完成；新确认自动亮度已开启、临时常亮、同板屏／原电池＋电脑USB／接线固定，可平放转动。复用板上精确`2438dc7c…`，本轮无重编／下载／复位／校时／PM控制。第一session2因聊天逐步确认耗尽120秒，只采齐前／右各6帧，110帧后自动停止、errors0并关口，不算完整旋转。临时倒计时页按钮失效，确认started=false后停用，未启动新设备会话；随后回到项目既有统一Console／Journal，模拟页面通过、取消及超时记录均保留。

20:52:52开始新session3，统一页确认前／右／后／左／回前，窗口合法帧分别1–6／21–26／37–42／59–64／80–85；原生PASS后86帧连续有效且未饱和。20:54:25仅一次显式stop，end2／owned0／stopped1／after10／errors0，20:54:31串口关闭。页面原workflow为error：误把自检前唯一的全零seq0初始化日志当普通帧；该日志来自新session清零与旧样本计数比较，离线仅排除此确切行后核验1–86连续，原失败及原始字节不改写。

自动亮度同session5 seq9→17→38→55→78→100持续enabled／active／valid、无fault／cleanup；计步总0／检查点112 clean、常驻腕保留。用户在聊天中独立确认已完成五方向、常亮已关、末态正常，自动亮度本轮开启、AOD／腕原设置保留；不伪称页面末态确认完成。本轮不再操作设备。[专题](MMC5603.md#compass-readiness-20261024)及[精简证据](evidence/2026-10-24/mmc5603-compass-readiness.json)记录相对轴响应与离线核验；不证明绝对磁北、校准／倾斜精度、功耗或长期稳定性。

## 2026-10-24 encoded静置XYZ与到期停止

软件PR #147／`d4e5317`交付后，用户新确认同板屏／原电池＋电脑USB／接线固定且人在旁，授权精确`2438dc7c…`下载和一次约10秒静置XYZ，不旋转。545源码／29产物逐字节、SDK锁／COM5及禁Modem流控1／DryRun核对；19:58:25前态allow1关口，RTC当前、总0／检查点111 clean／腕开启。19:59:56–20:02:42标准Flash.ps1三镜像write＋verify退出0，本次无中断或恢复重写；随后单次150ms RTS启动，storage恢复／检查点111／腕开启，RTC2000校回当前UTC并读回，串口关闭。启动旧IMU备用地址探测错误保留，主0x6a匹配，不能混算为地磁I/O错误。

用户确认界面正常、重开临时常亮并平放后，20:05:26仅一次`wf_mag sample encoded 10`。本session原生PASS／status55／factory63/7a/72／threshold5c/13/2c，随后9帧status51／valid1／saturated0，约1090ms软件读完间隔；到期phase2／end1／owned0／stopped1／after10／errors0，无显式stop、重试或追加磁SET。未校准counts及时间边界见[专题](MMC5603.md#encoded-hardware-20261024)与[设备证据](evidence/2026-10-24/mmc5603-encoded-hardware.json)。

计步总0／原生0，启动自动保存到检查点112 verified／clean；常驻腕requested／armed／owned1保留。新镜像启动及采样前后自动亮度快照均enabled0／active0／valid0／session0，没有发送light控制命令；用户随后确认“自动亮度是我自己手动关的，忘记开了”，与快照一致，不记为固件故障或自动亮度开启时共存通过。收尾main16KiB峰46%、worker6KiB峰18%、堆峰105364B；20:06:16末态allow1并关口，用户确认常亮已关、显示／触摸／时间正常及原设置保留。本轮设备操作结束；静置读数／到期停止有界通过，轴向／旋转／显式stop、指南针精度、功耗及长期稳定性仍未验。

## 2026-10-24 地磁阈值对照与下载恢复收尾

用户新确认同板屏／原电池＋电脑USB／接线固定且人在旁，授权`5b230e1d…`下载及raw80／encoded各一次静置对照，不旋转／普通XYZ／追加SET或改环境。545源码／29产物逐字节一致，SDK锁／COM5复核；前态总0／检查点111 clean／腕开启。首次下载进程意外消失、无退出或成功记录，随后用户黑屏／KEY无法唤醒；原因未知。另一路本机工具3次PATH／路径启动失败未接触设备，最后一次实际完整恢复下载于19:11:44–19:14:29三镜像write＋verify退出0。启动单次150ms RTS后RTC2000，校真实UTC读回，storage／检查点111／腕开启恢复。用户确认界面正常并平放后才开始自检，不能把中断当成功或遗漏黑屏过程。

两条命令各一次：工厂字节同63/7a/72，raw80阈值4f/61/5b→状态75／post30／nativeFAIL，encoded阈值5c/13/2c→状态55／post10／nativePASS；均trace7f／errors0、owned0／stopped1／after10，普通seq0，无显式stop或重试。[对照专题](MMC5603.md#compare-hardware-20261024)保留原字节及49ms软件观察间隔，不能作片内完成或有效XYZ。固定顺序单次结果支持阈值解释方向，未完全确定根因或通用公式。

自动亮度同session4持续有效无故障，末读步数0／检查点111 clean／常驻腕开启、UI mismatch0，main16KiB／水印53%、worker6KiB／15%、堆峰105364B。19:17:33 allow1正常关闭COM5，用户确认常亮已关、末态正常、自动亮度／AOD／腕保留原设置，本轮不追加设备操作。[设备证据](evidence/2026-10-24/mmc5603-compare-hardware.json)保存中断、恢复和完整收尾；板上现为已停止的5b230e1d…，无固件改动／重编。普通XYZ／轴向／指南针、功耗及长期稳定性仍未验。

## 2026-10-24 地磁观测版单次静置取证收尾

软件PR #142／`b136827`交付后，用户重新确认同板屏、原电池＋电脑USB、接线固定且人在旁，只授权下载及一次静置自检。545源码／29产物逐字节一致，SDK锁／COM5身份及禁Modem流控1复核；17:06:50–17:09:36精确`f9007cbf…`三镜像write＋verify退出0。前态检查点108在原服务中自动保存为109，启动单次150ms RTS后RTC2000，校真实UTC读回，原设置／检查点109／已保存腕开启恢复；无固件改动／重编。

用户确认新版正常并屏幕朝上平放静置。仅一次start10取得ID10／errors0、完整trace7f；工厂63/7a/72／阈值4f/61/5b，读前状态75／读后30仍含Sat_sensor，自检valid1／passed0。9B与49ms软件观察间隔见[专题](MMC5603.md#selftest-hardware-20261024)，不能作内部完成时间或有效普通XYZ。自动清理后owned0／stopped1／after10，无显式stop、无普通采样或旋转。自动亮度同session2保持有效无故障，计步0／检查点109 clean、常驻腕开启保留。

17:18:33末读RTC当前，UI mismatch0，main16KiB／水印46%、worker6KiB／15%、堆峰105364B；17:18:41 allow1并正常关闭COM5。用户最终确认临时常亮已关、显示／触摸／时间正常、自动亮度／AOD／腕保留原设置，设备操作结束。[本轮设备证据](evidence/2026-10-24/mmc5603-selftest-hardware.json)保留原始资料哈希及离线文本行尾比较失败。根因未知，不据此认定芯片损坏或试凑阈值；普通XYZ／轴向、指南针、功耗及长期稳定性仍未验。

## 2026-10-24 地磁首轮自检失败与停止

地磁软件PR #140／`ed7ee8c`交付后，用户新确认同板屏、原电池＋电脑USB、接线固定且人在旁，允许下载及静置／旋转／停止检查。本轮复用Product `5eb28e3c…`、无固件修改／重编。545源码有2项仅Git换行，29产物、SDK锁、COM5／CH340位置1-1.1／禁Modem流控1、栈与DryRun复核；前态UTC当前、计步总0／检查点108 clean，腕requested／armed均1，保留该真实开启状态。16:10:33–16:13:18三镜像write＋verify退出0；启动一次150ms RTS后RTC2000，校真实UTC并读回，手动55／计步检查点108／腕开启恢复。用户确认显示／触摸／时间正常并平放静置。

16:17:19仅一次`wf_mag start 10`入队。身份0x10／errors0；原生自检工厂`63/7a/72`→实现80%向下阈值`4f/61/5b`，状态0x75含DONE／OTP及Sat_sensor，报告失败，尚无XYZ帧，未继续旋转。故障清理后owned0／stopped1／after_status0x10，表示局部复位停止基线确认，不是任意前态恢复或测流。无显式stop重试、重复start或阈值试凑；自动亮度同一session2的seq60→67、运行18、valid1／fault0／cleanup0。

16:18:50末读UTC当前、计步valid1／io_errors0／总0／检查点108 clean、腕requested／continuous／armed／owned均1、UI mismatch0；main16KiB／水印46%、worker6KiB／15%，堆峰105364B。16:18:59 allow1关闭COM5，用户随后确认临时常亮关闭、末态正常、自动／AOD／腕保留原设置，不再追加设备操作。[分项设备证据](evidence/2026-10-24/mmc5603-hardware.json)及主目录忽略的`artifacts/mmc5603-hardware-20261024/`保留失败与收尾。

本轮只确认身份通信、一次自检失败报告和故障后的停止基线／原服务状态；自检失败原因未定，不认定芯片损坏或原生能力不足。XYZ／旋转／轴向、显式stop与正常到期、指南针精度及功耗未验。后续先核权威工厂自检编码／序列并补观测，不改阈值后盲重试；见[地磁专题](MMC5603.md#diagnostic-20261024)。

## 2026-10-24 真实自动亮度有界验收

用户当日重新确认同板屏、原电池＋电脑USB、接线固定且可配合，允许下载、必要校时和一次普通reboot保存检查。首候选`b351fb8f…`在14:00:12–14:02:57三镜像write＋verify成功；室内自动23正常，遮光STATUS04有效0/1被软件比例守卫拒绝，误超时关闭，**该遮光组不通过**。I/O错误0、ALS恢复CONTR00／RATE03、输出55与设置verified，以及人工入口恢复均有记录；不把此意外故障作为修正版故障注入。按厂家附录ELSE=0修正，原543源码／29产物保全后再编译／下载。

遮光修正版Product `20261024-141600-439`／`8e7d54c7…`在14:20:49–14:23:33 write＋verify成功，原手动55／设置及计步检查点106恢复。每种光照先由用户摆好确认，再单窗采集：室内10秒23／17950millilux，遮光20秒14／2324–4655，手机灯10秒81／约298–337万，撤灯20秒31→21／约13295–15069；各完整窗均自动开启、持续有效新帧、fault0／cleanup0。强光首次空回执窗口保留为失败采集，明确重开常亮后另窗重采。此次遮光多为1/1，未直接复现首版0/1；精确0/1修正另有最终主机回归。原值、附录估算及SDK亮度请求分开，不作为校准lux或实测光度。

用户确认可见明暗变化、关闭自动恢复入口／55、重开隐藏、手电筒白屏全亮并退出恢复自动、自然AOD低亮及KEY后触摸／返回／自动恢复。被动UART无命令／hold／复位／校时，记录55、100→55→20、自然sleep／AOD8／KEY→55→26等；醒后缓存为新会话6、有效23、无故障。未在睡眠中查询ALS寄存器，不由会话增长单独证明全程暂停或物理DEEP。随后用户照片指出父页仍55%，本版暂停普通reboot验收并保全543源码／29产物及软件证据；不能因上述功能通过而记整轮完成。

摘要修正版Product `20261024-143812-050`／`7d7be017…`经543源码／29产物、SDK锁及DryRun核对，14:41:50–14:44:35 write＋verify成功。与8e7保全源码比较，唯一生产文件变化为`settings_view.c`原行按真实模式显示“自动亮度”或手动百分比；无XML／策略改动。三次下载后的启动捕获各一次150ms RTS，RTC2000均校真实UTC并读回。用户确认未重开模式时父页已显示“自动亮度”，关闭返回55／手动55、重开摘要及入口隐藏正常；被动窗口记录设置verified。一次普通SDK reboot无RTS／补时，RTC06:49:32→06:49:45UTC连续、storage恢复／原55保留；用户确认未手动开启即自动恢复，摘要／入口、显示／触摸／返回／时间正常。醒后缓存enabled／active／valid均1、fault／cleanup均0、运行25。

14:53:24末读RTC当前、计步valid1／io_errors0／总0／检查点106 clean、腕requested0／armed0／owned0、UI mismatch0、AOD owned0／failed0；main16KiB／水印46%、wf_imu6KiB／15%，堆峰105364B。14:53:32 allow1关口，用户随后确认“常亮已关，末态正常，自动保持开启”，AOD／腕偏好保留，设备操作到此结束。原始记录留主目录忽略的`artifacts/automatic-brightness-hardware-20261024/`，[精简证据](evidence/2026-10-24/automatic-brightness-hardware.json)保留分版本结果。按版本区分功能窗口和摘要／重启结果；修正版传感器故障注入、物理断电保存、绝对lux／功耗／容量／续航／新BLE通信未验。

## 2026-10-24 AOD日常体验观察（用户反馈）

用户报告昨晚未关闭AOD，按显示时间推测今早08:00开始显示，估计已显示5小时39分，剩余电量显示64%。这是本轮下载前板上页面版`2a06be47…`的日常体验反馈；实际AOD起止、起始电量及期间供电／其他操作未记录，不将推测时段作为连续采集或耗电率。没有PPK2，后续可先用固定场景实际时长及体验作粗略比较；分场景放电与低干扰页面统计的想法见[共识](BASELINE.md#experience-probes-20261024)，本轮继续自动亮度，不追加设备实验。

## 2026-10-23 亮度页面有界验收收尾

用户确认同板屏、原电池＋电脑USB、松线固定且可配合。从软件PR #137／`cce84fb`复用Product `20261023-223227-596`／BIN `2a06be47…`，无新增固件构建。540源码（5项仅Git换行归一化）／29产物、SDK锁／子模块干净、COM5／CH340位置1-1.1／禁Modem流控1、16KiB栈及DryRun核对后，22:56:15–22:59:01标准三镜像write＋verify退出0。前态亮度55／计步检查点89／腕关闭；启动单次150ms RTS后RTC实际2000，校当前真实UTC并读回，storage／亮度55／检查点89恢复。

用户分两组确认：自动亮度行／开关禁用及不可用说明正确，自定义入口与竖直10–100%滑杆正常，实物随调节变化，恢复55后返回重进保留；静音文字行和开关各切换一次、恢复原状态；手电筒白屏全亮、退出恢复55；自然黑屏／KEY唤醒后返回与触摸正常且仍55。23:00:17–23:04:23仅被动UART捕获，无命令／hold／复位／校时，记录10／100／55及screen off／KEY唤醒，窗口内未见overflow等故障标记。此为设备SDK亮度请求日志与人工可见反馈，不是光度测量。

23:04:39末读RTC当前，计步valid1／io_errors0／总0／检查点90 clean，腕requested0／armed0／owned0，UI mismatch0，AOD owned0／failed0；main16KiB／水印46%、wf_imu6KiB／18%，堆峰105364B。23:04:47 allow1关口，随后用户确认临时常亮关闭、显示／触摸／时间正常、亮度55及静音原状态／腕关闭。原静音数值未从固件读回，末读continuous1是尚未关闭的临时常亮，不误记成腕偏好开启。设备操作已结束，原始记录在主目录`artifacts/brightness-page-hardware-20261023/`，[精简证据](evidence/2026-10-23/brightness-page-hardware.json)保留空回执／残缺命令、复位与校时等过程。

真实自动亮度仍未接入，本轮不能开启或验收自动隐藏入口；该显隐仅有主机提供者覆盖。无新LTR采样／lux换算、模式保存／故障回退、普通reboot／断电保存、BLE通信、物理DEEP、电流／容量／续航结论。

## 2026-10-23 LTR-303双通道跑通收尾

用户重新确认同一板屏、原电池＋电脑USB、松线固定及人在旁。主目录Product`20261023-204817-177`／BIN`da25db88…`经537源码／29产物、SDK锁、COM5／CH340位置1-1.1／禁Modem流控1、16KiB／retained和DryRun核对，20:56:38–20:59:23标准Flash.ps1三镜像write＋verify退出0。初始单次150ms RTS后RTC实际2000，真实UTC校时读回，原storage／检查点恢复；无新增接线。

LTR身份A0／05，固定1×／100ms积分／500ms周期。初次90秒动作难对齐，不作明暗归因；改为用户确认条件保持后逐组触发，环境7／6、遮光1／0、手机灯1347／759、恢复8／6，均STATUS04有效未饱和，前三组各一有效帧。自动到期和显式stop均恢复CONTR00／RATE03、owned0／restored1／errors0，详见[LTR分窗记录](LTR303.md)及[精简证据](evidence/2026-10-23/ltr303-diagnostic.json)。原始双通道不是lux，无校准光度／功耗结论。

21:13:29末读RTC当前、计步valid1／io_errors0／总0／检查点88 clean，腕仍关闭；LTR清理成功，AOD panel owned1／failed0是独立正常面板责任。main16KiB／峰53%、wf_imu6KiB／峰18%，堆峰105364B；21:13:37 allow1关口。随后用户确认临时常亮关闭、显示／触摸／时间正常，保留当前AOD／腕设置，不再开串口。未直接读回末态AOD偏好字段，不沿用旧左上选择代替新实测；未验新增正向腕／非零步数、lux／自动亮度或功耗。

## 2026-10-23 板载资源物料与规划核对（无设备操作）

用户确认已有TF卡、没有喇叭，音频先做采购准备。卡的型号／容量／文件系统与原有数据、实际SPK接口针数／线序及实物MIC／PA精确料号尚未核实；本轮不插卡、接线、录放音或下单。设备固件／供电末态仍沿用下节AOD收尾。

本日读取[立创官方板卡页](https://wiki.lckfb.com/zh-hans/hspi-sf32lb52/hardware/board.html)，其特性表列GH-1.25mm接口、3W／4Ω或2W／8Ω喇叭，音频节列最大支持3W／4Ω及GH-1.25mm母座。规格可用于候选筛选，不替代实物配对及供电条件核验；不重复采购板载MIC／功放或已有TF卡。逐器件“硬件跑通→页面→功能”及共享I2C3／PA42／LDO3依赖见[开发规划](BOARD-RESOURCES.md)，资料／源码存在不记为本次硬件已通过。

## 2026-10-23 AOD A1设备验收收尾

用户重新确认同一板屏、原电池＋电脑USB、松线固定且人在旁；本轮依次下载原A1、选择修正、Idle顺序修正及电量／8%修正，三镜像write＋verify均退出0。沿用CO5300原生39h／38h及51h，不改SDK锁／厂商树；低扫描率未知。`809e9976…`通过一次普通SDK reboot保存恢复、17:00自然进入／分钟更新／KEY恢复原页和触摸／17:03自动黑屏；最终Product`20261023-180424-440`／BIN`767e399c…`另由用户确认电量显示、8%亮度合适及居中样式正常。结果按版本区分，不概括为最终BIN完整矩阵通过。

18:17:08收尾快照RTC当前、计步valid1／io_errors0／总0／检查点85 clean、腕requested0／armed0／owned0、AOD owned0／failed0，main16KiB／水印52%、堆峰105364B；18:17:15 allow1正常关闭COM5。随后用户确认常亮关闭、显示／触摸／时间正常，保留“左上数字／08:00–22:00／抬腕关闭”。末态偏好来自人工确认，非该快照AOD字段。设备操作结束；原始日志在主目录`artifacts/aod-a1-hardware-20261023/`，分版本结果／失败／哈希见[AOD记录](AOD.md#a1-hardware-20261023)及[精简证据](evidence/2026-10-23/aod-a1-hardware.json)。无提醒／充电打断、故障注入、低扫描率、物理DEEP、电流／容量／续航新增结论。

## 2026-10-22 AOD A0原生Idle路径观察（历史）

用户重新确认同板屏、原电池＋电脑USB、松线固定及人在旁，授权精确A0诊断固件及两项30秒窗口。从`f73342d`建立`codex/aod-panel-hardware`；复用Product`971a955b…`，无固件源码修改／重编，508源码（506字节同／2仅换行）、29产物及SDK锁／子模块、COM5／CH340位置1-1.1／禁Modem流控1、DryRun和retained钩子已复核。21:49:21–21:52:07 write+verify退出0；单次150ms RTS启动捕获后RTC实际2000，校真实UTC读回，原亮度55／设置／闹钟5条／计步0及检查点63恢复。用户确认新版屏幕／触摸／时间正常。

首个静置窗SDK缓存正常55→Idle5→正常55、30001ms到期，但用户未注意到变暗，实物保持待验。首个KEY窗用户看到低亮但未按KEY，UART残行使采集器主动stop，在4568ms恢复，不能归因为触屏或KEY。修采集后静置窗5935ms被原生腕事件80h打断，SOURCE85h／axes40h及恢复55一致，未发stop。各窗完整终态无预留／恢复责任、allow1并关口；采集错误与助手清理标记顺序问题原报告均保留。详见[AOD分窗边界](AOD.md#a0-2026-10-22-设备记录)和[精简证据](evidence/2026-10-22/aod-panel-hardware.json)。本轮只验证原生39h／38h和5%请求路径，仍持正常亮屏IDLE，不推断DEEP、低扫描频率、电流或续航。

后续暂关抬腕的隔离静置／KEY窗分别30001ms到期、5076ms取消，用户确认低亮保持／恢复及松键不进菜单，缓存恢复与allow1关口一致，两项有界通过。随后报告画面冻结于表盘与左侧页之间，触摸／一次短KEY均无响应；七条只读命令及90秒被动采集各0字节，正常关口，无hold／复位／校时。接续仍卡死，COM5／CH340位置1-1.1可枚举，主机无遗留采集进程；端口存在不证明设备运行。此前计步已FAULT／IO_FAILURE，时间早于隔离窗，具体事务与冻结原因未知。原设置恢复未确认、整机收尾失败，保留现场并等新确认后才执行恢复，不进入A1。

用户随后新允许一次150ms RTS，22:53:02保持原固件复位；启动storage及计步valid1／io_errors0／检查点64恢复，手机自动校时，无主机wf_time，22:53:17释放hold关口。无命令被动捕获普通KEY唤醒后的`main stack overflow`，8KiB／100%且SP低于栈底20B；用户报告亮屏但触摸无效。该轮未发AOD start，不能将此实证追溯为原冻结或计步故障根因。

另获下载及集中恢复授权后，精确16KiB主栈候选e3bc2058…于23:12:50–23:15:35 write＋verify退出0，启动单次150ms RTS后RTC2000已校真实UTC／读回，storage／总0／检查点64恢复。用户确认三次左右页往返、菜单／设置返回及短睡KEY后触摸正常，抬腕已开、常亮关闭；两份main线程水印均16KiB／max50%，无新overflow。末读腕requested／armed／owned1，PM allow1、HOME稳定／mismatch0；23:22:32关口，无hold／复位。show_date／计步收尾错过自然OFF无完整回执，不充当最终快照。板上现为e3bc2058…，本轮未在新版启动AOD；原故障因果／新版AOD和长期稳定性保留边界，见[AOD恢复记录](AOD.md#2026-10-22-恢复捕获与主栈候选)。

## 2026-10-22 长续航验收与息屏USB退出修复

用户授权同板屏／原电池＋电脑USB、松线固定及人在旁，从`81aa223`建立`codex/endurance-hardware`。初版`27e02ab5…`的506源码（493字节相同／13仅Git换行）、29产物、SDK／子模块锁、COM5／CH340位置1-1.1／禁Modem流控1、三镜像DryRun与retained钩子核对后，19:26:19开始write+verify、19:29:04退出0。前态RTC当前、总0／native0／检查点61且clean、腕开启；初始无回执未取hold的失败保留。启动捕获仅一次150ms RTS后RTC实际2000，校当前UTC读回，storage／亮度55／布局54／闹钟5条／计步检查点保留，allow1关口。

用户分组确认初版页面／取消确认、已插USB不退出、自然黑屏约1秒按住取消／同按满3秒退出且释放不进菜单、抬腕偏好和实际亮屏恢复、已有近时闹钟及3分钟倒计时提醒并返回极简页。用户明确闹钟无需恢复，保留测试配置。一次普通SDK reboot无RTS／补时，RTC 11:43:27→11:43:40UTC连续，模式及设置恢复获用户确认，BLE／腕暂停缓存一致。首次reboot准备错过亮屏窗仅status无回执，未发reboot；先启动等待后才成功，不当作两次实际重启。

用户随后报告息屏拔USB15秒接回仍在模式，手动退出；此项初版不通过。定位原power worker息屏清PG／ADC缓存，charger虽检测输入但未发布给模式，事件也未独立报告PG变化；真实service→空ADC快照新增断言失败复现。修复为charger已资格化输入／接入代次独立发布、变化事件及进入时最新缓存基线，原充电参数与安全控制不变。Debug／保留断言Release各58/58及双目标编译／独立复核通过，修正版`ead3a735…`于20:11:36–20:14:21 write+verify退出0。一次150ms RTS启动后校当前UTC读回，原设置／检查点恢复，allow1关口；未更改XML或SDK锁。

修正版捕获手机index0连接／订阅，进入模式 `action=3 result=0`／断连reason22，完整缓存enabled0／adv1／connected0／suspended1／failed0及腕停用／IRQ释放；用户确认已插USB仍保持模式。串口关闭后，用户明确自然黑屏拔USB15秒再接、不按KEY，自动退出、手机重连／触摸／腕开关正常，常亮关闭。插拔阶段未采UART，重连不冒充缓存证明；原版按键／提醒／reboot未在修正版全套重跑，按版本保留。

最后一次只读收尾0字节无回执，未持PM／复位，正常关口并重获端点租约；不能记为最终设备快照通过，也不再追加KEY1。末态按用户反馈：正常模式、USB已接、手机已重连、常亮关闭、测试闹钟保留。命令、原字节坏行／FT6146及0x6b探测错误、版本与未验项见[精简证据](evidence/2026-10-22/endurance-hardware.json)。无测流／续航、物理DEEP、非零保数、温度／真实终止或Flash断写新增结论。

## 2026-10-22 控制中心集中验收与灰阶反馈

用户延续PR #127并重新确认同板屏／原电池、松线固定、USB接电脑且人在旁，允许下载及一次普通reboot恢复检查。从`main@2f6d819`建立`codex/control-center-hardware`。初版`1ab8fd5d…`的497源码（27仅Git换行）／29产物、SDK锁／子模块、COM5／CH340位置1-1.1／禁Modem流控1、三镜像DryRun与retained钩子通过；15:03:22首次write+verify，15:06:07退出0。单次150ms RTS启动后校真实UTC并读回，storage恢复、亮度55／diffusion表盘／抬腕开启，旧检查点day20748／total0／generation56保留。

烧录前RTC已为2000年、RAM记录器全零；首次快照因RTC严格守卫退出1，释放hold／关口后另取允许无效RTC的前态，无复位／校时。该前态不能证明上一轮运行连续或RTC归零原因。用户确认新固件第一组时间／九图标、五分钟直接开启→关闭→开启、静音切换及长按返回均正常，随后指出底色偏蓝，要求黑白灰为主、激活保留蓝色。主代理据此停止后续人工步骤并修正配色，新版Product`7a313abc…`的软件证据与后续设备结果见[精简证据](evidence/2026-10-22/control-center-hardware.json)；初版第一组不替代新版全套验收。

灰阶版`7a313abc…`于15:23:19开始三镜像write+verify、15:26:02退出0，启动单次150ms RTS后校真实UTC，storage／亮度55／表盘／腕开启及总0恢复。用户确认灰阶与激活蓝色、勿扰同起止拒绝／21:30–次日07:15保存、抬腕短长按、常亮设置确认、长续航占位、找手机／排水无响应正常。静音设开启并已保存后单次SDK reboot，无RTS／补时，RTC连续15:36:40→15:36:51，storage恢复、腕开启、检查点57／总0保留；用户确认静音／抬腕开启、定时起止恢复、临时常亮关闭及设置／手电筒往返正常。

最后用户按真实时间设置未来2分钟开始／1分钟时段，确认状态自然“不在→生效→不在”，恢复21:30–次日07:15保存；关闭常亮后自然息屏约5秒KEY1回控制中心、旧提示不重现及下划退出／上划重入正常。末次15:43:22只发`wf_pm status`无回执、未取得hold，脚本退出1且串口已关，端点租约重获／释放确认；不要求再次KEY1或冒充末端设备快照成功，最近完整allow1为普通reboot后。末态按用户反馈为静音／抬腕开启、定时保留、常亮关闭。真实BLE通知抑制、设置页短睡草稿、跨夜连续运行、完整联合矩阵、物理DEEP／功耗／SOC均未验。

## 2026-10-21 电量显示停滞修复验收（有界）

用户继续并重新确认同板屏／原电池、松线固定、USB接电脑且人在旁，授权新固件及一次集中纯BAT验收。从`45744a3`建立`codex/battery-settling-hardware`，复用精确Product`8a35f2ec…`，无固件源码修改／重编。468源码／29产物、COM5／CH340位置／禁Modem流控1、retained钩子及三镜像DryRun复核后，23:38:23开始write+verify，23:41:05退出0。一次150ms RTS后RTC实际2000，校真实UTC读回；旧总0／小时maskffffff／检查点代次41、亮度55及已保存腕开启恢复。旧session4的110条磁盘记录保留，新固件记录器从全零开始。

操作者按网页完成11/11步骤；新session1于23:44:16.923关口后拔USB，23:52:23确认回连，停止并7页导出111条、23:52:25.526关闭COM5。BAT观测跨度474.451秒／95个独立ADC，白屏89.579秒、普通ack55／白ack100，BAT段无OFF／未知PG。退出后candidate98／display97经13个新ADC跨60.004秒、最大间隔5.029秒后显示98，此后BAT有效样本保持98；后110行所有估算输出与当前C一致。引导阶段无PM／charger控制、复位或校时；临时hold只用于独立烧录前／启动快照并已释放。

首次息屏预读无回执未取得hold即关闭，唤醒后补读成功；失败保留。本次导出无坏页重读、停止及资源释放确认。用户最终确认临时持续亮屏已关闭、屏幕／触摸／时间正常，USB保持连接，设备操作结束。[验收证据](evidence/2026-10-21/battery-settling-hardware.json)仅证明此次显示修复路径，不证明SOC／容量、低电量、物理DEEP／电流或续航；详细算法边界见[电量专题](BATTERY-ESTIMATE.md#display-settling-hardware-20261021)。

## 2026-10-21 协作页引导的新BAT负载／恢复（有界）

用户明确要求继续实测定因并使用协作流程，重新确认同板屏／原电池、松线固定、无重启／烧录且人在旁。从`6be3118`建立`codex/battery-guided-device-test`，沿用精确`1d6df1a4…`和本地29产物，端点COM5／CH340位置／禁Modem流控1复核。无固件修改／重编、烧录、复位、校时、PM或charger控制。

22:23:42开口并完整备份session3的121条，与B2逐行相同；随后单次start900取得session4／start11153881，22:23:45.953关口。用户跟随网页完成普通页90秒、白屏90秒、恢复180秒和末段普通90秒，22:31:52确认USB接回；核同窗口后单次stop并导出110条，STOPPED2，22:31:55.739关闭COM5。全程27条命令仅status／start900／stop／dump，内核锁可重新取得；保护页offset16及新页offset0各有一次原始不完整／额外行，有限重读成功，坏字节和孤立尾部均保留，不补字节。

实际确认BAT首末观测跨度475.084秒，95个独立ADC，无OFF／未知PG；普通亮度ack55，白屏ack100、上下文跨度89.205秒。普通页4156–4159mV／99%，白屏最低4121mV；退出后30–60秒中位4145.5mV，后续至末段仍候选98／显示97。退出30秒后的50份有效独立ADC均符合该1点差，不需睡醒才能复现。用户最后确认“已关闭，屏幕／触摸／时间正常”，常亮关闭，USB保持回连末态；设备操作结束。

仅支持本次电压恢复及显示滞回保留的路径；末段普通页是顺序恢复观察，不能当独立等能量对照。没有净电流／累计电量、SOC或容量校准、低电压大跳、真实睡眠／续航新增结论。原始文件、命令、执行版本和主机回放见[精简证据](evidence/2026-10-21/battery-guided-experiment.json)，活动项仍回STATUS。

## 2026-10-21 B2既有RAM记录保护与串口关重开（有界）

用户确认同板屏／原电池／松线固定、电脑USB连接且人在旁，B2后未重启／烧录／断电。沿用`1d6df1a4…`，复核本地原build的29产物及COM5／CH340位置／禁Modem流控1；未固件重编、下载、复位或校时。用户临时持续亮屏并在本地页面确认后，21:11:18开始只读串口会话，两次各121条／8页完整导出与B2原记录一致，session3及冻结窗口一致，四次PM查询allow均1；仅发24条status／dump，不借PM控制或trace start／stop。

用户按提示点击取消，21:11:32.150关闭COM5，清理确认、锁重获成功，原报告保留`cancelled`／`passed=false`及有界检查通过。用户随后确认“已取消，常亮已关闭，界面正常”，本轮设备操作结束；保持既有供电约束。页面4/5的歧义后来在保存结果上修正为独立5/5验证，无新增串口操作。仅证明本次记录／关重开／正常取消路径，未新增SOC、物理深睡、电流、续航或异常I/O恢复证据；主机USB元数据不等于固件认证。[精简证据](evidence/2026-10-21/battery-device-export.json)区分实机版本及展示修正版本，活动项仍回STATUS。

## 2026-10-21 电量限时记录与BAT负载／恢复（有界）

用户继续并确认同板屏、原电池＋电脑USB、松脱电机线固定且人在旁。由`main@b5675f2`进入`codex/battery-load-hardware`，复用B1精确Product`1d6df1a4…`，无源码修改／重编。468源码（464字节同／4仅换行）、29产物、SDK锁／子模块、COM5／禁Modem流控1、retained钩子及DryRun通过；19:14:43开始首次三镜像write+verify，19:17:24退出0。单次150ms RTS捕获启动，RTC实际2000后校真实UTC读回，early禁充verified1后沿用自动充电；0／小时和0／mask0fffff／代次37及已保存腕开启保留。

首段smoke在screen off后start，查询count0使助手断言退出，后来该session1为EXPIRED／count1，失败保留。用户确认UI／触摸／时间正常，临时持续亮屏10分钟并回电池页。无复位／补时接续的session2取得3条完整记录，USB＋hold条件下串口关重开后会话／RTC保留并stop／单页导出成功。随后session3限480秒，allow1并关闭串口，用户拔USB按普通页60秒→白屏90秒→回电池页恢复至8分钟后接回，反馈6分48秒自然息屏并再次唤醒开启常亮。

无复位／补时回读得到session3／EXPIRED／121条，8页完整；98个独立ADC、113条有效估算行。首次PG无输入比start晚58.988秒，至末条实际BAT观察约418.910秒，不冒充8分钟全程曲线。白屏上下文约86.873秒：稳定普通页4156–4159mV／99%，末端白屏4125mV／97%，退出约60秒4148mV、候选98而显示仍97；首次睡醒NO_SEQUENCE→SEED用4143mV直接显示98，仍为无输入／放电mode0。两次OFF／SEED中第二次原因未知；采样缺口、上下文时刻与ADC完成分别保留。支持负载电压恢复及现有滞回／清历史的显示路径，不证明SOC、内阻、净耗电或4.0V附近大幅变化，ADC准确仅沿用用户既有测试。

末读RTC连续、总0／native0／小时和0／代次37及腕开启不变，19:32:59 allow1后关闭COM5；用户确认临时持续亮屏已关闭、显示／触摸／时间正常及步数0。PM enter／exit3与deep_ticks2705仅作软件计数，不证明物理DEEP／功耗。设备操作到此结束，无串表、充电参数修改或额外放电实验。[电量专题](BATTERY-ESTIMATE.md#battery-load-hardware-20261021)解释边界，[设备证据](evidence/2026-10-21/battery-load-hardware.json)保留命令／失败／文件指纹，活动项回STATUS。

## 2026-10-21 主页轮播候选与短息屏检查（有界）

用户重新确认同一板屏、原电池＋电脑USB、松脱电机线固定且人在旁，授权精确`e5b9c342…`烧录及左右滑／短息屏检查。从`main@fad784a`建立`codex/carousel-scroll-hardware`，无固件源码修改／重编；464源码／29产物、SDK锁与厂商树、COM5／CH340位置1-1.1、禁Modem流控1、DryRun及retained钩子复核。预读RTC当前、总0／小时和0／代次33／clean及腕开启后，15:28:50三镜像write+verify退出0，无整片擦除或显式settings分区写入。启动一次150ms RTS后RTC实际2000，校真实UTC并读回，总量／小时maskffffh／保存代次及腕开启恢复。

用户确认双向末卡回绕、3点／第3点亮及短息屏KEY1恢复／再次滑动正常；集中缓存记录静止page3／x1560／right390／selected1，未保留不一致。UART亦有一次非受控腕唤醒，不作为新增腕动作实验。原会话中断、首个天气标签实际读到表盘、串口乱码命令及最终hold超时均保留；无复位／补时补收尾成功，15:48:03关闭COM5，allow1／off1／own_idle0／sdk_idle0，RTC连续、总0／native0／小时和0／代次33／clean及腕开启不变。最终缓存page2只记末读状态，不能冒充末卡。用户确认屏幕／触摸／时间正常及步数0，并指出反复KEY1回读麻烦；按键采集开销不算独立功能验收，后续应集中到一次操作窗口。本轮设备操作结束，未复现单向故障，不关闭未知根因，不推断物理DEEP／电流／续航。[设备证据](evidence/2026-10-21/carousel-scroll-hardware.json)保存版本、命令、失败、样本及原始日志指纹，活动项只回STATUS。

## 2026-10-21 原生翻腕亮屏与开关恢复（有界）

用户继续并重新确认同一板屏、原电池＋电脑USB、松脱电机线固定且人在旁。从软件PR #112／`main@3a14f64`建立`codex/native-wrist-wake-hardware`，复用精确Product`751de5f5…`，无源码修改／重编。464源码中461字节一致／3仅Git换行、29产物、SDK锁、COM5／CH340位置1-1.1、禁Modem流控1、三镜像DryRun及retained钩子通过；14:02无复位预读当天有效0／native0／小时和0／mask7fffh、检查点代次32／clean。14:05:50三镜像write+verify退出0，无整片擦除或显式settings分区写入。

初次启动捕获只发一次150ms RTS，RTC实际2000，校真实UTC并读回；恢复同日0及小时mask／代次32。默认腕未配置、四阶段未采集，requested／continuous／armed／owned／IRQ／wakes均0；用户确认屏幕、触摸、KEY1、时间及初始关闭正常，手动开启并确认已保存。early禁充读回成功后固件自主启充，不能写全程禁充。启动6b地址探测错误／SDK恢复与后来采样错误0分别记录；FlashDB分配／GC警告保留。

开启窗先读同worker持续模式、固定负X／600ms／30°及IRQ/AON armed1，再allow；捕获新KEY→亮屏→自然OFF，用户确认平放息屏后才放行动作。一次上边缘抬起取得新增IRQ／有效源UI请求各1（1→2），完整event validffff／SOURCE85h／CTRL4=20，XYZ`−15396,2897,−3575`，PA31读源前1@214489／后0@214490；main明确`wake event=wrist`与screen on，用户确认自行亮起且仍原页。不是600ms响应或识别率证明，初始已有1及窗间2→5的非受控事件不算重复验收。

用户关闭并确认保存，读回requested／armed／owned0、stop_verified1及CTRL10=14／CTRL4/PULSE/TAP=00。首个“准备好”后未有新OFF日志，未放行动作；补核用户KEY1正常并捕获新KEY→ON→自然OFF后才启动25秒关闭动作窗。观察／IRQ／UI请求保持5不变，用户确认屏幕保持熄灭；旧event为关闭前缓存。重新开启并保存后，仅一次SDK普通reboot、无RTS／补时，RTC连续06:15:36→06:15:49UTC；开关和持续IRQ服务自动恢复、计数缓存重建，用户最终确认屏幕／触摸／KEY1／时间正常、开关仍开启及步数0。

全轮总量／native／小时和均0、mask7fffh及保存代次32保留，无本版非零保数新增证据；末次allow1／own_idle0、sdk_idle1，14:15:55关闭COM5，当前腕已开启且保存。PM enter／exit／deep_ticks均0，不证明从物理DEEP唤醒、AON深睡行为或电流／续航。一次受控开启和一次关闭观察不构成佩戴识别率／误触率／稳定释放时延；SOURCE80h／84h保留位及精确器件身份仍未知。命令、原始日志哈希、脚本预检超时／旧目录拒绝及各窗边界见[本轮证据](evidence/2026-10-21/native-wrist-wake-hardware.json)。设备操作到此结束，无需再倾斜。

**同版后续新缺陷／保留现场**：上述反馈之后，用户报告主页环普通左滑偶发进入天气／睡眠／闹钟卡片后不能继续左滑，右滑正常，底部页点消失；息屏亮屏仍保持，右滑回表盘再进入可恢复，过去曾出现几次。用户确认当前仍停故障页，照片原件已本地逐字节保存并在证据记哈希。此报告不撤销腕专项开／关／重启的有界结果，也不能继续声称整套UI正常。报告后未开串口、复位、烧录或要求设备动作，先PC侧定位；原因及与腕改动的关联未知，活动项见STATUS。

## 2026-10-20 INT1总路由与PA31清源电平（有界）

用户继续并重新确认同一板屏、原电池＋电脑USB、脱落电机线固定且人在旁，授权精确`17f1b775…`下载及60秒route观察。从`main@1fe850c`建立`codex/wrist-int1-hardware`，复用隔离目录的Product`20261020-215940-822`，没有固件源码修改或重编。461源码／29产物字节哈希、SDK及子模块锁、COM5／CH340位置1-1.1与禁Modem流控1、三镜像DryRun和retained钩子复核后，22:20:13首次write+verify退出0。下载仍仅写三镜像，无整片擦除或显式settings分区写入；完整本机路径及命令见[本轮证据](evidence/2026-10-20/wrist-int1-route-hardware.json)。

启动助手一次150ms RTS后RTC实际2000，真实UTC校正并读回；两次恢复总129／native0／小时和73／mask7c0000h／代次15、无采样错误，四阶段未采集及默认腕／路由关闭。用户确认屏幕、触摸、KEY1、时间及129正常。后续会话均无RTS／reboot／校时。人工触发`wf_wrist route 60 xneg`后，用户按“上边缘接近竖直、保持15秒后放平”操作并回复完成；实际连续保持及精确响应时刻未测。

完整event帧begin302652／end302659、validffff、bank0／WHO6a／XL20／CTRL3=44／CTRL10=94，CTRL4=20、PULSE／TAP=01、INT1／INT2／MD1／MD2均00；SOURCE85h／axes40h，原字节`26,c2,8c,ff,0d,f0`对应counts`−15834,−116,−4083`。pin.valid3，PA31 pre1@302658／post0@302659；随后SOURCE84h、平放running为0／0，累计1及event帧保留。该组支持本次内置AWT至PA31的醒态路由和清源前后电平变化，不是GPIO ISR、AON唤醒、稳定释放时延或手势识别率证明；单半轴axes40仍只记原始观测。

约21.5秒时UART一条running RAW只有`c8,fe,30,c0`四字节，助手断言中止；底层缺字节原因未定，未补字节或把该帧视为完整。显式stop后READY／end1／stop_verified1，after有效ffff、CTRL10=14及CTRL4／PULSE／TAP=00、PA31=0／0，allow1／两个IDLE0后22:26:36关闭。该窗口有正向事件与取消恢复，不能写成60秒到期。原助手还会将完整报告后的后台摘要拼入较旧帧，首个混合摘要不当一致快照使用；按route报告标记重解析的11份完整报告及1份不完整拒绝分别保留。

修正的本机助手只增加有界重读／报告分界，未修改固件。随后补60秒静置到期，用户按KEY1并放平，无第二次动作要求。相同日常start1618／RTC连续，新route start714970→sample774992（60022ms）到期，DONE／end2／stop_verified1／errors0；before／running／after均ffff，CTRL4=00／20／00、CTRL10=14／94／14、PULSE／TAP恢复00，PA31各0／0，观察0且event未采集。sample766227曾读SOURCE80h，bit0仍0，不能把基值写成始终84h；器件精确身份和保留位含义未解。

静置前后均native0／总129／小时73／mask7c0000h／代次15，未发steps stop／retry／save。幂等stop读回、allow1／两个IDLE0后22:34:14关闭COM5；用户最终确认屏幕／触摸／KEY1正常及129。现为原电池＋USB、松线固定，腕功能已关闭；没有本版非零原生计数保持、漏计、物理DEEP、IRQ／AON、专用亮屏、佩戴或功耗结论。PM软件计数和wake值仅留日志，不归因为腕唤醒。

## 2026-10-20 三阶段寄存器／XYZ与原生腕事件（有界）

用户明确要求“接下来烧录吧”，沿用刚确认的同一黄山派和屏幕、原电池＋电脑USB、松线固定及人在旁。复用PR #108／主线`521676b`的Product`20261020-195623-368`／BIN`df9c37d6…`，本轮没有固件源码修改或重编。461源码及29产物全部字节哈希一致，SDK及子模块锁定干净；COM5／CH340位置1-1.1、禁Modem流控1、三镜像DryRun及retained钩子复核通过。20:18:21首次三镜像write+verify退出0，无整片擦除或显式settings分区写入。启动助手一次150ms RTS后RTC实际2000，真实UTC校时并读回；恢复129／native0、18时51／19时22／20时0、小时和73、mask1c0000h及保存代次13。用户确认屏幕／触摸／KEY1／时间及129正常。

后续串口均无RTS／reboot／校时。60秒xneg四方向窗口取得新读XYZ及完整三阶段，但负X达阈值仅在窗口末端被捕获，不能证明稳定保持。一次xpos静止窗口因提示时序失配不算动作验收；改人工触发后，用户按真实翻腕方向“抬上边缘”，xpos窗口6个样本X约−16419至−16507、端点跨度10675ms，确定该姿态为负X，不能把这轮零事件判作正X算法失效。

最后匹配`wf_wrist start 60 xneg`／mask40h／latency15／threshold32，用户按“抬上边缘、保持15秒后放平”的指令操作并回复完成；实际连续时长未测。UART在sample2067196捕获`source85h／axes40h／observations1／errors0`；此前sample2066688的X=−8852（约−540mg），后续多帧接近−1g，来源随后回84h而累计1保留。该事件行没有同时保存完整XYZ，不量化精确动作时刻／600ms响应；observations为锁存来源次数。before／最后running／after均valid7ff、bank0／WHO6a／XL20／CTRL3=44，CTRL10=14／94／14、PULSE／TAP=00／01／00；启用前及停用后新读SOURCE仍84h，排除仅为旧缓存，但保留位含义与器件精确身份仍未知。

60022ms到期后DONE／stop_verified1／errors0，幂等stop读回READY，allow1／off1／own_idle0／sdk_idle0，20:54:38正常关闭COM5。全程129／native0／小时和73／保存代次13保留；这轮没有新的非零原生计数准备，不替代首轮native22保留证据。用户最终确认屏幕、触摸、KEY1正常，步数129。主机解析漏数字键、放行后额外查询无回执、触发超时和唤醒等待无回执等失败均保留，未伪装成成功动作窗口；详见[本轮设备证据](evidence/2026-10-20/wrist-register-snapshot-hardware.json)。

本轮证明一次内置AWT来源触发与清除、配置恢复及已有总量／小时保留。没有PA31 IRQ／AON、专用亮屏、佩戴识别率／误触发率、物理DEEP或功耗证据；INT输出与板上接线仍须核对，活动项只回STATUS。

## 2026-10-20 原生腕部诊断首轮（历史83c9bb50，有界，事件未证）

用户继续并新确认同一板屏、原电池＋电脑USB、松脱电机线固定且人在旁，授权精确`83c9bb50…`的下载及约30秒原生腕事件／停止／计步保留观察。复用软件PR #106、主线`827ca73`产物，无新源码／编译；461源码（459字节同／2仅Git换行）和29产物、SDK锁、COM5／CH340位置1-1.1、禁Modem流控1、三镜像DryRun及retained钩子核对通过。旧总量107／小时51／代次10已clean，首次三镜像write+verify于19:29:51退出0；初始单次150ms RTS后RTC实际2000，真实UTC校时并读回，新版恢复107／完整小时及代次10、native0。

用户短走后回报129、看到当前小时柱且回接USB；读回native22／总129、18时51／19时22／mask0x0c0000、自动保存129／代次12／clean。只作非零计数准备，不是精度或自然跨整点实验。随后`wf_wrist start 30 xneg`接纳，配置写后读回成功，mask40h／latency15／threshold32；静止约5秒及用户四方向缓慢倾斜窗口内均`source84h／axes00／observations0／errors0`。UART已捕获30023ms的软件到期、DONE／stop_verified1；末端GetOverlappedResult及清理WriteFile拒绝访问，原助手退出1、停止／allow无回执，用户说动作已完成并听到电脑设备重连声。连接中断是可能解释，底层原因未证，原失败保留。

同一COM5重开，无RTS／reboot／校时，RTC连续、原生会话标识不变；再读到同一DONE／end2／stop_verified1且native22／总129／小时73／代次12未变。随后幂等stop读回READY／end1／stop_verified1，allow1／off1／own_idle0／sdk_idle1明确回执，19:35:46正常关闭串口。用户确认屏幕、触摸、KEY1均正常，USB已接稳。该结果支持有界配置／到期清理及非零计数保持，不证明正向腕事件、动作识别效果、活动中取消、识别连续性／漏计、物理DEEP或功耗。

运行中FUNC_SRC2的84h在目标手册含固定零位的bit7／bit2，不作为有效腕事件；WHO6a不唯一，当前无原始XYZ及启用前／停用后源寄存器新读值，不能区分映射／器件身份与半轴条件。停止后的source字段仍是历史缓存。先核验观测链路，不判内置算法不足，也不恢复旧软件pose；[本轮证据](evidence/2026-10-20/native-wrist-hardware.json)保存命令、原话、失败和日志哈希，活动项只回STATUS。

## 2026-10-20 真实小时柱与检查点迁移（同版）

用户授权烧录并重新确认同一板屏、原电池＋电脑USB、松脱电机线固定且人在旁。复用软件PR #104／`761b516`的精确Product`2a1a39aa…`，459源码／29产物、SDK及子模块锁、COM5／CH340位置1-1.1、禁Modem流控只读1、三镜像DryRun和retained钩子复核通过；旧版预读前两次hold无初始回执退出，未显式复位／校时，后改有界等KEY1回执。成功预读旧56／generation6／clean后，首次三镜像write+verify于18:12:19退出0，没有新构建、整片擦除或显式settings写入。下载中“无法按键点亮”的迟到回复不作为启动后故障，随后用户明确确认唤醒。

下载后仅startup单次150ms RTS；RTC实际2000，校回真实UTC并读回，旧总量56／native0／代次6恢复且旧小时仍未知，当前18时仅有局部零观测。用户原电池拔USB续走反馈56→83／出现小时柱／已接USB；四次回读跨71秒均为总量83／原生27／18时桶27，检查点83／generation8／verified1／dirty0／mask一致，无手动save／stop／retry。随后一次普通SDK reboot无RTS／校时，RTC连续且完整24桶／mask、83及generation8恢复，原生重新0。

用户对页面／KEY1保留及续走整组回复83→107／小时柱上方51／其他均正常／已接USB；不扩大为独立逐项计时。最终四次回读跨超过60秒为恢复83＋原生24＝107、18时27＋24＝51，自动检查点107／generation9／clean／mask一致且代次不变。hold释放命令有allow1回执，但10秒后最终PM查询无即时回复，助手退出1，保留此失败；该段PM输出allow1／off1／own_idle0／sdk_idle0不证明物理DEEP或无回复原因。随后有界等KEY1核对无新启动／校时，仍为107／小时51／generation9；明确收到allow1，18:29:51关闭COM5，最终off0／own_idle1／sdk_idle1。原电池＋USB、松线固定未变，本轮设备闭环完成；当前活动项只见STATUS。

完整命令、失败、原话及本机日志哈希见[本版证据](evidence/2026-10-20/hourly-steps-hardware.json)。启动0x6b探测附近I2C错误与后续采样错误0分开；固件自主充电输出不是手动启充或测流。第一次查询已clean，未量化精确保存延迟；行为迁移没有raw Flash版本dump，普通reboot不等于物理掉电／写入中断。真实跨整点／午夜、精度、Flash原子性／磨损、物理DEEP、电流和续航未证。

## 2026-10-19至20日 今日步数保存与重启恢复（同版）

用户在软件PR #102／`79861bd`交付后要求继续，确认同一板屏、原电池＋电脑USB、松线固定且人在旁。复用Product`20261019-212437-661`／BIN`e7cca572…`；459源码中457字节一致／2仅行尾变化、29产物、SDK锁、COM5／CH340位置1-1.1、禁Modem流控只读1、DryRun及retained钩子复核后，首次三镜像write+verify于22:18:00退出0。没有新源码、构建或整片擦除；固件随后自主写入检查点是本轮验证对象。

初始一次150ms RTS启动确认Product／CO5300／FT6146和early禁充verified1／profile1；RTC从2000校回当前UTC并读回，日常有效0，存储available1／restore0／dirty1，22:19:14释放hold并关闭COM5。用户拔USB走动后回报“当前步数40，已接入usb”，仅用于非零保存值，不按“约20步”的指引推精度。回接首次状态已保存同日40／generation2／verified1／dirty0，持续超过60秒的四次查询代次不变；全程没有save／stop／retry，所以可确认自动路径保存和该静置窗内不重复写，但未直接捕捉dirty40→clean或量化写入延迟。

一次SDK `reboot`前后读回UTC14:24:16→14:24:26，无补校时／RTS；新启动restore1／saved40／generation2，原生计数0，而日总量有效40／restored1，采样错误0。随后单独一次150ms RTS确实使RTC回2000：两次日总量valid0，Flash40仍保留；以发送时真实UTC校时后，两次日总量恢复有效40／restored1，没有重复加40。两次阶段均释放hold、正常关闭COM5；未知RTC窗口仅由串口生产者状态证明，未单独让用户观察短暂`--`画面。原生参数未改，启动0x6b探测附近总线错误与采样io_errors0分开记录，不当作算法故障。

10月20日接续，用户确认原电池仍接、电脑日期20日、屏幕约16:19且步数0；COM5／位置／禁Modem流控只读复核。无复位／校时读取RTC当日、日总量0／restored0、同日检查点0／generation3，关闭后重新生成非零值。用户0→30回接USB，自动保存30／generation5；一次普通reboot保持RTC08:24:26→08:24:36UTC，无RTS／补校时，原生0与恢复日总量30分开。用户按整组页面／KEY1／续走指引回复“还是显示30”，又走后56并更正USB已接；不逐项扩为组件／详情／KEY1全部独立通过，也不用所报16步计算精度。最终四次查询跨越60秒均为native26／日总量56／restored1、采样错误0、检查点56／generation6／verified1／dirty0，未发save／stop／retry。16:29:20释放hold并关闭COM5，allow1／off1／own_idle0／sdk_idle1；沿用原电池＋USB、松线固定，没有新烧录、原生参数或充电控制改动。

[首日证据](evidence/2026-10-19/steps-persistence-hardware.json)与[接续证据](evidence/2026-10-20/steps-persistence-continuation.json)保留命令、日志哈希与反馈，当前进度只见STATUS。当天首次查询均已clean，不量化写入延迟；跨日后状态不等于午夜瞬间连续记录。普通重启与RTS均不是物理拔电／Flash写入中断试验；掉电原子性、磨损、真实DEEP、功耗、精度及长时换日仍未证。

## 2026-10-19 运行期今日步数版下载与观察

用户授权烧录验证，确认同一板屏、原电池＋电脑USB、松脱电机线已固定且人在旁。复用PR #100／`b7d9edc`的Product BIN`4cd7c09b…`，457源码中440字节相同／17仅LF与CRLF变化、29产物重哈希、SDK锁／三镜像DryRun／retained钩子复核通过；COM5／CH340首次write+verify于20:43:53退出0，没有重新构建、整片擦除或充电参数修改。

一次150ms RTS采集取得Product／CO5300／FT6146和early禁充verified1／profile1，RTC重新同步当前UTC并读回。日常原生计步phase2／counter_valid1，WHO0x6a／阈值0x10／去抖0x6e，两次缓存total0／valid1、I/O与一致性错误0。20:45:20助手退出0、PM allow恢复1并关闭COM5；自然息屏后own_idle0／sdk_idle2、enter0，不把黑屏或服务释放IDLE当物理DEEP。VBAT约4.166V／估算98%只是固件输出。

关闭串口后用户确认组件／详情有数字，放稳15秒0→0；拔USB保持原电池，两组各人工50单脚步，第一组0→57，第二组按自然息屏后行走／KEY1唤醒指引为57→113。额外动作未明确，记录增加57／56而不计算误差率；仅支持同版计数到UI及息屏区间后增量，不证明佩戴精度、物理DEEP或60秒轮询执行。用户所说“步数列表无数据”已定位为小时图“暂无数据”，符合仅今日总量、未采集小时桶的契约；其余三项缺失值／说明返回位置／KEY1回表盘／重开总览均反馈正常。

原电池保持、回接USB后用户仍见113。不带启动／校时选项的一次有界回读：RTC当前、原生start1567延续，无完整启动序列；两次原生与今日总量均113／有效、采样错误0，支持这次回接运行连续。PM软件enter／exit9次仅作路径证据；最终allow1／off0／own_idle1／sdk_idle2，20:56:00正常关闭COM5，没有stop／retry或手动充电／电机命令。启动探测0x6b附近的一次I2C bus error／9clocks复位单列，不将后续采样错误0扩大为整个启动无I2C错误。[精简证据](evidence/2026-10-19/native-daily-steps-hardware.json)保留版本、日志哈希及原话；当前为原电池＋USB／松线固定，活动项只见STATUS。

## 2026-10-19 活力指标版下载与页面反馈

用户授权烧录验证，并确认同一黄山派及屏幕、原电池＋电脑USB、脱落电机线固定且人在旁。复用PR #98／`2f78f53`的Product BIN`18db1984…`；425源码字节一致／29份仅LF与CRLF不同，29产物及SDK／子模块锁、三镜像DryRun／retained SRAM钩子核对后，COM5／CH340首次write+verify于19:56:24退出0。没有重新构建、改充电参数、整片擦除或显式写settings分区。

开口初段见电源输出，之后一次150ms RTS采集取得Product／CO5300／FT6146及early禁充verified1／profile1。RTC由2000恢复当前UTC并读回；软件VBAT约4.16V／估算约97%仅是固件采样，不是独立表测或SOC准确性。19:57:52助手退出0，COM5释放，allow=1／off=0／own_idle=1／sdk_idle=2；未在该窗口观察自然息屏，没有手动充电、传感器、电机或raw寄存器命令，也不推断物理深睡、电流或续航。

关闭串口后，用户分组三次确认单一菜单／五组件入口、四卡缺失值／连续滚动／说明返回及短睡KEY1恢复／回表盘／重开总览正常；两种新增quarter入口临时替换后已恢复。仅记同BIN的有界显示／触摸，不记真实活动数据、精度或新充放电结果；长睡、定向DIM与提醒仍无新增实机覆盖。最后沿用BAT＋USB／接线固定，UART保持关闭。[精简证据](evidence/2026-10-19/activity-page-hardware.json)保留版本与反馈边界，活动项见STATUS。

## 2026-10-19 电机断线与板载能力方向

用户明确反馈“当前电机接线已经掉了”，因此当前不再继续振动功能或设备验收。历史短振、设置与提醒结果只对应原连接条件，不作为当前电机仍接好的证据。软件候选准备阶段未重新确认供电；随后上板先确认“仅USB、未接电池，松线已固定”，再由用户切换原电池供自然走动；仅电池时用户确认屏幕能显示／唤醒。未增加传感器或电机接线。

用户优先利用现有IMU、环境光和地磁，当前先推进IMU，并要求先测芯片内置检测，再考虑有对比证据的软件替代。型号、能力和驱动风险见[选择与验证](HARDWARE-CAPABILITIES.md)，实际开关机路径继续后置硬件核验。官方[黄山派硬件资料](https://wiki.lckfb.com/zh-hans/hspi-sf32lb52/hardware/board.html)列有板载MEMS麦克风、Class-D功放及外接喇叭接口；音频采购先核实际缺件。PPG已到手但未焊排针的10月14日记录仍为物料证据，实物是否变化须在接入前确认；不凭优先级调整开展采购或飞线。

首次计步候选BIN`2ebd08a1…`在COM5／CH340／位置1-1.1三镜像write+verify退出0；一次150ms RTS启动见early禁充verified1／profile1及无电池约172–177mV时低电压拒充，未发启充或电机命令。probe因Product未启用I2C3失败，尚未读地址；17:00:26正常关闭。修正版BIN`cb5e73c8…`重核／下载verify通过，0x6a识别及15秒静置0计数、停止读回成功。

首组电池计步回接时，脚本未显式切换RTS仍取得冷启动和RTC归零，缓存丢失；不能据此判断电池掉电或硬件计步失效。用户指出[官方RTS开口说明](https://wiki.sifli.com/self-check/SF32LB52x-HW-Self-Check.html)，在对应串口高级属性勾选“禁用Modem流控”，只读回`DisableModemOutHandShake=1`。之后稳定供电重开串口及一次电池回接均无启动日志，RTC／原实验快照连续；未测RTS波形，不扩为所有重启原因已证实。

第二组120秒电池行走的原生计数最终70，到期停止确认／读写错误0。用户澄清人工约30组左右脚且完整往返不严谨，约60仅是所数动作的参考，不能据70计算精度误差。18:46:06助手正常关闭，计步停止、allow=1／off=1／own_idle=0／sdk_idle=1；剩余全局IDLE未定位，不声明物理深睡。最后确认原电池＋USB、松线固定；已有自动充电状态被观察到，无手动启充／电机命令或新充电验收。[本轮证据](evidence/2026-10-19/imu-native-pedometer-hardware.json)与[STATUS](STATUS.md#current)分别保存版本化结果和唯一下一步。

## 2026-10-18 2048版下载与启动（10月19日显示反馈）

用户明确“继续，当前仅usb，电池未接，烧录吧”后，复用PR #93／`7a8cc99`已验证Product BIN`de21700f…`。CH340 COM5当次枚举、429源码／29产物、实际SDK／子模块锁、三镜像DryRun和retained钩子检查通过；首次三镜像write+verify于22:11:44退出0。无新源码／编译或充电参数修改，下载仅写清单三镜像，没有整片擦除或显式settings分区写入。

一次150ms RTS启动采集确认Product／CO5300／FT6146初始化及early禁充verified1／profile1；无电池ADC节点95–178mV、估算有效性0，自动逻辑保持低电压禁充。首次采集因WinError5中断并留在PM hold；随后恢复脚本先allow再有界hold校时，未主动复位，但重开串口后又出现完整启动日志，原因未定，不记连续无重启通过。RTC同步并读回14:14:18UTC，最终allow=1／off=0；恢复采集退出0，22:14:28结束并关闭串口，未观察自然息屏。一次charger status包含可清已退出故障锁存的REG09 raw读取，没有手动充电启停；日志有固件自主闹钟保存。

10月19日用户对启动后屏幕问题回复“正常显示表盘或界面”，仅确认本BIN有界显示正常。尚无2048菜单进入／四向滑动／重开／返回或睡醒的实机反馈；驱动初始化不等于触摸验证，ADC节点读数不等于电池SOC或独立表测。完整命令、退出码、日志哈希和反馈边界见[精简证据](evidence/2026-10-18/game-2048-hardware.json)，活动项只见[STATUS](STATUS.md#current)。

## 2026-10-18 电池菜单修订版下载与有界验收

用户重新确认同一设备、断电池／仅电脑USB、接线固定且人在旁后，PR #91／`dfe26b1`的精确Product BIN`ce007a7e…`在CH340 COM5首次三镜像write+verify退出0（15:40:20）。419源码／29产物、实际SDK／子模块锁、DryRun和retained钩子复核通过；无新源码或编译，只复用已验证候选。

一次150ms RTS仅USB启动采集取得Product／CO5300／FT6146初始化、early禁充verified1／profile1，无电池节点约172–178mV时估算有效性0、低电压禁充且CEB=1。RTC从2000校准至当前UTC并读回07:41:00UTC，allow恢复1、自然息屏后15:41:15正常关闭串口；一次status含可清退出故障锁存的REG09 raw读取，无手动充电启停、电气测量或显式settings分区写入。

关闭串口后，用户对“拔USB接回原BAT，应用菜单无电池，再从设置→电池及电量组件各进入并返回”回复“均正常”，记本BIN受影响入口有界通过。没有新的照片／数值／计时，未单独要求两种菜单布局切换或重做睡醒／USB刷新；原BIN`7b4c5768…`的相关反馈仍按下节单列。串口一直关闭，不由此推出SOC校准、物理终止、电流或续航结论。[本版精简证据](evidence/2026-10-18/battery-menu-hardware.json)，活动项回[STATUS](STATUS.md#current)。

## 2026-10-18 正式电池页下载与仅USB启动

用户回复“继续”并重新确认同一黄山派／屏幕、断电池／仅电脑USB、接线固定且人在旁后，已合入PR #89／`71fc716`的Product BIN`7b4c5768…`在CH340 COM5首次三镜像write+verify退出0。419源码／29产物、锁定SDK／子模块、三镜像DryRun与retained SRAM钩子复核通过；复用已验证产物，没有重新构建或修改充电控制。

保持仅USB的一次150ms RTS启动采集确认Product／CO5300／FT6146初始化，early禁充verified1／profile1；无电池节点约172–178mV时估算有效性0，自动逻辑因电压保护保持禁充、CEB=1。RTC从2000重新校准至当前UTC并读回，allow恢复1后自然息屏，15:14:08正常关闭串口。一次status含顺序raw REG09读取，可清已退出的故障锁存；没有手动启停充电或电气测量。启动时沿用已有设置／布局／闹钟恢复，日志有固件自主闹钟保存；下载仅写清单三镜像，没有显式settings分区写入。

用户随后对拔USB接回原BAT后的第一组反馈“应该是正常的”，照片显示`15:20／~99%／4.16V／未充电／USB 输入无效／电压估算，仅供参考`，可见文字完整、无明显重叠。最后一组中用户要求应用菜单不需要电池，仅保留组件与设置入口，并回报“其他均正常”：据此记卡片进入／返回、电池页自然息屏KEY1恢复、保持原BAT插USB退出覆盖后输入有效及充电状态刷新有界通过；应用菜单步骤被新决定覆盖。无独立计时或额外数值，照片和页面电压不等于校准SOC或表测电压。串口一直关闭，无新设备访问；后续菜单修订候选不能继承本BIN硬件结论。命令、哈希、反馈和边界见[本版硬件证据](evidence/2026-10-18/battery-page-hardware.json)，活动项只回[STATUS](STATUS.md#current)。

## 2026-10-18 电压估算版下载与仅USB启动

用户重新确认同一黄山派／屏幕、已断电池、仅电脑USB、接线固定且人在旁；已合入PR #86／`42a29f5`的Product BIN`fc4d6703…`在COM5／CH340首次三镜像write+verify退出0。415源码／29产物及SDK锁复核一致；retained SRAM强钩子与false返回路径检查通过，没有重新构建或改充电参数。

仍仅USB的一次150ms RTS启动捕获确认Product、CO5300和FT6146初始化，early禁充verified1／profile1；无电池VBAT约172–178mV，自动逻辑因低电压禁充，电量估算有效性为0。一次status含顺序raw寄存器读取，REG09可能清已退出故障锁存，不将其与缓存或物理停流混同。RTC从2000重新校时至当前UTC并读回，allow恢复1后自然息屏；13:59:57正常关闭串口。没有手动start／stop；下载／启动记录PR #87已合入`ca25f42`。详见[本版硬件证据](evidence/2026-10-18/battery-estimate-hardware.json)，活动项回STATUS。

用户随后按拔USB接回原BAT的指引回报电量页`~91%／4.04V`，无表；换接后时间变`--:--`，已连接同步。保持BAT后插USB，回报充电`~94%`、比例环大致一致，其余触摸返回原页／同次不重弹等指定步骤无问题；普通页面自然息屏→KEY1后百分比“几乎开屏就有显示”，无独立计时。据此记同BIN有界显示／交互通过，不将页面4.04V当万用表读数、91→94当准确SOC变化或定量时延。串口一直关闭，无额外烧录／复位／测量；当前沿用BAT＋USB验证指引，未补新电气或RTC保持证据。

## 2026-10-17 充电画面同版烧录与启动

用户重新确认同一设备已断电池、仅电脑USB后，已合入PR #83的Product BIN`e9c07669…`在COM5／CH340首次三镜像write+verify退出0。仍仅USB的一次150ms RTS采集取得LCD／FT6146初始化、early禁充及参数回读；ADC约172–178mV，PG=1／CEB=1，自动会话因低电压拒绝启充。RTC重新校时读回后恢复`allow=1`，自然息屏；22:38:00正常关闭串口。

随后用户按步骤拔USB、接回原电池，在普通页自然息屏后插USB，观察充电画面并触摸退出、保持USB约30秒，对整组回复“均正常”；记插入唤屏、画面、触摸原页恢复及不重弹有界通过。第二组保持原BAT，每次拔USB至少1秒重插，验证正常亮度KEY1退出且不重弹、另次充电画面自然息屏→首次KEY1唤醒→再按退出，用户回复“正常”。两组结束时回报为BAT＋USB、普通页面；两组未重开UART、额外复位或再次烧录，没有新电流、电压表、温度或终止实验。

用户之后主动回报“当前已显示已充满”；任务内无后续固件变化或设备访问，沿用最后验收BIN`e9c07669…`记录为**满电文字显示已观察**。未重述接线或所在页面，没有满电环颜色、自动唤屏过程、精确时刻、芯片寄存器或电气读数；DIM定向、FULL环／不抢屏及真实终止仍未验。详情见[同版证据](evidence/2026-10-17/charging-ui-hardware.json)，活动项回[STATUS](STATUS.md#current)。

<a id="battery-field-20261017"></a>
## 2026-10-17 用户现场电压与低压启动反馈

用户报告用电压表及可调电源直接供电比对手表电压，误差约0.01V，未保留具体设定点、原始读数／时间或电源限流记录。记录为**用户口述的准确度观察**，不生成虚构数据，不改ADC校准参数，也不能证明全量程／温度精度或准确SOC。

可调电源接在**BAT接口**；用户观察低于约3.3V时按键不能点亮屏幕，并推测整板未启动，硬件人员认为与内部LDO有关。已确认的是入口和按键／屏幕现象，整板未boot及LDO因果仍未以UART／节点电压确认；不能当成芯片UVLO、电芯放电下限或SOC=0%。不要求为此继续降低真实电池电压。USB→SYS在低BAT时是否启动并恢复充电须另验。

随后用户确认可调源完全断开、恢复原ZCLP500电池＋USB，电池报告3.96V；硬件人员可用已调零的直流mA钳表分辨约80mA，只夹电池一根独立导线，并有摄像测温设备。尚无电流／温度原始数值、保护板专用证据或新充电结果；热像表面温度与接触测温分开。用户已要求实现插USB自动充电和屏幕反馈，软件／设备状态见[自动充电契约](CHARGER-PREFLIGHT.md#usb-auto-charge-20261017)及[STATUS](STATUS.md#current)，本节不宣称已启充或终止通过。

用户随后提供商品页图`codex-clipboard-805de803-6f06-4689-99d9-9f69c922acb6.jpg`：型号LP902030、500mAh、标准0.1C、快速／最大0.5C，20℃以下最大0.2C、充电10–45℃；图中0.5C约2.5h是商品标注，不是本机时长。它尚未与实物ZCLP500标签和保护板专用参数独立对应。用户选择200mA现场方案并接受20–45℃条件；固定NTC不能实施低温降流，200mA／4170mV及终止行为仍需实测。

用户确认断开电池、仅接电脑USB后，Product 200mA候选于2026-10-17在COM5完成三镜像write+verify，随后受控150ms RTS读取到启动回执。固件、LCD和FT6146触摸驱动初始化成功；启动时USB输入有效但无电池，软件读到VBAT约178mV，状态为`reason=voltage`、`automatic=1`、`cycle_locked=1`，REG02已为`0x18`，保持禁充。这是**烧录／启动及无电池误启充拒绝已确认**，不是电池充电、电流、温度或终止已确认。原BAT未在本次启动后接回。

同日用户随后恢复BAT＋USB，确认3.96V／USB OK／充电异常／芯片故障。无显式复位的串口开口取得一次完整启动，启充前PG=1／REG09=0x20导致停充锁止，后续raw为PG=1／REG09=0；运行ADC约3959mV。读清的首次输入故障与后续当前状态分开保存，不能推断VIN真实过压／欠压幅度、USB线故障或芯片损坏；也没有充电电流／温度或成功启充证据。[修正依据](CHARGER-PREFLIGHT.md#vin-entry-qualification-20261017)不将故障后读零直接当实充通过。

用户再次确认断电池仅USB后，输入资格修正版BIN`7d366c58…`前两次下载在stub连接阶段失败101；用户拔USB重插后第三次三镜像write+verify成功。受控RTS启动、LCD及触摸初始化正常；无电池约177mV仍禁充，REG02=18、PG=1、首次fault=0，尚未取得真实BAT＋USB资格恢复或启充结果。前两次失败与本次成功分开保留，不推断stub失败的电气根因。

随后该版实际BAT＋USB的采集中，首次VIN记录0x20经资格确认通过，CEB=0、下一采样REG08=0x52，用户确认充电中；软件ADC约4.02V，不是万用表／钳表实测。两次串口开口伴随完整启动，未显式复位不代表无扰动。用户再拔插USB后报告充电异常／通信失败，未留意是否跟随息屏；已确认拔USB、仅电池，不把这段记稳定充电或已物理确认停流。

关屏资源冲突的设计依据与候选借用见[充电契约](CHARGER-PREFLIGHT.md#charger-lcd-bus-20261017)：官方EPRO的R42／R43上拉至VCC_3V3，SDK关屏拉低PA26并将充电I2C2脚PA10／11改GPIO。当前没有PA26→rail完整原理图闭合或实物电压波形，不用软件引脚读回代替真实3.3V／电流测量。共享资源版`da6a2872…`已三镜像write+verify；随后读到约3.98V及芯片充电状态，用户确认BAT＋USB，具体接回时点未知，采集因WinError5异常结束。用户再拔插USB显示“已停止／输入变化”；PA44的VBUS检测边沿改由PG确认有效性的[运行期软件修正](CHARGER-PREFLIGHT.md#usb-input-events-20261017)尚待同版实机拔插／息屏回归，没有新物理电流或温度结果。

输入事件修正版`8a9f7bb6…`已在用户重新确认断电池／仅电脑USB后完成三镜像write+verify（退出0）；本次没有再开串口或额外RTS。用户接回BAT后，对拔USB至少1秒再插入自动充电、自然息屏约30秒／KEY1的整组步骤回复“现象正常”；记为有界屏幕回归通过，没有独立串口／物理波形或逐次计时记录。

随后用户回报“使用电流钳表测试，确实是200mA，波动在±3mA左右”，推测可能为测量误差。沿用此前已确认的单根电池线／直流调零测法，将其记录为**用户现场测得约200mA的物理电流证据**，与固件名义请求一致；本次同步电池端电压、最高表面温度、读数时长、仪表精度及原始序列未提供。±3mA可能含真实调节波动与仪表影响，不能当校准精度或全工况上下限。此结果不覆盖CV降流、4170mV物理限压、真实done／停止电流和3mA终止阈值。

<a id="meter-adapter-20261017"></a>
## 2026-10-17 万用表转接调查（资料已核，实物未核）

调查基线 `9ce1583`，本轮没有构建、烧录、设备访问、启充或新物理测量。当前使用 SF32LB52-ULP 黄山派，软件目标 `sf32lb52-lchspi-ulp`；**实际 PCB 修订与充电 IC 丝印仍未确证**。以下是官方核心板 V1.2 设计依据，外包文件名、内部 V1.3 sheet 标题和实际装配须分开；不能直接作为现板接线步骤。最新已记录设备为提醒振动版 `dd2a9c73…`、振动关闭／仅 USB；这是前序收尾，不是本轮现场确认。

来源：本轮读取[立创官方硬件页](https://wiki.lckfb.com/zh-hans/hspi-sf32lb52/hardware/board.html)及[思澈硬件页](https://wiki.sifli.com/board/sf32lb52x/SF32LB52-%E9%BB%84%E5%B1%B1%E6%B4%BE.html)。两页均解释 CN3 三组断点，立创页特性为 AW32001ECSR，旧思澈页仍为 SY6103；网页中默认约 450mA 不是当前 Product 的 80mA 配置或电池许可。

官方 EPRO URL 见[版本与机械证据](#版本与机械证据)，本轮只在内存解包：20,092,174B，SHA256 `61065a6b55fedf6b9a67f69013560476748bb5ac7dd4841563924a358f760a96`。`project.json:25398–25428` 与 `14.esch:395–399` 指定 CN3 为 **XDZ127-2-15-S-1.0-G1／C19268856，2×15P、针距及行距 1.27mm、公排针、立贴、配合针长 4mm**；PCB `e4947da8b8a84953a988023242fbea49.epcb:4290` 位于 TOP。封装 `861137f9c233408ebb4578355f001054.efoo:25–54` 为奇偶双排：pin1/2 同端，29/30 另一端。实物 pin1、插接面、屏幕／FPC／支柱空间须独立确认，不按照片左右猜号。

已渲染核对包内关联的[连接器尺寸图，第1页](https://atta.szlcsc.com/upload/public/pdf/source/20231121/132ADD8FE50D9D5F7A5EBF788BB0A2C5.pdf)：接合针距／排距均1.27mm，方针0.4mm；PCB焊盘外展尺寸不能当接合排距。尺寸图不证明现板装配或候选母座的咬合。资料取得采用 `urllib.request.urlopen`，EPRO以 `zipfile`／逐行JSON读取；尺寸图用bundled Python的pdfplumber渲染后检查，系统Python缺少fitz的首试已改用现有依赖，不安装新工具；未做CAD DRC或成品通断。

| 官方 CN3 | 设计连接与测量边界 | 状态 |
|---|---|---|
| 1／2；3／4／9／10 | 前者 USB_VBUS_5V，后者 GND；电流表不能跨接电源与地 | 图纸 verified；实物 blocked |
| 5 → 6 | CN1 正端 VBAT_S → 充电器 BAT／模组 VBATS 检测网 VBAT；断桥可测净充放电，D18 电池侧漏电不经过此点 | 图纸 verified；串表 planned |
| 7 → 8 | 充电器 SYS 输出 VSYS_S → VSYS 下游，再经负载开关到 VSYS_1；适合固定供电下亮／息屏稳态对照 | 图纸 verified；串表 planned |
| 11 → 12 | VSYS_1 经 U4 LDO 得 VCC_3V3_S → VCC_3V3；只含特定卡座／屏幕接口等支路，电机与 RGB 用模组另一 VDD33_VOUT | 图纸 verified；定位测量后置 |

网络坐标沿用[测量路径表](ACCEPTANCE.md#first-power-session)：同 PCB `:4060,4312–4323,5175,5178`；原理图 `SHEET/bfbe9dd79a064614aebc68082ceec943/14.esch:706–710` 要求正常补通 5–6、7–8、11–12。CH340 经 VBUS_5V→CH_3V3，位于 VSYS 测点之外；UART／调试信号可能形成反向供电。三轨有上下游关系，不能相加当整机功耗；单独“3.3V”字样也不能代表所有 3.3V 负载。

### 候选转接板：不能按原工程认定可直插

[heiyt 黄山派转接板](https://oshwhub.com/heiyt/huang-shan-pai-zhuan-jie-ban)页面声称 2×15P 1.27→2.54mm，标注复刻成本 ¥5；这不是含连接器／代焊／运费的成品报价，也没有确认在售。页面无 BOM 预览，但已取得完整[EPRO 附件](https://image.lceda.cn/oshwhub/project/attachments/7434f58264294609bb4dbd2e6ed9511c.epro)：63,941B，SHA256 `0cce45146c2ce9a1b9e79fb1451e4b1016909e60e377c3ae59b2d3cdc288a84c`。

- **库选型不等于实际装配**：EPRO 为 U1 关联 X1321WV-2x15J-C40D18／C5243460（1.27mm 公针），H2 关联 2541WV-2x15P／C25503138（2.54mm 公针）；这是工程库配置 verified，不是成品装配证据。用户随后补充的3D预览中，1.27mm侧只显示留空焊孔，没有连接器模型；未显示模型也不能独立证明实物未装。前序“双方均为公针”必须限定为按该库选型装配的情形：若装公针，不能直插官方CN3公针；若取得裸板，可评估装配匹配排母，仍须核焊脚尺寸、安装面及完整映射，不能仅因库项判定PCB不可用。包中未使用的X1321FR排母库项也不构成已装母座证据。
- **针序未闭合（blocked）**：`PCB/7bbac016b8184833a0209e6ed33d8b6d.epcb:569–632` 为 U1→H2 同号网络；但候选 21／22／27／28 设计接公共 GND，并有走线和双面铺铜定义（`:330,356–358,428–441,482–501`）。官方同号为 SPI／UART_RXD／KEY2，官方 GND 为 3／4／9／10；候选恰等于 `31−n` 反序，可能对应作者装配方向，**不能由此证明实际兼容，也不能断言任意方向必短路**。若采用同号装配，会把这些信号接地。最终必须离板核完整 30 脚映射，不能照抄 H2 数字为官方 CN3 数字。
- **没有工程内自动镜像**：U1／H2 均 TOP、90°（`:565,599`），封装 pin1/2 同在负 X 端、奇偶两排；改母座、翻面或添加双母线束都须重新核实际接合面。不能承诺简单换件即可用。额外线束也增加接触电阻、压降及错位风险。
- **测点与机械待核（planned／blocked）**：工程分别保留 P5/6、P7/8、P11/12 网络，具备引出可能；能否对应现板正确测点取决于最终映射。整排接口覆盖跳帽时，须在已对应的 2.54mm 侧补通另两对、目标对可拆短接；验证无永久并联铜桥。连接器高度／插针尺寸／咬合长度、屏幕与 FPC 干涉、支撑和绝缘仍未知。

结论：**PCB仍可作为复用候选，留空接口提供选装排母的可能，尚未确认成品可直插。** 优先获得已焊好匹配母座且带完整针序／装配图的成品或代装件；若无法证明上述条件，可选通用 2×15P、针距／排距均 1.27mm 的母座到 2.54mm 的逐针独立转接成品，或匹配 BAT 插头的可拆测流线束。均先确认规格，不新增画板任务。满足装配／无源核验后，可免去用户自己的细间距焊接；仅有裸 PCB 做不到。采购参数和 A/B/C 计划见[基础测量计划](ACCEPTANCE.md#meter-plan-20261017)，当前安排只在 STATUS。

<a id="reminder-recovery-20261017"></a>
## 2026-10-17 提醒固件下载中断与恢复

最终Product候选`dd2a9c73…`的两次下载日志分别止于96%与23%，没有verify完成或result.json，接续时下载进程均已退出。用户报告有／无电池均不能点亮屏幕；中断固件可能影响启动，尚未确定原因，不能据此宣称硬件损坏。用户再次确认电池断开、仅电脑USB、电机与线固定、人在旁；PnP识别CH340／COM5为OK，完整重写三镜像write／verify退出0；一次受控RTS后禁充verified1／profile1、默认OFF／request0和LDO3 EN0回读通过，用户确认显示／触摸恢复且无自振。标准／增强短提醒及关闭停止均获正常反馈；用户随后说明为使用仅USB禁充时无响应的KEY1接回过电池，标准段约3.96V，增强窗口也约3.96V，不能把两段记为仅USB。用户再次确认断电池后，VBAT回落约0.18V，软件按键辅助后续验收；增强request5随后记录30个GAP、29个next及到期reason1／OFF；用户确认约30秒自停、不重振、画面保留和关闭正常，周边VBAT约0.18V。15:42闹钟单独自然到期／增强／关闭正常，关闭档5秒倒计时仅屏幕且关闭正常；未形成混合队列，不记队列切换真机通过。临时闹钟原设置用户已记不清并接受保留改后记录。末次OFF／busy0／pending0／off_latch1，LDO3 EN0／PD0／code4，allow1／off1／own_idle0／sdk_idle0；15:44:53.607正常关闭、helper退出0、COM5释放，关闭档／仅USB。未发送启充或CLI pulse；电气、物理DEEP／KEY1和全量联合未验。详见[本轮证据](evidence/2026-10-17/reminder-vibration.json)，活动下一步只回[STATUS](STATUS.md#current)。

<a id="vibration-settings-20261017"></a>
## 2026-10-17 振动设置有界验收

用户本轮确认断电池、仅电脑USB、电机与线固定、人在旁；Product `ce4912c5…`在COM5三镜像write／verify退出0。两段采集各一个RTS和一个普通reboot，四次启动均有early禁充verified1／profile1；初始默认OFF／request0、LDO3 EN0。没有串口pulse或启充，振动由用户设置页手动改选触发。用户确认标准振感／自停、增强两下短振／停止／保存正常；曾多次手动改选，首段21个到期OFF及7个GAP不是一次点击或自动重复。

首段重启后错过20秒息屏窗，后续UART和收尾命令无回执，不记清理回读通过。受控RTS恢复并启动后hold，再做普通reboot；用户确认增强保留、重启／重入不振、触摸返回正常。随后关闭立即停止，两次取消reason2有日志；实际取消阶段／物理脉宽未定位。显示自行息屏后在hold下软件亮屏，用户确认关闭档保留、无自振、触摸返回正常；没有KEY1／物理DEEP或电池供电电机验收。

末次LDO3 EN0／PD0／code4，PERI_LDO为`00082719`（LDO2 PD1，不能称整个寄存器与初始`00080719`相同）。电机OFF／busy0／stop_pending0／off_latch1，allow1；显示仍亮，正常显示门禁own_idle1／sdk_idle1，未回读最终息屏后的0。14:39:19.863正常关闭、helper退出0、COM5释放，当前仍断电池／仅USB、振动关闭。UTC校时／读回不作RTC保持验收；温升、启动峰值、共轨余量、电气匹配与全量联合回归仍未测。[本轮证据](evidence/2026-10-17/vibration-settings.json)保留完整命令、日志哈希、失败及边界。

<a id="motor-supply-20261016"></a>
## 2026-10-16 LDO3前置与单次振感确认

沿用用户最近明确确认的断电池／仅电脑USB，新候选`4df9a03d…`三镜像write／verify退出0；启动OFF不主动开LDO3。每次显式pulse在PA20 LOW时临时借用LDO3，等待5ms后重查原截止／stop，再允许HIGH；OFF先核对LOW，后恢复本次EN／PD，SET和其他rails保留。当前RGB驱动关闭、PA32下拉，未来开启驱动编译阻断；物理共轨仍在，未测RGB实际电流。

两段采集各自RTS 150ms并核对启动禁充／默认OFF／LDO3 EN0。用户准备观察后19:03:31.122只发一次20ms，确认“感觉到短振并停止，没有异常”；随后明确要求长振，另选一次100ms于19:06:07.667发送，确认“振感明显，停止正常，没有异常”。两次各有独立持久化attempt标记，不清除旧标记、不自动重试／加长；同版无新烧录。两段原`PERI_LDO=00080719`、活动`00090719`、到期OFF后恢复原值均有日志，LDO3 code4与其他位保持；采样间的物理电压／脉宽仍未知。各次到期后才补stop，只证明已OFF的重复停止，不是活动取消实测。

两段均恢复allow1／own_idle0／sdk_idle0、正常关闭且helper退出0，末段19:06:24.536释放COM5；无额外启动banner／assert／HardFault或用户报告异常。RTC两次按当前UTC校时并读回，不作保持／漂移验收。此结果只关闭有人观察的两次短启停功能，未测启动峰值、VOUT2／R36／共轨余量、电流、温升、电池供电电机或硬件截止；未启充、无重复charger raw查询，不宣称全段禁充／零充电电流或新UI／KEY1联合通过。[实现契约](MOTOR-PULSE.md#supply-prepare)与[完整精简证据](evidence/2026-10-16/motor-supply.json)分别保留软件和硬件边界。下方只读EN0和首次未留意的结果仍属原版本历史。

<a id="motor-power-readonly-20261016"></a>
## 2026-10-16 外围LDO只读回读

用户继续后补`wf_motor_power`；再次明确确认仍断开电池、仅电脑USB，诊断版`a419023a…`三镜像write／verify退出0。受控RTS 150ms捕获一个启动，early禁充`verified=1 profile=1`、REG01=ac／REG05=1a，电机默认OFF/request0/off_latch1。18:31:25.137亮屏与18:31:45.115息屏后两次`PERI_LDO=0x00080719`，LDO2为EN1／PD0／code3，LDO3为EN0／PD0／code4；第二次仍有诊断hold，不是DEEP保持实测。

初稿把VOUT2误标为LDO2，虽编译成功但未下载。锁定SDK启动文档明确LDO2→VOUT1；[DS5203 V0.1](https://downloads.sifli.com/silicon/DS5203-SF32LB52-MOD-1%E6%8A%80%E6%9C%AF%E8%A7%84%E6%A0%BC%E4%B9%A6%20V0p1.pdf)物理第27页U0101-B明确LDO3→芯片pin14 VDD33_VOUT2，与模组pin17及下方板路闭合。因此**当前LDO3没有请求使能**是已取得的寄存器事实；实际输出电压、实物映射与电流仍未测，不从EN0直接宣称0V或回填此前20ms没有振动。

查询单次读取同一寄存器字、无PMU setter／GPIO或启停调用。本段采集无pulse／stop、未启充、没有重复charger raw查询，避免额外读取故障锁存；仅保留启动禁充证据。RTC按当前UTC校时且日期读回；18:31:47.136收到allow=1／own_idle0／sdk_idle0，18:31:54.124正常关闭、exit0，COM5释放。后段DEEP计数不代替物理功耗／驻留，显示／触摸／KEY1未新增用户验收。固件、命令、失败修正、原始资料／日志哈希见[精简证据](evidence/2026-10-16/motor-power-readonly.json)。

<a id="motor-first-pulse-20261016"></a>
## 2026-10-16 单次20ms功能试探

用户在知悉启动峰值未核实、可能过载或压降重启后，明确授权一次20ms请求，并确认断电池／仅USB、电机与线固定、人在旁可断USB。沿用已下载`cd88555b…`，没有源码、新构建或烧录。单次采集器在发送前持久化attempt标记，禁止重试／加长；RTS 150ms后捕获一个完整启动、禁充及默认OFF，12:45:10.193只发一次`wf_motor pulse 20`。随后ACTIVE/request1、到期reason1及OFF锁存、约104ms补stop后OFF均有日志；这些是软件状态和DOR证据，不是实测供电、脉宽、断流或停转。用户回复“刚才没有留意，不清楚”，因此**实际振动／停止未确认**，不记启振通过或无振动失败。

启动及启振前raw REG01=ac／REG05=1a；息屏后复查在REG00发生5秒I²C超时，raw快照不完整，不能宣称全段禁充复查通过，也不能由此推断电机故障。收尾12:45:36.821回读`allow=1 own_idle=0 sdk_idle=0`，12:45:37.835正常关闭、helper退出0，COM5释放。最后确认仍为断电池／仅USB，没有第二次ON或启充；完整命令、哈希和边界见[单次请求证据](evidence/2026-10-16/motor-first-pulse.json)。

限定源码检查未发现Product显式使能VOUT2；SDK的LDO2关闭调用位于休眠／关机／重启路径，不足以证明正常启动时关闭。Boot ROM、当前使能位和实际VOUT2电压仍未知；后续宜先补只读供电诊断，不能把未留意振动归因为电机、驱动或供电故障。下节为本次试探之前的默认OFF历史结果，电气条件未因本次请求而关闭。

<a id="motor-off-hardware-20261016"></a>
## 2026-10-16 电机默认OFF上板

用户确认原1027两线电机仍接VIB、没有万用表，本轮限定为无启振的启动／相关界面检查。用户明确确认断开电池、仅USB后，重新枚举COM5／CH340，既有候选`cd88555b…`三镜像write／verify退出0。OFF-only采集器在仅USB下显式RTS 150ms，捕获完整启动；early禁充`verified=1 profile=1`，随后`wf_motor status`为`off / request=0 / off_latch=1`，仅确认服务及初始化DOR锁存器契约。没有发送pulse／启充，未测pad电压、支路断流或实际停转。

启动恢复日志为亮度40／简洁／呼吸2分钟、布局generation43/pages3；未打印的偏好不作新的UI确认。第一段RTS后本次RTC读为2000年，重新按当前UTC校时后读回10-16；hold下软件亮屏日志约310ms，不是KEY1／物理DEEP测量。第一段`allow=1`回读后12:09:32.388正常关闭；用户回复已息屏，故在相同仅USB下再开第二段受控启动／UI观察，没有重新烧录。第二段禁充／数字OFF再次读回，RTC再按当前UTC校时／读回；用户确认显示、触摸滑动及返回正常，未自行振动。第二段12:14:50.989回读`allow=1`，12:14:57.521正常关闭，两个helper均退出0、COM5释放。当前最后确认的接法为**断电池、仅USB，原VIB电机保留**；版本、命令、raw与缓存区别及收尾见[本轮证据](evidence/2026-10-16/motor-default-off.json)。下方10-15的BAT＋USB为前序状态。

<a id="motor-design-20261016"></a>
## 2026-10-16 电机设计依据与未测条件

官方V1.2 EPRO的核心板网表将PA20标为`PA_20_VIB_PWM`，经R37至Q2（CJ3134K）栅极；Q2源极GND、漏极MT2，MT1经R36接VDD33_VOUT，另有栅极下拉R38及负载二极管D16。由拓扑推断PA20高有效；源包／成员／网表位置与哈希见[电机证据](evidence/2026-10-16/motor-pulse.json)。固定SDK通用motor默认44／45不能直接使用，基础板PA44为VBUS_DET。Product现有候选用PA20预装LOW后启用输出，不修改厂商驱动；GPIO输出读回仅为DOR锁存器。

同日首次默认OFF上板准备中，用户确认仍为原1027两线接VIB、没有万用表；继续限定为不启振。补核原EPRO的`project.json:13153–13180`及`14.esch:261–266`，设计R36为`0402WGF510KTCE`、5.1Ω±1%、62.5mW。这颗串联电阻不是恒流保护；设计值、Q2单管额定及250ms软件策略都不能独立证明未知电机的启动电流、脉冲承受或3.3V余量。缺失资料可由对应实物规格或有已核验电流上限的限流验证补齐，不以通用1027参数或“能振动”替代。

用户随后给商品参数截图，表格补充适用DC2–5V／额定3–3.7V、电流68–110mA，详见[采购资料增补](PURCHASE-REVIEW.md#2026-10-16-用户补充的电机商品参数)。电流未标测试电压／工况，不能当启动最大值；按5.1Ω及68／110mA计算，电阻压降约0.347／0.561V、功耗约23.6／61.7mW，仅是计算，不是实际支路值或脉冲能力。电压范围信息已补齐，启动上限与板路匹配仍需核验。

供电设计路径已进一步闭合：EPRO的U1为`SF32LB52-MOD-1-N16R8`，pin17接`VDD33_VOUT`；[思澈DS5203 V0.1](https://downloads.sifli.com/silicon/DS5203-SF32LB52-MOD-1%E6%8A%80%E6%9C%AF%E8%A7%84%E6%A0%BC%E4%B9%A6%20V0p1.pdf)物理第10页将pin17定义为`VDD33_VOUT2`，第28／30页规定此3.3V LDO输出最大150mA，外接电容合计不超过7.4μF。核心板此网直接经R36供电机、经0Ω R51供RGB LED3（WS2812B-2020）；图纸注记RGB静态最大0.6mA／工作最大36mA，非当前实测。若取电机110mA和RGB36mA预算则为146mA，接近150mA；这不是实际总电流，也不证明110mA是启动上限。当前真正缺失的是实物启动峰值与该供电／R36条件的匹配证据，未据此启振；精确原包成员、PDF页码及哈希见[资料核对](evidence/2026-10-16/motor-default-off.json)。

这仍是设计证据：实际PCB版本、Q2／R36／R38／D16装配、VIB接线、已购两线1027 ERM的启动／堵转电流与3.3V供电余量未核实。首次实际短脉冲前须确认这些基本条件并能核对启停／异常负载，不要求先完成正式微安功耗基线。250ms是软件初轮限时，不是电气额定值或硬件强制截止；睡眠／复位保持、真实pad电压、支路电流、温升均未测。[限时控制软件](MOTOR-PULSE.md)交付阶段未操作设备；随后仅默认OFF上板的有界结果以上节为准，不扩为启振通过。

<a id="power-sampling-20261015"></a>
## 2026-10-15 电源采样图纸依据

本轮按用户授权接真实检测／电压，实际充电后置。只读抽查既有官方 EPRO（外层文件名V1.2，内部模组sheet标题V1.3）：`SYMBOL/55da200dc97041f39cf571d70f2bba98.esym:14–16` 将模组61脚命名为 VBATS；核心板 PCB `e4947da8b8a84953a988023242fbea49.epcb:4434` 为 `["PAD_NET","e142","61","VBAT","e68"]`，同文件5178行把 U3 A3 接到 VBAT，5175行把 A2 接到 VSYS_S；U3符号定义 A3=BAT、A2=SYS。模组 VBATS 因而在该设计中检测电池BAT网络，不是SYS。原理图U3名为兼容器件SY6103并列AW32001E；设计不能证明实装型号、PCB修订或电池在位。

固定SDK SF32LB52X 将内部VBAT监测定义为ADC7，`bat1` 普通读取已应用工厂或默认校准因子。应用启用ADC1并读取该路径；精度仍须电压表在BAT节点同点比对，不能从编译成功推得。本轮未新增焊接或外部仪表测量，下载／切换固件仍先断电池、仅USB。电源显示语义及采样边界见[Product运行时](PRODUCT-RUNTIME.md#power-display-20261015)。

## 2026-10-15 现时供电信息与测量边界

前序电源观测两版均由用户明确确认断电池／仅USB后，在重新枚举的COM5／CH340写入并verify。首同步版 `d4f17491…` 的初写时限中断后已完整重写，真实3.96V／USB状态确认，但睡醒慢亮失败。最终异步版 `a9918aa2…` 三镜像verify／启动禁充回读通过；原BAT与USB同接下KEY1恢复约0.31秒、亮度／电压／触摸由用户确认正常。串口正常关闭后，用户拔USB保留电池，确认约3.96V、USB-／USB --、触摸和KEY1正常，该轮收尾为**仅电池、禁充**。精简版本／日志证据见[前序记录](evidence/2026-10-15/power-status.json)，语义见[电源契约](PRODUCT-RUNTIME.md#power-display-20261015)；未用外部电压表校准、未测电流／电芯温度或启充。

随后设置保存验收：用户再次确认断开电池／仅USB，`310ad9fe…`在COM5三镜像write／verify成功；仅USB下受控RTS 150ms捕获完整启动，禁充／参数回读通过，后续按指引接回原BAT并保留USB。同版亮度40／简洁和睡眠→压力单槽布局保存／普通重启恢复、自然息屏KEY1／亮度／触摸均获用户正常反馈；串口记录USB OK、VBAT约3962mV，不是外部校准或充电电流证据。两段采集均正常关闭，末段20:37:49.722释放COM5。当前原BAT＋USB、未启充，细节见[设置同版记录](evidence/2026-10-15/settings-save-hardware.json)。

日常禁充开发与完整电气验收分开：现有同版原接法已有短时功能／禁充回读，后续可按 STATUS 的建议逐步延长有人在场的调试；不以完整 H2、先拆电池线串表或精密瞬态设备作为普通软件工作的统一门槛。本轮没有取得更长时段、零充电电流、无人值守或实际充电证据。换固件仍先断电池、仅 USB；实际启充、电机负载、PPG、电流／能量／续航按[分层验证方法](ACCEPTANCE.md#validation-20261015)分别收证。

测点更正：USB 表测输入总量；CN3 7–8 测 VSYS 下游；CN3 **5–6** 在官方设计中位于 CN1 正端 `VBAT_S` 与充电器 BAT 网络 `VBAT` 之间，可作为电池支路净电流的串表入口，不能笼统说板上跳线都测不到电池充电电流。本轮在官方 EPRO 内存读取抽查 PCB 的 `PAD_NET` 第 4060／4318／4319／5178 行，与[既有测点说明](ACCEPTANCE.md#first-power-session)一致。实物针号、1.27mm 可靠连接、旁路和仪表仍需核实，D18 电池侧漏电不经过该测点；这不是现在拔跳帽或串表的操作指令。

## 2026-10-14 短时禁充同接与串口打开相关重启

用户要求尽快实现电池、USB 同接并推进实际充电。本轮重新核对 AW32001E V1.4 第 16／30 页：CEB=1 插入 VBUS 的预期为 IN→SYS 供电、关闭充电路径；手册没有规定所有短功能试验必须先使用电池模拟器。旧专业台架门槛限定为完整电气验证，本轮只做有人看护的短时禁充同接观察，没有启充、改固件或烧录。最新操作边界见 STATUS；下方原“接 USB 前先断电池”的记录保留当时实验边界，下载／换固件仍要求仅 USB。

同一 `0794fb9d…` BIN、原 BAT 接法，用户首段确认同接 KEY1／页面正常、未察觉重启／异常发热并已拔 USB；日志却捕获完整启动及早期禁充参数成功。第二段在 USB／COM5 出现后延迟 10 秒才开串口，用户明确报告“10 秒之后打开串口时重启，已拔 USB”，与开口后启动日志一致。它将重启关联到串口打开阶段，DTR／RTS／复位节点未测，不能写成已证实电路根因或插 USB 永不重启。第二段运行中 REG01=0xAC、REG05=0x1A、REG02=0x09、REG04=0x9B、REG0B=0x43，CEB=1／profile_match=1；REG08=0x42 表示 PG=1／未充电，REG09=0x20 为未诊断输入故障，可能锁存。首段拔线后采集异常关闭 exit=1，第二段到上限关闭 exit=0；第二段息屏后查询没有新完整快照。当前最近已知仅电池，详细版本／时间／哈希见[本轮证据](evidence/2026-10-14/dual-supply-inhibit.json)。

本版可按本轮范围做有人看护的短时禁充同接调试；这不是电流为零、长期使用或完整 H2 的电气证明。实际充电还未开放，没有电池支路电流、电压或电芯温度测量。用户可借万用表但尚未借到，型号／电流档／保险／温度探头未知；若表有接触测温能力，可用同一台表安排首轮测量。长期自动充电另需电芯温度截止，固定 NTC 电阻不提供该能力。

## 2026-10-14 电池与 USB 同接前的参数准备（前序 PR #61／#62）

PR #60 已合入 `54aac18`；用户继续保持禁充的双电源前置，确认当前没有仪器，完整 IC 丝印看不到但黄山派资料一致。官方 V1.2 图纸的 R60 将 U3 NTC 固定上拉 VDD，BAT CN1 只有正负两线，没有电芯温度检测链路；不能由芯片结温或 NTC 使能位宣称满足电芯 10–45℃。新软件候选保持 CEB=1，准备名义 4170mV／80mA、模式及回读。具体来源、候选边界与模拟台架顺序见[充电前置](CHARGER-PREFLIGHT.md)。当前不安排真实电池＋USB 同接或充电，接回 USB 前先断开电池。

用户本轮确认“已断开电池，仅 USB，可以测试新候选”。BIN `0794fb9d…` 在 COM5 三镜像 write／verify 成功，两次受控 RTS 启动均回读 CEB=1、看门狗关闭与参数匹配。KEY1 在此条件下不能进菜单或唤醒；现有软件按键事件进入菜单后，用户确认天气五页和触摸正常。恢复 DEEP 许可、自然息屏后手机通知亮屏／触摸返回正常，唤醒后只读回读仍匹配，21:32:48 正常关闭采集并释放端口。首段息屏后软件串口唤醒无有效回执，不能据此认定卡死；后续复位另段验证。PR #61 合入 `87ff265`，此处 USB 结果保持其供电边界，详细记录见[同版证据](evidence/2026-10-14/charger-limits.json)。

随后用户表示没有模拟台架设备、要求直接电池上电；按先拔 USB、无其他外部供电、沿用原 BAT 接法的明确步骤执行，仅电池下确认“页面和触摸正常，KEY1 两次唤醒正常”。覆盖启动、KEY1 进菜单、天气五页／触摸返回及两次自然息屏后唤醒；本次没有改固件、构建、烧录或开启充电。设备最近已知为同版仅电池，BAT-only 无串口或电气／温度测量，不证明实际驻留、续航或长期稳定性。电池模拟器门槛对应后续双电源实验；这次独立供电结果不放行真实电池＋USB 同接，接 USB 前先断开电池。

## 2026-10-14 充电禁充与诊断候选（前序 PR #60）

PR #59 的 SRAM 修复已合入 `e31c8c5`。用户继续电池／电机软件前置核验，并补充中顺芯通用参数图：500mAh 对应最大充电 250mA，20℃以下最大 100mA；充电温度 10–45℃、单串 4.2V。带保护板／特殊型号按较小或专用参数，ZCLP500 保护板与专用限制仍待核实；来源和哈希见[充电前置证据](evidence/2026-10-14/charger-preflight.json)。

本轮 Product 候选在早期板级钩子请求 CEB=1 并回读，排除 SDK 自动启充驱动，加入只读诊断；没有充电使能命令或电机控制。首候选 `3de2ea38…` 与 RAM 修正版 `3c2985b4…` 启动回读均正常，无电池时 KEY1 均不亮。首版入口误放休眠 Flash 已修正为 retained SRAM，实际 false 路径／调用点检查通过。对照版保留 SDK 初始化，禁充前 KEY1 正常，只改 CEB 后复现；禁止 DEEP 后仍复现，但串口实时响应，用户确认软件唤醒可亮屏。官方 V1.2 图纸 SW1 接 PA34 与 VBAT，符合无电池禁充时 KEY1 输入源缺失的假说；实际节点电压与实装版本未测。两次恢复 PSRAM 基线均确认 KEY1 正常。

用户经上述证据明确选择“继续仅电池验证”：USB 下重新 write／verify、回读 CEB=1／看门狗关闭并正常关闭串口后，拔 USB、按原 BAT 接法接回电池。用户确认“仅电池：页面正常，KEY1 两次正常”，覆盖启动／触摸／菜单→主页→天气五页→返回及两次自然息屏／KEY1。前序验收结束时设备为 RAM 修正版 `3c2985b4…`、仅电池；没有 BAT-only 串口、节点电平、BLE 重连、电压／电流／温度或功耗测量，不做充电。USB 末次 REG04=0xA7 为保留的旧目标配置，REG09=0x08 和前序 0x20 原始故障值都未诊断，不自动清错或启充。接回 USB 前先断开电池，H2 未全通过。完整版本与 USB-only KEY1 限制见[充电前置](CHARGER-PREFLIGHT.md)。

<a id="freeze-diagnostic"></a>
## 2026-10-14 已接电池／电机与卡死诊断

本轮开始时，用户确认电池已接入、电机两线接 VIB，此前没有再烧录固件；电池为 500mAh、充电限压 4.2V/串。天气入口卡死时电池未拔、画面仍亮、触摸与 KEY1 无反应，不能标为仅 USB 的复现；另外，接电池前已发生连接 USB 闲置约十几分钟后 KEY1 无法唤醒。这两次原始故障都缺少当时日志，因果未知。电机虽已接线，现行 Product 没有已接入的振动服务；这不证明驱动输出电气状态或负载兼容已经通过。

随后在仅 USB、VIB 仍连接条件下复现同类天气卡死：混合待机中有 16:14:20 和 16:23:29 两次通知亮屏，16:23:45 KEY1 恢复完成；用户进入菜单、返回主页再点天气，16:24:01 捕获字体绘制 `lv_draw_unit_draw_letter:633` 分配失败断言和 main fatal。堆总量 291980、当时使用 290952、峰值 291768 字节，main 栈高水位 79%。故障版本的 LVGL 使用 SRAM 普通堆，SDK 的 PSRAM 私有堆选项尚未启用。软件内存问题因此有独立的 USB 复现证据；总量不足／碎片尚未细分，旧长待机现象不能全部据此关闭。故障日志取齐后执行 RTS 150ms，旧版重新启动并收到手机校时；这次主动复位与原故障分开记录。

本轮候选只修改 Product 内存配置，编译、生成配置及 map 检查通过；PSRAM 私有堆与 framebuffer 不重叠。仍在仅 USB 下三镜像写入／verify 成功；为保留启动证据又执行一次 RTS 150ms，启动实际打印 `psram heap enabled [60000000,60200000), size=2048KB`。前序采集没有正常关闭记录；接续首段被动采集于 16:57:30 正常关闭／释放 COM5 后，用户确认仍为仅 USB，原菜单／主页／天气路径三次及天气五页正常。随后无复位地重开采集，通知列表／详情／历史与天气五页组合两次正常；SRAM 峰值 79956／291836 字节，PSRAM 私有堆峰值 317208／2097152，main 栈高水位 80%。反馈只记用户操作结果，不伪造逐点击日志。17:08:53.977 自然息屏后，17:13:50.214 通知唤醒、17:13:50.521 完成亮屏，中间约 296.236 秒、DEEP 路径计数增加，不能记为连续五分钟。17:17:10.525 KEY1 后约 309ms 记录亮屏，用户在本次接续确认唤醒后的通知历史、天气五页和触摸一切正常。03 采集在中断后于 17:20:10 到达二十分钟上限、正常关闭并释放 COM5。为补齐最后快照，18:00:53 无复位打开 04 采集，用户按仅 USB 条件确认临时常亮；18:01:36 返回 SRAM 当前 72716、峰值 79956／291836，PSRAM 当前计账 196504、峰值 317208／2097152、总空闲 1900648 字节，与睡前一致。18:02:14 正常关闭／释放 COM5；03、04 均未捕获 assert／HardFault／PSRAM fallback，两段之间无连续日志。本轮仅 USB 的页面组合与睡醒恢复回归通过，不证明旧长待机故障已关闭或电池／功耗验收；结果见[精简证据](evidence/2026-10-14/freeze-diagnostic.json)。

故障复现前，已先按用户确认的“电池拔下、仅 USB”做过以下隔离样本，VIB 电机未要求拆除。COM5／CH340 `1A86:7523`、`1000000 8N1`、DTR／RTS=false，取证阶段未发送复位命令。首段采集出现完整新启动，来源未核实，不将其当成先前卡死现场。仅 USB、临时常亮下三次主页天气进入／返回均由用户确认正常；操作后 main 历史栈使用 79%，堆历史峰值 259812／总量 291980 字节，返回后用量接近操作前。另一次自然息屏从当地 16:01:24.208 至 16:06:44.520，约 320.312 秒，KEY1 后约 308ms 出现 `screen on`；用户确认唤醒、天气进入／返回及触摸正常。这些先前正常样本没有捕获 assert／HardFault，不能用于否定随后已捕获的 OOM 或证明长期稳定性。

板级具有 USB 供电与电池充电／电源路径设计，但旧固件的充电 H2 条件仍未满足：初始化请求 4215mV、未显式设恒流，I²C 读写错误处理也未形成禁充闭环。本轮保持电池断开，不验证 USB 与电池同接充电，不把已插入过电池当作安全性／独立供电验收。

本轮补充源码边界：`BSP_PowerUpCustom(true)` 的充电操作在启动和 SDK standby 恢复路径可达；默认 DEEP 恢复在 `middleware/system/bf0_pm.c:1137` 调用的是 `BSP_Power_Up(false)`，不能宣称每次普通 DEEP 都执行该充电分支。HCPU `HAL_GetTick()` 使用 AON GTIMER，现有证据也不支持“关中断使 I²C 超时停止”这个根因。这些检查没有修改厂商源码或充电控制；本轮固件变化只有上述 Product 内存配置。电池电压、电流、供电波形、电机启停和续航均未测。

## 2026-10-14 到手物料与代焊条件

同日顺序调整：用户决定延期正式功耗测量，当前优先 [电池与电机接入准备](ACCEPTANCE.md#battery-motor-preparation)。暂不制作测流转接，不以取得 VSYS 基线为接入前置；极性、充电限制与驱动负载的基本电气验证保留。

以下为同日接线前照片及补充确认的到手信息，覆盖旧记录中的“待到货／没有独立物料”；到手不等于电气验收通过。后续已接电池／电机及隔离诊断条件以上节为准。

| 实物／条件 | 当前事实 | 尚未确认 |
|---|---|---|
| 电池 | 标签为中顺芯 ZON.CELL ZCLP500，3.7V、500mAh、1.85Wh、充电电压 4.2V/串；红黑裸引线。随后用户参数图给出最大 0.5C、20℃以下 0.2C、充电 10–45℃，按 500mAh 为 250／100mA | 采购 LP902030 与标签型号对应、保护板及特殊型号较小限制、尺寸和实际容量；通用参数图不是保护板或单体专用规格 |
| 电池尾线 | 包装 GH1.25-2P-15CM，一端插头、一端裸线 | 与 BAT 插座插合、锁扣方向与实际正负线序，仍需现场测量 |
| 扩展口配件 | 已有 1.27mm 双排排母；用户旧杜邦线为常用 2.54mm，不能直接套 CN3 | 排母长度、插合与原三对跳线帽的机械干涉；排母本身不转换间距 |
| PPG | 绿板丝印 MAX30100/30102，独立七针排针未焊；照片标 VIN、SCL、SDA、INT、IRD、RD、GND | 芯片 ID、模块电路、VIN 和 IO 电平／上拉；暂缓黄山派飞线接入，已有 H7/F411 单独验证为候选 |
| 电机与辅料 | 圆形两线电机、红黑镀锡线、PI 胶带、热缩管；主板照片有 VIB 及正号、BAT、CN3、SPK | 电机启动电流、实装驱动与引脚对应；本阶段准备 VIB 接入，SPK 不用 |
| 人员与仪器 | 有烙铁，用户不会焊板，拟找人代焊并现场借表 | 万用表尚未借到，型号／保险／量程／分辨率／负担电压未知，代焊工具由现场核对 |

前序跳线转接与记录表见 [已延期的 USB 粗测方案](ACCEPTANCE.md#first-power-session)。具体 CN3 针号先与实物定位对应，不能按照片左／右猜方向。当前系统与 PM 已做／未做的说明见 [PM 当前说明](PM-EVENT-WAKE.md#current-power-system)；基础休眠接入不等于整机低功耗优化完成。

## 2026-10-14 硬件操作清单准备（前序）

用户要求把所有需要实物参与的工作按流程集中整理；[操作清单](ACCEPTANCE.md#hardware-sequence)已按物料／仪器、断电核线、软件供电前置、线束焊接、电池／充电、逐个外设、功耗、整机和一周试戴分段，包含通过条件、停止条件与记录表。活动项只见 [STATUS](STATUS.md#current)，本轮为文档交付，没有开始这些硬件操作。

前序整理时尚无标签与工具照片，现由上表补充；极性、PCB／充电 IC 实装和仪表能力仍待现场确认。固定 SDK 充电初始化存在先启用再设电压、未显式设恒流的路径，启动／standby 恢复也有使能操作，普通 DEEP 的调用参数区别见上节；初始化请求值及电流编码核验见清单 H2，不能把旧 USB 验收通过当作接电池充电条件已满足。USB 分轨测量可按首轮操作单独立准备，不以电池充电或 PPG 接入为前置。

## 2026-10-13–14 通知归组与历史实物条件

用户重新确认同一黄山派和屏幕、仅 USB 供电、无新增接线，可以协助查看屏幕及发送 QQ 消息。最初未枚举到 CH340；用户接好后 `Get-PnpDevice` 与串口名重新确认 COM5／`1A86:7523`，沿用同版 Product 三镜像预检查与写入流程。不接电池／PPG、不改手机 APK；下载、运行和触摸验收分别记录在[通知专题](NOTIFICATION-UI.md#notification-groups)与 [STATUS](STATUS.md#current)。

10-14 接续 COM5 的 `1000000 8N1` 采集，DTR／RTS=false、不自动复位；观察到启动日志与空缓存，重启原因未核实。Q8 的归组、历史导航／重进、整组本地删除且手机通知保留取得同版反馈；用户关闭临时常亮后确认短息屏／KEY1 和 B 阅读、触摸恢复正常。为定位长正文缺失，用户重新接好原手机 USB，沿用此前只读授权核验 QQ 通知与测试版现有偏好；来源仅提供 99 字，没有改设置、安装包或手机通知。UART 于 13:03:04 正常关闭；该 USB 验收不证明休眠电流、电池续航、最大正文或运行时内存峰值。

## 2026-10-13 通知元数据保存实物条件（前置历史）

用户确认同一黄山派和屏幕、仅 USB 供电、无新增接线、停在普通页面，手机测试版保持连接。重新枚举 CH340 COM5；`a94efc5` 的 Product 三镜像 DryRun、本地哈希、独立写入／verify 已通过。采集以 `1000000 8N1`、DTR／RTS=false 打开，不自动复位；初次息屏 status／show_date 没有回执，后续 Q6 三条元数据接收、手机原 ID 删除及短息屏 KEY1 恢复已通过，记录见[前置证据](evidence/2026-10-13/notification-storage.json)。未接电池／PPG、改闹钟或手机 APK；该结果不证明后续归组 UI 通过。

## 2026-10-13 AQI 固件闭环实物条件

用户确认仍为同一黄山派和屏幕、仅 USB 供电、无新增接线、已停在普通页面，手机 WristFlow 测试版保持连接，可以在编译／镜像核对后写入并配合观察。下载前重新枚举 CH340 COM5／`1A86:7523`；`c9be245` 三镜像写入／verify、实际 AQI 126 的两页显示／天气相关字段、重入及短睡 KEY1 恢复获正常反馈。串口两次 AQI 快照和实时 RTC 核对通过，19:25:30 正常关闭采集。不接电池、PPG 或其他物料，不改闹钟配置；镜像、串口与用户验收分开见[精简证据](evidence/2026-10-13/weather-aqi.json)及 [STATUS](STATUS.md#current)。

## 2026-10-12 RTC 对照实物条件

用户再次确认同一黄山派和屏幕、连接电脑、仅 USB 供电、无新增接线，允许软件重启与 RTS 对照。重新枚举 CH340 COM5／`1A86:7523`；同一串口连接的软件 `reboot` 保时，RTS 150ms 后时间回到 2000 年，收尾已恢复当前真实 UTC并关闭采集，见 [RTC 对照](PRODUCT-RUNTIME.md#rtc-reset-contrast)。没有接入电池、改跳线、改闹钟配置、下载固件或测量电源轨。

模组规格书将 VSYS 定为供电输入、VBATS 定为电压检测；[官方串口复位设计](https://wiki.sifli.com/hardware/SF32-auto-download.html)使用 RTS 控制负载开关掉电。USB 不拔仍可能切断模组供电，不能以此推断 RTC 应跨 RTS 保持。已有 EPRO 虽名为 V1.2，相关 sheet 标题实际为 V1.3，参考 U19 拓扑不能代替实物 PCB／实装和电压核验；“接电池即可跨 RTS 保时”仍未经验证。电池接入条件沿用下方极性、充电电压／电流和实际读回约束。

## 2026-10-12 呼吸第三轮实物条件

用户确认仍为同一套黄山派和屏幕，已连接电脑、仅 USB 供电且无新增接线，可以配合观察屏幕和操作 KEY1。本轮重新枚举 `USB-SERIAL CH340 (COM5)`，VID:PID 为 `1A86:7523`。仅沿用呼吸同版 USB 验收，不接电池、PPG 或其他新物料；版本和当前结果见 [STATUS](STATUS.md#current)。

## 2026-10-02 当前实物与实验条件

用户确认继续使用同一套黄山派与屏幕，仅 USB 供电、COM5；实际操作前仍枚举 CH340 核对端口。第二批电池、电机、PPG 模块、线材和佩戴固定材料均已到手，万用表需借用、型号未提供；标签和接口盘点按用户决定后移。到手不证明商品标签、接口、极性或电气兼容与采购页一致。

活动任务顺序以 [STATUS 当前区](STATUS.md#current) 为准；[Product 联合验收矩阵](PRODUCT-ACCEPTANCE.md) 保留同版验证要求，通过后再准备电流/能量测量。当前不接电池或其他新物料；接入前仍须确认电池极性、连接器、允许充电电压/电流及实际配置与读回。原采购审核的充电上限要求保留，不能用 SDK 默认值替代实物确认。第二批最终实付和准确实物规格尚未记录，无新增充电、独立供电、PPG、振动或佩戴通过结论。

## 历史采购与 USB 实验记录

2026-09-27：[第二批实验物料采购审核](PURCHASE-REVIEW.md) 已确认十项具体规格；用户随后确认全部下单、待到货。页面审核价商品小计 41.90 元、电池另列运费 6 元，不作为最终实付。LP902030 500mAh 接板充电前仍须配置并实测充电电压、不超过 250mA 的电流及极性；当前 [PM／事件唤醒 P1](PM-EVENT-WAKE.md) 继续 USB 供电。手机 iQOO Neo9S Pro+ 与黄山派已用于 A1 及 P1 联调。

当前补充（2026-09-26）：Nano 退货已完成；黄山派已到货，已有 USB 供电和 UI 真机记录，见 [当前状态](STATUS.md) 与 [页面栈验收](UI-NAVIGATION.md)。用户确认尚未接电池，当前先做 USB 产品固件；没有独立 PPG、振动电机、电池或固定材料。黄山派及已购附件实际总支出为 133 元，原 500 元预算剩余 367 元。胜利万用表借用容易，但型号和量程尚未核对；可调电源本轮未提供信息。资料列有 LSM6DS3TR-C 六轴 IMU，但本项目尚无计步功能或其运行验收；官方板载清单未列 PPG。黄山派是当前验证平台，最终手表硬件未定；完整订单附件、实物 PCB/屏幕准确版本与完整容量验证仍待补齐。

充电、电机与连接器约束见 [硬件准备](NEXT-STAGE.md#第二批硬件先准备兼容性清单范围已确认)。商品和下单状态以上方 2026-09-27 更新为准；尚未执行接线、充电或独立供电验收。

以下为 2026-09-22 选型时的资料与决定；当时黄山派已下单但尚未验证到货，未操作订单、采购、联系卖家或刷写设备。后续运行状态以上述更新及版本证据为准。

## 决定与边界

主线从 Nano R16N16 改为立创黄山派 SF32LB52-ULP，SDK 板名 `sf32lb52-lchspi-ulp`。保留 SDK v2.5.1 提交 `421126d9f476ed8e2a6f0b0ca28a9f241c182e65` 和 `sdk.lock.json` 的两个子模块版本，仅切换板型。现有 Nano 产物是历史编译证据，不能烧录到黄山派。

预算仍为 500 元；起点仍为 2026-09-21，三个月目标日期 2026-12-21，连续试戴一周。首版功能、Gadgetbridge 8h 实验上限和七天续航路线判断不变；不因为新增板载地磁、环境光、音频而扩展首版。

## 为什么改变排序

旧采购核验将黄山派列为条件候选，主要缺口是可核验供货与完整报价，并非技术否决。当时检索集中在思澈淘宝店，遗漏了立创商城销售渠道；也没有充分计入 Nano 后续外接传感器、电池电源和振动驱动的成本与工时。此次复评找到立创官方文档指向的商品，原来的供货缺口已获得页面证据。

| 项目 | Nano R16N16 | 黄山派 |
|---|---|---|
| 芯片 | SF32LB52JUD6 | SF32LB525UC6，同系列但非相同料号 |
| 内存 | 16MB PSRAM + 16MB NOR | 8MB PSRAM + 16MB NOR |
| 板屏价格 | 2026-09-21 页面 109.51 元 | 2026-09-22 页面 133 元，运费/结算另计 |
| IMU | 需外接 | 板载 LSM6DS3TR-C；另有 MMC5603NJ、LTR-303ALS-01 |
| 电池电源 | 需补齐 | 板载充电、电源控制和电池接口，电池另选 |
| 振动 | 需电机与驱动 | 已有驱动和焊盘，电机另选 |
| PPG | 需外接 | 官方清单未列，仍需外接 |
| 功耗测量 | 需核对隔离/接入路径 | VBAT、VSYS、VCC_3V3 跳线提供串表路径 |
| 软件入口 | 已有本项目历史三目标构建 | 固定 SDK 明确列入 watch、gui_pm 和 sensor 示例支持范围 |

这次选择重视外围集成与可测量性。尚无证据表明首版必须用 16MB PSRAM；也没有实测证明黄山派 8MB 满足最终资源峰值。内存和整机功耗均保留为验收项。

## 2026-09-22 采购依据

[立创商城商品](https://item.szlcsc.com/51424347.html)：`LCKFB-HSPI-SF32LB52-ULP`，商品编号 `C49056190`。2026-09-22 浏览器商品页显示 1 件 133 元、现货 107 件、最快 4 小时发货；这是页面观察，不是锁价、锁库存或物流保证。

商品清单包含黄山派开发板、LCD 屏幕扩展板、1.85 英寸 390x450 AMOLED、反向 0.5mm/22PIN/50mm FPC、3 个跳线帽及 4 个 M2 固定铜柱。此处 LCD 是扩展板名称，面板明确为 AMOLED。商品明确不含喇叭，清单未列电池和电机，不按随附计算。按 133 元估算，500 元中余 367 元，尚未扣运费、退货成本和后续物料；用户已确认退货完成，但具体退款金额和新订单成交额未提供，不能把页面估算作为实际账目。

## 版本与机械证据

- [思澈 Wiki](https://wiki.sifli.com/board/sf32lb52x/SF32LB52-%E9%BB%84%E5%B1%B1%E6%B4%BE.html) 仍保留“内部试用”及 SY6103 充电器描述；[立创硬件文档](https://wiki.lckfb.com/zh-hans/hspi-sf32lb52/hardware/board.html) 特性列表为 AW32001ECSR，固定 SDK `customer/boards/sf32lb52-lchspi-ulp/hcpu/board.conf:38` 也启用 AW32001。实际发货版本必须匹配，不能混用旧文档的电源定义。
- 官方 V1.2 EDA 设计包 `ProPrj_立创·黄山派SF32LB52开发板V1.2(202504250924).epro` 中，`project.json` 将 `e4947da8b8a84953a988023242fbea49` 映射到核心板 PCB V1.2，将 `02fa6060c7804795b5aa9827d746b691` 映射到 LCD 屏幕板 PCB V110。核心板 `POLY e51` 与屏幕板 `POLY e70` 的板框尺寸相同、坐标有平移；屏幕板 `DIMENSION e64/e67` 标注跨度为 1632.6772/1382.2835 mil，按 0.0254 换算约 41.47/35.11mm。此为设计文件轮廓换算，不是到货实测，也不包含屏幕玻璃、连接器和整机叠层厚度。
- 设计包通过 `curl -fsSL --max-time 30 <设计包URL>` 获取，在内存中用 Python `zipfile` 和逐行 `json.loads` 读取，未写入或修改设计。来源：[官方设计包](https://downloads.sifli.com/hardware/files/documentation/ProPrj_%E7%AB%8B%E5%88%9B%C2%B7%E9%BB%84%E5%B1%B1%E6%B4%BESF32LB52%E5%BC%80%E5%8F%91%E6%9D%BFV1.2%28202504250924%29.epro)、[立创开源项目](https://oshwhub.com/li-chuang-kai-fa-ban/li-chuang-huang-shan-pai-sf32lb52-kai-fa-ban-v1-2)。实际销售批次是否完全相同未验证。

## 源码核验及剩余风险

- `example/rt_device/sensor/README.md:6` 明确支持黄山派；`:43` 指定 PA39/40，示例用 I2C3。`src/main.c:26` 初始化 LTR303、MMC56X3 和 LSM6DSL 路径，`:33` 未使用中断，`:74` 设置较高 ODR，`:116` 每 100ms 轮询。不能把它直接视为低功耗采样实现；LSM6DS3TR-C 实物 ID/驱动兼容、FIFO、中断与退出仍要验收。
- 官方扩展口有传感器 I2C 和可复用 GPIO，为外接 PPG 提供路径；但尚未形成具体模块的接线图、电压/上拉/地址/中断分配和贴肤结构，不因存在接口就认定完成接入。
- `sf32lb52-lchspi-ulp_base/bsp_lcd_tp.c:24` 的关屏函数还会操作 3.3V、音频及充电 I2C 引脚；`:55` 的开屏会开启音频 PA。`bsp_power.c:36` 的深睡恢复会开启传感器电源并访问充电器。屏幕、充电和传感器共享电源行为须在联合实验中检查，不把黑屏等同于整板最低电流。
- `customer/peripherals/charger/aw32001/aw32001.c:403` 初始化请求 4215mV。电池必须核对允许充电电压/电流、保护及极性；文档中的最大 4.5V、默认约 450mA 和推荐容量不是任意电芯可直接接入的保证。先沿用 USB 调试顺序。
- 源码和公开示例不证明本项目黄山派运行成功。当前编译结果单独记录在 [构建说明](BUILD.md)，全部硬件验收见 [到货清单](ACCEPTANCE.md)。

## 2026-09-22 有限实验（历史计划）

最多 4h 完成固定 SDK 的黄山派 Hello、BLE、Bringup 构建，核对显示/触摸、PM、按键、充电与内存配置，记录命令、产物和失败。无板结束条件为可重建的三个产物或明确阻断原因，不进入完整 UI、传感器算法或 SDK 升级。到货后先核对版本/供电，再按验收清单验证，不预先执行下载脚本。

本次资料核验的两项并行子代理因 `429 Too Many Requests` 失败；按用户规则未换模型重试，后续由主代理串行完成关键资料检查。
