# B-R2 减薄居中装配 · 名义试装模型

第一阶段基于 `main@7b58a98` 和[第二轮居中表冠](../B-crown-retainer/README.md)。本轮交付装配及独立三档试片供 FreeCAD 评审。第二阶段由用户确认看模并另行通知开始。[用户决定](../../../../docs/BASELINE.md#b-fit-trial-20261130)

## 从哪里看

| 文件与位置 | 检查内容 |
|---|---|
| 装配 `WristFlow-B-R2-fit-nominal.FCStd`，从表背看 `Frame`，可切换「看模辅助」内 `CrownChannelFill`、`CrownEntryPath` | 隐藏后盖、电池、托板、主板和不需要的表冠零件。绿色显示补回材料，橙色显示装入扫掠。查看 X 正侧、Y 接近 0 的背面开口。对照旧版可见低位长立板和旧排线缺口的多余空腔已补回。 |
| 同一装配 `Lid` 内 `Back`、`Contact0/1`、`ChargeTab0/1`、`ChargeIron` | 表背下部 Y = −15.0 mm 为充电中心。看外侧定位椭圆及槽底双触点。转到后盖内侧，隐藏铁片可看 U 形安装位和留给柔板、胶及导电尾端的中央开口。 |
| 同一装配 `References` | 电芯顶部已移除 `OptionalNTC`，保留电池膨胀／装配高度禁入区。 |
| `coupon/WristFlow-B-R2-charge-coupon.FCStd`，底视图和顶视图 | 一孔端为 3.1 mm，中间为 3.3 mm，两孔端为 3.5 mm。两面分别显示定位槽／孔及可访问的铁片位。实际试吸时每次只放一片铁片。 |
| `service/WristFlow-B-R2-thin-service.FCStd`，展开后盖打开检查组 | 分别打开 1.5、3、4.5、6 mm 折返；6 mm 姿态含对应后盖随动件。按需隐藏闭盖件。 |

## 名义设计

- 表冠轴线 Y = 0、Z = 7.75 mm。刚性直角组件（立板、水平板、焊端、编码器）在电池仓空置的情况下从背面进入，预偏 X −4.20 mm 后沿 +X 就位。压片随后单独从背面进入、轴向就位，再沿 +X 装两颗螺钉。导套、轴和冠帽从外侧装。立板底边 Z = 3.98 mm，新底部承台最高 Z = 3.86 mm。电池沿用 503030 成品包络 32 × 30.5 × 5.3 mm。
- 两个 Ø2.00 mm 平面触点位于 6.00 × 3.90 mm 椭圆凹槽底，中心距 3.30 mm，槽深 0.25 mm；触点通孔 Ø2.16 mm。槽宽高按照片估计 5.4 × 3.3 mm 各加 0.6 mm，深度是本轮试位。原充电尾端与贴背胶通孔各内移 0.10 mm，尾端仍接原后盖柔板。铁片按 U 形 14 × 5 × 0.20 mm 占位，后盖内侧槽底 Z = 0.65 mm，铁片占 Z = 0.69–0.89 mm，底部留 0.04 mm。磁铁位置和凸台高度须用实物确认。[小米线材说明](https://www.mi.com/global/support/faq/details/KA-228703/)
- 独立试片外接 36 × 38 × 2.40 mm。三档针距／椭圆长宽依次为 3.1／5.8 × 3.7、3.3／6.0 × 3.9、3.5／6.2 × 4.1 mm。三档都用 0.25 mm 槽深、Ø2.16 mm 孔、同一 U 形铁片位及与后盖相同的 0.90 mm 局部叠层。开口尺寸都属于名义设计。
- PCB 电气源、主板 J1 三针和测温电路、固件均沿用原版本。板上电气、线材极性和实际充电不在本轮模型验证范围。

## 保存后重开回读

| 项目 | 保存后重开的结果 |
|---|---|
| 闭盖与叠层 | 8,501 个应分离零件对零干涉，13 个原有搭接对体积逐项相同。平背至表圈 15.505 mm，含光学凸台总厚 16.845 mm。 |
| 表冠通道 | 补回 16.43828 mm³，修齐内缘 0.004836 mm³。直角组件、压片及螺钉装入扫掠零干涉。中框外接尺寸一致，导套孔口连续径向料宽 5.299 mm，轴向承座 0.74 mm。 |
| 按压和旋转 | 0–0.25 mm 连续按压扫掠零干涉。压到底时冠帽至中框 0.12 mm、至导套 0.08 mm。整周旋转与按压全程组合检查零干涉，最小净距 0.02 mm，出现在轴／导套和转子／编码器壳。 |
| 受力接触 | 立板与压片支撑覆盖轴线下方 3.10 mm、上方 2.05 mm，接触面积 36.96951 mm²。两个螺钉承力环均完整。立板 MP 到板边 0.57 mm，S1／S2 到定位孔 0.23852 mm。 |
| 退主板 | 主板及四个弹片沿退板方向扫掠 16 mm，与表冠组件零干涉。 |
| 后盖开盖 | 0、1.5、3、4.5、6 mm 新增干涉均为零。U 形折返自由长 30.100265 mm。闭盖重建与保存柔板异或体积为 0 mm³，闭盖距托板最近 0.0304 mm，打开时距主板最近 0.460 mm。 |
| 后盖充电几何 | 尾端与原柔板名义接触面积各 0.66476 mm²。铁片与柔板、胶和导电尾部最小净距 0.38275 mm，距天线包络 9.12 mm，距同版 KiCad 主板 U14（MMC5603NJ）包络 23.23091 mm。按 17 × 11 mm 估算的线头投影距光学凸台 1.50 mm。 |
| 同版主板器件净距 | KiCad 10.0.8 同版保存板复验零碰撞；全部 9 项横向净距与基线逐项相同，最小为 U3／中框 0.31999 mm。主板和水平触点板副本前后哈希一致。 |
| 试片与交换文件 | 试片重开为单一有效实体，三个定位区、双孔位及铁片位均回读通过。STEP 重读 170 个实体，厚度 16.845 mm，总体积相对误差 0.788 ppm。 |

反向样例中，原中框内唇挡住现立板装入 0.002964 mm³。把现立板下移回旧底高，新通道与该立板重叠 8.64811 mm³，输入中框重叠 0.36288 mm³。使用原贴背胶时新尾端各撞胶 0.0039724 mm³。开盖扫掠也检出了放在 6 mm 折返路径内的反向障碍块。

## 本机复现

使用 FreeCAD 1.1.4、KiCad 10.0.8 和项目已有 Python 依赖。在仓库根目录运行。`WRISTFLOW_B_WORKSPACE` 设为主工作树的 `D:/MY_Desk/project/wristflow/artifacts/wristflow-b-source-review-20261124`。`FREECAD`、`FREECAD_PYTHON`、`KICAD_CLI` 指向本机对应程序。输入为该工作目录下 `2026-12-01/B-crown-retainer/WristFlow-B-R2-crown-retainer.FCStd`，SHA-256 `035671f3ee99c7554d2679b5fa018494fbba5b91d25d98db41a2252b79df817e`。复现时选一个尚不存在的输出目录。

```bash
out="$WRISTFLOW_B_WORKSPACE/2026-12-01/B-fit-print"
python -B mechanical/b-enclosure/run.py --freecad "$FREECAD" \
  --script 2026-12-01/B-fit-print/build_nominal.py --out "$out"
"$FREECAD_PYTHON" -B mechanical/b-enclosure/2026-12-01/B-crown-retainer/check_main_fit.py \
  "$WRISTFLOW_B_WORKSPACE/2026-11-30/B-thin-crown-main-fit" "$out" --cli "$KICAD_CLI"
```

输出目录内 `geometry.json` 汇总装配、试片、STEP、开盖及 KiCad 读数。失败试跑另存同级 `B-fit-print-trial*`，可查 `error.txt` 和 `freecad.log`。模型和 KiCad 核验副本留本机工作目录。保存回读覆盖名义刚体几何。磁吸、针压缩量、真实屏／电池装拆、柔板受力、射频与地磁干扰都要在实物上验证。铁片及磁吸线的风险应结合 U14 地磁读数和天线性能判断，CAD 距离仅供定试验位置。

### 本轮文件与 SHA-256

路径均相对主工作树 `artifacts/wristflow-b-source-review-20261124/2026-12-01/B-fit-print/`。STEP 沿用复用导出器的文件名，内容对应本轮名义装配。

| 文件 | SHA-256 |
|---|---|
| `WristFlow-B-R2-fit-nominal.FCStd` | `0bab58d8eb4c4746663264652472f94d08454bccb8f295723451849b27b89872` |
| `coupon/WristFlow-B-R2-charge-coupon.FCStd` | `ed861ef57c90af8e8c757a2d4265aa32d27ca5666c604dec795c4d0509968197` |
| `service/WristFlow-B-R2-thin-service.FCStd` | `34448c356a3b4234994cdeb903e5da97a001df71cbd7f60ac42c208cb236f9f6` |
| `WristFlow-B-R2-crown-retainer.step` | `376ee300961640eb493bdfcab3d33bebcd5809611b13078d81706e228eae163c` |
