"""Generate the 12/08 ammeter plan for the paired diagnostic 2026120803 on CN3 5-6.

Run from the repository root: python hardware/handoff/b-r2/make-diag-plan-20261208.py
The battery feeds the watch through the PPK2 ammeter (VIN 5 -> VOUT 6), so every window
is whole-battery current and the board VBAT readout shows the real speaker sag.
Windows: connected black Baseline vs BLE idle interval, lit background, Tone 30%/50%
(ten 300 ms beeps 2 s apart) and an optional motor window (skipped until it is resoldered).
"""
import json
import pathlib

HERE = pathlib.Path(__file__).resolve().parent
QUIET = "AOD、持续亮屏、抬腕和自动亮度关闭。"
SAFETY = {"max_current_mA": 400.0, "max_over_ms": 100.0, "stall_s": 2.0}


def black(prefix, title, setup):
    return [
        {"id": f"{prefix}-setup", "kind": "prompt", "title": title, "simulate_scene": "black", "timeout_s": 600,
         "message": setup + QUIET + "回到表盘，短按 KEY1 后放下手表不再触碰，等它自然黑屏。"
                    "程序检测到连续 60 秒低于 3 mA 后自动开始 6 分钟采集。"},
        {"id": f"{prefix}-settle", "kind": "settle", "title": "黑屏稳定 60 秒", "seconds": 60, "max_mA": 3.0,
         "timeout_s": 600},
        {"id": prefix, "kind": "capture", "title": title, "seconds": 360},
    ]


def action(prefix, row, title, skip=False):
    step = {"id": prefix, "kind": "capture", "title": title, "seconds": 620, "timeout_s": 600,
            "message": f"已开始记录。在设置 → 系统操作选择「{row}」，5 秒后开始 10 次、每 2 秒一次。"
                       "第 10 次结束后再等 3 秒，重开系统操作页，记录该行读数（sent 为已提交次数，"
                       "fail 为提交失败次数，喇叭另有最后一次的 VBAT 前>中>后 mV），并记录实际听到或感到的次数，"
                       "然后选择 Baseline 再确认。异常立即选 Baseline 并记录现象。"}
    if skip:
        step["can_skip"] = True
        step["message"] += " 马达未焊回时选择缺测跳过。"
    return step


def plan():
    s = [
        {"id": "ready", "kind": "prompt", "title": "核对断电改线", "timeout_s": 600,
         "message": "手表已经过手机 OTA 安装 2026120803 后断电。确认改接官方 CN3 5-6，只拔这一组帽。"
                    "PPK2 由程序切到电流表模式并打开直通，VIN 接 5，VOUT 接 6，共地。禁止手表 USB。外部供电（电池）仍断开。"},
        {"id": "external-cold", "kind": "capture", "title": "电池冷插入启动", "seconds": 620, "timeout_s": 600,
         "external_start": True,
         "message": "采集已开始。插上电池一次，确认正常启动、关于页版本 2026120803、系统操作为 Baseline。"
                    "异常立刻拔电池并取消。"},
    ]
    s += black("base-conn", "Baseline 已连接黑屏",
               "在 Gadgetbridge 连接手表并确认能读状态，保持连接、关闭自动重连。系统操作核对 Baseline，"
               "记录「BLE idle interval」行读数（g 为连接代次，n 为当前间隔与延迟）。")
    s += black("idle-conn", "BLE idle interval 已连接黑屏",
               "短按 KEY1 亮屏，打开系统操作，先记录「BLE idle interval」行读数；g 与上一窗记录不同说明 Baseline "
               "窗内断连过，该窗作废。保持连接，选择「BLE idle interval」。")
    s += [
        {"id": "idle-check", "kind": "prompt", "title": "核对熄屏连接参数", "timeout_s": 600,
         "message": "短按 KEY1 亮屏，打开系统操作，记录「BLE idle interval」行读数：g 须与选中前相同，"
                    "否则窗内断连，该窗作废；i 为熄屏期间手机接受的间隔与延迟（期望 100–125 ms、L2），"
                    "i- 表示手机未接受；n 为亮屏后的当前值。然后选择 Baseline，确认手机仍连接。"},
        {"id": "lit-setup", "kind": "prompt", "title": "亮屏背景准备", "simulate_scene": "lit", "timeout_s": 600,
         "message": "保持连接。手动亮度 50%，开启持续亮屏，回到扩散表盘，放平静置 10 秒后确认，采完前不碰表。"},
        {"id": "lit", "kind": "capture", "title": "亮屏静止背景 60 秒", "seconds": 60},
        action("tone-30", "Tone 30% x10", "喇叭 30% 十次"),
        action("tone-50", "Tone 50% x10", "喇叭 50% 十次"),
        action("motor", "Motor 250 ms x10", "马达十次", skip=True),
        {"id": "external-off", "kind": "prompt", "title": "外部供电关闭", "timeout_s": 600,
         "message": "关闭持续亮屏。拔掉电池（外部供电关闭）后确认。随后释放 PPK2，恢复本组跳帽。"
                    "末态版本由用户另行决定，不自动装回。"},
    ]
    return {"name": "power-diag-0803-cn3-5-6-20261208", "meter_mode": "ampere", "voltage_mV": 3900,
            "allow_voltage_change": False, "allow_mode_change": True, "safety": SAFETY,
            "description": "电池经 PPK2 电流表（CN3 5→6）冷插入 2026120803：已连接黑屏 Baseline 对 BLE idle interval，"
                           "亮屏背景，喇叭 30%/50% 各十次，马达十次（未焊回则缺测）。",
            "steps": s}


def main():
    p = plan()
    out = HERE / "power-diag-0803-cn3-5-6-20261208.json"
    out.write_text(json.dumps(p, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
    print(out.name, len(p["steps"]), "steps")


if __name__ == "__main__":
    main()
