# WristFlow V1 单主板原理图

2026-12-13，A07 起各版基线见本页验证记录。A06 基于 `3c2f609`，A05 基于 `006bca7`，A02–A04 基于 `1c9bbed`。范围见[首版决定](../../docs/BASELINE.md#structure-then-schematic-20261212)和[结构输入](../../mechanical/v1/README.md#choice-20261212)。活动项见 [STATUS](../../docs/STATUS.md#current)。无板框或布线，禁止据此投板。

## A10 图纸读法

嘉立创 EDA 专业版工程 `WristFlow-V1`，由客户端打开同名 `.eprj3`。工程及第三方库留本机，勿手改或移动工程目录。A01 的说明占比高，A02 按用户提供的旧表图纸改用细框分区、右下角标题、蓝色位号和红色网络名，沿用首版电路范围。

- **P01 系统架构总览**以模组为中心，29 条候选连接按模组脚号、GPIO、网络名和外设端点对齐。全页为可编辑示意图，不进入网表。运动检测见 P07，马达及扬声器见 P08。屏座折向已变，PA 编号不能当作连接器脚号，[原座及参考针表](SCREEN.md)须按实物复核。
- **P02 电源管理**包含 U1 和 [J1、F1、R29 电池侧电路](BATTERY.md)。上方为框图，实际磁吸输入见 P09，M1 电池总路、M2 模组与逻辑电源见 P06，M3 屏域见 P05，M4 功放见 P08。由模组输出供电的负载也会计入 M2。

- **P03 主控模组与调试**采用 [LC-OPEN-SF32LB52-MOD-N16R8](https://item.szlcsc.com/45024582.html)。U2.1 与 U2.2 共用一个位号。27 脚接 VSYS_MOD 和 4.7 µF、100 nF 去耦，61 脚接 VBAT 和 100 nF。PA10/11 与 U1 的 SCL/SDA 已跨页连接。PA19/18 分别经 100 Ω 至 DBG_TX/RX，调试触点在 P05，夹具待验。PA12–17 留给模组内 Flash，PA22/23 留给晶体。PA01 与 PA30 暂不外接，移植时复查启动输出。

- **P04 显示与触摸**沿用黄山派屏座 CN1，接入 QSPI、复位、片选、帧同步、触摸和屏侧无源器件。图上标出屏尾与板端四角的参考对应。两路供电接至 P05，[朝向假设](SCREEN.md)待复核。
- **P05 显示电源与测流**接入 M3、M3A、M3B 与 TP1–10，落实屏域开关和调试端点。P02 的 M3 示意由本页电路补充，P03 的 DBG_TX/RX 接至 TP8/9。见[电源与测量依据](DISPLAY-POWER.md)和[夹具接线预览](fixture.html)。主板只留焊盘，夹具转 2.54 mm 排针，样板和日用板有不同装配要求。

- **P06 主控供电与开关机**接入 M1、M2 与 TP11–16。U5 输出 3.0 V 给充电总线上拉及 U6。外置常开键经 Q1 控制 U1 的 INT，另经 U6 驱动 PA34。P02 的 R3 改为 470 kΩ。两种关机均保留。见[计算、装配与冷启动救援](MAIN-POWER.md)。

- **P07 运动检测**沿用 [LSM6DS3TR-C](https://item.szlcsc.com/1054343.html)的片上计步和绝对腕倾斜事件。U5 的 VIO_CHG 经 R30 到 VDD_IMU，计入 M2，独立于屏开关。正常与测流装配都贴 R30。船运切断 SYS 时不保留计数，关机前须先保存。

- **P08 马达与扬声器**接入 PA20 马达驱动和续流、PA42 负载开关、NS4150B 差分输入与桥接输出。新增 M4 和 TP17–19，见[驱动与验证条件](MOTOR-AUDIO.md)及[六组夹具](fixture.html)。两种装配使用相同 PCB。

- **P09 磁吸输入与插入检测**从 TP20 / TP21 板端经 U10 到 P02 的 VIN_PROT，U11 取保护后电压，经 R47 接 P03 的 PA44。详见[门限、保护边界与验配](MAGNETIC-INPUT.md)。不指定母座左右极性；TP20 / TP21 不加入六组测流夹具。

## A10 验证和采购范围

2026-12-13，基于 `c37235f`。专业版 4.1.105 本机工程新增 P09，更新 P01–03 引用及九页图签。主工作树 `artifacts/v1-sch/` 中运行 `python go_next.py A10 tidy10`、`python -u verify10.py`，从磁盘重开后导出，`python audit_next.py 10` 核原 350 脚的网络、料号和封装不变，核新增 46 脚、NC、工程焊盘号和装配用量。133 个位号、396 脚、80 网，严格 DRC 0 错误、0 警告。原 VBUS_DET 单端警告由 U2.2、R47.1、R48.1 实接消除。未编译、未上电、未验配，禁止投板。

- 初次预览缺 `pdftoppm`，改用 PyMuPDF；旧版检测曾把 PA09 当作 A09，改用整行图签核对。已校正输出端口方向及板端正负标记，复核打印图与跨页引用。打印版 `WristFlow-V1-A10-print.pdf` SHA-256 为 `55781dafd6163f951469f88aa8a7765db52bef8b22214f9d663dd2f13c864108`，同前缀 `.nets` 为 `b6ca0364807d090132ce25d417f210de899f2113ac7340307dfaf6a80a036c41`。同处保留原始 PDF、PNG、BOM、端点 CSV 和 DRC JSON。
- 12/12–13 快照：日用 108 件约 49.43 元，测流 102 件约 49.40 元，46 种按页面换算量各一份约 95.55 元。沿用 A09 排除范围，另计磁吸套装与引线。板端 21 个 TP（含磁吸两端）及 4 个马达、喇叭焊盘不采购。U10 [自动重试版](https://item.szlcsc.com/4230598.html)可单买，约 4.99 元；[锁断版](https://item.szlcsc.com/4230592.html)页面起购 3000 只。两者故障行为不同，不直接替换。

## A09 验证和采购范围（历史）

2026-12-13，基于 `dec0c5c`。主工作树本机 `artifacts/v1-sch/`，专业版 4.1.105。新增 P08，更新 P01 马达归属、P02 测流引用和 P06 装配说明。首次导出发现 SP1 和 AMP_VCC 标注靠近边框，调整后运行 `python reopen_next.py 9`，重开后重新导出。用 PyMuPDF 查八页图签与引用，复核 P08 打印图。`python audit_next.py 9` 比对原 286 脚网络与料号，核新增 64 脚、全部焊盘号、断点和两个版本用量。严格 DRC 0 错误，唯一单端警告为 VBUS_DET（U2.2）。VIN_PROT 仍无实际输入。未编译、未操作设备。

- 共 114 个位号、350 脚、73 网。19 个测试点、4 个后盖引线焊盘不采购。日用 91 件约 43.71 元，测流 85 件约 43.67 元。日用 38 种按页面换算量各一份约 85.97 元。12/12–13 快照，备选 SS14FL 库存为零，改用 B5819W。未含屏幕本体、马达、喇叭、电池、线束、侧键、充电入口、夹具、运费和制板装配。
- `WristFlow-V1-A09-print.pdf` SHA-256 为 `53f950e1ef16217765fe4760417f5fbc72d73d65f6d668079f8cb7c7759a94c4`，`.nets` 为 `3ce1bab9945ec7f214f2753a4138719bee3f0397b04755bbec4cf04486c0236b`。同前缀保留原始 PDF、逐页 PNG、BOM、网络端点 CSV 和 DRC JSON。
- `uv run --with playwright python fixture9.py` 在 Edge 无头模式 980 和 390 px 下，各切换六种测流、两种下载并返回 M1。对照网表核表头方向、断点两端、串口、跳帽数、说明和页面宽度。针床与串口隔离实物未验。

## 运动检测复核

依据 [ST DocID030071 Rev 3](https://www.st.com/resource/en/datasheet/lsm6ds3tr-c.pdf#page=20)表 2、4、7、9、18 和 §7.1，采用 Mode 1。VDD 与 VDDIO 同接 3.0 V，符合 VDD 1.71–3.6 V、VDDIO 1.62 V 至 VDD + 0.1 V。C18、C19 各 100 nF，分别靠近 5、8 脚。1–3 脚接地，12 脚 CS 拉高，6、7 脚接地。9 脚 INT2 不外接，10、11 脚焊接且电气悬空。

| U7 | 模组 | 首版约束 |
|---|---|---|
| 14 SDA / 13 SCL | U2.9 PA39 / U2.8 PA40 | I²C3，7 位地址 0x6A，读 0x0F 也应得 0x6A。R31、R32 各 10 kΩ，先用 100 kHz。按 [TI 上拉计算](https://www.ti.com/lit/an/slva689a/slva689a.pdf#page=3)，30%–70% 上升时间约 0.8473 RC，100 pF 时约 0.85 µs，须实测。 |
| 4 INT1 | U2.25 PA31 | 保留芯片内部 INT2 合并至 INT1 的路由。3.0 V 下 VOH 最低 2.8 V，按模组 3.3 V 时 VIH 2.31 V 估算余 0.49 V。检查中断静态电平、读源清除和 AON 唤醒。 |

[板级定义](../../boards/sf32lb52-lchspi-ulp/wristflow_board.h)与[现有 Product](../../apps/product/src/product_imu_diag.c)使用上述三脚，探测 0x6A 和 0x6B。黄山派已有[片上能力证据](../../docs/HARDWARE-CAPABILITIES.md)，首版不引入替代算法。现有初始化打开 PA39/40 内部上拉，移植时优先只用外部上拉，检查启动、Hibernate 和掉电时的默认上下拉。控制输入绝对上限为 VDDIO + 0.3 V，不能靠 3.3 V 上拉跨越失电状态。拆 R30 调试前先隔离总线及中断驱动，确认无反灌。板上需标出 1 脚与表带方向，避开马达和板弯区域。按安装坐标重验翻腕方向、关屏计数连续性、休眠与启动失败恢复。

## A08 验证和采购范围（历史）

2026-12-13，基于 `fe98894`。专业版 4.1.105，新建 P07 后校正库符号的镜像显示，按引脚号布线。在主工作树本机 `artifacts/v1-sch/` 运行 `python reopen_next.py 8`，重开后核七页图签与 P07 排版，逐脚对照网表、工程焊盘和物料。原 262 脚网络不变。83 个位号、286 脚、59 网，严格 DRC 0 错误，6 个单端警告为 AMP_EN、DAC1P/N、VIB_PWM、VBUS_DET、VDD33_VOUT2。未编译、未操作设备。

`WristFlow-V1-A08-print.pdf` SHA-256 为 `e85df54be1a53e905d409eebbc9d931716af19ed7dbeb92bb9f55dc65d5d2d93`，网表为 `5d0eb8d2479c97e1e43bb355083cfc83f9d5a65b5aae90d88715e87b8efb66a9`。新增芯片 C967633 快照单价 4.80 元，日用 67 件约 42.26 元、测流 62 件约 42.23 元。日用 31 种按换算量各一份约 75.64 元，估价范围沿用 A07。

## A07 验证和采购范围（历史）

2026-12-13，基于 `bdfcc3f`，专业版 4.1.105。主工作树本机 `artifacts/v1-sch/` 重开 A06 时工程尚未就绪，核对六页标识后重试。P02 移除旧温感端口后网名变为自动编号，重新建立命名导线。运行 `python reopen_next.py 7` 关闭自建会话并重开，调用 `go_next.py A07 read`、`render.py`、`print_style.py` 和 `audit_next.py 7`，复核图签、P02 排版、网表、焊盘及严格 DRC。

- 77 个位号、262 脚、58 网，原 254 脚网络和料号不变。0 错误，9 个单端警告为 IMU 三线、AMP_EN、DAC1P/N、VIB_PWM、VBUS_DET 和 VDD33_VOUT2。J1 固定片标 NC。精确焊盘尺寸、线束、保护板和 F1 仍须复核。未编译、未上板、未充电。
- `WristFlow-V1-A07-print.pdf` SHA-256 为 `18c24e0d53f3a4dcff709a1ce41e925808aa7814999304542dcc3706cfe57aa3`，网表为 `97a6c42ee28cd6bf99aa7593dc60f09f5ad13b6375c1611f296e82b1e897c7c1`。12/12–13 快照，日用 61 件约 37.40 元，测流 56 件约 37.37 元。日用 30 种按换算量各一份约 70.84 元，未含电池、线束、屏幕本体、侧键、夹具、后续电路、制板装配和运费。

## A06 验证和采购范围（历史）

2026-12-13，专业版 4.1.105。主工作树本机 `artifacts/v1-sch/` 保留原始导出和打印图。保存、关闭自建会话后按工程路径重开，首次读取未就绪，核对工程与页名后重试。运行 `python go6.py read6`、`python render.py WristFlow-V1-A06 1200`、PyMuPDF 环境下的 `print_style.py WristFlow-V1-A06 WristFlow-V1-A06-print 1620` 和 `python audit6.py`。接续时重新读取六页，`python render.py verify6 900` 导出的网表和 DRC JSON 与 A06 一致。检查图签、跨页引用、P02 和 P06。Edge 无头模式以 980、390 px 分别切换五种测流和两种下载，再返回 M1，按网表核对端点、跳帽、说明切换与页面宽度。

- 74 个位号，254 脚、57 网。A05 的 214 脚网络不变，旧件仅 R3 换料。逐脚比对新增器件、工程焊盘编号与 16 个不采购触点。严格 DRC 0 错误，10 个单端警告为 IMU 三线、AMP_EN、DAC1P/N、VIB_PWM、CHG_NTC、VBUS_DET 和 VDD33_VOUT2。BAT_PACK、VIN_PROT、KEY_FEED 和 KEY_RAW 已有多个端点，仍缺外部器件。额外核对打印图签时未找到 pdftotext，改用 PyMuPDF 逐页读出 A06 和日期，六页均匹配。未改固件、未编译、未上板。
- `WristFlow-V1-A06-print.pdf` 的 SHA-256 为 `02b42eb2a290fb97a8a8e78b5ad6388fcfa6fb909a9c6e33cc46867424648d4d`，原生网表为 `b657f7c631ff3d929ec5e4295e570b32596cfe34c14603f92afb8049958f0ae7`。同前缀的 `-nets.csv` 列端点，`-BOM.csv` 分列两种装配。依据 12/12–13 商品快照，日用 58 件约 35.01 元，测流 53 件约 34.98 元。日用 28 种按页面换算量各一份约 58.92 元。未含电池、开关、屏幕本体、夹具、后续电路、运费和制板装配，未下单。

## A05 验证和采购范围（历史）

2026-12-13，专业版 4.1.105.0339a6cd，工程与导出目录沿用 A04。核对 Product 实际包装函数、板级实现、锁定 SDK 触摸掉电、黄山派 V1.2 核心板和两份器件手册。初次查库和重开读取有超时，客户端就绪前获取图页标识失败，复查会话和五页 ID 后成功。已修复初稿端口遮挡和网络名重复。保存并关闭自建会话，重开运行 `python go5.py read5`、`python render.py WristFlow-V1-A05 1250`、PyMuPDF 环境下的 `print_style.py WristFlow-V1-A05 WristFlow-V1-A05-print 1560`、`python audit5.py`。核对五页图签、跨页标注与 P05 打印图。Edge 无头测试在 980 和 390 px 下分别切换三路测流与下载，校验端点、跳帽数量及页面宽度。

- 54 个位号含 10 个仅进 PCB 的触点，214 脚、52 网。A04 原 177 脚网络、料号和封装未变。逐脚核对新增器件、三对断点、UART 和接地，对照封装检查所有焊盘编号。严格 DRC 0 错误，11 个单端警告为 IMU 3、侧键与提示 5、CHG_NTC、VBUS_DET 和 VDD33_VOUT2。M2 仍未接通，未编译固件、未接设备或实测。打印版 SHA-256 为 `036ca1124453f2f4e760071eb7a5c8a9e18fd62ec6fddbeecb31c3584e4c6640`，网表为 `dc88e6791a68e60adacc667b02e657823de2d538a3cd95a4e564b909551f3752`。
- `WristFlow-V1-A05-BOM.csv` 分列日用 44 件和测流 41 件，已画物料分别约 32.90 和 32.89 元。日用版 21 种按页面换算数量各一份约 53.09 元。复用 12/12 估价，新增 4 种按 12/13 商城快照，未含夹具、屏幕本体、后续电路、运费和制板装配。触点不采购，钢网开口须在 PCB 阶段取消。`WristFlow-V1-A05-nets.csv` 可按网络查看端点。

## A04 验证和采购范围（历史）

2026-12-12，在本机 `artifacts/v1-sch/` 使用嘉立创专业版 4.1.105.0339a6cd。初次改页名未生效，保存图页后再改成功。四路交点创建失败，地线改为两个三通节点。初稿端口文字重叠已调整。关闭自建 CLI 会话，按工程入口重开。首次读取时工程标识校验未通过，待客户端就绪后核准工程、原理图和四页 ID，再运行 `python go4.py read4`、`python render.py WristFlow-V1-A04 1300`、用本机 PyMuPDF 环境运行 `print_style.py WristFlow-V1-A04 WristFlow-V1-A04-print 1680` 和 `python audit4.py`。

- A04 共 33 件、177 脚、49 网。前三页原有 101 脚网络、料号和封装不变，打印版图签外主要区域与 A03 像素一致。所有引脚号与工程焊盘号匹配，CN1 的 40 个焊盘中心与 C9900173937 库一致，按板端网名转换逐脚匹配官方 LCD 板。已核四页图签和 P04 排版。A04 打印版 SHA-256 为 `eca035f09a265934ce0fbb8eddace5c60fd85f053a66f7ed2abf5af7c365b174`，网表为 `b287ef93f4ed47922db591f8bde60274e525b2c1fbb6784cd83eb8f7122e5db6`。
- 严格 DRC 0 错误，15 个单端警告与网表逐一对应。屏电源使能 2、IMU 3、侧键和提示 5、调试 2，另有 CHG_NTC、VBUS_DET、VDD33_VOUT2。A03 的 6 个多端未闭合网络仍保留，新增 LCD_SYS_SW、LCD_3V3 也只有负载，LCD_VBAT 经 R16 等待上游。未进行固件构建或硬件验证。
- `WristFlow-V1-A04-BOM.csv`、`WristFlow-V1-A04-nets.csv` 分别列物料和网络端点。16 种立创物料逐项核对商品型号与公开报价，另计淘宝屏座 1 只。已画器件按单板用量约 32.14 元，按商城页面换算数量各一份加屏座约 46.76 元。均未计运费、W-010 屏幕本体、后续电路、制板或装配。截图与页面数据仅作估价，未下单。

## A03 验证和采购范围（历史）

本机主工作树 `artifacts/v1-sch/`，专业版 4.1.105.0339a6cd。CLI 保存、关闭自建会话后按工程路径重开，在该目录运行 `python go.py back3`、`python render.py WristFlow-V1-A03 1300` 和 `python audit3.py`。原生导出及灰底打印预览、BOM、逐网端点、DRC、网表均以 `WristFlow-V1-A03` 为前缀。打印版 SHA-256 为 `f40d2f2786acd953e30db395efa3e1822b947f6030411fa9eb82f544990eb204`，网表为 `45a82ff2a740b119b5603cd83baef136e973491cce5eb4f28feacab3ea01fa4a`。

- 初版 89 个偏离网格警告已通过重排消除。最终 14 个器件、101 个引脚与工程封装编号一致。U2 的 68 个引脚含 22 个明确不接，项目封装与系统库的 68 条焊盘数据一致。前两页电气连接与 A02 一致，已复查三页输出。
- 严格 DRC 0 错误，27 个警告逐项对应单端网络。屏与触摸 14、IMU 3、按键和提示输出 5、调试 2、NTC / VBUS_DET / VDD33_VOUT2 各 1。另有多端但尚缺连接的 VIN_PROT、VBAT、VSYS、VSYS_MOD、VIO_CHG、CHG_INT_N。M2 尚未连接 VSYS 与 VSYS_MOD，故当前图不能供电使用。
- 2026-12-12 逐项匹配立创商城商品页的料号、型号和公开报价。仅已绘的 8 种物料显示有货，单板用量折合约 31.48 元，按页面包装换算量各一份估算 39.26 元。主控 29.90 元，[充电芯片](https://item.szlcsc.com/5725683.html)参考单价 1.2718 元。实际结算价、最小起订量和贴片库存需另核。未含后续页、接口、运费、制板和装配。没有下单或联系商家。
- U1 工程封装的 9 个铜盘直径约 0.240 mm、节距 0.500 mm，顶层锡膏用 9 个独立填充图形。[艾为 V1.4 第 45 页](https://m5stack-doc.oss-cn-shenzhen.aliyuncs.com/1157/AW32001E.pdf#page=45)推荐直径 0.260 mm。布板前核实铜盘、阻焊和锡膏，再按[嘉立创工艺能力](https://www.jlc.com/portal/vtechnology.html)核板层、表面处理和贴装，不能用原理图 DRC 代替。已确认本机 KiCad CLI 10.0.8 有 PCB 导入、DRC 和生产文件导出命令，未做本工程转换。若采用 KiCad，须逐焊盘核对网络、方向和钢网开口。
- 模组 18 × 27.9 mm 与结构候选长宽相符。DS5203 §8.4 建议天线伸出板边，否则核对净空及底板开窗。位置、屏尾槽、金属件与电池投影尚未通过装配或射频验证。

## A02–A03 电气复核范围（历史）

下文 VIO_CHG、侧键和关机方式的待定记录由 [A06](MAIN-POWER.md) 更新。电池与温感见 [A07](BATTERY.md)，U1 输入设计和待验电压边界见 [A10](MAGNETIC-INPUT.md)。

以黄山派 V1.2 官方工程的核心板第 2、14、20、29、31、32、33 页与屏板第 1 页为参考，对照 [Product 引脚](../../boards/sf32lb52-lchspi-ulp/wristflow_board.h)、[冷启动充电控制](../../apps/product/src/product_charger.c)及模组 DS5203-SF32LB52-MOD-1 V0.2 表 3-1、设计检查表。B-R2 引脚不直接继承。

| U1 球位 | A02 连接 | 依据与未决项 |
|---|---|---|
| A1 IN / A2 SYS / A3 BAT | VIN_PROT / VSYS / VBAT，各接 4.7 µF 到地 | C1 为 50 V，C2、C3 为 16 V。核实直流偏压下有效容值。输入防反接、限流、浪涌、ESD 和 PA44 检测限压均待设计。 |
| B1 NTC | CHG_NTC 只到端口 | 电池包保护、温感引出和温窗未知。需核实电芯与保护资料再定偏置和充电参数，禁止直接套用开发板的自动 200 mA 或手动 80 mA。 |
| B2 INT / B3 VDD | CHG_INT_N 通过 R3 上拉到 CHG_VDD，C4 对地 | [AW32001E V1.4](https://m5stack-doc.oss-cn-shenzhen.aliyuncs.com/1157/AW32001E.pdf)图 1、引脚定义及第 41 页均给出 1 µF，表 6 列 0.1 µF。暂用 1 µF，需澄清差异。VDD 不带系统负载。 |
| C1 SDA / C2 SCL / C3 GND | CHG_SDA / CHG_SCL / GND | PA11 / PA10 对应 I2C2。R1、R2 各 10 kΩ 到独立 VIO_CHG，来源待定。400 kHz 须核上升时间、逻辑阈值和关屏时反灌。 |

### 不能由网表判断的条件

- U1 的 SYS 默认档 4.60 V。在 VIN 5 V、100 Ω、无充电电流下，规格上限 4.69 V，距模组 4.70 V 上限仅 10 mV。须验证冷启动、插拔及负载突变，不能只依靠启动后写寄存器。电池供电还须核查模组 3.2 V 下限。VBATS 直采，不外分压。
- 无输入、CEB=1、VBAT=4.35 V、ISYS=0 时，手册第 8 页给出 PCB 过温保护开启时典型 / 最大 27 / 38 µA，关闭时 21 / 32 µA，不含外部 NTC。Hibernate 仍可能由电池供电，无独立的充电芯片 Hibernate 档。船运在 VBAT=4.5 V、VIN=VSYS=0、FET_DIS=1 下最大 1 µA。这些均非整机实测。
- PA34 长按约 10 s 的复位、INT 默认约 16 s 的电池路径复位与船运退出须分别验证。模组建议 PA34 用 10 kΩ 下拉，与直接用电池偏置且按住仅约 10 µA 的目标有冲突。下拉级和隔离未定，不能将 PA34 与 INT 短接。关机方式仍待决定。
- PA38 / PA26 控屏、PA30 原控传感器，现有启动钩子会拉高三者。熄屏计步和充电总线须分别核对电源域。PA01 是旧 BSP 输出，不能当作 W-010 必接线。模组内 Flash 和晶体占用脚、调试串口与 SWD 复用须按具体料号复核。PA42 控制功放，NS4150B 候选在 3.6 V、CTRL=0 V 时关断电流典型 0.1 µA、最大 10 µA。马达、功放和跨域注入见[功耗约束](../../docs/BASELINE.md#v1-power-constraints-20261208)。

## A02 验证记录

主工作树本机 `artifacts/v1-sch/` 保留 `WristFlow-V1-A02.pdf` 原始导出、`WristFlow-V1-A02-print.pdf` 灰底打印版与两页 PNG、`WristFlow-V1-A02.nets` 和 `WristFlow-V1-A02.drc.json`。打印版仅改 PDF 颜色指令，编辑器保留默认底色和库符号颜色。打印版 SHA-256 为 `6eaf44cd0fd7877cf1cb42d6651ca7fbedf15c2a7c41d9ff944fca96ebce9cff`。

1. 用 `lceda-pro --help`、`doc api` 核对专业版 4.1.105.0339a6cd。通过 CLI 的 `invoke` 编辑原生图元和器件并保存。初次导出发现端口反向、自动标签重叠及电容名称不匹配，已调整端口与显示属性并恢复库值。A02 重建文字定位，拉开 C1 地符号和 VBAT 间距。
2. 该版本无新版持久化等待接口。关闭自建后台会话，使用 `lceda-pro open --headless --path <工程入口>` 重开。首次从文件打开时等待创建会话的旧工程 ID 超时，复核实际文件路径、图页 ID 和内容后继续。A02 重开后运行本机 `python go.py readback`、`python render.py WristFlow-V1-A02 1360` 和 `python verify.py`。用 Poppler 检查两页排版、交叉线与网络标注。
3. `sch_Drc.check(true,false,true)` 返回 0 错误、1 个 `SHOWDANDLING`，按图元 ID 定位至 U1.B1 的 CHG_NTC，温感电路确实未完成。JLCEDA 网表 SHA-256 为 `6ef7a63964039e64abca57937d344a992f70f7b692e4ee977a863214c7258850`。U1、C1–C4、R1–R3 共 23 脚、10 网逐脚匹配，A01 与 A02 连接一致。端口有名字不能证明对端已接好，仍须人工复核完整网表。

没有变更固件、构建或操作设备。本轮验证只涉及资料、图纸与局部网表，不能推断充电安全、关机电流或续航。
