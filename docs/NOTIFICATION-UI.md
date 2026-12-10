# Product 通知 UI B1

2026-09-27。在同一 Product 的 BLE A1 与 PM P1 上继续实现已确认的完整通知 UI；采购已由用户全部下单，待到货。本增量不重置三个月日历、预算或 Gadgetbridge 累计实验上限。

<a id="notification-groups"></a>
## 2026-10-13 通知归组与历史

用户已确认第一版 QQ 私聊活动通知范围、整组本地删除、旧到新历史／进入定位最新及全局十条容量。以元数据候选 `a94efc5` 接续；本轮不修改手机 APK，不按昵称、正文或 Android groupKey 猜测关联。`core/notifications` 用有效生命周期 key＋非空来源包名归组，每个原 ID 仍独立保留；组缺任何时间时按接收顺序，同时间按接收先后稳定排序。列表组顺序随最近接收变化，卡片内容取组内时间最新项。

历史使用独立 XML 组件，完整已接收正文可滚动；阅读旧消息期间接收新消息保留可见消息位置，打开／重新选择时定位最新条的起始位置。手机 `notify-` 仍只移除对应原 ID；删除选中成员后继续展示同组剩余历史，整组消失则显示“消息已移除”。列表固定行控件保持；触摸期间 revision 变化取消点击，组删除另在拥有者锁内核对预期组身份后一次移除全部成员，不发 NUS 清除请求。同 ID 更新仍覆盖该条，不另造历史条目。

源码锚点 `0ddcd89`：官方 Pro 2.0.1／LVGL 9.4.0 GUI 导出与预览编译成功，通知详情 100% 预览及真实 LVGL 五份 390×450 历史／归组渲染已检查；主机 33/33、Product 与 UI Demo 编译及 387／370 份源码、29／22 个产物重哈希通过。初次导出停在清理阶段，正常退出重开后一次重试成功；重开时短暂的 targets／tiny_ttf 错误原样保留，没有更换 SDK 或手改生成 C。官方生成的六份天气输出仅增加末尾空行，按生成身份保留。设备验收仍独立记录，前序 Q6 不能当作本轮归组界面通过。群聊、跨清除重建、精确撤回、运行时 heap／栈峰值与功耗未验证。当前状态及唯一下一步只见 [STATUS](STATUS.md#current)。

**10-13 Q7 部分证据／10-14 接续**：同版 Product 三镜像写入／verify 退出 0。用户确认普通页面、测试手机连接及 Q7-A 收到；22:04 快照只有一条原 ID `1791882738`，身份和通知时间有效，trace 仅一条 add。当时 `unknown=2`，`rejected`／队列计数为零，不能写成全部诊断计数为零；未取得 B/C、历史触摸和整组删除反馈。10-14 12:48 重新打开 COM5 采集，无自动复位；启动日志和缓存归零已观察到，具体重启原因未核实。12:49 连接／订阅正常、缓存和诊断计数均为零，开启新的 Q8 窗口重新采样。原始日志分别保留在本轮隔离工作树忽略目录 `artifacts/usb/20261013-220124-570/` 与 `artifacts/usb/20261014-124848-069/`；精简证据见 [notification-groups.json](evidence/2026-10-13/notification-groups.json)。

**10-14 Q8 有界设备验收**：A／B／C 对应原 ID `1791882771`／`1791882772`／`1791882773`，三个通知时间仍分别保存；A/C 同身份，B 独立。用户确认列表只有两张卡，第一位显示最新 C，点开历史及重进定位正常；两条短文同屏，因此没有仅凭此结果宣称滚动通过。补长 D 后又有一次同组投递，缓存共五条，用户确认历史导航和重进正常；左滑垃圾桶后整组四条在一次本地删除中消失，只剩 B，revision 7→8。手机只读前后复查仍为两条非汇总 QQ 通知及一条汇总，身份与正文摘要哈希保持；用户也确认手机通知未受影响。最终 added=5、updated=removed=rejected=unknown=dropped=gaps=stale=0，local 删除不计手机协议 removed。关闭临时常亮、短息屏／KEY1、B 重新阅读和触摸获正常反馈。13:03:04 UART 正常关闭；息屏后末次 trace-off 没有回执，不记为关闭开关成功。初次息屏查询无回执及唤醒后第一条 trace-on 的乱码命令失败保留，重发才确认开启；trace 只覆盖 C 及后续两条，A/B 依据接收事件和快照。

**正文来源边界**：用户指出 Q8-D 不完整并提供照片。受控原文约 285 字／835 UTF-8 B；只读 Android 通知主区确认 `EXTRA_TEXT` 实际仅 99 字／285 B，末尾与手表照片一致，没有结尾标记，也未见 `EXTRA_BIG_TEXT`、`android.messages` 或历史消息字段。测试版 `notification_prefer_long_text=true`。锁定上游监听优先 bigText，否则取 text；BangleJS 发送裁到 400 个 UTF-16 code units，固件 `body[1601]` 超限整条拒收、合法文本直接复制，均不支持把本次缺失段恢复出来。此样本证明来源通知已缺失后半段，不证明完整 QQ 聊天正文能够投递；未直接量取手表入库正文的逐字节哈希。当前承诺仅为保存手机实际推送的有界通知正文，完整长聊天文本和长正文压力不属于本轮已通过的设备结论。来源白名单与匿名摘要随精简证据提交，原 key、联系人、正文和设备序列号不提交；手机 APK、设置与 SDK 未修改。

<a id="notification-metadata-storage"></a>
## 2026-10-13 固件元数据保存与两人对照（前置历史）

基线 `7212b23`，用户继续后本轮只接通已交付手机字段与固件十条消息存储，不做归组界面。`wf_phone_message_t.metadata` 保存 32 位小写十六进制生命周期 key、可选 ≤255 UTF-8 B 的来源包名、原 Unix 毫秒及有效位；包名有字段时必须非空。受支持的 `wf` 为无重复键的对象、`v=1`、有效 key 和布尔 `when_present`；为 true 时接受 cJSON double 表示中的有限整数 `1..9007199254740991`，为 false 时不得附 `when_ms`。缺失时间不以接收时间或 RTC 补齐；超出精确整数范围只清本条扩展，不推断 Android 的原消息时间。

完整 `notify` 没有扩展会清旧元数据；`notify~` 缺 `wf` 保留，显式 null／非法扩展清元数据。可解析整包的基础通知有效时，坏扩展不阻止基础入库；基础字段错误则旧条目、计数与事件均保持。仍按原条目 ID 更新、删除和移到最前；相同生命周期 key 的不同 ID 不合并，十条满后仍淘汰最旧接收条目。本地删除／清空只改变有效 count，不承诺擦除未计数 RAM 槽；不持久化通知，不改 FlashDB。快照沿用共同锁与实际 count，Product 顶层静态缓冲、UI view 堆上副本保持。

`wf_ble meta` 为只读诊断，在锁内复制紧凑静态副本后解锁输出：slot／原 ID／valid／when_valid，`same_slot` 为该快照中更前的一条同 key 槽位（无则 -1），时间以高低 uint32 输出，原毫秒为 `when_hi * 4294967296 + when_lo`。它不是分组查询，不输出 key、来源包名、联系人或正文，不发送 UI／PM 事件。

**两人只读对照**：用户第一人 Q5-A→第二人 Q5-B→第一人 Q5-C，中途不清通知。A 在 Android 非汇总记录 513；B 在另一非汇总记录 514，两条 key 不同；C 沿用 513 的 key 和 creation，通知时间／update 改变，514 的 B 与时间不变。新增 Android 2147483647 汇总记录具有第三个 key，三条共用 groupKey，不能将 groupKey 用于按人归组。初次 B 提取只匹配大写标记而未识别；修正为忽略大小写后重查确认 B，保留初次记录。只证明本次活动通知隔离，跨清除重建、群聊与永久联系人关联仍未知。原 key／联系人／正文只留解析内存，未落盘；此项 Android 采样不等于固件收存验收。

相关主机协议／队列／通知 UI／天气服务／天气 UI 5/5（1.89 秒），补充坏基础字段＋有效替换扩展的原子性断言后协议 1/1（0.12 秒）通过；当时 UI fixture 让不同 ID 使用相同 key，验证逐条列表及触摸重排防误删。`a94efc5` 双目标编译、源／产物重哈希与同版 Q6 验收已完成：第一人 A／C 同 key、第二人 B 独立，三条原 ID／时间分别保留，手机清通知栏后对应删除、count 归零，短息屏接收及 KEY1 恢复获正常反馈；解析／队列错误为零。初次息屏串口查询无回执仍保留，详见[精简证据](evidence/2026-10-13/notification-storage.json)。此项没有归组 UI 验收；后续实现见[归组与历史](#notification-groups)。全局十条、SDK 锁、USB-only、既有 Gadgetbridge 累计上限不重置，不宣称精确撤回、最大帧／设备压力或功耗通过。

<a id="notification-metadata"></a>
## 2026-10-13 手机元数据扩展第一轮

用户已确认只做通知标识／时间＋AQI 的独立 Gadgetbridge 测试包。[源码补丁与契约](../integrations/gadgetbridge/README.md)保留原条目／删除 ID，另传匿名 Android 通知生命周期身份、来源包名和原通知时间。通知历史目标没有变，但本轮不实施分组存储或 XML 界面；也不能据匿名通知 key 自动断言跨生命周期按人关联、精确去重或撤回已解决。下方采样是扩展依据，历史“候选尚未启动”状态由本轮决定覆盖，活动状态只见 STATUS。

**同版验证**：最终 0.94.0-wf-meta1 的辅助类测试 4/4、现有固件扩展兼容主机 2/2、APK／签名／独立 provider 核对通过。用户手动安装同哈希包并连接，原应用保留。Q4-A/B 最终发送日志分别为 `id=1791882725/1791882726`、`when_ms=1791882723688/1791883118773`，匿名 key 相同，原 ID 不合并；包名为 QQ，时间均有效。清通知栏后两个 `notify-` 对应这两个 ID，用户确认手表都消失，测试文件日志随后关闭并核对。匿名快照和全部版本见 [精简证据](evidence/2026-10-13/notification-metadata.json)。

这证明本次同一活动通知的身份／时间已进入发送报文，且原删除行为保留；TX 日志发生在 GATT 入队前，手表接收／删除来自用户反馈，没有固件新字段存储证据。第二联系人、跨清除重建、真实进程重启后的身份及撤回关联未验。实测帧 265/292 B，未测 8192 B 行边界或设备队列压力；扩展增加长度，不能推广为任意通知通过。按人历史界面仍未实施。

<a id="notification-conversations"></a>
## 2026-10-13 按人展示的数据核验（UI 尚未实施）

用户已确认同一个人先发 A、再发 B：列表显示最新 B，点开按时间查看这个人的已接收消息。因此 A/B 两条不同内容不是同一消息重复；历史应保留 A，不能用同 ID 覆盖丢弃。当前缓存仍是全局十条、按协议 ID 管理，详情只读单条；本轮只读采样和同步决定，没有修改固件／UI，也未新增手机应用工程。

手机关于页为 Gadgetbridge **0.94.0／2ee6b3002 (dirty)**。官方 [构建配置](https://codeberg.org/Freeyourgadget/Gadgetbridge/src/tag/0.94.0/app/build.gradle#L90) 以构建时 Git 状态产生 dirty，它不证明通知业务代码被修改；没有核验安装 APK 与 tag 的逐字节一致性。[NotificationListener](https://codeberg.org/Freeyourgadget/Gadgetbridge/src/tag/0.94.0/app/src/main/java/nodomain/freeyourgadget/gadgetbridge/externalevents/NotificationListener.java#L462) 已保存 Android key 和通知 when，但 [BangleJS 发送路径](https://codeberg.org/Freeyourgadget/Gadgetbridge/src/tag/0.94.0/app/src/main/java/nodomain/freeyourgadget/gadgetbridge/service/devices/banglejs/BangleJSDeviceSupport.java#L1500) 没有把 key／包名／时间转发给固件。源码解释与 10-12 不同 ID 的新增／清通知栏删除样本一致，不把官方源码等同于安装包证明。

用户授权 USB 调试只读核验。官方 Platform-Tools 本机隔离安装，ADB 1.0.41／37.0.1-15733141；手机 V2403A、Android 14／SDK 34。`cmd notification list` 只在内存按完整包名筛选 QQ，再以安全引用的 key 执行 `cmd notification get`；后者不脱敏，因此只保存白名单字段、匿名 key／groupKey、时间和受控标记布尔值，原 key、联系人、正文和设备序列号不提交。未安装 APK、改手机设置、重启或打开手表串口。首次未枚举到手机；用户开启 USB 调试后才取得有效样本。精简记录见 [证据 JSON](evidence/2026-10-13/notification-conversations.json)。

| 样本 | Android 观察 | 支持的结论 |
|---|---|---|
| Q3-A → Q3-B，同一联系人 | 两次只有一条 QQ 通知；ID 517／完整 key 匿名值相同，creation 不变，when／update 改变；复查正文仅含受控 B 标记 | 同一活动通知被更新；没有证明跨清除、重建或不同人的身份稳定性 |
| Q3-C 发送后撤回，同一联系人 | B 超时不能撤回，用户改用 C；原 ID 517 仍含 C，另有 ID 265 的撤回提示；还有未标注 ID 518 与 ID 2147483647。四条 key 不同却共用同一 groupKey | 撤回是另一条提示，未见原消息关联；不能把 Android groupKey 当成按人的分组键。未标注通知不强归到测试联系人 |
| 划掉这组 QQ 手机通知 | 四条活动记录归零，读取失败为 0 | 手机通知记录确已移除；本轮没有同步采手表／Gadgetbridge TX，不新增固件删除验收 |

撤回样本使用修订提取器，主 notification 与 publicNotification 分块，四条格式均识别；shortcut 均为 null／valid=false，主 extras 未见 `android.messages`、`android.messages.historic`、`android.people.list`、`android.conversationTitle` 或 `android.isGroupConversation`。这是该机型／QQ 场景的白名单字段观察，不证明所有私有 extras 都无关联，也不能推广到所有 QQ 版本。早期 A/B 提取器未分块、未解析 shortcut，A/B 的身份和时间对照仍有效，其“未见字段”不单独作为缺失证明。Android [NotificationRecord](https://android.googlesource.com/platform/frameworks/base/+/android-14.0.0_r1/services/core/java/com/android/server/notification/NotificationRecord.java#490) 的字段格式用于核验提取器；原通知不落盘。

**当轮可行性与剩余边界（Q3 历史）**：采样时的固件收不到用于归组的 Android 通知 key，也收不到通知时间；按人历史需要分组身份与独立消息条目，保留每条 A/B，而非把整个会话共用一个现有消息 ID。Android key 只证实通知生命周期，when 是通知时间，不保证等于 QQ 发送时间；没有逐条消息 ID，不能保证辨别所有重发或精确撤回。当时第二位测试联系人暂不可用；新 Q5 对照和固件保存范围见[本轮记录](#notification-metadata-storage)，群聊／清除重建仍未验证。

下一轮**方案候选，不是另一份活动队列**：先做限定的 Gadgetbridge 元数据扩展，保留现有通知及删除 ID，另传不含联系人原文的通知身份、来源与通知时间；先验证同人更新、不同人、清除重建和单独撤回提示，不直接变更全局 NotificationSpec ID。证据满足后才接固件分组与 XML 详情历史。分组删除、群聊、时间排序方向／初始滚动及十条容量分配尚未决定；不承诺完整 QQ 聊天记录或凭文案删除。是否进入这一轮以 [STATUS 当前区](STATUS.md#current)及用户新指令为准，Gadgetbridge 累计实验上限不重置。

<a id="notification-trace"></a>
## 2026-10-12 通知协议诊断（已闭环历史）

本段诊断经 [PR #51](https://github.com/e-n-ye/wristflow/pull/51) Rebase 合入 `a6255c18`，MERGED 与 fetch 已回读。后续用户明确按人展示目标，见[数据核验](#notification-conversations)；本段逐条缓存和诊断结果仍是当时实现证据，不把不同内容的 A/B 认定为同一消息重复。

用户恢复旧 J4 的重复卡片／撤回残留排查，确认原 iQOO Neo9S Pro+／Gadgetbridge／QQ 链路与 USB-only 条件。旧失败缺操作类型和 ID，不能追溯归因。本轮 `codex/notification-trace` 基于 `ca6ae012`，仅增加元数据观察，不改变按 ID 更新／删除的语义。新同版对照定位：A2、B2、聊天撤回提示是三个不同 ID 的新增 notify；手机通知栏移除才发 notify-，固件命中删除。没有复现同 ID 重复入库或收到删除后漏删，不能为聊天撤回文案猜测应删除哪条消息。

`wf_ble trace on` 开始新窗口，默认关闭；最近 32 条通知解析结果只存 RAM，超出时覆盖最旧项并报告 overwritten。`wf_ble trace dump` 输出操作（notify／notify~／notify-）、有效 ID、结果（add／update／remove／miss／invalid-id／invalid-fields）、缓存数量、RT tick、接收代次／包序号及 dropped／gaps／stale。invalid-id 的 id=0 是占位，valid=0；不代表真实协议 ID。未形成可解析通知对象的帧仍由 rejected／unknown 和队列计数诊断，不能仅凭 trace 中没有 remove 断言手机没有发送。回调不输出原始 JSON、来源、标题或正文。

`wf_ble ids` 只输出当前缓存顺序和 ID；新查询／trace 控制不发送 UI／PM 事件。`wf_ble status` 保留既有计数，`list` 会输出正文，不用于常规采集。关闭窗口用 `wf_ble trace off`，仍可 dump 保留记录；重启清空并关闭。短窗口内保持连接，不主动删手表缓存；记录 A、B、QQ 撤回提示和手机通知栏移除的时间，分别对照操作／ID／计数。手机通知栏移除与聊天消息撤回是两个不同触发，不能用提示文案猜测应删哪条消息。

官方 Gadgetbridge 0.94.0 tag 为 `2ee6b3002f250e24328ac91b948bce0b2243a0db`。[NotificationListener](https://codeberg.org/Freeyourgadget/Gadgetbridge/src/tag/0.94.0/app/src/main/java/nodomain/freeyourgadget/gadgetbridge/externalevents/NotificationListener.java#L462) 新建 `NotificationSpec(-1, notification.when)` 并另存 Android key；[NotificationSpec](https://codeberg.org/Freeyourgadget/Gadgetbridge/src/tag/0.94.0/app/src/main/java/nodomain/freeyourgadget/gadgetbridge/model/NotificationSpec.kt#L30) 负 requestedId 使用自增 ID。[BangleJSDeviceSupport](https://codeberg.org/Freeyourgadget/Gadgetbridge/src/tag/0.94.0/app/src/main/java/nodomain/freeyourgadget/gadgetbridge/service/devices/banglejs/BangleJSDeviceSupport.java#L1500) 发送 notify／notify-，该路径没有发送 notify~。Android 通知移除还受设备 `autoremove_notifications` 设置控制。由此推断重复发布可能产生新 ID，但手机安装包来源、实际操作和本次 ID 尚需现场核对，不能由源码替代真机结论。

最终相关主机 `phone_protocol`／`phone_queue`／`notifications_ui` **3/3** 通过（0.91 秒），包含通知结果观察和原 NOTIFY／REMOVE／REJECT 事件数量断言。Product 官方 SCons 编译退出 0、383 份源码及 29 个产物重哈希匹配；主 BIN 7,712,444 B／`66d5c716…`，最终记录位于隔离工作树 `artifacts/product/20261012-193646-605/result.json`。首次编译期间修订 dump，已重新编译最终源码；dump 在锁内复制静态快照，解锁后输出，避免阻塞 BLE worker。只改 Product 与主机协议测试，UI Demo 不编入该协议／传输源，未新增其编译。锁定 SDK／子模块与工具沿用；有界手机对照见下方，完整联合矩阵继续保留。

同一 CH340 COM5 的三镜像 write_flash --verify 退出 0，记录 `artifacts/flash/product/20261012-193805-270/result.json`。UART 采集打开时 DTR／RTS=false，无自动复位；初次 status 显示未连接、缓存及全部计数为零，show_date／trace dump／ids 没有回执，不能算 RTC 或诊断开关查询成功。当时等待用户常亮与 Gadgetbridge 连接后重新确认，再开启窗口。命令、源码和镜像完整标识见 [精简证据](evidence/2026-10-12/notification-trace.json)。

后续用户确认常亮且连接：19:48:00 连接 generation=1、MTU=131，19:48:01 手机真实校时成功；19:48:26 show_date 与电脑当前 UTC 一致，19:48:27 status 连接／订阅均为 1、缓存和通知／队列计数全零。19:48:28 trace 默认关闭，19:48:51 开启、19:48:52 dump 为 enabled=1／total=0／overwritten=0，ids 查询亦成功。候选提交 `07302bc`。一次空 Value 被采集助手参数校验拒绝，未写入 UART，不是设备命令失败。

第一组被用户报告的“不弹消息窗口”打断；随后澄清为控制中心临时常亮、勿扰开启。源码准入先更新缓存，再按勿扰阻止弹窗；临时常亮本身不在抑制条件内。用户关闭勿扰后确认 C 横幅出现且中心有消息，与既有契约一致，不修固件。探索窗口共 49 条（20 add、0 update、5 remove 命中、24 miss），两个快照的并集覆盖 1–49，32 条环的覆盖计数正常。期间操作未逐条核实且缓存发生未由协议移除解释的下降，不能作受控 J4 结论；解析／队列计数均无错误。

19:55:29 重开窗口，基线缓存 0／累计 added=20、updated=0、removed=5。受控 A2 于 19:57:00 收到 `notify id=1791710043`，结果 add／count=1／generation=1／sequence=258；用户确认一张卡。B2 于 19:58:59 收到 `notify id=1791710044`，count=2；聊天撤回于 19:59:36 收到 `notify id=1791710045`，count=3。19:59:58 完整快照只有三条 add，没有 notify~／notify-；用户确认撤回前两卡、撤回后新增提示且 B2 仍可见，两张照片也显示 A2/B2 与撤回提示并存。照片含联系人显示，只保留在忽略的本机 `artifacts/notification-trace/photos/`，不提交正文、标题或原图。

20:00:44 另收到未标注来源／内容的新 notify `1791710046`，独立记录，不强行归入 A2/B2。用户随后只划掉手机通知栏这一组 QQ 通知，并确认三条测试卡都消失。20:01:54 收到旧 ID `1791710042` 的 remove-miss，以及 `1791710043`–`1791710046` 四个命中删除，count 4→0；20:02:47 累计 added=24／updated=0／removed=9，解析／队列计数全零、连接代次仍为 1。新窗口 9 条完整、无覆盖，明确证明这组有效 ID 的协议移除被执行；未知第四条和探索操作不升级成额外应用语义结论。

20:00:27–30 一组息屏查询没有回执，保留为失败采样；19:59:58 的已确认快照和后续唤醒快照用于判断。20:02:44 trace off 回执成功，20:02:48 只读 UTC 为 12:02:49、与当前真实时间一致；20:04:01 采集正常关闭且进程退出，COM5 已释放。本轮结论来自设备接收端元数据与用户观察，Gadgetbridge 源码提供解释；没有采手机 TX／Android 共同日志、核验 APK 来源，不能进一步区分 QQ 重复发布的具体回调，也没有真实同 ID 更新样本。若以后要求同会话合并或聊天撤回自动替换，需手机端提供稳定 ID／原通知关联；这是后续方案，不在本轮按标题或撤回文案删卡。

## 行为

- 内存最多十条消息，最新在前；同 ID 更新并移到前面，收到手机协议 `notify-` 后按 ID 移除。QQ 聊天撤回提示是否产生此操作取决于手机端转发，不能保证仅凭提示删除原消息。列表打开期间更新不会重建正在触摸的行；按下与松开时 ID 不同则取消点击。
- 表盘从顶部下滑进入通知中心，通知列表在顶部时从屏幕底部上滑返回表盘，见[起手范围](#notification-edge-gestures)。点击卡片查看多行详情；列表和详情可竖直滚动。按用户 2026-09-27 Redmi Watch 4 参考图修订：列表内左滑卡片露出右侧垃圾桶，点击后原位删除；详情页只阅读正文。右滑或点移开的正文收起操作区，同时最多展开一条；消息重排后关闭受影响的操作区，按下/松开 ID 不符不删除。列表底部可清空全部。手表删除仅改本地存储，不向手机发送 DISMISS，断连不清空现存列表，不承诺离线补送。
- 亮屏收到消息显示三秒顶部横幅，点击后进入中心。消息临近普通熄屏或处于变暗态时仍获得完整显示时长。
- 息屏且非勿扰时收到消息，先恢复屏幕并等待首帧完成，再显示五秒独立预览。点击预览进入该条详情；上滑或 KEY1 收起并保持亮屏；无操作超时再次关屏。触摸预览会续五秒。
- 自动提醒不导航、不确认退出、不丢组件草稿、不停止前台秒表。明确点击进入通知时复用原退出确认，取消仍留原页面。预览超时保留原息屏时间，普通页面长睡回表盘规则不被重置；草稿和有数据秒表继续按原豁免规则处理。
- 勿扰仍入库，屏幕不亮、没有横幅或预览；控制中心和设置共用真实状态。设置记录 v4 保存勿扰，兼容读取 v1/v2/v3，旧记录默认关闭。连接状态由 BLE 已连接且已订阅共同决定。
- 没有电机，未实现或验证振动；当前 USB 供电，不伪造电池百分比。图标、动画细节和平台通知兼容范围以实际实现为准。

<a id="notification-edge-gestures"></a>
## 2026-12-10 通知中心边缘手势

Product 表盘第 0 页从顶部 40 px（`y=0–39`）开始下滑进入通知中心，按首次按下的坐标判定，复用[控制中心](UI-NAVIGATION.md#control-center-edge-gestures)的起点跟踪。通知列表在顶部时，从屏幕最底部 20 px（`y=430–449`）开始上滑返回表盘。列表视口占用 `y=82–429`，三组通知时第三行、两组通知时「清空全部」可延伸到视口底部，因此退出区从 `y=430` 开始，保留列表滚动、行内左滑删除和按钮操作。KEY1、设置入口、横幅和息屏预览沿用已有行为。

从通知页背景按下时，LVGL 保持原触摸目标，手指跨入列表后仍按原起点识别手势。全量主机 CTest 106/106，日志为本机 `artifacts/notification-edge-host/ctest-final.log`。`notifications_ui` 覆盖中央起手、`y=39/40`、`y=429/430`、两组和三组通知滚动、列表未归顶、行内左滑删除、「清空全部」及 KEY1。`ui_navigation` 和 `settings_ui` 的控制中心回归通过。新通知手势待上板复验。

Product 和 UI Demo 分别用 `Build.ps1 -Example product -Jobs 8` 和 `Build.ps1 -Example ui_demo -Jobs 8` 编译通过。独立工作树通过本机 `artifacts/notification-edge-firmware/` 的脚本副本复用锁定 SDK。已核对源码和产物哈希，构建清单为本机 `artifacts/product/20261210-205139-917/result.json` 与 `artifacts/ui_demo/20261210-205623-212/result.json`。

## PM 与资源边界

B1 启动后允许自动休眠：初始化、亮屏和首帧恢复期间持有应用 idle 请求，屏幕关闭后释放；仍可用 `wf_pm hold` 禁止、`wf_pm allow` 恢复。P1 的最后 hold 是回退实验状态，不是消息亮屏的技术前提。BLE 消息可以先作为后台事件处理，再由非勿扰通知决定是否恢复屏幕。

这不证明整机低电流或续航。已知保存线程仍有 100ms 轮询；PM 计数仅反映 SDK 路径，真实驻留与各电源轨电流另测。无 UART AON 唤醒时，深睡期间串口命令可能无响应，先 KEY1 唤醒再诊断。

消息快照在 BLE 互斥锁下复制，LVGL 仅在 UI 主线程访问。快照放静态区，避免约 20KB 结构压入 8KB main 栈。通知列表与详情在 shell 生命周期内各保留一个实例。

通知字体与静态UI字库独立，来自锁定SDK的Noto Sans SC，遵守OFL并改名WristFlow Messages。2026-10-27按用户决定改为《通用规范汉字表》一、二级6500汉字＋674个英文／数字／标点／符号，共7174码点，含3个BMP外二级字；不保证全部繁体、生僻人名或emoji。官方Editor仍生成22px、2bpp、plain内嵌字体，未开启RLE，行高31px／单行至少34px及`LV_FONT_FMT_TXT_LARGE`保留，不手改生成字体。范围外字符使用既有placeholder，协议／保存正文不改。原29,598码点广覆盖字体作为历史容量对照；许可、来源、生成方法与验证边界见[字体说明](../ui/xml/fonts/README.md)和[容量记录](FLASH-CAPACITY.md)。

## 构建与验证进度

工作树 `C:/Users/13984/.codex/worktrees/ble-first-link/wristflow`，分支 `codex/notification-ui`，基于 P1 `abebc850e2a337c0f0496420fd3ea18402837ab8`；原目录用户改动保留。SDK/子模块未修改。

首轮编译因大字体超过 20bit bitmap 索引失败；启用 `LV_FONT_FMT_TXT_LARGE` 修复。字体裁切实验发现 U+3031/U+3032 将行高抬到 43px，移除这两个非目标字符后降为 31px。主机手势样本初版每点重复两次采样使速度衰减、无法触发下滑；改用与既有指针测试相同的 16ms 采样。新增字体检查发现源字体没有 U+FFFD，覆盖测试按实际支持的中文/标点/方框执行，不宣称缺失字符已可用。

本机验证命令：

```text
cmake --build artifacts/host-pm --parallel 6
ctest --test-dir artifacts/host-pm --output-on-failure
pwsh -NoProfile -ExecutionPolicy Bypass -File artifacts/build-isolated.ps1 -Example product
pwsh -NoProfile -ExecutionPolicy Bypass -File artifacts/build-isolated.ps1 -Example ui_demo
```

18:25/18:29 行为源码对应的 15/15 主机测试、Product/UI Demo 构建及产物校验通过，286/276 个工程源哈希匹配。最后仅修正确认图标颜色后，官方 Editor 完整导出成功，`ctest --test-dir artifacts/host-pm -R 'notifications_ui|settings_ui|component_editor' --output-on-failure` 的 3/3 相关测试通过；主机构建及两目标增量编译均退出 0。最终 Product 记录为 `artifacts/product/20260927-185359-910/result.json`，主 BIN 7,427,492 B（SHA-256 `a82054629fdd649d18ae953d04ee660b8c91dbda87da159bb37b22d025b4cc14`）；UI Demo 记录为 `artifacts/ui_demo/20260927-185521-800/result.json`，主 BIN 7,236,968 B（`ee8ef81085bff8a6d4fb23f7a44979e694f0253d4e15fc2df8578f617f330724`）。两目标最终 286/276 个源文件、29/22 个产物的哈希与大小均匹配。

精简本机记录在本工作树忽略目录 `artifacts/notification-validation/final-build-verification.json`，日志为 `host-test-release.log`、`product-build-release.log`、`demo-build-release.log`、`editor-final.txt`，实际 LVGL 截图为同目录 `notify_*.png`。SDK/LVGL/newlib/链接器和已有类型范围警告未抑制。主机测试覆盖三秒横幅、五秒预览、同 ID 更新、撤回、本地删除/清空、勿扰、秒表与草稿确认/取消、十条滚动、长标题/正文、长睡计时、上滑收起及设置返回路径。官方 Editor 2.0.1 Community 完整重建明确报告 `Project compiled successfully`，运行 LVGL 9.4.0；最终草稿确认截图已核对白色按钮图标。

## 真机有界实验与剩余验证

最终官方导出、源码及镜像核对已完成。2026-09-27 19:08 在 COM5（CH340、VID:PID=1A86:7523、LOCATION=1-1.1）独立写入并 verify，sftool 退出 0。在 `apps/product/project/build_sf32lb52-lchspi-ulp_hcpu` 执行：

```text
D:/MY_Desk/project/wristflow/.tools/sifli/tools/sftool/0.2.5/sftool.exe -p COM5 -c SF32LB52 -m nor -b 500000 --connect-attempts 3 --after soft_reset write_flash --verify bootloader/bootloader.bin@0x12010000 main.bin@0x12020000 ftab/ftab.bin@0x12000000
```

三镜像与官方 `sftool_param.json` 一致，未写 settings 分区。第一次启动命令因日志重定向目录写错在 shell 层退出 1，未运行 sftool；改用工作树内绝对日志路径后烧录成功，日志留于 `artifacts/notification-validation/flash-notify-b1.log`。随后单一串口助手 `artifacts/ble-validation/serial_pm.py notify-b1` 受控 RTS 复位并采集；19:08:21 恢复布局 generation=26/pages=3、brightness=47、face=diffusion，19:08:22 报告 `Notify B1`，19:08:32 自动关屏。启动时 `allow=1`。原始串口留在本机，不提交私聊或 SDK 绑定材料。

首组真机结果：19:10:15 手机连接，MTU=131 并校时。19:10:30.778 收到通知并报告 `wake event=notification`，此前 PM enter/exit 均为 2027；19:10:31.081 屏幕恢复，19:10:35.825 再次关闭。用户确认中文预览自动显示、约五秒后熄屏。19:11:10 KEY1 唤醒时 PM enter/exit 均增至 2530，证明预览结束后继续走 SDK 休眠路径；计数不是精确硬件驻留或电流测量。用户随后确认通知中心/中文详情显示和触摸正常、详情删除后手表记录移除且手机 QQ 通知仍在；19:11:57 状态为 connected=1、subscribed=1、messages=0、added=1，rejected/unknown/dropped 均为零。[精简证据](evidence/2026-09-27/notification-b1.json) 持续更新。

用户进一步确认亮屏横幅正常、点击后进入通知中心。勿扰开启后，19:14:38 设置保存返回 0，19:15:00 息屏，19:15:04 新通知入库，没有消息亮屏事件，直到 19:15:09 KEY1 才唤醒；用户确认保持黑屏且通知中心有新消息。上述硬件结果对应主 BIN `a8205462…4cc14`。

随后用户要求按 Redmi Watch 4 改为列表内左滑露出垃圾桶，不沿用初版的删除交互验收。官方 GUI 于 19:20 导出、19:21 完整预览构建完成；主机新增左滑、右滑收回、原位删除、纵向滚动不误删、仅一条展开，以及按住删除时收到新消息不误删的指针测试通过。首轮发现 START 吸附将垃圾桶对齐列表左侧，改为 END 后确认按钮停在右侧；两轮测试日志保留于 `artifacts/notification-validation/swipe-host-test*.log`，实际截图为 `notify_swipe_delete.png` 与 `notify_after_delete.png`。

左滑修正版 Product/UI Demo 编译均退出 0，记录分别为 `artifacts/product/20260927-192846-133/result.json` 与 `artifacts/ui_demo/20260927-192941-334/result.json`；286/276 个源文件及 29/22 个产物哈希、大小逐项匹配，SDK 与子模块符合锁且干净。Product 主 BIN 7,427,628 B、SHA-256 `4467ed89773aecb7584e660a20a3b310246c26df1925b9874e4cebe99611ca75`；UI Demo 主 BIN 7,237,096 B、`e5a042c2837c477b0b2f5eb9fb43dd0496ae569f4bd27562f90439f7c891b331`。[修正版精简证据](evidence/2026-09-27/notification-swipe.json) 与初版硬件证据分开。

左滑修正版三镜像使用上述独立命令写入，verify 退出 0，日志 `artifacts/notification-validation/flash-notify-swipe.log`。旧串口助手已正常关闭，随后 `serial_pm.py notify-swipe` 单独采集；19:39:32 恢复相同的布局、亮度、表盘，19:39:34 启动 B1，19:39:44 自动息屏。用户确认左滑露出/右滑收回垃圾桶和原位删除顺手、另一条消息与手机通知仍在、勿扰跨烧录/重启保留。19:40:42 手机连接、MTU=131 并校时；19:40:50 息屏后收到两条通知均未亮屏，19:41:05 KEY1 才恢复。关闭勿扰后，19:42:58 保存成功，19:43:13.566 通知唤醒、19:43:13.875 亮屏、19:43:18.641 再熄屏；19:43:21.024 KEY1 唤醒时 PM enter/exit 由 1503 增至 1537，用户确认预览、再熄屏、KEY1 与触摸正常。最终保持息屏自动 PM、勿扰关闭，不保留 hold。初版串口末尾出现一次未支持的协议事件 `event=5`，保留未覆盖的 Gadgetbridge 消息类型边界，不能宣称全协议兼容。

30–60 分钟运行、十轮导航、十轮熄屏唤醒与五次断开/连接继续作为后置联合验收线；P1 五轮不能替代新固件联合验收。尚未取得 B1 完整交互证据，不宣称通知 UI、休眠电流或续航全部通过。

提交检查：变更的中文文件均为有效 UTF-8、八个 XML 格式良好、文档相对链接存在。暂存后 `git diff --cached --check` 仅报告官方新增的五个 `*_gen.c` 末尾空行；保留原始导出内容，非生成文件按默认规则检查通过，生成文件使用单次 `git -c core.whitespace=-blank-at-eof diff --cached --check` 检查通过，未修改仓库配置或 SDK。此格式例外不作为新的功能测试结果。

<a id="phone-forwarding-ui-round-20261210"></a>
## 12/10 整轮 UI：手机转发排查

12/09 UI 第 3 批候选 `2026120902` 的原回执保留在主工作树的 `artifacts/ui-batch3/ble-query-1/report.json`、`uart.bin`。`connected=1 subscribed=1 generation=1 messages=0`，通知 `added=0 updated=0 removed=0 rejected=0 unknown=0`，队列 `dropped=0 gaps=0 stale=0`，有已知接收时间的天气和 AQI 56。它证明查询时连接/订阅和某次天气接收有效，未见进入通知计数的帧；不是当时的 BLE 抓包，不能反证未入解析路径的字节。红米手表收到，不证明 WristFlow 所用的 Gadgetbridge 实例获得或转发了同一条通知。该段 UI 差异没有修改通知解析器、传送队列或手机扩展。仓库的 [Gadgetbridge 补丁](../integrations/gadgetbridge/README.md)只在原发送位置添加元数据，不拥有 Android 通知权限、应用过滤或监听服务；尚无证据支持修改固件解析或手机补丁。

由操作者在手机上按顺序进行，不需重装、清数据或解除配对：

1. 打开**实际连接 WristFlow 的** Gadgetbridge（可能是独立包「WristFlow 测试版」，不是原版或红米 App），设备页确认已连 `Bangle.js WristFlow`。查看 Android「通知使用权／设备与应用通知」中此应用已获准读取通知；这不是允许该 App 自己发通知的普通开关。若显示已开但监听没回调，经操作者同意后只对这个包关闭再开启通知使用权，重新打开应用并确认已连。
2. 在该实例的通知设置检查应用名单实际是允许还是排除模式；把一个普通测试 App 和故障来源 App 放行。排除来源 App 对对应会话静音、弹出受抑制、设备端转发禁用或手机免打扰等变量；先让测试消息产生一条可在 Android 通知栏亲眼看到的**新**通知，不重用旧通知或仅在聊天界面查看。
3. 前台已连时先发一条；然后锁手机、让应用进入后台再发第二条。若只前台通过，查 Android 后台限制／电池优化及厂商自启动限制，仅调整该实例并复测。记录 Android、Gadgetbridge 版本和测试结果，不收集消息正文。
4. 获授权后由主会话在相同连接代次取两份 `wf_ble status`（发送前后）；必要时按上文短时启用 `wf_ble trace on`，随后 `dump`、`off`。若仍为零，在手机本地日志对照监听收到与真正 `onNotification` TX（测试版 `WF_META notify` 仅证明执行到扩展，不证明 GATT 已发出）。只保存时间、类型、ID 和计数，勿提交原始手机日志。无监听回调优先查权限／服务；有回调无 TX 查过滤和目标设备；有 TX 表端仍全零，补同窗 GATT 写入结果／队列后再查 BLE 或分帧；`rejected` 增量转向帧解析，`added` 增量但没提示转向表端勿扰／显示，不能混作同一故障。
