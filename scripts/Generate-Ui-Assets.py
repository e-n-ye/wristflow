"""Rebuild font subsets and diffusion bitmaps; no XML conversion."""
from pathlib import Path
import argparse
import runpy
import sys

ROOT = Path(__file__).resolve().parents[1]
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("--fonts-only", action="store_true", help="Preserve existing watchface bitmaps")
parser.add_argument("--static-fonts-only", action="store_true", help="Update only fixed UI and icon subsets; preserve message font and bitmaps")
parser.add_argument("--message-font-only", action="store_true", help="Update only the common notification font subset")
parser.add_argument("--ota-fonts-only", action="store_true", help="Update only the OTA receiver font subsets")
prism_options = parser.add_mutually_exclusive_group()
prism_options.add_argument("--prism-samples", type=Path, metavar="NEW_DIR",
                           help="Write only prism review PNGs to a new directory")
prism_options.add_argument("--prism-fit-samples", type=Path, metavar="NEW_DIR",
                           help="Write only fitted prism review PNGs to a new directory")
prism_options.add_argument("--prism-project-samples", type=Path, metavar="NEW_DIR",
                           help="Write all 13 project-glyph prism review PNGs")
parser.add_argument("--lvgl-root", type=Path, default=ROOT / "vendor/SiFli-SDK/external/lvgl_v9",
                    help="Locked SDK LVGL directory (for isolated worktrees)")
args = parser.parse_args()
for option, output in (("--prism-samples", args.prism_samples),
                       ("--prism-fit-samples", args.prism_fit_samples),
                       ("--prism-project-samples", args.prism_project_samples)):
    if output is None:
        continue
    if args.fonts_only or args.static_fonts_only or args.message_font_only or args.ota_fonts_only:
        parser.error("prism sample options must be used without font generation options")
    generator = ROOT / "scripts/Generate-Diffusion.py"
    sys.argv = [str(generator), option, str(output)]
    runpy.run_path(str(generator), run_name="__main__")
    sys.exit(0)


from fontTools import subset
from fontTools.ttLib import TTFont
from font_charset import common_hanzi, message_codepoints

if (args.message_font_only and args.ota_fonts_only or
        (args.message_font_only or args.ota_fonts_only) and (args.fonts_only or args.static_fonts_only)):
    parser.error("--message-font-only and --ota-fonts-only must each be used on their own")
LVGL = args.lvgl_root
OUTPUT = ROOT / "ui/xml"
TEXT = (
    "月日周二步心率次分最近测量今日活动距离目标千米系统状态电池蓝牙已连接未充电"
    "运行时间控制中心勿扰手筒常亮设置小时钟关闭开启分钟数完成度选择组件新增页面"
    "秒表应用简洁扩散返回暂停继续开始重置已选显示盘即将推出支台已断未连接仅本地清空全部查看详情接收蓝牙预览亮屏振动不影响手机闹钟倒计·"
    "血氧压力活力指标计步站立天气睡眠闹钟供未接入传感器功能等待手机同步暂无数据，布局列表三多组件编辑保存中失败稍后重试是否删除当前小完成退出将不再确认新增选择页面？云"
    "管理与声音振动模式消息通知按键关于屏幕自定义熄屏抬腕暂开放允许更换进入过长会减少续航确定使用本仅生效到恢复尚硬件提醒可短打开或首次唤助手以下操作机出厂固版本设备黄山派校实际容量核实识别变持暗。/°"
    "计时结束重复每一三四五六末工作至已达上限个只（）：、呼吸训练结果前后"
    "卡路里千卡中高强度活动数据说明目标"
    "静音全天定时次日起止相同长续航待实现切在段优化"
    "默认息屏样式智能指南针请把手表按图示方向移动进行校准保持水平等待数据东南西北级"
)


def subset_font(source, target, family, codepoints):
    font = TTFont(source)
    font.flavor = None
    options = subset.Options()
    options.name_IDs = [0, 1, 2, 3, 4, 5, 6, 13, 14]
    worker = subset.Subsetter(options=options)
    worker.populate(unicodes=codepoints)
    worker.subset(font)
    names = {1: family, 2: "Regular", 3: family + " Regular subset",
             4: family + " Regular", 6: family.replace(" ", "") + "-Regular"}
    for record in font["name"].names:
        if record.nameID in names:
            record.string = names[record.nameID].encode(record.getEncoding())
    font.save(target)
    print(f"{target.relative_to(ROOT)}: {target.stat().st_size} bytes")


if args.ota_fonts_only:
    from xml.etree import ElementTree

    output = ROOT / "ui/ota_receiver"
    globals_xml = ElementTree.parse(output / "globals.xml")
    title, hint = (globals_xml.find(f"./fonts/bin[@name='{name}']") for name in ("ota_title", "ota_hint"))
    chars = set(range(32, 127)) | {ord(c) for c in title.attrib["symbols"] + hint.attrib["symbols"]}
    source = LVGL / "tests/src/test_files/fonts/noto/NotoSansSC-Regular.ttf"
    missing = chars - set(TTFont(source).getBestCmap())
    if missing:
        raise ValueError(f"Source font lacks OTA glyphs {sorted(missing)}")
    subset_font(source, output / "fonts/WristFlowOTA.ttf", "WristFlow OTA", chars)
    subset_font(LVGL / "scripts/built_in_font/FontAwesome5-Solid+Brands+Regular.woff",
                output / "fonts/WristFlowOTABluetooth.ttf", "WristFlow OTA Bluetooth", [0xf294])
    sys.exit(0)

if not args.message_font_only:
    subset_font(LVGL / "tests/src/test_files/fonts/noto/NotoSansSC-Regular.ttf",
                OUTPUT / "fonts/WristFlowSans-Regular.ttf", "WristFlow Sans",
                set(range(32, 127)) | {ord(c) for c in TEXT})
# Incoming messages use the user-selected common Hanzi profile independently
# of the fixed UI strings. Fail rather than silently omit a required Hanzi.
if not args.static_fonts_only:
    source = LVGL / "tests/src/test_files/fonts/noto/NotoSansSC-Regular.ttf"
    missing = common_hanzi() - set(TTFont(source).getBestCmap())
    if missing:
        raise ValueError(f"Source font lacks {len(missing)} required common Hanzi")
    subset_font(LVGL / "tests/src/test_files/fonts/noto/NotoSansSC-Regular.ttf",
                OUTPUT / "fonts/WristFlowMessages-Regular.ttf", "WristFlow Messages",
                message_codepoints())
if not args.message_font_only:
    subset_font(LVGL / "scripts/built_in_font/FontAwesome5-Solid+Brands+Regular.woff",
            OUTPUT / "fonts/WristFlowIcons.ttf", "WristFlow Icons",
            [0xf004, 0xf012, 0xf013, 0xf017, 0xf024, 0xf053, 0xf054, 0xf0eb, 0xf185, 0xf186,
             0xf240, 0xf293, 0xf54b, 0xf04b, 0xf04c, 0xf2f1, 0xf00c, 0xf390, 0xf2f2,
             0xf043, 0xf062, 0xf118, 0xf70c, 0xf183, 0xf0c2, 0xf236, 0xf0f3, 0xf201, 0xf1d8, 0xf1f8, 0xf00d,
             0xf028, 0xf00a, 0xf0ad, 0xf05a, 0xf192, 0xf252, 0xf04d, 0xf2f9, 0xf067, 0xf0e7, 0xf06d])

if not args.fonts_only and not args.static_fonts_only and not args.message_font_only:
    sys.argv = [str(ROOT / "scripts/Generate-Diffusion.py")]
    runpy.run_path(str(ROOT / "scripts/Generate-Diffusion.py"), run_name="__main__")
