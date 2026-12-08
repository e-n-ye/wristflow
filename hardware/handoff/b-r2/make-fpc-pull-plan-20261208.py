"""Generate the ammeter plan that compares Hibernate with and without the screen FPC on CN3 7-8.

Run from the repository root: python hardware/handoff/b-r2/make-fpc-pull-plan-20261208.py
12/08 evening: ordinary Hibernate draws 71 uA downstream of VSYS. Global PIN_RET (0804) and the
PA39/PA40 AON pull-down (0806) did not explain it. The user chose to unplug the screen FPC while
the watch is in Hibernate (no firmware change): window A is ordinary Hibernate with the screen
connected, window B is the same Hibernate after the FPC is pulled. The cable is reconnected only
after the battery is removed. Any daily firmware works; 12/08 the watch runs 2026120807.
"""
import json
import pathlib

HERE = pathlib.Path(__file__).resolve().parent
SAFETY = {"max_current_mA": 400.0, "max_over_ms": 100.0, "stall_s": 2.0}


def plan():
    s = [
        {"id": "ready", "kind": "prompt", "title": "核对断电改线", "timeout_s": 600,
         "message": "确认改接官方 CN3 7-8，只拔这一组帽，5-6、11-12 帽在位。PPK2 由程序切到电流表模式并打开直通，"
                    "VIN 接 7，VOUT 接 8，共地。禁止手表 USB。外部供电（电池）仍断开，屏幕排线保持接好。"},
        {"id": "external-cold", "kind": "capture", "title": "电池冷插入启动", "seconds": 620,
         "timeout_s": 600, "external_start": True,
         "message": "采集已开始。插上电池一次，等表盘出现，确认屏幕和触摸正常后确认。异常立刻拔电池并取消。"},
        {"id": "a-transition", "kind": "capture", "title": "A 带屏关机转换", "seconds": 620, "timeout_s": 600,
         "message": "已开始记录。按 KEY1 亮屏，在设置 → 系统操作确认关机。看到屏幕关闭后再等 30 秒确认。"
                    "若显示关机失败则取消并记录提示。"},
        {"id": "hib-a", "kind": "capture", "title": "A 带屏 Hibernate 3 分钟", "seconds": 180},
        {"id": "fpc-pull", "kind": "capture", "title": "Hibernate 中拔屏排线", "seconds": 620, "timeout_s": 600,
         "message": "已开始记录，请在 1 分钟内完成。不碰 KEY1，手腕先触摸接地金属放电。在主板一端打开屏幕排线的 FPC "
                    "卡扣，把排线平直拔出（扩展板和屏一起断开），放在绝缘面上，排线不要碰板上元件。"
                    "拔出后立刻确认。若屏幕亮起或手表有反应，取消本轮并拔电池。"},
        {"id": "hib-b", "kind": "capture", "title": "B 无屏 Hibernate 3 分钟", "seconds": 180},
        {"id": "external-off", "kind": "prompt", "title": "外部供电关闭", "timeout_s": 600,
         "message": "拔掉电池（外部供电关闭）后确认。确认之后才可以在断电状态下把排线插回、扣好卡扣。"
                    "随后释放 PPK2，恢复 7-8 跳帽，正常上电，检查屏幕和触摸，在聊天中回报。"},
    ]
    return {"name": "fpc-pull-cn3-7-8-20261208", "meter_mode": "ampere", "voltage_mV": 3900,
            "allow_voltage_change": False, "allow_mode_change": True, "safety": SAFETY,
            "description": "电池经 PPK2 电流表（CN3 7→8，VSYS 下游）冷插入日常版：带屏普通 Hibernate（A）3 分钟，"
                           "Hibernate 中拔出主板端屏幕排线后（B）3 分钟。断电后才插回排线。",
            "steps": s}


def main():
    p = plan()
    out = HERE / "fpc-pull-cn3-7-8-20261208.json"
    out.write_text(json.dumps(p, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
    print(out.name, len(p["steps"]), "steps")


if __name__ == "__main__":
    main()
