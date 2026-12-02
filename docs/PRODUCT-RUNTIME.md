# 产品固件框架

2026-12-02 日常关机候选复用 OTA 保存屏障，再完成停充与板级停机，唤醒走正常启动。[Hibernate 关机、交互与验收](PM-EVENT-WAKE.md#hibernate-20261202)

2026-10-20用户要求正式接入[原生翻腕亮屏](HARDWARE-CAPABILITIES.md#native-wrist-wake)：原IMU worker持有持续AWT及PA31 IRQ/AON，ISR只通知、worker验证配置并清源后投递独立`WF_EVENT_WRIST=128`，UI专用入口只提亮。设置[v8／24B默认关闭开关](PRODUCT-SETTINGS.md#native-wrist-wake-20261020)沿用保存队列，KEY同批优先，提醒／通知／充电及草稿保持；持续等待不持IDLE、不强制100ms轮询，失败清理保留责任。源码／主机54/54、Release相关7/7及Product／Demo编译通过，精确Product`751de5f5…`；本软件轮未下载，IRQ／AON及真机亮屏仍待同版验收。下文无IRQ／UI的描述分别属于旧诊断版本。

随后10月21日同BIN已[下载并有界验收](evidence/2026-10-21/native-wrist-wake-hardware.json)：默认关闭、开启／关闭保存、自然息屏后真实动作的IRQ→清源→专用亮屏及关闭后不亮通过，用户确认留原页；一次普通reboot保持RTC并自动恢复已保存开启，用户最终确认UI／触摸／KEY1／时间及步数0正常。14:15:55关闭串口，当前腕保持开启；本轮PM DEEP计数均0，不证明物理DEEP、从深睡唤醒或功耗，效果重复性／佩戴另验。

2026-10-20接续增加显式[INT1总路由／PA31电平诊断](HARDWARE-CAPABILITIES.md#wrist-int1-route)：同IMU worker的`wf_wrist route`限时借用CTRL4 bit5，检查其他可配置源路由为零，缓存读源前后GPIO及最后有效事件帧；到期／停止／故障读回恢复，失败保留FAULT责任。默认腕关闭，原start不设置PA31，无IRQ／AON／专用亮屏。随后精确`17f1b775…`的[设备轮](evidence/2026-10-20/wrist-int1-route-hardware.json)取得一次SOURCE85h／PA31读源前1后0，约21.5秒因UART坏报告显式停止恢复；另补静置60022ms到期与配置／129／小时73保留，最终UI／KEY1正常及COM5关闭。该结果支持醒态路由，不代表中断／深睡唤醒或翻腕亮屏完成；80h／84h保留位与精确身份仍未知。

2026-10-20在原腕会话增加[三阶段新读寄存器／XYZ缓存](HARDWARE-CAPABILITIES.md#wrist-register-snapshot)：同一worker在启用前、运行中、停止清理确认后读取，status只打印缓存。帧含传输有效位、单调起止、原字节／有符号counts及独立新鲜度；部分读取和停止已确认后的遥测失败分别表达，无新采样入口／线程／UI。新增传输会延长会话帧及取消响应，100ms不是精确周期。随后精确`df9c37d6…`已[下载并补测](evidence/2026-10-20/wrist-register-snapshot-hardware.json)：确认上边缘抬起为负X，匹配xneg后捕获一次SOURCE85h／observations1，三阶段配置与到期清理、129／小时73保留及UI／KEY1正常。该结果是一次内置来源触发，尚无IRQ／AON或专用亮屏；source84h保留位与精确器件身份仍未知。

2026-10-20新增[原生腕部限时诊断](HARDWARE-CAPABILITIES.md#native-wrist-diagnostic)：既有唯一IMU worker协调AWT与日常计步共享FUNC_EN及寄存器bank，默认不启用腕部，仅显式`wf_wrist start`运行1–120秒。诊断窗口持IDLE并请求100ms读锁存源，到期／stop恢复计步及原路由／锁存设置；清理未确认保留FAULT责任。主机共存／失败回归通过；无新IRQ／AON、常驻亮屏或UI开关，设备效果待验，精确候选见STATUS／证据。

同日精确`83c9bb50…`已[下载并做首轮观察](evidence/2026-10-20/native-wrist-hardware.json)：配置序列读回、30秒到期／停止及native22／总129保留有界通过，UI／触摸／KEY1正常；动作窗口source84h／axes00／observations0，正向腕事件未证。末端串口失败后独立会话无复位确认同一到期状态，显式stop／allow1后关闭。source异常位、实际半轴／XYZ仍待定位，不接入常驻亮屏或以自研替代。

现行系统的职责图、已实现低功耗机制及测量边界见 [2026-10-14 系统／PM 说明](PM-EVENT-WAKE.md#current-power-system)。下文保留各版本的接入和验收记录；2026-09 的“BLE／PM 关闭”是历史状态，不能据此判断当前 Product。

2026-10-20新增[真实步数小时分布](ACTIVITY.md#steps-hourly)：沿用唯一IMU worker与原生计数，在同一小时的可信区间填充24桶／有效位；跨整点增量只入日总量，不猜分配。v2／132B与总量同存、兼容v1／32B旧总量和代次，旧小时未知；快照失效同时隐藏小时数据，main检测桶及mask独立刷新。每分钟有变化才保存，已确认零区间的mask变化也算变化；无新worker／timer或XML输出。软件／主机和双目标编译通过，真实LVGL已检查；后续精确Product`2a1a39aa…`实机保留旧56、仅新27进18时桶、自动保存总量83并普通reboot恢复完整桶／mask／代次8，native重建0基线；续走后总量107／小时51自动保存代次9且静置稳定，[设备证据](evidence/2026-10-20/hourly-steps-hardware.json)另列。一次末端PM查询超时保留，随后KEY1有界核对与明确allow1／关闭COM5成功；本节覆盖下方首轮“持久化／小时图后续”的限制，目标和其他指标仍后置，未增加精度／功耗结论。

2026-10-19新增[原生运行期计步接口](ACTIVITY.md#native-daily-steps)：同一IMU worker启动LSM6DS3TR-C硬件计数，亮屏1秒／息屏60秒读取并发布带日期／来源／时间／版本的同步快照；main合并步数总量及有效性，UI不做I2C。RTC无效或不可信计数回退未知，换日／校时区间不猜分配，重启或显式retry从新基线开始；持久化、目标及小时图后续。完整I/O序列短持IDLE、正常等待释放，未确认停止的FAULT保留责任。主机和双目标编译通过，本轮没有设备操作，不证明硬件跨睡计数、精度或功耗。

2026-10-18新增[电压估算电量](BATTERY-ESTIMATE.md)：原power worker为有效ADC标记身份／完成时间，main复制观测及charger缓存后调用纯C估算，再同步共同／legacy快照。参考SDK充放电表、单样本IIR／滞回及15秒有效期，不增设备I/O、息屏采样或PM申请。现有页面以`~`标明未经本电池校准的估算，充电环按比例显示，失效回退；电压最多99，仅有效样本＋FULL锚定100。此增量覆盖下文10-15／10-17历史版“尚不估算SOC”的限制，不改变充电控制参数或原充电交互；旧设备证据不扩为本版硬件验收。

同日后续[正式电池页](BATTERY-PAGE.md)只改变视觉与快照绑定：battery描述符改READY及官方XML工厂，SYSTEM稳定路由不变，Product与Demo均实时刷新，Demo单独标明演示来源。大号电量未知不再用电压替代，电压独立一行；不新增I/O、算法、采样、PM或存储。旧BIN的显示反馈仍只对应旧布局，新页生成／主机／编译及硬件分别记录。

2026-10-17从`ae68afd`继续[当前提醒振动会话](MOTOR-PULSE.md#reminder-session)：队列接纳实际显示条目后提交一次，标准每秒一下／增强两下，最多30秒，关闭／切换按所属ID取消；同条合并、新到期亮屏和恢复不延长预算。main分别绑定设置与提醒端口，同一worker独占I/O、持有绝对截止和最新交接，OFF失败清交接并保留FAULT／IDLE。会话含OFF间隔暂持IDLE，未引入组间DEEP唤醒；声音、通知／呼吸振动仍未接入。下段PR #76只属设置轮结果，不扩为本轮重复提醒已验，进展见STATUS。

2026-10-17新增[振动设置小闭环](PRODUCT-SETTINGS.md#sound-vibration-settings-20261016)：v7保留24B及旧偏好迁移，main仅在motor构造成功后注入预览／取消回调。UI显式不同改选才请求标准一段／增强两段100ms，段间至少150ms；同一worker持有组截止及GAP，退出／息屏／提醒覆盖取消自己的请求。启动、恢复、保存完成均无ON，声音和各应用事件尚未绑定。主机与双目标编译通过；`ce4912c5…`仅USB下标准／增强、自行停止、关闭活动体验、普通重启保留增强及无自振、显示息屏／hold软件亮屏和触摸返回均获有界确认，未验KEY1／物理DEEP。首段错过息屏窗后的UART无回执及恢复过程保留，收尾allow1、串口正常关闭，详见[本轮证据](evidence/2026-10-17/vibration-settings.json)。

2026-10-15后续设置保存已改为[事件worker与有限重试](PRODUCT-SETTINGS.md#save-reliability-20261015)：偏好设置／布局按请求代次反馈，写后回读才确认成功；Product在现有界面采集点与息屏前提交，UI不调用Flash。旧设置记录格式、闹钟存储及下述充电／电源显示边界保留；本轮不操作设备。

2026-10-16新增[手动限时电机服务](MOTOR-PULSE.md)：main在消费者启动前请求PA20默认OFF，之后由独立worker处理显式1–250ms脉冲、截止和取消；关闭未确认保留IDLE并拒绝新脉冲。首版没有自动振动绑定或UI变更，状态读回只表示GPIO锁存器。软件交付阶段未下载；随后仅USB下`cd88555b…`下载verify及[默认OFF观察](MOTOR-PULSE.md#default-off-hardware)通过，再按用户明确授权只发[一次20ms请求](MOTOR-PULSE.md#first-pulse-hardware)，到期／stop后数字OFF有日志。用户未留意，实际振动／停止未确认，不算启振通过；该段没有重试、新构建或再次烧录。

同日再补[外围LDO只读诊断](MOTOR-PULSE.md#power-read-only)，查询只读一次PERI_LDO，不调用PMU setter／GPIO／启停或新增轮询。诊断版`a419023a…`仅USB下载verify／启动禁充／默认OFF通过；亮屏和息屏hold下两次LDO3使能请求均为0，设计对应VOUT2，实际电压仍未测。没有新的pulse／stop，PM许可已恢复、串口正常关闭；前序20ms振感与当前完整UI／KEY1继续未验，详见[同版证据](evidence/2026-10-16/motor-power-readonly.json)。

同日从`585c988`扩展[LDO3供电前置](MOTOR-PULSE.md#supply-prepare)：启动OFF不主动开轨，显式pulse在LOW下临时借用LDO3并等待5ms，之后重查取消／原截止，不延时补偿。OFF先核对LOW，再恢复自己改动的EN／PD；借用原开启轨不关闭，保留SET与其他rails。归还失败仍FAULT／IDLE、显式stop可重试。off_latch现为LOW与供电归还的联合检查，非物理断流证明；RGB启用编译阻断。`4df9a03d…`仅USB下载／启动预检与分别授权的20／100ms有界启停通过，用户确认100ms明显、停止正常无异常；两段allow恢复／串口正常关闭，无自动重试或提醒绑定。源码、编译与本版设备结果分别见[供电证据](evidence/2026-10-16/motor-supply.json)，上段EN0仅属旧版采样，电气余量／活动取消／完整UI另验。

<a id="power-display-20261015"></a>
## 2026-10-15 真实电源检测与电压显示

10-17增补：[USB自动充电](CHARGER-PREFLIGHT.md#usb-auto-charge-20261017)在同一worker发布充电状态／原因缓存，main只复制到独立电源快照。电量页区分USB输入与充电中、已充满、停止／原因、异常、未知；主／简洁表盘及电量卡片显示简短状态，电压／百分比的原语义保留，尚不估算SOC。输入待检测时未知，芯片done并成功禁充才显示已充满，其他停充不伪装满电；来源是软件／芯片状态，不是实测电流或独立电池在位。随后[充电画面](CHARGING-UI.md)新增官方XML覆盖层、独立`charge_cycle`及邮箱提示，覆盖原状态版“不为充电亮屏”：首次确认自动ACTIVE可亮屏展示一次，退出保留原页且继续充电；FULL不新弹／不唤屏。UI仍不访问I²C；息屏重读同步缓存，先完成首帧再提亮。下文保留10-15观测版和短时手动接口前的历史边界。

按 `541d841` 核对：当前 Product 已开启 BLE／基础 PM，接入真实手机通知／归组历史、天气／AQI、倒计时／闹钟和呼吸训练。模块及分版本验证见[现状矩阵](PRODUCT-ACCEPTANCE.md#status-20261015)，活动项仍只见 STATUS；下方“入口和边界”“已实现行为”保留 2026-09-25 初版语境。

原 `541d841` 的 `battery_unavailable=true` 被两种表盘／电量卡片映射为 `USB`，电量入口还写“未接入电池”；控制中心的 USB 文案只随手机连接标志改变。用户报告已接电池仍显示 USB 后，本轮从 `0cfd857` 接入独立的 `power` 快照，不再从缺失百分比推断供电。

`product_power.c` 只读 AW32001E 的 ID／REG08 PG 位；`USB OK` 表示芯片检测到有效外部输入，`USB --` 表示没有有效外部输入，`USB ?` 表示检测失败／未知，不能据此证明线缆在位、独占供电来源或电池在位。位定义来自 [AW32001E V1.4 第39页](https://m5stack-doc.oss-cn-shenzhen.aliyuncs.com/1157/AW32001E.pdf)。不启用含自动启充路径的 SDK charger，也不写充电寄存器。

Product 显式开启 ADC1，读取固定 SDK `bat1` 的 VBAT 专用通道 7。使用有错误返回的 `rt_device_read`，不能使用丢弃转换错误的 `rt_adc_read`；普通路径已应用驱动校准与 VBAT 因子，0.1mV 除以10得到 mV，不再乘2。官方 EPRO 中模组 VBATS 与充电器 BAT 同接 VBAT 网络，详见[硬件依据](HARDWARE.md#power-sampling-20261015)。图纸路径、编译和实物电压准确度分别验收。

首候选 `d4f17491…` 的同步采样在真机恢复首帧前阻塞：KEY1事件到PG失败／ADC成功约5.025秒，再约0.3秒亮屏。它提前消耗显示活动期限，用户报告几乎每次亮屏迟缓、亮时已暗；该候选睡醒回归失败。固定SDK的I2C2默认5000ms超时与此吻合，失败后的驱动reset能解释下一轮成功，但首次恢复传输失败的底层原因未证明。

修正版用事件驱动的Product采样线程：UI只请求／复制短临界区快照，不执行总线I/O；启动、亮屏每5秒及首帧完成后请求，事件合并、不积压样本，不新增周期timer。后台持有IDLE，先发布ADC结果，再读取PG；PG慢路径不会阻塞UI或延后独立电压。息屏清除旧快照、停止新请求，epoch拒绝睡醒前的迟到结果；进行中的总线调用可完成后释放IDLE，不声称能中断SDK调用或保证绝对硬件截止。SDK ADC含线程等待，I²C两次读取也是顺序观察。各字段失败降为未知，后续有效采样恢复。

`a9918aa2…` 修正版36/36主机及Product编译／哈希检查、同版三镜像verify／启动通过；三次KEY1事件到亮屏为306／307／308ms，最后一次allow=1、软件休眠路径计数已增长，用户确认亮屏速度／亮度／电压／触摸正常。串口关闭后，用户确认仅电池下约3.96V、USB-／USB --及KEY1／触摸正常。本轮设备回归有界通过，具体版本和首版失败均保留在[证据](evidence/2026-10-15/power-status.json)。

表盘／卡片沿用原位置，百分比未知时显示有效电压（两位小数）或 `--`；电量页额外显示 USB 状态和未知百分比，关于页／控制中心同步使用快照。控制中心为保持原单行宽度使用 `USB+`／`USB-`／`USB?` 对应有效／无有效输入／未知，后面的手机连接状态仍单独表示 BLE。UI Demo 继续显示其确定性百分比。VBAT 有电压不能证明电池存在，USB-only／断电池时也只显示该节点读数；不估算 SOC、不把电压当成容量或续航。`wf_charger status` 保持只读诊断，名义4170mV／80mA不是本轮采样值。

当前源码、构建与设备边界见 [STATUS](STATUS.md#current)；软件测试不能替代插拔／睡醒显示回归或电压表同点比对。随后独立实现的[手动充电软件候选](CHARGER-PREFLIGHT.md#manual-charge-20261015)新增显式启停和独立短会话监测，ADC完整序列在两worker间由项目mutex同步；不改变上述电源显示语义。候选`81e594e3…`只完成软件验证，尚未下载；设备仍为`a9918aa2…`禁充版。

<a id="rtc-reset-contrast"></a>
## 2026-10-12 RTC 软件重启与 RTS 对照

用户授权排查复位丢时，并提出未接电池的可能原因。先查用户提供的模组规格书 V0.2 §7.1：供电输入为 VSYS，VBATS 是电池电压检测接口；再查 [立创复位设计](https://wiki.lckfb.com/zh-hans/hspi-sf32lb52/lckfb-open-sf32lb52-mod/design-guide-reset.html)与[思澈串口自动下载设计](https://wiki.sifli.com/hardware/SF32-auto-download.html)：52 系列串口 RTS 通过电源开关实现掉电复位。USB 线仍连接，不能证明模组供电在 RTS 期间连续。

本轮从 `origin/main@0bd071d` 进行源码核对，沿用已写入的呼吸旋转固件 `9f3e285`，主 BIN 为 `ba815750…`，三镜像重哈希一致；没有改固件、SDK、构建配置或再次下载。用户确认同一黄山派／屏幕、USB-only、无新增接线。COM5、1000000 8N1、DTR／RTS=false，以同一 UART 连接只做一次 SDK `reboot` 和一次 RTS 150ms：

| 路径 | 日志与只读 `show_date`（UTC） | 有界结论 |
|---|---|---|
| SDK 软件 `reboot` | `11:05:03` → `11:05:16`，日期均为 2026-10-12；`Init RTC, wake = 1`，Product 启动为 `RTC=in range` | 此次软件重启保时通过；两次读时之间没有校时命令，日志未见 BLE 连接／校时 |
| 外部 RTS 150ms | 软件重启后最后有效读时为 `11:05:16`；RTS 后为 `2000-01-01 00:00:10`，`wake = 0`、`RTC=not synchronized` | 复现丢时，符合官方掉电复位机制；RTS 前临近一次查询未获回执，不将其算作有效读时 |

Product 启动只读取 RTC，没有无条件 SET_TIME。锁定 SDK 的 RTC 初始化按冷启动和备份标记选择 NORMAL／SKIP；`HAL_RTC_Init` 不写日期／时间寄存器，备份标记本身在 RTC 寄存器中。`wake` 是初始化模式，不是电压测量或直接的复位原因寄存器。现有证据支持区分软件重启与 RTS 掉电，不需要用 Flash 上次时间替代当前时间。

本机已有 EPRO 文件名为 `huangshan-v1.2.epro`，但相关 sheet 内部标题为 V1.3；其中 U19（LP5240HVF）由 `CH_RTS#` 控制、串在 VSYS 与模组 pin27 之间，仅作为参考拓扑。实物 PCB 版本、该开关实装与电压波形未核实，不能据此承诺接电池后跨 RTS 保时。未接电池意味着拔掉 USB 后无法持续供电；本轮没有接电池、测电源轨或验证断电保时。

19:08:46 成功以电脑当前真实 UTC `1791803326` 校时，随后 `show_date` 为 `11:08:48`（当地 19:08:48）。此前息屏发送无回执，用户保持呼吸训练常亮后的首条命令有乱码并报 command not found，重发新取的真实 UTC 后成功；失败记录保留。没有修改闹钟配置，自动调度保存 generation=64–66；串口于 19:09:09 正常关闭，采集进程已退出。精简版本、原文、哈希及边界见 [RTC 对照证据](evidence/2026-10-12/rtc-reset-contrast.json)，原始日志在本机复用的 `breathing-product/wristflow` 忽略目录 `artifacts/rtc-investigation/20261012-190422-953/`。

以后普通保时重启使用现有 SDK `reboot`；下载或 RTS 掉电后核对 RTC 有效性，必要时同步当前真实时间。此项关闭的是“软件重启是否同样丢时”的有界排查；接电池、长按复位、电压波形、长期漂移和全掉电保时仍未验。未新增编译／主机测试，不将此前呼吸测试计为本轮 RTC 验收。

## 2026-10-12 呼吸训练前台接入

[呼吸第二轮](BREATHING.md#round2)开放 Product 菜单，训练由 UI 线程的前台模型／view 拥有，离页和重启不后台恢复。滚轮确认值纳入原 settings 采集与 FlashDB 保存 worker，24 字节编码升级 v6，旧 v1–v4 的时长默认为 1；v5 留给独立 C2 草稿，仍拒绝并回默认，未合入抬腕功能。

训练申请独立 owner／reason／期限的亮屏保持，按用户亮度，完成／取消／暂停／离页／销毁释放；显示期限先让 owner 安全结束再释放，不覆盖用户全局常亮。普通消息更新缓存后抑制提示；统一提醒宿主首次覆盖暂停训练，末条关闭后从吸气继续，已存在的退出确认另行保留，不自动确认。调用上下文、到期边界、恢复与版本／证据见上述专题；没有新增后台训练线程或 RTC 服务。

主机 32/32、严格配置／显示模型与 Product／UI Demo 编译及源码／产物重哈希通过。物理 Flash 恢复、真实显示／触摸、消息与提醒覆盖留同版 USB 第三轮，不能由软件接线扩大为硬件、PPG、功耗或续航通过。下方 2026-09 的 24 字节历史版本及旧 BLE／PM 状态只描述当时基线。

## 2026-10-10 倒计时服务接入

本节覆盖下方 2026-09 首轮的相关实现状态；历史证据继续按原版本使用。现版已启用 BLE 与息屏自动 PM，配置源仍为 Product `proj.conf` / 锁定 SDK；本轮不修改 SDK、BLE 协议或存储 worker。

[product_countdown](../apps/product/src/product_countdown.c) 在 PM 事件邮箱后启动，独占易失任务、mutex 与一次性 RT 软 timer；通过 [平台无关 port](../core/countdown_port.h) 注入 Product UI。只有具备后端的组合才开放倒计时；演示和未注入后端的视觉构造继续分别保留本地模型 / 阻断入口。服务不读写 FlashDB，启动 IDLE，所以固件重启取消活动任务。

`WF_EVENT_COUNTDOWN` 唤醒主线程；息屏等待每次先对照服务副本，再处理手机通知 / KEY1。UI 在 LVGL timer 停止时创建提醒，恢复首帧同时重画顶层覆盖，帧完成后才提亮。确认交付后 30 秒无输入息屏，后续 KEY1 保留原提醒；关闭 / 重来恢复有效原会话。具体时钟、分段等待、输入 / 确认和测试边界见 [第二轮证据](COUNTDOWN.md#round2)。这是源码 / 主机与编译接入，不是同版硬件验收，也不关闭 C2 / 通知联合矩阵或功耗。

更新：2026-09-26。本文保留首个 USB 产品框架及 2026-09-25 真机证据。应用入口 `feabc1d` 曾上板；此后的 [反馈修复](PRODUCT-UI-FEEDBACK.md) 与 [组件编辑保存](COMPONENT-EDITOR.md) 版本 `2dbc782` 已通过主机测试和两目标编译，Product 也已烧录、校验和启动；菜单/编辑交互尚待实测。完整需求见 [产品应用与组件编辑](PRODUCT-UI-SCOPE.md)；设置扩展及亮灭屏仍待接入，不能沿用下列旧硬件结果宣称新源码通过。

## 入口和边界

产品目标位于 `apps/product/`，与 `apps/ui_demo/` 共用 `core/`、`ui/runtime/` 和 `ui/xml/`。`ui_demo` 仍是固定数据的确定性 UI 回归目标，`bringup` 仍是显示、触摸、亮度和电源诊断目标。产品目标的入口是：

```text
pwsh -NoProfile -ExecutionPolicy Bypass -File .\scripts\Build.ps1 -Example product -Jobs 4
```

产品配置复用黄山派 `sf32lb52-lchspi-ulp`，开启板载 RTC 和 FlashDB FAL；BLE 与 PM 目前仍关闭，避免在未接入业务生命周期前把诊断状态混入产品状态。构建脚本不包含烧录。

## 已实现行为

- 启动读取 RTC 秒数，接受 2026–2099 的有效范围；显示统一按 UTC+8。未读到有效时间时表盘显示 `--:--`，USB 串口可用 `wf_time <UTC Unix seconds>` 校时，写入后立即读回校验。
- 亮度默认 60，表盘默认 `diffusion`。设置记录使用 24 字节的版本化数据和 FNV 校验，不写入 C 结构体原始内存；记录存放在单独的 `settings` FlashDB 分区（`0x12DA8000`，`0x4000`）。设置变化空闲 1.5 秒后由后台线程写入，FlashDB 使用独立互斥锁。
- 当前黄山派没有电池，因此表盘和设置页显示 `USB`；心率、活动和系统指标显示缺失/未接入状态，不使用演示百分比或虚构传感器值。
- 产品 UI 使用启动恢复的亮度和表盘 ID，继续支持表盘、蜂窝菜单、控制中心、应用、返回和 KEY1 路径。手电筒临时亮度不会覆盖保存的用户亮度。

时间范围只是异常值筛查，不保证 RTC 已与手机或电脑同步；当前未接电池，USB 断电后不能依赖 RTC 保时。这里的 `USB` 表示已确认的开发供电条件，没有实现电源来源自动探测。设置写入失败会每隔至少 5 秒重试；存储不可用或记录损坏时使用默认值。写入完成前断电可能丢失最近的修改。

## 证据

源码检查、主机测试、交叉编译和硬件验证分开记录：

本机工作树为 `C:/Users/13984/.codex/worktrees/product-runtime/wristflow`，分支 `codex/product-runtime`，基于 `690009c1eaf98e777177c295b6d12bea7fae36fe` 的本次差异。下列 `artifacts/` 路径均相对此工作树，未提交到 Git；每份 `result.json` 包含源文件与产物 SHA-256。产品与 UI Demo 使用独立工程输出目录；SDK 和两个子模块保持锁定、源码无修改。

实际固件命令为 `pwsh -NoProfile -ExecutionPolicy Bypass -File artifacts/build-isolated.ps1 -Example <product|ui_demo|hello|ble|bringup>`，底层为官方 `scons --board=sf32lb52-lchspi-ulp -j6`。本机助手只将当前分支 `Build.ps1` 的环境激活接到已注册的原工程 SDK 环境，工程仍指向本工作树；助手不提交。新 checkout 按 BUILD 安装自己的环境后直接使用正式入口。

主机使用已有 CMake Ninja/Debug 配置和 `D:/msys64/ucrt64/bin/gcc.exe`，增量命令为 `cmake --build artifacts/host-product --parallel 6`，随后执行以下 CTest。

- 主机 `ctest --test-dir artifacts/host-product --output-on-failure`：8/8 通过，包括 `product_state` 和 `product_ui`。测试覆盖记录编码/校验、时间边界、缺失状态、设置恢复、手电筒临时亮度和 `ui_demo` 同进程回归。
- 受影响的五个黄山派目标均本机退出码 0 且产物校验通过：

  | 目标 | 记录 | `main.bin` | SHA-256 |
  |---|---|---:|---|
  | Product | `artifacts/product/20260925-193809-281/` | 3,081,600 B | `2f0ea7e583f5d8efe265d8c305c7623ba057cc45a32b9f319d58e4e05c5f0a17` |
  | UI Demo | `artifacts/ui_demo/20260925-195635-089/` | 3,072,868 B | `79b3575d08d1b3e6d95922734cb890b9ab26ad10c21eefd170ae79b32a8911a4` |
  | Hello | `artifacts/hello/20260925-193001-089/` | 300,336 B | `5d1e396f2e9cd6edd35f0586d2c30dbd7f3dd4cf0f42a5bcf17c9a976e4173c0` |
  | BLE | `artifacts/ble/20260925-193011-129/` | 490,064 B | `09d17264a1822a45731664091785dea1b0a0324f5be2af46f32c154500d396d2` |
  | Bringup | `artifacts/bringup/20260925-193026-949/` | 614,176 B | `c241d699feb2220eb23d30b353296ed2b56aadd2073655f1fa6a62843c8080a8` |

- 共同环境为 SDK `421126d9f476ed8e2a6f0b0ca28a9f241c182e65`，Bluetooth 子模块 `4d081f8fc4bfc0199bdccc1bb36b9fdc40e7240c`，SiliconSchema 子模块 `304658c6edd5497211b7d152932327ce6e4450ff`，Python 3.13.15、SCons 4.10.1、Arm GNU 14.2.1。
- 本机产品预览为 `artifacts/product-preview.png`，包含未校时、有效时间和扩散表盘三种状态。日志仍保留 SDK 的 RWX LOAD、ftab `entry` 和 newlib syscall 警告；这些警告没有被隐藏。

最终检查逐项比对五个目标 `result.json` 的源文件与主 BIN 哈希，均匹配当前文件；主机测试输入自最后 8/8 通过后未修改。结构化比较产品与锁定板级分区表，除新增 16 KiB 设置区外完全一致。曾发现较早 UI Demo 记录中的共享 `apps.c` 哈希已过期，已增量重编并以上表最新结果替换；保留旧记录，不沿用过期证据。

## 2026-09-25 USB 真机首轮

用户本轮授权烧录、复位及验收。目标仍为上述 Product 产物（源码 `2885f00`），USB 供电、无电池；当前 Windows 识别 `USB-SERIAL CH340 (COM5)` / VID `1A86`、PID `7523`。离线复核 173 个源文件、三镜像哈希及地址均与构建记录一致，结果在 `artifacts/product-preflash-check.json`。

用 sftool 0.2.5 执行 `-p COM5 -c SF32LB52 -m nor -b 500000 --connect-attempts 3 --after soft_reset write_flash --verify`，写入同一构建目录中的 bootloader/main/ftab，地址依次为 `0x12010000`、`0x12020000`、`0x12000000`；退出码 0。没有整片擦除，没有向设置区发送镜像。烧录日志及镜像清单在 `artifacts/flash/product/20260925-product-01/`。

启动采样为 1000000 baud、8N1、无流控，RTS 脉冲 0.15 秒复位后只收 12 秒。`artifacts/hardware/product-20260925-01/uart.txt` 记录：

```text
[I/FAL] The FAL MTD NOR device (settings) created successfully
[product] storage=ready restore=defaults brightness=60 face=diffusion rtc=available
[product] USB stage: RTC=not synchronized, battery absent, BLE/PM pending
```

CO5300/FT6146 初始化完成。串口发送 `wf_time 1790338564` 后返回 `[product] RTC synchronized: UTC=1790338564; display UTC+8`，证明该次校时写入与即时读回通过；证据为同目录 `time-sync-uart.txt` / `time-sync.json`。用户将亮度改为 27、选择简洁表盘并等待保存，随后 RTS 复位：

```text
[product] storage=ready restore=yes brightness=27 face=simple rtc=available
[I/DBG] set brightness 27
[product] USB stage: RTC=not synchronized, battery absent, BLE/PM pending
```

复位采样在 `artifacts/hardware/product-20260925-settings-reboot/`。用户确认简洁表盘、约 27% 亮度及 `--:--` 与屏幕一致；手电筒打开变亮、退出恢复，以及 10 轮导航/逐级返回/KEY1 均正常。随后用户确认秒表离开页面约 10 秒仍继续计时、暂停/清零正常，电池显示 USB、传感器不显示虚构值、蓝牙显示 OFF；等待保存后拔插 USB，简洁表盘和约 27% 亮度仍保留。设置跨 RTS 复位有日志及屏幕证据，跨 USB 断电有用户观察证据，后续启动日志仍为 `restore=yes brightness=27 face=simple`。

**当时未通过：RTC 跨 RTS 复位保时（解释由 2026-10-12 对照补充）。** 为排除串口开关干扰，在同一次串口连接、USB 持续供电下，用 `wf_time` 校时后通过 SDK 的无参数 `show_date` 只读查询，得到 `2026-09-25 12:34:46`、`12:34:53`（UTC），确认 RTC 正常走时；RTS 复位后返回 `2000-01-01 00:00:02`，产品正确显示 `--:--`。末尾重新校时到 UTC `1790339700`，读到 `2026-09-25 12:35:02`。证据位于 `artifacts/hardware/product-20260925-rtc-reset-experiment/`，脚本退出 0；没有修改固件。

当时确认不是单纯 UI 显示错误，尚未区分供电与初始化原因。原定软件复位／RTS 对照已由[上方 2026-10-12 记录](#rtc-reset-contrast)完成；NORMAL 初始化模式不能直接等同于软件写入默认日期。旧原始观察保留，新结果只对应所列固件与 USB 条件，不把 Flash 中的上次时间当作当前正确时间。

证据摘要已提交为 [product-usb.json](evidence/2026-09-25/product-usb.json)。启动横幅仍显示构建时的 `690009c1`，这是提交前构建的版本字符串；173 个源码哈希与提交 `2885f00` 一致，以主固件 SHA-256 识别此次实际固件。初次探测只列出蓝牙 COM3/4，用户接线后出现 COM5；普通 Python 缺少 pyserial，改用现有 SDK Python 3.13.15/pyserial 3.5。早期 `date` 查询没有得到日期、且捕获了启动输出，不计为读时证据；查明 SDK 导出名为 `show_date` 后用同一连接的受控实验取代。

## 后续验收

首轮烧录、启动、RTC 校时/走时及亮度/表盘保存已有上述证据。RTS 复位保时失败；软件复位保时、长时间 RTC 漂移、连续 30–60 分钟联合运行、BLE 连接/通知、PM/熄屏、电流、续航和传感器仍未覆盖。同日用户后续决定优先应用/组件/设置框架，RTC 排查并行，休眠功耗与长测后置。以下保留为该版本的历史验收流程，不要求文档更新后重复执行，也不作为当前框架增量的前置门槛：

1. 核对黄山派、USB 供电、串口身份与上述产品固件哈希，再用独立烧录流程写入，保留启动日志；首次应看到存储状态及 RTC 状态。
2. 电脑用 `[DateTimeOffset]::UtcNow.ToUnixTimeSeconds()` 获取 UTC 秒数，通过串口发送 `wf_time <秒数>`。核对读回成功、UTC+8 显示以及跨分钟更新；未校时时必须显示缺失状态。
3. 修改亮度和表盘，停止操作至少 3 秒并确认 `[product] settings saved`，再复位和重新上电，核对 `restore=yes` 与设置恢复。打开/关闭手电筒后再次确认用户亮度未被保存成 100。
4. 完成 10 轮“表盘 → 菜单 → 应用 → 返回”，观察无重启、栈损坏和设置丢失。BLE 和熄屏/唤醒接入后，再执行 BASELINE 的完整 30–60 分钟联合验收。

启动日志、校时结果和重启前后的设置须另记硬件证据。无电池断电后的时间与 Flash 设置分开判断；断电保时不在本轮承诺内。

该目标会随手动 `Build baselines` 一起构建，但工作流只响应 `workflow_dispatch`。本轮未触发云端构建，仅有本机证据；干净 runner 的 Product 路径尚未执行。历史四目标云端完整构建约 11 分钟，新增 Product 后的总耗时未测量。后续需要 SDK、工具链、公共入口或阶段版本的干净环境证据时再手动运行并记录对应提交。
