"""Generate the 12/08 source-meter plan: 2026120673 Baseline -> phone OTA -> combined 2026120790.

Run from the repository root: python hardware/handoff/b-r2/make-plans-20261208.py
One 3.90 V cold start from CN3-6. Part A records same-session Baseline windows on 0673,
then one phone OTA installs the combined release 0790 (main 22a5a45 source) and part B
records the combined acceptance windows plus the brightness sweep on the release image.
"""
import json
import pathlib

HERE = pathlib.Path(__file__).resolve().parent
PKG_0790 = "b6a516b0cc7db7f5bf8c4dc1dc190e93886577159999aba3235d7bf854331550"
QUIET = "AOD、持续亮屏、抬腕和自动亮度关闭。放平，确认后直到采完不碰表。"


def black(prefix, title, setup):
    return [
        {"id": f"{prefix}-setup", "kind": "prompt", "title": title, "message": setup + QUIET,
         "simulate_scene": "black"},
        {"id": f"{prefix}-settle", "kind": "settle", "title": "连续黑屏 60 秒", "seconds": 60,
         "timeout_s": 600, "max_mA": 3},
        {"id": prefix, "kind": "capture", "title": title, "seconds": 360},
    ]


def lit(prefix, level, check):
    return [
        {"id": f"{prefix}-setup", "kind": "prompt", "title": f"亮度 {level}% 准备", "simulate_scene": "lit",
         "message": f"{check}手机不连接，AOD 关闭。手动亮度调到 {level}%（以设置页读数为准，无此档则记录实际值），"
                    "开启持续亮屏，回到同一扩散表盘，放平静置 10 秒后确认，直到采完不碰表。"},
        {"id": prefix, "kind": "capture", "title": f"亮度 {level}% 亮屏静止 60 秒", "seconds": 60},
    ]


def plan():
    s = [
        {"id": "ready", "kind": "prompt", "title": "冷启动前核对",
         "message": "核对源表 3.90 V、输出关闭、VOUT 接 CN3-6、共地、CN3-5 悬空、7–8 和 11–12 帽在位、无实物电池、"
                    f"无手表 USB、无数字探头。手机上已有 WristFlow-2026120790.bin（SHA-256 {PKG_0790[:12]}…）。"
                    "关闭 Power Profiler 和 Gadgetbridge 自动重连后确认。程序随后开始采样，再开启输出一次。"},
        {"id": "cold-start", "kind": "capture", "title": "一次 3.90 V 源表冷启动", "seconds": 15, "cold_start": True},
        {"id": "verify-cold", "kind": "prompt", "title": "核对冷启动",
         "message": "核对手表只启动一次、关于页版本 2026120673、系统操作为 Baseline（Active）。"
                    "若反复重启、持续过流或版本不明，取消并保留原流。"},
    ]
    # Part A: same-session Baseline on 0673.
    s += black("a-black", "A 0673 未连接黑屏", "系统操作核对 Baseline，回扩散表盘，手机不连接。")
    s += lit("a-lit-50", 50, "核对 0673 Baseline。")
    s += [
        {"id": "a-aod-setup", "kind": "prompt", "title": "A AOD 准备", "simulate_scene": "aod",
         "message": "核对 Baseline，手机不连接，关闭持续亮屏，进入居中时间／日期 AOD，有效时段覆盖本窗。"
                    "放回原位置，看到 AOD 首帧后确认。"},
        {"id": "a-aod", "kind": "capture", "title": "A 0673 AOD 7 分钟", "seconds": 420},
    ]
    s += black("a-black-conn", "A 0673 已连接黑屏",
               "退出 AOD。在 Gadgetbridge 手动连接手表并确认能读状态，保持连接，系统操作核对 Baseline，回扩散表盘。")
    s += [
        {"id": "ota-2026120790", "kind": "capture", "title": "手机 OTA 2026120790", "seconds": 620, "timeout_s": 600,
         "message": "在 Gadgetbridge 断开手表并保持关闭自动重连。用 SIFLI BLE NOR DFU → OFFLINE 发送 "
                    "WristFlow-2026120790.bin。成功后核对关于页版本 2026120790、RTC 和表盘再确认。异常取消，保留供电。"},
    ]
    # Part B: combined release 0790.
    s += black("b-black", "B 0790 未连接黑屏（慢广播）",
               "手机保持断开（OTA 重启后已超过 30 秒快档）。核对表盘与时间正常，回扩散表盘。")
    for level in (10, 30, 50, 80):
        s += lit(f"b-lit-{level}", level, "核对 0790，无帧率显示。")
    s += [
        {"id": "b-aod-setup", "kind": "prompt", "title": "B AOD 长窗准备", "simulate_scene": "aod",
         "message": "亮度恢复 50%，关闭持续亮屏，手机不连接，进入居中时间／日期 AOD，有效时段覆盖 15 分钟。"
                    "放回原位置，看到 AOD 首帧后确认。采集期间可远观画面，记录有无闪烁、黑屏、重启及是否逐分钟更新，不碰表。"},
        {"id": "b-aod", "kind": "capture", "title": "B 0790 AOD 浅睡 15 分钟", "seconds": 900},
        {"id": "b-aod-exit", "kind": "prompt", "title": "AOD 退出核对",
         "message": "记录 15 分钟内 AOD 画面是否保持、时间是否逐分钟更新、有无闪烁／黑屏／重启。"
                    "然后短按 KEY1，核对正常首帧、触摸可进菜单，再回表盘。异常则记录现象和时刻。"},
        {"id": "b-reconnect", "kind": "capture", "title": "B 慢广播重连 5 次", "seconds": 620, "timeout_s": 600,
         "message": "共做 5 轮：在 Gadgetbridge 断开手表，等待 40 秒（越过 30 秒快档），再点连接并计时，"
                    "30 秒内连上且能读状态算成功。逐轮记录成功／失败和耗时。第 5 轮后保持连接再确认。"},
    ]
    s += black("b-black-conn", "B 0790 已连接黑屏", "保持 Gadgetbridge 连接，回扩散表盘。")
    s += [
        {"id": "restore", "kind": "prompt", "title": "收尾并关闭源表",
         "message": "亮度确认 50%，关闭持续亮屏，记录末态版本 2026120790 与设置。确认后程序关闭源表输出。"
                    "之后断开源表，按 CN3 尾段文档改接电池。"},
        {"id": "source-off", "kind": "power", "title": "关闭源表输出", "state": "off"},
    ]
    return {"name": "combined-source-20261208", "meter_mode": "source", "voltage_mV": 3900,
            "description": "黄山派 3.90 V 源表从 CN3-6 冷启动一次：2026120673 Baseline 同场对照窗 → 手机 OTA 组合版 "
                           "2026120790（main 22a5a45）→ 组合验收、亮度扫描与 AOD 浅睡长窗。",
            "steps": s}


def main():
    p = plan()
    out = HERE / "combined-source-20261208.json"
    out.write_text(json.dumps(p, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
    print(out.name, len(p["steps"]), "steps")


if __name__ == "__main__":
    main()
