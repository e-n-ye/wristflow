# WristFlow B-R2 原理图起点

从立创·黄山派 V1.2 官方工程改出四份原理图，共 11 页。主板保留封面、模组、供电、调试、屏触、音频、GPIO 和传感器八页。表冠立板、水平触点板、后盖柔板各一页。主板和三个附板之间按对应接口脚号交接，工程中没有 PCB 文档。[立创·黄山派 V1.2（GPL 3.0）](https://oshwhub.com/li-chuang-kai-fa-ban/li-chuang-huang-shan-pai-sf32lb52-kai-fa-ban-v1-2)

改动以 2026-12-02 的决定、[核心外设](../peripherals.md)、[供电与倒灌需求](../power.md)及[四板起点](../boards/README.md)为依据。`changes.csv` 按原图页和位号记录去向。原黄山派主板和 LCD 屏板各自编号，重号以原图页区分。U1 是一个位号、两个符号单元。`pin-nets.csv` 从嘉立创导出的最终 EPRO 回读，空网络表示悬空或未使用。归档和逐页图在仓库外。

## 复现

用 Python 3.14 和嘉立创 EDA 专业版 V4.1.105.0339a6cd 半离线客户端。黄山派原件是 `artifacts/wristflow-b-source-review-20261124/reference/official-v12.epro`，SHA-256 为 `61065a6b55fedf6b9a67f69013560476748bb5ac7dd4841563924a358f760a96`。`build.py` 校验此哈希，保留原技术页的页框、符号和未改电路。四份旧参考 EPRO 只供复制少量器件符号与库元数据，电路和网络由本目录脚本按新决定生成。

| `artifacts/b-r2-eda/restored-final/` 内的库来源 | SHA-256 |
|---|---|
| `WristFlow-B-R2.epro` | `8728b5d32d10018b56a5ce7315355f2e7df2d5a4b5c97300e77c84daeeaee7fb` |
| `WristFlow-B-Crown.epro` | `90817b39694e4fdddaf9502e38e8264d3c22faa755e8aa1007dc4ba564ce2ac5` |
| `WristFlow-B-Crown-Contacts.epro` | `22211f5a8c99bbff7d1b55133a4420fc642a0b4f89aa31587ec88c09fab93742` |
| `WristFlow-B-Rear-FPC.epro` | `b2343b75ca60c2936fbffdd93f61c19d59a9a67daf920166b85cbac0d984a8be` |

在本工作树根目录运行，示例用 Git Bash。`local` 必须是新的工程目录。

```bash
scripts=hardware/handoff/b-r2/schematic
artifacts=D:/MY_Desk/project/wristflow/artifacts
base="$artifacts/wristflow-b-source-review-20261124/reference/official-v12.epro"
refs="$artifacts/b-r2-eda/restored-final"
local="$artifacts/b-r2-handoff-schematic/local-repro"
out="$artifacts/b-r2-handoff-schematic/export-repro"
project='WristFlow-B-R2-原理图起点'
eda=D:/Apps/LCEDA-Pro/lceda-pro.exe
mkdir -p "$local" "$out/pdf" "$out/png" "$out/erc"
python -B "$scripts/build.py" "$base" "$refs" "$local/$project.epro" "$out/changes.csv"
"$eda" open --headless
```

把上一条返回的 `sessionId` 填入 `session`，把导入返回的字符串填入 `uuid`。归档经嘉立创导入器另建 EPRJ2 工程，导出由嘉立创原生 API 完成。需要界面查看时，在嘉立创打开对应 `.eprj2` 文件。图页 UUID 必须与所属原理图 UUID 不同，实测相同会使嘉立创 V2 整体导出漏掉对应图页。

```bash
"$eda" invoke --session "$session" --timeout 90000 --code-file "$scripts/import.js" \
  --args "{\"archive\":\"$local/$project.epro\",\"projectFolder\":\"$local\"}"
"$eda" invoke --session "$session" --timeout 45000 \
  --code 'return await eda.dmt_Project.openProject(__CLI__.args.projectUuid);' \
  --args "{\"projectUuid\":\"$uuid\"}"
"$eda" invoke --session "$session" --timeout 255000 --code-file "$scripts/export.js" \
  --args "{\"out\":\"$out\",\"projectUuid\":\"$uuid\",\"pages\":[\"封面\",\"SF32LB52-MOD-1\",\"POWER\",\"DEBUG\",\"LCM_QSPI AND TP\",\"AUDIO\",\"GPIO\",\"Sensor\",\"表冠立板\",\"水平触点板\",\"后盖柔板\"]}"
python -B "$scripts/readback.py" "$base" "$out/$project.epro" "$out/changes.csv" \
  "$out/回读.json" "$out/pin-nets.csv"
```

`epro.py` 解析 V2 归档内的组件、符号引脚及导线，按物理脚接点回读网络。检查表独立列出任务书给定的模组引脚和关键端点，回读结果不会拿生成输入当作实际连接。物理脚 27 接 `MOD_VSYS`，经 U19 和 R1 取自 `VSYS`。61 脚接 `VBAT`。三只备用 GPIO 没有导线。

## 图上待补齐的电路

| 页 | 图上位置或端点 | `power.md` 需求 |
|---|---|---|
| POWER | `CHG_INT_AW` 单向掉电安全接收至 `CHG_INT`，保留约 256 µs 脉冲 | 4、8 |
| POWER | 磁吸入口 ESD、浪涌、防反送，限流按 J2 单触点 0.5 A 重算，确认只靠座电启动及 VSYS 峰值 | 7、9、10 |
| DEBUG | 救援电源探测高阻、双侧掉电注入、夹具侧 TX/RX 串约 1 kΩ、RTS 开漏 | 8、10 |
| LCM_QSPI AND TP | 屏触关断时序、漏电、反向阻断和输出放电 | 1、2、8 |
| GPIO | A/B/KEY 入口低漏电 ESD、上拉和掉电状态 | 8、10 |
| GPIO | K4 按下接地。转换为高有效 PWRKEY，另设可独立退出船运的 Q1 驱动，约 2 s | 4、5 |
| Sensor | MAX30102 的 1.8 V LDO 外围、VLED 受控 3.3 V 与先后时序 | 1、8 |
| 后盖柔板 | MAX30102 的去耦、上拉及跨域时序，VDD 先于 VLED | 8 |

POWER 的 R42/R43 上拉端保留 `CHG_PULLUP_TBD`，图上单独标注需求 3。DEBUG 的 R14/R15 改取 U17 输出，标注 Hibernate 门限复核（需求 6）。AUDIO 和 Sensor 分别标注功放储能、BTL、PPG 与充电回流（需求 9）。全部八处以“需工程师补齐”开头的标注见回读 JSON。

## 工程取舍与边界

- J201 保留原屏板器件和脚号。原屏板 R1–R6 搬为 R201–R206，避免主板重号。R203 原属已取消的背光路径，保留作悬空 DNP。R204 串在 R49 与 VBAT 选择支路之间，默认 R206 取屏 VBAT，原 R5 即 R205 保持 DNP。R205 与 R206 禁止同时贴。
- 原电池和 VSYS 跳帽随 CN3 取消，两对网络分别统一为 `VBAT`、`VSYS`。J1 沿用原双线座。U3 的 NTC（B1）经原图的 R60（100 kΩ）接 U3 VDD（B3）。R4 的原阻值留在图上供追溯，须按 J2 额定值重新选。
- J2 第 3、9 脚在主板均接地，后盖端分别标 `PPG_GND`、`DOCK_RTN`。J2 第 6、7 脚暂用传感器 I2C，PA28/29 的独立 PPG 通道留作可选。J2 第 4 脚 `PPG_VLED` 表示受控 3.3 V 需求，具体开关和时序由工程师完成。
- U302 借用 ETA5055 的管脚布局表达 1.8 V 占位。确切料号、外围和 LED 轨的使能待选。附板焊端和后盖触点的位号配合四板布局起点。CH1/CH2 极性仍待实物确认。
- 这是原理图交接版本。供电、倒灌、实际装配和首板功能尚待工程师设计及实测。

## 2026-12-02 自检记录

审阅修订后的嘉立创本机工程在 `artifacts/b-r2-handoff-schematic/eda-local/review-final/WristFlow-B-R2-原理图起点.eprj2`。最终 EPRO、11 份单页 PDF、11 张 PNG、`回读.json` 和四份 ERC 原始明细位于 `artifacts/b-r2-handoff-schematic/2026-12-02/`。最终 EPRO SHA-256 为 `8662a8c4cab6b3a1511668068317592356a0b32c95cb44612c4190a56153a0ba`。

- **网络回读**。物理脚 1–68 全部读取，暂定引脚差异 0，供电和接口端点差异 0。J2 的 11、12 机械脚悬空。PA32 上的 `IMU_INT2` 保留可选标签，U13.9 沿用原图的空置状态，由工程师决定是否接通。
- **位号回读**。以源图页加位号为键，171 个原位号全部有去向。恢复 R60 后，最终 146 个位号全部在清单内，删除项残留 0，覆盖四份原理图共 11 页。已核对 R60 为原 100 kΩ，R11、R12 各显示 100 Ω。
- **外围待办**。从最终 EPRO 搜出 8 处标注，与上表及 `power.md` 需求核对。R42/R43 的供电待选独立标注。
- **图片检查**。逐页查看最终 PNG，复核了文字、元件和导线的相对位置及页框。PDF 均用 PDFium 打开并渲染，确认每个文件一页且有内容。

用嘉立创严格模式 `sch_Drc.check(true, false, true)` 对四份原理图各运行一次电气检查。明细中的计数单位是规则返回条目。共 **0 错误、13 告警**。

| 规则 | 数量 | 归类 |
|---|---:|---|
| `SHOWDANDLING` | 7 | `CHG_INT`、`SHIP_WAKE_GATE`、`PPG_VDD_EN`、`PPG_VLED` 四条待补齐支路，以及可选 `IMU_INT2`、`PPG_SCL`、`PPG_SDA` |
| `CHECKFLOATPIN` | 3 | 主板、后盖柔板、表冠立板各一组，共 17 个脚。包含保留 GPIO、DNP R203、NC 和机械脚 |
| `ATTRMATCHCODE` | 3 | 主板器件库属性匹配告警，明细列出所涉阻容等器件，物料定稿时核对 |

分图计数为主板 11、后盖柔板 1、表冠立板 1、水平触点板 0。结果覆盖文件和电气规则检查。首板还需实测。
