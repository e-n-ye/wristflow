# B-R2 供电取舍与 PPK2 实测计划

12/03 决定采用黄山派的供电划分作为 B-R2 的默认方案。独立切屏 VBAT、U15 改源等低功耗偏离先做同条件实测，再和工程师评估器件、引脚、时序及倒灌代价。结果换算为三档剖面的续航增量，由用户结合数据决定去留。取舍阶段不预设增量门槛。充电保护、独立上拉与倒灌等功能和安全要求沿用供电交接。详见 [B-R2 供电与倒灌需求](power.md) 和 [原板图纸入口](schematic/README.md)。

硬件测量须有对应的现场授权。

### CN3 实物核对（12/03）

用户拍摄了核心板正反面和 CN3 近照，主会话复核照片计列与用户确认一致。V1.1 是屏板丝印。核心板两面均无版本号，背面印有「立创·黄山派 SF32LB52-DevKit-ULP」，模组丝印为 `SF32LB525 UC6523`。

按近照方向观察，CN3 丝印「1」在左下（`BAT▶` 旁），「2」在左上，「30」在右上，奇数针在下排、偶数针在上排。跳帽位于第 3、4、6 列，对应 5–6、7–8、11–12。第 1、2、5 列对应 `USB_VBUS_5V`、`GND`、`GND`，均无帽。针号和跳帽位置与官方 V1.2 设计相符。板边 `5V`、`BAT`、`3V`、`DO`、`KEY`、`GND`、`TX`、`RX` 焊盘可在确认网络后作电压测点。拔帽前仍需断电，用万用表通断档复核。见[黄山派官方跳线定义](https://openkits-wiki.easyeda.com/zh-hans/hspi-sf32lb52/hardware/board.html#30p排针接口定义)。

## 首轮使用 CN3 跳帽

使用 heiyt 转接板时按官方 CN3 针号记录测点。12/05 现场更正后的 H2 丝印为 `31 − 官方 CN3 针号`，三组跳帽为 P26–P25、P24–P23、P20–P19。此前插反会短接信号针，接入前仍按下述步骤断电核对。[方向与现场证据](../../../docs/HARDWARE.md#huangshan-heiyt-orientation-20261205)

1. 断电按实物记录核对 CN3 针 1、跳帽位置和 BAT 极性，拔帽前复核导通和源侧／负载侧。每次只调整一组跳帽并记录恢复位置。候选测点为 5–6（电池净电流，不含电池座侧 D18）、7–8（VSYS 下游合计）、11–12（U4 输出，含屏侧和部分上拉）。记录该轨负载侧电压，避免把上下游重复计入整机能量。
2. 用既有稳定 Product 和相同固件哈希做对照。源表模式先拔实物电池和手表 USB，再以 PPK2 VOUT 供 BAT+、GND 接 BAT−、VIN 留空。先核仪器零点、已知负载和板端电压。首点 3.90 V，另取 4.15 V 和 3.70 V，板端电压上限 4.20 V。Nordic 列源表模式最大允许 600 mA，约 400 mA 以上建议增接 PPK2 的供电 USB。负载峰值需按仪器条件核对。实电池复核时，将 PPK2 电流表串在电池正端，记录端电压和压降。普通放电窗拔掉手表 USB，插线息屏和船运退出另测 USB 输入或 VSYS。涉及电池净充放电时用适合双向电流的仪器。见 [Nordic 接线](https://docs.nordicsemi.com/r/bundle/ug_ppk2/page/ug/ppk/ppk_user_guide_connectors.html) 和 [最大允许电流](https://docs.nordicsemi.com/r/bundle/ug_ppk2/page/ug/ppk/ppk_max_dut_current.html)。
3. 记录板与屏、镜像版本和哈希、SDK 锁、仪器版本、温度、供电与 BLE 状态。亮屏固定亮度、表盘、滑动路线和节拍，关闭自动亮度。息屏等待自然超时，保持计步，按窗口要求核对 AOD 与充电 I²C 租用。串口控制限于准备或测后读回，采集用 UI、KEY1 或定时事件。详见[串口和现场流程](../../../docs/HARDWARE-TEST-WORKFLOW.md#serial-awake)及[黄山派休眠说明](../../../docs/PM-EVENT-WAKE.md#current-power-system)。

| 状态 | 建议采集窗 |
|---|---|
| 亮屏静止、亮屏滑动 | 各 60 秒 × 3，滑动另记录有效手势次数与事件电荷 |
| 普通黑屏、IMU 计步 | 稳定后 6 分钟 × 3，另留 20–30 分钟覆盖低频事件 |
| AOD | 两种样式各取 6 个完整墙钟分钟 × 3，另采一次进出 |
| 插线息屏 | 独立输入窗，覆盖完整监控周期。真实充电条件单列 |
| Hibernate | 10 分钟 × 3，另存进入和 KEY1 恢复波形 |
| 船运 | 待 PR2 和实装确认，再测静态、VSYS 与按键／插线退出 |

峰值与边沿用 PPK2 原生 100 kS/s。长窗若分箱，保留每箱时长、样本数和峰值，确保积分一致。BLE 事件计入续航平均值，广播与已连接独立记录。配对交错 A→B、B→A、A→B。保存饱和、漏样、复位及条件漂移的原流，标注无效原因。报告零点、夹具漏电和可分辨范围。见 [Nordic 精度表](https://docs.nordicsemi.com/r/bundle/ug_ppk2/page/ug/ppk/ppk_measure_accuracy.html)。

<a id="ppk2-capture-tool"></a>
## PPK2 脚本采集

采集入口为 [ppk2_capture.py](../../../scripts/ppk2_capture.py)，共用 `http://127.0.0.1:8765/` 协作页。现场条件、动作和当次授权按[操作者确认规则](../../../docs/HARDWARE-TEST-WORKFLOW.md#operator-confirmation)核对。工具通过 USB 序列号和 VID/PID 匹配仪器，正常接管要求已设为 Source Meter、输出已开且手表在运行。默认设定值为 3900 mV。GUI 先停止采集，再关闭或取消选择设备，保留 PPK2 的供电 USB，随后确认手表仍运行。交接是否保持供电以现场结果为准。

同一 PPK2 可能枚举两个 CDC 串口。程序按 USB 接口位置选择采样口，跳过辅助口。多个接口无法区分时停止，可用 `--port` 指定已核对的采样口，仍检查序列号和 VID/PID。[Nordic 双串口说明](https://devzone.nordicsemi.com/f/nordic-q-a/113349/nordic-power-profiler-kit-2-nrf-ppk2-enumerates-2-ports-for-a-single-device-on-raspberry-pi/495593)

当 PPK2 接官方 CN3-6 电池负载侧时，实物电池和手表 USB 必须拔除。保留 7–8、11–12 跳线，5 脚悬空。手表 USB 接入可能经充电芯片向源表倒灌约 200 mA。预先掉电或接管后首秒电流过低时停止，维持当前输出设置。12/05 曾记录单个 10 µs 样本为 927 mA，高于 Nordic 源表 600 mA 上限。这个启动峰值快于主机保护，黄山派冷启动须先确定适用的供电方式。[Nordic 最大允许电流](https://docs.nordicsemi.com/r/bundle/ug_ppk2/page/ug/ppk/ppk_max_dut_current.html)

Nordic 在负载可能超过 400 mA 时建议给 PPK2 的 POWER ONLY 口另接额定至少 1 A 的 USB 供电。产品下载页提到双线可供至 1 A，用户指南的源表表格和 Nordic 技术支持均列 600 mA，本实验采用用户指南的限值。[供电说明](https://docs.nordicsemi.com/r/bundle/ug_ppk2/page/ug/ppk/ppk_power_supply.html) · [Nordic 下载页](https://www.nordicsemi.com/Products/Development-hardware/Power-Profiler-Kit-2/Download) · [Nordic 技术答复](https://devzone.nordicsemi.com/f/nordic-q-a/100345/power-profiler-kit-2-current-measurement-capabilities/435568)

设备模式仅在独立 Python 环境中加载 IRNAS `ppk2-api==0.9.2`。本机环境已安装该版本和 `pyserial==3.5`。GPLv2 的 wheel 与安装环境留在仓库外。`ppk2_api-0.9.2-py3-none-any.whl` 的本机 SHA-256 为 `b7fb02156f87d8430bbce0006876d38c8309ada671fbcd15848173b431198803`，与 PyPI 发行记录一致。[PyPI 发行页](https://pypi.org/project/ppk2-api/0.9.2/) · [IRNAS 源码](https://github.com/IRNAS/ppk2-api-python)

在仓库根目录，用独立环境的 `python` 执行：

```text
python scripts/ppk2_capture.py plan --builtin second-window
python scripts/ppk2_capture.py run --builtin first-check --simulate --scale 0.01 --out <新演练目录>
python scripts/ppk2_capture.py run --builtin first-check --serial <已确认的PPK2序列号> --authorized "<当次明确授权>" --out <新采集目录>
python scripts/ppk2_capture.py verify <窗口目录>
python scripts/ppk2_capture.py inspect <采集文件.ppk2>
python -m unittest discover -s tests -p test_ppk2_capture.py -v
```

| 计划 | 窗口与人工确认 |
|---|---|
| `first-check` | 关闭持续亮屏，短按 KEY1 后自然熄屏。60 秒稳定后采一组 6 分钟。`2026120402` 对照门限为 0.653–0.663 mA，超出时保留原流并停在对照窗口。 |
| `first-retest` | 持续亮屏回表盘，采 60 秒 ×3。各次黑屏先稳定 60 秒再采 6 分钟，另采一组 20 分钟。 |
| `endurance` | 确认进入长续航并自然熄屏，稳定后各采 6 分钟 ×2，末尾确认长按 KEY1 退出。 |
| `second-window` | 对照有效后确认手机和签名包就绪。先打开采集窗口，再提示操作者安装 `2026120501`。看到版本成功提示和表盘后确认，随后执行基线复测和长续航。 |
| `baseline-from-cold` | 仅在已明确授权单次由源表冷启动、且 VOUT 起始关闭时使用。写入至少 0.25 秒预触发原流后开启输出一次。操作者核对旧版，再在同一进程、同一串口连接内做 OTA、基线复测和长续航。适用于已有旧版对照的现场。 |

用 `--plan <JSON>` 可替换内置计划，`plan` 子命令输出可编辑的示例。每个 `prompt` 等待至少 600 秒。`settle` 按秒均值等待状态稳定，`capture` 按样本数完成，带 `message` 的采集从第一批样本写入后等人工确认并在确认时结束。输出的普通状态变更由明确的 `power` 步骤或结束页选择触发，模式、电压变更也需要在计划中显式允许。计划电压超过 4200 mV 在连接前拒绝。已连接时若读到超压，或超过 400 mA 持续超过 100 ms，或 USB 断开／数据流失效，程序优先尝试关输出并停止。断连时命令可能无法送达，结果会标记失败，由操作者核对仪器状态。人工取消、确认超时和普通退出不发送关闭输出命令，释放端口后实际是否供电以现场为准。

每窗先保存 `raw-usb.bin` 和 `chunks.csv`，再解码成 `.ppk2` v2。压缩包包含 `metadata.json`、供 Nordic 4.4.1 概览图加载用的 `minimap.raw` 和 `session.raw`，每帧为小端 float32 µA 加大端 16 位逻辑值。`summary.json` 保存样本数、时长、均值、峰值、积分电荷、主机时间、计数器异常及文件 SHA-256。发现缺样或窗口条件不符时标记无效并停止计划。USB 计数器只有 6 位，丢失整 64 点的倍数可能绕过单次计数检查，另用主机时间与样本时间核对明显缺口。`events.jsonl` 保留人工确认及停止原因，`monitor.csv` 保留窗外和窗间的秒统计。已完成的原始窗口可按[核心证据规则](../../../docs/HARDWARE-TEST-WORKFLOW.md#core-evidence-first)独立审阅。

12/06 预检在用户确认双 USB 供电、源表输出关闭后执行。首次仅枚举到同一仪器的两个 CDC 接口，脚本未打开端口。修正接口选择后用已核对的采样口发送 `AVERAGE_STOP` 和 `GET_META_DATA`，回读 `mode=2`、`vdd=3900`、`Calibrated=1` 后释放端口。未发送电压、模式或输出变更命令，`vdd` 为设定值。日志保存在主工作树的 `artifacts/ppk2/huangshanpai/20261206-preflight-output-off/`。本次证据覆盖串口接管及读回，实机采样、OTA 和续航复测待开窗。

12/06 第二窗口中，脚本旧版对照结束后释放串口，续段重新连接时首秒电流接近零，用户反馈手表无响应或掉电。掉电时点未知，已有对照保留作参考。续测使用 `baseline-from-cold`，人工提示期间采样和保护监测持续运行。串口断开或数据流超时按供电中断记录并停止，禁止自动重连或上电重试。[第二窗口记录 PR #323](https://github.com/e-n-ye/wristflow/pull/323)

同会话续测结束时，操作者选了当时页面的「保持源表输出开启」。日志无关闭输出命令，串口释放后操作者看到 PPK2 变为绿灯并判断手表未获供电。工具结束页改为明确描述是否发送关闭输出命令。需要在结束后延续供电的实验须单独验证 PPK2 释放端口时的实际行为。

## 后续有针对性的支路对照

A 是黄山派方案，B 是候选。整板和支路量测都保持同一板、屏、软件、业务活动和电压，节省电量取 A−B。下列焊接和改源在 CN3 首轮完成后安排，由工程师核实接线、隔离和安全时序。

| 对照 | 控制条件与取数 |
|---|---|
| ① 普通黑屏保留／切断屏 VBAT | AOD 关闭，计步继续，无充电总线租用。黑屏时 PA38 和 PA30 保持高、PA26 低。仅在 R49 用可恢复断点切换，采支路、电池端和关断轨电压，并检查 QSPI、复位及 AVDD_EN 等路径的注入。两种方案分别记录转换电荷和首帧延迟。 |
| 屏侧 3.3 V 与充电 I²C 上拉分离 | 首轮用 CN3 11–12 建基线。后续按工程师方案隔离 R42/R43 上拉，保持 I²C 频率、事务和读回一致，仅切屏侧域。分空闲、单次事务和固定间隔事务，并保存上升时间。 |
| U15 输入改源与独立切轨 | 工程师用互斥、可恢复接法在 VSYS_1 与 VSYS 之间切换。保持 IMU 继续计步，验证抬腕恢复。R52 位于 U15 输出端，可测传感器负载，电池端复核含 LDO 的净差。停 IMU 的窗口仅用于分解负载，屏供电的共同收益与 R49 对照去重。 |
| AOD 单独切触摸 | 同样式、亮度、分钟相位与 BLE 状态，需分离 TP_VDD 的转接件或首板。屏 VBAT 和显示侧状态保持一致，验证刷新、恢复首帧及触摸。三档基准 AOD 关闭，收益另列每小时和实际开启时段。 |

### ① 屏 VBAT 的转换电荷与唤醒代价

12/03 用户提出两种可能原因。黄山派保留屏 VBAT 可能受屏上电时序约束，也可能是为减小重开时的电荷开销。锁定 SDK 的 PA38 注释给出的理由是抬腕需要由 `VSYS_1` 供电的传感器，屏时序方面的设计动机待证。见[锁定 SDK 板级 LCD 代码](../../../vendor/SiFli-SDK/customer/boards/sf32lb52-lchspi-ulp_base/bsp_lcd_tp.c#L31)。

- 在相同息屏时长、表盘和亮度下对照 A「只切屏侧 3.3 V」与 B「屏侧 3.3 V 和屏 VBAT 都切」。分别保存稳态电流和从息屏转换到 KEY1 唤醒并恢复稳定亮屏的一次循环波形。扣除各方案对应的息屏、亮屏稳态基线后，计算每次循环的额外电荷，再求 B 相对 A 的增量。
- 两种方案各重复测量 KEY1 按下边沿到屏幕显示首个有效帧的延迟。用同一时间基准采集按键边沿和出光（例如固定位置的光电探头），记录各组重复结果和波动。
- 结合波形核对 VBAT、屏侧 3.3 V、复位和 AVDD_EN 的相对时序、关断残压和放电过程。整组上电顺序、最短断电时间和放电要求见 B-R2 需求 2。见 [B-R2 供电与倒灌需求](power.md#需求)。

**源码依据和待测推断**。现有 Product 在上述普通息屏条件下拉低 LCD 复位、关 PA26，亮屏时沿用 CO5300 的完整初始化。A、B 共用的初始化开销预计相同。B 的额外差异可能主要来自 VBAT 侧电容补充电荷及屏内 PMIC 启动阶段的额外开销，取决于断电后放电和重新使能的实测波形。AVDD_EN 随屏侧 3.3 V 降低。当 AVDD_EN 和 SWIRE 都为低时，BV6802/A 手册的关断电流典型为 0.1 µA、最大为 1 µA。保留 VBAT 的稳态代价可能很小，模组其余漏电仍待测。若稳态差值和重启代价都很小，沿用黄山派默认供电划分。见 [Product 板级 LCD 代码](../../../boards/sf32lb52-lchspi-ulp/wristflow_lcd.c)、[锁定 SDK LCD 重开路径](../../../vendor/SiFli-SDK/rtos/rtthread/bsp/sifli/drivers/drv_lcd.c#L695)和 [BV6802/A 手册](https://uploadcdn.oneyac.com/attachments/files/brand_pdf/bravotek/38/FF/Bravotek-BV6802.pdf#page=5)。

### 其他支路对照

CH340、功放待机可单列配对。功放按同一固件、画面、时钟和 PA42 条件比较。最终走线、开关漏电、倒灌、低压唤醒、组合峰值和温升用对应的 B-R2 首板复核。现有 UI 和夹具无法闭合关键对照时，再开小测试固件 PR，复用驱动和 PM 所有者，给窗口设置期限、恢复顺序和失败清理。船运入口由 PR2 提供。见 [B-R2 首板验收](power.md#首板验收打板后)。

## 三档续航换算

| 每天 | 轻度敏感性 | 日常比较基准 | 重度敏感性 |
|---|---:|---:|---:|
| 亮屏总时长（含查看通知） | 30 分钟 | 45 分钟 | 90 分钟 |
| 通知／打开 | 15／3 | 30／5 | 100／15 |
| BLE、AOD、日间心率 | 日常连接、AOD 关闭、每 10 分钟一次 | 同左 | 同左 |

日常档沿用既有比较条件。轻、重档用于敏感性分析，待真实佩戴数据后替换。无记录时可暂按亮屏静止／滑动 80%／20%，分别公布两种实测电流。PPG 未接入的窗口标记缺测。厂商测试只作剖面量级参考。见[项目基线](../../../docs/BASELINE.md)、[HUAWEI WATCH FIT 3](https://consumer.huawei.com/ie/wearables/watch-fit3/specs/)和 [REDMI Watch 3](https://www.mi.com/uk/support/faq/details/KA-12859/)。

统一按 300 mAh、留余 20%，即有效 240 mAh。七天的整机参考预算为 1.43 mA。用各状态电流 mA 乘时长 h，再加去除状态基线后的事件电荷 mAh，得到日用电 `Q日`。包含在窗口中的 BLE、刷新或亮灭开销只计一次。日均 `Q日 / 24`，续航天数 `240 / Q日`，候选相对 A 的增量小时数 `24 × (240 / Q日,B − 240 / Q日,A)`。电压明显变化或跨轨时按 `∫Vbat·Ibat·dt` 换算，列出使用的可用电池能量。

每个候选交一行 A/B 原始窗口、配对差值区间、三档日节省电量和续航增量，附额外器件和时序代价。若差值与夹具噪声相近，报告可分辨范围。黄山派整机结论标为台架推算。B-R2 的支路外推须注明整机基线假设，待取得首板数据后替换。

## B-R2 首板预留

首板形态等 PPK2 数据和硬件工程师意见后选定。两种形态均考虑 BAT、VSYS、模组 VSYS、VBUS、屏 VBAT、屏 3.3 V、传感器、功放、电机及 PPG 的可访问测点。手表尺寸方案用小型测试垫、可断 0 Ω 或焊桥及近地探点。展开开发板方案可用可拔短接座、互斥改源入口和更多探头接口。救援端保留 UART1 TX/RX、开漏 RTS、地和 IO 电压检测。数字标记若有需要，再核对可用 GPIO 及掉电时的反供。首板须用最终屏料、保护电路、柔板和电池完成电气验证。见 [B-R2 交接资料](README.md)。
