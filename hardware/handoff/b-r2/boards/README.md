# B-R2 四板布局起点

2026-12-01 交付给使用嘉立创 EDA 专业版重新画原理图和 PCB 的硬件工程师。补齐后盖端子的本机产出在 `D:/MY_Desk/project/wristflow/artifacts/b-r2-handoff-boards/2026-12-01-rear-terminals/`。其中 `WristFlow-B-R2-起点.epro` 是软件导出的四板工程归档，另有四份 KiCad 起点工程、毫米制 DXF 和坐标表。原 `2026-12-01` 目录保留为补齐端子前的版本。

## 保留范围

固定封装、板框、孔和槽均锁定。建议封装处于保存板原位，可小范围移动，受对应结构接口限制。其余封装均已移除，四板清除了板级走线、过孔、铜皮和有名网络，保留焊盘编号及封装几何。

| 板 | 固定 | 建议位置 |
|---|---|---|
| [主板](WristFlow-B-R2.csv) | 板框、三处压紧定位圆孔、屏尾穿板槽、K1–K4、J201、U9、U16、J2、U1 | 电池座 J1、电机焊盘 MT1/MT2、屏侧高件 U4/U15/U21/D19、测试点 TP11–TP15 |
| [表冠立板](WristFlow-B-Crown.csv) | 新板框、两个 Ø0.60 mm 非金属化定位孔、ENC1、直角焊端 JC1–JC4 | — |
| [水平触点板](WristFlow-B-Crown-Contacts.csv) | 整板固定，JC11–JC14 在顶面，P1–P4 金面在底面 | — |
| [后盖柔板](WristFlow-B-Rear-FPC.csv) | 标为候选的展开轮廓、对正后盖双光窗的 U301、与主板 J2 配合的 10P 尾指 JF1、按 12/01 后盖触点定位的 CH1/CH2 | TD1511-C 喇叭引线焊接位 SP1/SP2，受喇叭位置和引线长度约束 |

主板以屏侧为 F，J201 和 J2 都在 B。U9 为上进音麦克风，封装原位对正独立声道。U16 对正前向光窗。U1 固定，天线沿整机 −Y。J1 出线朝 +Y 表带端，插头上方名义余量 1.18 mm。建议件的 CSV 记录为现有落点，结构资料未给出各件可移动的完整包络。

### 后盖柔板的充电与喇叭端子

11/30 源板 CH1/CH2 的焊盘中心为整机 X −1.75／+1.75 mm、Y −15.00 mm，针距 3.50 mm。12/01 名义后盖和双磁铁版回读的跑道槽均为 6.00 × 3.00 mm，两个 Ø2.00 mm 触点在 Y −15.00 mm 上按 3.25 mm 居中。机械模型将贴背平直段内的导电尾端及其胶孔各向中间移 0.125 mm，尾端仍与原柔板配合。因此 CH1/CH2 锁定在 X −1.625／+1.625 mm，对应 KiCad X 148.375／151.625 mm，KiCad Y 均为 125.000 mm。保留源板的 1.10 × 0.95 mm 单焊盘封装作为放置占位。端子形式与触点装配方式由工程师设计，防呆磁铁位置待线头极性实测后确定。SP1/SP2 保留原坐标和角度并解锁。

[12/01 名义充电几何](../../../../mechanical/b-enclosure/2026-12-01/B-fit-print/README.md#名义设计) · [双磁铁后盖回读](../../../../mechanical/b-enclosure/2026-12-01/B-retainer-fastening/README.md#后盖方案)

### 主板区域和限高

- 天线净空在六个铜层保留规则区，整机 X −15.5 至 2.5 mm、Y −22.2 至 −16.1 mm。主板三个压紧面各保留 F/B 规则区。KiCad 规则限制走线、焊盘、过孔和铜皮。嘉立创将它们拆成 12 个锁定区域，导入规则为禁止布线及覆铜，焊盘、过孔与其他铜图元的禁止项需由工程师在目标工程重新核对。
- 电池投影 X −17 至 15 mm、Y −20.4 至 10.1 mm。主板背面至电芯绝缘层 1.66 mm，扣除 0.70 mm 装配及鼓胀余量，在投影内留给板下件 0.96 mm，包含 J201 插合叠高。背面区域用于标示此限高。
- 屏侧板面到模组罩顶 3.10 mm。罩顶至屏背 FPC 0.30 mm，含 0.05 mm PET，贴膜后净空 0.25 mm。屏侧 U4、U15、U21 的原位包络高 1.45 mm，D19 为 1.35 mm。具体挪位仍须用整件包络复核邻近屏尾和框体。

[主板坐标约定与净空](../../../reviews/2026-11-25-kicad-pcb/README.md#减薄装配与布局) · [名义减薄叠层和限高](../../../../mechanical/b-enclosure/2026-11-25/B-thin-assembly/README.md) · [第三轮闭盖回读](../../../reviews/2026-11-27-routing-preparation/README.md)

### 立板坐标与工程师待审项

主板和水平板的整机坐标为 `X = KiCad X − 150`、`Y = 110 − KiCad Y`。柔板用相同变换记录展开坐标，装机弯曲后的空间位置按装配模型。立板的器件侧位于整机 X = 16.45 mm，板平面采用 `Y = KiCad X − 150`、`Z = 5.11 + 110 − KiCad Y`。该基准沿用旧保存板与减薄装配的对应关系，直角焊端 JC1–JC4 按原装配坐标锁定。

第二轮立板范围为 X 15.91–16.45、Y ±3.77、Z 3.98–10.235 mm。编码器与两个定位孔随轴线上移 2.64 mm 至居中装配位置，对应 KiCad Y 减 2.64 mm。轴线 Z = 7.75 mm，定位孔中心为整机 Y ±1.50 mm、Z = 6.38 mm。JC1–JC4 到板边 0.075 mm，S1/S2 到非金属化孔边 0.2385 mm，已写入文档层。请工程师结合承认图与制板工艺审定这两项净距及直角焊端设计。

[居中首轮位移与原直角焊端](../../../../mechanical/b-enclosure/2026-11-30/B-thin-crown-center/README.md) · [第二轮立板重画交接](../../../../mechanical/b-enclosure/2026-12-01/B-crown-retainer/README.md#立板重画交接)

## 本机复现

从交付 worktree 根目录按 Git Bash 执行。使用 KiCad 10.0.8 自带的 Python 与 CLI，`out` 设为尚不存在的目录。主板及水平触点板在写入前核对指定 SHA-256，四份输入和输出的哈希记录在 `KiCad回读.json`。DXF 使用钻孔原点，X 向右、Y 向上。

```bash
export PYTHONUTF8=1
tools='D:/Apps/KiCad/10.0/bin'
eda='D:/Apps/LCEDA-Pro/lceda-pro.exe'
scripts="$PWD/hardware/handoff/b-r2/boards"
input='D:/MY_Desk/project/wristflow/artifacts/wristflow-b-source-review-20261124'
out='D:/MY_Desk/project/wristflow/artifacts/b-r2-handoff-boards/2026-12-01-复现'
"$tools/python.exe" -B "$scripts/generate.py" \
  --source "$input/2026-11-30/B-thin-crown-main-fit" \
  --geometry "$input/2026-12-01/B-crown-retainer/geometry.json" \
  --rear-geometry "$input/2026-12-01/B-retainer-fastening/geometry.json" \
  --cli "$tools/kicad-cli.exe" --out "$out"
```

嘉立创 V4.1.105 半离线使用开始页「导入 KiCad」，选择生成的 ZIP，保留「导入文档」并关闭自动关联封装及 3D 模型，导入到独立的 `WristFlow-B-R2-起点` 工程。对同名新建操作先确认路径中没有该工程，复核现有交付时直接打开交付工程。导入器保留 PCB 几何和文档层，但将器件、板框和孔的锁定状态清零。以下命令从官方 CLI 修改当前独立工程的锁定字段，保存并读取四板文档，再导出无密码 V2 EPRO。

```bash
"$eda" session list
session='<新建起点工程的会话 ID>'
cfg=$("$tools/python.exe" -B -c '
import json, sys
from pathlib import Path
out = Path(sys.argv[1])
boards = json.loads((out / "KiCad回读.json").read_text(encoding="utf-8"))
print(json.dumps({
    "projectName": "WristFlow-B-R2-起点",
    "expected": {
        name: {ref: item["锁定"] for ref, item in b["KiCad原件位置与重开位置"].items()}
        for name, b in boards.items()
    },
    "archivePath": str(out / "WristFlow-B-R2-起点.epro"),
}))' "$out")
"$eda" invoke --session "$session" --ext-uuid eda \
  --code-file "$scripts/lock-lceda.js" --args "$cfg" --timeout 45000
"$tools/python.exe" -B "$scripts/read-lceda.py" \
  --archive "$out/WristFlow-B-R2-起点.epro" --kicad "$out" \
  --report "$out/嘉立创回读.json"
```

[嘉立创 KiCad 导入说明](https://prodocs.lceda.cn/cn/import-export/import-kicad/index.html) · [嘉立创官方 CLI](https://prodocs.lceda.cn/cn/api/guide/cli.html)

更新既有起点工程时，可先把更新后的柔板单独由 KiCad ZIP 导入一个中转工程，再从嘉立创导出原起点工程及中转工程的 V3 EPRO2。下列命令把新版柔板及对应工程库移入原四板归档，保留项目名及原四个 PCB 文档标识。库 ID 重新分配，以避开两次独立导入生成的同号封装。导入合并件后先在本机独立目录应用上述锁定和回读，验证通过再更新原起点文件并从原路径重开导出。

```bash
"$tools/python.exe" -B "$scripts/merge-lceda-rear.py" \
  --base '<原起点工程.epro2 的绝对路径>' --rear '<柔板中转工程.epro2 的绝对路径>' \
  --out '<尚不存在的合并工程.epro2 的绝对路径>'
```

## 验证记录

**源码检查。** 11/30 保存版主板和水平触点板 SHA-256 与 [第二轮表冠研究](../../../../mechanical/b-enclosure/2026-12-01/B-crown-retainer/README.md#回读与复现) 一致，立板机械回读匹配确认的三轴范围。柔板原焊盘中心与旧 CAD 导电尾端同位，12/01 两份后盖几何报告的槽宽、长、触点直径、针距和 Y 位置一致。

**生成与导入。** KiCad 10.0.8 生成四个独立 PCB 工程和四份 DXF。嘉立创上一版一次从 ZIP 导入四板，本次通过柔板中转工程和 V3 归档更新原 `WristFlow-B-R2-起点.eprj2`，四个 PCB 文档标识保留。原路径重开后导出的 V2 EPRO 的 SHA-256 为 `ff6ad49074d7846cc15f7553d8fd458f15c154ad92e8ba9ff55040e0e65dd2c4`。两个既有对照项目的 SHA-256 在操作前后相同。

**回读。** KiCad 重开四板，立板 ENC1 和两孔按机械要求上移，柔板 CH1/CH2 按新针距内移，其余保留件的源板坐标、面别、角度一致。四份 DXF 与上一版逐字节一致。嘉立创原路径重开确认柔板六个封装的焊盘数量及锁定状态。导出的归档按 mil 转 mm 并按 Y 轴约定还原，40 个封装的锁定状态、面别、角度及焊盘编号逐项通过，其余三板的归档几何回读与前版一致。全部封装最大单轴差 0.00000120 mm，来自嘉立创文件的十进制序列化。

| 板 | 外形宽 × 高（mm） | 圆孔／内部槽 | 固定／建议封装数 | 嘉立创固定件最大单轴差（mm） |
|---|---:|---:|---:|---:|
| 主板 | 36.800 × 42.7615 | 3／1 | 9／12 | 0.00000104 |
| 表冠立板 | 7.54 × 6.255 | 2／0 | 5／0 | 0.00000118 |
| 水平触点板 | 4.68 × 9.50 | 0／0 | 8／0 | 0.00000094 |
| 后盖柔板 | 11.35 × 48.35 | 0／0 | 4／2 | 0.00000108 |

嘉立创板框及内部槽端点最大差 0.00000138 mm，圆孔中心及半径最大差 0.00000122 mm，规则区边界最大差 0.00000138 mm。详细逐件差异见产出目录的 `嘉立创回读.json`。本次验证覆盖保存文件和名义几何，实物尚未验证。
