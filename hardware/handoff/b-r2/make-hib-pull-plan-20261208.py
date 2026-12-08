"""Generate the ammeter plan for the sensor-pad AON pull-down diagnostic 2026120806 on CN3 7-8.

Run from the repository root: python hardware/handoff/b-r2/make-hib-pull-plan-20261208.py
12/08 evening: ordinary Hibernate draws 71 uA downstream of VSYS; global PIN_RET raised it to
5.92 mA and is not used again. Non-AON pads are high-Z in Hibernate, so this plan only changes
the AON pull of the sensor I2C pads PA39/PA40 (external 2.2 kOhm pull-ups to the unpowered
GS_3V3). Windows run A (ordinary) -> B (pull-down) -> A again, 3 minutes each, so a drop in B
is accepted only if the second A returns to the first. No soldering; the screen FPC stays
connected. The watch may still run 0805 at the start: install 0806 during the cold-insert window.
"""
import json
import pathlib

HERE = pathlib.Path(__file__).resolve().parent
RELEASE = "2026120806"
SAFETY = {"max_current_mA": 400.0, "max_over_ms": 100.0, "stall_s": 2.0}
SHUTDOWN = ("按 KEY1 亮屏，在设置 → 系统操作确认关机。看到屏幕关闭后再等 30 秒确认。"
            "若显示关机失败则取消并记录提示。")


def wake(step_id, title):
    return {"id": step_id, "kind": "capture", "title": title, "seconds": 620, "timeout_s": 600,
            "message": "已开始记录。先短按一次 KEY1 确认不开机，再长按约 3 秒后松手，等表盘出现。"
                       "开机后确认系统操作已回到 Baseline。若 15 秒内没有开机，再长按一次；"
                       "仍不开机就拔电池再插回（冷启动），记录现象后确认。"}


def plan():
    s = [
        {"id": "ready", "kind": "prompt", "title": "核对断电改线", "timeout_s": 600,
         "message": f"手机里已有 WristFlow-{RELEASE}.bin。确认改接官方 CN3 7-8，只拔这一组帽，"
                    "5-6、11-12 帽在位。PPK2 由程序切到电流表模式并打开直通，VIN 接 7，VOUT 接 8，共地。"
                    "禁止手表 USB。外部供电（电池）仍断开。"},
        {"id": "external-cold", "kind": "capture", "title": "电池冷插入启动（含 OTA）", "seconds": 620,
         "timeout_s": 600, "external_start": True,
         "message": f"采集已开始。插上电池一次。若关于页不是 {RELEASE}，用 SIFLI NOR DFU OFFLINE 安装 "
                    f"WristFlow-{RELEASE}.bin，重启后确认关于页版本 {RELEASE}、系统操作为 Baseline。"
                    "异常立刻拔电池并取消。"},
        {"id": "a1-transition", "kind": "capture", "title": "A1 普通关机转换", "seconds": 620, "timeout_s": 600,
         "message": "已开始记录。系统操作保持 Baseline。" + SHUTDOWN},
        {"id": "hib-a1", "kind": "capture", "title": "A1 普通 Hibernate 3 分钟", "seconds": 180},
        wake("wake-a1", "A1 后 KEY1 唤醒"),
        {"id": "b-transition", "kind": "capture", "title": "B 传感器下拉关机转换", "seconds": 620, "timeout_s": 600,
         "message": "已开始记录。打开设置 → 系统操作，选择「Hib sensor pulldown」，确认该行显示 Active、"
                    "Baseline 行不再显示 Active。" + SHUTDOWN},
        {"id": "hib-b", "kind": "capture", "title": "B 传感器下拉 Hibernate 3 分钟", "seconds": 180},
        wake("wake-b", "B 后 KEY1 唤醒"),
        {"id": "a2-transition", "kind": "capture", "title": "A2 普通关机转换", "seconds": 620, "timeout_s": 600,
         "message": "已开始记录。确认系统操作是 Baseline（唤醒后应已自动回到 Baseline）。" + SHUTDOWN},
        {"id": "hib-a2", "kind": "capture", "title": "A2 普通 Hibernate 3 分钟", "seconds": 180},
        wake("wake-a2", "A2 后 KEY1 唤醒"),
        {"id": "external-off", "kind": "prompt", "title": "外部供电关闭", "timeout_s": 600,
         "message": "在聊天中回报三次唤醒是否正常、有无冷启动、有无关机失败提示。拔掉电池（外部供电关闭）后确认。"
                    "随后释放 PPK2，恢复 7-8 跳帽。末态版本由用户另行决定，不自动装回。"},
    ]
    return {"name": f"hib-pull-{RELEASE[-4:]}-cn3-7-8-20261208", "meter_mode": "ampere", "voltage_mV": 3900,
            "allow_voltage_change": False, "allow_mode_change": True, "safety": SAFETY,
            "description": f"电池经 PPK2 电流表（CN3 7→8，VSYS 下游）冷插入 {RELEASE}：普通 Hibernate（A）、"
                           "PA39/PA40 加 AON 下拉的 Hibernate（B）、再普通 Hibernate（A），各 3 分钟，"
                           "每次关机后验证 KEY1 唤醒。全程 PIN_RET=0。",
            "steps": s}


def main():
    p = plan()
    out = HERE / f"hib-pull-{RELEASE[-4:]}-cn3-7-8-20261208.json"
    out.write_text(json.dumps(p, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
    print(out.name, len(p["steps"]), "steps")


if __name__ == "__main__":
    main()
