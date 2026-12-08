"""Generate the closing regression plan for the power-optimized daily release 2026120808 on CN3 5-6.

Run from the repository root: python hardware/handoff/b-r2/make-final-plan-20261208.py
12/08 evening, the user agreed to one closing measurement before the UI route. The release image
is main 214a9a7 (release profile: no FPS overlay), carrying the four 0790 candidates (IMU
low-power default, fast-then-slow advertising, AOD host sleep, no FPS overlay), the idle BLE
link interval default (#346) and the alarm/countdown tone (#351). The battery goes through the
PPK2 ammeter on CN3 5->6, so every window is the whole watch's real battery current.
"""
import json
import pathlib

HERE = pathlib.Path(__file__).resolve().parent
RELEASE = "2026120808"
SAFETY = {"max_current_mA": 400.0, "max_over_ms": 100.0, "stall_s": 2.0}
QUIET = "AOD、持续亮屏、抬腕和自动亮度关闭。放平，确认后直到采完不碰表。"


def black(prefix, title, setup):
    return [
        {"id": f"{prefix}-setup", "kind": "prompt", "title": title, "message": setup + QUIET,
         "simulate_scene": "black"},
        {"id": f"{prefix}-settle", "kind": "settle", "title": "连续黑屏 60 秒", "seconds": 60,
         "timeout_s": 600, "max_mA": 3},
        {"id": prefix, "kind": "capture", "title": title, "seconds": 300},
    ]


def plan():
    s = [
        {"id": "ready", "kind": "prompt", "title": "核对断电改线", "timeout_s": 600,
         "message": f"手机里已有 WristFlow-{RELEASE}.bin。确认改接官方 CN3 5-6，只拔这一组帽，7-8、11-12 帽在位。"
                    "PPK2 由程序切到电流表模式并打开直通，VIN 接 5，VOUT 接 6，共地。禁止手表 USB。"
                    "电池仍断开，屏幕排线已插好。Gadgetbridge 关闭自动重连。"},
        {"id": "external-cold", "kind": "capture", "title": "电池冷插入启动（含 OTA）", "seconds": 620,
         "timeout_s": 600, "external_start": True,
         "message": f"采集已开始。插上电池一次。用 SIFLI NOR DFU OFFLINE 安装 WristFlow-{RELEASE}.bin，"
                    f"重启后确认关于页版本 {RELEASE}、屏幕左上角没有帧率显示、时间正确。异常立刻拔电池并取消。"},
    ]
    s += black("black", "未连接黑屏（慢广播）",
               "手机保持断开，超过 30 秒快档。亮度 50%，回到表盘。")
    s += black("black-conn", "已连接黑屏（熄屏长间隔）",
               "在 Gadgetbridge 手动连接手表，确认能读状态，保持连接。回到表盘。")
    s += [
        {"id": "lit-setup", "kind": "prompt", "title": "亮屏 50% 准备", "simulate_scene": "lit",
         "message": "保持连接。亮度 50%，开启持续亮屏，回到表盘，放平静置 10 秒后确认，直到采完不碰表。"},
        {"id": "lit-50", "kind": "capture", "title": "亮屏 50% 静止 60 秒", "seconds": 60},
        {"id": "aod-setup", "kind": "prompt", "title": "AOD 准备", "simulate_scene": "aod",
         "message": "保持连接。关闭持续亮屏，开启居中时间／日期 AOD，有效时段覆盖本窗。看到 AOD 首帧后确认，"
                    "采集期间不碰表，可远观有无闪烁、黑屏、重启。"},
        {"id": "aod", "kind": "capture", "title": "已连接 AOD 5 分钟", "seconds": 300},
        {"id": "hib-transition", "kind": "capture", "title": "关机转换", "seconds": 620, "timeout_s": 600,
         "message": "已开始记录。短按 KEY1 退出 AOD，确认正常首帧。把 AOD 关回日常设置。"
                    "在设置 → 系统操作确认关机，看到屏幕关闭后再等 30 秒确认。若显示关机失败则取消并记录提示。"},
        {"id": "hib", "kind": "capture", "title": "Hibernate 3 分钟", "seconds": 180},
        {"id": "external-off", "kind": "prompt", "title": "外部供电关闭", "timeout_s": 600,
         "message": "在聊天中回报 AOD 期间有无异常、关机是否正常。拔掉电池（外部供电关闭）后确认。"
                    "随后释放 PPK2，恢复 5-6 跳帽。手表保留 0808。"},
    ]
    return {"name": f"final-{RELEASE[-4:]}-cn3-5-6-20261208", "meter_mode": "ampere", "voltage_mV": 3900,
            "allow_voltage_change": False, "allow_mode_change": True, "safety": SAFETY,
            "description": f"功耗优化日常版 {RELEASE}（release，main 214a9a7）收尾回归：电池经 PPK2 电流表 CN3 5→6，"
                           "未连接黑屏、已连接黑屏、亮屏 50%、已连接 AOD、Hibernate。",
            "steps": s}


def main():
    p = plan()
    out = HERE / f"final-{RELEASE[-4:]}-cn3-5-6-20261208.json"
    out.write_text(json.dumps(p, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
    print(out.name, len(p["steps"]), "steps")


if __name__ == "__main__":
    main()
