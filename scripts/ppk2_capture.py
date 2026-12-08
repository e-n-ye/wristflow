"""Planned PPK2 Source Meter capture with the shared operator page (127.0.0.1:8765).

The PPK2 output is assumed to be already on with the watch running.  The tool
never switches the output unless a plan `power` step asks for it, a safety stop
fires (voltage setting above 4200 mV, current above the limit for longer than
the limit time, device lost) or the operator chooses to switch it off on the
final page step. Leaving the tool, cancelling or a timeout sends no output-off
command. The PPK2 can still stop powering the watch when the serial port closes.

Every capture window writes the raw USB blocks first, then decodes them like
Power Profiler 4.4.1 into a GUI-loadable .ppk2 plus summary.json.  Device mode
needs the separately installed `ppk2-api` (imported at run time only).
"""
from __future__ import annotations

import argparse
import csv
import datetime
import hashlib
import json
import math
import queue
import re
import sys
import threading
import time
from array import array
from importlib.metadata import version
from pathlib import Path

from battery_console import Cancelled, Console
from battery_lab import Journal
from lab_evidence import file_record, write_json
import ppk2_session as ps

OPERATOR_PORT = 8765
HARD_LIMIT_MV = 4200
MIN_MV = 800
DEFAULT_MV = 3900
AMPERE_METER, SOURCE_METER = 1, 2
PROMPT_MIN_S = 600
PROMPT_MAX_S = 900  # Console.prompt limit
PPK2_USB = (0x1915, 0xC00A)
CDC_DATA_LOCATION = re.compile(r":(?:x|\d+)\.1$")
CDC_AUX_LOCATION = re.compile(r":(?:x|\d+)\.3$")
OUTPUT_KEEP = "释放串口，不发送关闭输出命令"
OUTPUT_OFF = "关闭源表输出"
STEP_ID = re.compile(r"[a-z0-9][a-z0-9-]{0,39}")
DEFAULT_SAFETY = {"max_current_mA": 400.0, "max_over_ms": 100.0, "stall_s": 2.0}
RUNNING_FLOOR_MA = 0.05
COLD_START_PRETRIGGER = ps.RATE // 4
CHINA = datetime.timezone(datetime.timedelta(hours=8))


class SafetyStop(Exception):
    pass


class DeviceLost(Exception):
    pass


class ConditionFailed(Exception):
    pass


def iso(wall_ns):
    return datetime.datetime.fromtimestamp(wall_ns / 1e9, CHINA).isoformat(timespec="milliseconds")


# ---------------------------------------------------------------- plans

READY = ("确认：Power Profiler 已关闭或已断开设备，PPK2 的 USB 线保持连接，源表输出 3.90 V 保持开启，"
         "手表 USB 和实物电池均已拔除。"
         "手表正在运行。现场条件：表盘「扩散」、手动亮度 50%，自动亮度、抬腕亮屏、AOD 关闭，手机 BLE 未连接。"
         "确认后程序连接 PPK2、核对电压和模式并开始监测，保持输出开启。")
BLACK = ("关闭持续亮屏并回到表盘，短按 KEY1 后放下手表，不再触碰，等它自然黑屏。"
         "程序检测到连续 60 秒 1 秒均值低于 3 mA 后自动开始 6 分钟采集。")
BLACK_AGAIN = ("短按 KEY1 让表盘亮起后放下手表，不再触碰，等它自然黑屏。"
               "程序检测到连续 60 秒低于 3 mA 后自动开始 6 分钟采集。")


def builtin_plan(name):
    if name in ("power-breakdown", "power-breakdown-running"):
        return power_breakdown(name)
    if name in ("cn3-5-6", "cn3-7-8", "cn3-11-12"):
        return cn3_branch(name)
    ready = [{"id": "ready", "kind": "prompt", "title": "接管前确认", "message": READY}]
    comparison = black_steps("compare", "2026120402 黑屏对照", BLACK, [.653, .663])
    endurance = black_steps(
        "endurance-r01", "长续航黑屏第 1 组",
        "在表端电池页进入长续航模式，确认已经进入并让屏幕自然熄灭。确认后程序等待 60 秒稳定期。",
        scene="endurance",
    ) + black_steps("endurance-r02", "长续航黑屏第 2 组", BLACK_AGAIN, scene="endurance") + [
        {"id": "endurance-exit", "kind": "prompt", "title": "退出长续航模式",
         "message": "长按 KEY1 约 3 秒退出长续航，看到正常表盘后确认。"},
    ]
    baseline = baseline_steps()
    ota = [
        {"id": "ota-ready", "kind": "prompt", "title": "手机 OTA 准备",
         "message": "把 WristFlow-2026120501.bin 拷到手机，关闭 Gadgetbridge 自动连接。"
                    "保持源表供电、手表 USB 拔除。请先确认手机就绪，等下一条提示再启动更新。"},
        {"id": "ota-baseline", "kind": "capture", "title": "BLE OTA 全程采集", "seconds": 620,
         "timeout_s": 600, "message": "采集已开始。请在表上进入更新接收界面，用手机 SIFLI BLE NOR DFU → OFFLINE 安装 "
                                      "WristFlow-2026120501.bin。看到更新成功、版本 2026120501 和正常表盘后确认。"
                                      "版本不符或更新异常时取消，并在聊天中报告现象。"},
        {"id": "baseline-settings", "kind": "prompt", "title": "复测条件",
         "message": "确认版本 2026120501、时间和表盘。退出手机 OTA，确保 BLE 未连接。"
                    "保留扩散表盘、手动亮度 50%，关闭自动亮度、抬腕亮屏、AOD。"},
    ]
    plans = {"first-check": comparison, "first-retest": baseline, "endurance": endurance,
             "second-window": comparison + ota + baseline + endurance}
    if name == "baseline-from-cold":
        return {"name": name, "voltage_mV": DEFAULT_MV, "steps": [
            {"id": "cold-start", "kind": "capture", "cold_start": True,
             "title": "录制一次 3.90 V 冷启动", "seconds": 15},
            {"id": "verify-old", "kind": "prompt", "title": "核对启动与版本",
             "message": "请确认手表只启动一次，并在手表「关于」中核对版本为 2026120402。"
                        "版本不符或出现反复重启时请立即取消并报告。"},
            *ota, *baseline, *endurance,
        ]}
    if name not in plans:
        raise ValueError(f"Unknown built-in plan: {name}")
    return {"name": name, "voltage_mV": DEFAULT_MV, "steps": ready + plans[name]}


def black_steps(key, title, message, expected=(.05, 3.0), *, scene="black"):
    return [
        {"id": f"{key}-setup", "kind": "prompt", "title": f"{title}准备", "simulate_scene": scene,
         "message": message},
        {"id": f"{key}-settle", "kind": "settle", "title": f"{title}稳定 60 秒", "seconds": 60,
         "max_mA": 3.0, "timeout_s": 600},
        {"id": key, "kind": "capture", "title": f"{title} 6 分钟", "seconds": 360, "expect_mean_mA": list(expected)},
    ]


def baseline_steps():
    steps = [
        {"id": "lit-setup", "kind": "prompt", "title": "持续亮屏", "simulate_scene": "lit",
         "message": "打开持续亮屏，回到表盘后放好手表，不再触碰。确认后程序先核对 10 秒亮屏电流，再连续采集 3 组 60 秒。"},
        {"id": "lit-check", "kind": "settle", "title": "亮屏核对", "seconds": 10, "min_mA": 5.0, "timeout_s": 120},
    ]
    steps += [{"id": f"lit-r0{n}", "kind": "capture", "title": f"亮屏静止 r0{n}", "seconds": 60,
               "expect_mean_mA": [5.0, 40.0]} for n in (1, 2, 3)]
    for n in (1, 2, 3):
        steps += black_steps(f"black-r0{n}", f"黑屏 r0{n}", BLACK if n == 1 else BLACK_AGAIN)
    steps += [
        {"id": "black-long-settle", "kind": "settle", "title": "长黑屏前稳定", "seconds": 60, "max_mA": 3.0,
         "timeout_s": 600},
        {"id": "black-long", "kind": "capture", "title": "黑屏 20 分钟", "seconds": 1200,
         "expect_mean_mA": [0.05, 3.0]},
    ]
    return steps


def operator_step(key, title, message, scene=None):
    step = {"id": key, "kind": "prompt", "title": title, "message": message}
    if scene:
        step["simulate_scene"] = scene
    return step


def record_action(key, title, message):
    return {"id": key, "kind": "capture", "title": title, "seconds": 620,
            "timeout_s": 600, "message": "采集已开始。" + message}


def ota_steps(version):
    return [
        record_action(f"ota-{version}", f"手机 OTA {version}",
                      f"停用 Gadgetbridge 自动重连。在手表进入更新接收，手机用 SIFLI BLE NOR DFU → OFFLINE 安装 "
                      f"WristFlow-{version}.bin。看到更新成功、正确版本与正常表盘后确认。异常请取消，勿重试或切断电源。"),
        operator_step(f"verify-{version}", "核对版本和控制条件",
                      f"在手表核对 {version}、RTC、扩散表盘、亮度 50%。关闭 AOD、自动亮度、抬腕亮屏、持续亮屏，"
                      "退出手机 OTA，保持 BLE 未连接。核对测试模式，静置手表。"),
    ]


def power_breakdown(name):
    cold = name == "power-breakdown"
    steps = [operator_step("ready", "接管前确认",
                           ("仅在冷启动峰值已确认满足 Nordic 源表 600 mA 限值后使用。"
                            "确认 PPK2 源表 3.90 V，输出 OFF，VOUT→官方 CN3-6，CN3-5 悬空，7–8 和 11–12 短接。"
                            "无表端 USB、无实物电池、双 USB 为 PPK2 供电。确认后脚本只上电一次。" if cold else READY)
                           + "手机备齐 WristFlow-2026120640 至 2026120645，核对各文件 SHA-256。"
                             "两项事件若缺执行器或可用入口，记录缺测。本轮事件以外关闭提醒。")]
    if cold:
        steps.append({"id": "cold-start", "kind": "capture", "cold_start": True,
                      "title": "录制单次冷启动", "seconds": 15})
    steps += [
        operator_step("initial-version", "核对既有基线", "请核对当前为 2026120501，手表启动正常。版本不符或重启请取消。"),
        record_action("hibernate-entry", "关机转换", "在设置 → 系统操作 → 关机中确认。确认屏幕已关、未提示停充失败，然后点继续。"),
        operator_step("hibernate-setup", "关机静置", "确认已进入关机流程终态，接线保持不动。随后静置 10 分钟。", "hibernate"),
        {"id": "hibernate", "kind": "capture", "title": "Hibernate 10 分钟", "seconds": 600},
        record_action("hibernate-wake", "KEY1 开机转换", "长按 KEY1 约 2.2 秒即松手，看到正常表盘后确认。"
                      "若无法开机，取消并记录，保持无手表 USB。"),
    ]
    steps += ota_steps(2026120640)
    steps += black_steps("reference", "同源码基线普通黑屏", BLACK)
    steps += black_steps("reference-endurance", "同源码基线长续航", "进长续航并自然黑屏。", scene="endurance")
    steps += [operator_step("leave-endurance-reference", "退出基线长续航", "长按 KEY1 约 3 秒退出并恢复普通表盘。")]
    steps += black_steps("connected", "Gadgetbridge 已连接黑屏",
                         "连接 Gadgetbridge，等同步结束，确认连接持续，保持手机与手表相对位置不变，等自然黑屏。")
    steps.append(operator_step("connected-check", "核对连接持续", "在手机确认整个黑屏窗保持连接。如见断连，请取消并标注该窗无效。"))
    for version, key, title in ((2026120641, "uart", "A：UART1 隔离"),
                                (2026120642, "sensor", "B：传感器支路关闭"),
                                (2026120643, "minimum", "C：长续航附加关断")):
        steps += ota_steps(version)
        steps += black_steps(key, title, "进入长续航并自然黑屏。" if key == "minimum" else BLACK,
                             expected=(0, 3), scene="endurance" if key == "minimum" else "black")
    steps += [operator_step("leave-endurance-minimum", "退出 C 长续航", "长按 KEY1 约 3 秒退出，核对亮屏和按键。")]
    steps += ota_steps(2026120644)
    steps += [operator_step("advertising-link", "准备断连阶跃", "先连接 Gadgetbridge，等同步结束并让手表自然黑屏。确认后等待采集提示。"),
              record_action("advertising-transition", "快速到慢速广播", "等待约 10 秒，手动断开 Gadgetbridge 并禁止自动重连，"
                            "手机保持原位，手表继续黑屏。断连后静置至少 75 秒再确认。"),
              *black_steps("advertising-slow", "慢广播黑屏", "维持断连且黑屏，禁止自动重连，不再触碰手表。"),
              record_action("advertising-reconnect", "慢广播重连", "发起一次 Gadgetbridge 连接，观察从操作到连接所需时间。连接且同步完成后报告用时并确认。")]
    steps += ota_steps(2026120645)
    steps += black_steps("reference-repeat", "恢复版普通黑屏复测", BLACK)
    return {"name": name, "voltage_mV": DEFAULT_MV, "steps": steps + supplemental_steps()}


def supplemental_steps():
    steps = [
        operator_step("aod-setup", "AOD 驻留", "核对 RTC 有效，开启居中时间／日期 AOD，确保时段覆盖接下来至少 8 分钟。"
                      "BLE 保持断开，看到 AOD 稳定后确认。", "aod"),
        {"id": "aod", "kind": "capture", "title": "AOD 7 分钟（取完整 6 个墙钟分钟）", "seconds": 420},
        operator_step("lit-setup", "亮屏基线", "关闭 AOD，开启持续亮屏，亮度 50%，停在扩散表盘且 BLE 断开。", "lit"),
        {"id": "lit-reference", "kind": "capture", "title": "滑动前静止基线 60 秒", "seconds": 60},
        record_action("swipe", "亮屏滑动", "先静止 10 秒，再连续 60 秒按 1 次/秒来回滑动同一路线。"
                      "记录有效手势数并静置至少 10 秒后确认。"),
        operator_step("notification-setup", "准备单次通知", "关闭持续亮屏，连接 Gadgetbridge，确认勿扰关闭且启用震动。"
                      "记录实际电机、震动档及预览设置，自然黑屏后确认。", "black"),
        {**record_action("notification", "单次通知事件", "静置 10 秒，手机发送一条具有唯一标识的通知。"
                         "报告有无震动与亮屏，回到黑屏后再等 10 秒并确认。"),
         "can_skip": True},
        operator_step("ring-setup", "准备单次响铃", "断开 BLE，若有已验证的界面响铃入口和喇叭，准备单次提醒，"
                      "记录音量及震动设置，确保采集开启后才响。现有恢复包没有提醒音入口，应记缺测。"),
        {**record_action("ring", "单次响铃事件", "若具备入口和喇叭，只触发一次响铃，观察实际出声和持续时间。"
                         "回到同一状态并等 10 秒，再确认。"), "can_skip": True},
    ]
    for voltage, suffix in ((3900, ""), (3700, ""), (4150, ""), (3900, "-return")):
        key = f"voltage-{voltage}{suffix}"
        steps += [operator_step(f"{key}-ready", "改变或核对源表设定值",
                                f"确认普通黑屏、BLE 断开，无 AOD、手表 USB 和电池。下一步将保持接线和串口，"
                                f"设定 {voltage / 1000:.2f} V。若发生复位或掉电，取消并记录。", "black"),
                  {"id": f"{key}-set", "kind": "voltage", "title": f"源表设定 {voltage} mV", "mV": voltage},
                  {"id": f"{key}-settle", "kind": "settle", "title": "稳定 60 秒", "seconds": 60,
                   "min_mA": RUNNING_FLOOR_MA, "max_mA": 3.0, "timeout_s": 600},
                  {"id": key, "kind": "capture", "title": f"{voltage} mV 普通黑屏 6 分钟", "seconds": 360}]
    return steps


def cn3_branch(name):
    branch = name.removeprefix("cn3-")
    steps = [operator_step("ready", "核对断电改线", f"确认断电改接官方 CN3 {branch}，只拔这一组帽。"
                           f"PPK2 由程序切到电流表模式并打开直通，VIN 接 {branch.split('-')[0]}，VOUT 接 {branch.split('-')[1]}，共地。禁止手表 USB。"
                           "确认单次冷启动的电流符合仪器限值、外部供电仍关闭。"),
             {**record_action("external-cold", "外部电源冷启动", "打开外部供电一次，确认正常启动且同一基线版本。"
                              "确认前请让手表留在亮屏，异常立刻断开外部供电并取消。"), "external_start": True},
             *black_steps("branch-black", f"CN3 {branch} 黑屏", BLACK, expected=(0, 3)),
             operator_step("external-off", "外部供电关闭", "关闭外部供电再确认。随后释放 PPK2，断电恢复原跳帽。")]
    return {"name": name, "meter_mode": "ampere", "voltage_mV": 3300 if branch == "11-12" else DEFAULT_MV,
            "allow_mode_change": True, "steps": steps}


def validate_plan(plan, *, scale=1.0):
    if not isinstance(plan, dict) or not isinstance(plan.get("steps"), list) or not plan["steps"]:
        raise ValueError("Plan needs a non-empty steps list")
    voltage = plan.get("voltage_mV", DEFAULT_MV)
    if type(voltage) is not int or not MIN_MV <= voltage <= HARD_LIMIT_MV:
        raise ValueError(f"voltage_mV must be an integer {MIN_MV}..{HARD_LIMIT_MV}")
    safety = dict(DEFAULT_SAFETY, **plan.get("safety", {}))
    if not (0 < safety["max_current_mA"] <= 400 and 0 < safety["max_over_ms"] <= 100 and 0.5 <= safety["stall_s"] <= 2):
        raise ValueError("Safety limits out of range")
    meter_mode = plan.get("meter_mode", "source")
    if meter_mode not in ("source", "ampere"):
        raise ValueError("meter_mode must be source or ampere")
    if meter_mode == "ampere" and plan.get("allow_voltage_change"):
        raise ValueError("Ampere Meter may not change PPK2 voltage")
    normalized = {"name": str(plan.get("name", "plan")), "meter_mode": meter_mode, "description": plan.get("description", ""),
                  "voltage_mV": voltage, "allow_voltage_change": plan.get("allow_voltage_change") is True,
                  "allow_mode_change": plan.get("allow_mode_change") is True, "safety": safety,
                  "scale": scale, "steps": []}
    seen = set()
    action_seen = False
    for raw in plan["steps"]:
        step = dict(raw)
        if not STEP_ID.fullmatch(str(step.get("id", ""))) or step["id"] in seen or step["id"] == "finish":
            raise ValueError(f"Bad or duplicate step id: {step.get('id')!r}")
        seen.add(step["id"])
        step.setdefault("title", step["id"])
        kind = step.get("kind")
        for flag in ("cold_start", "external_start", "can_skip"):
            if flag in step and (kind != "capture" or type(step[flag]) is not bool):
                raise ValueError(f"{step['id']}: {flag} must be a capture boolean")
        if kind == "prompt":
            step.setdefault("timeout_s", PROMPT_MIN_S)
            if not step.get("message") or not PROMPT_MIN_S <= step["timeout_s"] <= PROMPT_MAX_S:
                raise ValueError(f"{step['id']}: prompt needs a message and {PROMPT_MIN_S}..{PROMPT_MAX_S} s timeout")
        elif kind == "settle":
            if not 0 < step.get("seconds", 0) <= 600 or not 0 < step.get("timeout_s", 0) <= 3600:
                raise ValueError(f"{step['id']}: settle needs seconds 1..600 and timeout_s 1..3600")
            if step.get("min_mA") is None and step.get("max_mA") is None:
                raise ValueError(f"{step['id']}: settle needs min_mA or max_mA")
            step["bins"] = max(1, math.ceil(step["seconds"] * scale))
            step["timeout_s"] = max(5.0, step["timeout_s"] * scale) if scale != 1 else step["timeout_s"]
        elif kind == "capture":
            # 3000 s keeps session.raw (6 B x 100 kS/s) below the 2 GiB zip64 threshold.
            if not 0 < step.get("seconds", 0) <= 3000:
                raise ValueError(f"{step['id']}: capture seconds must be 0..3000")
            step["samples"] = max(1, round(step["seconds"] * scale * ps.RATE))
            if step.get("cold_start"):
                if (meter_mode != "source" or action_seen or "message" in step or step["samples"] <= COLD_START_PRETRIGGER
                        or normalized["allow_mode_change"] or normalized["allow_voltage_change"]):
                    raise ValueError(f"{step['id']}: cold start requires the first device action, pretrigger room "
                                     "and fixed mode and voltage")
            if step.get("external_start") and (meter_mode != "ampere" or action_seen or "message" not in step):
                raise ValueError("External startup requires the first action to be a prompted Ampere Meter capture")
            if step.get("can_skip") and ("message" not in step or step.get("external_start")):
                raise ValueError("Only prompted event captures may be skipped")
            if "message" in step:
                timeout = step.setdefault("timeout_s", PROMPT_MIN_S)
                if not step["message"] or not PROMPT_MIN_S <= timeout <= PROMPT_MAX_S or step["seconds"] < timeout + 15:
                    raise ValueError(f"{step['id']}: prompted capture needs a 600..900 s timeout and 15 s sample headroom")
                step["samples"] = round(step["seconds"] * ps.RATE)
            expect = step.get("expect_mean_mA")
            if expect is not None and not (len(expect) == 2 and 0 <= expect[0] < expect[1]):
                raise ValueError(f"{step['id']}: expect_mean_mA must be [low, high]")
        elif kind == "power":
            if meter_mode != "source" or step.get("state") not in ("on", "off"):
                raise ValueError(f"{step['id']}: power state must be on/off")
        elif kind == "voltage":
            if (meter_mode != "source" or not action_seen or type(step.get("mV")) is not int
                    or step["mV"] not in (3700, 3900, 4150)):
                raise ValueError("Live voltage step requires an active Source Meter at a supported setpoint")
        else:
            raise ValueError(f"{step['id']}: unknown kind {kind!r}")
        action_seen |= kind != "prompt"
        normalized["steps"].append(step)
    return normalized


# ---------------------------------------------------------------- devices

def select_ppk2_port(ports, serial_number, port=None):
    matches = [candidate for candidate in ports
               if (candidate.serial_number or "").upper() == serial_number.upper()
               and (candidate.vid, candidate.pid) == PPK2_USB]
    data_ports = [candidate for candidate in matches if CDC_DATA_LOCATION.search(candidate.location or "")]
    eligible = data_ports or [candidate for candidate in matches
                              if not CDC_AUX_LOCATION.search(candidate.location or "")]
    if port:
        eligible = [candidate for candidate in eligible if candidate.device.upper() == port.upper()]
    if len(eligible) != 1:
        target = f" on {port}" if port else ""
        raise DeviceLost(f"Expected one PPK2 data port for {serial_number}{target}; "
                         f"enumerated {[(p.device, p.location) for p in matches]}")
    return eligible[0]


class Ppk2Device:
    """Thin wrapper over IRNAS ppk2-api 0.9.2; writes go straight to its serial port
    so that a failed write raises instead of being logged and ignored."""

    def __init__(self, serial_number, port=None):
        import ppk2_api.ppk2_api as api_module
        from serial.tools import list_ports

        self.api_version = version("ppk2-api")
        if self.api_version != "0.9.2":
            raise RuntimeError(f"Expected ppk2-api 0.9.2, found {self.api_version}")

        info = select_ppk2_port(list_ports.comports(), serial_number, port)
        self.info = {"port": info.device, "serial_number": info.serial_number, "hwid": info.hwid,
                     "location": info.location, "description": info.description}
        self.module = api_module
        self.commands = api_module.PPK2_Command
        try:
            self.api = api_module.PPK2_API(info.device, timeout=1, write_timeout=1)
        except Exception as error:
            raise DeviceLost(f"Cannot open {info.device}; close Power Profiler or deselect the device first: {error}")
        try:
            if hasattr(self.api.ser, "set_buffer_size"):  # Windows: default 4 KiB is ~10 ms of PPK2 data
                self.api.ser.set_buffer_size(rx_size=4 * 1024 * 1024, tx_size=4096)
        except Exception:
            self.api.ser.close()
            raise

    def describe(self):
        return dict(self.info, ppk2_api_version=self.api_version, ppk2_api=file_record(Path(self.module.__file__)))

    def _write(self, *values):
        if self.api.ser.write(bytes(values)) != len(values):
            raise OSError("Incomplete PPK2 command write")

    def metadata(self):
        self._write(self.commands.AVERAGE_STOP)
        time.sleep(.3)
        self.api.ser.reset_input_buffer()
        self._write(self.commands.GET_META_DATA)
        text = b""
        deadline = time.monotonic() + 3
        while b"END" not in text and time.monotonic() < deadline:
            text += self.api.ser.read(max(1, self.api.ser.in_waiting))
        return text.decode("utf-8", errors="replace")

    def set_voltage(self, mV):
        if not MIN_MV <= mV <= HARD_LIMIT_MV:
            raise SafetyStop(f"Refusing voltage {mV} mV")
        self._write(self.commands.REGULATOR_SET, *self.api._convert_source_voltage(mV))

    def use_source_meter(self):
        self._write(self.commands.SET_POWER_MODE, 2)

    def use_ampere_meter(self):
        self._write(self.commands.SET_POWER_MODE, 1)

    def power(self, on):
        self._write(self.commands.DEVICE_RUNNING_SET, 1 if on else 0)

    def start(self, vdd):
        self.api.current_vdd = vdd
        self._write(self.commands.AVERAGE_START)

    def read(self):
        return self.api.ser.read(min(self.api.ser.in_waiting, 64 * 1024))

    def stop(self):
        self._write(self.commands.AVERAGE_STOP)

    def close(self):
        self.api.ser.close()


def encode_word(current_uA, counter, logic=0):
    """Inverse of the default-modifier conversion; used by the simulator only."""
    amps = max(current_uA, 0) / 1e6
    plain = (-1 + math.sqrt(1 + 4 * amps)) / 2  # adc = plain * (plain + 1) with gs=gi=1
    for measurement_range, resistance in enumerate(ps.DEFAULT_MODIFIERS["r"]):
        adc = round(plain / (4 * ps.ADC_MULT / resistance))
        if adc <= 0x3fff or measurement_range == 4:
            break
    return (min(adc, 0x3fff) | measurement_range << 14 | (counter & 0x3f) << 18 | (logic & 0xff) << 24)


class SimulatedWatch:
    """Watch current model for simulation: lit, black after a natural timeout, or overcurrent."""

    def __init__(self, timeout_s=.5):
        self.scene = "lit"
        self.changed = 0.0
        self.timeout_s = timeout_s

    def set_scene(self, scene, now):
        self.scene, self.changed = scene, now

    def current(self, t):
        if self.scene == "overcurrent":
            return 500_000.0
        if self.scene == "hibernate":
            return 12.0
        if self.scene == "aod":
            return 2000.0
        if t - self.changed > self.timeout_s:
            if self.scene == "black":
                return 20_000.0 if (t % .1) < .0002 else 620.0
            if self.scene == "endurance":
                return 445.0
        return 40_000.0 if (t % .033) < .001 else 12_700.0


class FakePpk2:
    """Real-time PPK2 stand-in for simulation and tests; records every command."""

    def __init__(self, watch=None, *, vdd=3900, mode=SOURCE_METER, output_on=True, drop=None,
                 disconnect_after_s=None, fail_power=False):
        self.watch = watch or SimulatedWatch()
        self.vdd, self.mode = vdd, mode
        self.drop = drop  # (sample_index, words)
        self.disconnect_after_s = disconnect_after_s
        self.fail_power = fail_power
        self.output_on = output_on
        self.passthrough = False
        self.commands = []
        self.running = False
        self.produced = 0
        self.counter = 0
        self.started = None
        self.cache = {}

    def describe(self):
        return {"port": "SIMULATED", "serial_number": "SIMULATED"}

    def metadata(self):
        self.commands.append(("metadata",))
        return ("Calibrated: 0\nR0: 1031.64\nR1: 101.65\nR2: 10.15\nR3: 0.94\nR4: 0.043\n"
                f"GS0: 0\nGI0: 1\nUG0: 1\nHW: 1\nmode: {self.mode}\nvdd: {self.vdd}\nIA: 1\nEND\n")

    def set_voltage(self, mV):
        self.commands.append(("voltage", mV))
        self.vdd = mV

    def use_source_meter(self):
        self.commands.append(("mode", 2))
        self.mode = 2

    def use_ampere_meter(self):
        self.commands.append(("mode", 1))
        self.mode = 1

    def power(self, on):
        self.commands.append(("power", on))
        if self.fail_power:
            raise OSError("simulated write failure")
        if self.mode == AMPERE_METER:
            self.passthrough = on  # output_on models the external supply in Ampere Meter mode.
        else:
            self.output_on = on

    def start(self, vdd):
        self.commands.append(("start", vdd))
        self.running = True
        self.started = time.monotonic()

    def stop(self):
        self.commands.append(("stop",))
        self.running = False

    def close(self):
        self.commands.append(("close",))

    def read(self):
        if not self.running:
            return b""
        now = time.monotonic() - self.started
        if self.disconnect_after_s is not None and now > self.disconnect_after_s:
            raise OSError("simulated USB disconnect")
        due = min(int(now * ps.RATE) - self.produced, 20_000)
        if due <= 0:
            return b""
        words = []
        for index in range(self.produced, self.produced + due):
            if self.drop and index == self.drop[0]:
                self.counter += self.drop[1]
            live = self.output_on and (self.mode != AMPERE_METER or self.passthrough)
            value = round(self.watch.current(index / ps.RATE), 1) if live else 0.0
            word = self.cache.get(value)
            if word is None:
                word = self.cache[value] = encode_word(value, 0)
            words.append(word | (self.counter & 0x3f) << 18)
            self.counter += 1
        self.produced += due
        return array("I", words).tobytes()


# ---------------------------------------------------------------- capture engine

class RawSink:
    """Raw USB blocks of one window, flushed before the block is decoded."""

    def __init__(self, directory):
        self.raw = (directory / "raw-usb.bin").open("xb")
        try:
            self.index_stream = (directory / "chunks.csv").open("x", encoding="utf-8", newline="")
        except Exception:
            self.raw.close()
            raise
        self.index = csv.writer(self.index_stream)
        self.index.writerow(("seq", "host_wall_ns", "host_monotonic_ns", "bytes", "raw_offset"))
        self.offset = 0
        self.chunks = 0
        self.closed = False

    def write(self, seq, wall, mono, data):
        self.raw.write(data)
        self.raw.flush()
        self.index.writerow((seq, wall, mono, len(data), self.offset))
        self.index_stream.flush()
        self.offset += len(data)
        self.chunks += 1

    def close(self):
        if not self.closed:
            self.closed = True
            self.raw.close()
            self.index_stream.close()


class Window:
    def __init__(self, directory, step):
        self.directory = directory
        directory.mkdir(parents=True, exist_ok=False)
        self.step = step
        self.target = step["samples"]
        self.raw = RawSink(directory)
        self.writer = None
        self.started = False
        self.chunk_bytes = []
        self.chunk_mono = []
        self.trailing = 0
        self.decoded_after_first = 0
        self.processed_chunks = 0

    @property
    def samples(self):
        return self.writer.samples if self.writer else 0

    @property
    def full(self):
        return self.started and self.writer.samples >= self.target

    def begin(self, state, position, seq, wall, chunk_bytes):
        self.started = True
        self.initial_state = state
        self.position = position
        self.first_seq = seq
        self.first_wall = wall
        start_ms = wall / 1e6 - (chunk_bytes // 4) / ps.RATE * 1000
        self.writer = ps.SessionWriter(self.directory / ".work", start_ms)

    def add(self, values, logic, seq, wall, mono, chunk_bytes):
        if self.chunk_bytes:
            self.decoded_after_first += len(values)
        need = self.target - self.writer.samples
        take = min(need, len(values))
        if take:
            self.writer.add(values[:take], logic[:take])
        self.trailing += len(values) - take
        self.chunk_bytes.append(chunk_bytes)
        self.chunk_mono.append(mono)
        self.last_seq, self.last_wall = seq, wall


class Engine:
    def __init__(self, device, journal, out, safety, console):
        self.device = device
        self.journal = journal
        self.console = console
        self.limit_uA = safety["max_current_mA"] * 1000
        self.limit_samples = int(safety["max_over_ms"] * ps.RATE / 1000)
        self.stall_s = safety["stall_s"]
        self.queue = queue.Queue()
        self.sink = None
        self.sink_lock = threading.Lock()
        self.reader_stop = threading.Event()
        self.reader = None
        self.decoder = None
        self.position = 0
        self.window = None
        self.last_receive = None
        self.over_run = 0
        self.longest_over_run = 0
        self.over_samples = 0
        self.events_seen = 0
        self.phase = ""
        self.bin_count = 0
        self.bin_sum = 0.0
        self.bin_max = -math.inf
        self.bin_min = math.inf
        self.bin_index = 0
        self.last_bin_mean = None
        self.bin_listener = None
        self.monitor_stream = (out / "monitor.csv").open("x", encoding="utf-8", newline="")
        self.monitor = csv.writer(self.monitor_stream)
        self.monitor.writerow(("second", "mean_mA", "max_mA", "min_mA", "samples", "step", "window"))
        self.chunks = 0
        self.bytes = 0

    def start(self, modifiers, vdd):
        self.decoder = ps.Decoder(modifiers, vdd)
        self.device.start(vdd)
        self.last_receive = time.monotonic()
        self.reader = threading.Thread(target=self._read, name="ppk2-reader", daemon=True)
        self.reader.start()

    def _read(self):
        seq = 0
        while not self.reader_stop.is_set():
            try:
                data = self.device.read()
            except Exception as error:  # USB removal, port error
                self.queue.put(("lost", error))
                return
            if not data:
                self.reader_stop.wait(.003)
                continue
            wall, mono = time.time_ns(), time.monotonic_ns()
            self.last_receive = mono / 1e9
            try:
                with self.sink_lock:
                    sink = self.sink
                    if sink is not None:
                        sink.write(seq, wall, mono, data)  # raw first
            except Exception as error:
                self.queue.put(("host", error))
                return
            self.queue.put(("data", seq, wall, mono, data, sink))
            seq += 1

    def stop(self):
        self.reader_stop.set()
        if self.reader:
            self.reader.join(3)
        with self.sink_lock:
            if self.sink is not None:
                self.sink.close()
                self.sink = None
        self.monitor_stream.close()

    def pump(self, budget=.05):
        deadline = time.monotonic() + budget
        while (remaining := deadline - time.monotonic()) > 0:
            try:
                item = self.queue.get(timeout=remaining)
            except queue.Empty:
                break
            if item[0] == "lost":
                raise DeviceLost(f"PPK2 read failed: {item[1]!r}")
            if item[0] == "host":
                raise RuntimeError(f"Raw evidence write failed: {item[1]!r}")
            self._data(*item[1:])
        if time.monotonic() - self.last_receive > self.stall_s:
            raise DeviceLost(f"No PPK2 data for more than {self.stall_s} s")

    def _data(self, seq, wall, mono, data, sink):
        if time.monotonic() - mono / 1e9 > self.stall_s:
            raise DeviceLost("Host fell behind PPK2 stream; safety monitor is stale")
        self.chunks += 1
        self.bytes += len(data)
        window = self.window
        mine = window is not None and sink is window.raw
        if mine and not window.started:
            self.decoder.events.clear()
            self.events_seen = 0
            window.begin(self.decoder.snapshot(), self.position, seq, wall, len(data))
        values, logic = self.decoder.feed(data, self.position)
        if len(self.decoder.events) > self.events_seen:
            for event in self.decoder.events[self.events_seen:]:
                fields = {key: value for key, value in event.items() if key != "kind"}
                self.journal.event("decoder_anomaly", anomaly=event["kind"], **fields)
            self.events_seen = len(self.decoder.events)
        if mine and not window.full:
            window.add(values, logic, seq, wall, mono, len(data))
        elif mine:
            window.trailing += len(values)
        if mine:
            window.processed_chunks += 1
        self._safety(values)
        self._bins(values)
        self.position += len(values)

    def _safety(self, values):
        if not values or (not self.over_run and max(values) <= self.limit_uA):
            return
        for value in values:
            if value > self.limit_uA:
                self.over_run += 1
                self.over_samples += 1
                if self.over_run > self.longest_over_run:
                    self.longest_over_run = self.over_run
                if self.over_run > self.limit_samples:
                    raise SafetyStop(f"Current above {self.limit_uA / 1000:g} mA for more than "
                                     f"{self.limit_samples / ps.RATE * 1000:g} ms")
            else:
                self.over_run = 0

    def _bins(self, values):
        index, total = 0, len(values)
        while index < total:
            part = values[index:index + ps.RATE - self.bin_count]
            self.bin_sum += math.fsum(part)
            self.bin_max = max(self.bin_max, max(part))
            self.bin_min = min(self.bin_min, min(part))
            self.bin_count += len(part)
            index += len(part)
            if self.bin_count == ps.RATE:
                mean = self.bin_sum / ps.RATE / 1000
                window = self.window.step["id"] if self.window and self.window.started and not self.window.full else ""
                self.monitor.writerow((self.bin_index, f"{mean:.6f}", f"{self.bin_max / 1000:.6f}",
                                       f"{self.bin_min / 1000:.6f}", self.bin_count, self.phase, window))
                self.monitor_stream.flush()
                self.last_bin_mean = mean
                self.bin_index += 1
                self.bin_count, self.bin_sum, self.bin_max, self.bin_min = 0, 0.0, -math.inf, math.inf
                if self.bin_listener:
                    self.bin_listener(mean)
                self._live()

    def _live(self):
        text = f"PPK2 实时 1 秒均值 {self.last_bin_mean:.3f} mA"
        if self.window and self.window.started:
            stats = self.window.writer.stats
            if stats.samples:
                text += (f" · {self.window.step['title']} {stats.samples / ps.RATE:.0f} 秒"
                         f" · 本窗均值 {stats.sum / stats.samples / 1000:.3f} mA · 峰值 {stats.maximum / 1000:.1f} mA")
        self.console.set_live(text)

    def open_window(self, directory, step):
        self.window = Window(directory, step)
        with self.sink_lock:
            self.sink = self.window.raw
        return self.window

    def detach_window(self):
        window, self.window = self.window, None
        with self.sink_lock:
            self.sink = None
            if window is not None:
                window.raw.close()
        return window


def window_summary(window, engine, archive, reason=None):
    stats = window.writer.stats.summary() if window.writer else {"sample_count": 0}
    decoder = engine.decoder
    begin = getattr(window, "position", None)
    events = []
    if begin is not None:
        end = begin + window.samples
        events = [dict(e, position=e["position"] - begin) for e in decoder.events if begin <= e["position"] < end]
    missing = sum(e.get("inferred_missing", 1) for e in events)
    gaps = sum(e["kind"] == "counter_gap" for e in events)
    range_errors = sum(e["kind"] == "range_error" for e in events)
    reasons = [reason] if reason else []
    if window.samples != window.target:
        reasons.append("incomplete")
    if gaps:
        reasons.append("counter_gap")
    if range_errors:
        reasons.append("range_error")
    host = {}
    if window.chunk_mono:
        host = {"first_chunk_wall": iso(window.first_wall), "last_chunk_wall": iso(window.last_wall)}
    if len(window.chunk_mono) > 1:
        host_elapsed = (window.chunk_mono[-1] - window.chunk_mono[0]) / 1e9
        sample_elapsed = window.decoded_after_first / ps.RATE
        deviation = host_elapsed - sample_elapsed
        tolerance = .1 + 200e-6 * sample_elapsed
        host.update(host_elapsed_s=host_elapsed, decoded_elapsed_s=sample_elapsed,
                    clock_deviation_s=deviation, clock_tolerance_s=tolerance)
        if abs(deviation) > tolerance:
            reasons.append("clock_mismatch")
    if window.started:
        host.update(start_system_time_ms=window.writer.start_system_time_ms,
                    start_time_basis="首个 USB 块的主机接收时刻减去该块样本时长，未计 USB 延迟")
    sizes = window.chunk_bytes
    usb = {"chunks_in_window": len(sizes), "bytes_in_window": sum(sizes),
           "min_chunk_bytes": min(sizes, default=0), "max_chunk_bytes": max(sizes, default=0),
           "mean_chunk_bytes": sum(sizes) / len(sizes) if sizes else 0,
           "max_chunk_gap_ms": max((b - a for a, b in zip(window.chunk_mono, window.chunk_mono[1:])), default=0) / 1e6,
           "unaligned_chunks": sum(size % 4 != 0 for size in sizes),
           "raw_file_chunks": window.raw.chunks, "raw_file_bytes": window.raw.offset,
           "trailing_samples_not_in_window": window.trailing}
    step = window.step
    condition = None
    expect = step.get("expect_mean_mA")
    if expect and stats.get("sample_count"):
        condition = {"expect_mean_mA": expect, "passed": expect[0] <= stats["mean_mA"] <= expect[1]}
        if not condition["passed"]:
            reasons.append("condition")
    files = {"raw_usb": file_record(window.directory / "raw-usb.bin"),
             "chunks_csv": file_record(window.directory / "chunks.csv")}
    if archive:
        files["ppk2"] = archive
    return {"window": step["id"], "title": step["title"], "target_samples": window.target,
            "valid": not reasons, "invalid_reasons": reasons,
            "stats": dict(stats, missing_samples=missing, counter_gaps=gaps, range_errors=range_errors),
            "condition": condition, "host": host, "usb": usb, "events": events,
            "decoder": {"initial_state": getattr(window, "initial_state", None), "vdd_mV": decoder.vdd_mV,
                        "modifiers": decoder.modifiers, "spike_filter": ps.SPIKE_FILTER,
                        "first_sample_position": begin,
                        "conversion": "Power Profiler 4.4.1 serialDevice.getAdcResult + 0.2 uA capping"},
            "files": files}


def replay_window(directory):
    """Re-decode raw-usb.bin with the recorded decoder state; compare to the archive."""
    directory = Path(directory)
    summary = json.loads((directory / "summary.json").read_text(encoding="utf-8"))
    info = summary["decoder"]
    decoder = ps.Decoder(info["modifiers"], info["vdd_mV"], info["initial_state"])
    target = summary["stats"]["sample_count"]
    digest = hashlib.sha256()
    produced = 0
    with (directory / "chunks.csv").open(encoding="utf-8", newline="") as stream, (directory / "raw-usb.bin").open("rb") as raw:
        for row in csv.DictReader(stream):
            if produced >= target:
                break
            offset, size = int(row["raw_offset"]), int(row["bytes"])
            if raw.tell() != offset:
                raise ValueError("Raw USB offsets are not contiguous")
            block = raw.read(size)
            if len(block) != size:
                raise ValueError("Raw USB block is truncated")
            values, logic = decoder.feed(block)
            take = min(len(values), target - produced)
            digest.update(ps.pack_frames(values[:take], logic[:take]))
            produced += take
    expected = summary["files"].get("ppk2", {}).get("session_sha256")
    return {"samples": produced, "session_sha256": digest.hexdigest(), "expected_sha256": expected,
            "match": produced == target and digest.hexdigest() == expected}


# ---------------------------------------------------------------- operator flow

class Runner:
    def __init__(self, plan, out, *, device_factory, simulate, authorized=None, page_port=OPERATOR_PORT,
                 linger_s=120, binding_extra=None):
        self.plan = plan
        self.out = Path(out)
        self.device_factory = device_factory
        self.simulate = simulate
        self.page_port = page_port
        self.linger_s = linger_s
        binding = {"simulation": simulate, "plan": plan, "tool": file_record(Path(__file__).resolve()),
                   "session_module": file_record(Path(ps.__file__).resolve()), "python": sys.version}
        if authorized:
            binding["authorization"] = authorized
        binding.update(binding_extra or {})
        self.journal = Journal(self.out, binding=binding, mode="ppk2-capture")
        self.device = None
        self.engine = None
        self.ampere = self.plan["meter_mode"] == "ampere"
        self.output_state = "external" if self.ampere else "assumed_on"
        self.scene = None
        self.windows = []
        self.archive_task = None
        self.report = {"simulation": simulate, "plan": plan["name"], "windows": self.windows}

    def run(self):
        phases = [(step["id"], step["title"]) for step in self.plan["steps"]] + [("finish", "结束采集")]
        mode = "PPK2 脚本采集" + (" · 模拟" if self.simulate else "")
        with Console(self.journal, phases, port=self.page_port, mode=mode) as console:
            self.console = console
            print(console.url, flush=True)
            outcome, message = self._execute()
            self.report.update(output_state=self.output_state, outcome=console.seal(outcome), detail=message)
            if self.engine:
                self.report["session"] = {
                    "chunks": self.engine.chunks, "bytes": self.engine.bytes, "samples": self.engine.position,
                    "decoder_missing_samples": self.engine.decoder.missing if self.engine.decoder else None,
                    "safety": {"over_threshold_samples": self.engine.over_samples,
                               "longest_over_run_samples": self.engine.longest_over_run}}
            write_json(self.out / "result.json", self.report)
            console.finish(outcome, message)
            print(message, flush=True)
            self.journal.event("finished", outcome=self.report["outcome"], output_state=self.output_state)
            if self.linger_s:
                print(f"结果页保留 {self.linger_s} 秒，按 Ctrl+C 可提前关闭。", flush=True)
                try:
                    console.final_seen.wait(self.linger_s)
                    time.sleep(1)
                except KeyboardInterrupt:
                    pass
        return 0 if self.report["outcome"] == "passed" else 1

    def _execute(self):
        console = self.console
        try:
            for step in self.plan["steps"]:
                if self.engine is None and step["kind"] != "prompt":
                    self._connect()
                getattr(self, "_" + step["kind"])(step)
            self._finish_choice()
            return "passed", self._summary_line("计划完成")
        except SafetyStop as error:
            self._emergency_off(str(error))
            return "error", f"安全停止：{error}。{self._output_text()}"
        except DeviceLost as error:
            self.report["power_continuity_lost"] = True
            self._emergency_off(str(error), "device_lost")
            return "error", f"设备断开或无数据，按供电中断停止：{error}。{self._output_text()}"
        except Cancelled:
            self._salvage("cancelled")
            return "cancelled", f"操作者已取消。{self._output_text()}"
        except TimeoutError as error:
            self._salvage("timeout")
            return "timeout", f"超时停止：{error}。{self._output_text()}"
        except KeyboardInterrupt:
            self._salvage("interrupted")
            return "cancelled", f"主机终止。{self._output_text()}"
        except Exception as error:
            self._salvage("error")
            self.report["error"] = repr(error)
            return "error", f"停止：{error}。{self._output_text()}"
        finally:
            if self.engine:
                self.engine.stop()
                if self.device:
                    try:
                        self.device.stop()
                    except Exception as error:
                        self.journal.event("stop_measuring_failed", error=repr(error))
            if self.device:
                try:
                    self.device.close()
                except Exception:
                    pass
            if self.archive_task:
                worker, result = self.archive_task
                worker.join()
                if "summary" in result:
                    self._record_window(result["summary"])
                else:
                    self.journal.event("archive_failed", error=repr(result.get("error")))
            console.set_live("")

    def _summary_line(self, prefix):
        valid = sum(w["valid"] for w in self.windows)
        return f"{prefix}：{len(self.windows)} 个窗口，{valid} 个有效。{self._output_text()}"

    def _output_text(self):
        return {"external": "请现场确认外部供电已关闭。",
                "external_stop_required": "请立即断开外部供电，核对接线与负载。",
                "assumed_on": "脚本未切换源表输出。", "on_sent": "已按计划发送开启输出。",
                "off_sent": "已发送关闭源表输出。", "off_by_operator": "已按操作者选择发送关闭输出命令。",
                "off_by_safety": "已发送关闭源表输出。",
                "off_failed": "关闭输出命令未能发送，请在现场确认 PPK2 输出状态。"}[self.output_state]

    def _pump(self):
        return self.engine.pump if self.engine else None

    # -- device lifecycle
    def _connect(self):
        self.console.announce("正在连接 PPK2、核对模式和电压并启动采集监测。")
        self.device = self.device_factory()
        if self.simulate and self.scene:
            self.device.watch.set_scene(self.scene, 0.0)
        self.report["device"] = self.device.describe()
        text = self.device.metadata()
        (self.out / "metadata.txt").write_text(text, encoding="utf-8")
        meta = ps.parse_metadata(text)
        vdd, mode = meta["vdd"], meta["mode"]
        self.report["metadata"] = {"vdd_mV": vdd, "mode": mode, "hw": meta.get("hw"), "calibrated": meta.get("calibrated")}
        self.journal.event("metadata", vdd=vdd, mode=mode)
        target = self.plan["voltage_mV"]
        if self.ampere:
            if mode != AMPERE_METER:
                if not self.plan["allow_mode_change"]:
                    raise RuntimeError("需预先设为电流表模式，程序保持现场设置")
                self.device.use_ampere_meter()
                self.journal.event("mode_set", mode=AMPERE_METER)
            # The PPK2 forwards VIN to VOUT only with DUT power on; the ready prompt has the external supply off.
            self.device.power(True)
            self.journal.event("passthrough", on=True)
            vdd = target  # Nominal rail voltage for decode, never a measured VIN.
        else:
            if vdd > HARD_LIMIT_MV:
                raise SafetyStop(f"PPK2 voltage setting {vdd} mV exceeds {HARD_LIMIT_MV} mV")
            if vdd != target and not self.plan["allow_voltage_change"]:
                raise RuntimeError(f"PPK2 当前电压 {vdd:g} mV 与计划 {target} mV 不符，保持现场设置")
            if mode != SOURCE_METER:
                if not self.plan["allow_mode_change"]:
                    raise RuntimeError(f"PPK2 当前模式 {mode:g}，需预先设为源表模式")
                self.device.use_source_meter()
                self.journal.event("mode_set", mode=SOURCE_METER)
            if vdd != target:
                self.device.set_voltage(target)
                self.journal.event("voltage_set", mV=target)
                vdd = target
        self.report["metadata"]["decode_voltage_mV"] = vdd
        modifiers, gains_reset = ps.modifiers_from_metadata(meta)
        self.report["metadata"]["user_gains_reset_host_side"] = gains_reset
        self.engine = Engine(self.device, self.journal, self.out, self.plan["safety"], self.console)
        self.engine.start(modifiers, vdd)
        self.journal.event("measuring_started", vdd=vdd)
        deadline = time.monotonic() + 5
        while self.engine.last_bin_mean is None:
            self.engine.pump()
            if time.monotonic() > deadline:
                raise DeviceLost("No complete second of data after start")
        first_action = next(step for step in self.plan["steps"] if step["kind"] != "prompt")
        if (self.engine.last_bin_mean < RUNNING_FLOOR_MA and first_action["kind"] != "power"
                and not (first_action.get("cold_start") or first_action.get("external_start"))):
            raise RuntimeError(f"首秒均值 {self.engine.last_bin_mean:.4f} mA，源表输出可能未开或手表未运行；"
                               "程序不会自动开启输出")

    def _emergency_off(self, reason, label="safety"):
        if self.ampere:
            self.output_state = "external_stop_required"
        elif self.device is not None:
            try:
                self.device.power(False)
                self.output_state = "off_by_safety"
            except Exception as error:
                self.output_state = "off_failed"
                self.journal.event("power_off_failed", error=repr(error))
        else:
            self.output_state = "off_failed"
        self.journal.event("safety_stop", reason=reason, label=label, output_state=self.output_state)
        self._salvage(label)

    # -- steps
    def _prompt(self, step):
        console = self.console
        console.announce("")
        console.prompt(step["id"], step["message"], step["timeout_s"], pump=self._pump())
        if self.simulate and step.get("simulate_scene"):
            self.scene = step["simulate_scene"]
            if self.device is not None:
                self.device.watch.set_scene(self.scene, self.device.produced / ps.RATE)
        console.stage(step["id"], "complete")

    def _settle(self, step):
        console, engine = self.console, self.engine
        console.stage(step["id"], "running")
        engine.phase = step["id"]
        low, high = step.get("min_mA"), step.get("max_mA")
        streak = 0
        discard_partial = bool(engine.bin_count)

        def listener(mean):
            nonlocal streak, discard_partial
            if discard_partial:
                discard_partial = False
                return
            ok = (low is None or mean >= low) and (high is None or mean <= high)
            streak = streak + 1 if ok else 0

        engine.bin_listener = listener
        bound = (f"高于 {low:g} mA" if low is not None else "") + (f"低于 {high:g} mA" if high is not None else "")
        deadline = time.monotonic() + step["timeout_s"]
        try:
            while streak < step["bins"]:
                if console.cancelled.is_set():
                    raise Cancelled("Cancelled while settling")
                if time.monotonic() > deadline:
                    raise TimeoutError(f"{step['title']}：{step['timeout_s']:g} 秒内未连续 {step['bins']} 秒{bound}")
                console.announce(f"{step['title']}：已连续 {streak}/{step['bins']} 秒{bound}，"
                                 f"剩余 {max(0, deadline - time.monotonic()):.0f} 秒。请勿触碰手表。")
                engine.pump()
        finally:
            engine.bin_listener = None
        self.journal.event("settled", step=step["id"], bins=step["bins"])
        console.stage(step["id"], "complete")

    def _capture(self, step):
        console, engine = self.console, self.engine
        console.stage(step["id"], "running")
        if step.get("external_start") and engine.last_bin_mean >= RUNNING_FLOOR_MA:
            raise ConditionFailed("外部上电前已有负载电流，请断开外部供电后核对接线")
        if step.get("can_skip"):
            answer = console.prompt(step["id"], "请确认执行器和触发入口具备，或将本事件记为缺测。",
                                    PROMPT_MIN_S, pump=engine.pump, choices=("准备好", "缺测"))
            if answer == "缺测":
                self.journal.event("event_not_measured", step=step["id"])
                console.stage(step["id"], "complete")
                return
        engine.phase = step["id"]
        index = len(self.windows) + 1
        window = engine.open_window(self.out / f"{index:02d}-{step['id']}", step)
        self.journal.event("window_opened", step=step["id"], samples=window.target)
        if step.get("cold_start"):
            self._start_output(window)
        if step.get("message"):
            pretrigger = COLD_START_PRETRIGGER if step.get("external_start") else 1
            while window.samples < pretrigger:
                if console.cancelled.is_set():
                    raise Cancelled("Cancelled before recording")
                engine.pump()
            if step.get("external_start"):
                if window.writer.stats.maximum >= RUNNING_FLOOR_MA * 1000:
                    raise ConditionFailed("外部上电前原流已有负载电流，请断开外部供电后核对接线")
                if self.simulate:
                    self.device.output_on = True
            console.prompt(step["id"], step["message"], step["timeout_s"], pump=engine.pump)
            if step.get("external_start"):
                deadline = time.monotonic() + 5
                while engine.last_bin_mean < RUNNING_FLOOR_MA:
                    if console.cancelled.is_set():
                        raise Cancelled("Cancelled during external startup")
                    if time.monotonic() > deadline or window.full:
                        raise ConditionFailed("未检测到外部上电，请断开外部供电并核对接线")
                    engine.pump()
            # Include the USB blocks that reached the raw sink before the reply.
            with engine.sink_lock:
                engine.sink = None
            while window.raw.chunks > window.processed_chunks:
                engine.pump()
            if window.full:
                raise ConditionFailed("Operator completed prompted capture after sample limit")
            window.target = window.samples
        seconds = window.target / ps.RATE
        deadline = time.monotonic() + seconds * 1.2 + 10
        while not window.full:
            if console.cancelled.is_set():
                raise Cancelled("Cancelled during capture")
            if time.monotonic() > deadline:
                raise DeviceLost("Window did not fill in time")
            notice = f"正在采集 {step['title']}：{window.samples / ps.RATE:.0f}/{seconds:.0f} 秒。请勿触碰手表。"
            if step.get("cold_start"):
                notice += "若看到反复重启，请立即点取消本轮。"
            console.announce(notice)
            engine.pump()
        summary = self._finalize(window)
        if not summary["valid"]:
            raise ConditionFailed(f"{step['title']} 无效，计划停止。均值 {summary['stats']['mean_mA']:.3f} mA，"
                                  f"原因 {', '.join(summary['invalid_reasons'])}")
        if (step.get("cold_start") or step.get("external_start")) and summary["stats"]["mean_mA"] < RUNNING_FLOOR_MA:
            raise ConditionFailed("冷启动窗口未检测到运行电流，程序停止")
        console.stage(step["id"], "complete")

    def _start_output(self, window):
        engine = self.engine
        if engine.last_bin_mean >= RUNNING_FLOOR_MA:
            raise ConditionFailed("上电前已有负载电流，程序停止")
        deadline = time.monotonic() + 5
        while window.samples < COLD_START_PRETRIGGER:
            if self.console.cancelled.is_set():
                raise Cancelled("上电前取消")
            if time.monotonic() > deadline:
                raise DeviceLost("上电前未取得冷启动预触发流")
            engine.pump()
        if self.console.cancelled.is_set():
            raise Cancelled("上电前取消")
        if window.full:
            raise ConditionFailed("冷启动窗口在开启输出前已填满，程序停止")
        if window.writer.stats.maximum >= RUNNING_FLOOR_MA * 1000:
            raise ConditionFailed("上电前原流已有负载电流，程序停止")
        self.journal.event("cold_start_command", step=window.step["id"],
                           samples_before_command=window.samples, raw_bytes_before_command=window.raw.offset)
        try:
            self.device.power(True)
        except OSError as error:
            raise DeviceLost(f"冷启动输出命令写入失败：{error}") from error
        self.output_state = "on_sent"
        self.journal.event("power", on=True, step=window.step["id"])

    def _finalize(self, window):
        engine = self.engine
        engine.detach_window()
        result = {}

        def finish():
            try:
                archive = window.writer.finish(window.directory / f"{window.step['id']}.ppk2")
                summary = window_summary(window, engine, archive)
                write_json(window.directory / "summary.json", summary)
                result["summary"] = summary
            except Exception as error:
                result["error"] = error

        self.console.announce(f"正在压缩 {window.step['title']}（安全监视继续）。")
        worker = threading.Thread(target=finish, name="ppk2-archive")
        worker.start()
        self.archive_task = worker, result
        while worker.is_alive():
            engine.pump()
        self.archive_task = None
        if "error" in result:
            raise result["error"]
        summary = result["summary"]
        self._record_window(summary)
        return summary

    def _record_window(self, summary):
        archive = summary["files"].get("ppk2", {})
        self.windows.append({"window": summary["window"], "valid": summary["valid"],
                             "invalid_reasons": summary["invalid_reasons"],
                             "mean_mA": summary["stats"].get("mean_mA"), "max_mA": summary["stats"].get("max_mA"),
                             "samples": summary["stats"]["sample_count"],
                             "directory": Path(summary["files"]["raw_usb"]["path"]).parent.name,
                             "ppk2_sha256": archive.get("sha256")})
        self.journal.event("window_saved", step=summary["window"], valid=summary["valid"],
                           reasons=summary["invalid_reasons"], mean_mA=summary["stats"].get("mean_mA"))

    def _salvage(self, reason):
        engine = self.engine
        if engine is None or engine.window is None:
            return
        window = engine.window
        try:
            if window.writer and window.writer.samples:
                engine.detach_window()
                archive = window.writer.finish(window.directory / f"{window.step['id']}.ppk2")
            else:
                engine.detach_window()
                if window.writer:
                    window.writer.stream.close()
                archive = None
            summary = window_summary(window, engine, archive, reason)
            write_json(window.directory / "summary.json", summary)
            self._record_window(summary)
        except Exception as error:
            self.journal.event("salvage_failed", error=repr(error))

    def _power(self, step):
        on = step["state"] == "on"
        self.console.stage(step["id"], "running")
        self.device.power(on)
        self.output_state = "on_sent" if on else "off_sent"
        self.journal.event("power", on=on, step=step["id"])
        self.console.stage(step["id"], "complete")

    def _voltage(self, step):
        self.engine.phase = step["id"]
        target = step["mV"]
        if self.engine.decoder.vdd_mV != target:
            try:
                self.device.set_voltage(target)
            except OSError as error:
                raise DeviceLost(f"源表设定命令失败：{error}") from error
            self.engine.decoder.set_decode_voltage(target)
            self.journal.event("voltage_set", step=step["id"], mV=target)
        self.console.stage(step["id"], "complete")

    def _finish_choice(self):
        if self.ampere or self.device is None or self.output_state == "off_sent":
            self.console.stage("finish", "complete")
            return
        try:
            answer = self.console.prompt(
                "finish", "采集结束。程序随后释放串口。即使不发关闭命令，释放端口后手表也可能失去供电。"
                "超时默认仅释放串口。", PROMPT_MIN_S, pump=self._pump(), choices=(OUTPUT_KEEP, OUTPUT_OFF))
        except TimeoutError:
            answer = None
        if answer == OUTPUT_OFF:
            self.device.power(False)
            self.output_state = "off_by_operator"
        self.journal.event("output_choice", answer=answer, output_state=self.output_state)
        self.console.stage("finish", "complete")


# ---------------------------------------------------------------- CLI

def load_plan(args):
    if args.plan:
        raw = json.loads(Path(args.plan).read_text(encoding="utf-8"))
    else:
        raw = builtin_plan(args.builtin)
    return validate_plan(raw, scale=args.scale)


def main(argv=None):
    if hasattr(sys.stdout, "reconfigure"):
        sys.stdout.reconfigure(encoding="utf-8")
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    commands = parser.add_subparsers(dest="command", required=True)
    run = commands.add_parser("run", help="execute a capture plan")
    run.add_argument("--out", type=Path, required=True, help="new session directory")
    source = run.add_mutually_exclusive_group()
    source.add_argument("--plan", type=Path, help="plan JSON")
    source.add_argument("--builtin", default="first-retest")
    run.add_argument("--simulate", action="store_true", help="real-time simulated PPK2; never opens a port")
    run.add_argument("--scale", type=float, default=1.0, help="simulation only: shorten settle/capture durations")
    run.add_argument("--serial", help="PPK2 USB serial number, e.g. D839E8873A9B")
    run.add_argument("--port", help="optional COM port, must match --serial")
    run.add_argument("--authorized", help="authorization text of this device window")
    run.add_argument("--page-port", type=int, default=OPERATOR_PORT)
    run.add_argument("--linger", type=int, default=120, help="seconds to keep the result page")
    show = commands.add_parser("plan", help="print a validated built-in plan")
    show.add_argument("--builtin", default="first-retest")
    verify = commands.add_parser("verify", help="re-decode a window's raw USB blocks and compare with its archive")
    verify.add_argument("window", type=Path)
    inspect = commands.add_parser("inspect", help="load a .ppk2 like Power Profiler 4.4.1 and print statistics")
    inspect.add_argument("archive", type=Path)
    args = parser.parse_args(argv)

    if args.command == "plan":
        print(json.dumps(validate_plan(builtin_plan(args.builtin)), ensure_ascii=False, indent=2))
        return 0
    if args.command == "verify":
        result = replay_window(args.window)
        print(json.dumps(result, ensure_ascii=False, indent=2))
        return 0 if result["match"] else 1
    if args.command == "inspect":
        print(json.dumps(ps.archive_statistics(args.archive), ensure_ascii=False, indent=2))
        return 0

    if args.simulate:
        if args.serial or args.port or args.authorized:
            parser.error("--simulate takes no device arguments")
        if not 0 < args.scale <= 1:
            parser.error("--scale must be in (0, 1]")
        plan = load_plan(args)
        first = next((step for step in plan["steps"] if step["kind"] != "prompt"), {})
        ampere = plan["meter_mode"] == "ampere"
        factory = lambda: FakePpk2(mode=AMPERE_METER if ampere else SOURCE_METER,
                                  vdd=plan["voltage_mV"], output_on=not (first.get("cold_start") or ampere))  # noqa: E731
    else:
        if args.scale != 1:
            parser.error("--scale is simulation only")
        if not (args.serial and args.serial.strip() and args.authorized and args.authorized.strip()):
            parser.error("device mode needs --serial and --authorized")
        plan = load_plan(args)
        factory = lambda: Ppk2Device(args.serial, args.port)  # noqa: E731
    runner = Runner(plan, args.out, device_factory=factory, simulate=args.simulate, authorized=args.authorized,
                    page_port=args.page_port, linger_s=args.linger)
    return runner.run()


if __name__ == "__main__":
    sys.exit(main())
