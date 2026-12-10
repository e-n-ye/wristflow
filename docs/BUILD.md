# 可复现构建基线

## 2026-11-18 原黄山派有线首装工具

用仓库的 Windows Python 运行 `scripts/ota_first_install.py prepare --first <第一份原机 NOR> --second <第二份原机 NOR> --out <新目录>`。该步骤核对已登记的接收器和 boot，生成三个对齐至 4 KiB 的初装文件。主机执行程序另用 `scripts/ota_first_install.py build` 构建，参数指定 Rust 1.90.0 的 cargo、GNU 编译器及现有离线 cargo 缓存和目标目录。构建使用锁定的 sftool-lib，先运行主机测试，再冻结 Release 程序、源码和 SDK lock。两步均可离线执行。现场操作台会复核构建和包的摘要。[命令、产物及设备验收](evidence/2026-11-18/ota-first-install.json)

认证 boot 的早期启动诊断可通过 `pwsh -File scripts/Build-Ota-Boot.ps1 -ReceiverResult <接收器 result.json> -TraceStartup -EvidenceDir <新目录>` 单独构建。产物的 `elf-check.json` 记录与接收器摘要绑定的四字标签和 FTAB 余量。使用 `python -B scripts/ota_probe_package.py parse-startup --manifest <elf-check.json> --uart <原始捕获> --output <新 JSON>` 解码 PA19／1 Mbaud 的发射帧。没有匹配帧或遇到坏帧时退出码非零，已验证的前缀保存在输出中。普通 boot 原样重建与首装二进制逐字节相同。[软件构建及现场证据](evidence/2026-11-18/ota-first-install-device.json)

普通 A 诊断在 `hw_preinit0` 的第一处项目操作发出 `P`。冻结追踪镜像 58,048 字节，原 FTAB 余 448 字节。用 `scripts/ota_trace_a_window.py simulate --authorize simulation --build <主机构建 result.json> --trace-build <追踪构建目录> --ordinary-bundle <首装包目录> --fixture <原机备份> --before-fixture <存有同名快照的目录>/before-uart.bin --out <新目录>` 离线演练三处写入和独立恢复。用主机 C 测试 `ota_release --ordinary-a <模拟 NOR>` 重放同地址的登记、完整 A 正文、启动记录和向量计划。实机运行另需现场许可。[产物、回放与真机差异](evidence/2026-11-18/ota-ordinary-a-trace.json)

新版 `-TraceStartup` 使用第二版串口标签，在完整摘要的 8 个小端字收齐后才解码该摘要。构建后用 `ota_release_trace --ordinary-a <模拟 NOR>` 回放实际登记、完整原 A 和分块故障，普通版沿用 `ota_release`。新的诊断 boot 为 58,360 字节，原 FTAB 余 136 字节。[构建与真机结果](evidence/2026-11-18/ota-a-hash-diagnosis.json)

用 `Build-Ota-Boot.ps1 -HashResumeProbe -ReceiverResult <原登记接收器 result.json> -EvidenceDir <新目录>` 构建第三版有界 HASH 对照。它比较七组短输入，在完整原 A 通过后仍独立验签并核对 CPU 摘要。诊断编译配置省去未使用的 SHA-512 分派。正式镜像使用固定的 32 位状态写入方式。新版首装 `prepare` 自动选择已冻结的修正镜像；主机回放可用 `ota_release_trace --ordinary-a <模拟 NOR> 0x1286c44c` 核实新版登记地址。[版本及实测边界](evidence/2026-11-18/ota-hash-resume.json)

## 带表端显示的 Android 接收器

在官方 LVGL Pro Editor 打开 [ui/ota_receiver](../ui/ota_receiver/)，用 **Export Code and Recompile** 同步生成 C 和字形。修改字形范围后，先执行 `uv run --offline --with fonttools==4.60.1 --no-project python scripts/Generate-Ui-Assets.py --ota-fonts-only`。接收器字库沿用 [Noto 子集许可](../ui/xml/fonts/OFL.txt) 和 [Font Awesome 子集许可](../ui/xml/fonts/ICONS-LICENSE.txt)。

用 `pwsh -File scripts/Build-Ota-Loader.ps1 -AndroidReceiver` 构建 512 KiB 接收器。将该次冻结的 `result.json` 传给 `pwsh -File scripts/Build-Ota-Boot.ps1 -ReceiverResult <result.json>`。两条命令只构建和检查。普通 Product 用 `Build.ps1 -Example product` 构建，签名包沿用下方发布入口。接收器的默认无参数构建仍用于只读探针。

配套镜像用 `ota_display_pair.py prepare` 绑定上述两个冻结构建和 06 的稳定 B 模型。用 `simulate --action install-display-pair` 模拟交换。恢复模拟使用 `--action restore-display-pair`、`--prior <交换窗口>` 和交换后的 `--fixture <simulated-nor.bin>`。两次模拟均显式指定 `--authorize simulation` 及新的输出目录。正式步骤和范围见 [OTA 容量及配套验证](OTA-PREPARATION.md#ota-display-budget-20261120)。

## 2026-11-18 Android 接收 loader

`pwsh -File scripts/Build-Ota-Loader.ps1 -AndroidReceiver` 显式构建有线初装使用的 receiver，使用 SDK AddLCPU、板载 BLE Serial、片上 CRC／SHA 和已登记公钥。检查 384 KiB 链接上限、PSRAM 缓冲、独立安装和 journal 符号，排除旧安装器、自动充电和持久 BLE 数据库初始化。省略参数继续构建只读 probe。构建不连接设备。[容量与回归](evidence/2026-11-18/ota-android-receiver.json)

在装有 Bleak 3.0.2 的 Windows Python 环境中，用 `python -B scripts/ota_receiver_scan.py --seconds 180 --out <新文件.jsonl>` 观察首装后的空口。保持手机断开，从接收器复位前开始主动扫描。原始记录分别保留扫描响应中的完整名称 `WristFlow OTA` 和主广告中的 128 位服务 UUID，按同一蓝牙地址核对。用串口的 `advertising=0` 和空闲返回日志核对事件顺序，再核原 Product 的启动日志和广播。

已首装的原 A 可用 `ota_first_window.py simulate --action enter-receiver --authorize simulation` 演练第一次手机验收。传入该版本的 `--build`、`--bundle`、已发手机的 `--phone-zip`、首装后的整片读回 `--nor-fixture`、原应用的 `--before-fixture` 和 `--after-fixture`（各自的原始 UART 文件）及新的 `--out` 目录。现场单独确认后，沿用首装工具的固定只读入口和稳定 A 校验。此入口读取 256 个 64 KiB 块，有线 Flash 写入数为零。协作页提示收到广播后，手机连接 `WristFlow OTA`，点 `NOR DFU → OFFLINE` 并选择 `01-bad-board.bin`。选好即开始发送。查看手机结果、板端 START 和第一份 DATA 的应答，再核空闲返回与原表盘。仅收到广播或回到原程序不足以证明手机已传包。[SDK 手机操作图](../vendor/SiFli-SDK/example/ble/peripheral_with_ota/README.md#手机使用)

排查手机服务发现错误 102 时，用同一控制台的 `--action inspect-receiver`。离线演练沿用 `--build`、`--bundle`、`--nor-fixture`、应用前后态样本和新输出目录。该模式依据正式首装时封存的读回、整片救援备份及独立 B 备份，在原 COM5 上只核对 11 段、共 499,712 字节。现场单独授权后，使用安装了 pyserial 及 Bleak 3.0.2 的 Windows Python。板端报告广播成功后，控制台调用 `ota_receiver_scan.py --gatt-from <首装空中记录> --seconds 6 --out <新 JSONL>`。同时匹配封存地址、本次扫描的完整名称和服务 UUID 后，Windows 做一次未缓存的 GATT 枚举。结果保存服务、特征、属性和描述符，设备端继续空闲返回。手机在该窗保持断开。[关键区与对时实测](OTA-PREPARATION.md#gatt-discovery-20261119)

从已装组合切换到独立地址版本，用 `ota_first_install.py prepare --identity-pair` 准备配对镜像，其余准备参数沿用首装。控制台 `ota_first_window.py simulate --action install-identity --authorize simulation` 使用该包、同版主机、现有 NOR 与应用快照及已发手机的 `--phone-zip`。它先核 11 段关键区，再按接收器、boot 顺序写入，分块立即读回并重读整对。恢复演练使用 `--action restore-identity --prior <切换窗口>`，由旧 boot、旧接收器及同窗扩展页重建原组合。已换好后的只读入口为 `--action enter-identity`。三个动作仅接受各自的镜像、前态和授权范围。[候选镜像与地址契约](OTA-PREPARATION.md#receiver-identity-20261119)

独立地址接收器已装好后，使用 `--action enter-identity --phone-file 02-bad-address.bin` 验收固定链接地址。控制台核对已分发 ZIP 中该成员的长度和 SHA-256，重启后对照首次接收器启动的地址，匹配后才提示手机选包。用 `ota_release --android-wrong-address <解压的 02 文件>` 可在主机回放同一文件，核实首份 DATA 在清单哈希之前被拒绝。01 与 02 的串口应答相同，现场结果需绑定操作者实际选择的文件。

验收发布签名时，同一入口传入 `--phone-file 03-bad-signature.bin`。用 `ota_release_trace --android-wrong-signature <解压的 03 文件>` 回放首包，可看到公钥解析成功、RSA 验签返回错误。将 03 与同一 ZIP 的 06 比较，核对两者的清单、正文和各自的包装 CRC，才能把相同的首包拒绝应答归因于签名。

用 `ota_release_trace --android-signature-then-body <解压的 03 文件> <解压的 04 文件>` 测试同一接收器实例的下一次 START。回放验证 03 清除会话、04 逐块回执及完整正文校验，最后统计安装调用。[原包对照与回放结果](evidence/2026-11-19/ota-signature-window.json)

合窗控制台用 `ota_first_window.py simulate --action enter-identity --signature-then-body --authorize simulation` 演练。传入支持合窗的主机构建、已装接收器的配套镜像、手机 ZIP、模拟 NOR 和原表盘前后 UART。真机只读进入一次接收器，操作者授权后传入 `--phone-adb <adb.exe>`，只采集这部 USB 手机上的 SIFLI BLE 连接和 DFU 回执行。手机可提前停在扫描列表。03 的两端回执对齐后，协作页才显示 04 的选包提示。有效传输窗口为 24 分钟，04 须在前 6 分钟内开始，之后另有 3 分钟等空闲返回。回到原 A 后分别登记两次选包，统一核一次运行记录。

04 的两端证据按同一传输会话核对。有累计 DATA 应答时，核最后完成数 1,482。实测 Android DFU 1.1.38 会省略成功 DATA 行，此时记录实际看到的 `pro100`、手机发出 END 并收到 END 应答，以及表端 END 返回的错误码。SDK 的通用退出码不能单独判定安装结果。[原始回执及验收边界](evidence/2026-11-19/ota-paired-device.json)

## 2026-11-18 发布签名和只读 loader

普通 boot 的启动记录 DMA 收尾使用上述板型对应的官方 MPI2 DMA 句柄。构建时传入已装接收器的 `-ReceiverResult`；历史阶段追踪构建保留原诊断行为。用 `ota_first_window.py simulate --action test-fixed-rollback` 指定 `--candidate-boot`、手机 ZIP、关键区基线的模拟 NOR、模拟启动串口和应用快照。自动回滚的运行证据齐全后，用 `inspect-fixed-rollback --trial-window <同次入口目录>` 只读核对启动记录及 B 的实际擦写页，并再次启动原 A。独立恢复仍用 `restore-journal-dma --prior <同次入口目录>`。[候选构建和演练](evidence/2026-11-19/ota-05-dma-finished.json)

用 `scripts/Build-Ota-Boot.ps1 -TraceJournalDma -ReceiverResult <已装接收器的result.json> -EvidenceDir <新目录>` 构建第 5 版诊断 boot。串口 w、y 两帧分别保存同一次 128 字节启动记录写入前、返回后的 DMA1 CCR2、CNDTR2、CSELR1 以及 MPI2 CR、SR。w 的 detail 为物理地址，y 的 detail 为写入返回值。两次采样均在发送 w 之前完成。

关键区演练用 `ota_first_window.py simulate --action trace-journal-dma` 指定第 5 版 BIN、模拟串口、手机 ZIP 和正常表盘前态；恢复用 `--action restore-journal-dma --prior <同次诊断目录>`。两段均复用上轮恢复后的 16 MiB 基线。实机串口日志、两份启动记录和逐块读回保存在各自窗口目录。恢复结果只涵盖实际读回的关键区。[范围与模拟证据](evidence/2026-11-19/ota-05-journal-dma.json)

诊断 05 提交后黑屏时，使用 `scripts/Build-Ota-Boot.ps1 -TraceHandoff -ReceiverResult <在机接收器的result.json> -EvidenceDir <新目录>`。用 `python scripts/ota_probe_package.py parse-startup --manifest <新目录>/elf-check.json --uart <原始串口捕获> --output <解码.json>` 读取第 4 版阶段帧。每次启动按顺序看 G（记录代）、p（状态）、V（目标），若为试启动还会出现 W。O 帧在所有权检查前，M 在应用映射前，m 带映射后的实际复位向量，T 表示两个向量均已核对。四帧均附三只映射寄存器、LCPU PMR、EXTDMA CCR 和两个 DMA 控制器的启用通道掩码。T 由 boot 发出；判断 Product 已执行还需要后续 Product 证据。

该诊断窗口复用 `ota_first_window.py`。先用 `simulate --action trace-trial-b`，给出已装独立地址组合、手机 ZIP、`--trace-boot` 冻结 BIN 和 `--startup-fixture` 模拟串口。控制台在全片和原 B 归档后写入并核回诊断 boot，保存 05 提交后的帧。恢复用 `simulate --action restore-handoff-b --prior <同次诊断窗口>`，保留故障现场的用户区，先核回稳定 A 记录，再恢复另一份记录、原 B 的正文页和槽尾，最后恢复普通 boot 并核对整片。两段各用新输出目录。实机模式没有模拟串口参数，写表和恢复需要现场授权。[构建与演练证据](evidence/2026-11-19/ota-05-handoff-window.json)

05 的两段观察共用 `ota_first_window.py`、独立地址接收器镜像和手机 ZIP。先用 `simulate --action enter-trial-b --authorize simulation` 验证整片前态及独立原 B 备份。再用 `simulate --action inspect-trial-b --trial-window <第一段目录> --authorize simulation` 检查回滚后的整片样本。两段分别使用新的输出目录和对应的 NOR、应用 UART 样本。实机必须先在第一段持续监听中观察到 05 的安装提交、B 执行和原 A 自动返回，才能进入第二段。第二段只读检查两份日志、完整物理 B、其余固件区并启动稳定 A。[镜像标记及预期读回](evidence/2026-11-19/ota-05-observation.json)

05 的有线救援由 `scripts/ota_first_window.py simulate --action restore-trial-b --authorize simulation` 演练。传入对应的主机构建、独立地址组合的 `--bundle`、首次正式安装的 `--prior`、待恢复的模拟 NOR、原程序返回快照样本和新输出目录。工具要求当前 boot、接收器、原 A 与受保护区段符合本机参考。先恢复并读回稳定 A 记录，再清另一份记录，最后恢复 B 正文所占擦除页和槽尾。启动原程序前比较整片。实机救援需要另行授权。[范围、备份和版本](evidence/2026-11-19/ota-05-rescue.json)

首次授权建钥使用 `pwsh -File scripts/Ota-ReleaseKey.ps1 -Mode Provision`；有公钥而本机缺对应私钥时会拒绝重新生成。日常发布先用 `scripts/Build.ps1 -Example product -ProductProfile release` 构建，再运行项目 Python 的 `scripts/ota_release.py --build-result <该次 Product 的 result.json> --release <正整数> --out-dir <新目录>`，生成可供 Android 选取的 `offline_install.bin`。私钥由 Windows CNG 签名接口使用，打包采用锁定 SDK 的 `imgtoolv37.exe`。

目标构建沿用 `pwsh -File scripts/Build-Ota-Loader.ps1`，核对签名验证符号及候选区域。主机 `ota_release` CTest 校验同一 loader 代码及 SDK RSA 实现，另可向该测试程序传入打包目录的 `packer/hcpu.bin` 验证实际签名正文。本轮未部署此 loader。[构建与包指纹](evidence/2026-11-18/ota-signed-release.json)

## 2026-11-18 B 执行及有线救援的固定串口速率

从 `550ce0c` 构建主机工具 `3db1878`，复用 `ota_stub_build.py --b-execute`、Rust 1.90.0／GNU 和锁定的官方 RAM stub。执行包为本机 `artifacts/ota-b-usb-20261118-b-execute-001/result.json`，同次冻结 observer 与 sector。三个 Rust 测试目标分别 9、8、10 项通过，Release 成功，三份构建绑定下全部 OTA Python 回归 191 项通过（442.483 秒）。目标沿用原 006 已验证的 boot／探针和原 CycleLog 固件。故障模拟覆盖初始切速、候选启动前切回 1M、二次入口 D0 及切速失败时保留已发生的写入。实际构建指纹和设备结果见[证据](evidence/2026-11-18/ota-b-usb-execution.json)。

## 2026-11-11 接收诊断D0边界修正包

冻结`ota-boot-receive-exit-build-20261111-001`及同次Release的sector／execute companion；原Rust1.90／GNU、库／SDK锁／stub不变。仅boot接收诊断在两次DAP Exit后精确消费8B D0，再发送下一命令，修复真实D0／D1／D2错配的载荷前停止；receive-diagnostic模拟器补真实Exit回包。原缺字根因与速率因果仍未知，本轮500K入口被应用前态坏流阻断。源码、构建及回归版本见[本轮证据](evidence/2026-11-11/ota-boot-receive-rate-device.json)，原因及范围见[专题](OTA-PREPARATION.md#boot-receive-exit-boundary-20261111)。旧rate002原件保留，不再用于新诊断；未改B执行接收路径或目标固件。

## 2026-11-11 原boot64KiB接收速率诊断包

沿用`ota_stub_build.py`的Rust1.90／GNU入口，冻结`ota-boot-receive-rate-build-20261111-002`及同次Release的sector／execute companion。只读observer显式增加`--boot-receive-baud 1000000|500000`，与`--ftab-only`／`--geometry-only`互斥；每窗先1M原stub，500K仅经原官方载荷前握手切换。固定64KiB最多三份、首错即停和原生状态／独立原流验证见[合同](OTA-PREPARATION.md#boot-receive-rate-20261111)。该参数不适用于B安装入口，构建及模拟不授权设备；命令、源码、EXE与测试见[软件证据](evidence/2026-11-11/ota-boot-receive-rate-software.json)。原库、Cargo.lock、SDK锁及目标固件保持。

## 2026-11-11 B执行FTAB启动元数据守卫

沿用`ota_stub_build.py --b-execute`及Rust1.90／GNU入口，冻结`ota-b-metadata-guard-build-20261111-001`和同次Release的observer／sector companion。首个FTAB只读比较覆盖原11288B表，固定请求改为12288B；安装／显式恢复、boot／B镜像及所有写入范围不变。新增后部boot长度／running指针变更的四组合故障验证；Rust测试／Release及全量OTA结果、源码和EXE哈希见[软件证据](evidence/2026-11-11/ota-b-ftab-metadata-guard.json)。无Cargo.lock、SDK锁、公共Build.ps1或目标固件改动；[准入修正依据](OTA-PREPARATION.md#b-ftab-metadata-guard-20261111)不属于串口短收根因修复。

## 2026-11-11 FTAB单次接收完整性主机包

沿用`ota_stub_build.py`的Rust1.90／GNU入口，冻结只读observer的`002`及同一次Release链接的扇区／执行companion。新增`src/ftab.rs`及其源绑定；Cargo.lock只把已锁定的`winapi0.3.9`列为直接依赖，供Windows原生错误位查询，不升级包版本、原sftool库或SDK。Rust三binary9／8／9项及Release、OTA Python183/183通过；完整命令、哈希和验证版本见[证据](evidence/2026-11-11/ota-ftab-receive-software.json)。没有目标固件构建或设备操作。

`ota_stub_observe.py simulate|capture --ftab-only`与`--geometry-only`互斥；总窗300秒、stub≤60秒、人工关口各≤60秒，仍由原Console／Journal、PortLease和Windows Job持有。只读FTAB4096B一次，原库长度／CRC、原字节及独立原流复核共同准入。新计划的实际设备范围、驱动状态含义与失败返回见[有限合同](OTA-PREPARATION.md#ftab-receive-check-20261111)；capture仍须当次授权，不由构建或模拟启动。

## 2026-11-10 固定B启动与顺序恢复主机包

`ota_stub_build.py`沿用下方Rust1.90／GNU命令，加`--b-execute`冻结独立`wristflow-ota-b-execute.exe`／`kind=ota-b-execute`。不加仍冻结只读observer，`--b-sector`仍只冻结原B扇区writer；两个写入选项互斥。三套Rust测试及Release都在同一锁定工程完成，原库／Cargo.lock／SDK锁／原stub不变，构建不打开串口或构建固件。最终包、两个回归companion及所有测试版本见[执行包证据](evidence/2026-11-10/ota-b-execution-package.json)。

设置`WRISTFLOW_B_EXECUTE_BUILD`、`WRISTFLOW_B_SECTOR_BUILD`和`WRISTFLOW_STUB_OBSERVER_BUILD`为该证据中的冻结`result.json`，执行SDK Python `-B -X utf8 -m unittest discover -s tests -p 'test_ota*.py' -v`。复用006目标固件的冻结ELF／BIN与源码快照；工作树仅LF／CRLF差异按完整UTF-8正文比对并分别记录原字节与当前输入，不重新构建或覆盖原固件。实际准入、恢复范围和硬件未知见[专题](OTA-PREPARATION.md#b-execution-package-20261110)。

## 2026-11-10 固定B首4KiB主机执行包

以下保留PR215交付时两binary的版本快照；新三binary构建及当前冻结来源以上节为准。

沿用`ota_stub_build.py`的同一锁定Rust1.90／GNU命令，显式加`--b-sector`时仅冻结独立`wristflow-ota-b-sector.exe`及`kind=ota-b-sector/flash_write_entry=true`结果；不加时仍冻结只读observer并标`flash_write_entry=false`。两个Cargo bin共用同一原库／锁／原stub，构建都执行两套Rust测试及Release，不打开串口或构建目标固件。只读入口不会因为写入程序同时被编译而获得写入参数。

最终本机写入包`artifacts/ota-b-sector-build-20261110-004`及只读包`ota-b-sector-observer-build-20261110-002`均已构建。设置`WRISTFLOW_B_SECTOR_BUILD=<写入包result.json>`、`WRISTFLOW_STUB_OBSERVER_BUILD=<只读包result.json>`后运行SDK Python `-B -X utf8 -m unittest discover -s tests -p 'test_ota*.py' -v`。输入、精确EXE／源码、测试日志和旧失败保留在[执行包证据](evidence/2026-11-10/ota-b-sector-package.json)，结果及设备准入见[专题](OTA-PREPARATION.md#b-sector-package-20261110)。SDK／Product／boot／UI Demo固件未改、无设备动作。

## 2026-11-10 原版stub主机观测入口

`python scripts/ota_stub_build.py --out <全新归档目录> --cargo <cargo.exe> --cargo-home <项目工具缓存> --target-dir <主机构建目录> --cc <GNU主机gcc.exe>`只构建主机EXE：固定原`sftool-lib`提交及Cargo.lock、显式`x86_64-pc-windows-gnu`，Rust测试／Release成功后重核源码并冻结产物。不打开串口，不构建／刷写固件，不改变SDK锁或系统PATH。

首包`artifacts/ota-stub-observer-build-20261109-005`由固定官方Rust1.90.0组件构建，Rust4项及OTA Python138/138通过；该包用于11/10实际观测，原[软件证据](evidence/2026-11-10/ota-stub-observer-software.json)保留。初次锁解析、下载、主机DLL搜索顺序、模拟空行及测试目录冲突修正均有日志。

接收记录缓冲修正包为`artifacts/ota-stub-observer-build-20261110-001`，沿用上述构建命令及工具版本，Rust7/7和Release通过；设置`WRISTFLOW_STUB_OBSERVER_BUILD=<该包result.json>`后运行SDK Python `-B -X utf8 -m unittest discover -s tests -p 'test_ota*.py' -v`，140/140、125.580秒通过，含完整16MiB的1／31B分片双读及少152B仍拒收。新包没有设备动作，不声称修复实机丢字根因。新主机依赖与原SDK／ARM工具链分开；无Product／boot／UI Demo复构建、SDK锁或依赖变更。[新软件证据](evidence/2026-11-10/ota-stub-buffered-software.json)与[现场结果](evidence/2026-11-10/ota-stub-observer-device.json)分开，具体边界见[OTA接收修正](OTA-PREPARATION.md#stub-buffered-20261110)，活动仍回STATUS。

固定RAM短窗包为`artifacts/ota-stub-geometry-build-20261110-002`，同一构建入口／工具链完成Rust8/8及Release；新增`src/geometry.rs`纳入源码绑定。`WRISTFLOW_STUB_OBSERVER_BUILD=<该包result.json>`下同一OTA Python命令145/145、134.930秒通过。`ota_stub_observe.py simulate|capture --geometry-only`选择固定RAM计划；总窗300秒、stub60秒、人工确认各60秒，无NOR请求。首次142项回归的一次Windows请求文件拒绝访问及中断日志保留；现有原子发布保持，只为PermissionError增加250ms有界只读重试。没有新增固件构建或设备操作。[短窗合同](OTA-PREPARATION.md#stub-geometry-20261110)／[软件证据](evidence/2026-11-10/ota-stub-geometry-software.json)。

RTOS UART选址修正包为`artifacts/ota-stub-geometry-build-20261110-003`：实际现场002只采到调试对象，修正为固定bin中ISR／RTOS路径的`0x20042260`，总采样上限保持；Rust8/8及Release、对应Python17/17通过。交付审查另修复损坏ROM响应误报无设备动作及旧备份入口关闭不确定时释放租约两项守卫，最终同包OTA Python146/146、136.724秒通过。003及守卫修正未操作设备；[最终软件交付证据](evidence/2026-11-10/ota-host-delivery.json)与[002现场证据](evidence/2026-11-10/ota-stub-geometry-device.json)分开。

## 2026-11-09 固定探针执行软件评审包

`pwsh -NoProfile -File scripts/Prepare-Ota-Probe.ps1 -FirstBackup <首份完整NOR> -SecondBackup <第二份完整NOR> -Out <全新目录> -Jobs 4`只读核备份、执行两个官方SCons构建并封存评审包，不调用设备。脚本显式传递每个构建的`-EvidenceDir`，不按最新日期猜结果；slot的`-Tag`与boot的`-ProbeBinding`固定整份测试镜像和本包结果帧。独立`Build-Ota-Boot.ps1`不传绑定时仍是诊断模式。

最终本机`artifacts/ota-execution-probe-20261108-006`通过：slot1684B／`d46f4a7d…`、执行boot34240B／`5c45fe8f…`，精确58496B兼容候选／`db747d90…`；boot／B首扇区恢复文件及76成员ZIP逐字节读回通过，ZIP SHA`62c81356…`。默认boot另在`artifacts/ota-boot-default-sealed-20261109`复构建，BIN31436B／原SHA`24f11089…`、无探针执行路径。两个ELF入口均绑定Reset_Handler并核向量／LOAD跨度；RAM放置与切换／jump反汇编通过。

`cmake --build artifacts/host-ui-build`后全量CTest96/96；Release重建`ota_probe`并检查`ota_(probe|boot_plan|ab|journal|physical_read)`5/5；Python `test_ota_*.py`＋runtime导出／解码共68/68。SDK／公共Build.ps1／正式分区未改，协议源仅链接实验目标，本轮不重编普通Product／UI Demo或五目标基线。001–003的宏格式／52 UART枚举／RAM常量符号分类失败、入口修正及004→005隔离复构建均保留；006补构建SDK提交绑定后封存，默认诊断另存冻结副本。[完整契约](OTA-PREPARATION.md#execution-review-20261109)／[精简证据](evidence/2026-11-09/ota-probe-execution-package.json)。无设备执行、映射／强制救援或完整OTA通过声明。

## 2026-11-08 A链接最小槽探针（实验准备检查点）

`pwsh -NoProfile -File scripts/Build-Ota-Slot-Probe.ps1 -Jobs 4`最终`20261108-185741-039`通过，BIN1188B／`4b69c59e…`，15份项目输入／7份产物和完整ZIP读回。自有Reset／向量、代码、栈与结果区经ELF／BIN交叉检查；首版链接入口默认main的缺口已修复并加readelf守卫。检查器Python12/12、离线备份检查8/8；SDK和既有boot／loader／Product源未变，本轮不重复五目标构建。没有设备操作，不产出部署清单；当前探针只留RAM结果，UART观测／可执行boot／ROM救援和实际FTAB仍待闭合。[阶段准备](OTA-PREPARATION.md#mapping-experiment-preparation-20261108)／[精简证据](evidence/2026-11-08/ota-mapping-experiment-preparation.json)，当前只保留同阶段检查点。

## 2026-11-08 RAM boot与映射切换原型

独立入口`pwsh -NoProfile -File scripts/Build-Ota-Boot.ps1 -Jobs 4`复用官方NO_OS／RAM boot链接脚本及锁定板支持，项目持有entry与策略；最终`20261108-171758-563`成功，BIN31436B／`24f11089…`。代码／常量／向量表全部在`0x20020000`／64KiB，map占32327B；栈／堆／数据在`0x20040000`／64KiB，占33880B。ELF守卫通过：RAM切换函数36条指令、保留的跳转函数41条，无调用／PC常量／窗口外分支；诊断代码无跳转函数的外部符号引用。18份项目输入、7份产物及完整ZIP读回通过。

五目标Hello／BLE／Bringup／UI Demo／Product于`171400-049`／`171415-038`／`171440-185`／`171506-299`／`171533-204`通过并逐哈希／ZIP读回，普通Product／UI Demo排除OTA实现。全量Debug95/95、相关保留断言Release4/4、ELF检查器Python9/9；结构模型各1130检查。首次头文件／配置及官方Flash帮助函数的SD链接依赖失败、启动表分类与jump自身循环的检查器误判均保留；[完整边界](OTA-PREPARATION.md#ram-boot-20261108)及[精简证据](evidence/2026-11-08/ota-boot-ram-prototype.json)。没有设备操作、云端运行或正式分区修改，不生成FTAB／部署清单；诊断末态为停止，不跳转镜像。

## 2026-11-08 独立OTA只读loader原型

新增独立入口`pwsh -NoProfile -File scripts/Build-Ota-Loader.ps1 -Jobs 4`，复用现有锁定SDK环境与官方SCons，不调用设备工具。最终`20261108-162953-142`成功：BIN134344B／`bbe84ad6…`，map中候选ROM`0x12820000`／384KiB，占141335B，静态RAM42564B。24份项目输入、7份产物和完整ZIP读回通过；强启动覆盖、读取实现、禁用服务／shell及无alias设置／journal写入符号均经脚本检查。

五目标Hello／BLE／Bringup／UI Demo／Product于`162319-186`／`162333-359`／`162349-468`／`162408-372`／`162454-619`全部成功，逐哈希及完整ZIP读回通过；Product／UI Demo不链接OTA实现。全量Debug94/94、相关保留断言Release3/3通过。未改公共`Build.ps1`、SDK或Product正式分区；没有云端运行或设备操作。项目配置遗漏、遗留可写shell和4KiB／8KiB守卫修复见[原型专题](OTA-PREPARATION.md#loader-probe-20261108)及[精简证据](evidence/2026-11-08/ota-loader-prototype.json)。本入口只生成非部署诊断镜像，不生成FTAB、bootloader或下载清单；官方boot遗留alias的解除仍需下一原型验证。

## 2026-11-08 OTA A/B前置模型

`Build.ps1 -Example product -Jobs 4`最终`20261108-154214-928`成功，BIN3,028,888B／`3bd7160a…`，627源码／29产物逐字节核验；UI Demo `20261108-154407-923`成功，BIN2,719,516B／`4cccf551…`，530源码／22产物核验。两者完整ZIP逐项读回通过，ELF均排除`wf_ota_ab_*`，纯模型虽经Arm编译但没有业务调用或设备升级入口。SDK／正式分区／公共构建入口不改，没有刷机。

Debug／保留断言Release的`ota_ab`各1/1及2566项故障／生命周期检查、Python包核验11/11通过。最终官方zlib包1,557,077B、296块与最终Product严格往返；现下载区不足，预检退出2为预期拒绝，不是安装成功。首gzip接口不兼容、归档10秒超时与旧包／新链接BIN不匹配的拒绝均保留，最终重新打包并核验；原上板CycleLog归档保持。完整命令、哈希和未验边界见[OTA专题](OTA-PREPARATION.md#ab-foundation-20261108)及[精简证据](evidence/2026-11-08/ota-ab-foundation.json)。

## 2026-11-03 经验电量曲线

沿用`pwsh -NoProfile -File scripts/Build.ps1 -Example product -CycleLog -Jobs 4`，官方`20261103-115740-843`退出0，BIN3,055,760B／`10560604…`，比原低压候选增16B。625份源码／29份产物严格哈希复核与完整ZIP读回通过，三镜像DryRun后write＋verify退出0（下载`20261103-120138-892`）。SDK及子模块锁定、分区及充电参数不变；只有core曲线和兼容注释改变，无普通版／UI Demo／五目标重编。

Debug相关4/4及Python4/4通过，涵盖全ADC整数mV双模式曲线对照、旧120／109行的冻结重放和当前回放。初次trace仍断言旧4040mV为91%而失败，更新到新表92%后通过，失败日志保留；未放宽滤波／有效性等比较。源码和数学边界经独立只读复核；上板实际显示结果另按[专题](BATTERY-ESTIMATE.md#usable-curve-20261103)及STATUS记录，不以成功编译证明充电校准或续航。

## 2026-11-02 独立低压实验候选

沿用`pwsh -NoProfile -File scripts/Build.ps1 -Example product -CycleLog -Jobs 4`，`20261102-190226-600`退出0、BIN3,055,744B／`7721eac2…`；625源码／29产物完整ZIP逐项核验及三镜像DryRun通过。诊断构建新显式`arm-low`启用v2事件、OFF采样许可及逐条提交；常规arm／smoke与普通版边界分开，不新增构建开关，不改SDK／分区／充电参数。

相关Debug4/4、保留断言Release4/4、Python17/17及实际浏览器8步模拟通过。初次host链接缺新增替身、两次worker断言失败及修正日志保留；最终通过不宣称实体低压／掉电可靠。版本行为见[低压契约](BATTERY-ESTIMATE.md#low-voltage-lab-20261102)，实际进度回STATUS；未重编普通／五目标基线。

## 2026-11-01 CycleLog新会话候选

`pwsh -NoProfile -File scripts/Build.ps1 -Example product -CycleLog -Jobs 4`的`20261101-214345-360`退出0，BIN3,052,400B／`10086d00…`，比首版候选增加584B；625源码／29产物逐哈希检查，完整ZIP逐项读回通过。ELF含新会话create／info／read、`lfs_fs_size`及原Flash write／erase wrappers；SDK／子模块／分区／公共构建入口不变，本轮不重编普通版或五目标。新会话／legacy边界见[契约](BATTERY-ESTIMATE.md#cycle-sessions-20261101)，实际活动回STATUS。

相关Debug2/2、保留断言Release2/2、Python12/12，以及实际浏览器完整放电准备4步模拟通过。内存NOR验证旧smoke／legacy及独立新轮共存、48小时2,211,904B恢复、容量不足创建前拒绝；真实worker替身验证named前缀恢复、错误身份与append／final-sync失败。首Python回归遭Windows C盘临时进度文件原子替换拒绝，失败保留，在明确D盘测试目录复验通过；不改公共证据写入器以掩盖问题。软件预算与主机通过不证明实体GC耗时／低压写入或完整放电已成功。[精简证据](evidence/2026-11-01/cycle-sessions.json)包含归档、实际write＋verify及准备交接；完整结果仍待回读。

## 2026-11-01 CycleLog完整日志与USB首窗

`Build.ps1 -Example product -CycleLog -Jobs 4`最终`20261101-201647-565`退出0，BIN3,051,816B／`eef7981b…`，625源码／29产物及完整ZIP核验；普通恢复`20261101-202913-690`为3,028,848B／`91e68338…`同样保全。显式开关与probe互斥，原版LFS通过官方VariantDir编译到项目构建区，不改SDK。候选ELF包含cycle／LFS／admit／Flash wrappers，反汇编核FAL和FS跨对象调用进入wrap；普通ELF排除cycle／LFS／Flash wrappers，原记录器保持。详见[日志契约及限制](BATTERY-ESTIMATE.md#cycle-log-20261101)／[精简证据](evidence/2026-11-01/cycle-log.json)。

公共入口验证五目标Hello`20261101-202259-259`、BLE`202312-786`、Bringup`202749-127`、UI Demo`202825-244`、普通Product`202913-690`均通过。最终Debug91/91、Release相关9/9、Python6/6；正式schema48小时数据量、worker故障收尾、UI断载及完整导出通过。首次LFS对象落vendor后洁净检查拒绝、环境导出WinError5和截止测试误冻全局clock导致主机超时均保留，修正重跑通过。候选USB30秒及重启持久化已验，非纯电池／低压结果；最终板上普通`91e68338…`，SDK／分区不变。

## 2026-11-01 Product候选块适配（默认未启用）

`pwsh -NoProfile -File scripts/Build.ps1 -Example product -Jobs 4`最终`20261101-193356-530`退出0，BIN3,028,744B／`de523ce6…`，617源码／29产物严格核验及完整ZIP读回通过。候选适配与core编译通过，最终普通ELF排除`wf_fs_block_*`／`wf_product_fs_block_*`／`wf_product_storage_gate_*`全部符号，`wf_record`及settings FAL写wrapper仍在，无自动启用或新命令。初版`192935-893`通过编译但有审查发现的配置相关release缺陷，后续修复后重编为最终版；旧产物保全，不混作最终源码证据。

Debug最终88/88、保留断言Release相关8/8，覆盖原LittleFS372故障／114中断及新增core／实际适配／真实gate函数三项。源码与测试详情见[专题](BATTERY-ESTIMATE.md#fs-block-adapter-20261101)／[证据](evidence/2026-11-01/fs-block-adapter.json)。本轮只改Product模块与主机测试，无SDK／公共构建入口变更，未跑五目标或云端基线；编译不下载，板上仍`2655b930…`，未新增设备／时长／功耗结论。

## 2026-11-01 LittleFS主机验证

仅新增测试目标`littlefs_host`，直接编译锁定SDK原版`lfs.c`／`lfs_util.c`及测试候选保护层；SDK／固件构建入口／Product源码与分区均未变，无新固件编译或设备操作。`cmake -S tests -B artifacts/host-ui-build`、`cmake --build artifacts/host-ui-build`后最终`ctest --test-dir artifacts/host-ui-build --output-on-failure --timeout 60`为85/85；Release目录`artifacts/flashdb-gc-release`重配置并构建`--target littlefs_host`后，`ctest --test-dir artifacts/flashdb-gc-release -R '^littlefs_' -V --timeout 60`为5/5，保留断言且禁用malloc。372项返回错误／假成功注入及114项模拟中断、容量与NOSPC、未知挂载保护均通过；测试语义、边界、原始日志及源码哈希见[专题](BATTERY-ESTIMATE.md#littlefs-host-20261101)／[证据](evidence/2026-11-01/littlefs-host.json)。这是内存NOR和直接LittleFS callbacks验证，未覆盖DFS／MTD注册、真实设备写擦或底层超时。

## 2026-11-01 FS_REGION只读诊断

`Build.ps1 -Example product -FsProbe -Jobs 4`显式转发`fs_probe=1`，仅限Product并与其他诊断互斥；构建不下载。诊断`20261101-171649-772`／BIN`056710fb…`为3,028,996B，普通Product`20261101-172133-776`／`2655b930…`为3,028,744B；各612源码／29产物及完整ZIP逐哈希核验通过。实际ELF核诊断命令存在，普通版排除扫描且保留`wf_record`；SDK锁、子模块和分区不变。

公共入口变更已完成Hello／BLE／Bringup／UI Demo／Product五目标本地基线及源码／产物检查；Debug80/80、相关保留断言Release2/2，Python FS5项、快照13项、记录／场景33项、重启9项及C输出分片模拟通过。首轮主机有符号容量比较编译失败，修正后通过；既有SDK／链接警告保留。[软件契约](BATTERY-ESTIMATE.md#fs-readonly-probe-20261101)及[证据](evidence/2026-11-01/fs-readonly-probe.json)保留命令、完整版本和失败。无设备操作，板上仍为原普通`0fc781bf…`；软件通过不等于实体容量、区域所有权或文件后端准入。

## 2026-10-30 最小长期记录器

`Build.ps1 -Example product -Jobs 4`最终`20261030-191750-966`退出0，BIN3,028,744B／`0fc781bf…`，609源码／29产物严格核验和完整ZIP读回通过；SDK锁不变，ELF的FlashDB read／write／erase进入三项FAL wrapper，主机复位入口未编入。UI Demo `20261030-183030-190`最终增量构建与字节核验通过。Debug78/78、保留断言Release相关9/9，后续UTC修正相关各2/2、设备格式化修正各1/1与Python14/14及C→串口分片模拟→解码通过；首轮临时文件替换拒绝、实机不支持long-long输出和修正均保留。资源、静态栈帧及设备分版结果见[记录器专题](BATTERY-ESTIMATE.md#runtime-recorder-20261030)及[证据](evidence/2026-10-30/runtime-recorder.json)；已有SDK／链接警告保留，未测功耗。

## 2026-10-30 共享存储写保护

`Build.ps1 -Example product -Jobs 4`最终`20261030-160129-842`退出0，BIN3,019,796B／`e1b0a621…`，较恢复普通版增加536B；源码／29产物严格检查通过。最终ELF的`_fdb_flash_write`与`_fdb_flash_erase`明确调用两个FAL wrapper，无主机复位入口。Debug及保留断言Release相关各4/4通过，涵盖真实SDK回收矩阵、保护边界和顶层提示跨页面保持。首次`155815-594`在开发中新增提示模块后、构建入口已收集源文件的情况下出现未链接该模块的失败，最终完整重跑通过；未忽略失败或操作设备。[保护契约](BATTERY-ESTIMATE.md#storage-write-guard-20261030)；记录器本体及实机／功耗仍待后续。

## 2026-10-29 8KiB诊断修正构建

仅Product诊断与协议按实际flash2 NOR的8KiB×2修正，公共Build入口／SDK／分区未变。`Build.ps1 -Example product -StorageProbe -Jobs 4`诊断`20261029-210322-710`／BIN`0cfa7942…`为3,022,040B；`-Example product -Jobs 4`普通`20261029-210603-926`／`0bc211f9…`为3,019,260B，余5,369,348B。两者编译及598源码／29产物严格核验、完整ZIP保全通过；普通ELF排除诊断命令／解析／复制／source预检。相关C3/3、Python13/13及采集模拟通过；[精简证据](evidence/2026-10-29/storage-probe-8k.json)。旧4KiB构建与设备失败留作历史；本节不提供新设备容量结论。

## 2026-10-29 设置分区只读诊断

`Build.ps1 -Example product -StorageProbe -Jobs 4`显式转发`storage_probe=1`并在result记录布尔标记；只限Product且与ResourceProbe互斥，普通构建默认关闭，构建不下载。首次`20261029-152155-115`因HAL／rthw头缺失失败；补齐后诊断`20261029-152426-838`成功，BIN3,021,776B／`552779f5…`，静态RAM270,372B。普通Product`20261029-152807-403`成功，BIN3,019,260B／`a11b5b74…`，静态RAM253,980B；诊断增加2516B／16392B，map核普通版无诊断实现，诊断版快照为16KiB。上述是链接账单，不是运行时峰值或功耗证据。

构建入口变更完成Hello／BLE／Bringup／UI Demo／Product五目标本地基线；71/71主机测试、12个快照Python测试及纯主机容量采集模拟通过。SDK／子模块按锁，未调用Flash或设备串口。每目标result、源码／产物哈希复核、诊断完整ZIP及失败记录见[精简证据](evidence/2026-10-29/storage-metadata-probe.json)；[诊断契约](BATTERY-ESTIMATE.md#storage-metadata-probe-20261029)。

同日后续设备窗口：上述诊断版下载成功，但唯一容量扫描被4KiB尺寸守卫拒绝、复制0字节；实际flash2适配由源码／配置核为8KiB。此结果不推翻编译成功，却覆盖诊断的设备可用性。已恢复本节普通版并完成缓存／人工末态核对；[失败及恢复证据](BATTERY-ESTIMATE.md#storage-metadata-hardware-20261029)。本轮只记录设备结果和核对原因，未重编或修正固件。

## 2026-10-29 全部小时图EZIP

仅扩展设备小时图官方builder，SDK／工具链／分区／公共Build入口不改。普通Product `20261029-141628-442`与UI Demo `20261029-141750-707`均由`pwsh -NoProfile -File scripts/Build.ps1 -Example <product|ui_demo> -Jobs 4`编译成功、源码／产物字节核验通过，BIN分别3,019,260B／2,719,468B。Product较上一普通版净减1,850,876B、8MiB区余5,369,348B。`-ResourceProbe`诊断 `20261029-141901-539`也编译通过，BIN3,021,360B。13图往返、相关测试、完整ZIP及分项硬件边界见[容量专题](FLASH-CAPACITY.md#2026-10-29-剩余小时图扩展与压缩备选)；编译不抵扣显示／缩放验收。

验收后最终普通Product `20261029-142936-899`／BIN`a74592d3…`再次编译，大小仍3,019,260B；593源码／29产物与三镜像下载记录核验通过，普通ELF无探针，完整ZIP保全。RTC／缓存回读及人工息屏／唤醒末态见同一容量证据；本轮不宣称功耗或帧率结论。

## 2026-10-28 资源显示诊断与普通构建恢复

`Build.ps1`新增仅限Product的`-ResourceProbe`显式开关，转发官方SCons的`resource_probe=1`并写入结果；普通构建默认关闭，不执行下载。诊断模块与main钩子边界见[容量专题](FLASH-CAPACITY.md)。诊断`20261027-234648-464`／BIN`16a6c8cd…`为4,872,076B、静态RAM254,068B，593源码／29产物核验并归档；第一草稿LVGL多余参数、独立模块遗漏事件头的失败均保留。

完整本地五目标均编译通过：Hello`20261028-001135-036`、BLE`001144-630`、Bringup`001156-850`、UI Demo`001212-729`、普通Product`001310-343`，各自源码／产物字节检查通过。完整Debug主机69/69、适配6/6通过。普通Product BIN`4c4ac661…`为4,870,136B、应用区余3,518,472B；ELF无`wf_resource`／资源探针符号，retained强钩子仍在SRAM。SDK锁及子模块未变。主机与设备分项、最终报告见[本轮证据](evidence/2026-10-28/resource-display-hardware.json)。

## 2026-10-27 通知6500常用汉字

从三图交付`d6af724`按用户选择保留6500汉字＋674补充码点，22px／2bpp／plain与字体解压关闭不变；含3个BMP外二级字，清单来源与生成边界见[容量专题](FLASH-CAPACITY.md)和[字体说明](../ui/xml/fonts/README.md)。官方Editor2.0.1／预览LVGL9.4.0生成与预览编译成功，清单3项、相关Debug6/6、实际导出6500字及明确缺字占位检查通过；通知20帧前后有少量重新栅格化像素差，未宣称逐像素一致。

官方`Build.ps1 -Example product/ui_demo -Jobs 4`分别`20261027-204749-852`／`f3b7fdef…`、`20261027-204946-730`／`6292fce8…`退出0，589／526源码及29／22产物严格字节核验。Product BIN4,870,136B，较三图版再减2,917,984B，8MiB应用区余3,518,472B；通知字库914,067B，SDK静态RAM253,980B不变。Demo BIN4,570,344B。详见[精简证据](evidence/2026-10-27/common-notification-font.json)；SDK／分区／公共构建入口不改，无设备操作或新增帧率／功耗结论。

## 2026-10-27 Flash核算与三图EZIP试点

从`25521af`经官方SCons图片builder替换三张静态小时图，保留原XML导出；[容量专题](FLASH-CAPACITY.md)说明RGB565像素输入、非旋转边界与核账方法。官方工具往返289,332像素一致、主机4项通过，Product`20261027-195252-025`／`e6b85838…`和UI Demo`20261027-195340-669`／`865c52bb…`编译退出0，589／526源码及29／22产物严格字节核验通过。

Product BIN7,788,120B，较`d0a461cb…`净减567,848B，8MiB应用区余600,488B；SDK静态RAM253,980B不变。Demo BIN7,488,328B。首次variant辅助路径失败、转换路径假成功和量化差异均保留在[精简证据](evidence/2026-10-27/flash-ezip-pilot.json)。SDK锁／分区／公共构建入口不改，无GUI重导出或设备操作；源码、编译和硬件效果分别判断。

## 2026-10-27 指南针限时板端诊断

从`bafa7d0`增加Product专属有限探针及锁定MEMSIC库实验边界。沿用官方`pwsh -NoProfile -File scripts/Build.ps1 -Example product -Jobs 4`，上板版本`20261027-135143-401`退出0，589源码／29产物严格字节复核；BIN`810c96eb…`为8,355,944B，增28,028B。Flash加载末端`0x12818068`、8MiB应用区余32,664B；SDK静态RAM253,980B，worker6KiB／main16KiB不变。SDK锁／厂商树不改，无UI／Demo改动，不重编Demo；公共构建／下载脚本仍独立。

首两次链接因Windows File路径及`.lib`名字查找失败，最终Product SConscript用`-l:MemsicAlgo.lib`精确链接。相关Debug／保留断言Release各11/11、独立324组投影补充各1/1及PC适配8项通过；首次更广主机运行缺未编译的compass可执行文件，补建后通过，失败保留。retained强钩子仍在SRAM且false分支返回，DryRun／旧版与最终完整ZIP已保全。实际设备分项及边界见[指南针专题](COMPASS.md#device-probe-20261027)和[精简证据](evidence/2026-10-27/compass-device-probe.json)，编译本身不证明校准／航向或功耗。

接续交付复审补上库调用返回后的截止／离页复核，报告前使已结束探针输出失效；生产源码相对上板版仅`product_imu_diag.c`变化。新增调用中取消／到期及冻结偏置实际应用断言后，Debug／保留断言Release受影响各2/2、适配9/9通过。首次补测因注入截止后未结束前台而影响下一用例，显式收尾后通过，失败日志保留。最终官方构建`20261027-145839-266`退出0，589源码／29产物字节核验通过；BIN`d0a461cb…`为8,355,968B，较上板版增24B，Flash末端`0x12818080`／余32,640B，静态RAM不变。最终版未下载／未上板；原版618项源码／产物从完整ZIP逐哈希复核，设备结论仍只绑定`810c96eb…`。新增适配参数`--source-archive`只转发已有严格内容／换行核验，不允许真实源码差异冒充已写入版；最终记录见同一证据的`delivery_validation`。

## 2026-10-26 日常IMU瞬态读取恢复

从`84f25c8`增加continuous安全读流程的一次保数重试及缓存故障定位，不改硬件计步算法／SDK／UI。相关Debug及保留断言Release各10/10通过，审查只补两项断言后worker两配置各1/1再次通过；首次集成误判自动亮度活动IDLE的失败与修正保留在[软件证据](evidence/2026-10-26/imu-transient-recovery.json)。

沿用官方`pwsh -NoProfile -File scripts/Build.ps1 -Example product -Jobs 4`，Product`20261026-125321-730`退出0、586源码／29产物严格字节核验通过，BIN`b48b4426…`为8,327,916B，较`80bd40fe…`增728B。`readelf`确认Flash加载末端`0x128112ec`，8MiB应用区余60,692B；SDK静态RAM252,348B较前增88B，运行期峰值未测，ROM重复汇总仍沿用下节边界。来源／产物ZIP与命令指纹在本地主目录忽略的`artifacts/imu-transient-recovery-20261026/`保全。只改Product专属传感器代码，不重编无关Demo；没有串口、下载或真实恢复新增证据。

## 2026-10-25 天气XML与选择器容量

基线`bdf4e67`，沿用官方`pwsh -NoProfile -File scripts/Build.ps1 -Example <product|ui_demo> -Jobs 4`。Product`20261025-202842-792`／BIN`80bd40fe…`（8,327,188B）、Demo`20261025-202959-459`／BIN`b62af42a…`（8,056,184B）退出0及产物校验通过；`lab_check.py build`复核586／526源码、29／22产物字节一致，SDK／子模块锁保持干净。最终来源及产物分别校验保存在本地`artifacts/weather-xml-20261025/final-<target>-<stamp>.zip`，便于后续Git换行归一化或构建覆盖后的追溯。

相关主机6/6通过，最后补强容量真实指针后1/1通过；114份XML语法与最终真实LVGL快照通过，最终“级”字官方GUI导出成功由用户确认。具体命令、版本、哈希、失败及未验项见[精简证据](evidence/2026-10-25/weather-xml-capacity.json)。未改公共构建入口／SDK，未启动云端基线、串口或下载；编译不证明本版设备行为。

**Flash余量**：Product链接区为`0x12020000 + 0x800000`，最后加载段`.data`末端`0x12811014`，实际BIN余量61,420B（约60KiB）。相对首批BIN8,320,588B增加6,600B。SDK汇总把重叠输入子段累加，日志ROM Used8,408,313B高于物理输出；首批已同样高报，不能当作本版链接越界。以输出段／加载地址与BIN判断，未修改SDK统计器。静态RAM报252,260／523,264B；设备堆／栈／PSRAM峰值未测，不以本数字证明运行内存充足。

## 2026-10-25 温度字形与集中XML风格修正

从`ba2dba2`主目录`codex/editor-temperature-showcase`集中官方Editor2.0.1／LVGL9.4.0导出；温度U+00B0、新计次旗帜及电池“优化”字形与原创图标均参与构建。相关Debug12/12（23.86秒）通过，追加真实预览快照1/1；最后只改倒计时左侧按钮灰色，相关两项2/2（4.95秒）再验通过。旧Product29／Demo22产物已ZIP逐哈希保全。官方SCons双目标编译、最终哈希及未验设备边界见[精简证据](evidence/2026-10-25/ui-alignment.json)；SDK锁、厂商及子模块不变，没有串口／下载／设备操作。

## 2026-10-24至25日 指南针未校准数据

从`94e283a`接续`codex/compass-live-data`，复用原worker／地磁状态机接入未校准XY航向，补可见资格、1000ms过期和失败清理责任；八字校准／安装零点／倾斜补偿按用户决定暂缓。官方Editor2.0.1／LVGL9.4.0 GUI导出、100%预览及实际LVGL新提示通过，SDK锁及厂商树不改。

Debug全量66/66，新增UI／worker最终2/2；保留断言Release相关8/8，最后仅停止日志改动的worker两配置各1/1。官方Product`20261024-235713-265`／BIN`3b78180c…`（8,276,644B），Demo`20261024-235138-151`／`98cded93…`（8,005,648B）编译退出0，566／506源码及29／22产物逐字节重哈希一致；相对前轮UI版Product增4076B、Demo增288B，原worker6KiB／main16KiB不变。旧产物ZIP保全，DryRun通过；未测栈峰值、电流或设备行为。具体命令、哈希、来源及修正后的失败见[软件证据](evidence/2026-10-24/compass-live-data.json)，实机状态只见STATUS。

## 2026-10-24 指南针UI

从`71356c7`在主目录`codex/compass-ui`完成[指南针页面](COMPASS.md)：灰环／红北向、中文八方位、未知／校准显示和列表／三列图片图标，Product无测量提供者显式未知，305°只作预览／Demo样例。官方Editor2.0.1／预览及固件LVGL9.4.0，Ctrl+B导出并预览编译成功，主屏／校准100%和实际LVGL快照检查通过；资源脚本只产PNG和字体子集，生成C未手改。

相关Debug4/4（3.33秒）、保留断言Release4/4（1.32秒），涵盖新显示状态／字形／方位分界、真实菜单点击／返回／KEY与现有Product／apps／生命周期回归。锁定SDK及子模块干净；`pwsh -NoProfile -File scripts/Build.ps1 -Example <product|ui_demo> -Jobs 4`沿用官方SCons／Python3.13.15／ArmGCC14.2.1。最终Product`20261024-225551-200`／8,272,568B／`c1fd4048…`、Demo`20261024-225803-337`／8,005,360B／`b68ca51e…`均退出0，563／504源码与29／22产物逐字节核验一致，官方新源清单及链接map符号核对通过。指针／图标／校准像素数据210,304B，Product较旧采样版增242,560B；旧29／22产物先ZIP逐哈希保全。

首选Python缺fontTools后复用离线uv隔离依赖；初次资源重名、主机资源指针类型／访问器错误和旧Product数量／字体检查失败均保留，最终修正后通过。保留既有watch_core范围、FinSH、RTC signedness及链接提示，不改SDK。新官方生成C保留末尾空行，文档／手写代码空白检查与生成物分开。详细命令、完整哈希和未验项见[证据](evidence/2026-10-24/compass-ui.json)，本机原始记录在主目录`artifacts/compass-ui-20261024/`。本轮无串口／下载／设备验证；真实采样、校准判定、过期及生命周期留功能接入轮。

## 2026-10-24 encoded限时XYZ诊断

从设备证据主线`e0be454`建立`codex/mmc5603-encoded-xyz`，新增显式`wf_mag sample encoded <1..120秒>`，复用原生自检PASS→Auto_SR单次XYZ／总截止／停止路径，保留默认raw80与selftest-only。相关`mmc5603_diag|product_imu_diag`在Debug／保留断言Release各2/2通过（均0.22秒），独立只读代码审查无阻断；未重跑无关UI／Demo，首次验证即通过。

官方`pwsh -NoProfile -File scripts/Build.ps1 -Example product -Jobs 4`，Product `20261024-193909-557`退出0，BIN8,030,008B／`2438dc7c…`（比对照版增160B），545源码／29产物逐字节一致，SDK／子模块锁固定干净；Flash DryRun不开端口。旧5b230e1d版29产物及三份生产源码先ZIP逐项核验保全；无新诊断编译告警，既有FinSH及链接提示保留。worker6144B／main16384B及快照字段不变，新栈峰值未测。

无新串口／下载／设备数据，不能由软件证明候选XYZ可用、轴向或航向准确；[软件证据](evidence/2026-10-24/mmc5603-encoded-xyz.json)绑定命令、产物、来源与未验项，详见[专题](MMC5603.md#encoded-xyz-20261024)。

## 2026-10-24 地磁仅自检阈值对照

从来源证据主线`98d3dc2`建立`codex/mmc5603-selftest-compare`，完成显式`wf_mag selftest raw80|encoded`，候选仅换阈值、固定整轮逻辑截止、PASS／FAIL后局部停止且无普通XYZ，默认start保持raw80。相关五项`mmc5603_diag|product_imu_diag|imu_wrist_tilt|ltr303_diag|auto_brightness`在Debug／保留断言Release各5/5通过（0.22／0.37秒），独立只读代码审查无阻断。首次新集成测试沿用已被前序retry重建的native9、误要求begin前取消清空旧session结果，两项测试前提修正后通过，原失败日志保留。

官方`pwsh -NoProfile -File scripts/Build.ps1 -Example product -Jobs 4`，`20261024-184219-549`退出0，BIN8,029,848B／`5b230e1d…`，545源码／29产物逐字节哈希一致，SDK及子模块锁固定干净；Flash DryRun通过且不开端口。相对观测版增加512B，worker6144B／main16384B不变、无新线程／timer，新栈峰值未测。旧f9007cbf版29产物和三份相关生产源码先ZIP逐项核验保全。主机GCC15.2.0／CMake4.2.3，固件ArmGCC14.2.1／Python3.13.15不变；没有新诊断编译warning，原FinSH转换和链接提示保留。

无UI／XML／Demo依赖变化，不重跑无关全量回归或Demo编译；未开串口／下载／设备实验，候选阈值仍未获实机验证。[软件证据](evidence/2026-10-24/mmc5603-selftest-compare.json)绑定命令／失败／指纹，[专题](MMC5603.md#selftest-compare-20261024)保存边界；原始资料留主目录忽略的`artifacts/mmc5603-selftest-compare-20261024/`。

## 2026-10-24 地磁自检响应取证

从`096f15d`主目录`codex/mmc5603-selftest-evidence`补保存原有自检I/O的响应／状态／软件时间及独立证据位，不改阈值、原生判据、刺激或调度。相关`mmc5603_diag|product_imu_diag`在Debug／保留断言Release各2/2（0.21／0.19秒），补充部分缓冲已写后返回失败的最终两项各2/2（0.22／0.14秒）通过：验证正常／失败响应保留、命令尝试与ACK区分、部分传输／超时／取消不产生有效测量、跨回绕／新会话清零、status无I/O和普通样本不覆盖自检响应。独立只读复核无确定阻断；未运行无关UI／Demo或扩大传感器全量回归。

官方`pwsh -NoProfile -File scripts/Build.ps1 -Example product -Jobs 4`，`20261024-164647-118`退出0，BIN8,029,336B／`f9007cbf…`，545源码／29产物字节哈希一致，SDK及子模块锁定干净，Flash DryRun通过。Python3.13.15／SCons4.10.1／ArmGCC14.2.1不变，无新编译warning、既有SDK及链接提示保留。相对`5eb28e3c…`增加688B；固定快照72→112B（两个静态副本合计增加80B），worker6KiB／main16KiB不变，实际新栈峰值未测。旧失败版29产物及三个受影响生产文件先ZIP核验保全；未开串口、下载或新硬件测试。

资料／源码对照、PDF渲染、自检主机回归和构建日志存主目录忽略的`artifacts/mmc5603-selftest-20261024/`，新观测仅改软件可见证据，不改变首轮实机失败结论；详情见[自检取证契约](MMC5603.md#selftest-trace-20261024)。

## 2026-10-24 MMC5603NJ限时诊断

从`a76a6ca`主目录`codex/mmc5603-diagnostic`完成[地磁硬件跑通准备](MMC5603.md#diagnostic-20261024)，只加Product状态机／原worker集成及受影响测试；无SDK／工具链／公共构建入口、UI／XML变化。Debug及保留断言Release受影响传感器五项各5/5（0.23／0.29秒），随后补充迟DONE、慢I/O跨会话截止与反向有限诊断互斥，最终两项各2/2（0.16／0.23秒）通过，不重跑无关UI或Demo。主机GCC15.2.0／CMake4.2.3／Ninja1.13.2沿用缓存。

官方`pwsh -NoProfile -File scripts/Build.ps1 -Example product -Jobs 4`最终`20261024-155722-493`退出0，BIN8,028,648B／`5eb28e3c…`，545源码及29产物逐字节重哈希一致；Python3.13.15／SCons4.10.1／ArmGCC14.2.1及SDK／子模块锁不变且干净。旧自动亮度`7d7be017…`29产物在重建前ZIP逐项核验保全；Product增3,780B，无新线程／timer，worker仍6144B／main16384B。最终新地磁文件无新编译warning，既有FinSH转换／链接syscall／entry／RWX／缺dfu提示保留。首个成功构建后仅修正期限说明注释并补测试，被上述最终构建替代；未操作设备。

原始资料、渲染页、主机／编译及DryRun日志存主目录忽略的`artifacts/mmc5603-20261024/`，来源403／404、缺fitz改用现有pypdf／pypdfium2、元数据查询键名修正均记录在[精简证据](evidence/2026-10-24/mmc5603-diagnostic.json)。DryRun不打开端口；本轮软件结论不证明器件自检／XYZ／轴向／停止、电流或航向精度，下一实物窗口回STATUS。

## 2026-10-24 真实自动亮度

从`f5d0bc0`在主目录`codex/automatic-brightness`接入[真实自动亮度](PRODUCT-SETTINGS.md#automatic-brightness-20261024)：原LTR状态机／唯一worker增加持续生命周期，整数附录换算及产品曲线／滞回，UI运行值与手动值分离，v12仍24B保存模式。没有XML／生成资源变化，不重复编辑器导出。

主机GCC15.2.0／CMake4.2.3／Ninja1.13.2，完整Debug63/63（25.79秒）、保留断言Release相关11/11（2.88秒）通过；后续只补测试的独立v11迁移与长续航资格，Debug／Release各2/2（2.14／0.93秒）通过。首轮product_ui断言暴露无display timer的手电筒100被普通亮度覆盖，已修；创建期取值与代次切换重复恢复经只读审查定位修正，I/O内取消＋恢复次数断言通过。补充测试首次在页面过渡未结束就退出长续航而被拒，延长测试等待后通过，不归因为产品故障。失败原日志均保留；默认PATH的CMake3.31.4仅查询版本，正式构建复用缓存工具路径／4.2.3。

官方`pwsh -NoProfile -File scripts/Build.ps1 -Example <product|ui_demo> -Jobs 4`均退出0：Product `20261024-135448-177`／8,024,844B／`b351fb8f…`，UI Demo `20261024-135449-322`／7,762,768B／`c9707536…`；543／486源码与29／22产物逐字节哈希一致，SDK／子模块锁定干净，Python3.13.15／SCons4.10.1／ArmGCC14.2.1不变。保留原FinSH转换／RTC signedness／链接RWX、ftab syscall／entry等提示，没有为修告警改厂商树；Product相对页面版增加3,032B，worker仍6144B、main仍16384B，最终版设备栈观察见下文硬件证据。旧Product29／Demo22产物在重建前分别ZIP保全并逐项核对。

原始主机／编译／保全记录在主目录忽略的`artifacts/automatic-brightness-20261024/`。编译后Flash DryRun通过；用户随后另确认同板屏／原BAT＋USB与配合，实际下载／效果按本轮硬件证据记录，不能由本节成功编译推导。

**同轮遮光修正**：首候选实机持续有效0/1帧被比例守卫拒绝，错误超时关闭；按附录ELSE=0修正后，纯换算及真实worker连续12帧／序号／时间戳、真无新帧仍回退的Debug／Release各2/2通过。新断言最初要求恰好10%，忽略既定±2死区，已改为10–12范围，未放宽模式／新鲜度断言。该次官方Product `20261024-141600-439`／8,024,852B／`8e7d54c7…`及Demo `20261024-141604-163`／7,762,768B／`c9707536…`退出0，543／486源码与29／22产物字节匹配，SDK锁不变；相关新增代码无新告警。Product较页面版增3,040B。首候选543源码及29产物ZIP、Demo22 ZIP已完整核验保全，固件效果按版本分验；软件指纹及命令见[软件证据](evidence/2026-10-24/automatic-brightness.json)。

**随后摘要修正（本轮最终构建）**：`8e7d54c7…`的明暗／退出恢复及AOD短睡获有界通过，用户随后指出父页仍显示55%，该版未作普通reboot。543源码／29产物及旧软件证据已ZIP逐字节保全。新增父页断言在旧实现失败，仅修改`settings_view.c`的原行文案绑定后，返回、手动原百分比、父页停留时真实sample同步故障回退及字形检查的Debug／Release各1/1（2.02／1.05秒）通过。官方Product `20261024-143812-050`／8,024,868B／`7d7be017…`、Demo `20261024-143816-853`／7,762,784B／`01ed29c7…`均退出0，543／486源码、29／22产物逐字节核对，SDK／子模块锁定干净、双DryRun通过；与8e7保全源码比较，仅上述一处生产文件变化。无XML／生成输出变化，不重复编辑器导出或无关全量测试；最终Product较页面版增3,056B。

**后续设备收尾（独立于编译结论）**：最终7d7三镜像write＋verify退出0，父页摘要／55恢复与普通reboot保存获人工及UART有界通过；醒后自动有效、无故障。最终快照main栈16KiB／水印46%、worker6KiB／15%，串口释放后用户确认常亮关闭、末态正常。早前明暗／手电筒／AOD窗属于8e7；原始记录、版本边界与未验项见[硬件证据](evidence/2026-10-24/automatic-brightness-hardware.json)，无新增功耗结论。

## 2026-10-23 亮度设置模板复用

从`3e5125e`完成[亮度页面](PRODUCT-SETTINGS.md#brightness-page-20261023)，直接复用通用设置列表／单行模板，把旧设置行的开关抽为共同XML组件，原行API及默认隐藏保持；Product无自动模式提供者，未改采样、亮度策略或v11保存。最终相关Debug `ui_shell_lifecycle|ui_apps|settings_ui|endurance_ui|aod_ui`5/5（5.45秒）通过，不重复完整61项。主机GCC15.2.0／CMake4.2.3／Ninja1.13.2，命令与源码指纹见[证据](evidence/2026-10-23/brightness-page.json)。

官方Editor2.0.1 Community导出／预览编译成功，预览与固件均LVGL9.4.0。初版独立页面／中间组件复用候选被最终整页模板复用替代，日志保留；初次编译成功后出现空预览／No draw buffer，Close Project停在加载页，正常退出并重开恢复，根因未知。最终完整页面通过真实LVGL快照核对，四种渲染与收拢前逐像素相同；不要求每个设置子页有独立XML。

常规`pwsh -NoProfile -ExecutionPolicy Bypass -File scripts/Build.ps1 -Example <product|ui_demo> -Jobs 4`仍调用官方SCons。最终Product`20261023-223227-596`／BIN8,021,812B／`2a06be47…`及UI Demo`20261023-223340-327`／7,762,576B／`c6dbfd2e…`均退出0，540／484源码与29／22产物逐字节重哈希一致。SDK／子模块锁定干净，Python3.13.15／SCons4.10.1／ArmGCC14.2.1不变。既有FinSH及链接syscall／entry／RWX／缺dfu提示保留，最终受影响主机编译无warning；新官方`settings_switch_gen.c`保留末尾空行，默认diff检查仅报告此项，排除`blank-at-eof`后通过。旧已下载LTR版29产物先保全到忽略目录ZIP并逐项核验，原始日志／截图／来源附录存主目录`artifacts/brightness-page-20261023/`。本轮无设备操作；UI Demo旧设置入口未迁移，编译不等于新页实机可用或自动亮度接通。

## 2026-10-23 LTR-303限时诊断

用户要求开始LTR硬件跑通，先实现固定配置／双通道原值／有效性／停止恢复，复用已有传感器worker与I2C3，无UI或SDK改动。相关Debug `ltr303_diag|product_imu_diag`2/2通过；初版有限腕pending互斥断言失败已修复，手册合法旧RATE6／7误拒绝经复核修正。DATA部分失败释放锁、取消、恢复失败保留责任、总线准备失败及Flash耗时跨截止均定点覆盖，不重跑无关61项。

最初复用C树的Product`20261023-193919-504`退出0；用户随后要求迁回主目录，旧树全部归档并清理，见[恢复映射](handoffs/WORKTREE-MOVE-20261023.md)。D盘主目录常规`pwsh -NoProfile -ExecutionPolicy Bypass -File scripts/Build.ps1 -Example product -Jobs 4`成功，记录`artifacts/product/20261023-204817-177/result.json`，BIN`da25db88…`，537源码／29产物字节哈希一致，SDK及子模块固定干净。迁回后相关2项通过，16KiB／overflow与retained钩子／DryRun复核成功；UI Demo源码未变，无重复构建。

新旧构建、测试与失败日志保留在主目录`artifacts/ltr303-20261023/`及完整旧树ZIP；[精简证据](evidence/2026-10-23/ltr303-diagnostic.json)绑定源码／构建／下载。后来新授权的同BIN独立条件原值及到期／stop恢复有界通过，结果回[LTR专题](LTR303.md)，不从编译推导lux或功耗。

## 2026-10-23 AOD A1设备反馈修正

从`55b73d7`在原隔离树`codex/aod-a1-hardware`修正样式应用返回／横滑和原尺寸缩略、亮度后进入Idle的SDK适配顺序、按样式异步电量请求及8%亮度。官方Editor2.0.1导出／预览编译与100%和真实LVGL检查完成；全页预览空白经正常重开同项目恢复，根因未知。运行既有Debug构建中的定点`ui_apps|settings_ui|aod_ui`3/3及`aod_display|product_power_service`2/2，不重复完整61项。亮度替身加入SDK DisplayOn副作用后旧代码失败、修正版通过；电量请求的取消／残留bit竞争已覆盖，独立只读复核无确定阻断。

继续复用下节隔离包装器／官方环境，`-Example product -Jobs 4`最终为`20261023-180424-440`／BIN`767e399c…`，535源码／29产物逐字节哈希一致；共享UI Demo最后为`20261023-162433-829`／`06895415…`，481源码／22产物一致，其后只有Product变化。两目标官方SCons退出0，SDK锁／子模块不变且厂商树干净。原三份新官方字体C带末尾空行，保留生成输出，排除`blank-at-eof`后的diff检查通过；既有编译警告保留。

四版下载及分版本有界设备结果见[精简证据](evidence/2026-10-23/aod-a1-hardware.json)；原A1完整29产物ZIP及顺序修正版三镜像已本地保全，选择版事后归档发现产物改写、保留失败与不完整ZIP，不声称完整归档。原始设备记录在主目录`artifacts/aod-a1-hardware-20261023/`，构建／预览／主机日志在隔离树`artifacts/aod-a1-20261023/`。最终电量／亮度已获用户确认；普通reboot和17:00–17:03自然时窗对应前一BIN，不扩大为最终版全量验收，无电流／续航结论。

## 2026-10-23 AOD A1设置与驻留（原软件轮）

从`b833666`在隔离工作树`C:/Users/13984/.codex/worktrees/aod-stack-regression/wristflow`完成[A1设置／独立显示状态](AOD.md#a1-20261023)。完整Debug61/61（38.62秒）、全库保留断言Release61/61（17.99秒）；ARM首次暴露回调`open()`与系统声明冲突，改名后受影响UI目标Debug／Release各3/3通过。主机工具为GCC15.2.0／CMake4.2.3／Ninja1.13.2。官方Editor2.0.1最终XML导出／预览编译与100%尺寸、实际LVGL渲染核对完成，固件与预览均为LVGL9.4.0。

本机隔离包装器`artifacts/aod-a1-20261023/Build-Isolated.ps1`复用主目录`Set-LocalEnvironment.ps1`的官方环境及锁，目标工程／源码／产物指向上述工作树；分别以`-Example product -Jobs 4`和`-Example ui_demo -Jobs 4`执行官方`scons --board=sf32lb52-lchspi-ulp -j4`。最终Product`20261023-145827-448`／BIN7,985,056B／`b476e97f…`及Demo`20261023-145937-074`／BIN7,731,224B／`cb608ecf…`均退出0、产物校验通过，532／478源码和29／22产物字节重哈希一致。Python3.13.15／SCons4.10.1／ArmGCC14.2.1及SDK／子模块锁不变且干净；后续在主目录使用常规`scripts/Build.ps1`入口。包装器及原始长日志仅存本机，不新增共享环境配置。

首次导出停滞及清单写入错误、导出清理与构建冲突、ARM命名冲突均保留失败日志／被替代产物；最终构建在导出完成后进行。保留既有FinSH转换、RTC signedness、LVGL及链接RWX等警告；六个新官方生成C带末尾空行，默认`git diff --check`仅报这六项，保持生成物原样，排除`blank-at-eof`后无空白错误。两路独立只读审查无确定阻断。完整哈希、命令、失败与未覆盖项见[软件证据](evidence/2026-10-23/aod-display.json)。A1无下载或设备I/O，主机／编译通过不证明新页触摸、真实保存恢复、面板分钟／时段切换、物理深睡或功耗。

## 2026-10-22 Product主线程栈溢出候选

同版原AOD固件经新授权一次RTS恢复后，普通KEY唤醒捕获`thread:main stack overflow`、8KiB／100%且SP低于栈底20B；本轮未运行AOD，原冻结／IMU故障不追认同因。[有界修复](AOD.md#2026-10-22-恢复捕获与主栈候选)仅将Product主栈8192→16384，保留优先级及overflow check，额外8192B SRAM分配预算。

`pwsh -NoProfile -ExecutionPolicy Bypass -File scripts/Build.ps1 -Example product -Jobs 4`官方SCons退出0，Product `20261022-230404-769`／BIN7,973,872B／`e3bc2058…`；508源码及29产物字节重哈希通过，与旧508源码比较505字节同／2仅Git换行／1配置，SDK及子模块锁干净。生成rtconfig为16384／overflow check1；`Flash.ps1 -Example product -Port COM5 -DryRun`退出0，不打开设备。重建保留原FinSH转换、RTC signedness、LVGL null-dereference及链接RWX等警告，未修改SDK。原29产物先按哈希ZIP归档；纯栈配置无主机行为变更，不以无关主机用例代替栈峰值实测。后来新获下载授权，三镜像write＋verify退出0，用户集中触摸／导航／短睡恢复正常，main两份水印均16KiB／max50%、无新overflow；新版AOD未启动、长时稳定性仍未验。命令和完整指纹见[设备／候选证据](evidence/2026-10-22/aod-panel-hardware.json)。

## 2026-10-22 AOD A0面板诊断软件

从`bf43474`准备[原生Idle有界诊断](AOD.md)，正式AOD设置／保存／样式／显示状态未接入。GCC15.2.0／CMake4.2.3／Ninja1.13.2，完整Debug59/59（13.31秒）及全库保留断言Release59/59（6.07秒）；最后增加缓存有效位和恢复等待边界后，受影响诊断目标Debug／Release各1/1再次通过。独立审查发现的“恢复失败仍放行正常LCD写入”已改为独占恢复等待，定点复核无剩余确定阻断；主机不代表实际面板恢复。

`pwsh -NoProfile -ExecutionPolicy Bypass -File scripts/Build.ps1 -Example product -Jobs 4`调用官方SCons，最终Product`20261022-213241-312`退出0／BIN7,973,872B／`971a955b…`，508源码及29产物逐项字节重哈希一致；较前轮设备BIN增2,852B。Python3.13.15／SCons4.10.1／ArmGCC14.2.1与SDK／子模块锁不变。初版及恢复修正版构建保留，最终版消除新增的wait参数signedness警告，并补跨恢复结束的KEY整组消费；相关Debug／Release各1/1及定点独立复核通过。保留原FinSH宏转换（含新命令同类）、RWX／ftab syscall／entry及既有配置提示。`Flash.ps1 -Example product -Port COM5 -DryRun`退出0，仅本地三镜像核验，无开口／复位／下载。没有共享UI／Demo依赖或XML资源变化，不重复编译Demo或官方GUI导出。完整命令／日志／指纹及未验项见[精简证据](evidence/2026-10-22/aod-panel-probe.json)。

## 2026-10-22 长续航息屏USB退出修复

初版同BIN验收发现黑屏拔USB15秒接回未退出。新增实际charger service→空ADC快照断言在旧服务失败复现；[修复](ENDURANCE.md)由charger发布独立资格化PG／低高接入代次及事件，shell进入时取最新无I/O基线，保留充电控制与ADC／估算路径。最终Debug58/58（24.46秒）、全库保留断言Release58/58（12.08秒）及两项独立只读复核通过，覆盖启动高、未知／状态INT、无ADC／无ACTIVE、合并末态低／未知和旧UI快照等边界。

原官方`Build.ps1 -Example product/ui_demo -Jobs 4`分别编译成功：Product`20261022-200833-351`／BIN7,971,020B／`ead3a735…`，Demo`20261022-200904-895`／7,722,600B／`5318707d…`，506／456源码与29／22产物字节重哈希一致；主BIN较初版增432B。SDK及子模块锁干净，Python3.13.15／SCons4.10.1／ArmGCC14.2.1与主机工具不变。既有FinSH、RWX／ftab syscall／entry和缺dfu提示保留；无XML／资源变更，未重复官方GUI导出。retained钩子仍在0x200033bc，假分支不调用Flash。先期成功编译被最终进入基线／合并末态补强版替代；[设备轮证据](evidence/2026-10-22/endurance-hardware.json)区分初版通过／失败、新版下载及USB／BLE补验，不混用版本。

## 2026-10-22 长续航模式软件轮

从`9836b21`实现[长续航模式](ENDURANCE.md)，v10／24B保存、KEY1三秒／新USB退出、保留计步与提醒、BLE连接／广播及腕暂停恢复。官方Pro2.0.1 Community经Ctrl+B导出并成功编译预览，LVGL9.4.0；极简页、电池页100%及实际LVGL滚动／中文／确认／退出环检查完成。新增字形检查修复“点”缺字；电池滚动容器前景继承已在XML显式修正并官方重导出，未手改生成C。

GCC15.2.0／CMake4.2.3／Ninja1.13.2，最终完整Debug58/58（24.27秒）、全库保留断言Release58/58（6.57秒）通过。Release先前一次未改动的product_motor段错误保留于独立日志；该目标定点连续10次及随后完整58项通过，未复现，不宣称已修复电机。两项只读复核提出的BLE屏障／回调交错和提醒合并重按／保存反馈问题已修正，定点复核无剩余确定阻断。详细失败与软件边界见[证据](evidence/2026-10-22/endurance.json)。

分别执行`pwsh -NoProfile -File scripts/Build.ps1 -Example product -Jobs 4`及`-Example ui_demo -Jobs 4`，最终Product`20261022-183427-113`／BIN7,970,588B／`27e02ab5…`，Demo`20261022-183529-561`／7,722,560B／`02004873…`均退出0；506／456源码与29／22产物逐项重哈希一致。Python3.13.15／SCons4.10.1／ArmGCC14.2.1、SDK及子模块锁定干净，保留既有FinSH／RWX／ftab syscall／entry与缺dfu提示。Product BIN较灰阶版增7,832B，协议队列每包增4B，无新字库／worker；未测运行时栈峰值。无串口／下载／设备操作，真实按键、无线、Flash重启及功耗另验。

## 2026-10-22 控制中心灰阶底色修正

从`main@2f6d819`进入同版上板验收，用户指出默认圆钮偏蓝，修正控制中心及轻量提示为中性灰；开启蓝色保留。只改本页XML、官方输出及运行时颜色，设置／业务逻辑不改。Pro2.0.1 Community GUI Ctrl+B成功，LVGL9.4.0，100%预览及真实LVGL关闭／开启／提示截图通过；既有`settings_ui`和`ui_navigation`两项Debug回归2/2（3.07秒）。

分别执行`pwsh -NoProfile -File scripts/Build.ps1 -Example product -Jobs 4`及同入口`-Example ui_demo -Jobs 4`，仍调用官方SCons；Product`20261022-151715-051`／BIN`7a313abc…`及Demo`20261022-151812-642`／BIN`528c6743…`均退出0，497／447源码及29／22产物字节重哈希一致，SDK锁保持。链接RWX与缺dfu等既有提示保留；[本轮证据](evidence/2026-10-22/control-center-hardware.json)区分初版`1ab8fd5d…`硬件第一组与本次配色固件的独立设备结论。

## 2026-10-22 控制中心与共用选时

从`ac74f27`实现[九格控制中心](CONTROL-CENTER.md)、定时勿扰与静音偏好，记录v9仍24B；按用户指出的重复选时，将原闹钟的双滚轮与确认按钮抽为`time_picker.xml`供闹钟／勿扰共同使用。Pro2.0.1 Community GUI末次Ctrl+B预览编译成功，LVGL9.4.0，100%检查及实际LVGL九图标／中文／`~100%`／选时与确认框通过。GCC15.2.0／CMake4.2.3／Ninja1.13.2，最终完整Debug55/55（24.89秒）、保留断言Release相关12/12（6.11秒，含闹钟）通过，定点独立复审无剩余阻断。

分别执行`pwsh -NoProfile -ExecutionPolicy Bypass -File scripts/Build.ps1 -Example product/ui_demo -Jobs 4`调用官方SCons。最终Product`20261022-143831-791`退出0／BIN7,962,756B／`1ab8fd5d…`，Demo`20261022-144005-146`退出0／7,717,400B／`991a2889…`；497／447源码及29／22产物逐项重哈希一致。SDK锁／子模块固定干净，Python3.13.15／SCons4.10.1／ArmGCC14.2.1不变，既有FinSH、RWX、ftab syscall／entry及缺dfu警告保留。首轮旧滑条／DND测试假设、长按路由及图像名遮蔽均已修正；用户要求的共用组件后重新完成全部验证，较早成功版本不作为最终候选。完整命令、哈希、失败与未验项见[软件证据](evidence/2026-10-22/control-center.json)。本轮没有串口／下载／设备操作，真实触摸、Flash恢复与定时边界仍待同版验收。

## 2026-10-21 持续1点差显示停滞修复

从`17a9de5`在生产估算器加入可信放电的60秒／有序新ADC等待，保持IIR、曲线、采样、充电和PM；[算法契约](BATTERY-ESTIMATE.md#display-settling-20261021)区分历史基线与新生产回放。复用已配置主机环境，完整Debug55/55（23.24秒）、保留断言Release相关6/6（1.26秒）、独立CPython3.12.9电量工具86项（29.739秒）通过。两组旧生产分别120／109行匹配，新生产只改变预期百分比；缓存、模式未知、时间／序列回绕及支持中断边界覆盖。独立只读审查无剩余阻断。

`pwsh -NoProfile -ExecutionPolicy Bypass -File scripts/Build.ps1 -Example product/ui_demo -Jobs 4`分别调用官方SCons。Product`20261021-230056-732`退出0／BIN7,805,836B／`8a35f2ec…`，Demo`20261021-230228-556`退出0／7,560,656B／`19a4b0a2…`；468／418源码及29／22产物逐项重哈希一致，Demo重编后BIN与上一版相同。Python3.13.15／SCons4.10.1／ArmGCC14.2.1及SDK锁／子模块固定干净。保留既有FinSH函数类型、RWX、缺dfu、ftab syscall／入口警告，所改估算器无新增警告；map中静态`battery_estimator`24B（此前12B），无新timer／worker／Flash或设备I/O。完整可执行命令、版本、警告和清单指纹见[软件证据](evidence/2026-10-21/battery-display-settling.json)。未开串口／下载，实机仍旧诊断BIN；编译和旧数据回放不抵扣新BIN硬件验收。

## 2026-10-21 电量限时RAM诊断（B1）

从`cd3f4aa`实现[可选估算诊断与Product有限记录](BATTERY-ESTIMATE.md#battery-trace-20261021)，不改ADC、曲线／滤波策略、充电控制、SDK或正常采样／PM。GCC15.2.0／CMake3.31.4／Ninja1.13.2，完整Debug55/55（25.56秒）、保留断言Release相关5/5（0.69秒）通过。独立审查指出超长间隔应先按锁内时间过期，修复后Debug／Release受影响各2/2（0.09／0.08秒）通过，定点复核无阻断；覆盖截止／容量、PG补全／去重、start前旧UI帧、跨tick／长间隔及导出时会话更换，控制台极值行小于128B。

官方`Build.ps1 -Example product/ui_demo -Jobs 4`分别调用SCons，最终Product`20261021-185828-667`退出0、BIN7,805,588B／`1d6df1a4…`，Demo`20261021-185858-943`退出0、BIN7,560,656B／`19a4b0a2…`；468／418源码及29／22产物逐项重哈希一致。Python3.13.15／SCons4.10.1／ArmGCC14.2.1及SDK锁不变，SDK／子模块干净。新增命令沿用FinSH签名转换警告，既有RWX／ftab syscall／entry和缺dfu警告保留；首版Product成功构建已由最终锁内时间修复版替代。ARM `trace`为14,352B静态RAM，诊断副本16B；没有新worker／timer／PM请求，未测运行期栈峰值或IRQ耗时。完整命令、清单／日志哈希和失败见[软件证据](evidence/2026-10-21/battery-trace.json)。本轮无串口／下载或设备结果，板上仍为旧`e5b9c342…`；RAM保留及负载恢复窗口归B2。

## 2026-10-21 主页环收尾与缓存诊断

从`17cf239`修复[整页零距离release漏提交](UI-NAVIGATION.md#carousel-scroll-state-20261021)，并准备只读`wf_ui status`取证。完整Debug54/54、全库保留断言的Release54/54通过。默认完整Release52/54的倒计时失败原样保留：既有`product_countdown_host`静态库的NDEBUG移除了stub RT_ASSERT中的调用；使用`cmake -S tests -B artifacts/host/native-wrist-wake-release '-DCMAKE_C_FLAGS_RELEASE=-O3 -DNDEBUG -UNDEBUG'`补核，不改公共CMake或倒计时源码。

本工作树直接调用`pwsh -NoProfile -ExecutionPolicy Bypass -File scripts/Build.ps1 -Example <product|ui_demo> -Jobs 4`，仍为官方SCons。Product`20261021-145119-846`／BIN7,803,048B／`e5b9c342…`，Demo`20261021-145234-419`／7,560,656B／`34b8c078…`均退出0、产物校验通过；464／418源码及29／22产物重哈希一致。SDK／子模块锁、Python3.13.15／SCons4.10.1／ArmGCC14.2.1不变，FinSH callback转换、RTC signedness及链接等警告保留。无串口／复位／烧录，新版触摸及完整单向故障根因未验；命令、哈希、失败和资源见[精简证据](evidence/2026-10-21/carousel-scroll-state.json)。

## 2026-10-20 INT1总路由诊断

从`583c719`在`D:/MY_Desk/project/wristflow-snapshot-hardware`的`codex/wrist-int1-route`增加[显式限时route／PA31读源前后电平](HARDWARE-CAPABILITIES.md#wrist-int1-route)，不改SDK锁、厂商或UI生成物。主机使用GCC15.2.0／CMake4.2.3／Ninja1.13.2，`WRISTFLOW_SDK_ROOT`指向主目录锁定SDK；最终Debug53/53（12.87秒）、Release相关5/5（0.17秒）通过。覆盖CTRL4借用／恢复失败责任、四个其他源起始非零／运行漂移／读取失败、GPIO无效、事件帧保留、期限／取消、status无I/O及计步共存。

沿用本机忽略的`artifacts/build-isolated.ps1`加载主目录已注册SDK环境，再以隔离目录的实际`Build.ps1`调用官方`scons --board=sf32lb52-lchspi-ulp -j4`。首版冷构建成功后补四路由守卫；最终增量Product`20261020-215940-822`退出0、产物校验通过，BIN7,799,628B／`17f1b775…`，461源码／29产物字节哈希一致，未变Demo418／22重核、隔离副本语义相同，未重复编译Demo。Python3.13.15／SCons4.10.1／ArmGCC14.2.1及SDK／子模块锁固定干净；最终增量保留9条`warning:`（3条既有FinSH转换、RWX及ftab的syscall／入口），另有既有缺dfu大写WARNING。腕对象text1894B、状态292B／缓存260B，worker仍6144B，未测运行时栈峰值或传输时长。完整命令、日志／源码／产物哈希和未验项见[软件证据](evidence/2026-10-20/wrist-int1-route.json)。本轮无串口、下载或硬件电平结果。

## 2026-10-20 腕部寄存器与XYZ快照

从`main@b1e16d1`为同一腕会话增加启用前／运行中／停止后新读帧，status仅打印同步缓存，无新worker／命令或检测算法。完整Debug53/53（14.16秒）及保留断言Release相关5/5（0.32秒）通过，含三阶段／传输失败／XYZ符号格式／bank保护、after-only遥测失败和帧中取消／到期；独立审查无剩余阻断。

`pwsh -NoProfile -ExecutionPolicy Bypass -File ./scripts/Build.ps1 -Example product -Jobs 4`调用官方SCons，Product`20261020-195623-368`退出0／产物校验通过，BIN7,798,612B／`df9c37d6…`，461源码／29产物字节哈希一致；未变Demo418源码／22产物重核一致，未重复编译。SDK／子模块锁固定干净，Python3.13.15／SCons4.10.1／ArmGCC14.2.1不变，增量保留原10条FinSH／链接等warning。腕模块text1446B，腕状态168B／缓存140B（较前增108B各一份），既有6144B worker栈未变；未测栈峰值或硬件传输时间。完整证据见[本轮记录](evidence/2026-10-20/wrist-register-snapshot.json)，本轮无串口／烧录／设备验证。

## 2026-10-20 原生腕部限时诊断

从`main@c7dd3c5`新增LSM6DS3TR-C内置AWT配置／锁存源诊断，复用唯一计步worker，不改SDK、UI、公共构建入口或设置格式。完整Debug53/53（13.73秒）及保留断言的Release相关5/5（0.10秒）通过；最终测试包含daily读取成功后腕准备失败的查找／配置双注入，审查无剩余阻断。

`pwsh -NoProfile -ExecutionPolicy Bypass -File ./scripts/Build.ps1 -Example product -Jobs 4`调用官方SCons，Product`20261020-190507-506`退出0／产物校验通过，BIN7,797,820B／`83c9bb50…`，461源码／29产物重哈希一致。UI Demo编入源码未变，复核旧`20261020-165557-466`的418源码／22产物一致，未重复编译。Python3.13.15／SCons4.10.1／ArmGCC14.2.1及SDK／子模块锁不变且干净；增量构建10条`warning:`，新命令额外触发一条已有FinSH类型转换警告，另保留已有链接／入口／syscall警告。腕寄存器模块ARM text1182B，腕状态60B＋缓存32B；不代表运行时峰值。完整命令、源码／产物哈希及资料核对见[精简证据](evidence/2026-10-20/native-wrist-tilt.json)。本轮无串口、烧录或设备效果结论。

## 2026-10-20 真实步数小时图

从`main@c0e5186`扩展同小时可确认区间及v2小时检查点，兼容旧v1总量，不改XML／官方输出、原生参数或SDK锁。Debug52/52（22.94秒）、Release相关5/5（1.29秒）通过；审查补强非零首样本与非零旧桶换日测试后，Debug／Release相关2/2再次通过。实际LVGL确认旧48小时未知、新5仅形成当前小时柱且总量53；源码审查无剩余阻断。

`Build.ps1 -Example product/ui_demo -Jobs 4`调用官方SCons，Product`20261020-165441-652`／BIN`2a1a39aa…`、UI Demo`20261020-165557-466`／BIN`c568c377…`均退出0；459／418源码全部字节相同、29／22产物重哈希一致，SDK及子模块锁定干净。Product14／Demo3条警告，所改文件仅原有RTC signedness两条，小时逻辑无新增警告。ARM符号尺寸与内存／未验边界见[小时图证据](evidence/2026-10-20/hourly-steps.json)；本轮未开串口／烧录，设备仍是旧BIN。

## 2026-10-19 今日步数检查点恢复

基于`main@0d67f92`，按用户每分钟有变化才保存的选择，新增同日部分总量双记录／CRC／写后回读及一次性恢复，不改原生计步参数、XML／官方输出或SDK锁。完整Debug52/52（22.74秒）、Release相关5/5（1.52秒）通过；最后消除新等待比较的符号类型警告后，实际worker Debug／Release各1/1通过，独立只读审查无剩余阻塞。

直接调用`Build.ps1 -Example product/ui_demo -Jobs 6`及官方SCons，最终Product`20261019-212437-661`／7,793,904B／`e7cca572…`、UI Demo`20261019-212258-850`／7,560,536B／`fe351303…`均退出0，459／418源码与29／22产物逐项重哈希一致，map确认恢复／存储接口，SDK／子模块锁定且干净。较早两次Product成功构建被cadence／类型修正替代，未抵扣最终版本。完整命令、哈希、边界和审查修正见[精简证据](evidence/2026-10-19/daily-steps-persistence.json)。本轮未开串口／烧录，实际Flash及重启恢复未验。

## 2026-10-19 原生今日步数接口

从`main@ba92169`接入运行期原生计数／UTC+8今日总量，复用唯一IMU worker及既有页面／组件，不改XML、官方输出、SDK或锁；保存与小时图后续。完整主机Debug51/51（22.10秒）、Release相关5/5（1.54秒）及两项独立只读审查通过；纯日累计、真实worker和真实LVGL绑定分别验证。

直接调用`Build.ps1 -Example product/ui_demo -Jobs 6`，Product`20261019-202037-031`退出0、7,791,648B／`4cd7c09b…`，457源码中443字节一致／14仅LF与CRLF不同；UI Demo`20261019-202351-168`退出0、7,560,536B／`cedcc981…`、416源码一致；29／22产物重哈希，SDK及子模块锁定干净，Product map确认新生产者／日模型／快照接口。原型首轮UI测试新增截图后未恢复滚动位置的测试假设失败已修正；证据含完整命令及哈希，见[计步接口](evidence/2026-10-19/native-daily-steps.json)。无新XML导出、串口、烧录或设备精度／功耗结论。

## 2026-10-19 统一活力指标页面

从`main@eabe3ba`新增官方XML活力长页／数据说明和五组件统一入口，独立显示契约仅供绑定，全天采集另轮。Pro2.0.1／LVGL9.4.0重新导出成功，100%页面及真实LVGL快照／字形／大数检查通过；完整Debug50/50、Release相关5/5及只读审查无阻断。

本工作树直接调用`pwsh -NoProfile -ExecutionPolicy Bypass -File ./scripts/Build.ps1 -Example product/ui_demo -Jobs 6`，底层仍官方SCons。Product`20261019-192724-164`／7,789,596B／`18db1984…`及UI Demo`20261019-192948-540`／7,560,536B／`dd64fd00…`均退出0，454／414源码、29／22产物重哈希一致；map包含新页及绑定，SDK／子模块固定干净。命令、版本、初期测试失败和完整哈希见[证据](evidence/2026-10-19/activity-page.json)。本轮无下载／串口／硬件验证，主机滚动不抵扣真实触摸验收。

## 2026-10-18 电池入口修订

按用户决定仅在Product菜单过滤SYSTEM，电池组件／设置路由和READY保持；XML／生成物／资源不变。真实指针设置入口、列表／三列无电池及已有组件／返回／生命周期相关Debug6/6（7.50秒）、Release Product UI1/1（0.80秒）通过；实际LVGL列表／三列画面检查和只读审查无阻断。

既有隔离包装器调用当前`Build.ps1 -Example product/ui_demo -Jobs 6`和官方SCons，Product `20261018-152731-871`／7,761,984B／`ce007a7e…`，UI Demo `20261018-152755-060`／7,535,936B／`8966481d…`，均退出0、419／383源码及29／22产物重哈希一致，SDK／子模块锁固定干净。完整命令／哈希见[入口修订证据](evidence/2026-10-18/battery-menu.json)；软件轮没有设备操作，先前BIN`7b4c5768…`的用户正常反馈单列在[原版硬件记录](evidence/2026-10-18/battery-page-hardware.json)。

同日PR #91合入`dfe26b1`后，无新源码／编译；419源码／29产物及锁／DryRun／retained钩子重核，用户确认断电池仅USB后COM5首次write+verify退出0。一次仅USB启动、禁充／估算无效、校时读回及allow恢复／自然息屏后15:41:15关闭串口；用户对菜单无电池、设置／组件进入及返回回复“均正常”。[同BIN下载／入口证据](evidence/2026-10-18/battery-menu-hardware.json)只关闭受影响路径，不补新SOC或电气结论。

## 2026-10-18 正式电池主页面

`codex/battery-page`基于`46a2c23`新增独立官方XML及80px数字字体，复用电源快照，不改SDK／充电控制。Pro2.0.1／LVGL9.4.0重新GUI导出与100%预览、真实LVGL七态／字形／`~100%`边界通过；Debug完整CTest45/45、Release相关7/7。首轮旧PLACEHOLDER断言失败，更新正式页READY预期后通过。

隔离包装器调用当前`Build.ps1 -Example product/ui_demo -Jobs 6`及官方SCons。Product `20261018-142914-525`退出0，7,761,984B／`7b4c5768…`，419源码／29产物；UI Demo `20261018-143009-422`退出0，7,535,928B／`f85674e0…`，383源码／22产物，均重哈希一致。实际编译清单和map包含新页面及字体，锁定SDK／子模块干净，工具版本沿用既有环境；完整版本／哈希／命令及失败见[页面证据](evidence/2026-10-18/battery-page.json)。软件轮没有设备操作或硬件验收。

同日软件PR #89合入`71fc716`后的硬件轮未重新构建：原Product419源码／29产物与锁／三镜像DryRun重新核对，用户确认断电池仅USB后COM5首次write+verify退出0。一次RTS仅USB启动、禁充／估算无效、校时与allow恢复／串口正常关闭有证据，实际页面反馈待验；[本版下载记录](evidence/2026-10-18/battery-page-hardware.json)不替代上段编译证据或完整UI／电气验收。

## 2026-10-18 电压估算电量

基于`d9cb294`新增纯C估算及原ADC采样身份／时间，统一现有显示与充电比例环；SDK锁、充电参数和公共构建入口不变。完整主机45/45（21.21秒）及保留断言Release相关6/6（1.11秒）通过。最后修正FULL样本失效后环仍全亮的问题，补实际像素回归，相关Debug1/1（0.83秒）／Release1/1（0.47秒）通过。官方Pro2.0.1 GUI导出／编译成功，LVGL9.4.0，100%预览及实际LVGL多比例／失效帧通过；两轮只读审查已关闭发现项。

隔离包装器调用官方`Build.ps1 -Example product/ui_demo -Jobs 6`及SCons。最终Product `20261018-133643-575`退出0，7,740,016B／`fc4d6703…`，415源码／29产物重哈希一致；UI Demo `20261018-133804-427`退出0，7,513,952B／`067caa99…`，379／22一致。Python3.13.15／SCons4.10.1／ArmGCC14.2.1，SDK及子模块固定干净；既有编译／链接警告保留。首个构建在审查发现环失效问题后主动终止，被最终版本替代；接触表转图脚本首次语法错误已修正。未运行云端基线，没有串口／烧录／设备验证。算法未用本电池校准，源码、编译与精度不可混为一项，详见[契约](BATTERY-ESTIMATE.md)及[精简证据](evidence/2026-10-18/battery-estimate.json)。

随后软件PR #86合入`42a29f5`，用户新确认断电池／仅电脑USB；相同BIN的415源码／29产物及SDK锁、三镜像DryRun复核通过，COM5首次write+verify退出0。仍仅USB的一次150ms RTS取得启动／禁充与无电池估算无效日志，RTC重新校时读回，allow恢复1并自然息屏，13:59:57正常关闭串口。硬件记录PR #87合入`ca25f42`后，用户回报BAT电量页`~91%／4.04V`、无表，换接失时后已连接同步；USB充电`~94%`、比例环／触摸返回／同次不重弹正常，普通页自然息屏KEY1后百分比几乎开屏恢复。记同BIN有界显示／交互通过，非独立定量时延、表测或SOC准确度；此接续没有新源码／编译／设备操作。[本版证据](evidence/2026-10-18/battery-estimate-hardware.json)区分烧录启动、显示、准确度和物理终止。

## 2026-10-17 充电画面软件闭环

从`e526a3f`新增充电周期缓存／邮箱、官方XML覆盖层与触屏／KEY1消费，充电控制参数与SDK锁不变。官方Pro 2.0.1 GUI导出／预览编译成功，日志为LVGL9.4.0，100%检查390×450；固件锁定源`lv_version.h`同为9.4.0。完整主机44/44（20.42秒），最后按住插入补测Debug1/1（0.66秒），Release保留断言相关3/3（0.47秒）通过；最终跨模块只读审查无新阻断。真实LVGL四态快照及字形／几何／原页／提醒／通知／呼吸确认检查通过。

隔离包装器继续调用官方`Build.ps1 -Example product/ui_demo -Jobs 6`及SCons。Product `20261017-220135-981`退出0，7,737,856B／`e9c07669…`，413源码／29产物重哈希一致；UI Demo `20261017-220513-489`退出0，7,513,664B／`d6422209…`，377源码／22产物一致。Python3.13.15／SCons4.10.1／ArmGCC14.2.1，SDK及两个子模块固定干净；原有工具链／SDK链接警告保留，未运行云端基线。本轮无串口／烧录／硬件验证。首轮GUI停滞及测试用例错误、完整哈希和命令见[契约](CHARGING-UI.md)与[精简证据](evidence/2026-10-17/charging-ui.json)。

## 2026-10-17 USB运行期输入事件修正

在共享资源版上修正PA44状态脉冲导致的“已停止／输入变化”：首边沿150ms合并后读PG，活动PG=1只监测，确认PG=0停充并重臂。完整主机43/43（11.31秒）通过后，审查提出的stale事件可能饿死监测已补强，最终相关Debug4/4（0.12秒）／Release4/4（0.10秒）通过；覆盖真实拔插状态序列、重复脉冲不续时、停止优先、pending保留、回绕、未知及故障锁止和持续边沿下原deadline停充。独立只读复核无剩余源码阻塞。

最终Product `20261017-204653-924`编译退出0，7,734,872B／`8a9f7bb6…`，408源码／29产物重哈希一致；未变UI Demo372／22一致，实际LCD优化调用仍进wrapper，强钩子仍在retained SRAM `0x200033bc`，三镜像DryRun退出0。前一`20261017-204557-937`在最后监测补强前编译，被替代且未下载。SDK／UI源码／公共构建入口不变，既有警告保留。用户重新确认断电池、仅电脑USB后，下载`20261017-205021-141`三镜像write+verify退出0；本次不再开串口／额外复位，用户对运行期拔插／息屏步骤回复“现象正常”，后续钳表回报约200mA／波动±3mA。完整充满、限压、温度及终止电流仍未验；本次仅增补反馈，无源码变化或新构建。完整记录及当前实机边界见[精简证据](evidence/2026-10-17/usb-auto-charge.json)和[事件契约](CHARGER-PREFLIGHT.md#usb-input-events-20261017)。

## 2026-10-17 充电与LCD共享资源保护

在入口VIN修正版上增加Product板级适配：通过目标局部的两个链接wrap保护LCD与charger共用电源／I2C2，SDK源码／锁及UI不变。完整主机43/43（18.75秒）、Release保留断言相关3/3（0.08秒）通过，覆盖lease下关屏不切rail／mux、LCD亮时不错误关电、部分配置／归还失败、worker失败持有责任及VIN资格；独立只读审查无源码阻塞。MSVC主机路径使用测试用符号别名，GNU路径实际链接wrap；MSVC路径未在本地执行。

最后将enable停止／截止检查放在共享供电准备之后，注入prepare阶段停止的Debug3/3（0.09秒）／Release3/3（0.12秒）及只读复核通过。最终Product `20261017-202959-849`编译退出0，7,734,688B／`da6a2872…`，408源码／29产物重哈希一致；UI Demo未变，旧372源码／22产物再次一致。最终ELF优化后的`lcd_hw_open.isra.0`／`lcd_hw_close.isra.0`真实调用均进入Product两个wrapper，三镜像DryRun／retained SRAM通过。前一`9b7595ce…`已仅USB下载并验证无电池拒充与自然息屏，但缺最后停止边界，不用于最终充电验收。SDK干净固定，保留已有FinSH／链接警告。

首次新板级测试把“检测输入前准备失败”误期待为会话UNCONFIRMED，改为显式会话准备失败用例后相关及全量通过；首次Product链接将带空格的单字符串LINKFLAGS当成文件而失败，已改为SCons列表并成功重建。首轮反汇编查询未含编译器`.isra.0`后缀未命中，按真实符号确认两个调用点通过；失败产物不具备下载资格。原`7d366c58…`真实启充后通信失败、用户已拔USB，当前新候选实机息屏回归仍待验证；见[共享资源契约](CHARGER-PREFLIGHT.md#charger-lcd-bus-20261017)及[精简证据](evidence/2026-10-17/usb-auto-charge.json)。

## 2026-10-17 启充前VIN历史故障资格确认

基于`origin/main@1b10441`，仅扩展自动入口的纯VIN历史锁存资格确认和日志，保持200mA／4170mV、单一worker、活动故障停充及SDK锁。相关Debug2/2（0.15秒）、Release保留断言2/2（0.12秒）通过：覆盖两次禁充等待、持续／新故障、PG／ADC／参数／I/O失效、逐笔取消、等待中停止／截止／输入边沿，以及最终enable拿锁边沿；无资格时38笔、资格时56笔事务均验证。只读Sol复核修正了新增路径测试计数缺口，最终37–56故障／取消及service锁+57均已补强。

Product `20261017-195201-254`编译退出0、7,733,728B／`7d366c58…`，406源码／29产物重新哈希一致；UI Demo源码未变，沿用`15bc9bf3…`并复核372源码／22产物一致。三镜像DryRun及retained SRAM位置检查通过；没有修改SDK／公共构建入口或UI，未重复全量42项或运行云端基线。编译保留既有FinSH函数指针、RWX／newlib桩及entry链接警告。现场原版故障与修正版下载／验证分别见[充电契约](CHARGER-PREFLIGHT.md#vin-entry-qualification-20261017)及[精简证据](evidence/2026-10-17/usb-auto-charge.json)，不能由编译通过认定已充电。

用户确认断电池仅USB后，两次sftool在stub连接阶段返回101、均无镜像verify完成；用户拔USB重接后第三次`20261017-195900-567`三镜像write+verify退出0。受控150ms RTS后固件／LCD／触摸初始化正常，无电池约177mV仍按电压保护禁充，REG02=18／PG=1；该次未触发历史VIN资格分支。RTC回到2000年后以当前UTC校时并读回，hold已恢复allow=1，串口正常关闭。没有手动start或实际电流／温度数据，接BAT＋USB验收待用户反馈。

## 2026-10-17 USB自动充电与状态反馈

基于`979174a`，新增项目PA44插拔检测，扩展同一charger worker及真实状态UI；SDK锁、厂商驱动、XML／生成物与公共构建入口不变。完整主机42/42（13.47秒）后，输入代次／计时保护及最终200mA增量均定点重验：最终Debug2/2（0.21秒）、Release保留断言2/2（0.16秒）；此前包含检测及真实LVGL的Release4/4（0.62秒）通过，200mA未改变UI源码。真实LVGL四态渲染和中文全字形已检查。只读审查发现并修正stop／拔线并发事件丢失与已接受手动请求丢失，后续200mA编码／写序／读回审查无阻塞。

最终200mA Product `20261017-184542-837`为7,733,568B／`d74f5c2a…`，406源码／29产物重新哈希一致；UI Demo `20261017-183338-648`为7,512,440B／`15bc9bf3…`，372源码／22产物重新哈希一致，两目标编译退出0。隔离包装器复用官方`Build.ps1 -Example product/ui_demo -Jobs 6`及SCons，ArmGCC14.2.1／Python3.13.15／SCons4.10.1，SDK固定干净。三镜像DryRun和retained SRAM位置检查通过。用户确认断电池／仅USB后，Product 三镜像write+verify退出0；受控150ms RTS启动读取成功，LCD／触摸初始化成功；无电池VBAT约178mV，自动会话按电压策略保持禁充。初轮UI旧预期失败及Release新目标因NDEBUG删除assert表达式而失败均已修正；所有本轮80mA BIN已被200mA候选替代。完整命令、哈希及未测边界见[本轮证据](evidence/2026-10-17/usb-auto-charge.json)，行为／现场条件见[充电契约](CHARGER-PREFLIGHT.md#usb-auto-charge-20261017)。

## 2026-10-17 当前提醒振动会话

从`ae68afd`接入闹钟／倒计时当前显示条目的后台节奏／所属ID取消，保留SDK锁、配置、XML／生成物和公共构建入口。完整CTest41/41（11.59秒）、Release保留断言的相关3/3（1.36秒）通过；主代理补停止／到期入口竞态后，最终motor Debug1/1与Release1/1各0.09秒通过。实际LVGL覆盖六源队列、同条合并／再次亮屏不补播、勿扰／关闭、重来复用身份、拒绝及生命周期取消；复用既有组件／字体，真实渲染检查通过。独立只读UI路由及后端因果审查的阻塞已修正并定点复核。

首轮主机39/41来自新UI用例将1秒倒计时只等32ms、误用控件名，修正后3/3及全量通过。进一步停止窗口注入曾1/1失败：step判断到期后、turn_off捕获停止序列前到来的stop被当自然到期；入口将未处理停止优先转取消，补强后Debug／Release通过。首Product虽编译成功，但缺此最后保护，保留旧BIN和清单、明确被替代且未下载。

最终Product `20261017-150950-854`为7,731,440B／`dd2a9c73…`，404源码／29产物重哈希一致；UI Demo `20261017-150605-884`为7,511,904B／`db451793…`，372源码／22产物一致，两目标均退出0。命令仍由隔离包装器调用`Build.ps1 -Example product/ui_demo -Jobs 6`及官方SCons，ArmGCC14.2.1／Python3.13.15／SCons4.10.1，SDK及子模块干净锁定；既有watch_core／SDK LVGL／product_services／FinSH及链接警告保留，未运行云端基线。三镜像DryRun通过；其后两次下载中断无verify完成，恢复写入三镜像verify退出0。启动禁充／默认OFF和显示恢复通过，标准／增强短提醒及关闭停止有用户确认；增强30组自停／保留画面、独立闹钟自然到期／关闭与关闭档仅屏幕也已分项确认；实际供电变化、未形成混合队列及其余边界在证据中单列。完整命令、哈希、失败与边界见[本轮证据](evidence/2026-10-17/reminder-vibration.json)。

## 2026-10-17 振动设置与有界体验

基于`32d3c93`，只改三档设置、v7／24B迁移及既有motor worker的预览两段／GAP和按ID取消；SDK锁、配置、XML／生成物与公共构建入口不变。完整CTest41/41（19.03秒）、补强旧格式默认及configure／提醒／销毁取消后的相关2/2（2.40秒）通过。Release保留断言，相关4/4（1.08秒）及最终补强2/2（1.05秒）通过；实际LVGL指针、字形、档位和底部滚动快照已检查，两个只读源码审查无阻塞。

隔离包装器调用现有`Build.ps1 -Example product/ui_demo -Jobs 6`和官方SCons，两目标均退出0。Product `20261017-141909-762`为7,729,888B／`ce4912c5…`，404源码／29产物重哈希一致；UI Demo `20261017-142351-373`为7,511,608B／`c3e56a4d…`，372源码／22产物一致。Arm GCC14.2.1／Python3.13.15／SCons4.10.1，SDK及子模块固定；既有watch_core枚举、LVGL潜在空指针、product_services符号比较、FinSH和链接／strip警告保留。未运行云端基线。

首次Release调用误用不存在的target，Ninja在编译前退出1，按真实target重跑通过；环境默认Python无Pillow／pyserial，分别复用内置图像环境和已安装SDK串口环境，没有安装依赖。三镜像DryRun通过后，用户确认断电池／仅电脑USB、人在旁；COM5 write／verify退出0，启动禁充、默认OFF及LDO3 EN0已回读。设置体验／关闭停止／普通重启恢复及显示息屏后hold软件亮屏已有用户确认；未验KEY1／物理DEEP。首段错过息屏窗的UART无回执及后续恢复保留，末段allow1、串口正常关闭。命令、完整哈希、失败与分层结果见[本轮证据](evidence/2026-10-17/vibration-settings.json)。

## 2026-10-16 电机LDO3供电前置

基于`585c988`扩展motor prepare及板级LDO3临时借用／精确归还，未改SDK、锁、配置、XML／生成物或公共构建入口。最终相关Debug2/2（0.10秒）／Release2/2（0.09秒）通过，Release保留断言；覆盖准备期间取消／到期、部分写失败、LOW与归还失败重试、原轨借用、SET冲突及其他rail保留。RGB启用编译拒绝与最长107B状态行检查通过，独立源码审查无阻塞。

隔离包装器调用现有`Build.ps1 -Example product -Jobs 6`及官方SCons，`20261016-185159-856`退出0；404源码／29产物重哈希一致，BIN7,728,496B／SHA-256`4df9a03d1dc4efbda10c2c35ad163b16534e21e657d29812c67e219114931acf`。UI Demo编入源码未变，沿用`20261015-195844-577`并重哈希372／22一致，未再编译／下载。SDK／工具版本不变，既有LVGL／watch_core／FinSH／链接警告保留，无本轮失败，不运行手动云端基线。下载与设备观察独立见[供电证据](evidence/2026-10-16/motor-supply.json)，不能由编译推断物理启停或电气余量。

## 2026-10-16 电机供电只读诊断

从`origin/main@af24263`新增Product板级`wf_motor_power`，单次读取PERI_LDO后报告两路LDO请求位；未改motor服务状态机／启停、SDK锁／厂商、XML／生成物、配置或公共构建入口。相关motor／board Debug2/2（0.12秒）、Release2/2（0.11秒）通过，Release保留断言；测试直接用锁定SDK的SF32LB52X pmuc.h，覆盖两路全部EN／PD／code、寄存器／GPIO无写、单次快照与打印期间变化、无效参数零读及128B行长。

初稿误将VOUT2标为LDO2，`20261016-161200-228`虽编译成功但未下载；SDK启动文档及官方DS5203原理图复核后改为两路并列读回，确认设计VOUT2来自LDO3。最终隔离包装器调用官方SCons的`Build.ps1 -Example product -Jobs 6`，`20261016-182526-656`退出0，404源码／29产物重哈希一致，BIN7,727,960B／SHA-256`a419023ad5fd40545d8b11e3b337e195241b863afce9492693ff50d39a3ecbff`；UI Demo编入源码未变，旧372／22重哈希一致，未重复编译。SDK／工具版本与下节相同，既有SDK／FinSH类型转换／链接警告保留，未运行手动云端基线。

用户再确认仅USB后，三镜像DryRun及write／verify退出0；启动禁充／默认OFF与两次LDO请求位回读通过，LDO3 EN=0；PM许可恢复、正常关闭。没有新的pulse、实际电压／电流或UI／KEY1验收。完整命令、清单、修正和硬件边界见[只读诊断证据](evidence/2026-10-16/motor-power-readonly.json)。

## 2026-10-16 手动限时电机软件

基于`origin/main@600e03b`，隔离`codex/motor-pulse`新增PA20默认OFF、显式1–250ms单脉冲、截止／取消、故障OFF与IDLE约束；不改SDK／锁、公共构建入口、XML／生成物或设置格式。完整主机CTest41/41（17.06秒）通过；补充`rthw.h`后相关Debug2/2（0.10秒）、Release2/2（0.09秒）再验通过，Release保留断言。覆盖截止／stop插入、部分ON失败、OFF失败及启动资源失败组合，GPIO测试核对LOW预装与锁存器语义。

本机隔离包装器调用当前`Build.ps1 -Example product -Jobs 6`，底层官方SCons，Arm GCC14.2.1／Python3.13.15／SCons4.10.1。最终Product `20261016-114657-656`退出0，404源码／29产物重哈希一致，BIN7,727,484B／SHA-256`cd88555bbc45aaec41093225c2091b2a8989dc8bb791e4a6e85e8da5e13f9ab5`。UI Demo编入源码未变，沿用`20261015-195844-577`并重哈希372源码／22产物一致。配置PM／ADC1开启、SDK charger／motor／vibrator与standby关闭，tick1000Hz。

首轮Product因缺少中断接口`rthw.h`退出1，补齐后重编译通过；独立审查发现启动补偿OFF失败未持有PM，已修正并补测、复核关闭。既有SDK／watch_core／RTC／FinSH／链接警告保留，新增MSH命令沿用SDK导出宏的类型转换警告。软件交付阶段未运行云端基线或操作设备；同日先沿用此BIN完成仅USB下载verify及[默认OFF启动](evidence/2026-10-16/motor-default-off.json)，该段未启振；随后又按明确授权发[一次20ms请求](evidence/2026-10-16/motor-first-pulse.json)，数字到期／stop后OFF有日志、实际振感未确认，两段均未新构建。具体编译命令／失败／哈希见[精简证据](evidence/2026-10-16/motor-pulse.json)，行为与物理时限边界见[电机契约](MOTOR-PULSE.md)。

## 2026-10-15 设置保存可靠性

基于`origin/main@12ca75a`，隔离`codex/settings-save`新增独立保存worker，偏好设置写后核验、按请求代次发布结果、每请求最多三次尝试，空闲事件无限等待；复用现有UI控件和中文字库反馈／手动重试。GCC15.2.0／CMake3.31.4／Ninja1.13.2全主机CTest39/39（19.03秒），保存服务Release1/1（0.11秒）通过；真实LVGL指针覆盖两条重试入口，三态快照及缺字检查通过。首次组件用例因旧自动重试预期失败，修改为终态停查／手动重试；随后字形检查发现缺“点”，复用现有notification_22后通过。

现有本机隔离包装器顺序调用当前`Build.ps1`的Product／UI Demo，底层仍为官方SCons `--board=sf32lb52-lchspi-ulp -j6`，Arm GCC14.2.1／Python3.13.15／SCons4.10.1。Product `20261015-195505-636`退出0、401源码／29产物重哈希一致，主BIN7,725,544B／SHA-256`310ad9fe4a986bd9f9a6d7ba795b7f349ce4acbdb7bbda4304176d1def971478`；UI Demo `20261015-195844-577`退出0、372源码／22产物一致，主BIN7,510,840B／SHA-256`b1b2e121615d686e9867630a675b7fe8a4ee934cbb44696bffdd53ea908134ff`。

SDK／锁／工具链、XML／生成物、记录格式及公共构建入口未改；既有watch_core／RTC signedness／SDK／FinSH／链接警告保留。未运行云端基线、未打开设备、未下载；不能由事件等待或编译推得Flash断电保证、实际唤醒／触摸或功耗数值。接口和边界见[保存契约](PRODUCT-SETTINGS.md#save-reliability-20261015)，准确命令与本机产物记录见[精简证据](evidence/2026-10-15/settings-save.json)。

## 2026-10-15 手动限时充电软件

从`origin/main@719d3e1`在隔离`codex/charger-manual`实现显式1–60秒启停／后台截止、参数／故障监测、停充未确认和共享ADC同步；不改SDK锁、厂商、公共构建入口、XML或生成物。GCC15.2.0／CMake3.31.4／Ninja1.13.2主机最终38/38（10.85秒），Release相关五目标5/5（0.40秒）通过；覆盖每笔启充传输失败、部分写副作用、stop／截止插入、计时回绕、终止配置／故障位、停止失败保留IDLE，以及拿锁期间到期／取消时不发enable。

复用本机隔离包装器调用当前`Build.ps1`，底层官方`scons --board=sf32lb52-lchspi-ulp -j6`，Arm GCC14.2.1／Python3.13.15／SCons4.10.1；最终Product `20261015-164027-232`退出0，399源码／29产物重哈希一致，BIN7,724,152B／SHA-256`81e594e33646d0fd1a56e2d4ee291ae72ffd420fe21075c3d35ca608840391d0`。UI Demo编入源码未变，旧`135438-944`的372源码／22产物重哈希一致，无重复构建。三镜像DryRun、强钩子SRAM`0x200033BC`及false路径直接到`0x2000345A`返回均通过；ADC1开启、SDK自动charger／standby仍关闭。

首轮一条测试计数断言失败已修正；独立审查指出的拿锁后启充窗口已关闭并补测；初次构建新signedness警告和末尾空行已处理后重新编译／核对。既有SDK／FinSH／链接警告保留。未运行云端基线，没有烧录、串口或启充；当前设备仍为`a9918aa2…`。完整命令与精简证据见[手动充电记录](evidence/2026-10-15/charger-manual.json)，接口与物理截止／温度边界见[充电契约](CHARGER-PREFLIGHT.md#manual-charge-20261015)。

## 2026-10-15 电源观测与显示

**异步修正版**：睡醒失败后将采样移入Product事件线程，首帧前只读缓存，ADC先于PG发布；36/36主机测试（10.52秒）及最后服务头文件补足后1/1通过，涵盖五秒慢读、UI无I/O、息屏不采样、事件合并、epoch迟到拒绝及IDLE配对。初次编译缺`rthw.h`声明已修正；Product `20261015-143554-331`退出0，396源码／29产物重哈希一致，主BIN7,721,336B／SHA-256 `a9918aa2ffe3e48f557d990083e86f53db38b2b4e81913d324cc869f2294d93e`。UI Demo编入源码未再变化，沿用下方`135438-944`并重哈希372源码／22产物一致，不重复编译。三镜像DryRun／retained SRAM检查再次通过，独立审查无阻塞；修正版硬件结果另记，不能把源码通过等同睡醒通过。

从 `0cfd857` 的隔离工作树 `power-status/wristflow` 接只读PG／VBAT ADC，Product显式开启ADC1，SDK charger仍排除；原禁充事务、SDK锁、XML／官方生成输出和公共构建入口不变。沿用本机隔离包装器调用当前 `Build.ps1`，底层仍为官方 `scons --board=sf32lb52-lchspi-ulp -j6`，Arm GCC14.2.1／Python3.13.15／SCons4.10.1。

第一版同步候选 Product `20261015-135417-382`、UI Demo `20261015-135438-944` 均退出0，395／372源码和29／22产物重哈希一致；主BIN为7,720,624／7,510,120B，Product SHA-256 `d4f17491699b5fcdebd98b91e5d041a61064a5413c12ef6672e2d3c834679648`。此前更早候选由本条替代；此版后来睡醒回归失败，正在用异步采样修正，不作为最终交付固件。没有重新安装或升级工具链。

GCC15.2.0／CMake3.31.4／Ninja1.13.2主机CTest35/35（17.64秒）通过，涵盖实际采样源的读失败／打开关闭、独立有效位、百分比演示兼容、已有业务回归；最后关于页滚动取景后Product UI额外1/1通过。实际LVGL渲染检查两种表盘、电量页及USB状态、关于供电行、控制中心单行文案；控制中心换行已修正并增加高度断言。链接检查确认强钩子在retained SRAM `0x200033BC`，DEEP false分支直接到 `0x2000345A` 栈恢复／返回，无Flash调用；SDK自动启充符号未链接。三镜像DryRun通过，不打开设备。

准确命令、精简结果、失败／修复与独立设备记录见[电源证据](evidence/2026-10-15/power-status.json)；成功编译不能替代真实采样、插拔／睡醒或电压表对照。未运行云端基线，不据此声明电压精度、充电电流、续航或功耗通过。

## 2026-10-14 Product 禁充参数准备

从 `54aac18` 的隔离工作树 `charger-limits/wristflow` 构建，Product 冷启动在禁充状态下请求名义 4170mV／80mA；SDK 锁、厂商、UI／生成物和公共构建入口不变。最终官方 SCons 增量构建 `20261014-211019-125` 退出 0，Arm GCC 14.2.1，391 份源码／29 个产物重哈希零差异，BIN 7,716,696 B、SHA-256 `0794fb9dbed939b0ad325db4db76a27d4fc8365ec15c20c9c1fb9cccd364c9dc`。较早 `20261014-210402-423` 后诊断文字变更，最终增量结果取代其交付身份。

GCC 15.2.0／Ninja Debug、Release 的 `aw32001_inhibit` 目标构建及 CTest 各 1/1 通过。链接布局检查通过，强钩子 retained SRAM `0x200033BC`，false 路径只到 SRAM `0x2000345A` 栈恢复／返回；SDK 自动启充入口排除，standby 关闭，PSRAM 私有堆保留。成功编译与 USB 启动／实物电流证据分开，准确命令、产物和后续验收见[本轮证据](evidence/2026-10-14/charger-limits.json)与[充电前置](CHARGER-PREFLIGHT.md)。未运行云端基线，未安排电池＋USB 同接或充电。

## 2026-10-14 Product 默认禁充与诊断

基线 `e31c8c5`，隔离工作树 `charger-preflight/wristflow`。项目强钩子替换板级默认启充，Product 配置排除 SDK charger；没有改厂商、SDK 锁、UI／生成物或公共构建入口。相关契约、硬件条件与精简证据见[充电前置](CHARGER-PREFLIGHT.md)。

忽略的本地环境适配器调用当前 `scripts/Build.ps1`，最终仍为官方 `scons --board=sf32lb52-lchspi-ulp -j6`；初次和 BUSY 检查后构建退出 0。首候选 `20261014-183434-670` 的钩子误放 Flash，后来改为 retained SRAM；RAM 修正版 `20261014-190310-736` 退出 0，Arm GCC 14.2.1，391 源码／29 产物重哈希一致，主 BIN 7,715,624 B、SHA-256 `3c2985b475467965763ac566f69a5cfb8e0e1d3cd627399727be24fa76e9d1c2`。配置／map／nm 确认项目强 BSP_PowerUpCustom 在 SRAM `0x200033BC`，SDK AW 初始化／使能入口排除；布局脚本通过修正版并拒绝首版 ELF，实际 false 路径无 Flash 调用。独立 bootloader 的 MSP 反汇编另存本机证据，不把 Product 覆盖误套到该镜像。

GCC 15.2.0／Ninja 主机目标 `aw32001_inhibit` 的最终 Debug、Release 构建与 CTest 各 1/1 通过，覆盖传输故障、回读失效和无启充写入。收尾已将该目标加入现有 `UNDEBUG`／超时列表，Release 断言保留；命令见精简证据。两候选当时仅 USB 的 KEY1 回归均失败，不能以构建通过代替设备验收；后续同一 RAM 修正版通过仅电池页面／两次 KEY1，有界结论及供电限制见充电前置。SDK 的固定 BUSY 等待不能用传入 20ms 冒充完整硬件时限，未执行充电台架或电机操作。

独立对照工作树 `charger-compare/wristflow` 从同一基线仅增加晚期 `wf_ceb` 诊断，保留 SDK 初始化与旧 SRAM 钩子；`20261014-193546-001` 构建退出 0，388 源码／29 产物重哈希一致，主 BIN `3abe168d…`。与已验 PSRAM 构建源码对比只多一份诊断源文件。仅 USB 取证复现 CEB=1 下 KEY1 不亮、IDLE 下串口响应及软件唤醒正常；该对照固件不作为生产禁充交付。重新写入 RAM 修正版前再次核对其 391 源码／29 产物，无变更／哈希偏差；没有为未变的固件重复构建。

## 2026-10-14 Product LVGL PSRAM 堆修复

基线 `a358830`，隔离工作树 `battery-freeze/wristflow` 的 Product [配置](../apps/product/project/proj.conf)启用锁定 SDK 已有的 LVGL PSRAM 私有堆，大小沿用该选项默认的 2048KiB；UI 缓存、XML／生成 C、SDK 锁和厂商源码不变。已有 SRAM 分配断言与本轮证据见[精简记录](evidence/2026-10-14/freeze-diagnostic.json)。

本机复用已注册环境，以忽略的 `artifacts/build-isolated.ps1 -Example product -Jobs 6` 调用本工作树当前 `scripts/Build.ps1`，最终仍为官方 `scons --board=sf32lb52-lchspi-ulp -j6`。Product `artifacts/product/20261014-162842-722/result.json` 退出 0，387 份源码和 29 个产物逐项重哈希一致；Arm GCC 14.2.1／SDK 与子模块锁保持，既有警告保留。没有重装环境、修改公共构建入口或运行不覆盖该 RT-Thread 分配路径的主机用例。

生成配置实际启用私有堆；新 map 把 2MiB 堆放在 `0x60000000`，framebuffer 紧接 `0x60200000`，区域终点 `0x60255b18` 低于锁定板型的 PSRAM 链接上限，未重叠。主 BIN 为 7,717,628 B，SHA-256 `f7e3417b6b867700e00b4840c5c34153065b3a2075b58b9b8ed8d96b96464b7f`。编译／链接不能代替物理容量、DEEP 保持和实际分配验证；本轮三镜像 write／verify 与启动已单独记录，组合页面及休眠回归仍按实际结果验收。

## 2026-10-13 通知归组与历史构建

实现锚点 `0ddcd89`，沿用元数据 `a94efc5` 与锁定 SDK。主机 CMake／Ninja 使用 UCRT64 GCC，完整 CTest 33/33（19.71 秒）；真实 LVGL 覆盖两人 A/B/C、历史排序、入口和阅读位置、手机单 ID 删除、本地整组删除及长正文无关更新。Pro 2.0.1／LVGL 9.4.0 初次 GUI 导出停在清理阶段，正常重开后一次 Ctrl+B 成功，输出 `Project compiled successfully`；实际固件 LVGL 同为 9.4.0。未手改生成 C 或替换 SDK。

顺序运行隔离包装器 `-Example product -Jobs 6`／`-Example ui_demo -Jobs 6`，底层仍为官方 `scons --board=sf32lb52-lchspi-ulp -j6`。Product `20261013-214151-357`、UI Demo `20261013-215003-613` 均退出 0，387／370 份源码与 29／22 个产物逐项重哈希一致，主 BIN 为 7,715,508／7,509,680 B。Product ROM／RAM 余量为 614,016／292,012 B，较前置元数据主 BIN 增加 1,544 B；链接余量不等于运行时 heap／栈峰值。SDK／子模块干净且锁定，Python 3.13.15／SCons 4.10.1／Arm GCC 14.2.1，既有警告保留。日志与图片在本轮隔离工作树的忽略 `artifacts/`，设备结果单独见[通知专题](NOTIFICATION-UI.md#notification-groups)。

## 2026-10-13 通知元数据保存构建

基线 `7212b23`，隔离分支 `codex/notification-history`，源码锚点 `a94efc5`。相关主机协议／队列／通知 UI／天气服务／天气 UI 5/5（1.89 秒），补原子性断言后协议 1/1（0.12 秒）通过。沿用现有隔离包装器，顺序执行 Product、UI Demo 的 `-Jobs 6`，官方 SCons 与 SDK／子模块／工具锁不变；未更换公共入口、重装环境、编译手机 APK 或触碰 XML／官方生成输出。

Product `20261013-195955-112`、UI Demo `20261013-200407-252` 均退出 0；383／366 份源码及 29／22 个产物逐项重哈希匹配，主 BIN 为 7,713,964／7,508,312 B。Product map 中 phone 与 notifications 分别增加 3,044 B，新诊断副本 480 B；含对齐的 `.bss` 增量 6,584 B，主程序 ROM／RAM 报告余量 615,615／292,012 B。Product 主快照仍在静态 SRAM，UI view 的 snapshot 容量增加 3,044 B，主栈预留仍 8,192 B；链接报告不是运行时 heap／栈峰值证明。完整版本、镜像与独立设备结果在[通知专题](NOTIFICATION-UI.md#notification-metadata-storage)记录。既有 SDK／FinSH／watch_core／链接警告保留。

## 2026-10-13 固件 AQI 接收显示构建

基线 `9b80a46`，隔离分支 `codex/weather-aqi`，固件源码锚点 `c9be245`。协议／队列／天气服务／实际 LVGL 主机 4/4 通过，补整数上界和非有限值断言后协议 1/1 通过；当前页与指数页的 126 实际渲染已检查。最终审阅仅修正 UI 测试的太阳页快照定位，UI 1/1（0.67 秒）重跑通过，固件源码未变。使用既有隔离包装器分别以 `-Example ui_demo -Jobs 6` 和 `-Example product -Jobs 6` 复用主目录锁定 SDK 与官方 `scons --board=sf32lb52-lchspi-ulp -j6`，没有修改公共构建入口或工具锁。

UI Demo `20261013-190844-717` 与 Product `20261013-191154-343` 均退出 0，383／366 份源码和 29／22 个产物逐项重哈希一致；主 BIN 分别为 Product 7,712,988 B、UI Demo 7,508,312 B。SDK／子模块仍锁定且干净，Python 3.13.15／SCons 4.10.1／Arm GCC 14.2.1；已有 SDK／FinSH／watch_core／链接警告保留。隔离工作树直接 Build 因 SDK 未初始化停在预检查；复用既有包装器后，并行环境导出曾触发 Product 的 WinError 5，改为完成 UI Demo 后顺序编译 Product 即通过，没有重装 SDK。完整镜像哈希、失败和硬件独立状态见 [精简证据](evidence/2026-10-13/weather-aqi.json)及[天气专题](WEATHER-UI.md#weather-aqi-display)。

## 2026-10-13 Gadgetbridge 测试包入口

本轮 Android 扩展与 Product 固件构建分开；方法见 [手机扩展](../integrations/gadgetbridge/README.md)，工具参数来源为[扩展锁](../integrations/gadgetbridge/upstream.lock.json)，不调整 `sdk.lock.json`。编译、测试、失败和真实投递以本轮证据记录为准，现有固件构建方法保留。构建脚本不安装 APK 或烧录。

最终 `20261013-163456-533` 构建退出 0（2m33s），辅助类 Robolectric 4/4、协议相关主机 2/2 通过；APK 0.94.0-wf-meta1／SHA `f844c676…` 的签名、独立包名和三项 provider authority 核对通过。锁定上游加补丁的临时干净 index 应用核对通过。AGP 自定义测试 task、网络 DNS／Robolectric 下载失败均已修正并重跑；测试运行使用已知的独立缓存下载配置，未改变上游依赖版本。命令、配置边界、完整哈希、手动安装及真实数据证据见 [精简记录](evidence/2026-10-13/notification-metadata.json)。没有更换固件工具链或公共构建入口，未新增 Product 编译／烧录或云端基线。

## 2026-10-12 呼吸圆环旋转修订构建

基线 `bba01b0`，隔离分支 `codex/breathing-usb`。沿用锁定 SDK／子模块、GCC 15.2.0／CMake 3.31.4／Ninja Debug，最终 CTest **32/32**（11.83 秒），包括旋转方向、三层一致、精确 360° 归一化及暂停／恢复。SDK Python 3.13.15／SCons 4.10.1／Arm GCC 14.2.1 的 Product 与 UI Demo 均退出 0；383／366 份源码及 29／22 个产物重哈希一致。Product 主 BIN 7,711,380 B，UI Demo 7,508,264 B；既有 SDK／其他文件及链接警告保留，旋转 view 没有编译警告。只改手写 runtime，XML／官方生成输出未变；实际 LVGL 动画、命令、完整镜像哈希及测试修复见 [BREATHING 第三轮](BREATHING.md#round3)与[旋转软件证据](evidence/2026-10-12/breathing-rotation.json)。编译与设备结果分开记录。

## 2026-10-12 呼吸训练第二轮构建

基线 `5e01d05`，隔离分支 `codex/breathing-product`。最终 GCC 15.2.0／CMake 3.31.4／Ninja Debug CTest **32/32** 和两个严格 core 用例通过，四张实际 LVGL 覆盖／恢复帧已留证。SDK Python 3.13.15／SCons 4.10.1／Arm GCC 14.2.1，Product 与 UI Demo 均退出 0、镜像清单校验通过，383／366 份源码及 29／22 个产物重哈希一致；SDK／子模块锁不变且干净，XML／官方生成输出未变。命令、v6 配置兼容、镜像哈希、失败修复与硬件未验范围见 [BREATHING 第二轮](BREATHING.md#round2)及[精简证据](evidence/2026-10-12/breathing-round2.json)。没有新增云端运行、串口、烧录或设备结论。

## 2026-10-11 呼吸训练第一轮构建

基线 `f250eb9`，隔离分支 `codex/breathing-ui`。Pro 2.0.1／固定 LVGL 9.4.0 官方 GUI 导出及五页 100% 预览通过；最终 CMake 3.31.4／GCC 15.2.0／Ninja Debug 主机 31/31 与严格 core 通过。Product `artifacts/product/20261011-222319-329/result.json`、UI Demo `artifacts/ui_demo/20261011-222515-154/result.json` 均退出 0、镜像校验通过；383／366 份源码及产物重哈希一致，官方清单 106 份 C 在两端实际编译数据库中全部匹配，字体链接核对通过。Product 主 BIN 7,710,436 B，UI Demo 7,507,392 B。完整哈希、复现方法、失败与最终布局覆盖关系见 [BREATHING](BREATHING.md#第一轮记录)和[精简证据](evidence/2026-10-11/breathing-round1.json)。本机复用已锁定 SDK，Product Base64 从官方 `SIFLI_SDK` 根解析；没有 SDK／子模块升级、手动云端运行、烧录或设备结论。

## 2026-10-11 闹钟列表末尾提示修订构建

沿用 `codex/alarm-usb` / `e5928d25`、既有隔离包装器和官方 SCons。两条提示移入闹钟滚动列表，官方 Pro 2.0.1 / LVGL 9.4.0 GUI 导出成功并保存 100% 预览；实际 LVGL 顶部及滚到底帧按 1:1 核对。受影响 UI 2/2、全主机 CTest 29/29 通过，最终日志 `artifacts/alarm/usb-round3/ctest-scroll-footer-final.log`。Product `artifacts/product/20261011-193101-667/result.json`、UI Demo `artifacts/ui_demo/20261011-193211-417/result.json` 均退出 0、产物校验通过；接续逐项重哈希 357 / 340 份源码及 29 / 22 个产物匹配，SDK / 子模块和工具锁未变。Product 主 BIN 7,663,276 B / `499ac4db1336d88928f9adaaa4e2fea406254b6c74067f2c71e5c1f4b8fb02ea`。本条覆盖下方容量修订版的当前布局证据，旧记录保留其版本；完整镜像与设备观察见 [ALARM 第三轮](ALARM.md#round3)及精简证据的 `scroll_footer_revision`，编译不代替真机验收。

## 2026-10-11 闹钟容量反馈修订构建

基线 `e5928d25`，隔离分支 `codex/alarm-usb`；满五条隐藏加号、独立底部上限文案和“只”字补齐，经官方 Pro 2.0.1 / LVGL 9.4.0 GUI 导出 / 编译成功。受影响 UI 2/2、全主机 CTest 29/29 通过，真实 LVGL 满容量及等待校时帧按 1:1 核对。Product `artifacts/product/20261011-190404-016/result.json` 与 UI Demo `artifacts/ui_demo/20261011-191004-850/result.json` 均退出 0、产物校验通过；357 / 340 份源码及 29 / 22 个产物逐项重哈希匹配，SDK、子模块和工具锁未变。主 BIN 分别为 7,663,068 B 和 7,460,024 B；完整镜像标识及修订版设备进度见 [ALARM 第三轮](ALARM.md#round3)。沿用既有隔离包装器 / 官方 SCons，没有新云端基线；编译结果不代替屏幕与设备验收。

## 2026-10-11 闹钟第二轮构建

基线 `269c37b`，隔离分支 `codex/alarm-product`；官方 Pro 2.0.1 / LVGL 9.4.0 GUI 导出成功。最终 GCC 15.2.0 / CMake 3.31.4 / Ninja Debug CTest **29/29** 和三个严格 core 用例通过，五张真实 LVGL 状态 / 提醒帧按 1:1 核对。Product 与 UI Demo 使用既有官方 Build / SCons 逻辑均退出 0、产物校验通过，357 / 340 个源和 29 / 22 个产物重哈希一致；SDK / 子模块和工具锁不变。命令、镜像哈希、GUI 再检查限制、失败修复和硬件未验范围见 [ALARM 第二轮](ALARM.md#round2)及[精简证据](evidence/2026-10-11/alarm-round2.json)。没有串口、烧录、设备输入或新云端基线。

## 2026-10-11 闹钟第一轮构建

基线 `654507f`，隔离分支 `codex/alarm-ui`；官方 Pro 2.0.1 / LVGL 9.4.0 GUI 导出成功。GCC 15.2.0 / CMake 3.31.4 / Ninja Debug 主机 CTest 24/24 通过，十二份真实 LVGL 渲染核对完成。UI Demo 与 Product 使用官方 `Build.ps1` / SCons 逻辑，SDK Python 3.13.15、SCons 4.10.1、Arm GCC 14.2.1，均退出 0、产物校验通过；SDK / 子模块与工具锁不变且 SDK 工作树干净。

UI Demo `artifacts/ui_demo/20261011-130622-286/result.json`，328 份源码 / 22 个产物重哈希一致，主 BIN 7,456,024 B / `0e75d0193536c4fc1dfcdbbda84c6b58993a9e74ab16d142ad6604fa16591bb4`；Product `artifacts/product/20261011-130956-683/result.json`，343 份源码 / 29 个产物重哈希一致，主 BIN 7,653,756 B / `bf33d61d547fc368765198a213e3eaf25bd60f5ab7c8b0886d81cd1ec4f4780d`。本机隔离环境复用与包装脚本、主机复现命令及已解决失败见 [ALARM 验证记录](ALARM.md#验证记录)，完整源 / 产物哈希见 [精简证据](evidence/2026-10-11/alarm-round1.json)。既有 SDK / `watch_core` / 链接告警保留，未运行手动云端基线；没有串口、烧录或新增硬件结论。

## 2026-10-09 D8 队列契约构建

最终验证源码 `codex/weather-d1@83a6bd2d8954b69e3e8536b0f249efb169381e7e`。`cmake -S tests -B artifacts/queue-d8-host -G Ninja -DCMAKE_BUILD_TYPE=Debug -DCMAKE_C_COMPILER=D:/msys64/ucrt64/bin/gcc.exe`、`cmake --build artifacts/queue-d8-host --parallel 6` 和 CTest 全套退出 0，18/18 通过；随后补代次回绕/失败控制包断流断言并补官方头文件，最终受影响 `phone_queue` 1/1 通过。之后仅 Product 串口诊断拆行，主机所编译模块未改。测试直接编译生产队列函数并连接实际 parser；确定性交错的 IRQ/MQ shim 不等于目标板调度压力实测。

官方 `Build.ps1 -Example product -Jobs 6` 最终退出 0、产物检查通过，记录 `artifacts/product/20261009-123632-974/result.json`，312 份源码/29 个产物重哈希一致。主 BIN 7,620,916 B / `353978765b56c969daf42af853235d235a14dc8f247ab2209a5a35da09a7126f`。首次 `c1b3923` 构建因漏引入 `rthw.h` 而退出 2，保留 `artifacts/product/20261009-122938-783/result.json`；修复后重编，没有沿用失败产物。

首个成功 Product `055eb28` 构建记录 `artifacts/product/20261009-123127-970/result.json`；写入后发现新增 status 行最短 132 B，超过 SDK 128 B console buffer，截断了 stale。`83a6bd2` 将输出拆成 A1/stats/queue 三行，即使各项最大无符号数分别为 94/106/64 B；重新 Product 编译和写入，不改变队列/parser 行为。此前成功版是保留的诊断缺陷记录，不能替代最终版。

UI Demo 同命令退出 0，记录 `artifacts/ui_demo/20261009-122938-333/result.json`；299 份源码/22 个产物与最终工作树哈希一致，主 BIN 7,424,360 B / `b4a9f460b67cb1302e93544ba4d0b1acb4f3a4477b98b9ebc6bda025ac623c06`。后续改动只涉及 Product 队列及主机测试，未重复无影响的 Demo 编译。SDK、子模块、工具链、构建入口、XML/生成物/字体均未改，既有告警保留，未运行手动云端基线。设备结果和未覆盖项见 [D8 记录](BLE-FIRST-LINK.md#queue-d8)及[精简证据](evidence/2026-10-09/queue-d8.json)，编译不替代硬件验收。

## 2026-10-09 D3 配置安全构建

验证源码 `codex/weather-d1@03699cd322e53f14835cf1ef0a7057645a34ba30`。主机沿用下方 CMake/Ninja 命令，目录为 `artifacts/config-d3-host`；CTest 全套 17/17 通过。随后仅加强测试字形断言，排除 LVGL placeholder，受影响的 `component_editor` 1/1 通过，生产源码未再改动。四份主机配置缺项的实际 LVGL 渲染通过，XML/生成物/字体未改，无新 Pro 导出。

官方 `Build.ps1 -Example product -Jobs 6` 与 `-Example ui_demo -Jobs 6` 均退出 0、产物检查通过。记录分别为 `artifacts/product/20261009-000847-308/result.json`、`artifacts/ui_demo/20261009-000847-681/result.json`；310/299 个源码与 29/22 个产物重哈希一致。Product 主 BIN 7,620,676 B / `f2287798776dfde30e8903474b9e2e8e0ac6a571e3c088b169b1f4644b3ef742`，UI Demo 7,424,360 B / `b4a9f460b67cb1302e93544ba4d0b1acb4f3a4477b98b9ebc6bda025ac623c06`。SDK/子模块锁、工具链和公共构建入口未改，既有告警保留，未运行手动云端基线。源码/主机/编译与 USB 结果按 [D3 记录](COMPONENT-EDITOR.md#configuration-d3) 分开验收。

## 2026-10-08 D2 天气时效与请求构建

验证源码 `codex/weather-d1@767a67b51c1cd8d29e6df29a76d3d88f80c30688`。沿用下方 CMake/Ninja/CTest 命令，输出目录为 `artifacts/weather-d2-host`，17/17 通过；新增 `weather_service` 验证独立接收年龄、30 秒请求截止、三小时边界、RTC 跳变、重连代次与旧请求结果隔离。实际 LVGL 超时/过期重试快照、notification_22 逐字字形和按钮几何检查通过。XML/生成物未修改，未重新 Pro 导出。

`pwsh -NoProfile -ExecutionPolicy Bypass -File scripts/Build.ps1 -Example product -Jobs 6` 与 `-Example ui_demo -Jobs 6` 均退出 0、产物校验通过。Product `artifacts/product/20261008-225818-563/result.json`，主 BIN 7,620,380 B / `f7fc54b527d6e4d57814e7065a060548b479d76356ce547b1df3869c13abc28d`；UI Demo `artifacts/ui_demo/20261008-225818-557/result.json`，7,424,064 B / `602372adec0c6cc9d93a8332a539bb7eb878972030c754759ff98817517b793d`。310/299 个源码、29/22 个产物重哈希一致，SDK/子模块锁和工具链未改；既有告警保留，未运行手动云端基线。USB 结果按 [D2 记录](WEATHER-UI.md#weather-d2) 独立验收，不沿用 v2 镜像。

## 2026-10-08 原版天气 v2 构建

验证源码 `codex/weather-d1@10331bf7eac9d51c5ee04d43b849ae3bd817d6cc`。使用下节同一 CMake/Ninja/CTest 命令，主机目录改为 `artifacts/weather-v2-host`，16/16 通过；Product/UI Demo 沿用官方 `Build.ps1 -Example <目标> -Jobs 6`，均编译及产物检查通过。310/299 个源、29/22 个产物重哈希一致；SDK/子模块与工具链锁不变，SDK 工作树干净。Product `artifacts/product/20261008-214449-096/result.json`，主 BIN 7,618,260 B / `033e45f2047e4977794c0aaf1a85007ab50ba5ad274cd8a0455f7d562f11df5d`；UI Demo `artifacts/ui_demo/20261008-214450-426/result.json`，7,422,896 B / `44f52f6b6439ebe92b905bf787bb097fe4db89c2229937f595d7ef48a1bbd041`。

新 Base64 单独链接锁定 SDK 的既有实现，使用项目精简配置，不启用 TLS 包。首次主机缺测试 shim 路径、SCons 列表原位追加导致外部源两种编译动作冲突，修复后以上最终构建通过；原日志保留。实际 LVGL 快照及最长风速单位的几何检查通过，XML/生成物未改，不计为新 Pro 导出。源码/构建/USB 验证分别见 [v2 记录](WEATHER-UI.md#weather-v2) 和 [精简证据](evidence/2026-10-08/weather-v2.json)；既有链接/FinSH 告警保留，不由编译推断真机或功耗通过。

## 2026-10-08 v1 高低温补丁构建

验证源码 `codex/weather-d1@5d286c7df5c5e0630b15413d78a9c9c79e043910`。沿用下节主机构建/CTest 及 Product/UI Demo 官方构建命令，主机 16/16 通过；Product `artifacts/product/20261008-205254-798/result.json` 和 UI Demo `artifacts/ui_demo/20261008-205255-538/result.json` 均退出 0、产物校验通过，307/299 个源及 29/22 个产物重哈希一致。主 BIN 分别 7,615,076 B / `824285cb5131de25643fe065bfc5f42263383b689f59b3fc3f475108334eb8dc`，7,422,360 B / `66c3d5375f1f10561d94f35255b8ad4964e5ecc157832317bf51110cc178184a`。SDK/子模块锁与工具版本不变，既有 FinSH/链接告警保留。

新 LVGL 快照 `artifacts/weather-d1-host/renders/weather_product_current.ppm` 显示高低温；使用 Codex bundled Python 的 Pillow 转换为 `weather_product_current_range.png` 并检查。旧同名 `.png` 不用于此次验收。仅补 v1 高低温及 Kelvin 哨兵检查，紫外线仍占位；编译不证明新增字段真机显示。现场、来源和下一实验见 [天气记录](WEATHER-UI.md#weather-v1-range)及 [精简证据](evidence/2026-10-08/weather-v1-range.json)。以下初版和 CRLF 记录保留对应源码身份。

## 2026-10-08 天气 D1 候选构建

工作目录 `D:/MY_Desk/project/wristflow`，D1 初版与主机/UI Demo 验证锚点为 `codex/weather-d1@3e1a9ce8c1d55bb9f837b2b7f04baf5792293cd3`；最终 Product 的 CRLF 修正版为 `02d4647`，见下方补构建与精简证据。SDK/子模块仍匹配锁且干净，使用 SDK Python 3.13.15、SCons 4.10.1、Arm GCC 14.2.1；主机 GCC 15.2.0、CMake 3.31.4、Ninja。

```powershell
cmake -S tests -B artifacts/weather-d1-host -G Ninja -DCMAKE_BUILD_TYPE=Debug -DCMAKE_C_COMPILER=D:/msys64/ucrt64/bin/gcc.exe
cmake --build artifacts/weather-d1-host --parallel 6
ctest --test-dir artifacts/weather-d1-host --output-on-failure --timeout 60
pwsh -NoProfile -ExecutionPolicy Bypass -File scripts/Build.ps1 -Example product -Jobs 6
pwsh -NoProfile -ExecutionPolicy Bypass -File scripts/Build.ps1 -Example ui_demo -Jobs 6
```

主机最终共享源码 16/16 通过，D1 初版两目标官方 SCons 和产物校验通过。初版 Product 记录 `artifacts/product/20261008-193403-027/result.json`，`main.bin` 7,614,884 B / SHA-256 `e0677ca60daacf57507633aee3d61f1e4950f907ffb5d657a14d1c4a2f6cbb8b`；UI Demo 记录 `artifacts/ui_demo/20261008-193403-861/result.json`，7,422,344 B / `d2b0f16d807b72ab2c46f302a9496d4b01a763bc7e44199021eebe305a638946`。分别 307/299 个工程源和 29/22 个记录产物在初版验证时逐文件重哈希一致；原 result 无项目 Git HEAD/dirty 字段，因此本节另行绑定验证源码，不推断构建当时的 Git 状态。此前 `20261008-192649-435` / `20261008-192815-611` 也成功；`193403` 记录是在 EOF 空行修正后重编译的初版，不是后续 CRLF 镜像。

失败保留：最初天气测试缺 `product_state.h`，构建日志 `C:/Users/13984/.fastctx/jobs/j-9cifgu/output.log`；随后 `product_ui` 仍断言旧样例 `30°/多云`，日志 `C:/Users/13984/.fastctx/jobs/j-yp7co3/output.log`。补 include 并改为无数据预期后通过；最后一笔 EOF 规范化前的差异空白检查曾非零，随后逐文件修正，最终必须再次检查。SDK/FinSH 与既有链接警告保留。两目标最终后台日志为 `j-xtr7bl` / `j-mf9nz7`；主机完整最后测试日志在 `artifacts/weather-d1-host/Testing/Temporary/LastTest.log`。

Product 编译清单/map/ELF 无 Demo provider、`mock_weather`；Demo 清单纳入 `weather_fixture.c`，当前无固件调用者、相应 factory 被链接剔除，专用主机测试实际使用。运行时覆盖生成 XML 的样例标签，所以仅搜索样例字符串不能判定运行时真假。烧录和真机反馈独立记录于[天气专题](WEATHER-UI.md#2026-10-08-d1-生产数据真实性修复候选)，本节编译不证明手机来源、线程安全、触摸或功耗。天气仍为待后续 D2/D3/D8 处理的候选。

用户手机日志触发 CRLF 窄修复后，沿用同一 Product 构建命令补编译成功：`artifacts/product/20261008-194850-771/result.json`，主 BIN 7,614,892 B / SHA-256 `ae291fa22acca8ff6a2a9e5af3434c8dc4007d9907a780cc9aac6f23039a6bcb`。307/307 源和 29/29 产物重哈希匹配，绑定最终代码 `02d4647`；文件哈希、三镜像清单与验证边界见[精简证据](evidence/2026-10-08/weather-d1.json)，不能仅绑定旧 `3e1a9ce`。UI Demo 与主机目标不编译该平台文件，其既有通过记录继续有效，无需为平台字符串改动重跑无关目标。`pwsh -NoProfile -File artifacts/weather-d1/20261008/Check-Uart-Lines.ps1` 退出 0，负例 121/121 malformed、新版 129/129 valid，输出在同目录 `uart-lines.log`。修正版 USB 三镜像写入/verify 和启动通过，真实天气回包未观察到，具体范围见天气专题。

## 2026-10-08 恢复历史构建记录

本轮没有新增构建。已找回 2026-10-04 Product / `7ec96322` 的 result.json、三镜像及写入/启动记录，现存镜像大小与哈希匹配旧 result.json；详见 [历史验收](PRODUCT-ACCEPTANCE.md#2026-10-04-联合验收尝试历史记录恢复) 和 [精简证据](evidence/2026-10-04/product-joint-attempt.json)。旧工作树及产物路径的归档定位见 [恢复记录](handoffs/WORKSPACE-RECOVERY.md)，不把旧构建算成本轮编译通过。

## 2026-10-05 天气 UI 增量

天气 UI 工作树 `C:/Users/13984/.codex/worktrees/weather-ui/wristflow` 基于 `9ce5b3e`，SDK 仍为 `421126d9f476ed8e2a6f0b0ca28a9f241c182e65`，未修改 SDK 或 `sdk.lock.json`。日升日落页已在 LVGL Pro Editor 2.0.1 Community / LVGL 9.4.0 中预览并以 `Ctrl+B` 导出；输出记录 `Project compiled successfully`。主机验证使用：

```powershell
cmake --build artifacts/weather-host-build --parallel 6
ctest --test-dir artifacts/weather-host-build --output-on-failure --timeout 60
```

两步均退出 0，CTest **16/16** 通过。`artifacts/weather-host-build/renders/` 保存 `weather_current.ppm`、`weather_current_sunny.ppm`、`weather_hourly.ppm`、`weather_daily.ppm`、`weather_indices.ppm` 和 `weather_sun.ppm` 六张 390×450 快照；`weather_sun.png` 为同一 LVGL 快照的预览。测试还检查贴图尺寸、ARGB8888、弧顶、虚线间隔、暗色延伸、地平线交点和太阳点关系。Product 复编译使用：

```powershell
pwsh -NoProfile -ExecutionPolicy Bypass -File scripts/Build.ps1 -Example product -Jobs 6
```

该命令调用官方 `scons --board=sf32lb52-lchspi-ulp -j6`，退出 0，产物校验通过。最新机器记录为 `artifacts/product/20261005-141441-099/result.json`；`main.bin` 7,612,188 B，SHA-256 `ee2ec45da3a93f02d47259a067c83c8d65f1ec27e78eae77f6b830e8447198b6`，`hardware_verified=false`。完整页面、fixture、XML/Pro 导出范围、测试覆盖和剩余边界见 [天气 UI 增量](WEATHER-UI.md)。

烧录前用户确认 USB-only、未接电池，主机侧枚举到 `USB-SERIAL CH340 (COM5)`、VID:PID `1A86:7523`。本轮用 sftool 0.2.5 对 Product 三镜像执行 `write_flash --verify`，退出码 0；随后 1Mbps/8N1 启动采样确认 CO5300、FT6146 和 `display on`。证据见 `artifacts/flash/weather-20261005/evidence.json`。编译、烧录和启动不代替用户对天气曲线屏幕视觉/触摸的现场验收，也不代表 BLE、休眠电流、功耗或续航通过。真实 provider 尚未接入，天气同步、过期数据和网络异常策略仍待下一项有界实验。

## 2026-09-27 合入版本 Product 烧录复验

用户授权后，从合入 #28 的 `main 5c0b82c02cf8f80168b076b0f76e2514a1867042` 重新构建 Product。`pwsh -NoProfile -ExecutionPolicy Bypass -File artifacts/build-isolated.ps1 -Example product` 调用锁定环境的官方 `scons --board=sf32lb52-lchspi-ulp -j6`，退出 0、产物校验通过。记录为本工作树 `artifacts/product/20260927-225145-164/result.json`；286 个源文件及全部记录产物的哈希复核一致，SDK/子模块符合锁且无修改。主 BIN 为 7,427,780 B，SHA-256 `e3d78d1737c27bb1ca1110f40a2d438060c308efc26d3d88882493fdf097ebaa`。

确认 COM5 的 CH340、VID:PID `1A86:7523` 和位置 `1-1.1` 后，使用 sftool 0.2.5 按官方镜像清单独立写入三个镜像并 `--verify`，退出 0；不写 settings 分区。受控 RTS 复位采集确认布局 generation=26/pages=3、brightness=47、face=diffusion 恢复，BLE 广播启动、约十秒息屏及一次 KEY1 恢复。用户反馈其他区域似乎正常，但尚无逐项菜单手势矩阵。命令、镜像与日志位置见 [精简证据](evidence/2026-09-27/pr-merge-flash.json)。本次主机验证沿用同内容版本的 [成功完整基线](https://github.com/e-n-ye/wristflow/actions/runs/36323967702)，不重复计算为新的主机运行。

用户随后报告手机通知暂时收不到，Gadgetbridge 显示已连接；在未改源码、未再次烧录或请求复位的串口观察中自行恢复，用户确认收到 QQ、微信真实消息。日志捕获六次通知入库以及通知唤醒/再次息屏；23:18:38 完整状态采样为 connected=1、subscribed=1、generation=1、added=5、rejected=0、unknown=1、dropped=0，之后还有一条通知及两个未支持协议事件，不能将该采样称为最终计数。PM 路径计数继续增长。短暂中断未取得手机/设备同步故障日志，根因未确认，不归因于 PM 或认定代码缺陷已修复。串口于 23:19:42 正常关闭。若再现，先同步采集连接/订阅/计数和 Gadgetbridge 转发日志，再发送一条带时间标记的测试消息；本轮不扩展到长测、电流和续航验收。

## 2026-09-27 PR 收尾与 Windows 模拟器

第三次基线 [36320503029](https://github.com/e-n-ye/wristflow/actions/runs/36320503029) 对应 `04aacd64838f39c72eca54d8983307666062fdb5`。五个固件目标已通过，主机已编译完成，但 CTest 停在第六项 `component_layout`；本轮接手后取消该运行，不能把等待描述为仍在编译。原始日志保留于 `C:/Users/13984/.codex/worktrees/ble-first-link/wristflow/artifacts/ci-hang/original-cloud.log`。

诊断版 `92df443` 的 [36323218734](https://github.com/e-n-ye/wristflow/actions/runs/36323218734) 保留全部原断言，只把 MSVC 的 CRT 错误报告送到 stderr 并关闭交互式错误报告。MSVC 19.44.35229.0／Debug 编译成功，`component_layout` 在 0.01 秒内明确报出第 50 行 `generation == 123 && !memcmp(&layout, &next, sizeof layout)` 失败，其余 14 项通过，总测试时间 12.91 秒。原运行从 13:06:40Z 停留到 13:35:57Z 取消；诊断后不再挂起，证据上传成功。诊断日志为同工作树 `artifacts/ci-hang/diagnostic-cloud.log`。

根因是测试比较了 C 结构体的填充字节：字段相同不保证整个对象内存相同，MSVC Debug 下暴露该问题。最终测试逐一比较全部页面/槽位的声明字段，保留真实记录的逐字节校验、全部 512 个断电边界和代次回绕检查；新增 `0xa5` 填充的编解码回归，要求序列化记录与原记录完全一致。将比较临时退回 `memcmp` 的本机负例稳定在新回归处失败（退出码 3221226505），原源码不被负例改写；证据为 `artifacts/ci-hang/padding-negative.log`。未修改产品存储实现、SDK 或固件配置。

每项 CTest 现限时 60 秒，工作流把主机配置、编译和测试分开并放在五目标固件构建之前，测试步骤限时 5 分钟。修正后的 GCC 15.2.0／Ninja 本机命令 `cmake --build artifacts/host-pr-cleanup-win32 --parallel 6`、`ctest --test-dir artifacts/host-pr-cleanup-win32 --output-on-failure --timeout 60` 均退出 0、15/15 通过，日志为同目录 `local-build.log`／`local-ctest.log`。最终完整云端运行与对应提交由 [PR #28](https://github.com/e-n-ye/wristflow/pull/28) 记录，必须核对成功后再收尾；本轮不烧录，历史真机证据不扩展到新版本。

手动完整基线 [36317904582](https://github.com/e-n-ye/wristflow/actions/runs/36317904582) 对应 `91d85aea237a60a845d55bf9220b0c0c3ed27497`：锁定 SDK 安装与 Hello／BLE／Bringup／UI Demo／Product 五目标成功，MSVC 主机构建在 `ui/runtime/settings_view.c:42` 报 C2371，内部 `accept` 回调与 Windows SDK 的 Winsock `accept()` 声明冲突，尚未执行 CTest，不能记为基线通过。失败日志位于本工作树 `artifacts/pr-cleanup-ci-failure.log`，云端产物 `build-evidence-36317904582-1`。

收尾分支仅将回调及注册点改名为 `accept_settings_confirmation`，行为和测试断言不变；SDK、资源和工具链锁未改。`cmake --build artifacts/host-pm --parallel 6` 与 `ctest --test-dir artifacts/host-pm --output-on-failure` 均退出 0，15/15 主机测试通过。文档整合保留旧 PR 的独有历史资料并注明版本；本次没有烧录，旧 B1 真机结果仍只对应旧固件哈希。最新云端结果另行记录后才合并，编译不代替硬件验收。

第二次基线 [36318779481](https://github.com/e-n-ye/wristflow/actions/runs/36318779481) 对应 `7911b9eef74d8beb00c07cadf8b0c578d2ca1c3a`，五个固件目标和 UI 库编译成功，随后 `tests/component_editor.c:81` 的辅助函数 `select` 再与 Winsock 冲突；重命名为 `select_component`，不改断言或操作。日志为 `artifacts/pr-cleanup-ci-failure-2.log`。本机没有 Visual Studio 2022，MSVC 配置探测失败；改用已有 GCC 15.2.0／Ninja，在 `artifacts/host-pr-cleanup-win32` 启用 `-DWRISTFLOW_BUILD_SIMULATOR=ON` 验证完整 Windows 驱动构建，MSVC 最终结果仍以云端为准。

同一验证还暴露产品三列菜单横向拖动后的误点击：`product_ui` 在 `tests/product_ui.c:210` 进入系统页。产品菜单现在记录拖动并在列表/三列项目上启用按压锁，回归测试覆盖拖动后保持启动器；本机同配置 15/15 通过。该版本待新的云端基线确认。

2026-09-27 通知 UI B1 的主机 15/15、Product/UI Demo 编译和资源校验通过；新增中文字库要求 Product/UI Demo/主机使用 `LV_FONT_FMT_TXT_LARGE`。XML 对比度修正完成官方 GUI 完整导出、3/3 相关测试和两目标增量编译；随后按用户参考图改为列表内左滑删除，官方再导出、新增指针用例和两目标再编译通过。最终 286/276 个工程源哈希及全部产物逐项匹配，Product 主 BIN 7,427,628 B；修正版三镜像已独立写入/verify。命令、失败、最终镜像与硬件证据边界见 [通知 UI](NOTIFICATION-UI.md)。

2026-09-27 Product PM P1：同一 Product 开启 PM/Deep Sleep 并保留 BLE，新增运行时可回退 gate、AON KEY1 与后台事件入口；14/14 主机测试和 Product SCons 编译／产物校验通过。266 个源哈希匹配，SDK 锁与源码不变。版本、命令、镜像及硬件验证边界见 [P1 记录](PM-EVENT-WAKE.md)。

2026-09-27 Product BLE A1：13/13 主机测试通过，开启 BLE/CJSON 并加入官方 LCPU 后，Product SCons 编译与产物校验通过；本次未改 UI 资源、公共构建入口或 SDK。版本、命令、首次缺宏失败、最终镜像和硬件联调进度见 [BLE 首轮记录](BLE-FIRST-LINK.md)。下方早期记录只适用于其注明版本。

本页各节结果仅适用于注明的日期与源码版本。当前 [设置与显示状态](PRODUCT-SETTINGS.md) 已通过 12/12 主机测试、官方 XML 导出和 Product/UI Demo 编译；Product 后续两次烧录与真机发现见 [上板记录](evidence/2026-09-26/product-settings-hardware.md)。前一版 [反馈修复](PRODUCT-UI-FEEDBACK.md) 与 [组件编辑](COMPONENT-EDITOR.md) 的真机范围见 [历史烧录证据](evidence/2026-09-26/product-ui-flash.json)。当前状态见 [STATUS](STATUS.md)，历史记录不代表最新源码验收。

## 设置与显示增量（2026-09-26）

长睡唤醒与秒表退出修订版在同一工作树执行 `cmake --build artifacts/host-settings --parallel 6`、`ctest --test-dir artifacts/host-settings --output-on-failure`，12/12 通过。Editor 2.0.1 Community GUI 的 Export Code and Recompile 成功，预览 LVGL 9.4.0；确认文案新增字形并检查 390×450 实际 LVGL 快照。`pwsh -NoProfile -ExecutionPolicy Bypass -File artifacts/build-isolated.ps1 -Example product` 和 `-Example ui_demo` 均退出 0、产物校验通过，记录分别为 `artifacts/product/20260926-194625-304/result.json` 与 `artifacts/ui_demo/20260926-194945-740/result.json`；260/256 个工程源哈希与构建记录逐项一致。Product 主 BIN 3,390,952 B（SHA-256 `8a763b749fc9d3eaebc497d2051fbe3bf2fa7eba66b69f41e6168c8475ee78c7`），UI Demo 主 BIN 3,382,116 B（SHA-256 `948be5b2d3d06c79df593f378216eefdc43b3fe5d87e023c7fe151477e0bfef1`）。SDK/子模块仍锁定，构建脚本不烧录；Product 已另行写入/verify，真机交互结果见 [上板记录](evidence/2026-09-26/product-settings-hardware.md)。

工作树 `C:/Users/13984/.codex/worktrees/product-settings/wristflow`，分支 `codex/product-settings`，基于 `0edf7cc`。复用锁定 SDK junction 和原已注册环境；本机 `pwsh -NoProfile -ExecutionPolicy Bypass -File artifacts/build-isolated.ps1 -Example product` / `ui_demo` 调用本工作树实际包装器，最终均执行 `scons --board=sf32lb52-lchspi-ulp -j6`。本机辅助脚本留在忽略的 artifacts；普通检出仍用公共 `scripts/Build.ps1`。

主机命令为 `cmake -S tests -B artifacts/host-settings -G Ninja -DCMAKE_BUILD_TYPE=Debug -DCMAKE_C_COMPILER=D:/msys64/ucrt64/bin/gcc.exe`、`cmake --build artifacts/host-settings -j6`、`ctest --test-dir artifacts/host-settings --output-on-failure`；12/12 通过。实际 LVGL 指针测试和 26 张 390×450 快照在 `artifacts/host-settings/`；图片与导出日志在本工作树 `artifacts/settings-evidence/`。Editor 2.0.1 Community GUI 导出成功，预览、主机及固件 LVGL 均 9.4.0。

Product 记录为 `artifacts/product/20260926-164447-048/result.json`，主 BIN 3,388,888 B；UI Demo 记录为 `artifacts/ui_demo/20260926-164732-999/result.json`，主 BIN 3,380,564 B；退出 0 且产物验证通过。源码哈希、产物哈希和版本见 [精简证据](evidence/2026-09-26/product-settings.json)。SDK/子模块、分区和公共构建入口未改，无烧录或手动云端运行。修复过 XML flex 属性、字体缺字和无对应字形的图标；既有 SDK 编译/链接警告保留，详见专题记录。

上板发现应用列表左缘返回和持续亮屏后 KEY1 唤醒问题后，Product 修复版通过原项目已安装的 SDK v2.5.1 环境直接执行官方 `scons --board=sf32lb52-lchspi-ulp -j6`，退出 0，主 BIN 3,388,992 B（SHA-256 `5b9b00eea16dd20fb47600b564bee633042fa10382e426aa63a7c586ae9f2d11`）。工作树缺本地 `.tools`，直接运行公共 `Build.ps1` 在环境加载前退出 1；未改公共脚本。修复版已烧录及校验，用户确认左缘返回、KEY1 黑屏唤醒和持续亮屏 5 分钟通过；其余交互未验。命令、原始日志、三镜像哈希和未覆盖项见 [上板记录](evidence/2026-09-26/product-settings-hardware.md)。

## 反馈修复与组件编辑（2026-09-26）

工作树 `C:/Users/13984/.codex/worktrees/product-ui-feedback/wristflow`，分支 `codex/product-ui-feedback`，基于未合入的产品入口提交 `feabc1d`。本机使用相同锁定 SDK 的只读 junction 与已注册环境，`artifacts/build-isolated.ps1 -Example product` / `ui_demo` 调用当前工作树的 `scripts/Build.ps1`，最终仍为官方 `scons --board=sf32lb52-lchspi-ulp -j6`；不烧录。

修复真机编辑页边缘触控后，Product 记录为 `artifacts/product/20260926-151911-153/result.json`，UI Demo 为 `artifacts/ui_demo/20260926-152137-458/result.json`；两项退出 0、产物校验通过、SDK 无改动。对应主 BIN 为 3,330,088 B 和 3,322,908 B，完整哈希、源清单摘要、版本与本机日志位置见 [精简证据](evidence/2026-09-26/product-ui-feedback.json)。最终源文件逐项与两份构建记录哈希一致；Product 修正版已再次烧录、校验和启动。

主机用 `cmake -S tests -B artifacts/host-feedback -G Ninja -DCMAKE_BUILD_TYPE=Debug -DCMAKE_C_COMPILER=D:/msys64/ucrt64/bin/gcc.exe`、`cmake --build artifacts/host-feedback -j6`、`ctest --test-dir artifacts/host-feedback --output-on-failure`；修正版 10/10 通过，额外覆盖左右 `+` 与垃圾桶的边缘坐标和靠近按钮的空白防误退。Editor 2.0.1 Community 的 GUI `Ctrl+B` 导出成功，预览/主机/固件均为 LVGL 9.4.0；本次触控修复未修改 XML 或生成 C。XML 格式、变更中文 UTF-8、生成清单及实际 SCons 编译来源已核对。SDK、分区与公共构建入口未改，未重跑手动云端基线。

## 手动 CI 基线（2026-09-25）

工作流只响应手动 `workflow_dispatch`，执行完整 SDK 安装、Hello/BLE/Bringup/UI Demo/Product 和 PC UI 测试。PR 与 push 不触发云端构建，也不要求 `Build baselines` 状态检查；日常使用本地命令和真机证据。历史四目标完整运行约 11 分钟，新增 Product 后的总耗时未测量。在 SDK、工具链、公共构建入口变更或阶段验收需要干净环境证据时手动启动，并记录运行对应的 HEAD、命令、产物和失败位置。

PR #18 调整触发策略时，在 `C:/Users/13984/.codex/worktrees/product-runtime/wristflow` 核对唯一事件为 `workflow_dispatch`，当时 Windows 完整构建步骤与 `40e7658` 一致；变更 Markdown 的 UTF-8/相对文件链接和 `git diff --check` 通过。GitHub API 删除 main 的 `required_status_checks` 后读回为 null，PR 要求、管理员约束和禁止强推/删除仍保留。没有为该次触发策略调整再次执行完整构建；下面的产品增量随后增加了手动 Product 构建步骤，尚未执行云端验证。

## USB 产品目标（2026-09-25）

产品目标使用与其他黄山派目标相同的 SDK 和工具链，入口为：

```powershell
pwsh -NoProfile -ExecutionPolicy Bypass -File .\scripts\Build.ps1 -Example product -Jobs 4
```

本机最新构建在隔离工作树 `C:/Users/13984/.codex/worktrees/product-runtime/wristflow` 完成，实际 SCons 命令为 `scons --board=sf32lb52-lchspi-ulp -j6`。记录位于 `artifacts/product/20260925-193809-281/`，`exit_code=0`、`artifact_validation_passed=true`，`main.bin` 为 3,081,600 字节，SHA-256 为 `2f0ea7e583f5d8efe265d8c305c7623ba057cc45a32b9f319d58e4e05c5f0a17`。配置打开板载 RTC 和 FlashDB FAL；BLE/PM 仍关闭。产品分区在 `apps/product/project/sf32lb52-lchspi-ulp_hcpu/ptab.json` 增加 `settings`（`0x12DA8000`/`0x4000`），DFU、BLE、文件系统和代码区保持原值。

产品主机测试与行为说明见 [产品固件框架](PRODUCT-RUNTIME.md)。构建阶段完成源码检查、8 项主机测试和交叉编译；随后在用户授权下完成 COM5 写入/校验、启动和 RTC 即时校时，亮度 27/简洁表盘跨 RTS 复位恢复已有日志与用户确认。RTS 复位后时间回到未校时，需单独核查。完整真机范围和剩余项目见该文档的 USB 真机首轮，不把构建成功扩大为全部功能通过。

## 触摸修正增量（2026-09-25）

6/6 主机测试、官方 XML GUI 导出及 UI Demo 本机 SCons 编译通过。14:55 使用独立烧录助手向已确认的 COM5 写入并校验成功，启动串口已有 UI 耗时样本；构建脚本未增加烧录。命令、固件哈希、调度证据、测量限制及剩余验收见 [触摸修正与调度核验](UI-TOUCH.md)。下方菜单/应用与早期记录按各自版本理解。

## 菜单与应用增量（2026-09-25）

白灰资源、蜂窝菜单、秒表、表盘选择和亮度/按键接入已完成官方 GUI 导出；6/6 主机测试及四目标本机固件编译通过。最终模拟器在本次隔离工作区 `artifacts/acceptance-build/`；命令、版本、固件哈希、失败修复和硬件边界见 [菜单与应用](UI-APPS.md)。本次不执行烧录。

## UI 框架增量（2026-09-24）

新增 `core/` 与 `ui/runtime/`，由 PC 测试和官方 SCons UI Demo 共用。`Build.ps1` 的 UI Demo 源哈希记录增加这两个目录，SDK 锁和其他构建目标不变。5 项主机测试已通过；本轮隔离工作区的命令、固件结果、失败记录与硬件边界见 [UI 运行框架](UI-RUNTIME.md)。下方历史结果仍按各自日期理解。

## 当前黄山派基线（2026-09-22）

用户已确认退 Nano 完成、黄山派已下单。`sdk.lock.json` 的默认板型已改为 `sf32lb52-lchspi-ulp`；SDK v2.5.1 及两个子模块提交与下方历史版本表一致，SDK 源码零修改。Hello、BLE、Bringup 在本机实际编译链接成功，包装器产物检查通过；没有硬件运行验证。

项目根目录的 PowerShell 7 命令保持不变：

```powershell
pwsh -NoProfile -ExecutionPolicy Bypass -File .\scripts\Build.ps1 -Example hello -Jobs 4
pwsh -NoProfile -ExecutionPolicy Bypass -File .\scripts\Build.ps1 -Example ble -Jobs 4
pwsh -NoProfile -ExecutionPolicy Bypass -File .\scripts\Build.ps1 -Example bringup -Jobs 4
pwsh -NoProfile -ExecutionPolicy Bypass -File .\scripts\Build.ps1 -Example product -Jobs 4
```

底层均为官方 `scons --board=sf32lb52-lchspi-ulp -j4`。工作目录分别是 `vendor/SiFli-SDK/example/get-started/hello_world/rtt/project`、`vendor/SiFli-SDK/example/ble/peripheral/project`、`apps/bringup/project`。VS Code 三个任务及 CI 继续使用同一入口。

黄山派沿用 SDK 自带的旧版 `ptab.json`。各工程产物在 `build_sf32lb52-lchspi-ulp_hcpu/`，主固件为 `main.bin`，分区表为 `ftab/ftab.bin`，bootloader 为 `bootloader/bootloader.bin`，并有 ELF、map、HEX、配置及编译数据库。脚本读取 SDK 生成的 `sftool_param.json` 定位并检查所有镜像，不执行其烧录指令。旧 Nano 的 `output/main.bin` 和根 `ftab.bin` 布局也可由同一检查识别。

| 目标 | 本机记录目录 | main.bin 字节 | SHA-256 |
|---|---|---:|---|
| Hello | `artifacts/hello/20260922-124620-144/` | 300336 | `5d1e396f2e9cd6edd35f0586d2c30dbd7f3dd4cf0f42a5bcf17c9a976e4173c0` |
| BLE | `artifacts/ble/20260922-124628-615/` | 490064 | `09d17264a1822a45731664091785dea1b0a0324f5be2af46f32c154500d396d2` |
| Bringup | `artifacts/bringup/20260922-130142-290/` | 614176 | `deadadab94b802be43bbd3eeab9580de1828c28fafa679c9254b9334984895fb` |

三项 SCons 退出码均为 0，`artifact_validation_passed=true`；记录现在把编译退出码与产物校验结果分开，并给出 `firmware_path`。版本为本机 Python 3.13.15、SCons 4.10.1、Arm GNU 14.2.Rel1/GCC 14.2.1。版本、完整产物哈希和生成配置摘录已归档到 [机器可读证据](evidence/2026-09-22/huangshan-baselines.json)。原始构建日志保留在上表各目录。

包装器另外通过 PowerShell AST 解析并提取实际产物校验块执行：现有 Nano/黄山派两种清单均通过，缺失镜像与重复 `main.bin` 清单均被拒绝。负例保留在 `artifacts/manifest-validation-ef6a6da8179d4e5ebcaca9c1a571c9cc/`，未删除真实固件。JSON 配置、SDK 锁定提交及生成编译数据库路径另行检查。

生成配置确认三项均为黄山派、MPI1 mode 3、CO5300/FT6146、390x450、AW32001 充电、KEY1=PA34/高电平有效及板级分区。Hello/BLE 的 PM 关闭；Bringup 的 PM/Deep Sleep/LVGL v9 开启且 BLE 关闭；三项触摸唤醒关闭。仍未实现同一固件 UI + BLE + PM 联合验证。

本轮失败和处理：

1. `artifacts/hello/20260922-123247-160/`：SCons 已成功，但旧包装器只检查 `output/main.bin` 而失败。该历史 JSON 的 `exit_code=0` 只代表编译器成功，不能当包装器成功。现改为读取官方镜像清单，检查必需镜像唯一且所有列出文件存在、非空。
2. `artifacts/bringup/20260922-124728-694/`：链接报 `CODE_START_ADDR` 未定义。项目未启用官方 Hello 已使用的 `CUSTOM_MEM_MAP`，旧版分区头未进入链接预处理；现在 `Kconfig.proj` 按官方模式启用板级内存映射，不修改 SDK 分区。重编译通过。
3. 保留 SDK 的 RWX LOAD segment 警告、LVGL `lv_obj_tree.c:274` 潜在空指针警告，以及旧版 ftab 子工程的 newlib syscall/`entry` 警告和 `img "dfu" not found`。本轮未启用 DFU，也未抑制警告；上板启动、地址布局和运行稳定性仍待验证。

云端检查由本次分支 PR 的最新 `Firmware / Build baselines` 验证，不能用历史 Nano CI 或本机成功代替。没有烧录、触摸、BLE 连接、休眠电流或续航证据。

## XML UI Demo（2026-09-23）

新增独立 `apps/ui_demo/`，用于编译官方 Editor 2.0.1 导出的 LVGL 9.4.0 页面。运行 `pwsh -NoProfile -ExecutionPolicy Bypass -File .\scripts\Build.ps1 -Example ui_demo -Jobs 4`，或 VS Code 的 `WristFlow: Build UI Demo`。构建生成 C、字体和图片，不需要运行时 XML 或 Pro CLI；XML 修改后须先 GUI 导出。

本机四目标编译与产物检查均通过；最新 UI Demo 主固件 3,025,908 字节，PM/BLE 关闭、`LV_USE_XML=0`、`LV_USE_OBJ_NAME=1`。生成源/资源哈希纳入 `artifacts/ui_demo/20260923-092758-687/result.json`。12 张 342×282 RGB565 小时图的未压缩像素数据约 2.21 MiB；旧的无引用 `hour_seven_data.c` 已从 SCons 图片源收集中排除。原三个目标哈希不变；CI 增加第四项生成 UI 编译，Bringup 验收代码没有改动。截图、失败处理、原始日志位置和哈希见 [UI 演示证据](UI-DEMO.md)。

## PC 交互模拟器（2026-09-23）

运行 `pwsh -NoProfile -ExecutionPolicy Bypass -File .\scripts\Simulate.ps1`，或任务 `WristFlow: Run PC Simulator`。主机使用固定 SDK 内的 LVGL 9.4.0 官方 Win32 驱动，与黄山派 UI Demo 共用 C 适配层；XML 仍只负责外观。`-BuildOnly` 仅构建并执行三项主机测试，不打开窗口，不烧录。依赖、操作与最终四项固件构建记录见 [PC 交互验收](SIMULATOR.md)。本轮 CI 增加 MSVC 主机编译与 CTest，结果以最新 PR 检查为准。

## Nano 历史基线（2026-09-21）

以下版本、直接 SCons 板名、目录与哈希是切换前的 Nano 记录；日常构建以上方黄山派入口为准，不把下方产物用于新板。

验证日期：2026-09-21，Windows x64 / PowerShell 7。两项均实际完成编译和链接，SDK 源码工作树保持干净。没有连接、枚举或刷写设备。

同日新增第三个目标 `bringup`，已实际完成编译和链接。它位于项目自有目录 `apps/bringup/`，开启显示/触摸与 PM，详情及独立证据见 [上板基础固件](BRINGUP.md)。本页的 Hello/BLE 配置和首次固件哈希仍作为原始基线。

## 版本

| 项目 | 本次固定/使用的版本 |
|---|---|
| SDK | v2.5.1 / `421126d9f476ed8e2a6f0b0ca28a9f241c182e65` |
| Bluetooth 子模块 | `4d081f8fc4bfc0199bdccc1bb36b9fdc40e7240c` |
| SiliconSchema 子模块 | `304658c6edd5497211b7d152932327ce6e4450ff` |
| 编译板型 | `sf32lb52-nano_n16r16`，SCons 解析为 `sf32lb52-nano_n16r16_hcpu` |
| 编译器 | Arm GNU Toolchain 14.2.Rel1，GCC 14.2.1 20241119 |
| Python / SCons | CPython 3.13.15 / SCons 4.10.1 |
| CMake / Ninja | 官方安装器锁定 3.30.2 / 1.13.2；本轮入口为 SCons |
| sftool / sdk-exe | 0.2.5 / 0.1.1；安装但未用于烧录 |
| Conan | 2.27.0，配置 `sdk.conan-config.v2.4` |
| 现有引导工具 | Git 2.42.0.windows.1 / uv 0.11.21 |

根 `sdk.lock.json` 和 SDK gitlink 固定源码。官方 `tools/locks/default/lock.json`、`pyproject.toml` 和 `uv.lock` 固定 SDK 工具/依赖。官方 Python 约束是 3.13 系列，本次解析到 3.13.15；后续从零安装应记录实际补丁版本。此处承诺可重建过程，不承诺跨日期、路径和机器逐字节相同的固件。

## 当前机器直接使用

在项目根目录打开 PowerShell 7，Git 需在 PATH 中；首次安装还需要 uv 和网络，日常构建复用已安装环境：

```powershell
Set-Location D:\MY_Desk\project\wristflow
# 仅首次安装或修复环境时运行；当前机器已安装
pwsh -NoProfile -ExecutionPolicy Bypass -File .\scripts\Install-Sdk.ps1
pwsh -NoProfile -ExecutionPolicy Bypass -File .\scripts\Build.ps1 -Example hello -Jobs 4
pwsh -NoProfile -ExecutionPolicy Bypass -File .\scripts\Build.ps1 -Example ble -Jobs 4
pwsh -NoProfile -ExecutionPolicy Bypass -File .\scripts\Build.ps1 -Example bringup -Jobs 4
```

工具已安装时无需每次重复安装。`Install-Sdk.ps1` 已实测复用现有环境；`Build.ps1` 已实测首次构建及 Hello/BLE 增量构建。脚本拒绝版本失配或有改动的 SDK，不会清理/覆盖用户改动。SDK 环境检查失败时先解决安装问题。

`Set-LocalEnvironment.ps1` 设置进程环境，工具、虚拟环境、uv 缓存放在 `.tools/`。构建激活从官方状态文件 `sifli-sdk-env.json` 读取此 checkout 的 default 环境，用其中已安装的 Python 依次执行官方 `tools/sdk_env.py check --profile default --offline` 和 `export --shell powershell --profile default --toolchain gcc --offline`，再加载其生成的 PowerShell 脚本。当前锁文件的兼容性仍由官方管理器检查；检查不通过即停止，不在构建中自动安装或联网修复。没有硬编码环境哈希或自行拼装编译器 PATH。

环境仅作用于当前进程，未永久改系统 PATH 或执行策略。安装仍调用官方 `install.ps1` 并使用已有 uv；首次官方 `uv python install` 也生成了用户目录下的便利入口，当前包装脚本已将后续 Python 入口限定到 `.tools/python-bin`。

项目自有目标（Product、Bringup、UI Demo、OTA Loader／Boot／Slot Probe）使用 `--board=sf32lb52-lchspi-ulp`，并显式传入项目 `boards/` 的绝对 `--board_search_path`。Hello/BLE 保留官方板卡基线。同名本地板的独有 Kconfig 激活符号避免 SDK 自动扫描与外部板卡选择重复加入 `_base`。构建清单包含 `board_path` 及本地板卡文件哈希，应用的 `project/sf32lb52-lchspi-ulp_hcpu/ptab.json` 等覆盖继续生效。手动从 Product 工程运行时使用 `scons --board=sf32lb52-lchspi-ulp --board_search_path=../../../boards -j4`。

2026-12-02 板卡迁移验证：基线 `834d7d4`、板卡切换 `1d59f05`，全矩阵为普通 Product、CycleLog、Bringup、UI Demo、只读 Loader、Android Receiver、绑定 Receiver 的 Boot（TraceStartup）、Slot Probe。原版和板卡切换的八个主 BIN 与对应子镜像逐字节一致，分区头、内存映射、链接脚本及下载清单一致。四份 Product 配置仅板卡激活符号变化，map 中 Product HCPU、LCPU、bootloader 的四个官方 `_base` 对象各加载一次，FTAB 无 BSP 对象。其他目标 map 同样每个实际使用 BSP 的镜像四个对象各一次。语义迁移后的八目标也全部通过，Loader／Receiver／Boot／Slot Probe BIN 一致，Product、CycleLog、Bringup、UI Demo 的主 BIN 差异仅为 RT_ASSERT 源码行号：Product 两种配置的五个函数、Bringup 和 UI Demo 各两个函数，逐函数反汇编核对，无新增或删除符号。各目标子镜像、分区、链接和下载清单一致。生成配置新增 HCPU 共享供电能力。`artifacts/board-pin-table/{baseline,thin,final}/` 保存原始产物和清单，`thin-compare.json`、`final-compare.json` 及 `*-disasm.txt` 保存比较。主机 `scripts/Simulate.ps1 -BuildOnly -Jobs 8` 100/100 通过。

基线 StorageProbe 链接缺 `wf_product_flash_gate_take/give`，日志保存于 `artifacts/board-pin-table/baseline-storage-probe-link-error/`，矩阵采用 CycleLog。SDK 导出时系统临时目录偶发 WinError 5，使用本机 artifacts 下临时目录重试。首次绑定 Boot 的构建目录尚未创建 `src/`，本机补建后成功。以上为基线问题，均保留失败日志。真机证据回 [STATUS 当前区](STATUS.md#current)。

有线 A/B 安装器的受版本管理冻结输入由根 `.gitattributes` 统一检出为 LF，构建与安装仍核对原始字节 SHA-256。此前 Windows 上的冻结清单混用了 LF 与 CRLF。更新工作树行尾后，含原 CRLF 哈希的旧主机工具或 Product 构建清单须用原快照核验，或重新构建、冻结后再用于安装器 plan。在 `core.autocrlf=true` 的新检出中，18 项受版本管理输入均匹配新清单的原始字节哈希。锁定 Rust 工具链离线通过 8 项安装器测试。普通 Product 用 LF 输入重构建（`artifacts/product/20261202-232823-193/result.json`），HCPU、LCPU、bootloader、FTAB 的 BIN 哈希均与上板构建相同，原 `2026120206` 签名包的离线 plan 通过。证据保存在 `artifacts/board-pin-table/wired-ab-host-lf/`。

<a id="dev-usb-uart-idle"></a>
### Product 开发版带线息屏串口

| 构建口径 | `scripts/Build.ps1 -Example product` 追加参数 | 直接运行 SCons 时在板卡参数后追加 | `dev_usb_uart` |
| --- | --- | --- | --- |
| 普通开发 | 可省略 `-ProductProfile development` | 可省略 `product_profile=development` | `1`，默认开启 |
| 发布 | `-ProductProfile release` | `product_profile=release` | `0`，强制关闭 |
| 功耗基线（含 PPK2 和续航） | `-ProductProfile power_baseline` | `product_profile=power_baseline` | `0`，强制关闭 |

PowerShell 将解析出的 `product_profile` 与 `dev_usb_uart` 显式传给 SCons，并写入 `result.json`，其中 `dev_usb_uart` 为布尔值。开发版临时关闭可用 `-DevUsbUart:$false` 或直接传 `dev_usb_uart=0`。发布、功耗基线和 Product 探针／CycleLog 构建会拒绝显式开启。帧率叠层仍有独立的 `-DisableFpsOverlay`。本地开发候选也可按有线 A/B 流程签名，发布号用于设备识别，构建口径以清单为准。[PM 与验收](PM-EVENT-WAKE.md#dev-usb-uart-idle)

**12/03 方案 A 软件验证**

- **编译**　基于 `3bc3d74`，`Build.ps1 -Example product -Jobs 8` 默认开发版通过，构建 `20261203-223205-084`，主镜像 3,070,456 B，SHA-256 `da59cdeb25fdb14368bb55aa3cacf502cb89b0c14d747d74bf4b9f5996d90184`。同命令分别附加 `-ProductProfile release` 和 `-ProductProfile power_baseline`，构建 `20261203-222919-701`、`20261203-223058-731` 均通过，主镜像 SHA-256 同为 `1d544c735f0db3659fde9d3413ac12fda23a4e765efa5ebba9bd4ae39c6b5908`。三组各核对 658 项源码输入和 29 项产物，只有开发版 ELF 含 VBUS PM 接口和串口诊断。发布配置显式开启被拒。Hello／BLE／Bringup 本地基线通过，UI Demo 在 `3bc3d74` 上复编通过，日志在本机 `artifacts/dev-usb-uart-idle/`。
- **主机**　`scripts/Simulate.ps1 -BuildOnly -Jobs 8` 完整 CTest 102/102，日志为同目录 `ctest-main.log`。启用和关闭两套测试直接编译 Product PM 与充电检测代码，模拟带线开机、息屏后插拔、重复边沿、检测停止及与亮屏／手动 `hold` 的组合。已离线签名和执行 `ota_usb_install.py plan`，候选 **`2026120313`**，包 SHA-256 `17d4feb90cc17795e52ef1c63900d5ff9713f361739ac760a5535e4aae078fae`。冻结清单和包在同目录 `2026120313/`。此前基于 `ecf4f59` 的 `2026120312` 保留为本机记录，两版固件正文 SHA-256 一致，前版 `2026120311` 签名包及 `wired-ab-host-lf` 工具输入复核通过。
- **真机**　`2026120313` 安装至稳定槽 A，带线息屏串口查询和 `prepare` 同令牌回执通过。拔线对照确认恢复进入 SDK Deep 路径。[当前真机记录](HARDWARE.md#dev-usb-uart-device-20261203)

<a id="serial-wait-wake-build"></a>
### 有线工具等待唤醒候选 `2026120314`

开发版 `Build.ps1 -Example product -Jobs 8` 的构建记录为 `20261203-225941-491`。真机候选用同一命令增加 `-DevUsbUart:$false`，得到 `20261203-230049-677`。该候选可在原黄山派复现 USB 接通时进入 Deep，便于验证 KEY1 等待。主镜像 3,070,568 B，SHA-256 `8b659032a521c2ef931cee746cf53a62fa4595a5933ad629ca6d48ae40548277`。离线已签为 `2026120314` 并通过有线安装 `plan`，包与冻结清单在本机 `artifacts/serial-wake-session/2026120314/`。

行同步修正仅涉及主机工具，真机补验沿用 `2026120314`。`scripts/Simulate.ps1 -BuildOnly -Jobs 8` 完整 CTest 102/102。Python 全量首次使用 SDK Python，电量用例因缺少 `openhtf` 报错。随后用 `uv run --isolated --python 3.12 --with-requirements scripts/requirements-battery-lab.txt python -B -m unittest discover -s tests -p 'test_*.py'` 复跑，446 项通过、62 项按条件跳过。`ota_stub_build.py --usb-install` 冻结修正后的安装工具，Rust 8/8 和 Release 构建通过。构建和安装工具清单在本机 `artifacts/serial-wake-session/`，包括 `host-tools-line-sync/result.json`。[设备证据](HARDWARE.md#serial-wake-20261203) · [操作流程](HARDWARE-TEST-WORKFLOW.md#serial-wait-wake)

<a id="td1511c-preview-build-20261203"></a>
### 喇叭试听候选 `2026120315`

`Build.ps1 -Example product -Jobs 8` 通过。构建记录为 `artifacts/product/20261203-235312-741/result.json`，主镜像 3,071,104 B，SHA-256 `eb7032cf6108e5767d157571f54cd1e11abbdb4e8d81fad0edeed47ae9842fbd`。已用 `ota_release.py --release 2026120315` 签名，包在本机 `artifacts/speaker-pr-b/release-2026120315/`，当时的 `ota_usb_install.py plan` 离线核验通过。完整 CTest 102/102，协作页模拟使用手写设备应答，实际固件缺少 `wf_audio preview` 命令。[真机停止证据](HARDWARE.md#td1511c-preview-command-20261204) · [修正版](#td1511c-preview-build-20261204)

<a id="td1511c-preview-build-20261204"></a>
### 喇叭试听修正版 `2026120402`

`Build.ps1 -Example product -Jobs 8` 通过，锁定 SDK 未变。初签 `2026120401` 仅作本机中间构建，最终补强完整宽度的 tick 与序号输出后另签 `2026120402`。最终构建为本机 `artifacts/product/20261204-143951-662/result.json`，主镜像 3,071,608 B，SHA-256 `736886cf1646bf29b651f7a32e84d74339b6bd7dd64e2a409e686d1bb78324ca`。构建清单 SHA-256 `f6d333f29ec3e56fd755836c9ba7d2a58c61509d1a3c44911d93ef0f95dbf01e`。`artifacts/speaker-pr-b/release-2026120402/offline_install.bin` 签名包 SHA-256 `11a2aaeefb13138500356483d22bdcdcc340cf6e43167cbc3d1a2b5f2cbfdf4e`，`ota_usb_install.py plan` 通过，记录为 `artifacts/speaker-pr-b/plan-2026120402.json`。

`Simulate.ps1 -BuildOnly -Jobs 8` 完整 CTest **103/103**。新增 `speaker_preview_wire` 用生产 `product_audio.c` 的实际命令入口和格式化输出驱动主机 `SpeakerClient`，覆盖四档回执、活动和完成状态、三点样本、32 位序号回绕和完整宽度 tick。旧固件同一回放在首个 `wf_audio preview` 返回用法行时失败。固定 `8765` 的离线 HTTP 模拟跑通安装阶段切换、四档确认与最低档选择，也验证过响中止和加速确认超时均保留终态原因且不跳档。日志及模拟结果在 `artifacts/speaker-pr-b/software-20261204/`。本轮只做离线验证和编译签名，未打开串口或下载。

线性接续从 `40358b5` 携带原分支 `3af21f1` 的 PR-B 改动，重跑完整 CTest **103/103**，日志 `artifacts/speaker-pr-b/linear-ctest.log`。接续树与构建清单的 658 个源码输入逐字节匹配，原镜像、签名包及构建清单哈希一致，无需重建或重签。冻结主机工具改用 `artifacts/usb-install-log-interleave/host-tools/result.json`，全部 26 项文件核验通过。用含 #314 的安装器重新通过离线 `plan`，联合记录 `artifacts/speaker-pr-b/linear-plan-2026120402.json`。本轮未打开串口、启动写入程序或触碰实机。[前态修复](OTA-PREPARATION.md#wired-ab-snapshot-interleave-20261204)

<a id="dev-fps-overlay"></a>
### Product 开发版帧率显示

Product 的 `development` 和 `power_baseline` 默认在右上角启用锁定 LVGL 的性能监视器，`release` 默认裁剪它。项目配置见 [wristflow_lv_conf.h](../apps/product/project/wristflow_lv_conf.h)。`-DisableFpsOverlay` 或 SCons `wf_fps_overlay=0` 可显式裁剪，直接运行 SCons 时可用 `wf_fps_overlay=1` 为发布配置显式启用。`power_baseline -PowerDiagnostic paired` 保持带标签的 Baseline，以便与 FPS off 同镜像配对。非 Product 工程沿用原配置。

显示每约 300 ms 刷新一次，统计上个窗口的 LVGL 刷新次数。屏上 CPU 百分比来自 LVGL 定时器处理时间，适合在同一动作下比较 LVGL 负载。它与整个 HCPU 的利用率及物理面板扫描频率各有不同口径。叠层本身会使标签区域重绘。比较两份固件时保持叠层、亮度与页面一致，只取操作进行中的读数。[锁定 LVGL 性能监视器](../vendor/SiFli-SDK/external/lvgl_v9/src/others/sysmon/lv_sysmon.c#L258) · [定时器负载统计](../vendor/SiFli-SDK/external/lvgl_v9/src/misc/lv_timer.c#L131)

12/03 从 `aaf1a92` 执行上面的 Product 构建，开关关、开分别通过。主 BIN 从 3,039,732 B 到 3,041,716 B，增加 **1,984 B**。链接统计 ROM 增加 2,026 B，静态 HCPU RAM 均为 260,516 B。目标 ABI 下，每显示器结构增加 132 B，标签和定时器至少再用 104 B 和 28 B，合计 **至少 264 B 运行期堆**，另有观察者、事件、样式、文本与分配器开销。实际重绘耗时待实机测量。本机日志为 `artifacts/dev-fps-overlay/main-{off,on}.log`，Product 构建记录分别为 `20261203-144757-283` 和 `20261203-145052-573`。

帧率回归对照在同一黄山派上使用 `main+overlay` 和 `#293+overlay`。每份在正常亮屏表盘左右滑动和同一个应用列表滚动时各记录三组 FPS／CPU，并保留屏幕现象及供电条件。两版本各在手势窗口前后用只读 `sysinfo` 和 `pm_dump` 读取 HCLK／MPI 和 PM 运行档位。比较音频开始前与单次音频清理后的变化时，分别留同样两组手势窗口。软件构建独立于现场授权。[有线 A/B 安装](OTA-PREPARATION.md#wired-ab-install-20261202)

两份诊断镜像均通过签名及有线安装 `plan`。main 诊断版为 **2026120302**。#293 以 `847674d` 为基线，在本机 `D:/MY_Desk/project/wristflow-fps-293` 用相同叠层源和同一份锁定 SDK 编译，构建记录 `20261203-144956-087`，诊断版为 **2026120303**。两份反汇编均确认 LVGL 监视器按 `LV_ALIGN_TOP_RIGHT` 对齐。本机 `artifacts/dev-fps-overlay/plan-{main,293}.json` 保存包、构建和正文指纹。两份随后均已上板，结果见[帧率对照记录](STATUS.md#current)。旧诊断工作树已移除，构建和设备原始记录保存在本机 `artifacts/speaker-pr-a/fps-fix/worktree-archives/wristflow-fps-293.zip`。

<a id="dev-render-bench"></a>
### Product 开发版渲染测量

普通开发构建带帧率叠层和 `wf_bench`，发布构建默认同时裁剪命令、采集代码和 RAM 缓冲。命令从亮屏静止表盘开始，经 UI 线程导航和程序化滚动或开始训练，走实际的 LVGL 布局、无效区、渲染和提交路径，绕过触摸驱动。表盘和卡片使用现有 LVGL 吸附，分别输出拖动和吸附。场景准备和结束后的页面恢复位于采样窗口外。

| FinSH 场景 | 路径 |
| --- | --- |
| `wf_bench menu` / `menu-images` | 单列菜单纵滚 440 px，分别取顶部和尾部。选择具体资源前，按区间与菜单条目布局确认两段实际覆盖范围 |
| `wf_bench watch` | 表盘与右侧首个组件页之间往返 |
| `wf_bench cards` | 在当前布局定位半卡 `activity_summary`，测相邻页与该卡所在页的横滑。原照片中纵向动作的入口待现场复现 |
| `wf_bench activity-overview` / `activity-metrics` | 活力应用纵滚 0 ↔ 450 px 或 450 ↔ 876 px，分别覆盖总览至首卡和指标卡之间 |
| `wf_bench breathing` | 表盘 → 启动器 → 呼吸首页，触发「开始」的短点击事件。只输出 `start` 阶段，从切入训练首帧采约 6 秒，跨过首次吸气到呼气的切换。采完结束本次训练并回表盘。 |

滚动场景每组四段交替方向，线性段各 1,200 ms。横滑线性段走 ¾ 页，然后交给原生吸附。保持设备、供电、亮度、表盘、布局、分钟与活力数据条件一致，呼吸训练时长也应相同。用 [serial_awake.py](../scripts/serial_awake.py) 申请有期常亮，采完以本次令牌释放。采集脚本使用同一个串口租约，检查稳定版和服务状态，保存原始 UART 和逐组报告。每组前后会读取 `sysinfo` 和 `pm_dump`，时钟或档位读数不同的组单列。

```text
python -B scripts/render_bench.py --port COM5 --location 1-1.1 --release <开发版发布号> --out <新目录> --scene menu --scene watch --scene cards --scene activity-overview --scene activity-metrics --repeat 3
```

呼吸渲染的基线须包含相同的 `breathing` 采样代码。构建配对、完整采样命令和判定见[呼吸开始动画帧率](BREATHING.md#start-render-bench-20261210)。

每帧记录刷新起点、扣除提交回调及等待的 render 时长、flush 回调时长、等待、提交块数和累加像素。提交回调和等待度量的是 LVGL 侧耗时。LVGL 定时器忙碌百分比取同窗口内 `lv_timer_handler` 的墙钟占比，包括其等待。时基 1 ms，帧间隔统计跳过跨段边界，P95 使用 nearest-rank。A/B 两侧使用相同的测量工具和场景。严格的 `e209124` 主线构建用于产物核对，采样 A 在这份主线上叠加同一测量工具。按三组中至少两组改善比较，并检查其余场景和最终人工画面。

从 e209124 重建的开发基线报告为 `artifacts/product/20261203-171007-017/result.json`，正文 3,065,348 B。ELF 中 SW 与旧 EPIC 初始化入口均在，片上绘制块仍是 1 × 78,000 B，PSRAM 暂存帧仍是 351,000 B。片上 RAM 链接区从 BSS 末端至区末为 237,532 B。诊断版 `2026120305` 报告 `artifacts/product/20261203-172605-210/result.json`，正文 3,070,240 B，SHA-256 为 `6bc8029cf6b5dd9e436f366b04b2afbeea2d55063c7625d2af083f3f15b64abc`，BSS 末端至区末为 228,204 B，实际堆峰值还需测量。发布构建报告 `artifacts/product/20261203-172235-843/result.json`，ELF 无采集命令或采集入口。SDK 锁仍为 `421126d9`。

主机 `scripts/Simulate.ps1 -BuildOnly -Jobs 8` 的现有回归 101/101 通过。串口解析复用历史 `sysinfo` 与 `pm_dump` 原流，验证同档、跨档标记以及帧导出行缺失时的拒收。构建日志在本机 `artifacts/render-bench/`。

黄山派经有线 A/B 安装器从稳定 B `2026120304` 到稳定 A `2026120305`，总耗时 125.618 秒，健康、校时以及运行记录保留检查通过。安装报告在本机 `artifacts/ota-usb-install/20261203-173052-813268-2026120305/result.json`。真机用以上脚本将六个场景各采一组。每组前后均为 HCLK 240 MHz、MPI1 144 MHz、MPI2 72 MHz、High Speed。UART 原流与逐组 JSON 在本机 `artifacts/render-bench/bench-05/`，采样后临时常亮已释放，COM5 已关闭。

| 场景与阶段 | FPS | LVGL 定时器忙碌 | 帧间隔中位 / P95（ms） | render 中位 / P95（ms） |
| --- | ---: | ---: | ---: | ---: |
| 单列菜单顶部 | 29.52 | 94% | 34 / 37 | 24 / 28 |
| 单列菜单尾部 | 29.32 | 95% | 34 / 37 | 25 / 30 |
| 表盘横滑 | 30.07 | 95% | 34 / 35 | 24 / 27 |
| 表盘吸附 | 29.32 | 90% | 33 / 34 | 22 / 26 |
| 首页活力半高卡横滑 | 27.84 | 96% | 35 / 45 | 30 / 34 |
| 首页活力半高卡吸附 | 26.02 | 89% | 35 / 46 | 30 / 34 |
| 活力应用总览到首卡 | 29.22 | 95% | 34 / 36 | 24 / 32 |
| 活力应用指标卡之间 | 29.33 | 93% | 34 / 36 | 22 / 24 |

这些读数用于确认场景和采集口径。触摸手感、显示瑕疵和亮灭屏回归仍由各候选最终真机窗口核对。历史照片的纵滚入口仍待复现。

<a id="render-double-buffer-20261203"></a>
### 候选 1 双绘制块对照（未采用）

在同一黄山派上，将 `main@8631661` 的单块诊断版 `2026120305`（A）与候选 `3784893` 的双块诊断版 `2026120306`（B）按场景和组号配对。六个场景各三组，共 18 对。表盘横滑和首页活力半高卡横滑各从同组拆出吸附阶段。组前后均回读 HCLK 240 MHz、MPI1 144 MHz、MPI2 72 MHz、LCD 200 Mbps 和 High Speed。表盘分钟与活力实时数据未冻结。

- **源码**　候选选用锁定 SDK 的 `LV_FB_TWO_NOT_SCREEN_SIZE`，两个 390 × 100 RGB565 绘制块各 78,000 B。A/B 生成配置只差绘制块数量，沿用 `PARTIAL`、旧 EPIC 和 PSRAM 暂存帧。
- **编译**　B 的官方 SCons 构建报告为 `artifacts/product/20261203-174332-119/result.json`，固件正文 SHA-256 为 `f762be7292d427980c418525d3efb7ced14a7b1eb0308316dcec44cd4443bfdd`，A 的构建见上节。
- **主机**　`scripts/Simulate.ps1 -BuildOnly -Jobs 8` 的 CTest 101/101 通过。历史 UART 回放复核了 A 的 18 组及 B 首窗 7 组、补窗 11 组。补窗有一组帧导出不完整，保留当次常亮并单独重测该组。
- **真机**　有线安装 `plan → install → status` 确认 B 为稳定槽 B，健康、RTC 和运行记录检查通过。系统堆总量从 228,172 B 降到 150,140 B，减少 78,032 B。两版已测最高分配量均为 108,600 B，峰值余量从 119,572 B 降到 41,540 B。采集结束释放临时常亮并关闭串口。安装报告位于本机 `artifacts/ota-usb-install/20261203-174721-323471-2026120306/`，原始 UART、`comparison.json` 及常亮回执位于本机 `artifacts/render-bench/double-buffer/`。

| 场景 | 第 1 对 FPS A → B | 第 2 对 FPS A → B | 第 3 对 FPS A → B | 帧间隔 P95 三组中位 A → B（ms） |
| --- | ---: | ---: | ---: | ---: |
| 单列菜单顶部 | 29.54 → 29.57 | 29.58 → 29.56 | 29.56 → 29.63 | 37 → 37 |
| 单列菜单尾部 | 29.30 → 29.55 | 29.29 → 29.59 | 29.25 → 29.48 | 37 → 37 |
| 表盘横滑 | 29.96 → 30.60 | 29.95 → 30.71 | 29.76 → 30.39 | 36 → 35 |
| 表盘吸附 | 29.00 → 31.04 | 28.38 → 31.00 | 28.34 → 30.98 | 34 → 34 |
| 首页活力半高卡横滑 | 27.43 → 28.32 | 27.61 → 28.62 | 27.35 → 28.57 | 46 → 44 |
| 首页活力半高卡吸附 | 25.84 → 26.87 | 25.45 → 27.35 | 26.60 → 27.02 | 46 → 41 |
| 活力应用总览到首卡 | 29.08 → 29.30 | 29.09 → 29.54 | 29.28 → 29.41 | 36 → 36 |
| 活力应用指标卡之间 | 29.42 → 29.67 | 29.51 → 29.92 | 29.54 → 29.93 | 36 → 36 |

各场景 render 中位数为 22–30 ms，两版相同。A 的 flush 回调中位数为 1–8 ms，等待中位数从 2 ms 降到 0 ms，部分场景的 flush 回调中位数增加 2 ms。活力应用总览到首卡的 render P95 有两组增加 1 ms，等于计时粒度，整帧 P95 持平。

操作者确认画面无撕裂、残影或丢字，吸附与自然息屏后短按 KEY1 亮屏正常，手滑时未感到收益。各阶段 FPS 中位数提升 0.01–2.62，菜单顶部和尾部分别只提高 0.01 和 0.26。结合堆容量代价和 render 耗时占比，用户决定保留单块，双块代码 [PR #299](https://github.com/e-n-ye/wristflow/pull/299) 已关闭且未合并。将来若评估需要双块的 EPIC Render List 后端，可复用本节的数据作为旧后端对照。

<a id="render-menu-round-fill-20261203"></a>
### 单列菜单热点及候选 4 对照（未采用）

`main@8929a59` 重建单块开发基线，构建记录为 `artifacts/product/20261203-192920-417/result.json`。固件正文与原 `2026120305` 的签名包一致，离线 `plan` 通过后经有线安装恢复到稳定 A，校时和运行记录核对通过。`wf_bench menu` 与 `menu-images` 各测三组，FPS 三组中位分别为 29.51 和 29.35，render 分别为 24 和 25 ms。顶部覆盖滚动坐标 0–440，包含呼吸训练彩图，尾部覆盖 546–986，包含指南针彩图。两窗均有 80×80 圆底和 `icons_44` 字形。

同一开发版计时补丁只在两个菜单采样窗累计匹配绘制函数的 AON 计数。以下为每组累计时长除以该组帧数，采用 32,768 Hz 时基。计时包含绘制调用内的处理，EPIC 返回后的尾部等待不在分项中。

| 资源 | 实测绘制入口 | `-Oz` 顶部（ms/帧） | `-Oz` 尾部（ms/帧） |
| --- | --- | ---: | ---: |
| 80×80 圆底 | 软件填充 | 4.05–4.09 | 4.07–4.15 |
| `icons_44` | 旧 EPIC label | 2.69–2.71 | 2.82–2.92 |
| 标题 `title_24` | 旧 EPIC label | 2.62–2.63 | 2.34–2.35 |
| 两张缩放彩图 | 旧 EPIC image | 0.11–0.12 | 0.27–0.30 |

- **源码**　候选 4 提前测试，只在 Product SCons 为已测到热点的 `lv_draw_sw_fill.c` 追加 `-O2`。核对 1,141 条编译命令，仅该文件的有效优化等级改变。SDK 锁、vendor、XML 和生成资源均未修改。
- **编译**　计时版 A `2026120307` 与 B `2026120308` 使用同一分项计时补丁，构建报告分别为 `artifacts/product/20261203-193548-695/result.json` 和 `artifacts/product/20261203-194132-972/result.json`。B 的正文从 3,070,944 B 增至 3,071,296 B，静态 RAM 不变。待审代码 `1cce991` 的普通开发构建报告为 `artifacts/product/20261203-194346-040/result.json`，`lab_check.py build` 通过。
- **主机**　`scripts/Simulate.ps1 -BuildOnly -Jobs 8` 的 CTest 101/101 通过。
- **真机**　A 稳定槽 B、候选 B 稳定槽 A，均经有线 A/B 安装，健康、RTC 和运行记录检查通过。六场景各三组，稳定版本和组前后时钟一致（HCLK 240 MHz、MPI1/MPI2 144/72 MHz、LCD 200 Mbps、High Speed）。表盘分钟及活力数据未冻结。A 尾部第 3 组与活力指标卡之间第 1 组导出不完整，保留原常亮，仅重测缺失组及尚未采集的组。B 18 组全收。原始证据位于本机 `artifacts/render-bench/menu-hotspot-20261203/`，配对文件为 `comparison-0307-0308.json`。

| 场景 | 第 1 对 FPS A → B | 第 2 对 FPS A → B | 第 3 对 FPS A → B | 帧间隔 P95 三组中位 A → B（ms） |
| --- | ---: | ---: | ---: | ---: |
| 单列菜单顶部 | 29.58 → 29.50 | 29.58 → 29.47 | 29.54 → 29.57 | 37 → 37 |
| 单列菜单尾部 | 29.07 → 29.20 | 29.38 → 29.34 | 29.50 → 29.13 | 37 → 37 |
| 表盘横滑 | 29.90 → 30.02 | 30.01 → 29.95 | 30.19 → 29.86 | 35 → 36 |
| 表盘吸附 | 29.28 → 28.96 | 28.36 → 28.93 | 29.28 → 27.98 | 34 → 34 |
| 首页活力半高卡横滑 | 27.95 → 27.51 | 27.90 → 27.74 | 27.87 → 27.28 | 45 → 46 |
| 首页活力半高卡吸附 | 26.08 → 25.87 | 26.92 → 25.61 | 26.08 → 25.67 | 45 → 47 |
| 活力应用总览到首卡 | 29.19 → 29.17 | 29.60 → 29.14 | 29.27 → 29.26 | 36 → 36 |
| 活力应用指标卡之间 | 29.42 → 29.52 | 29.54 → 29.62 | 29.63 → 29.43 | 35 → 36 |

圆底调用的每帧耗时中位下降 0.04–0.06 ms（顶部 4.09 → 4.03，尾部 4.08 → 4.04）。菜单两个目标窗各仅 1/3 组 FPS 改善，首页活力半高卡横滑及吸附 FPS 各三组均下降。主会话审阅决定不采用候选 4，免做该候选的操作者实看。[代码 PR #301](https://github.com/e-n-ye/wristflow/pull/301) 已关闭且未合并。

候选 2 的分项计时确认 80×80 圆底的软件绘制约 4.05–4.15 ms／帧，在圆底、图标字形和缩放彩图三类菜单资源中最高。资源替换并入 UI 改版图标批次 UI-3，复用 `wf_bench menu` 和 `menu-images` 验收。

收尾时以仓库 `main@8929a59` 的固件源码重建普通 Product 开发版，构建报告为 `artifacts/product/20261203-195156-898/result.json`。离线 `plan` 核对正文与单块 `2026120305` 签名包一致。原黄山派首轮常亮申请无串口回执，操作者短按 KEY1 并确认亮屏后，常亮申请成功，经有线 A/B 安装从 `2026120308` 稳定槽 A 恢复到 `2026120305` 稳定槽 B。试启动、健康（`trial=0 services=1`）、RTC 及运行记录检查通过，安装至校时共 124.295 秒。新版短时常亮收到 `stopped`，COM5 已关闭。本机安装报告为 `artifacts/ota-usb-install/20261203-195430-121644-2026120305/result.json`，常亮回执在 `artifacts/render-bench/menu-hotspot-20261203/restore-main-stop-0305/`。

<a id="ui-3-editor-handoff"></a>
### 2026-12-05 UI-3 官方导出与菜单回归

`codex/ui-3-icons` 从主线 `7485c74` 开始准备资源。Python 3.13.14、Pillow 13.0.0。生成 Product 菜单 PNG 的命令如下，添加 `--all-icons` 时应将输出指向独立审阅目录。

```text
uv run --no-project --python 3.13 --with pillow==13.0.0 python -B scripts/generate_menu_icons.py --output ui/xml/images
```

用户在本工作树的 `ui/xml/project.xml` 用官方 Editor 2.0.1 Community 执行 **Export Code and Recompile**（Ctrl+B），报告 `Project compiled successfully`。核对列表及三列组件、56 份 RGB565 图像的尺寸和 stride、初始化、声明及 CMake 清单。现有其他生成 C 只有行尾变化，Git 内容一致。实际导出像素的哈希与量化差异见本机 `artifacts/ui-3-icons-host/official-export.json`。

- **运行时**　`create_product_menu()` 绑定原尺寸常态和按下态背景图，列表通过原生 `STATE_TRICKLE` 将按钮状态传给 `menu_icon_slot`。模板保持原按钮尺寸、文本位置与点击区，运行时保留菜单过滤、顺序和滚动。三列独立使用透明按钮模板，UI Demo 的原蜂窝组件继续复用旧模板。
- **主机**　GCC 15.2.0、锁定 SDK 的 LVGL 9.4.0。构建使用 `cmake -S tests -B artifacts/ui-3-icons-host/ctest-candidate -G Ninja -DWRISTFLOW_SDK_ROOT=<锁定 SDK> -DCMAKE_C_COMPILER=<GCC> -DCMAKE_BUILD_TYPE=Debug`，运行完整 CTest 103/103。真实 390×450 快照在 `artifacts/ui-3-icons-host/lvgl-snapshots/`。指针拖动会取消按下态而不打开应用，两种布局回到同一滚动位置后与常态快照逐像素一致，按下帧差异只落在 56／88 px 图像区，抽检图像边缘为纯黑。保留列表和三列顶尾快照及 `verification.json`。
- **固件**　`pwsh -NoProfile -NonInteractive -File scripts/Build.ps1 -Example <product|ui_demo> -Jobs 10` 依次构建，SCons 窗口为 18:30:26–18:45:38。基线在 `7485c74` 的独立分离工作树 `artifacts/ui-3-icons-host/baseline-7485c74/` 中构建，Product／UI Demo 构建报告分别为该目录下的 `artifacts/product/20261205-183026-238/` 和 `artifacts/ui_demo/20261205-183650-639/`。候选在本工作树构建，报告为 `artifacts/product/20261205-184120-794/` 和 `artifacts/ui_demo/20261205-184337-568/`，产物另冻结为 `artifacts/ui-3-icons-host/candidate-{product,ui_demo}-build-artifacts.zip`。四次构建均通过，均未烧录。56 份菜单图在两个目标中的链接 EZIP 载荷逐字节相同，用官方工具解码后与 Editor 导出的 RGB565 逐像素一致，见 `linked-ezip-verification.json`。
- **Flash**　`python -B scripts/flash_audit.py --result <result.json> --readelf <锁定工具链 arm-none-eabi-readelf> --output <新账单>` 核算链接后加载跨度。Product 由 3,071,608 B 增至 3,152,168 B（+80,560 B），UI Demo 由 2,720,596 B 增至 2,801,180 B（+80,584 B），字库不变。[分项](FLASH-CAPACITY.md#ui-3-ezip-host-preparation)
- **签名**　使用 `scripts/ota_release.py --build-result <result.json> --release <发布号> --out-dir <新目录>` 签名，`scripts/ota_usb_install.py plan --package <offline_install.bin> --build <result.json>` 离线校验通过。下表的包和 plan 报告位于 `artifacts/ui-3-icons-host/release-<发布号>/` 及 `plan-<发布号>.json`。

| 角色 | 发布号 | 正文 B | 正文 SHA-256 | 签名包 SHA-256 |
| --- | --- | ---: | --- | --- |
| 基线 `7485c74` | `2026120581` | 3,071,608 | `9be7ea2e712320da1c2b17b25cd30f65d9cd49046334b2f77b5a655b213fb15d` | `ba2a9176ff8fbaf9778ecbfd00e408fcf41a3f82545a8a7b0d47a8acc99d2eed` |
| UI-3 候选 | `2026120582` | 3,152,168 | `cdf3d2b63273f1e3db041ad81c43aac477edaf133773e37c4e8b23cdd711f6ac` | `05f174e3b1807b99f3f80af78cae9cd4e4fb4287cfaa703d7c153fa993b1fc83` |

候选正文对应本分支提交的源码，提交时只把生成 C 的行尾规范化，Git 内容与构建输入一致。上板配对沿用[渲染验收口径](STATUS.md#current)：`wf_bench menu` 与 `menu-images` 每侧各三组，验收末态留候选版。基线分离工作树在配对完成前保留，配对结束后按确切路径清理。

<a id="ui-3-device-pairing-20261208"></a>
### 2026-12-08 UI-3 真机配对（通过）

**版本**　分支变基到 `main@7591a5e` 后，A 和 B 都按开发构建 `Build.ps1 -Example product -Jobs 8` 重新编译。A 为主线 `2026120809`，构建 `artifacts/product/20261208-215446-569`，签名包 SHA-256 `5ac62a50411141a21ef9eb269d6320a964c59db3da4ff1141b47584dc4ea3f92`。B 为 UI-3 `2026120810`，构建在本工作树 `artifacts/product/20261208-215850-069`，签名包 SHA-256 `4e0b96faa061eb9209b1dcabd61e980c93404a434b6fdb7ec7971be88bf6a522`。两版离线 `plan` 都通过。变基后完整 CTest **105/105**。

**安装**　原黄山派 COM5（1-1.1，`DisableModemOutHandShake=1`），电池和板载 USB 同接，用 SDK Python 3.13.15 运行有线 A/B 安装器。A 从 `2026120808` 装到稳定槽 B，B 从 A 装到稳定槽 A。两次都通过试启动、健康检查、校时和运行记录保留。安装前快照有两次被充电日志 `[power] USB OK …` 截断记录行，一次截在令牌中间，一次截在 `offset` 中间，现有 `power_log_splice` 都没有识别出来，安装器在 RTS 前退出，没有写入；直接重试后通过。这个检测缺口另作工具问题处理。从另一个工作树安装时，构建和主机工具包都要使用该工作树内的路径。

**配对**　`render_bench.py --scene menu --scene menu-images --repeat 3`。应用布局须为列表，并从表盘首页开始，否则固件分别返回 `scene_unavailable` 和 `start_on_idle_watchface`。12 组前后时钟一致：HCLK 240 MHz，MPI1／MPI2 144／72 MHz，LCD 200 Mbps，High Speed。原始数据在主工作树的 `artifacts/ui3-bench/bench-{A-0809-r3,B-0810}/`。

| 场景 | 组 | FPS A → B | render 中位 A → B（ms） | 帧间隔 P95 A → B（ms） |
| --- | --- | ---: | ---: | ---: |
| 菜单顶部 | 1 | 34.41 → 41.72 | 24 → 19 | 34 → 28 |
| 菜单顶部 | 2 | 34.39 → 41.89 | 24 → 18 | 33 → 27 |
| 菜单顶部 | 3 | 34.55 → 41.85 | 24 → 18 | 33 → 27 |
| 菜单尾部（含两张彩图） | 1 | 33.60 → 42.12 | 25 → 19 | 34 → 27 |
| 菜单尾部 | 2 | 33.68 → 42.19 | 26 → 19 | 34 → 27 |
| 菜单尾部 | 3 | 34.27 → 42.11 | 25 → 19 | 34 → 26 |

**判读**　两个目标场景各 3/3 组改善，FPS 提高约 22–25%，每帧 render 少 5–7 ms，比 12/03 测到的圆底 4 ms 还多，因为 `icons_44` 字形绘制（约 2.7 ms）也一并去掉了。本批只改菜单资源和菜单构造，表盘和卡片路径不变，所以没有另测其余场景。操作员 12/08 在 B 上检查了列表和三列网格中的二十个图标及按下态，确认外观正常。设备末态为 B `2026120810`（开发版，稳定槽 A）。

<a id="co5300-te-20261203"></a>
### 2026-12-03 CO5300 垂直同步对照

- **源码**　基线为 `ed12082`。对比两次构建记录的 658 个源输入，B 仅在 Product `proj.conf` 关闭 `CONFIG_LCD_CO5300_VSYNC_ENABLE`。锁定 SDK 的 CO5300 驱动据此选择 `HAL_LCDC_SYNC_VER` 或 `HAL_LCDC_SYNC_DISABLE`。设备、驱动代码和 SDK 锁沿用同一基线。
- **编译**　使用 `scripts/Build.ps1 -Example product` 的两份 SCons 构建，A `2026120309` 的 ELF `syn_mode=1`，B `2026120310` 为 `0`。正文分别为 3,070,240 和 3,070,240 字节，签名包和 `ota_usb_install.py plan` 均核验通过。普通开发版 `2026120305` 与 A 正文一致，发布号不同。B 安装时仅临时套用与构建清单哈希相符的 `proj.conf`，安装器结束即按字节恢复原文件。
- **主机**　既有 `host-ctest.log` 记录 CTest 101/101 通过。冻结构建及签名包独立复核通过。命令、清单和日志在主工作树 `artifacts/render-bench/co5300-te-20261203/`。
- **真机恢复**　首次 A 安装在 `500 kbaud` 读取 boot 时超时。板端尾部仍有 `CRC:0xb21ca93b` 和 `OK`，与成功窗口一致。主机串口原流只记录 59,976 B，较成功读回的 61,440 B 少 1,464 B。FTAB 与成功窗口逐字节一致，未发出 Flash 擦写命令，也未提交 READY。随后一次获准的 `burn_reset` 收到应用 shell 的 `command not found`，复位未获证实。常亮请求无回执，黑屏经短按、长按 KEY1 和拔插 USB 均未恢复。接续时在 USB 和电池连接的原黄山派上核对 COM5／`1-1.1`，只发一次 100 ms RTS 脉冲，以 1 Mbaud 采集到 Product 启动。立即取得 1,200 秒常亮回执，确认稳定槽 B `2026120305`、`trial=0 services=1`。恢复期间主机未发出 Flash 擦写命令，启动报告 RTC 未同步。启动原流和命令事件在本机 `artifacts/render-bench/co5300-te-20261203/rts-recovery-01/`。
- **真机安装**　A 版复试及 B 版均完整读回 boot 并核对 SHA-256。稳定槽依次为 A `2026120309`、B `2026120310`，试启动、健康、RTC 和运行记录检查通过，两次安装至校时分别 124.707 秒和 124.275 秒。两版均在安装完成后立即重新申请常亮。本机安装报告在 `artifacts/ota-usb-install/` 的 `20261203-203720-237287-2026120309/`、`20261203-204056-722121-2026120310/`，首轮超时证据在 `20261203-202231-759215-2026120309/`。

`wf_bench watch`、`menu`、`cards` 各三组。表盘和首页卡片分别比较横拖与松手吸附。两版各组前后均为 HCLK 240 MHz、MPI1／MPI2 144／72 MHz、LCD 200 Mbps，PM 为 High Speed。串口原流与逐组报告在本机 `artifacts/render-bench/co5300-te-20261203/` 的 `a-retry-01/bench/` 和 `b-run-01/bench/`，独立原流解析与配对为 `comparison-0309-0310.json`。

| 场景 | 第 1 对 FPS A → B | 第 2 对 FPS A → B | 第 3 对 FPS A → B | 帧间隔 P95 三组中位 A → B（ms） |
| --- | ---: | ---: | ---: | ---: |
| 表盘横拖 | 29.88 → 33.82 | 30.07 → 35.94 | 29.98 → 35.88 | 35 → 31 |
| 表盘吸附 | 29.39 → 33.59 | 29.25 → 36.58 | 29.79 → 36.42 | 34 → 30 |
| 单列菜单纵拖 | 29.49 → 35.28 | 29.42 → 35.31 | 29.54 → 35.09 | 37 → 33 |
| 首页卡片横拖 | 27.54 → 28.90 | 27.61 → 28.78 | 27.46 → 29.06 | 45 → 38 |
| 首页卡片吸附 | 25.76 → 27.52 | 25.84 → 27.41 | 25.70 → 27.42 | 45 → 38 |

15 对 FPS 均上升。表盘横拖和吸附的每帧 flush 三组中位均从 6 ms 降至 1 ms，相应 render 为 24 ms 和 23 ms。菜单 flush 从 6.5 ms 降至 1 ms。操作者在 B 版实看表盘横滑及吸附、菜单纵滚和首页卡片横滑，反馈「三处没有看到撕裂、残影或丢字，手感与平时差不多」。目视和手感反馈覆盖这次手势和现场条件。

操作者反馈后用有线 A/B 安装器恢复普通 Product 开发版 `2026120305`，回读稳定槽 A（`trial=0 services=1`），试启动、RTC 和运行记录保留检查通过，安装至校时用时 124.112 秒。恢复版临时常亮随后收到 `stopped`，COM5 已关闭。末态记录在本机 `artifacts/ota-usb-install/20261203-204826-295443-2026120305/result.json`，常亮清理证据在 `artifacts/render-bench/co5300-te-20261203/restore-after-visual-01/awake-stop/`。

<a id="co5300-te-product-20261203"></a>
### 2026-12-03 Product CO5300 垂直同步候选 `2026120311`

- **源码**　基于 `main@d006e55`，固件改动仅在 [Product proj.conf](../apps/product/project/proj.conf) 关闭 `CONFIG_LCD_CO5300_VSYNC_ENABLE`。驱动仍发送面板初始化命令 `0x35`，`HAL_LCDC_SYNC_DISABLE` 使 LCDC 提交不再等 TE 信号。保持 SDK、板卡默认配置以及 UI Demo、Bringup、OTA 接收器等独立目标原有配置，现有 A/B 和目视证据针对 Product；同用 Product 工程配置的诊断构建也继承此开关。[范围决定](BASELINE.md#co5300-te-candidate-20261203)
- **编译**　`pwsh -NoProfile -ExecutionPolicy Bypass -File scripts/Build.ps1 -Example product -Jobs 10` 通过，原构建报告为本机 `artifacts/product/20261203-205851-081/result.json`。生成 `.config` 显式关闭，`rtconfig.h` 无对应宏，仍选择 CO5300，LVGL 刷新周期仍为 16 ms。GDB 从 ELF 读出 `lcdc_int_cfg_qadspi.cfg.spi.syn_mode=0`（`HAL_LCDC_SYNC_DISABLE`），并定位 `wf_bench`。与已上板的诊断 B `2026120310` 比较，658 项记录的源输入、主 BIN、主 ELF、`.config` 和 `rtconfig.h` 均一致。冻结副本复核 29 项产物的原始哈希。
- **主机**　`pwsh -NoProfile -ExecutionPolicy Bypass -File scripts/Simulate.ps1 -BuildOnly -Jobs 8` 的完整 CTest 101/101，44.98 秒。使用 `scripts/ota_release.py --build-result <冻结 result.json> --release 2026120311 --out-dir <发布目录>` 签名，`scripts/ota_usb_install.py plan --package <offline_install.bin> --build <冻结 result.json>` 离线通过。正文 3,070,240 B，SHA-256 为 `174c2ea68b3a60fa49fe38116df45e0efba066f3d30dfce1d3b27b0cb36d572d`。签名包 SHA-256 为 `bab9bcb9c30c969d3cb334ddaee443cf723b4d7a4445c0cb8c4977339fa2b273`。冻结报告、包及核验日志在本机 `artifacts/product-co5300-vsync/`。离线复核了原 `2026120305` 签名包和既有 `wired-ab-host-lf` 安装工具。
- **真机**　操作者授权后完成 `2026120311` 有线安装，稳定槽 B，试启动、健康确认、RTC 和运行记录保留通过。安装至校时 125.428 秒。[安装与现场条件](HARDWARE.md#co5300-te-candidate-device-20261203)

同版由 `scripts/render_bench.py --port COM5 --location 1-1.1 --release 2026120311 --out <新目录> --scene watch --scene menu --scene cards --repeat 1` 各采一组。每组前后均为 HCLK 240 MHz、MPI1／MPI2 144／72 MHz、LCD 200 Mbps、High Speed。表盘横滑 34.91 FPS、吸附 35.51，单列菜单 35.16，首页活力半高卡横滑 29.05、吸附 26.97。前四项落在历史 B 版范围，卡片吸附较历史 B 最低值 27.41 低 0.44 FPS，帧间隔 P95 为 42 ms（历史 B 三组中位 38 ms、A 为 45 ms），FPS 仍高于历史 A 的 25.70–25.84。三组各阶段的每帧 flush 中位均为 1 ms。保留三组原始对照，本次单组用于同版复核。串口原流和报告在本机 `artifacts/product-co5300-vsync/device-01/bench/`，采集串口已关闭。

**功耗边界**　历史对照中表盘横滑、吸附和单列菜单的 LVGL 刷新约多两成，首页活力半高卡增幅较小。在同样时长的手势中，渲染与 LCD 提交会更频繁，每帧等待也缩短，提交块数和像素受无效区影响。帧率增幅无法换算为电流或续航。静止画面仍由 [LVGL 无效区](../vendor/SiFli-SDK/external/lvgl_v9/src/core/lv_refr.c#L749) 驱动，零无效区时不会提交像素；时钟、状态更新、动画及开发版性能叠层仍会产生局部刷新。关闭的是 LCDC 等待，面板自身扫描与 TE 输出功耗未经测量。本轮不测功耗。

**全页面目视检查通过**　操作者经主会话确认，亮屏清单所见画面未观察到撕裂、残影或丢字。释放串口常亮后，呼吸开始可进入动画，AOD 进入与退出未见三类异常，正常熄屏和短按 KEY1 亮屏正常，从设置关机及长按 KEY1 开机的画面均正常。关开机结果来自操作者目视。

**独立后续项**　此前呼吸「开始」偶发无响应，释放串口常亮后同版未复现。源码显示，串口常亮与呼吸训练共用独占显示租约，训练申请被拒时会立即返回首页。现有串口未捕获当时的单次触摸，租约冲突保留为诊断线索。天气曾显示同步中，随后自行同步，缺少起止时间戳；指南针无数据沿用已知 MMC5603NJ 自检失败记录。这些应用观察按独立记录处理，本候选验收已通过。诊断原流及细节在本机 `artifacts/product-co5300-vsync/device-01/page-observations.md` 及同目录采集记录。[呼吸租约处理](../ui/runtime/breathing_view.c#L50) · [显示租约所有权](../core/display_policy.c#L18)

| 场景 | 场景 |
| --- | --- |
| 表盘横滑与吸附 | 组件页 |
| 控制中心上滑 | 通知下滑与详情 |
| 单列菜单、三列菜单分别查看 | 设置长列表 |
| 闹钟、倒计时、秒表分别查看 | 呼吸动画 |
| 指南针 | 2048 方块动效 |
| 天气 | 活力应用 |
| 充电页 | AOD 进入与退出 |
| 亮屏与熄屏 | 开机与关机画面 |

<a id="td1511c-build-20261203"></a>
### 2026-12-03 TD1511-C 诊断软件核验

- 用 GCC 15.2.0 和 Ninja 将 `tests` 配置到 `artifacts/speaker-pr-a/host`，构建并运行 `product_audio`、`product_charger_bus`、`product_motor` 和 `product_motor_board`，4/4 通过。音频替身在 SDK 打开、写入和关闭调用中推进硬定时器，同时检查淡变、固定幅度、显式停止、关机／OTA 交接、取消后的迟到返回、错误及清理未确认时拒绝重播。真实板级 LCD 适配与充电总线封装在测试中均不得写入音频引脚。
- 上板前于草稿 PR #293 的 `656d610` 执行 `cmake --build artifacts/speaker-pr-a/host --parallel 10` 和 `ctest --test-dir artifacts/speaker-pr-a/host --output-on-failure --timeout 60 --parallel 6`。完整 CTest **101/101**，24.88 秒。构建和测试原始日志在本机 `artifacts/speaker-pr-a/hardware/` 的 `host-full-build.log`、`ctest-full.log`。
- 执行 `pwsh -NoProfile -ExecutionPolicy Bypass -File scripts/Build.ps1 -Example product -Jobs 10`。首轮因 Product 音频源码漏引 GPIO 声明失败，补齐后退出 0。最终 `artifacts/product/20261203-141531-839/result.json` 的 655 项源输入和 29 项产物重算 SHA-256 一致。实际配置选择 HCPU 音频管理器、CODEC、AUD PRC 和 TX0 DMA，AW8155 与蓝牙音频关闭。map 和反汇编确认加载锁定 SDK 的 `audio_server.o`、`drv_audprc.o`、`drv_audcodec_m.o`，SDK 的 PA start/stop 直接返回，LCD 驱动通过 Product 封装调用项目板级实现。
- 主 BIN **3,063,292 B**，SHA-256 `7c77f516b8ff8318addd71daeb345c5443daf2f5f766c6f1b8584fbb6622d2df`。较同布局 12/02 构建增加 23,560 B。按 4 MiB 槽尾预留 4 KiB 签名扇区，有线 A/B 正文余 **1,126,916 B**。链接报告 HCPU RAM 用 285,732／523,264 B。接收器镜像不属本轮。对应有线安装和板端观察见[同版首窗](HARDWARE.md#td1511c-first-window-20261203)。

包装脚本最终调用的官方命令：

```powershell
# 在项目根目录加载包装器，内部用已安装的 Python 离线检查并导出官方环境
. .\scripts\Set-LocalEnvironment.ps1
Enable-SdkEnvironment

# 基础程序
Push-Location .\vendor\SiFli-SDK\example\get-started\hello_world\rtt\project
scons --board=sf32lb52-nano_n16r16 -j4
Pop-Location

# BLE 外设
Push-Location .\vendor\SiFli-SDK\example\ble\peripheral\project
scons --board=sf32lb52-nano_n16r16 -j4
Pop-Location
```

这些命令只构建。生成的 `download.bat`、`uart_download.bat`、`sftool_param.json` 是产物，不能在未确认板卡、电源和端口时执行。

<a id="td1511c-fps-fix-20261203"></a>
### 2026-12-03 短音降帧修复候选 2026120304

- **源码**　`c8d9753` 的两个 Product ELF 均确认锁定 SDK 的 `pm_scenario_stop` 调用项目的 `__wrap_rt_pm_run_enter`。`audiosvr` 的 Medium 降档被拦截，SDK 继续执行音频场景与 DeepWFI 清理。普通 Product 原有的息屏门控与亮屏恢复逻辑继续生效。[播放契约](BOARD-RESOURCES.md#td1511c-playback-20261203)
- **主机**　`cmake --build artifacts/speaker-pr-a/host --parallel 10` 后运行 `ctest --test-dir artifacts/speaker-pr-a/host --output-on-failure --timeout 60 --parallel 6`。完整 **101/101**，32.62 秒。音频用例覆盖清理时保留档位，以及其他调用者继续使用 SDK 策略。
- **编译**　`scripts/Build.ps1 -Example product -Jobs 10` 通过，报告 `artifacts/product/20261203-155132-713/result.json`，正文 3,063,364 B，SHA-256 `96ac79790c82fd96aa84836746700c4890ba144abcc0c2650c3724c695f045f8`。叠层诊断工作树 `D:/MY_Desk/project/wristflow-fps-293-fix` 复用 `2026120303` 的叠层补丁与锁定 SDK，用本机 `artifacts/speaker-pr-a/fps-fix/build-overlay.ps1 -Example product -Jobs 10` 构建通过，报告原在诊断工作树 `artifacts/product/20261203-155948-588/result.json`，现已随源码快照和安装证据归档到本机 `artifacts/speaker-pr-a/fps-fix/worktree-archives/wristflow-fps-293-fix.zip`。两份报告都经 `lab_check.py build` 校验，叠层 ELF 含 LVGL 性能监视器。
- **签名与预案**　在诊断工作树用 `scripts/ota_release.py --build-result <叠层构建报告> --release 2026120304 --out-dir <发布目录>` 签名，再运行 `scripts/ota_usb_install.py plan --package <offline_install.bin> --build <叠层构建报告>`。主目录 `artifacts/speaker-pr-a/fps-fix/` 留存 `release-2026120304/offline_install.bin` 和 `plan-2026120304.json`。正文 3,065,348 B，SHA-256 `44abf683c426d21842045e2fe84281578ecf8c241be6322b836db8a5ca654119`。签名包 SHA-256 `335d1b5e3b93488cbdb9ee072be89e5fad86be3ddbb08cd04e2169a06e14bc8d`。初次从主目录核对叠层报告触发源文件路径保护，切到候选工作树并关联现有锁定 SDK 后通过。
- **真机**　稳定槽 B 安装、短音前后时钟与动态 FPS 对照已通过。操作者确认自然黑屏后 KEY1 亮屏恢复。唤醒后串口 PM／时钟回读未取得。[同版真机记录](HARDWARE.md#td1511c-fps-fix-device-20261203)

## 重新取得源码

项目的 `.gitmodules` 使用官方 GitHub 地址。已有项目 checkout 时执行：

```powershell
git submodule update --init --recursive
git -C vendor/SiFli-SDK rev-parse HEAD
git -C vendor/SiFli-SDK submodule status --recursive
```

项目现有公开仓库 `https://github.com/e-n-ye/wristflow` 和首次基线 `27ee4d1`；新电脑克隆方式见 [开发流程](../CONTRIBUTING.md)。初次获取 SDK 时本轮实际使用：

```powershell
git -c http.lowSpeedLimit=1000 -c http.lowSpeedTime=30 clone --branch v2.5.1 --depth 1 https://gitee.com/SiFli/sifli-sdk.git vendor/SiFli-SDK
git -C vendor/SiFli-SDK submodule update --init --recursive --depth 1
```

仅在目标目录不存在时使用 clone 命令。GitHub 与官方 Gitee 镜像的 v2.5.1 标签已独立核对为同一提交。当前本地 SDK origin 是 Gitee，递归子模块也从 Gitee 取得；根项目对外记录的 URL 为 GitHub，提交一致。

## 产物与实际结果

每个示例 `project/build_sf32lb52-nano_n16r16_hcpu/` 下有：

- `main.elf`、`main.map`、`output/main.bin`、HEX。
- `bootloader/bootloader.elf`、`bootloader/output/bootloader.bin`。
- `ftab.bin`、`sftool_param.json` 和下载脚本。
- `.config`、`rtconfig.h`、编译数据库。
- BLE 额外包含官方 LCPU 子工程产物；这不构成任意自定义 LCPU 算法受支持的证明。

完整根路径：

```text
D:/MY_Desk/project/wristflow/vendor/SiFli-SDK/example/get-started/hello_world/rtt/project/build_sf32lb52-nano_n16r16_hcpu/
D:/MY_Desk/project/wristflow/vendor/SiFli-SDK/example/ble/peripheral/project/build_sf32lb52-nano_n16r16_hcpu/
```

| 示例 | 首次完整构建 | main.bin 大小 | SHA-256 |
|---|---|---:|---|
| Hello World | 退出码 0，链接成功 | 296832 B | `5d8e0fc8ce5e81fb2d4ab392786cd9176bd8855d2993d2e2b3d020732798ae7a` |
| BLE peripheral | 退出码 0，链接成功 | 486552 B | `9764d328867fad99989125b7e26bfa43cdfa291581a96c4acbfc9d9dbcef5d0f` |

初次完整构建证据保存在 [evidence/2026-09-21](evidence/2026-09-21)：两个 `*-first-build.json` 记录版本、命令、产物大小与哈希，`*.config` 为配置快照，`*-build.txt` 为实际完整 SCons 日志。最初记录器的 SCons 字段仅捕获了横幅，版本由官方 Python 锁文件与后续增量记录核实为 4.10.1；现已保存完整版本输出。

每次新构建还会生成 `artifacts/<hello|ble|bringup|ui_demo|product>/<时间>/build.log`、`result.json` 和配置副本；这些本机产物被 Git 忽略。`exit_code` 是 SCons 退出码，脚本还检查主 ELF、主 BIN、分区表和配置存在且非空，元数据命令失败会报错。记录中的 `project_sources` 保存工程入口和应用源文件哈希，UI Demo/Product 还记录 XML、字体/图片、共享核心与 UI 源码，产品目标另记录分区覆盖文件。增量构建复用未变文件是正常行为，不要求产物时间一定等于本次执行时间。

## 配置核验

| 配置 | Hello | BLE |
|---|---|---|
| CO5300 / FT6146 | 已启用并编译 | 已启用并编译 |
| 显示分辨率 | 390×450 | 390×450 |
| Bluetooth | 关闭 | 开启 |
| `BSP_USING_PM` / `RT_USING_PM` | **关闭** | **关闭** |
| `TOUCH_WAKEUP_SUPPORT` | 关闭 | 关闭 |

因此当前固件是官方基础功能构建基线，不是低功耗测量固件，也没有完成产品 UI 或 Gadgetbridge 协议。

源码依据（均在固定 SDK 提交）：

- `customer/boards/sf32lb52-nano_n16r16/hcpu/board.conf:31` 选择显示与触摸；`customer/boards/Kconfig_lcd:372` 进一步选择 CO5300、FT6146；同文件 557/611 行给出 390/450。
- `customer/peripherals/touch_panel/ft6146/ft6146.c:252` 创建 100ms 软定时器，初始化时启动，`:337` 的 `deinit` 停止并删除；真实熄屏流程是否走到 deinit、是否需要触摸唤醒需实测。
- `customer/peripherals/display/co5300/co5300.c:328` 的 DisplayOff 仅发送关显示命令；`:497` 把百分比写入亮度寄存器。视觉亮度和实际屏幕电源状态另验。
- `customer/boards/sf32lb52-nano_base/bsp_lcd_tp.c:20` 提供显示 reset/VADD 关断路径；TP PowerDown 拉 reset，不据此假设触控电源轨断电。
- `customer/boards/sf32lb52-nano_n16r16/ptab.yaml:64` 的 `psram_data` 默认只有 8MB；板配置 `BSP_QSPI1_MEM_SIZE=16`。实际容量测试与应用分区预算是两件事，暂不改分区。
- `docs/source/en/app_note/low_power.md:1096` 明确写着 `LCPU code is not open for modification on 52 series.`；BLE 构建生成 LCPU 镜像并不消除此文档边界，仍不预设可部署自定义传感器算法。

支持范围：Hello README 声明 any board，BLE 英文 README 声明 all platforms，其命令示范为另一板型；本次补充了 Nano 的实际编译证据。`example/pm/AMOLED` 官方列 Core N16R16，`gui_pm` 列黄山派，LVGL watch 列表未明确 Nano。本轮没有将这些示例的文档支持或其他板测量当作 Nano 成功运行。

## 问题及处理

1. GitHub clone 停在约 29MB。取消后保留目录 `vendor/SiFli-SDK.github-partial/`，从官方 Gitee 镜像完成同一提交及子模块下载；未执行删除。
2. 官方中国镜像预设的 Python 元数据地址报 `tls handshake eof`。关闭整组预设，保留官方 GitHub assets 镜像，Python 使用 uv 默认路径；安装成功。失败日志 `artifacts/logs/install.log`，成功日志 `install-default.log`。
3. Conan 配置包在 assets 镜像未取得，官方脚本回退 `downloads.sifli.com/dl/sifli-sdk` 后成功。
4. 链接器对 bootloader/main（BLE 另含 LCPU）发出 `LOAD segment with RWX permissions` 警告。构建成功但未隐藏警告；本轮未修改官方链接脚本，也未验证运行时内存保护。
5. 没有硬件，烧录、串口、触摸、显示、BLE、休眠和功耗均未验证。后续已新增 GUI + PM 的 Bringup 构建证据，但仍无其运行证据或 GUI + BLE + PM 联合固件。
6. VS Code 两个任务曾在激活阶段访问 `https://pypi.org/simple/rich/` 时遇到 `tls handshake eof`，尚未进入 SCons。原因是官方 `export.ps1` 每次执行 `uv run --with rich --with tomli_w`，会临时解析依赖。现由项目包装器直接使用已安装的 SDK Python 调用官方环境管理器，SDK 源码不变。修复后按 VS Code 任务相同命令，设置 `UV_OFFLINE=1`、`HTTP_PROXY`/`HTTPS_PROXY`/`ALL_PROXY=http://127.0.0.1:9`、空 `NO_PROXY`，Hello 和 BLE 增量构建均退出 0，BIN 哈希与上表一致。证据分别在 `artifacts/hello/20260921-213529-493/` 和 `artifacts/ble/20260921-213556-601/`；这是离线参数加不可用代理的验证，未物理断网。另用不存在的工具状态目录验证了缺失环境会立即报安装提示，没有改动真实安装。测试环境变量仅设置在测试进程中。

## 工作流范围

旧项目 `.github/workflows/ci.yml` 有 F411 固件、host CTest、模拟器 smoke、manifest 签名测试和汇总 Gate。它们依赖 STM32 链接布局、F411 产品目录和旧 LVGL，不复制到此项目。

当前采用本地同一构建入口、版本校验、实际产物检查、配置/日志/哈希留档。GitHub 工作流调用 Hello、BLE、Bringup 和 UI Demo 四个构建入口；云端结果以实际 Actions 记录为准，不能把本地构建称作 CI 已通过。出现独立业务逻辑时再加入相应 host tests。流程与套餐限制见 [开发流程](../CONTRIBUTING.md)。

2026-09-21 首次全新 Windows runner 已实际完成官方安装和三项编译，全部通过。云端配置与基线一致，BIN 哈希存在跨机器差异；详细版本、产物与运行链接见 [工作流首轮验证](WORKFLOW-EVIDENCE.md)。

## 2026-09-25 页面栈增量

隔离工作区 `C:/Users/13984/.codex/worktrees/ui-shell/wristflow` 的 `codex/page-stack-lifecycle` 使用现有主机构建：`cmake --build artifacts/acceptance-build --parallel 6`、`ctest --test-dir artifacts/acceptance-build --output-on-failure`，最终 6/6 通过。`pwsh -NoProfile -ExecutionPolicy Bypass -File artifacts/build-isolated.ps1 -Example ui_demo` 完成官方 SCons UI Demo 编译，记录 `artifacts/ui_demo/20260925-153021-450/result.json`，主 BIN 为 3,072,252 字节、SHA-256 `e841ab797bb80c8c088134f0eac06a9c88c133a16e4e5617503ddb12d32a4c71`。未改构建入口、SDK 锁或公共配置；Hello/BLE/Bringup 沿用基线并由本次 PR 云端工作流复编译。

构建与烧录仍分开。独立助手先校验源文件、镜像、地址和 COM5 CH340 身份，再按此前上板授权写入并 verify；上板证据与用户反馈边界见 [页面栈验证](UI-NAVIGATION.md)。编译和自动启动采样不代替真机交互验收。
