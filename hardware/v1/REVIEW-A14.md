# A14 跨电压域与 G02R2 联合审查

2026-12-14 · 基线 `0df0bac` · [首版取舍](../../docs/BASELINE.md#v1-review-20261214) · [A13 正式图](README.md#review-a13) · [接续](../../docs/STATUS.md#current)

**保留 3.0 V 逻辑电源和 G02R2 联合换脚候选。** 没有发现仅因 3.0 V 高电平就须增加转换器的依据。优先处理关屏时的电流路径和测流夹具空间。启动默认态、掉电注入、低电带载和机电公差均未放行。原理图、PCB、固件及 SDK 锁均未改，未编译、未打样或操作设备，禁止投板、上电和充电。

## 先消除测量偏差

U5 从 M2 后的 VSYS_MOD 取电。只要 U5 稳压，关屏不会撤掉 R1/R2 和 R31/R32 各 10 kΩ 的上拉。黄山派有两处不同的供电假设。

| 现有源码路径 | 直接套到 V1 的影响 | V1 板级要求 |
|---|---|---|
| [充电总线](../../apps/product/src/product_charger_bus.c)在无占用关屏或熄屏后释放时下拉 PA10/11，准备时开启屏 3V3。[屏电源](../../boards/sf32lb52-lchspi-ulp/wristflow_lcd.c)也改两脚拉阻 | 可能在 M2 增加直流通路，访问 U1 又唤起 M3 屏支路，关屏基线失真 | 保留 I²C 互斥、失败处理和退出屏障。屏开关不再控制充电总线，空闲时释放两线，外部上拉，关闭内部拉阻。不能沿用“LCD 关闭且无占用”作为电气断电判据 |
| [IMU 路径](../../apps/product/src/product_imu_diag.c)拉高 PA30、开启 PA39/40 内拉。[Hibernate](../../apps/product/src/product_hibernate.c)有传感器下拉诊断和 PA30 断电动作 | A13 的 PA30 空脚，U7 经 R30 常接 U5。关 PA30 无法切电，内拉会改变电流和电平 | 以 U7 寄存器实际工作模式区分运行、待机与关机。保留原生计步和倾斜事件。关屏时触摸不得改动 IMU 脚 |

按 [DS5203 V0.3](https://www.sifli.com/zh/support/docs)表 5-3 的 7–20 kΩ 内拉做线性敏感性估算。内拉只在指定电压点表征。假设两脚均为输入、下拉有效且 3.0 V 在，双线电流为 `2 × 3 V / (10 kΩ + Rpd)`，约 **200–353 µA**，线电压 1.24–2.00 V。若换成内部 3.3 V 上拉，两电源间每线约 10–18 µA。以上均非实测、非整机电流，不能推定 Hibernate 会保留同样拉阻。

## 逐方向核算

U2 表 5-3 只按 IO 3.3 V、25 ℃ 判读，输入高至少 2.31 V、低至多 0.99 V，输入电流按 40 nA。U5 以 3.0 V 作算例。[TPS7A02 §6.5](https://www.ti.com/lit/ds/symlink/tps7a02.pdf#page=6)的跨温精度 ±1.5% 有指定输入和负载条件，不能外推到 VSYS_MOD 为 3.2 V 或掉电过程。

| 信号与方向 | 条件下的结果 | 仍缺的证据 |
|---|---|---|
| U2 PA10/11 → U1 SCL/SDA，U1 SDA → U2 | [AW32001E V1.4 第 31 页](https://m5stack-doc.oss-cn-shenzhen.aliyuncs.com/1157/AW32001E.pdf#page=31)明确开漏、支持 1.2–5 V 高电平，3.0 V 释放态对 U2 名义余 0.69 V。U1 拉低按 5 mA 档 0.40 V 对 U2 余 0.59 V | 第 9–10 页 VIL 0.4 V、VIH 1.3 V、偏置 1 µA 以 1.8 V 上拉为条件。U2 高阻负载 VOL 上限 0.66 V 无法证明接入后满足 U1 低门限。须核实两端带载低电平和 ACK，不能据此判定已经失败 |
| [U6 → PA34](MAIN-POWER.md#key-a11)，R28/R27 为 1/10 kΩ | 按 2.67/0.33 V 驱动档、无内拉，高约 2.423 V、低约 0.301 V。按键高端仅余 113 mV。若额外下拉 10 kΩ，高端约 2.219 V，失去保证 | 保留外部 10 kΩ，核复位、运行、休眠均无额外下拉。低电按住启动还要核 U6 输入正门限、按键漏电与松键恢复 |
| [U11 → PA44](MAGNETIC-INPUT.md)，R47/R48 为 43.2 kΩ/1 MΩ | 20 µA 轻载档 2.9/0.1 V、无内拉，高约 2.776 V、低约 0.098 V。若加 10 kΩ 下拉，按同一电压源仅约 0.54 V，且已超轻载条件 | 表 3-1 标 PA44 默认为 O，核复位到输入间的双驱动。运行双边沿、Hibernate 上升沿分别核，检测后仍须核 U1 PG |
| U2 PA39/40 ↔ U7，U7 INT1 → U2 | [LSM6DS3TR-C 表 4、9](https://www.st.com/resource/en/datasheet/lsm6ds3tr-c.pdf#page=24)按 3.0 V，U7 输入高/低界 2.10/0.90 V，输出 2.8/0.2 V 对 U2 余 0.49/0.79 V。总线释放为 3.0 V | 核主控带载拉低，禁用 3.3 V 内拉。U7 数字输入绝对上限为 VDD_IO + 0.3 V，掉电时不得按正常电平推断容限 |

两缓冲器按 [74AUP1G17 表 7](https://assets.nexperia.com/documents/data-sheet/74AUP1G17.pdf#page=6)的 3 V、−40～85 ℃ 档。上下界算例用 `(Vout ± Iin × Rs) × Rd / (Rs + Rd)`，高电平取串阻 +1%、下拉 −1% 且扣输入电流，低电平反向取值。内拉另与 Rd 并联。没有推算未给出的全温门限。

**速率建议**　U1 手册第 31 页给出 1–10 kΩ，400 kHz 典型 4.7 kΩ。R1/R2 标称在上端，+1% 时达 10.1 kΩ。按 [UM10204 表 11 和 §7.1](https://www.nxp.com/docs/en/user-guide/UM10204.pdf#page=44)的 `tr ≈ 0.8473 RC`，10.1 kΩ、300/1000 ns 时总电容预算约 35/117 pF，含探头。首板建议 I²C2、I²C3 从 100 kHz 验证，核 SCL/SDA 两端 30%–70% 上升时间、低平台和应答后再选速率或阻值。降速不解决掉电注入。

PA44 若误开内部上拉，即便 U11 输出理想 0 V，按 10 kΩ 上拉到 3.3 V 与 43.2 kΩ、1 MΩ 到地估算也有 2.66 V，可能误报插入。黄山派 [PA44 检测](../../apps/product/src/product_charger_detect.c)采用输入与双边沿，锁版 `rtos/rtthread/bsp/sifli/drivers/drv_gpio.c:548–559` 给双边沿选 NOPULL，给单上升沿选下拉。改中断方式后须复查最终寄存器。

## 复位、休眠和供电先后

| 状态 | 审查结论和复验点 |
|---|---|
| 冷启动、复位、恢复与下载 | 模组表 3-1 将 PA10、24、25、27、39、40、44 列为输出，PA11 为 I/O，PA34、41 为输入。方向不能说明复位驱动值或持续时间。核 ROM、boot、接收器、Product 到驱动接管的先后，尤其 PA44 与 U11、PA27 与触摸中断。厂商未给出允许注入值前不认定安全 |
| 关屏与普通睡眠 | 触摸 R11–13 跟随 LCD_3V3，须在掉电前停事务、屏蔽触摸中断，核 PA09 复位及新三脚不会供电到屏。分别核 TP4/6 残压、M2、M3 和 IMU 唤醒。恢复后复查拉阻与挂起标志 |
| Hibernate | [现实现](../../apps/product/src/product_hibernate.c)给 PA34、44 配 NOPULL，仅选按键与插入两路 PMU 槽。U5 可能仍供电。核 RTC 拉阻、IO 保持、长按和误醒，不能把普通抬腕唤醒推作关机唤醒 |
| U2 IO 先掉电 | 外拉、按住的 U6、插线时的 U11 和高态 INT1 均可能向模组注入。按接收端为零、源 3 V 的电阻估算，每根 10 kΩ 约 0.30 mA、R28 约 3 mA、R47 约 70 µA。INT1 无独立串阻。以上不是允许值。核 IO、VIO_CHG 斜坡和残压，确认超限才评估同域供电或隔离 |
| U5 先掉电、船运及退出 | 禁止模组强拉高失电外设。缓冲器 IOFF 在 VCC=0 规定条件下仅约束自身。船运仍有 VBATS、按键和插线恢复路径。复核按住、松开、慢爬升及无外部输入时的退出行为，M2 断开不能模拟整板断电 |

[U1 第 34–35 页](https://m5stack-doc.oss-cn-shenzhen.aliyuncs.com/1157/AW32001E.pdf#page=35)给出 REG01 复位 0xAC、CEB=1。[Product 冷启动](../../apps/product/src/product_charger.c)和 [OTA 接收器启动](../../apps/ota_loader/src/startup.c)都沿用黄山派开屏轨、PA30 和 400 kHz。[充电服务](../../apps/product/src/product_charger_service.c)存在 `wristflow_charge_begin_auto`，另有手动路径。V1 无电芯温感，按[禁充约束](BATTERY.md)隔离自动和手动入口，复核重置后的禁充读回、异常和通信失败处理。禁止用默认位、早期一次读回或 PA44 检测替代全过程验证。

## 按板型编译的边界

| 功能 | A13 → G02R2 | 锁定 SDK 与项目核对 |
|---|---|---|
| 触摸 I²C1 | SDA PA33 → PA24，SCL PA37 → PA25 | `drivers/hal/bf0_hal_pinmux.c:634–674` 有 I²C PINR 路径。排除黄山派 SPI1/TF、PA25 外部 32 kHz 与 PBR 占用。复位仍 PA09 |
| 触摸中断 | PA41 → PA27，WK3 | SDK `customer/boards/sf32lb52-lchspi-ulp_base/` 的 Kconfig.board 默认 41，bsp_pinmux.c:175–181、209–211 配卡检测和旧触摸脚。bsp_lcd_tp.c:91–98 的旧下拉会影响新 IMU。[Product 包装](../../apps/product/src/product_hibernate.c)仍调用原函数。若启用该唤醒须核 PBR3 输入使能 |
| IMU INT1 | PA31 → PA41，WK17 | `bf0_hal_hpaon.c:244–251、324–334` 与[抬腕 IRQ](../../apps/product/src/product_wrist_irq.c)按 GPIO 查询唤醒序号。更新[板级定义](../../boards/sf32lb52-lchspi-ulp/wristflow_board.h)、诊断标注及轴向，核中断拉阻、高态电流和退出清理 |

优先沿用独立板型配置，保留黄山派目标与 SDK 锁。V1 映射同时覆盖上电、掉电、休眠和恢复。共享屏电源分支有编译守卫，不能仅改数字或关闭守卫。A16 前核两板各自的有效配置、启动与恢复镜像和编译产物，实机再验证冷启动、触摸、抬腕、反复休眠和串口救援。

<a id="fit"></a>
## 测流和装配复核

六组断点两侧都与[夹具定义](fixture.html)相符。测流版不贴 R19–23、R33，日用版贴齐。TP1/13/17 同为 VSYS，分支不能简单相加，M1 不含 D11。TP8/9 串口中心距 1.14 mm，TP10 为地。针床按实际坐标定位，2.54 mm 排针只在转接板上。

| 组 | TP | 跨接 | 两点中心距 mm | 后盖侧直探阻挡 |
|---|---|---|---:|---|
| M1 电池下游 | 11/12 | R22 | 2.190 | 电池 |
| M2 模组与 U5 | 13/14 | R23 | 2.080 | 电池 |
| M3 屏总支路 | 1/2 | R19 | 4.550 | 电池 |
| M3A 屏主路 | 3/4 | R20 | 6.368 | 电池 |
| M3B 屏逻辑 | 5/6 | R21 | 4.473 | 马达、留板喇叭 |
| M4 功放 | 17/18 | R33 | 2.560 | 电池 |

从 KiCad 板背读 TP1–19，与联合 STEP 逐点核中心。用直径 1 mm、长 8 mm 的理想圆柱向盖侧求交。电池还覆盖 TP7–10，拆盖并移走随盖件后，**TP6 仍与喇叭和垫片相交**。从表盘正视沿 −X 偏移，假定针尖接触半径 0.15 mm、定位预算 0.10 mm，偏 0.55 mm 用尽焊盘余量，仍与喇叭交叠 0.121 mm³。偏 0.65 mm 名义避开，焊盘预算欠 0.10 mm。仅覆盖所试针径与方向。建议 P01 优先移 TP6，或用实际细针复核。装喇叭前可另验裸板，不能代替装后复测。

[R05 输入](../../mechanical/v1/README.md#r05-input)按板背至绝缘膜 1.49 mm，含焊料的 F1/U7 高 0.98/0.94 mm，扣 0.10 mm 翘曲与 0.50 mm 假设膨胀后余 −0.09/−0.05 mm。优先移出电池投影，U7 连同去耦和方向重核。侧键空程 0.52 mm，键帽走 0.72 mm 才对应柱塞 0.20 mm。原运动表显示 0.80 mm 尚无硬止挡。原侧拔表按每侧工具 0.35 mm，SUR/SH 至腔壁分别 −0.170/−0.079 mm。须以真实线束、工具和开关行程复核。另保留天线整机加载、U1.B2 塞孔盖帽与封装极性待验。

## 复核证据

主工作树本地 `artifacts/`，SHA-256 前 12 位。A13 网表 `1c3faa51601d`，G02R2 板 `1b554936dc52`，共用 G02 联合 STEP `44087e92bf46`。模组 V0.3 `697d5c10636d`，U1 V1.4 `881b345e7ef9`。SDK `421126d9`。先前的拔插与行程数据见 `pcb-global-g02/G02/sweep.csv`、`comparison/button.csv`。

- KiCad 10.0.8 执行 `kicad-cli pcb drc --refill-zones --severity-all --all-track-errors --format json --exit-code-violations`，输入 `pcb-global-g02/G02R2/WristFlow-G02R2-HOLD.kicad_pcb`，输出 `v1-a14-review/drc.json`。零违规、未连和忽略项。未保存重填板，不含原理图一致性检查。
- 另以 KiCad Python 执行 `python -B v1-a14-review/audit.py`，直接比对 136 位号、404 个逻辑脚、80 网。仅 U2 的 7、11、15、18、19、21、25 脚有上述差异，另四个无网固定片。输出 `check.log`、`probe.csv`。正式符号、封装和线序仍待 A15/A16 核对。
- 初次 STEP 枚举超过 25 秒，延长超时后以 R04.1 环境 CadQuery 2.6.1 执行 `python -uB v1-a14-review/probe.py`，回读 236 个命名项，结果见 `probe.log`。仅为静态几何和敏感性试算，未验证真实针床、线束、公差、波形、功耗或长期运行。
