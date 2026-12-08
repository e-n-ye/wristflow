"""Generate the ammeter plan for the Hibernate pin-hold diagnostic 2026120804 on CN3 7-8.

Run from the repository root: python hardware/handoff/b-r2/make-hib-plan-20261208.py
12/08 put 71 uA of the 96.7 uA Hibernate current downstream of VSYS (CN3 7-8) and none on
U4 3V3 (11-12). This plan compares the ordinary Hibernate with one that keeps every pad's
last state (PMUC PIN_RET), each for 3 minutes in one session, and checks that KEY1 still
wakes the watch after each. No soldering; the screen FPC stays connected.
"""
import json
import pathlib

HERE = pathlib.Path(__file__).resolve().parent
SAFETY = {"max_current_mA": 400.0, "max_over_ms": 100.0, "stall_s": 2.0}
SHUTDOWN = ("按 KEY1 亮屏，在设置 → 系统操作确认关机。看到屏幕关闭后再等 30 秒确认。"
            "若显示关机失败则取消并记录提示。")


def wake(step_id, title, extra):
    return {"id": step_id, "kind": "capture", "title": title, "seconds": 620, "timeout_s": 600,
            "message": "已开始记录。长按 KEY1 约 3 秒后松手，等表盘出现。" + extra +
                       "若 15 秒内没有开机，再长按一次；仍不开机就拔电池再插回（冷启动），记录现象后确认。"}


def plan():
    s = [
        {"id": "ready", "kind": "prompt", "title": "核对断电改线", "timeout_s": 600,
         "message": "手表已经过手机 OTA 安装 2026120804 后断电。确认改接官方 CN3 7-8，只拔这一组帽，"
                    "5-6、11-12 帽在位。PPK2 由程序切到电流表模式并打开直通，VIN 接 7，VOUT 接 8，共地。"
                    "禁止手表 USB。外部供电（电池）仍断开。"},
        {"id": "external-cold", "kind": "capture", "title": "电池冷插入启动", "seconds": 620, "timeout_s": 600,
         "external_start": True,
         "message": "采集已开始。插上电池一次，确认正常启动、关于页版本 2026120804、系统操作为 Baseline。"
                    "异常立刻拔电池并取消。"},
        {"id": "base-transition", "kind": "capture", "title": "普通关机转换", "seconds": 620, "timeout_s": 600,
         "message": "已开始记录。系统操作保持 Baseline。" + SHUTDOWN},
        {"id": "hib-base", "kind": "capture", "title": "普通 Hibernate 3 分钟", "seconds": 180},
        wake("wake-base", "普通关机后 KEY1 唤醒", "开机后确认表盘正常。"),
        {"id": "hold-transition", "kind": "capture", "title": "保持焊盘关机转换", "seconds": 620, "timeout_s": 600,
         "message": "已开始记录。打开设置 → 系统操作，选择「Hibernate hold pins」，确认该行显示 Active、"
                    "Baseline 行不再显示 Active。" + SHUTDOWN},
        {"id": "hib-hold", "kind": "capture", "title": "保持焊盘 Hibernate 3 分钟", "seconds": 180},
        wake("wake-hold", "保持焊盘关机后 KEY1 唤醒",
             "开机后确认表盘、触摸、亮灭屏正常，系统操作已回到 Baseline。这是保持焊盘后能否正常唤醒的验证。"),
        {"id": "external-off", "kind": "prompt", "title": "外部供电关闭", "timeout_s": 600,
         "message": "在聊天中回报两次唤醒是否正常、有无冷启动。拔掉电池（外部供电关闭）后确认。"
                    "随后释放 PPK2，恢复 7-8 跳帽。末态版本由用户另行决定，不自动装回。"},
    ]
    return {"name": "hib-hold-0804-cn3-7-8-20261208", "meter_mode": "ampere", "voltage_mV": 3900,
            "allow_voltage_change": False, "allow_mode_change": True, "safety": SAFETY,
            "description": "电池经 PPK2 电流表（CN3 7→8，VSYS 下游）冷插入 2026120804：普通 Hibernate 与"
                           "保持焊盘（PIN_RET）Hibernate 各 3 分钟，每次关机后验证 KEY1 唤醒。",
            "steps": s}


def main():
    p = plan()
    out = HERE / "hib-hold-0804-cn3-7-8-20261208.json"
    out.write_text(json.dumps(p, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
    print(out.name, len(p["steps"]), "steps")


if __name__ == "__main__":
    main()
