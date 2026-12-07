"""Generate the 12/07 evening PPK2 plans (brightness sweep and CN3 branches with Hibernate).

Run from the repository root: python hardware/handoff/b-r2/make-plans-20261207.py
The CN3 plans start from the capture tool's built-in cold-insert branch plans and
append one Hibernate transition plus a 3-minute Hibernate window before power-off.
"""
import json
import pathlib
import subprocess
import sys

HERE = pathlib.Path(__file__).resolve().parent
ROOT = HERE.parents[2]
TOOL = ROOT / "scripts" / "ppk2_capture.py"


def builtin(name):
    out = subprocess.run([sys.executable, str(TOOL), "plan", "--builtin", name], check=True,
                         capture_output=True, encoding="utf-8").stdout
    return json.loads(out)


def brightness_plan():
    steps = [
        {"id": "ready", "kind": "prompt", "title": "冷启动前核对",
         "message": "核对源表 3.90 V、输出关闭、VOUT 接 CN3-6、共地、CN3-5 悬空、7–8 和 11–12 帽在位、"
                    "无实物电池、无手表 USB、无数字探头，关闭 Power Profiler 后确认。程序随后开始采样，再开启输出一次。"},
        {"id": "cold-start", "kind": "capture", "title": "一次 3.90 V 源表冷启动", "seconds": 15, "cold_start": True},
        {"id": "verify-cold", "kind": "prompt", "title": "核对冷启动",
         "message": "核对手表只启动一次、版本 2026120673、系统操作为 Baseline。关闭自动亮度、AOD、抬腕，手机不连接。"
                    "若反复重启、持续过流或版本不明，取消并保留原流。"},
    ]
    for level in (10, 30, 50, 80):
        steps += [
            {"id": f"lit-{level}-setup", "kind": "prompt", "title": f"亮度 {level}% 准备", "simulate_scene": "lit",
             "message": f"手动亮度调到 {level}%（以设置页读数为准，若无此档记录实际值），开启持续亮屏，"
                        "回到同一扩散表盘，放平后静置 10 秒，再确认，直到采完不碰表。"},
            {"id": f"lit-{level}", "kind": "capture", "title": f"亮度 {level}% 亮屏静止 60 秒", "seconds": 60},
        ]
    steps += [
        {"id": "restore", "kind": "prompt", "title": "收尾并关闭源表",
         "message": "亮度恢复 50%，关闭持续亮屏。确认后程序关闭源表输出。之后断开源表、按 CN3 尾段文档改接电池。"},
        {"id": "source-off", "kind": "power", "title": "关闭源表输出", "state": "off"},
    ]
    return {"name": "brightness-sweep-20261207", "meter_mode": "source", "voltage_mV": 3900,
            "description": "黄山派 3.90 V 源表从 CN3-6 冷启动，2026120673 Baseline，亮屏静止 10/30/50/80% 各 60 秒。",
            "steps": steps}


def cn3_plan(branch):
    plan = builtin(f"cn3-{branch}")
    plan["name"] = f"cn3-{branch}-hibernate-20261207"
    plan["description"] = (f"电池经 PPK2 电流表（VIN {branch.split('-')[0]} → VOUT {branch.split('-')[1]}）冷插入启动，"
                           "2026120674 黑屏 6 分钟后关机，采 Hibernate 3 分钟。用户 12/07 接受每路重启。")
    tail = plan["steps"].pop()  # external-off prompt stays last
    assert tail["id"] == "external-off", tail
    plan["steps"] += [
        {"id": "hibernate-transition", "kind": "capture", "title": "关机转换", "seconds": 620, "timeout_s": 600,
         "message": "已开始记录。按 KEY1 亮屏，在设置 → 系统操作确认关机，看到关闭后等 30 秒再确认。若显示关机失败则取消。"},
        {"id": "hibernate", "kind": "capture", "title": f"CN3 {branch} Hibernate 3 分钟", "seconds": 180},
        {**tail, "message": "拔掉电池（外部供电关闭）后确认。随后释放 PPK2，恢复本组跳帽。"},
    ]
    return plan


def main():
    out = {"brightness-sweep-20261207.json": brightness_plan()}
    for branch in ("5-6", "7-8", "11-12"):
        out[f"cn3-{branch}-hibernate-20261207.json"] = cn3_plan(branch)
    for name, plan in out.items():
        (HERE / name).write_text(json.dumps(plan, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
        print(name, len(plan["steps"]), "steps")


if __name__ == "__main__":
    main()
