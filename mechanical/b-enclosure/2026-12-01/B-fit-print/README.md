# B-R2 减薄居中装配 · 名义试装模型

第一阶段基于 `main@7b58a98` 和[第二轮居中表冠](../B-crown-retainer/README.md)。12/01 用户看模后按实物轮廓改为跑道形定位槽。独立试片取消，后续用后盖打印件直接试配实物线。第二阶段由用户确认看模并另行通知开始。[用户决定](../../../../docs/BASELINE.md#b-fit-trial-20261130)

## 从哪里看

| 文件与位置 | 检查内容 |
|---|---|
| 装配 `WristFlow-B-R2-fit-nominal.FCStd`，从表背看 `Frame`，可切换「看模辅助」内 `CrownGuideLipTrim`、`CrownEntryPath` | 隐藏后盖、电池、托板、主板和不需要的表冠零件。绿色显示修齐的薄内唇，橙色显示装入扫掠。查看 X 正侧、Y 接近 0 的背面开口，低位空间用作预留。 |
| 同一装配 `Lid` 内 `Back`、`Contact0/1`、`ChargeTab0/1`、`ChargeIron` | 表背下部 Y = −15.0 mm 为充电中心。看外侧跑道形定位槽及槽底双触点。转到后盖内侧，隐藏铁片可看 U 形安装位和留给柔板、胶及导电尾端的中央开口。 |
| 同一装配 `References` | 电芯顶部已移除 `OptionalNTC`，保留电池膨胀／装配高度禁入区。 |
| `service/WristFlow-B-R2-thin-service.FCStd`，展开后盖打开检查组 | 分别打开 1.5、3、4.5、6 mm 折返；6 mm 姿态含对应后盖随动件。按需隐藏闭盖件。 |

## 名义设计

- 表冠轴线 Y = 0、Z = 7.75 mm。刚性直角组件（立板、水平板、焊端、编码器）在电池仓空置的情况下从背面进入，预偏 X −4.20 mm 后沿 +X 就位。压片随后单独从背面进入、轴向就位，再沿 +X 装两颗螺钉。导套、轴和冠帽从外侧装。立板底边 Z = 3.98 mm，沿第二轮两侧导向面就位。电池沿用 503030 成品包络 32 × 30.5 × 5.3 mm。
- 两个 Ø2.00 mm 平面触点位于 6.00 × 3.00 mm 跑道形凹槽底，中心距 3.25 mm，槽深 0.25 mm；触点通孔 Ø2.16 mm。槽尺寸基于红米 Watch 4 表背贴尺正拍读得的约 5.9 × 2.8 mm，照片误差约 ±0.2 mm。两条直边各长 3.00 mm，两端半圆 R1.50 mm。深度仍为名义试位。原充电尾端与贴背胶通孔各内移 0.125 mm，尾端仍接原后盖柔板。铁片按 U 形 14 × 5 × 0.20 mm 占位，后盖内侧槽底 Z = 0.65 mm，铁片占 Z = 0.69–0.89 mm，底部留 0.04 mm。磁铁位置和凸台高度须用实物确认。[小米线材说明](https://www.mi.com/global/support/faq/details/KA-228703/)
- PCB 电气源、主板 J1 三针和测温电路、固件均沿用原版本。板上电气、线材极性和实际充电不在本轮模型验证范围。

## 保存后重开回读

| 项目 | 保存后重开的结果 |
|---|---|
| 闭盖与叠层 | 8,501 个应分离零件对零干涉，13 个原有搭接对体积逐项相同。平背至表圈 15.505 mm，含光学凸台总厚 16.845 mm。 |
| 表冠通道 | 相对本 PR 上一版，恢复低位空腔 16.43828 mm³，范围为 X 15.90–16.80、Y −5.00–5.00、Z 0.90–4.36 mm 的局部轮廓，位于立板下方及外侧旧缺口。中框仅修齐内唇 0.004836 mm³。两侧导向面各 2.268 mm²，直角组件、压片及螺钉装入扫掠零干涉。导套连续径向料宽 5.299 mm，轴向承座 0.74 mm，与第二轮相同。 |
| 按压和旋转 | 0–0.25 mm 连续按压扫掠零干涉。压到底时冠帽至中框 0.12 mm、至导套 0.08 mm。整周旋转与按压全程组合检查零干涉，最小净距 0.02 mm，出现在轴／导套和转子／编码器壳。 |
| 受力接触 | 立板与压片支撑覆盖轴线下方 3.10 mm、上方 2.05 mm，接触面积 36.96951 mm²。两个螺钉承力环均完整。立板 MP 到板边 0.57 mm，S1／S2 到定位孔 0.23852 mm。 |
| 退主板 | 主板及四个弹片沿退板方向扫掠 16 mm，与表冠组件零干涉。 |
| 后盖开盖 | 0、1.5、3、4.5、6 mm 新增干涉均为零。U 形折返自由长 30.100265 mm。闭盖重建与保存柔板异或体积为 0 mm³，闭盖距托板最近 0.0304 mm，打开时距主板最近 0.460 mm。 |
| 后盖充电几何 | 槽截面回读为两条 3.00 mm 直边、两个 R1.50 mm 半圆，截面积 16.06858 mm²。尾端与原柔板名义接触面积各 0.66476 mm²。铁片与柔板、胶和导电尾部最小净距 0.38275 mm，距天线包络 9.12 mm，距同版 KiCad 主板 U14（MMC5603NJ）包络 23.23091 mm。按 17 × 11 mm 估算的线头投影距光学凸台 1.50 mm。 |
| 同版主板器件净距 | KiCad 10.0.8 同版保存板复验零碰撞；全部 9 项横向净距与基线逐项相同，最小为 U3／中框 0.31999 mm。主板和水平触点板副本前后哈希一致。 |
| 交换文件 | STEP 重读 170 个实体，厚度 16.845 mm，总体积相对误差 0.845 ppm。 |

反向样例中，将后盖切刀替换为同长宽椭圆后，槽截面积为 14.13716 mm²，检查拒绝该轮廓。原中框内唇挡住现立板装入 0.002964 mm³。使用原贴背胶时新尾端各撞胶 0.0065572 mm³。开盖扫掠也检出了放在 6 mm 折返路径内的反向障碍块。

## 本机复现

使用 FreeCAD 1.1.4、KiCad 10.0.8 和项目已有 Python 依赖。在仓库根目录运行。`WRISTFLOW_B_WORKSPACE` 设为主工作树的 `D:/MY_Desk/project/wristflow/artifacts/wristflow-b-source-review-20261124`。`FREECAD`、`FREECAD_PYTHON`、`KICAD_CLI` 指向本机对应程序。输入为该工作目录下 `2026-12-01/B-crown-retainer/WristFlow-B-R2-crown-retainer.FCStd`，SHA-256 `035671f3ee99c7554d2679b5fa018494fbba5b91d25d98db41a2252b79df817e`。复现时选一个尚不存在的输出目录。

```bash
out="$WRISTFLOW_B_WORKSPACE/2026-12-01/B-fit-print-watch4"
python -B mechanical/b-enclosure/run.py --freecad "$FREECAD" \
  --script 2026-12-01/B-fit-print/build_nominal.py --out "$out"
"$FREECAD_PYTHON" -B mechanical/b-enclosure/2026-12-01/B-crown-retainer/check_main_fit.py \
  "$WRISTFLOW_B_WORKSPACE/2026-11-30/B-thin-crown-main-fit" "$out" --cli "$KICAD_CLI"
```

输出目录内 `geometry.json` 汇总装配、STEP、开盖及 KiCad 读数。`revision-delta.json` 保存与本 PR 上一版已存装配的空腔差分和同尺寸错误槽形的读数。失败试跑另存同级 `B-fit-print-trial*`，可查 `error.txt` 和 `freecad.log`。模型和 KiCad 核验副本留本机工作目录。保存回读覆盖名义刚体几何。磁吸、针压缩量、真实屏／电池装拆、柔板受力、射频与地磁干扰都要在实物上验证。铁片及磁吸线的风险应结合 U14 地磁读数和天线性能判断，CAD 距离仅供定试验位置。

### 本轮文件与 SHA-256

路径均相对主工作树 `artifacts/wristflow-b-source-review-20261124/2026-12-01/B-fit-print-watch4/`。STEP 沿用复用导出器的文件名，内容对应本轮名义装配。

| 文件 | SHA-256 |
|---|---|
| `WristFlow-B-R2-fit-nominal.FCStd` | `aff7bd7e5daa773579db1e8f710ac3e75e1b3b3e93cb12952fe1a0ad68f40f93` |
| `service/WristFlow-B-R2-thin-service.FCStd` | `fa2466038299b916d0bcd456e871732b670e2326011a355e9726ec15e0640c92` |
| `WristFlow-B-R2-crown-retainer.step` | `ae542a307be5c8662b9478ff3c550d49d3c812bbdbb258c64b819e132850f178` |
