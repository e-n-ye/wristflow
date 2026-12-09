# 指南针

<a id="ui-5-20261209"></a>
## 2026-12-09 UI-5 外观（取代下节的圆环外观）

按 12/03 B 横向航向带和 12/08「优先沿用旧图」的选样改外观，显示输入、校准显示和 Product 无数据行为不变。新选样带页头，取代 10-24「无新增标题栏」一条。
- 新增返回页头和时间，设备时间无效时隐藏时间。
- 顶部航向带由运行时绘制：每 4 px 一度，每 5° 一个刻度，15° 处为长刻度；30° 的倍数标数字，45° 的倍数标 N/NE 等字母。中央红色指示固定不动。下方是 56 px 度数和灰色中文八方位。
- 无数据时刻度变暗、不标方位，显示「暂时无法读取方向」和原因（等待数据／测量失败／暂不可用）。
- 选样里的「请远离金属，或在设置中校准」和「校准」按钮不采用，因为校准入口仍未开放。
- 旧的双弧环、北向弧、指针图片和旋转的 N/E/S/W 已删除。

详见 [UI-DESIGN](UI-DESIGN.md#ui-5-compass-20261209)。

<a id="ui-20261024"></a>
## 2026-10-24 UI 小闭环

用户从前轮地磁接入前检查接续，要求直接制作指南针 UI；三张照片分别提供主页面、可选校准提示与应用图标参考。随后明确圆环底色应偏灰，覆盖初版蓝色环。按既定“硬件跑通→页面→功能”顺序，本轮只交付页面和显示绑定，测量、校准判定及服务生命周期另轮接入。[原始测量证据](MMC5603.md#compass-readiness-20261024)支持有界相对响应，不证明绝对北向或倾斜精度。

![真实LVGL主机渲染：样例航向与校准提示，非设备照片](evidence/2026-10-24/compass-ui.png)

### 外观与显示输入

- 390×450 黑底，无新增标题栏或按钮。灰色双弧环 `0x56595e`，保留红色北向弧段、N 与指针；中心为角度、下方中文八方位，顶部短标记固定。环与方位随已提供的航向旋转，整数 0–359° 有效，0° 是真实北向显示输入，非法值回未知。
- 校准显示复用 `compass_calibration.xml`：水平“8”字方向图、两行提示“请把手表按图示方向／移动进行校准”。`screen_compass_calibration.xml` 只用于官方编辑器直接检查同一组件；运行时在主屏内切换，不新建导航或自动结束流程。
- `compass_view.c/h` 接受 UI 线程上的独立显示副本：未知、有航向、校准中。它不读取传感器，不判定数据年龄／校准完成，不做磁场换算或倾斜补偿，不新增线程、定时器、Flash、PM 或传感器命令。
- Product 菜单列表／三列新增稳定 `compass` 身份，深蓝底红白针原创图标；页面可打开但没有数据提供者，显示 `--°`、`--` 和“等待数据”，隐藏北向／方位标记并使用暗灰环。`READY` 只表示页面可用，不代表方向有效。普通返回、KEY1、短睡与离页回收沿用 shell。
- 官方 XML 与独立 UI Demo 的 `305°／西北` 是视觉样例；Product 初始化显式使用未知状态，不包含演示测量提供者或伪造注入命令。校准显示目前可由测试输入切换，Product 不提供没有后端的校准按钮。

### 源与生成边界

XML 拥有布局、样式、具名控件与资源，`compass_view` 只绑定显示输入与动态角度；C 由官方 LVGL Pro GUI 导出。`Generate-Compass-Assets.py` 只生成独立指针／图标／校准手势 PNG，不生成 XML 或 C，不将整页截图作为实现。固定字体裁剪清单加入新中文；`compass_32` 单独注册八方位字形。菜单描述符可选引用官方图片资源，原有应用继续使用原图标字体。

### 验证与边界

活动结果与下一步只见 [STATUS 当前区](STATUS.md#current)。[精简证据](evidence/2026-10-24/compass-ui.json)绑定最终源码、命令、日志与失败：XML 格式、官方 Editor 2.0.1／预览 LVGL 9.4.0 校验导出及主屏／校准页 100% 预览通过。实际 LVGL 的字形、正交及359°／方位分界、非法360°／NULL、未知／校准切换和指针安全区通过；真实指针验证列表／三列点击、左边缘返回、KEY回主页及重开未知。相关 Debug 4/4（3.33秒）、保留断言 Release 4/4（1.32秒），独立只读定点复核无剩余确定阻断。

锁定 SDK 下 Product `20261024-225551-200`／BIN `c1fd4048…`（8,272,568B）与 UI Demo `20261024-225803-337`／`b68ca51e…`（8,005,360B）均官方 SCons 编译成功；563／504 份源码及29／22产物逐字节重哈希一致，官方新生成清单／实际来源和链接map符号已核。独立指针、图标与校准PNG解码像素合计210,304B；Product相对旧采样版BIN增242,560B，未新增后台活动。旧29／22产物先ZIP保全并核验，原始日志及截图在主目录忽略的 `artifacts/compass-ui-20261024/`。初次资源重名、主机类型／访问器错误及旧测试数量／仅字体假设均保留失败记录，最终验证对应修正后版本。

实机未操作，不沿用前轮旧 BIN 的硬件结果证明新页面显示、触摸、方向准确度或功耗。板上仍为 `2438dc7c…`，本轮没有新串口或下载授权。

<a id="live-data-20261024"></a>
## 2026-10-24 未校准数据接入

本节覆盖前轮“无提供者”的实现边界。用户明确要求接入并烧录，随后决定暂缓八字校准。本轮不开放校准按钮或自动结束校准；安装零点／轴向标定、软硬铁校准及倾斜补偿均待完成。原有8字图仍为未启用的显示组件。

器件原生能力、资料及既有测量证据见[地磁契约](MMC5603.md)。继续使用原生encoded自检／Auto_SR单次测量，未替换片上算法或改SDK。软件只把中心化XY投影为`atan2(X,Y)`的0–359°；符号依据前轮顺时针相对响应，零点及磁北未标定，绝不能将角度或中文北向解释为已验绝对方位。

`product_imu_diag`复用唯一传感器worker与同一个`mag`实例，前台约200ms触发间隔（另含转换及共享事务开销），无独立线程、timer、IRQ或Flash保存。`product_compass.h`只提交可见资格／复制同步缓存；main在LVGL输入前后协调，OFF及面板诊断前停用。指南针实际前台含DIM才采样，离页、充电、提醒、通知覆盖及长续航暂停；恢复可见后开始新代次并重新原生自检，不复用旧航向。数据满1000ms、饱和、零XY、自检／I/O失败均无效，页面回`--°`；新提示“未校准，请保持水平”经XML及官方生成物持有。

取消立即屏蔽旧代次缓存，worker完成本地停止确认。故障锁存在当前可见会话，反复UI同步不重启；离开重入可重试已经清理的故障。停止失败保留owned／IDLE责任，页面变更不重试清理，只接受已有显式`wf_mag stop`／日常恢复路径。只读`wf_compass status`输出请求／活动／有效／故障／清理、代次／session／序号／时间、原始XYZ／航向、自检与停止缓存，不做I2C或提供伪造注入。

软件与同BIN设备验证分别记录于[STATUS当前区](STATUS.md#current)。本轮原始记录在主目录忽略的`artifacts/compass-live-data-20261024/`；未取得新设备结果前，不沿用旧测量BIN证明本页面的真实数据、生命周期或功耗。

[软件证据](evidence/2026-10-24/compass-live-data.json)绑定最终源码／产物：Debug全量66/66，新增UI／worker最终2/2；Release相关8/8，最后仅停止日志改动的worker两配置各1/1。覆盖XY投影、代次／过期、准备中取消、自检／清理失败及显式恢复、光感／腕共存，以及实际LVGL新字形／提示边界、旧数据隐藏、提醒暂停、OFF／KEY恢复和返回。官方Editor2.0.1／LVGL9.4.0导出成功，新增`compass_notice`已在生成C，100%预览及实际渲染核查通过。Product`20261024-235713-265`／BIN`3b78180c…`（8,276,644B）、Demo`20261024-235138-151`／`98cded93…`（8,005,648B）编译退出0，566／506源码与29／22产物字节核验一致；未新增线程，worker6KiB／main16KiB不变，新栈峰值和电流未测。旧产物先ZIP保全。不存在的主机target、重复状态命令和未启用显示策略的测试夹具失败均保留并修正重跑。

<a id="hardware-20261025"></a>
## 2026-10-25 同BIN有界验收

软件PR #152合入`840a7d5`后，用户重新确认设备条件并授权继续；复用精确Product`3b78180c…`，无源码修改或重编。566源码（4仅Git换行）／29产物、SDK锁／端点／DryRun／retained钩子核对后，三镜像write＋verify成功，RTC从2000校回真实UTC并读回；计步总0／小时mask3fff／检查点130、腕和自动亮度已保存开启恢复。用户确认显示、触摸、KEY1和时间正常。原始资料和精确操作见[设备证据](evidence/2026-10-25/compass-live-hardware.json)。

本次复用既有Console／Journal，专用只读观察适配仅允许缓存status及show_date，不启动地磁、控制PM／charger、复位或校时；模拟5/5和取消路径先验。首个准备确认5分钟超时、尚未开端口；用户要求重开后，13:32:42–13:34:43新窗口中人工确认四项动作／末态，程序保存原始UART并正常关口。流程passed只代表交互完成，以下结论另经原始字节／同步缓存核验。

120条完整缓存中51有效，session1–5序号／时间推进，原生encoded自检PASS／有效未饱和XYZ／errors0。359→23→18及19→353等显示角变化支持相对响应；不证明转动准确90°或绝对磁北。完整stop1／2均stopped1／owned0／errors0，随后session2／3重开；离页按钮确认时已经重开session3，不能将其后快照写作停止。session3的end2是取消，owned0／stopped1／errors0及后续generation6／fault0／cleanup0不支持持续硬件故障判断。

明确display sleeping并进入原AOD后stop4／gen8确认停止，KEY1恢复产生session5及新valid1／selftest1；后续另一次息屏／腕唤醒单列，不算第二次受控KEY检查。末尾stop12输出与状态行交错，保留原始字节、不补行；后续完整cache与mag响应确认请求／活动／有效／故障／cleanup均0，session6 phase2／end2／owned0／stopped1／after10／errors0。自动亮度最终enabled1／active1／valid1／fault0／cleanup0、腕服务开启、计步检查点保留。PM allow1、own_idle1来自其余运行责任，不能声称整机零占用或物理DEEP。

本轮支持新BIN数据更新、相对转向、离页停止／重开和一次短息屏KEY恢复及末态正常。未验磁北／安装零点、软硬铁／八字校准、倾斜补偿、非零计步保留、电流、续航或物理深睡；保留既定待完成项，不为此自动扩展实验。

## 2026-10-25 校准前置调查（按用户决定后置）

在`1c64ff6`核到锁定SDK的`mmc36x0kj/MemsicAlgo.lib`原厂署名候选：输入为g／Gauss，提供自动校准、可靠度、偏置／场强保存及已校准磁场，另有依赖加速度的姿态接口。九项软铁矩阵是初始化输入，当前没有证据证明库会自动估计该矩阵；目录名、通用接口及Cortex-M33属性都不能直接证明适配本板MMC5603。继续保留片上Auto_SR和原生自检；[原厂手册](https://www.memsic.com/Public/Uploads/uploadfile/files/20220119/MMC5603NJDatasheetRev.B.pdf)将高级校准／倾斜补偿另列为软件算法，不能将芯片自检PASS等同用户校准。

独立链接探针使用现有Arm GCC14.2.1、M33硬浮点及短enum／wchar。原库直接链接缺`__hardfp_*`数学符号；本地实验适配后仅链接成功，探针text25,318B／data432B／bss1,308B。它不是Product体积增量、算法执行或设备证据，未改SDK／固件，未证明库适用范围、数值行为或单独许可。原始源／命令产物在本地主目录忽略的`artifacts/compass-calibration-preflight-20261025/`；合成输入仿真探针已准备但未执行。用户此时要求先验已完成的①②③，本调查在此停止；恢复时先核候选运行与真实acc／mag轴向及配对，不借此启动设备校准。活动项回STATUS。

<a id="algorithm-preflight-20261026"></a>
## 2026-10-26 厂商库离线数值预检

PR #164计步验收交付后，用户继续校准预检，并质疑厂商库是否必须八字。核到的`MemsicAlgo.h`及`compass_sample.c`只要求持续输入右／前／上坐标的加速度g和磁场Gauss、开启自动校准并读取可靠度／参数，没有规定八字轨迹、动作次数或八字完成指令。前轮“复用八字提示”不是已确定的算法要求；现有图片仍不启用，先依据采样质量与设备观察选择引导。

新增独立`scripts/memsic_preflight.py`及两个C探针，固定Unicorn2.1.4／pyelftools0.33，读取锁定SDK候选库并用原Arm GCC14.2.1编译独立M33 ELF。新工具不依赖历史artifacts代码，不纳入Product／SCons、不改SDK／库或访问设备。每个方向及独立校准场景均加载全新内存；`GetCalPara()==1`才接纳四项有限参数，恢复另建实例并关闭自动校准。数学桥六个非对称输入与主机参考差≤1.12e-16；这只验证该探针边界，相关d0／d1调用点反汇编另保留，不认证完整ABI。

最终`artifacts/compass-calibration-preflight-20261026/run-004/result.json`完成96组方向／姿态及五组各512样本校准，`execution_completed=true`、`calibration_gate_passed=true`、`heading_gate_passed=false`、`passed=false`，进程退出1。负结果是候选未过航向门槛，不改写为整体通过；此前initial-001、run-001／002及在线依赖获取失败日志均保留。缓存离线运行成功，链接器的nosys／wchar／enum警告保留，不据此认证完整ABI。独立探针text25,422B／data488B／bss1,448B，不是Product增量。

本轮只读审查发现仓库外输出目录在证据哈希阶段会丢失最终报告，已改为记录绝对路径；仓库内及仓库外两次完整执行的数值结果一致，最终报告均保留。方向、校准、恢复及矩阵场景共5,390条输入／输出事件可回查；另用非首位NaN注入确认有限值守卫拒绝异常，用不存在的编译器确认执行失败报告仍写入。精简证据绑定实际代码和上述检查；这些工具检查通过与候选航向失败分别记录。

| 合成场景 | 最终可靠度／可靠保存提示 | 结果与边界 |
|---|---|---|
| 静止 | 0／无 | 没有得到可靠校准参数 |
| 仅水平旋转 | 1／无 | 不能据此完成三维偏置校准 |
| 随机三维姿态 | 3／有 | 已知偏置各轴误差≤1.20e-8G，独立留出姿态在新实例恢复后最大磁场残差3.74e-8G |
| 三维姿态＋每轴σ0.001G合成噪声 | 3／有 | 最大偏置误差0.000354G，场强相对误差0.0184%，恢复磁场残差≤0.000354G |
| 连续变化的三维欧拉姿态 | 3／有 | 通过同一偏置／场强及新实例恢复门槛，未要求八字轨迹 |

项目预检门槛为各轴偏置误差≤0.01G、场强相对误差≤2%、恢复磁场残差≤0.01G，并非厂商精度规格。样本数不代表实际采样时长，合成姿态也没有真实线性加速度、板级干扰或配对时差，不能据此给用户承诺动作／成功率。

**航向负结果**：在水平合成样本中，内部`OctagonMapping`入口90／180／270°正确，`GetCalOri`最终却均输出0°；89／91等邻近样本另有约0.42°形变。反汇编显示扇区严格边界分支跳过计算并保留默认0，支持定位到末端映射路径。复合倾斜下相对“手表前轴水平投影”参考还有最大5.410065°的映射前差异，可能涉及姿态定义，尚未澄清，不能直接称倾斜算法失效或改参考迎合输出。当前不把该库的最终航向直接用于Product，也不从二进制提取内部函数作为产品接口。

**软铁与来源边界**：三组非对称矩阵输入的输出与`Mᵀ×原始磁场−偏置`一致至6e-8G，区别于先减偏置再乘矩阵；这仅是已测向量的顺序观察，不是官方通用公式或矩阵自学习证明。九项矩阵仍为外部输入，可靠保存接口仅输出偏置／场强四项。包目录／示例为MMC36X0KJ，头文件署名MEMSIC 2019／V3.1，不足以证明该二进制适配MMC5603；本次未取得明确的单独许可／适用声明，未复制分发候选二进制。

[精简证据](evidence/2026-10-26/compass-calibration-preflight.json)绑定最终代码、独立ELF、trace、失败和命令。未改或重编Product、未开串口、未下载／复位／校时；设备最近记录为b48／48步验收末态，本轮未重新核实。实机、Product体积增量／运行资源及厂商候选使用条件均未由本轮证明。后续先限定航向定义和项目适配方案，校准参数与真实acc／mag轴向／配对独立验证，活动及唯一下一步回STATUS。

<a id="heading-boundary-20261026"></a>
## 2026-10-26 航向定义与候选适用边界

用户继续上一离线小闭环。本轮从PR #165的`89b1a51`建立`codex/compass-heading-boundary`，只扩展既有预检；不改`core/compass`、Product、SDK或设备。新增`scripts/compass_geometry.py`是主机数学参考，不是已选定的产品算法或新的校准器。

### 前轴磁北定义与输入契约

参考输入均在同一右／前／上坐标系：`+Y`是手表前轴，静止加速度指向上，磁场已校准；输出是前轴水平投影相对磁北的顺时针角`[0,360)`。它不作磁偏角修正；表内北箭头相对前轴的角度与该航向符号相反。真实传感器的安装矩阵、符号和同步不能由此假设成立。

由归一加速度`u`及磁场`m`计算水平磁北`n=normalize(m−u·dot(m,u))`、磁东`e=n×u`，再取`atan2(e_y,n_y)`并归一角度。这是项目按上述定义推导的向量投影，交叉乘积构造姿态的依据可核[MathWorks ecompass算法说明](https://www.mathworks.com/help/nav/ref/ecompass.html)。[NXP AN4248 §2–4](https://www.nxp.com/docs/en/application-note/AN4248.pdf)强调轴向一致及静止重力假设；本轮没有复制其参考代码或采用NXP传感器软件库。

非有限值／错误长度／零向量、前轴近乎竖直或水平磁场退化均返回错误，不回填0°。归一后的水平比例`1e-6`仅为数值条件守卫；正比例缩放不改变几何结果，不能用这种不变性证明自由落体、运动、饱和、采样年龄／时差或校准质量合格。这些检查仍由未来设备边界承担。

### 数值结果与倾斜差异解释

最终`artifacts/compass-heading-boundary-20261026/run-002/`覆盖32个yaw（含整象限及其前后0.001°）、九组单／复合倾斜和三种磁倾向，共864组方向；原五组各512样本的校准及新实例恢复保留。独立ELF编译成功，text25,422B／data488B／bss1,448B，不是Product增量。

- 前轴投影读取候选`GetCalMag`的离线输出，864组最大角误差`0.000002433°`；三维clean／smooth保存参数恢复后的留出姿态最大误差`0.000003899°`，noise组最大`0.066565°`。项目数值门槛分别为clean≤0.001°／恢复≤1°，不是传感器精度规格。
- 原库最终航向仍不通过，`heading_gate_passed=false`、`passed=false`、退出1。新增`projected_heading_gate_passed=true`独立记录，不改变原候选失败结论；trace保留6,926条输入／输出事件。
- 独立诊断把`u`以Rodrigues最短旋转扶正后计算另一虚拟前轴航向；864组与原厂映射前输出最大差`0.000026003°`。原`pitch=30°／roll=−20°`时，参考轴差`−2atan(tan(p/2)tan(r/2))=5.410046684°`，解释了前轮约5.41°差异；扩展倾斜下相对真实前轴投影的差可达26.89897°。这是已测数据支持的几何解释，不认证闭源内部实现，也不再直接称其为倾斜算法错误。内部mapping观测仅作诊断；前轴参考不调用／提取内部函数。

九项主机测试通过，含独立四元数姿态oracle的200姿态×三种磁倾向、四向／跨零、倒置、正比例缩放、各位置NaN／Inf、零向量、退化边界及极小负角取模舍入。两次完整仿真的数值分项一致；最终运行绑定近零舍入防护后的代码，首次运行仍保留。[本轮精简证据](evidence/2026-10-26/compass-heading-boundary.json)绑定源、ELF、trace、日志和原始源码快照。

### 适用性与使用条件核验

| 已核来源 | 能支持的结论与仍缺证据 |
|---|---|
| [MEMSIC MMC5603NJ Rev.B第1–2页](https://www.memsic.com/Public/Uploads/uploadfile/files/20220119/MMC5603NJDatasheetRev.B.pdf) | 该型号有厂商提供的高级校准／倾斜补偿算法，规格中的典型航向精度附带厂商专有软件条件；未把算法绑定到本SDK二进制或提供该库使用条款 |
| [SiFli Sensor FAQ2](https://docs.sifli.com/projects/solution/7.FAQ/peripheral/sensor.html) | 列出qmc6310／mmc5603、地磁＋加速度计和原厂指南针算法，指向`mag/qmc63x0`；锁定SDK树没有该路径，不能据此认定当前库适配MMC5603 |
| [SiFli地磁移植指南](https://docs.sifli.com/projects/solution/2.application-notes/peripheral/sensor_mag.html) | 列出Solution的`mag_algo.c`及MMC56X3适配文件，以`qmclib`说明算法设备绑定；未给出对应二进制身份／版本／许可，本次未取得这些文件的可读官方源码，未用新版文档替换SDK锁 |
| 锁定SDK的`MMC56x3/SConscript`及`mmc36x0kj/SConscript` | 前者只编译驱动C，后者在`MAG_USING_MMC36X0KJ`下链接`MemsicAlgo`；现有头／示例没有MMC5603兼容清单，SDK根Apache文本未说明这份MEMSIC库的单独条件 |
| `MemsicAlgo.h:109–116` | `GetCalMag`公开声明校准磁场输出，但返回注释标`debug use`；本轮仅在离线实验中使用，产品接口支持及允许用途仍须澄清，不能单凭注释断言禁止使用 |

该轮有界搜索没有找到库SHA-256`548ae98a…`对应的MMC5603适用声明、产品接口支持及单独使用说明；不等同这些资料不存在。其来源／许可未知项由下节复核细分，不能把未找到单独条款升级为禁止使用或必须另获书面授权。原候选最终航向失败及技术支持未验证仍保留；真实acc／mag轴向、配对、质量守卫、保存／失效、引导动作与实机校准均未由本轮验证，八字图继续不启用。活动与唯一下一步回STATUS。

<a id="algorithm-source-20261026"></a>
## 2026-10-26 算法来源与公开交付入口复核

用户继续后，从PR #166的`340f348`建立`codex/compass-algorithm-source`。本轮仅核材料，用户表示没有印象持有Solution完整包；未因此认定本机绝无该包，也未遍历无关下载目录。未改算法／SDK锁、重跑数值预检、编译固件、操作设备或对外发消息。[精简证据](evidence/2026-10-26/compass-algorithm-source.json)保留版本、定点API、访问结果与材料范围。

**库的固定来源**：官方[文件历史API](https://api.github.com/repos/OpenSiFli/SiFli-SDK/commits?path=customer/peripherals/sensor/mmc36x0kj/MemsicAlgo.lib&sha=421126d9f476ed8e2a6f0b0ca28a9f241c182e65&per_page=10)只返回初始提交[`27e6b873`](https://github.com/OpenSiFli/SiFli-SDK/commit/27e6b8736dcdde729e54a5d90a696f203c58c1cc)，日期2025-01-07。该提交与锁定版的库blob均为`afc7856620b984f58215cd063331edffc0384e95`；根LICENSE的blob也相同，均为Apache-2.0正文。候选目录11项中没有另附LICENSE／NOTICE／README。本地SDK是浅克隆，因此文件沿革以官方定点API核验，不把本地浅历史当完整证据。

**许可与技术问题分开**：根Apache许可与官方持续分发是已取得的来源证据；没有发现该库明确的商用／产品禁用条款，`GetCalMag`的`debug use`也不是这样的条款。现有材料不支持要求用户先取得额外书面授权；同时不据此作所有第三方权利／再分发条件均已核清的法律结论。该注释留下的是产品接口用途／支持程度未知，型号技术支持及原航向失败则是独立问题。[MEMSIC官网声明](https://www.memsic.com/legal)要求官网软件遵循随产品协议，其范围不能直接套用为SiFli随SDK分发库的许可。

**公开交付入口**：官方Wiki[固定版本的横幅配置](https://github.com/OpenSiFli/SiFli-Wiki/blob/fddc9f1151cb2dd0d3a0e7a3c3f84888afebe4ab/source/zh_CN/conf.py#L47)宣称Solution全面开放，但唯一链接是[Solution介绍](https://docs.sifli.com/projects/solution/0.introduction/index.html)，没有源码包／Git仓库／校验值。不能用[旧论坛获取说明](https://bbs.sifli.com/t/topic/695)宣布当前必须申请：其历史`solution0912_old.zip`链接本次HEAD返回404；该帖另有bin体验链接，不能替代算法源／接口材料。官方文档的[版本页](https://docs.sifli.com/projects/solution/rel_note/index.html)列V2.5.0／2026-05-26及V2.6.0／TBD，这不是SDK v2.5.1或算法库的版本／哈希。

本次OpenSiFli公开仓库目录及目标文件名的GitHub代码搜索没有定位Solution交付物；不能据此断言仓库私有或源码不存在。仍缺可读取、可固定版本的软件包中`mag_algo.c`、`mmc56x3_mag_service.c`及其直接算法依赖；仅凭[地磁指南](https://docs.sifli.com/projects/solution/2.application-notes/peripheral/sensor_mag.html)中的QMC6310示例不能补齐MMC5603库身份。当前公开定点调查在此收束；新包、官方源入口或供应方回复到达后才扩大核验，不重复已完成的几何预检。

<a id="algorithm-inquiry-20261026"></a>
### 待确认问题包（未发送）

以下是10月26日未发送草稿；其中“尚未集成固件”的事实已由下节27日诊断实验覆盖。用户已明确暂不发布，若以后恢复询问应先更新复现范围。

可面向`OpenSiFli/SiFli-SDK`公开issue使用以下内容；只含公开型号／版本／代码入口，不附本机路径、原始二进制或设备记录。发布属于对外消息，需用户明确授权；此处仅准备可审阅稿。

**标题**：MMC5603 support and calibrated-field interface for bundled MemsicAlgo.lib (SDK v2.5.1)

**正文**：We use SF32LB52 with MMC5603NJ and the fixed SDK v2.5.1 commit `421126d9f476ed8e2a6f0b0ca28a9f241c182e65`. The bundled `customer/peripherals/sensor/mmc36x0kj/MemsicAlgo.lib` has SHA-256 `548ae98a703b0d6dafc09020a78deb271fbe9866bf1a2bd2918787f6a8fe5139`. We have not integrated this candidate into firmware.

1. Does this exact library support MMC5603NJ? If a different algorithm package is intended, could you provide its official source/package location, version/checksum and required units/axis convention? The Solution FAQ refers to `mag/qmc63x0`, which is absent from this SDK.
2. Is `GetCalMag` a supported application interface despite the header's `Return: debug use` comment? If not, what supported interface returns calibrated magnetic data for an explicitly defined watch-forward heading?
3. Our isolated Cortex-M33 execution under GCC 14.2.1 with an experimental math bridge restores synthetic hard-iron parameters, but final `GetCalOri` returns 0 degrees for horizontal 90/180/270-degree inputs. This is not a hardware result or full ABI certification. Is there a known mapping issue, a required adaptation, or a newer supported library? Reproduction source and boundaries are in [WristFlow PR #166](https://github.com/e-n-ye/wristflow/pull/166).
4. Is this bundled binary covered by the SDK's Apache-2.0 distribution, and are any additional notices or package-specific terms supplied with it? We found no explicit product-use prohibition and do not interpret the debug comment as one.

收到答复／交付物后只核这几个问题并绑定版本；是否接入或安排新的设备窗口另按STATUS与实际授权推进，不借询问稿启动设备。

<a id="device-probe-20261027"></a>
## 2026-10-27 限时板端候选诊断（有界完成）

用户明确暂不发issue，先上板看效果，并确认同板屏、原电池＋电脑USB、松线固定且人在旁。从`bafa7d0`建立`codex/compass-device-probe`；这是新设备实验授权，覆盖此前仅等待材料／保持固件的下一步。原离线失败及支持未知均保留。

`wf_cprobe inputs <1..120>`只采原始配对；`start <秒> <acc轴> <mag轴>`才显式运行锁定库，轴参数为三项带符号索引（如`1,2,3`），只接受行列式+1的安装旋转，输出固定`verified=0`，不把未测安装方向冒充事实。`freeze`仅可使用本窗已返回的可靠RAM参数，重初始化并关闭自动校准，不续期；`stop/status`分别取消／只读缓存。默认关闭，不保存Flash，不接八字图成功态，日常页面继续原未校准XY航向；PC记录候选输出供比较。

复用唯一IMU worker及现有前台MMC5603实例／原生自检和Auto_SR，要求有效指南针页面及代次。新鲜腕XYZ含成功传输位、XLDA、采集时长／年龄各≤50ms时复用，否则只读bank／XL／CTRL3／status／XYZ，不读腕SOURCE或改计步配置。加速度±2g按0.061mg/LSB，磁场按16384counts/G转换；bank0／XL20h／CTRL3=44h及全部传输有效，ACC采集≤50ms、相对MAG完成时差±50ms、年龄≤50ms方可feed。该软件时间配对不代表硬件同时采样。算法窗另拒绝0.7–1.3g以外输入；这不证明运动中重力估计可靠。

到期、取消、离页／息屏、代次变化、I/O／配置／库异常或饱和结束新增诊断；每次新增I2C前及feed前复核，期限纳入worker等待。结束仅停止新增加速度读取／库feed，原页面地磁按既有生命周期处理。原生计步／腕与自动亮度保持原所有权。库返回值、有限性、角度和可靠参数分别守卫；输出包含原值、单调时间／来源、质量、校正磁场、原厂航向、前轴投影及参数。`GetCalMag`和六个`__hardfp_*`桥仍为实验边界，产品接口支持／完整ABI适用性待证。

主机替身测试仅验证生命周期／转换／错误及共存，不认证真实库效果。Debug／保留断言Release相关各11/11通过；另补独立姿态矩阵的324组倾斜／磁倾投影，两配置各1/1通过。`compass_probe_lab.py`复用Console／Journal／RecordedSession及端点绑定，提供smoke／axes／calibrate三种有限窗，连续完整报告、成功传输／配置／XLDA／时差和算法有效输出分开判定；只停止本次已识别窗口，异步回执后仅有界查询缓存，不重发控制。八项适配测试（含延迟缓存）和浏览器模拟通过；模拟不证明真实库效果。

Product官方构建`20261027-135143-401`成功，BIN`810c96ebaa7fb44577d5d36a7a8cb3febf936f29a6db5df189536c54d13966e8`／8,355,944B；最后Flash LMA `0x12818068`，8MiB应用区余32,664B。前两次链接因Windows路径及`.lib`查找失败，最终以GCC精确文件名`-l:MemsicAlgo.lib`接入，不改SDK。源码／产物哈希、retained钩子和三镜像DryRun通过；旧版完整ZIP已复核保护。

本轮标准Flash记录`artifacts/flash/product/20261027-140019-322/result.json`已write＋verify成功。前态RTC当前、今天总0／native48／检查点182 verified／clean；首次只读回执超时，用户唤醒常亮后重读成功。新版启动RTC2000，校真实UTC并读回，今天总0／native0／检查点183 clean及腕已保存开启恢复；无额外RTS或普通reboot。首个静止实机短窗9帧／drop0，含7份完整有效观察帧；库返回输出、没有可靠参数，显式stop及关口确认。该结果只支持本次运行与配对，不认证完整ABI／型号支持或磁北精度。

**轴向与保留失败**：首个六面窗因用户开始理解边缘有误而取消，已停／关口并排除；按12／3／6／9点定义、每面10秒重测，210帧／drop0。各面末10帧中位数支持加速度RFU=`(-rawY,-rawX,-rawZ)`；正反磁场半差给出`(+rawY,+rawX,-rawZ)`候选，三轴竖直分量约−0.391／−0.407／−0.394G。后者依赖近似同场／恒定偏置及摆放条件，仍标假设，不认证安装映射或磁北。首次校准旋转在27帧后离页而取消，用户确认可能误触；UART仍能读回、errors0，探针／地磁停止并关口，不记作USB掉线或算法故障。

**最终实机效果**：避开触摸屏后，使用上述映射的100秒上限窗口完整采集226帧／drop0，库参数更新一次：RFU偏置`(0.264158,-0.014829,-0.019901)G`、半径`0.491385G`。平放后显式freeze成功；后续compare的86帧（seq139–224）全部active／frozen／output valid、质量等级3，参数不变。相同帧的原始模长0.412365–0.739193G（总体标准差0.093659G），校正后0.499856–0.541062G（0.010554G），支持本次偏置校正及方向变化时模长波动收窄；质量等级不是角度误差保证，不能推导真实指北／倾斜精度。stop后valid0是按设计失效输出，RAM参数保留供诊断，未写Flash或更新日常UI。

用户完成末态确认；最终探针stop／串口关闭均确认。另一次只读末态缓存记录腕／自动亮度健康、合法前台指南针活动，6KiB worker栈水印21%、堆最大105,364B；计步10／保存8／代次184 dirty1，转动期间计数不是走步精度试验，尚无新增保存完成证明。后续只读回执超时也已释放资源，原因不由此判定；不强制停用合法日常服务。原始运行、失败、轴假设、派生计算和源码／产物备份绑定在[精简证据](evidence/2026-10-27/compass-device-probe.json)，本机详细文件位于主目录忽略的`artifacts/compass-device-probe-20261027/`。下一实验回STATUS，不自动继续动作。

**接续交付复审**：库feed返回后再核截止及前台资格，防止执行期间离页／到期的帧继续作为有效输出报告；新增调用内取消／截止、冻结后实际偏置应用断言，Debug／保留断言Release受影响各2/2通过。适配9/9补证停止回执丢失时控制只发一次：异常后确认同一窗inactive只表示清理完成，保留timeout／error及原end，不变成实验通过。`--source-archive`复用公共检查器，只接受已由原ZIP证明的换行差异。最终Product`d0a461cb…`编译和589源码／29产物核验通过，较上板版仅增加库返回后的复核；该版未下载，原上板版源码／产物618项已从备份逐哈希核对。软件与设备版本分别见证据的`delivery_validation`及`hardware_validation`，不把前述设备结果迁移到最终版。

## 2026-11-01 日常校准失败反馈及记录器保留位

在普通`0fc781bf…`超过24小时的记录回读中，用户报告曾打开指南针、校准失败，期间未断电／重启。只读status为requested0／active0／valid0／fault0／cleanup0／generation14／session7／seq0，selftest0、stopped1、errors0；本轮没有启动指南针、自检、校准或厂商探针。该反馈不推翻10月27日特定探针窗效果，也不把探针效果冒充当前日常页面已支持校准。

长期摘要故障累计0→1、known29→31、mask0→2、恢复0。`runtime_input.c`只在fault／cleanup_pending或valid且selftest_passed时提供指南针known；停用无效态是未知，模型不能用它清除历史故障。故目前是“曾观察故障、没有后续有效健康证明”，不能仅凭缓存fault0判恢复，也不凭mask2判当前硬件损坏。故障具体时刻／来源已不在8事件尾环，是否对应此次校准失败只能保留相关性，根因未定位。[24小时证据](evidence/2026-11-01/runtime-24h.json)；活动项及下一授权只回STATUS。

<a id="operator-feedback-20261202"></a>
## 2026-12-02 操作者反馈：日常页面无有效数据

整理 README 时，操作者反馈：自上述校准相关实验（10-27 板端候选诊断、11-01 日常校准失败）之后，日常指南针页面一直取不到数据；在此之前，未校准航向也不太准。这是操作者的口头观察，本轮没有读取设备、串口或日志，原因未查，不能据此推断硬件损坏或某次实验所致。10-25 有界验收只支持相对转向响应，从未验证磁北精度。校准、安装零点和倾斜补偿仍待完成。
