# WristFlow V1 单主板原理图

<a id="d06"></a>
## A19-D06 分模块复核及首板交接候选（2026-12-24，HOLD）

基于 D05 原包，按 [用户决定](../../docs/BASELINE.md#v1-d06-r07-handoff) 另建独立原生副本。C2/C3 保持；新增 C33=VSYS/GND、C34=VBAT/GND，同 C962136 10 µF/16 V X5R 0603；R3 从 C23178 470 kΩ 改为 C25803 100 kΩ，原脚位与封装不变。详见 [D06-REVIEW](D06-REVIEW.md) 和 [精简 QA](../../docs/evidence/2026-12-24/D06-QA.json)。

**打开**　主工作树本机 `artifacts/v1-d06-proposal/WristFlow-V1-A19-D06-HOLD.zip`，SHA-256 `cb380356959d56002020330cd8a6b0bb7b58973e81f1a1e347018ddfbb74400b`，13 个文件（12 项清单 + SHA256SUMS.txt）校验一致。解压后用嘉立创 EDA 专业版打开同名目录内 `WristFlow-V1-A19-D06-HOLD.eprj3`，附 BOM、网表、原生 PDF、局部图、QA 和评审说明。工程包和生成件留本机，不入 Git。

**核对**　原生关闭重开，严格原理图 DRC 0，134→136 位号、408→412 脚，37 NC、80 命名网不变，旧 408 脚连接无差异，仅增 C33/C34 四端点；R3 替换后 1=CHG_VDD、2=CHG_INT_N。原 134 个器件位姿、面、锁定、焊盘几何、旧板框/孔槽、7 轮廓记录、6 禁布区及叠层一致。PCB 仅 375 待接端点且逐项匹配，走线/过孔/铺铜均 0；新电容仍未定位。BOM 51 行、日用 115 件、测流 109 件。原 D05 ZIP 哈希不变。

**边界**　SYS 4.69/4.70 V 绝对最大风险待验；已核官方黄山派同料、同默认档可保留架构，详见 [D06 比较](D06-REVIEW.md#huangshan-d06-20261224)。原叠层非目标 0.80 mm。允许工程师专业复核及第一轮布局，须叠加 [R07 局部限高/禁布](../../mechanical/v1/R07-LOCAL-KEEPOUTS.csv)，实际布局回传核装配后正式布线；不是投板包。原图、原结构、固件、设备不动，禁止投板、上电及试充。

<a id="d05"></a>
## A18-D05 磁吸输入、充电与电池（2026-12-24，HOLD）

基于 `9e9cc0d` 和下方 [A17-D04](#d04) 原包。按[用户决定](../../docs/BASELINE.md#v1-power-d05)，独立副本只改两处电气内容。C3 与 C2 同用 C962136，10 µF、16 V、X5R，保留 C0603 焊盘。U10.10 ITIMER 从 GND 改为显式不连接，保留贴装盘，U10.8 仍接地，U10.9 仍接 R44。详见[电源评审及布局要求](D05-POWER.md)、[电池输入](BATTERY.md#kxw-d05)和[磁吸输入](MAGNETIC-INPUT.md)。

**打开**　主工作树本机 `artifacts/v1-d04-charge-review/WristFlow-V1-A18-D05-HOLD.zip`，SHA-256 `82a227ad083e0f003d526b0742958618301bf1fa761f451581bf69aa3532db67`。完整解压后看 `评审说明.html`，用嘉立创 EDA 专业版 4.1.105 打开同名子目录内的同名 `.eprj3`，检查 Board1 → Schematic1 →「D05 主板供电与外设」及 PCB1。图页日期为 12/23。附单页矢量 PDF、缩览、两张局部图、双版本 BOM、完整网表、电源网络表和校验清单。商家截图和工程不进仓库，截图不入包。

**本机核对**　在上述目录用 Python 3.12.9，以下命令中的 `<工程名>` 为压缩包去掉 `.zip` 的名称。脚本和原始导出留在本机，未纳入工程交付。

- `py -3 -X utf8 -B revise.py` 校验 D04 归档后从原生文件新建工程。图页 SHA-256 `a8199f0411b250c4039b0b3618b209bf8323110fd720f92c466e0c6403739f77`，板文件 `496bbcfc34bc439b9a4456a5da43c811009883fe1f269e5d53c82c24bdae138a`。PCB 仅 C3 器件引用、U10.10 焊盘网络和版本说明有差异。库、Panel1、封装、位姿、锁定及孔槽不变。
- `verify.py <工程名>` 调用嘉立创专业版 4.1.105.0339a6cd 无界面重开。原理图严格 DRC 0 项。独立副本执行 `verify.py sync-rehearsal sync`，导入原理图更改和 PCB 保存均成功，前后均为 134 位号。保存后核原有板记录，除文档头外无差异，另有 11 条 PRIMITIVE 和 1 条空名 NET。交付包采用同步前已逐脚一致的简洁副本。
- `evaluate.py` 复算输入阈值、三星偏压曲线和充放电边界。`review.py <工程名>` 用 PyMuPDF 1.28.6 核打印版文字与图签，人工检查缩览、C3 和 U10。用 `package.py` 对照编辑器默认 BOM，51 行，日用 113 件、测流 107 件。仅 R19–R23 和 R33 在测流版不装。未核实时库存。
- `check_power.py <工程名>.zip` 对照 D04，核 134 位号、408 脚、37 个 NC、80 个命名网络和全部封装。比对 20 条电源及相关信号的 83 个端点，另核 29 个接地脚、TP1–19 和 6 组测流。忽略工程 ID 后，完整网表只有获准的两处变化。
- `archive_qa.py eda` 对照 14 项文件校验值。首次重开解压副本时读取工程树超时，关闭自建会话并延长启动等待后重开成功，网表和默认 BOM 与打包前相符。离线检查 390、780、1366 像素宽度的说明页、锚点、局部图与随包链接。
- `verify.py unpack-82a227ad083e pcb` 和 `board_qa.py` 从编辑器读回 PCB。C3 为 C962136，U10.10 无网。与 H01-J1 比较时，六个禁布区及一条多段线的内部编号有变化，按实际图形、层、规则和锁定核对一致。全部器件位置、方向、面、焊盘及阻焊锡膏扩展一致。PCB DRC 仅有 371 个未连接端点，逐项核对网络与焊盘 ID，覆盖全部有网焊盘。所有自建会话已关闭。

**边界**　未作新布局或布线，126 件位置待定。仍需核六层 0.80 mm 叠层、封装钢网、线束极性和带载保护。未改动 KiCad 试排，不可用旧网表覆盖本版。未改或编译固件，无设备操作。禁止投板、上电和试充。后续见 [STATUS](../../docs/STATUS.md#current)。

<a id="d04"></a>
## A17-D04 单页原理图评审（2026-12-23，历史原稿）

基于 `9c161d2` 和主工作树 12/20 的 A17-D03 原生单页工程。按[本轮决定](../../docs/BASELINE.md#v1-sch-20261223)使用 V1.8 整理九个功能区，保留 A17 电路与 [H01-J1](#h01-j1) 布局起点。图 06 侧键仍分船运退出和 PA34 唤醒，图 07 保留马达低边开关。未增加防抖电容或改动栅极电阻，原因和待验条件见[给硬件工程师的评审意见](D04-REVIEW.md)。未修改外部技能。

**打开**　主工作树本机 `artifacts/v1-a17-d04/WristFlow-V1-A17-D04-HOLD.zip`，SHA-256 `3a525b7bb12142d3d18863ee3d3131e79f20068a5a851c2b56085bcf86f118a9`。完整解压后用嘉立创 EDA 专业版 4.1.105 打开同名目录内的同名 `.eprj3`，在 Board1 → Schematic1 查看「D04 主板供电与外设」。随包有矢量 PDF、缩览、网表、双版本 BOM 和评审意见。图页源 SHA-256 `51fc8c9ed5287bdac5b9300fe38c7b15263a257cbf4a50f90dcc594983b2e4c2`。

- 在上述本机目录用 `lceda-pro open --headless` 重开 D03 副本，读取 135 个符号单元的引脚几何。用 Python 3.12 运行 `compose.py WristFlow-V1-A17-D04-HOLD` 生成独立文件夹工程。保留双单元 U2 和原生端口、接地及不连接标记，移动分区并调整局部引线。早期试排遇到超时和工程树未就绪，改为先核对实际板和图页，区分 Panel1 与 Board1。该版没有 `waitForAllDocsConsistent`，使用磁盘工程重开、等待图页就绪和网表复核。自建会话已关闭。
- `verify.py WristFlow-V1-A17-D04-HOLD` 调用 `audit.js`。严格原理图 DRC 0 项，134 位号、408 脚、36 NC、80 网。忽略工程 ID 后与重开 D03、历史 D03 导出和九页底本的完整网表一致。工程库、PCB1 和 Panel1 与原生 D03 逐字节一致。未重新同步 PCB。
- PyMuPDF 运行 `review.py WristFlow-V1-A17-D04-HOLD` 核图签和打印文字，检查彩色与灰度缩览及密集引脚。修正总线名遮挡、TP7 与使能线靠近和 IMU 电源名压框。打印副本保留暖白，去除页首网格并加粗零宽线。未改全局画布设置。
- `py -3 -X utf8 package.py` 对照编辑器默认 CSV、网表和 A17 清单，复核位号、封装名、料号、型号、19 个测点和六个测流断点。过滤值差异见评审意见。51 行，日用 113 件，测流 107 件，TP1–19 和 SP1/2 均不入单。压缩包 11 项内容逐一核对通过。未重新询价、核库存或核实实物互配。

本轮不涉及固件构建或设备操作。PCB 待布局布线，人工核网、制造与充电验证仍未完成。禁止投板、上电和试充。活动项见 [STATUS](../../docs/STATUS.md#current)。

## A17 九页原理图与板端基线（历史）

2026-12-15，原理图评审版为 A17，马达和磁吸板座已与无外接 NTC 的 P01-JST 统一。嘉立创布局起点改用 [H01-J1](#h01-j1)，实物互配和固件仍待核，禁止投板。范围见[首版决定](../../docs/BASELINE.md#structure-then-schematic-20261212)和[结构输入](../../mechanical/v1/README.md#choice-20261212)。活动项见 [STATUS](../../docs/STATUS.md#current)。A07 起各版基线见本页验证记录。A06 基于 `3c2f609`，A05 基于 `006bca7`，A02–A04 基于 `1c9bbed`。

<a id="h01-j1"></a>
## H01-J1 电池座修正与布局复核（2026-12-15，HOLD）

本机 `artifacts/v1-h01-j1/WristFlow-V1-H01-J1-HOLD.zip`，SHA-256 `79339b60ea35c02bc447e7575f92af2a6a902644620515db6a8538978056e27e`。解压看 `H01.html` 或[交接说明](H01.md)。基于 `7e28f04` 与下方 H01 Guide。保留原包、A17 独立原理图及 KiCad P01-JST。新包附 R05 限高 DXF，板框仍用 H01 的 OUTLINE。

**J1**　按 [JST ACH 第 1 页 2/3 极安装面和第 2 页一脚标记](https://www.jst.com/wp-content/uploads/2025/12/eACH-1.pdf)核 BM02B-ACHSS-GAN-ETF。原 H01 两侧纵向边距 3.674948 mm，低于建议下限 3.70。用 `py -3 build.py` 在归档副本只改 J1 工程封装的四盘及一脚三角丝印。以封装原点为基准，安装面出线向下，1/2 中心为 (∓0.60, +1.8875)，3/4 为 (±1.75, −1.8875) mm。信号盘 0.60 × 0.85，固定片 0.70 × 0.80，横向边距 0.80，纵向 3.775 + (0.80 − 0.85) / 2 = 3.750 mm。1 为 CELL_P，2 为 GND，3、4 无网。宽度取推荐下限，仍须核钢网、制造公差与实物线序。

**验证**　嘉立创 EDA 专业版 4.1.105 空窗口导入超时，关闭自建会话后从隔离副本用 `py -3 eda.py candidate seed` 导入新工程，再运行同脚本的 `candidate audit`、`candidate reopen` 和 `py -3 -X utf8 -B check.py`。导入、同步保存、重开三次均为九页原理图 DRC 空，134 位号、408 脚、36 NC、80 网、器件位置与方向、板框及禁布区核对通过。PCB 仍仅报 372 个待连接端点。P02、PCB1、交付归档和重导出均核四盘及丝印。交付 `.epro` SHA-256 `f8589c0a892344295c0621f43ddad5083430b973b40a0900ed6d1aeb4880c886`。用 `py -3 -X utf8 -B package.py` 打包，23 项哈希通过。未编译固件，未操作实物。

**布局路线比较，非放行依据**　用结构环境 `python -B screen.py` 将 P01-JST（`1c41ebb810c6`）封装原点与 R05 分区 DXF（`7edefb2e1cdf`）同向叠加，见同目录 `V1-review.html`、`P01-R05-origin-screen.csv`。排除 H01 的 8 个定位或建议位和 19 个测试点。正面 84 件有 52 个原点在建议区外。原分区用整条屏尾包围框，按 R05 名义折形仅在 2.4 mm 档分开平段与穿板弯折，平段净高 3.54 mm，保留 0.30 mm 余量，区外剩 D5、R49。未回写 DXF。背面 23 件中 21 个原点在建议区外，其中 19 个位于电池预留矩形内。原点筛查不能判定整件干涉或放行。两条路线均须复核最坏高度、绝缘、排线形变、探针及开盖路径。

<a id="h01"></a>
## H01 嘉立创布局起点（2026-12-14，HOLD）

**历史包，已由 H01-J1 接替。** `artifacts/v1-h01/WristFlow-V1-H01-Guide-HOLD.zip`，SHA-256 `09d9d17eb520667847f5831122d809f72813290739aa7a670ea919817cb0c9a8`。解压后打开 `H01.html`，先看六条要求，再展开结构示意和审查细节。图按 DXF 与封装原点绘制，分区限高待 R05。基于 `266905b` 在本机交付目录运行 `py -3 quick.py`，校验 22 项哈希，原包 20 个工程及参考文件逐字节不变。Edge 验证六处展开和 390、1200 px 宽度。仅更新说明，未编译或操作设备。

基线 `853a1fa`。本机 `artifacts/v1-h01/WristFlow-V1-H01-HOLD.zip`，SHA-256 `e35bace5ccb4b276534010a8809f686d41d3c46a5d972553fb223c81a1983ed6`。见[打开方法、移动权限与审图清单](H01.md)。H01 从 A17 独立副本转板，原 A17 工程的 PCB1 仍为空。P01-JST 仅作定位依据。保留原理图电路和库，SW1、J1、D9、D11 的 KiCad 试改几何未迁入。

- 嘉立创 EDA 专业版 4.1.105，`lceda-pro open --path <副本.eprj3> --headless`，由 `pcb_Document.importChanges` 创建关联器件。用闭合多段线写入轮廓，原生 DXF 回读发现矩形纵坐标偏差，修正电池与天线区。原生间距检查发现 J3.4 靠近 SP2，将 SP1/2 同移 −0.40 mm，未放宽规则。
- 首次导出回导时 U1 指向同名无封装器件。归档中恢复 A17 的器件引用和模型属性，对齐导入后的 Channel ID 和 SP1 空属性 isSwitchClose，未改电路。一次会话读取超时，关闭自建会话后重开复核。最终 `.epro` SHA-256 `3b182fdd30ea6bca3b609aaca3da65dadbf0e909db936f71a4a489ee10029932`。
- 本机目录运行 `py -3 verify.py native/audit native/after accept/audit accept/after`。原生文件夹副本、归档独立导入均在同步前后通过。九页原理图 DRC 为空，134 个关联 ID、408 脚、36 NC、80 网与 A17 一致。六闭环 54 段和两固定件锁定，U2、CN1、J1–3 焊盘中心相对 P01 最大差 0.0017 mm。PCB 仅报 372 个待连接端点。六铜层已启用，物理叠层仍须改为目标 0.80 mm。
- `py -3 outline.py` 从回读轮廓生成毫米 DXF，重开检查六闭环和两参考框。`py -3 deliver.py` 校验 ZIP 和逐文件内容。未编译、未投板、未操作设备。

<a id="a17-jst"></a>
## A17 马达与磁吸板座（2026-12-14，HOLD）

基线 `f2c84b3`。主工作树本机 `artifacts/v1-a17-jst/`，完整解压 `WristFlow-V1-A17-P01-JST-HOLD.zip`。嘉立创 EDA 专业版 4.1.105 打开 `WristFlow-V1/WristFlow-V1.eprj3` 看原理图，KiCad 10.0.8 打开根目录 `P01-JST-HOLD.kicad_pcb` 看保存板，保留同名规则和工程文件。嘉立创项目内 PCB1 为空。A16 和原 P01 未覆盖。

| 图页及板背位号 | JST 板座与立创料号 | 1 脚 | 2 脚 | 3 / 4 脚 |
|---|---|---|---|---|
| P08 马达 J2，向 −X 退出 | SM02B-SURS-TF(LF)(SN)，C566239 | MT1 → VIB_P | MT2 → VIB_N，开关节点 | 原 MT2 / MT1 固定片，无网 |
| P09 磁吸 J3，向 +Y 退出 | SM02B-SRSS-TB(LF)(SN)，C160402 | TP20 → MAG_IN | TP21 → GND | 原 TP21 / TP20 固定片，无网 |

- 按 [A15 安装面](REVIEW-A15.md#pads)从表盘正视。J2 在线库信号盘长 1.30 mm，距固定片中心约 1.80 mm。直接更新库源未生效，改用嘉立创工程内封装编辑器，保留固定片，信号盘改为 0.50 × 1.00 mm，中心差 1.95 mm。重开后确认已写入 P08，**不要直接用在线库覆盖**。J3 保留库尺寸 0.60 × 1.55 mm，中心差 3.875 mm。两个板座共八个盘按板背方向变换后逐一核中心和尺寸，图板最大差小于 0.0001 mm。
- 原理图修改导线时发现网名被清空，重建具名导线，将 J2.3 的 NC 标记与 VIB_N 分开。用 `python session17.py reopen` 重开，再用 `python ../v1-sch/run.py export17` 和 `read17` 读九页、工程封装、网表、PDF 和 DRC。检查 P08、P09 打印图，前七页文字仅版本号变化。原理图 DRC 为空。
- 以 KiCad 自带 Python 执行 `python -B build.py`，将两对占位各合为一个背面封装，补装配层一脚标记，写入板装件厂家、型号与料号，排除 TP1–19 和 SP1/2 的 BOM。运行 `kicad-cli pcb drc --refill-zones --save-board --severity-all --all-track-errors --exit-code-violations --format json -o p01-drc.json P01-JST-HOLD.kicad_pcb`，0 违规、0 未连、无忽略。
- `python -B match17.py` 从保存板与新导出网表独立比对。134 位号及封装名、408 脚（含 36 NC）、80 个网络的端点一致。按上表还原旧编号后，408 盘的位置、尺寸、层、角度与网络不变，918 个走线和过孔对象不变。详见 `A17-P01.csv` 和 `match17.log`。全板封装名匹配不代表逐盘几何全部核定，J1 仍有 [A15 试改](REVIEW-A15.md#pads)。
- `WristFlow-V1-A17-BOM.csv` 据重开网表生成，与板端逐项核料号和装配标志。保留原 49 行，新增板座各一件，共 51 行。日用版 113 件，测流版 107 件（不装 R19–23、R33）。不含线束、外部磁吸件与价格，旧版报价仅留历史。板背 J3.4 距 SP2 铜盘约 0.20 mm，实物线序、互配、拔出与焊线空间待验。

包内 `SHA256SUMS.txt` 记录逐文件哈希，压缩包 SHA-256 为 `69e6a192dc0b208765e130c0b024f8236763a82777aaf6bb2b4401e664505c4a`。未编译、未操作设备。

<a id="a16-u2"></a>
## A16 主控换脚与图板核对（2026-12-14）

**工程入口**　主工作树本机 `artifacts/v1-a16-native/WristFlow-V1/WristFlow-V1.eprj3`，嘉立创 EDA 专业版 4.1.105 打开。原路径仍为 A13，逐文件哈希未变。工程包 `WristFlow-V1-A16-HOLD.zip` 含原生工程、打印图、网表及比对结果。比对对象是独立的 [KiCad P01 保存板](#p01-local)，未向嘉立创工程导入 PCB。

基于 `4efc35e`，P03 将 PA41 从触摸中断改接 IMU，另外三脚释放、三脚启用。P01 板不动。原生图中同步了总览、触摸、运动检测和九页图签。

| U2 脚 | GPIO | A13 | P01 / A16 实际网络 | 图上动作与板端核对 |
|---|---|---|---|---|
| 7 | PA41 | TP_INT | IMU_INT1 | 改网络，直连 U7.4，普通睡眠唤醒 WK17 |
| 11 | PA37 | TP_SCL | NC | 去线，补不连接标记 |
| 15 | PA33 | TP_SDA | NC | 去线，补不连接标记 |
| 18 | PA24 | NC | TP_SDA | 去 NC，接 CN1.20、R11.2、D1.1 |
| 19 | PA25 | NC | TP_SCL | 去 NC，接 CN1.21、R12.2、D2.1 |
| 21 | PA27 | NC | TP_INT | 去 NC，接 CN1.22、R13.2、D3.1。可映射 WK3 |
| 25 | PA31 | IMU_INT1 | NC | 去线，补不连接标记，释放原 WK7 |

**图纸范围。** P03 改上述七脚及 PA31 旁注。P01 总览同步四行脚号和 GPIO；P04 更新 CN1.20–22 对照；P07 更新 U2.25、PA31 以及中断和掉电检查说明。保留 U2.38 PA09 → CN1.23 复位、U2.9/8 PA39/40 → U7.14/13 的 I²C3、PA18/19 串口及六组测流。注意 U2.18/19 对应 PA24/25。两处[板座占位](REVIEW-A15.md#pads)仍要独立核封装、位号和线序，不能用网络相同代替。

### 原生工程重开与验收

- 在上述本机目录以 `lceda-pro open --path <副本.eprj3> --headless` 打开，调用编辑器 API。改前导出与 A13 仅工程 ID 不同。普通元件的移动接口拒绝网络端口，改用 `createNetPort` 按原方向重建。为排开底边四路端口，同时调整 VBAT、LCD_3V3_EN 的图上折线，网络不变。
- 保存后 `python session16.py reopen` 关闭自建会话并重开，运行 `python ../v1-sch/run.py export16`、`python export16.py export16 WristFlow-V1-A16` 和 `python ../v1-sch/run.py read16`。原理图严格 DRC 0 错误、0 警告。与 A13 相比只有表中七脚改网，忽略枚举顺序字段 Channel ID 后，元件属性、封装、Unique ID 和其余引脚不变。
- KiCad 10.0.8 自带 Python 运行 `python -B match16.py`。从实际导出的 `.nets` 和板文件分别读出端点，136 位号、404 脚（含 32 个显式 NC）、80 网逐一匹配。再按网络反查端点集合，差异为零。408 个板端焊盘中仅 MT1、MT2、TP20、TP21 各多一个无网 MP。详见 `A16-P01.csv`。P01 按下述不保存方式重填，`p01-drc.json` 0 违规、0 未连、无忽略。两个板座仍各用两个位号占位，不能据此出生产 BOM。
- PyMuPDF 2.1 运行 `python review16.py`。首次误限 P04 的 PA09 仅出现一次，核对 A13 与 A16 均为两处，修正检查后通过。模组 68 脚、总览 29 行和六组测流通过，复看 P01、P03、P04、P07。SHA-256 前缀为网表 `fccaf57bf1b5`、打印图 `1d0171ad94eb`、板 `e113dea50820`。未改固件、未编译、未投板或操作设备。

### 固件必须分板处理

仓库只有[黄山派板型](../../boards/sf32lb52-lchspi-ulp/wristflow_board.h)。以下 V1 映射为移植要求，尚无独立 V1 配置或镜像。锁版 SDK 的路径均相对 `vendor/SiFli-SDK/`。

- **启动和恢复。** `customer/boards/sf32lb52-lchspi-ulp_base/bsp_pinmux.c:175–211,229` 在初始化中将 PA24/25 设为 SPI1、PA27 设为上拉卡检测。Product 与 OTA 接收器的现有 ELF 均有 `BSP_PIN_Init → BSP_PIN_LCD → BSP_PIN_Touch`，重新设置 PA41/33/37。[Product 开屏](../../boards/sf32lb52-lchspi-ulp/wristflow_lcd.c#L15)和接收器的 `BSP_LCD_PowerUp` 也调用 LCD 配脚。接收器未启用 TOUCHD 仍受影响。V1 必须同时替换初始和恢复配置，不能只关 TF 驱动或改 IRQ 宏。
- **触摸。** `drivers/cmsis/sf32lb52x/bf0_pin_const.c:992–995` 与 `drivers/hal/bf0_hal_pinmux.c:634–674` 支持将 I²C1 SDA/SCL 分别映射至 PA24/25。复核 PA25 的 XTAL32K_EXT、PA24/25/27 的 PBR 复用和复位输出窗口。FT6146 下降沿经 `drv_touch.c:335–350` 取 TOUCH_IRQ_PIN，Product 实际为 41，V1 应为 27。`drv_gpio.c:548–559` 会为下降沿加上拉。R11–13 已从 LCD_3V3 上拉，关屏须释放相关拉阻并查残压。仅在启用触摸 AON 唤醒时核 PBR3 输入使能。
- **IMU。** [触摸关电包装](../../apps/product/src/product_hibernate.c#L24)仍调用 `bsp_lcd_tp.c:95–98` 下拉 PA41。V1 的触摸流程不得改写 IMU 中断脚。[抬腕 IRQ](../../apps/product/src/product_wrist_irq.c#L57)和 [Hibernate](../../apps/product/src/product_hibernate.c#L116) 同步迁移 NUMBER、PIN、PAD、GPIO 和寄存器，更新[诊断](../../apps/product/src/product_imu_diag.c#L433)。`bf0_hal_hpaon.c:136–137,324–334` 对 PA24–44 按 GPIO 号减 24，WK17 在 52x 的 WK0–20 范围内。保留查询、占用检查与退出清理，核上升沿下拉及高态电流。Hibernate 仍只用侧键和插入检测。R31/32 接 R30 后的 VDD_IMU，不能随触摸关电。

### 前置试算与旧镜像证据（历史，图板结果以上述重开验收为准）

基线 `5f68ec7`。主工作树本机 `artifacts/v1-a16-u2/`，KiCad 10.0.8 自带 Python 执行 `python -B audit.py`，比较 [A13](#review-a13) 网表与 P01 保存板。136 位号、404 个逻辑脚中 397 个原样一致，按表试算后 404 个全部匹配，80 网、32 个空脚。另四个无网固定片为 MT1/MT2/TP20/TP21 的 MP。首次误把 R31/32 上游写成 VIO_CHG，按两份文件确认 U5.5 → R30.2、R30.1 → VDD_IMU 后修正检查。输出 `audit.log`、`A16-U2-proposal.csv` 和 `A16-all-proposal.csv`，均为对照结果。P01 重跑[不保存的重填检查](#p01-local)，`drc.json` 为 0 违规、0 未连、无忽略。

在 `artifacts/v1-sch/` 用 Python 3.12、PyMuPDF 2.2 复跑 `review13.py`，DS5203 V0.3 表 3-1 的 68 个脚和 A13 总览 29 行均通过。按 [SDK 锁](../../sdk.lock.json)核对提交及两项子模块。对现有黄山派 `rtconfig.h`、`arm-none-eabi-nm` 和 `arm-none-eabi-objdump -d --disassemble=<函数>` 交叉核对，见 `product-elf.log`、`ota_loader-elf.log`。Product / 接收器 ELF 的 SHA-256 前缀为 `a28230ae7911` / `3f870a5b6711`。Product 引导镜像 `f065d686f552` 中直接调用 HAL_PIN_Set 的存储初始化未见七脚，未覆盖 ROM 或直接寄存器写入。未改正式图、板或固件，未编译、未上板。后续须从原生工程重开导出实核，不能把试算当作 A16 验收。

<a id="p01-local"></a>
## P01 电池周边首次试排（2026-12-14，HOLD）

从 584 的 [A15 焊盘副本](REVIEW-A15.md#pads)继续，保留 TP6 试移、测流和串口端点。下表按表盘正视坐标，单位 mm。原件、板框、U7 背面一脚方向不变。

| 位号 | 新中心 X, Y | 检查结果 |
|---|---|---|
| F1 | −16.78, 12.18 | 移到 J1 外侧，距座体 0.43。J1.1 → F1 → BAT_PACK → R22 路径保留，D11 仍在保险丝后。CELL_P 走线由 5.30 增至 6.58，宽 0.55。BAT_PACK 含测点分支总长由 4.17 增至 9.31，最小宽 0.48。须复核压降与故障电流 |
| U7 | 16.90, −10.42 | 距螺钉头 0.62。按[原限高假设](REVIEW-A14.md#fit)，两侧各扩 0.10 后距电池包络仅 0.075，须实测定位、装配应力及板弯 |
| C18 | 17.87, −10.34 | 转正面，电源和回流各经一孔到背面 U7.5/6。复核封装下过孔工艺、屏侧绝缘和实际瞬态 |
| C19 | 17.485, −12.59 | 背面旋转 90°，靠近 U7.8。裸板改从 C19.1/2 取电源和地，R31.2/R32.2 取 SDA/SCL。四处 Ø0.40 直探圆柱避开相邻件，实测优先短引线 |

初排虽过 DRC，C18 与螺钉相交，U7 也侵入扩张电池区，已弃用。最终四件与装配模型无名义相交。SDA/SCL 总线长从约 4.0 增至 9.52/9.27，INT1 约 11.55。保留 [IMU 上电与休眠测项](REVIEW-A15.md#bringup)。

**首板沿用本版无外接 NTC 的选择，接口见 [A17](#a17-jst)。** [XSR 对照副本](BATTERY.md#ntc-fit)单独留档。12/14 用下述 DRC 命令去掉 `--save-board`，输出 `drc-no-ntc.json`，重填后仍为 0 违规、0 未连、无忽略。重跑 `verify.py` 通过（`verify-no-ntc.log`）。另用 pcbnew 回读，J1 仍接 CELL_P / GND，R29 仍上拉 U1.B1，CHG_NTC 仅 1.57 mm，未加试排温感座和 R50，TP18 保持在 (−14.84, −2.24)。

主工作树本机 `artifacts/v1-p01/`，输入 `c8ae9a82718d` → `P01-HOLD.kicad_pcb`（SHA-256 前缀 `e113dea50820`）。KiCad 10.0.8 运行 `python -B build.py`、`kicad-cli pcb drc --refill-zones --save-board --severity-all --all-track-errors --format json --exit-code-violations -o drc.json P01-HOLD.kicad_pcb` 和 `python -B verify.py`。规则未改，0 违规、0 未连、无忽略。回读 136 位号、408 盘、80 网，逐盘网络不变，仅四件 20 盘位置或面别变化。走线与过孔共 904 → 918 项，通孔 192 → 193，含 VIB_PWM 让位。未验正式图板一致性。

`python -B read.py P01-HOLD.kicad_pcb` 后用 CadQuery 2.6.1 执行 `python -uB fit.py`，回读联合 STEP `44087e92bf46` 的 236 项，结果见 `fit-final.log`。局部示意 `P01-local-HOLD.step`（`1c92b6f2ce73`）仅 12 件，未更新整机。未编译、未上电、未做实物验收。

<a id="review-a15"></a>
## A15 板座与线束离线审查（2026-12-14）

[三组配对件、线序、焊盘和插拔空间](REVIEW-A15.md)已对照 G02R2。[局部无源验配](REVIEW-A15.md#fit)保留板座位置、试移屏逻辑测流组，仅在副本上验证。工具和线束收纳待实测。正式图仍为 A13，禁止投板、上电和充电。另见[独立 3.0 V 选择依据](MAIN-POWER.md#logic-rail)。

<a id="review-a14"></a>
## A14 跨域与候选板审查（2026-12-14）

[逐方向电平、功耗、固件和装配复核](REVIEW-A14.md)以 A13 网表和 G02R2 的 KiCad 板文件为输入。A14 是审查编号，正式九页图仍为 A13。保留 3.0 V 上拉候选，待核启动、掉电和实测波形。G02R2 的四个信号变更未回写。保持禁充，禁止投板。

## A13 图纸读法

[结构 R04.1 接口交接](../../mechanical/v1/README.md#r041)中，A13 的 J1 为电池座，喇叭 SP1/2 直焊，马达 MT1/2 与磁吸 TP20/21 的平焊盘尚未换为两种不同的可拔插板座。型号与线序待验，不把模型占位当作已核库封装。

嘉立创 EDA 专业版工程 `WristFlow-V1`，由客户端打开同名 `.eprj3`。工程及第三方库留本机，勿手改或移动工程目录。A01 的说明占比高，A02 按用户提供的旧表图纸改用细框分区、右下角标题、蓝色位号和红色网络名，沿用首版电路范围。

- **P01 系统架构总览**以模组为中心，29 条候选连接按模组脚号、GPIO、网络名和外设端点对齐。全页为可编辑示意图，不进入网表。运动检测见 P07，马达及扬声器见 P08。屏座折向已变，PA 编号不能当作连接器脚号，[原座及参考针表](SCREEN.md)须按实物复核。
- **P02 电源管理**包含 U1 和 [J1、F1、D11、R29 电池侧电路](BATTERY.md#esd-a12)。上方为框图，实际磁吸输入见 P09，M1 电池供电下游、M2 模组与逻辑电源见 P06，M3 屏域见 P05，M4 功放见 P08。M1 不含 D11 漏电。由模组输出供电的负载也会计入 M2。

- **P03 主控模组与调试**采用 [LC-OPEN-SF32LB52-MOD-N16R8](https://item.szlcsc.com/45024582.html)。U2.1 与 U2.2 共用一个位号。27 脚接 VSYS_MOD 和 C5 4.7 µF、C6 1 µF 去耦，61 脚接 VBAT 和 C7 100 nF。PA10/11 与 U1 的 SCL/SDA 已跨页连接。PA19/18 分别经 100 Ω 至 DBG_TX/RX，调试触点在 P05，夹具待验。PA12–17 留给模组内 Flash，PA22/23 留给晶体。PA01 与 PA30 暂不外接，移植时复查启动输出。

- **P04 显示与触摸**沿用黄山派屏座 CN1，接入 QSPI、复位、片选、帧同步、触摸和屏侧无源器件。图上标出屏尾与板端四角的参考对应。两路供电接至 P05，[朝向假设](SCREEN.md)待复核。
- **P05 显示电源与测流**接入 M3、M3A、M3B 与 TP1–10，落实屏域开关和调试端点。P02 的 M3 示意由本页电路补充，P03 的 DBG_TX/RX 接至 TP8/9。见[电源与测量依据](DISPLAY-POWER.md)和[夹具接线预览](fixture.html)。主板只留焊盘，夹具转 2.54 mm 排针，样板和日用板有不同装配要求。

- **P06 主控供电与开关机**接入 M1、M2 与 TP11–16。U5 输出 3.0 V 给充电总线上拉、U6、U7 和 U11。板载 SW1 经 Q1 控制 U1 的 INT，另经 U6 驱动 PA34。TP15/16 只作测点。P02 的 R3 保持 470 kΩ。两种关机均保留。见[侧键计算与装配](MAIN-POWER.md#key-a11)。

- **P07 运动检测**沿用 [LSM6DS3TR-C](https://item.szlcsc.com/1054343.html)的片上计步和绝对腕倾斜事件。U5 的 VIO_CHG 经 R30 到 VDD_IMU，计入 M2，独立于屏开关。正常与测流装配都贴 R30。船运切断 SYS 时不保留计数，关机前须先保存。

- **P08 马达与扬声器**接入 PA20 马达驱动和续流、PA42 负载开关、NS4150B 差分输入与桥接输出。新增 M4 和 TP17–19，见[驱动与验证条件](MOTOR-AUDIO.md)及[六组夹具](fixture.html)。两种装配使用相同 PCB。

- **P09 磁吸输入与插入检测**从 TP20 / TP21 板端经 U10 到 P02 的 VIN_PROT，U11 取保护后电压，经 R47 接 P03 的 PA44。详见[门限、保护边界与验配](MAGNETIC-INPUT.md)。不指定母座左右极性；TP20 / TP21 不加入六组测流夹具。

<a id="review-a13"></a>
## A13 主供电滤波与验证

2026-12-13，基于 `c7d5f6b` 和 A12 网表。嘉立创专业版 4.1.105 原生工程更新 P02 C2 至 10 µF、P03 C6 至 1 µF 及九页图签，C5 保持 4.7 µF。只对齐黄山派标称容量，见[料号、偏压估算及待验条件](MAIN-POWER.md#sys-a13)。未编译、未上电，保持禁充，禁止投板。

- 本机 `artifacts/v1-sch/`：修改前导出网表解析后与 A12 相同。新符号初次放置脚序反向，坐标检查拦截，旋转并确认逐脚重合后替换。`python -u verify13.py` 从磁盘重开导出；初审因 EDA 重排 `Channel ID` 停止，核对差异后仅排除该顺序字段，重跑 `python audit13.py 13`。136 个位号、404 脚、80 网、32 个 NC，连接、封装及 Unique ID 全部不变，仅 C2、C6 换料，严格 DRC 0 错误、0 警告。
- PyMuPDF 环境 `python review13.py` 核对 68 个模组脚、29 条总览分配及六组测流断点。比对九页打印文本，除图签外只有两处容值变化，复看两处局部图。`WristFlow-V1-A13-print.pdf` SHA-256 `3b72e234ef9ece73279c694e1caf9458d6ee3bbc53222d28dee40cd42b4ad5fd`，同前缀 `.nets` 为 `1c3faa51601dc328dca4bf4b11aa90c96a67142ab35f2d21558143977c3fdf0a`。
- 沿用 A12 计价范围及旧料快照，新增 [C962136](https://item.szlcsc.com/1043176.html) 为扩展料。12/12–13 物料小计：日用 111 件约 50.38 元，测流 105 件约 50.35 元，49 种按页面换算量各一份约 101.05 元。非整机或贴装报价。

<a id="review-a12"></a>
## A12 电池入口 ESD 预留与验证

2026-12-13，电气基线 A11 `8eab4e0`，结构交接 `3f56737`。本机专业版 4.1.105 在 P02 加入 [D11](BATTERY.md#esd-a12)，P06 标明 M1 的测量范围，更新九页图签。只补 A11 初审的 J1 专用器件缺项；板级钳位、漏电、保险丝配合和封装未验。**未编译固件、未操作设备、未做 ESD 或充电试验，保持禁充，禁止投板。**

- 主工作树本机 `artifacts/v1-sch/`：短接地线首次创建失败，改用折线接地标记，修正脚本重名后保存。`python -u verify12.py` 关闭自建会话，从磁盘重开并重新导出。`python audit12.py 12` 比对 A11 的 402 脚、原料号和封装不变，新增 D11.1 → BAT_PACK、D11.2 → GND；共 136 个位号、404 脚、80 网、32 个 NC，严格 DRC 0 错误、0 警告。
- 在 PyMuPDF 环境运行 `review12.py`，复核 P01 的 29 条分配、U2 的 68 脚、J1 至 M1 端点、六组断点和 P02/P06 注记，查看打印图。`uv run --with playwright python fixture12.py` 用 Edge 在 980 / 390 px 下切换六种测流、两种下载并返回 M1，核对[夹具](fixture.html)说明。R04 的旧三针占位不作为结论，改用结构环境 `python -B fit12.py` 复核 R04.1 的 J1、F1、D11 包络与拔出通道，结果留在 `fit12.json`。
- `WristFlow-V1-A12-print.pdf` SHA-256 `50c145cedc9292c5a4063637ffea123783785c2c23e65d768201fd8575748c62`，同前缀 `.nets` 为 `fe7457f01b237b341db211fff1615c67b429cafbd552aea346477be5def4faaa`；保留原始 PDF、打印图、BOM、端点 CSV 和 DRC JSON。12/12–13 快照，D11 约 0.2861 元。日用 111 件约 50.30 元，测流 105 件约 50.27 元，48 种按页面换算量各一份约 99.87 元。沿用 A11 排除范围，不含 R04.1 新增的马达、充电板座及配套线束。

<a id="review-a11"></a>
## A11 验证与全图电气初审（历史，J1 预留由 A12 更新）

2026-12-13，基于 `653acef`，专业版 4.1.105。本机工程 P06 加 SW1、R49，R27 同封装改 10 kΩ，P01 补 SW1 引用，九页图签更新。严格 DRC 0 错误、0 警告。**结论只到原理图评审，不冻结，不投板，保持禁充。** 未编译固件、未接设备、未做充电或按键实测。

| 检查范围 | 图上结论 | 仍须处理 |
|---|---|---|
| P01 / P03 总览与主控 | 对照 DS5203 V0.3 表 3-1，U2 的 68 个脚名与编号一致；P01 的 29 条分配与网表一致，含经过 R4/R5 的 100 Ω 串口。内置 Flash、晶体相关脚未外接 | 表 7-1 要求 3.3 V IO；VIO_CHG 实为 3.0 V。逐方向核电平、内部拉阻及掉电容限。表 3-1 中 PA44 默认类型为输出，不可假定复位即高阻；核与 U11 经 R47 同时驱动的窗口及 WK20 配置。 |
| P02 / P06 电池与供电 | [J1 → F1 → M1 → VBAT](BATTERY.md)，U1 SYS 分出 M2、M3、M4。U2.61 直采，M2 断电不等于整板断电 | **图纸缺项：J1 电池口未画专用 ESD 保护**。表 7-1 第 13 项要求电池、TP 等接口预留 ESD，F1 不能替代，P04 已有 D1–4。结合可触及性核调试与夹具端。另核电池线序、保护板、无温感禁充、SYS 高端仅 10 mV 余量和失电注入。 |
| P04 / P05 屏与触摸 | [CN1](SCREEN.md) 40 端点及 QSPI、触摸、主路与逻辑路连接与参考表一致；U3 → U4 级联，R16 只接屏主路 | 折向变化后按实物核四角。U3 不稳压，须确认 W-010 能否承受 SYS 高端；3.2 V 输入无法保证 3.3 V 稳压，核低压关屏点和[上电、关断次序](DISPLAY-POWER.md)。 |
| P06 侧键 | [SW1](MAIN-POWER.md#key-a11) 两组触点、R49、R27 及 Q1 / U6 两条路径通过。R04 试排有板边空间 | 库焊盘与松下参考图不一致，须核铜盘、键帽限位和预压。分别验船运退出、PA34 长按复位、U1 长按复位、释放与误唤醒。 |
| P07 运动检测 | U7 两路供电同接 VDD_IMU；I²C3 与 INT1 独立于屏电源，保留硬件计步和腕倾斜 | 复核 3.3 V 内部上拉与 3.0 V 域、总线上升时间、上电默认驱动、INT 唤醒、轴向；不能用黄山派结果代替首板。 |
| P08 马达与音频 | 复核 Q2 低边和 D6 续流方向、U8 使能、差分输入和桥接输出，SP1/2 都不是地 | R34 不能保证启动、堵转不超 150 mA；核 [U8 输出浪涌、U9 输入掉电瞬态及爆音](MOTOR-AUDIO.md)。 |
| P09 磁吸入口 | U10 输出接 U1.A1，保护后取样，经 U11 到 PA44。检测不是充电许可 | [R04 弹针与 TP20/21 平焊盘不匹配](../../mechanical/v1/README.md#r04-20261213)。另核 [D9 焊盘、极性、源侧短路、压降、重试发热、过压恢复](MAGNETIC-INPUT.md)，以及 J1 固定片焊盘差异。 |

**核验记录**　主工作树本机 `artifacts/v1-sch/`。初次严格检查报 `ONENETNAME` 和 `PIN2PAD`。重画 R49 所在的 KEY_RAW 分支以去掉重复网名。SW1 库符号带撇的脚号使用了 `&apos;`，而铜盘使用实际撇号。通过 `lceda-pro` 打开本工程的符号副本，修正两脚的名称和编号；未动系统库、焊盘或规则。换库、更新符号或转 PCB 后须复核 1/1′ → KEY_FEED，2/2′ → KEY_RAW。

- `python -u verify11.py` 关闭自建会话、重开磁盘工程，用 PyMuPDF 核九页图签，复核 P01 与 P06 打印图。`python audit11.py 11` 逐脚比对 A10 的 396 脚网络不变，原件仅 R27 换料；六个新脚符合预期。共 135 个位号、402 脚、80 网，32 个不连接标记，封装焊盘号逐个匹配。`review11.py` 用 PyMuPDF 对照模组手册、总览、主要器件端点、六组断点并枚举侧键公差。以上不是最终人工网表签核。
- `uv run --with playwright python fixture11.py` 在 Edge 980 / 390 px 下核 [A11 夹具](fixture.html)六种测流、两种下载、返回 M1 和 SW1 与 TP15/16 对应。R04 环境用 CadQuery 原模型核四个键帽位置及两套各四个焊盘投影；没有修改三维模型或 PCB。
- `WristFlow-V1-A11-print.pdf` SHA-256 `ae1ecabfa15e41cd99233dfd216db34db6f49fde93d1657435b141a665ff6a3b`，同前缀 `.nets` 为 `acf680781432c4f5460fefbceb82f389f4005fe6f2b19a7b42a975e7ac2619ae`。同处保留原始 PDF、PNG、BOM、端点 CSV 和 DRC JSON。
- 12/12–13 物料快照：日用 110 件约 50.01 元，测流 104 件约 49.98 元，47 种按页面换算量各一份约 98.44 元。已含 SW1，未含键帽、屏幕本体、电池、马达、喇叭、磁吸套装、线束与转接件、夹具、运费、制板装配。

## A10 验证和采购范围（历史）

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
| 4 INT1 | A13 为 U2.25 PA31，[P01 为 U2.7 PA41](#a16-u2) | 保留芯片内部 INT2 合并至 INT1 的路由。3.0 V 下 VOH 最低 2.8 V，按模组 3.3 V 时 VIH 2.31 V 估算余 0.49 V。检查中断静态电平、读源清除和 AON 唤醒。 |

[板级定义](../../boards/sf32lb52-lchspi-ulp/wristflow_board.h)与[现有 Product](../../apps/product/src/product_imu_diag.c)使用 A13 所列的 PA39/40/31，探测 0x6A 和 0x6B。黄山派已有[片上能力证据](../../docs/HARDWARE-CAPABILITIES.md)，首版不引入替代算法。现有初始化打开 PA39/40 内部上拉，移植时优先只用外部上拉，检查启动、Hibernate 和掉电时的默认上下拉。控制输入绝对上限为 VDDIO + 0.3 V，不能靠 3.3 V 上拉跨越失电状态。拆 R30 调试前先隔离总线及中断驱动，确认无反灌。板上需标出 1 脚与表带方向，避开马达和板弯区域。按安装坐标重验翻腕方向、关屏计数连续性、休眠与启动失败恢复。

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
