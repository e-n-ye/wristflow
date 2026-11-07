# 外壳研究：W1穿戴结构草案与历史包络

这是可打开、可改参数的结构评审草案，**禁止直接打印／试戴**。活动项与唯一下一步仍以 [STATUS](../../docs/STATUS.md#current) 为准；本阶段结果见[可佩戴专题](../../docs/WEARABLE-PREPARATION.md#cad-a0-20261107)。

**形态复评**：用户已否定A0外挂后舱作为佩戴方向，改为优先核原版完整外形、允许评估小电池。A／B及脚本保留为尺寸与几何检查历史，不表示形态已获接受；后续取舍见[原壳复评](../../docs/WEARABLE-PREPARATION.md#original-shell-priority-20261107)。

**后续澄清**：现有500mAh电池优先保留，S1薄电池只是比较研究。最新[500mAh评审](../../docs/WEARABLE-PREPARATION.md#k500-review-20261107)与下方K500入口不构成装配／制造／佩戴放行。

**K500评审结果**：用户认为该加深形态太厚，未接受为佩戴主方案。以下工具保留为条件包络研究，不继续把加深后盖当活动方向；原生几何通过与产品形态评审分别判断。

**阶段取舍更新**：用户确认银柱焊接固定，决定不返工，先用现有板间支承、FPC和优先保留的500mAh实现长期穿戴；厚度优化留后续自定义板阶段。新外壳按现硬件容纳、固定和佩戴验证设计，旧A0／K500模型仍只作研究记录，不自动成为选定外形。当前任务及下一步见STATUS。

**后续W1评审覆盖上述推进顺序**：用户获知W1条件厚30.2mm后否决其长期佩戴可行性，停止将这版推进制造。下方W1工具、图和有限检查保留作结构研究；当前仅最底盖板可拆，电池舱／托架／板组固定座仍连体，且CN3插拔维护未闭合。用户提出模块化打板，尚在路线比较，具体选择与唯一下一步见STATUS。

**后续接口偏好**：用户更偏好Redmi Watch 4兼容按键快拆表带，Monica表带为备选，并希望旋转表冠和类似Redmi的光学贴肤背部；下方普通22mm生耳模型只保留为历史方案，未改CAD。参照事实、厚度口径和局部验证建议见[接口调查](../../docs/WEARABLE-PREPARATION.md#reference-interfaces-20261107)，不据参照放行制造。

<a id="w1"></a>
## W1：保留现硬件的FreeCAD结构草案

`w1.json`持尺寸、来源及提案边界，`w1.py`调用FreeCAD原生Part生成结构，`w1_validate.py`重新打开并核限定几何与STEP往返，`w1_render.py`生成七个原生视口并另存彩色展示工程。每次生成使用新目录，旧失败产物保留；修改JSON后须重建，FCStd尺寸表只作可读记录，不是实时联动入口。

```bash
python mechanical/wearable/w1.py \
  --freecadcmd '<FreeCAD安装目录>/bin/FreeCADCmd.exe' \
  --source-zip '<本机原ZIP绝对路径>' \
  --out artifacts/<新的W1输出目录>

python mechanical/wearable/w1_validate.py \
  --freecadcmd '<FreeCAD安装目录>/bin/FreeCADCmd.exe' \
  --out '<W1输出绝对路径>'

python mechanical/wearable/w1_render.py \
  --freecad '<FreeCAD安装目录>/bin/FreeCAD.exe' \
  --out '<W1输出绝对路径>'
```

逐项核`w1-report.json`、`native-validation.json`、`visual-report.json`，再人工检查视图。生成`WristFlow_W1_REVIEW.FCStd`与`WristFlow_W1_REVIEW_PRESENTATION.FCStd`，后者默认合盖、带示意表带，结构／硬件／紧固件／参照分别分组；展示工程的关键实体体积须与构建报告一致。校验和渲染分别读原工程，渲染只另存展示工程，可独立运行。

W1保留原前壳、按键、横杆及表带界面参照，将原底盖中央开窗，周边固定结构与新后壳／电池托架连成一体；电池长轴沿板长，有侧边及端部限位，后盖有定位唇与四个螺钉提案。银柱／4.84mm板间距保持，外伸金色柱沿用先前允许省去的设计边界。电池本体按21×34×10mm，完整包络另留22×35×10.6mm；这项预留不是厂家完整供货尺寸。

草案采用全局4.78mm避让、托架及封装预留，玻璃候选前沿至后盖30.2mm。用户23–24mm实摆估计保留，不由草案替代或认定误差。玻璃XY／叠层形状和表带仅作外观示意；板屏安装Z、源孔轴与V1.1适配、螺纹／承力、插头及FPC、声振、RF和穿戴仍须补证。长轴电池与旧暂定天线带重叠须披露，不能调小保留带使检查变绿。W1 STEP仅用于结构评审，不是制造放行，不输出可直接打印的STL。详细结果见[W1专题](../../docs/WEARABLE-PREPARATION.md#w1-review-20261107)。

**原W1制造检查失败**：run05中两处原安装螺钉包络与源安装座局部相交，STEP读回未还原主体；run06扣头部未消除该交集的证据，不能称制造问题已修复。`w1_validate.py`保留这些失败条件，不能因FCStd可显示就放宽。制造STEP暂不交付，阶段继续保留分支。

### W1-L低位22mm通用耳座

`w1_lugs.py`读已保存W1草案、在主体周框上生成低位耳座，原高位滑槽只作参照，替换表带路径并加入腕部截面示意。后盖唇局部避让耳根，生耳直径／孔径／深度为可审提案，须按所选通用成品核实。普通22mm快拆生耳方向不等于Garmin QuickFit22、Apple滑轨或Redmi专用接口。

```bash
python mechanical/wearable/w1_lugs.py \
  --freecadcmd '<FreeCAD安装目录>/bin/FreeCADCmd.exe' \
  --source '<已有W1结构草案输出绝对路径>' \
  --out artifacts/<新的低位耳座输出目录>

python mechanical/wearable/w1_render.py \
  --freecad '<FreeCAD安装目录>/bin/FreeCAD.exe' \
  --out '<低位耳座输出绝对路径>'
```

低位版报告核主体／后盖／电池包络、耳根与周框连接，以及一组表带与示意腕截面交集；它不重复STEP制造检查，也不关闭原安装座缺陷。输出新增`w1-wrist-profile.png`，该62×46mm示意截面不是用户腕围、不用于定制表带。该历史版本按通用可调生耳成品研究，不以提供腕围为前置；它尚缺平价SKU、生耳尺寸、耳座配合及后盖维修路径，不能作为最新Redmi卡扣方向的实现证据。

## A0源码与本机产物（历史）

- `parameters.json`：毫米参数，每项保留数值、来源类别和说明；实际测量、厂家本体公差、V1.2参考和设计假设分开。
- `build_freecad.py`：调用FreeCAD原生Part／Mesh／Spreadsheet建立依赖图；保存后无需安装自定义Python代理即可打开。`run.py`是普通Python启动器。
- `validate.py`／`check_freecad.py`：原生重新打开、重算13对限定碰撞、改变电池厚度／壳宽再恢复、STEP往返及天线带移入电池的碰撞负控；只在内存改动，不保存输入模型。
- `render.py`／`review_freecad.py`：独立FreeCAD进程通过原生GUI API导出视口图，不控制用户已打开的窗口。渲染会保存模型的颜色、透明度与默认开盖视图，完成后再核产物哈希。

社区模型来自用户下载的“黄山派适配模型（watch表带版本）【个人制作】.zip”，SHA256锁在参数源中。取得合法本机副本后显式传入；不下载、替换或公开再分发源网格。含该几何的FCStd、STEP、视口图及临时宏留在忽略的`artifacts/`，不提交到公开仓库。每次生成必须用新输出目录，既有／失败产物保留。

## 复现

已验证FreeCAD 1.1.4（原生Python 3.11）；普通Python启动器仅用标准库。以下路径为占位，填入本机实际值，输出目录必须位于可写的本地位置。不会烧录、操作设备或安装软件。

```bash
python mechanical/wearable/run.py \
  --freecadcmd '<FreeCAD安装目录>/bin/FreeCADCmd.exe' \
  --source-zip '<本机原ZIP绝对路径>' \
  --out artifacts/<新的CAD输出目录>

python mechanical/wearable/validate.py \
  --freecadcmd '<FreeCAD安装目录>/bin/FreeCADCmd.exe' \
  --out '<输出绝对路径>'

python mechanical/wearable/render.py \
  --freecad '<FreeCAD安装目录>/bin/FreeCAD.exe' \
  --out '<输出绝对路径>'
```

依次核`build-result.json`、`native-validation.json`及A／B的`visual-review_*.json`都是`status=ok`，再人工看全部视口图。**FreeCADCmd可能在Python异常时仍返回0**，不能只认进程退出码。`run.py`及`validate.py`核结构化报告，渲染工具核独立结果和图片存在。原生检查A／B都存在才适用，不对单方案目录运行。

生成物：`WristFlow_A0_{A|B}_NOT_FOR_PRINTING.FCStd`、对应STEP、三个原生视口PNG、参数／配准／有限碰撞报告。打开FCStd后在树中编辑`P`表的B列（别名可在表达式中查看）；已验证电池厚度与壳宽联动。板形／孔位／CN3由配置生成时固化，改变RigidFitTX／TY必须改JSON后重建，表格改值不移动这些参照。MotorXOffset及ScrewR只作比较记录，尚非完整联动入口。修改模型后须在新的输出目录重建、渲染和核验；旧JSON不会自动更新，不要把旧报告当修改后模型证据。原生核验会重算保存模型的13对碰撞，并核STEP与当前后舱／后盖体积一致；它不重新生成STEP，修改后的导出须同步。

## 结构、检查与剩余条件

原前框、按钮、横杆只作网格参照，原底盖保留并转换为实体；新后舱接在其外侧，保留隔板／固定结构，低框作侧向定位，可拆后盖用两个暂定孔柱。电池本体34×21×10、喇叭本体30.2×20.2×7.1、电机名义Ø10×2.7分别建实体。A电机放喇叭侧边，B使用独立桥架错层，不让电机压在喇叭或电池上。**未完成电池竖向防脱、线束通道和紧固件选型**，侧框不等于可靠电池固定。

V1.2板形／孔位只作参考，未替代用户V1.1实测。核心板TOP面朝后，在当前视图需X翻面；USB位于原模型正X侧、按键负X侧。孔位仅刚体配准，RMS约0.240mm，禁止缩放板卡消掉误差。原盖柱顶作为主板背面Z是假设；模型玻璃前沿可能高于前框，尚无唯一承力／接触基准。外伸金色柱依用户确认不纳入装配，板间支柱／FPC保留；程序没有实际拆改设备。

有限检查包括：最终实体有效且连通、后舱／后盖与三个本体不穿透、本体互不穿透、本体不进暂定天线带。13对交集体积阈值0.001mm³是数值检查容差，**不是打印／安全净距**。CN3另有丝印主体投影＋全局4.78mm高度的局部诊断，不能当完整跳帽包络。天线带是设计预留，未证RF净距。

完整封装电池及保护端、接续胶带、线弯／接头解锁、BAT／SPK／UART路径、FPC弯曲和屏幕压边、USB插头、表带锁止与转动、所有螺丝头／啮合／尖端均未建立完整实体。原底盖隔板不能视作无障碍电池出线，必须闭合通路后才谈装配；B桥架下方的喇叭装入／取出路径也未验证，需核装配顺序或可拆桥架。喇叭本体当前是保守长方体，声孔／朝向／侧向声道仅提案，声学和磁体干扰待验。壁厚／定位框／间隙／材料、贴肤棱边、刚度／温升未验。无STL制造导出，不作整机可装、打印或腕戴放行。

<a id="k500"></a>
## K500：现电池优先的同截面后部研究

`proposal-500.json`持现500mAh本体上限、设计预算及未选定的小喇叭比较占位；`proposal-s1.json`保留旧薄电池研究。`proposal_s1.py`以`--spec`选择参数，建立原底盖一个截面的后部延伸包络，**不保留或替代完成原固定柱**。它不是前文A0可联动装配工程：更改参数必须在新目录重建，FCStd内没有参数联动表。

```bash
python mechanical/wearable/proposal_s1.py \
  --spec mechanical/wearable/proposal-500.json \
  --freecadcmd '<FreeCAD安装目录>/bin/FreeCADCmd.exe' \
  --source-zip '<本机原ZIP绝对路径>' \
  --out artifacts/<新的K500输出目录>

python mechanical/wearable/render_s1.py \
  --freecad '<FreeCAD安装目录>/bin/FreeCAD.exe' \
  --out '<K500输出绝对路径>'
```

核`proposal-report.json`及`visual-report.json`，再人工看侧视、轴测和背部占位。报告只验五个理想实体、九项包络关系和原生重开；玻璃前沿Z与厚度公式一致，但安装基准仍是假设，XY／玻璃厚度只作示意。旧S1首轮未完成渲染不能当成功；新渲染关闭相机动画并记录视向。输出仍沿用`s1-*.png`名称以兼容工具，实际研究标识看报告`study_id`，不可混淆两个参数集。没有真实板屏碰撞、支承／紧固／走线／声音／重量或佩戴验收，不输出制造用STL；STEP仅是包络比较，未作本轮制造验收。
