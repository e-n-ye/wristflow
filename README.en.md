<div align="center">

[简体中文](README.md) | **English**

# WristFlow

**From UI interaction to on-board sensors, building a working smartwatch step by step.**

A personal watch prototype based on the LCSC Huangshanpai board and LVGL, exploring everyday interaction and low power.

[On the device](#device-gallery) · [UI design](#gallery) · [Getting started](#start) · [Hardware](#hardware) · [Project layout](#structure) · [Progress](#milestones)

<img src="docs/media/watchface-device.jpg" width="380" alt="Photo of the WristFlow prototype watch face, with dev-board wiring and estimated battery level visible">

WristFlow prototype photo · watch face

</div>

WristFlow started with watch faces and widgets, then gradually added phone notifications, weather, timer apps, native step counting, raise-to-wake, AOD, automatic brightness and a compass page, followed by A/B dual-slot firmware updates and everyday power off / power on. The software runs on the LCSC Huangshanpai (立创黄山派) development board, and a Windows PC UI simulator is also provided. The four circuit boards and enclosure of B-R2, the next self-designed watch, are still being designed; no physical unit exists yet.

This is an evolving prototype. Source, build and on-device results are recorded separately. The battery level shown is a voltage-based estimate mapped through a measured discharge curve; physical deep-sleep current and whole-watch battery life have not been measured. The everyday compass page currently gets no valid data; placeholders such as Find Phone and Water Eject are explained below.

> The project documents linked from this page are written in Chinese.

<a id="device-gallery"></a>
## Running on the device

The prototype photos below were provided on 2026-10-25 and show the control center, activity page, countdown and AOD. They keep the real wiring and values such as `0` and `--`; `~100%` is a voltage-based estimate.

<p align="center">
  <a href="docs/media/control-center-device.jpg"><img src="docs/media/control-center-device.jpg" width="45%" alt="Photo of the control center, prototype powered over USB"></a>
  <a href="docs/media/activity-device.jpg"><img src="docs/media/activity-device.jpg" width="45%" alt="Photo of the activity page, 0 steps, other unavailable metrics shown as unknown"></a>
</p>

<p align="center"><b>Control center · Activity page</b></p>

<p align="center">
  <a href="docs/media/countdown-device.jpg"><img src="docs/media/countdown-device.jpg" width="45%" alt="Photo of a running countdown"></a>
  <a href="docs/media/aod-device.jpg"><img src="docs/media/aod-device.jpg" width="45%" alt="Photo of AOD showing time, date and estimated battery level"></a>
</p>

<p align="center"><b>Countdown · AOD</b></p>

<a id="gallery"></a>
## UI design

The screenshots below are the project's own host LVGL / UI Demo renders; click to view the original. Times, activity values, charts and the 305° heading are demo inputs. These are not device photos, and they do not mean every metric shown has a real algorithm behind it.

<p align="center"><img src="docs/media/control-center.png" width="100%" alt="Three host-rendered states of the control center"></p>

<p align="center"><b>Control center states and hints</b></p>

<p align="center">
  <a href="docs/media/activity.png"><img src="docs/media/activity.png" width="45%" alt="Activity overview with three colored progress rings and sample data"></a>
  <a href="docs/media/steps.png"><img src="docs/media/steps.png" width="45%" alt="Step details and hourly distribution, sample data"></a>
</p>

<p align="center"><b>Activity overview · Steps and hourly distribution</b></p>

<p align="center">
  <a href="docs/media/countdown-picker.png"><img src="docs/media/countdown-picker.png" width="45%" alt="Countdown preset picker with a custom entry"></a>
  <a href="docs/media/countdown-running.png"><img src="docs/media/countdown-running.png" width="45%" alt="Running countdown with stop and pause buttons"></a>
</p>

<p align="center"><b>Countdown presets · Running and paused</b></p>

Both countdown screenshots were re-rendered on 2026-10-25 from the official export of that time: a gray time dial, with the running-page buttons gray on the left and blue on the right. The screenshots do not represent the version currently running on the device.

<p align="center">
  <a href="docs/media/brightness.png"><img src="docs/media/brightness.png" width="45%" alt="Automatic brightness settings page"></a>
  <a href="docs/media/compass.png"><img src="docs/media/compass.png" width="45%" alt="Compass page with a 305-degree sample and an uncalibrated notice"></a>
</p>

<p align="center"><b>Automatic brightness settings · Compass (demo input, not a current device reading)</b></p>

<p align="center">
  <a href="docs/media/ota-waiting.png"><img src="docs/media/ota-waiting.png" width="45%" alt="OTA receiver waiting for the phone, asking to select this device in SIFLI BLE, with a 3-second side-key hold to exit, host render"></a>
  <a href="docs/media/ota-disconnected.png"><img src="docs/media/ota-disconnected.png" width="45%" alt="OTA receiver after the phone disconnects, asking to resend from the start and counting down to the watch face, host render"></a>
</p>

<p align="center"><b>Firmware update: waiting for connection · disconnect countdown (host render)</b></p>

Sources and scope of the photos and screenshots are described in the [media notes](docs/media/README.md).

## What it does

| Feature | Current content and limits | Learn more |
|---|---|---|
| Watch faces and widgets | Swipeable widgets, watch face and layout selection, saved settings; missing data is shown as unknown | [Interaction and apps](docs/UI-APPS.md), [Layout persistence](docs/PRODUCT-SETTINGS.md) |
| Phone connection | A bounded test extension based on Gadgetbridge that receives notifications, time and weather; notifications only show what was actually received | [Link and protocol](docs/BLE-FIRST-LINK.md), [Notification UI](docs/NOTIFICATION-UI.md) |
| Timers and reminders | Alarm, countdown and stopwatch, plus standalone pages such as guided breathing and 2048 | [Alarm](docs/ALARM.md), [Countdown](docs/COUNTDOWN.md), [Breathing](docs/BREATHING.md), [2048](docs/GAME-2048.md) |
| Activity and steps | Native step counting, today's total, hourly distribution and persistence; calories, standing and activity-intensity algorithms are not yet integrated | [Activity and steps](docs/ACTIVITY.md) |
| Display and wake | Control center, raise-to-wake, AOD, endurance mode and automatic brightness, with per-version on-device records; power savings not yet measured | [Control center](docs/CONTROL-CENTER.md), [AOD](docs/AOD.md), [Endurance](docs/ENDURANCE.md), [Brightness](docs/PRODUCT-SETTINGS.md#automatic-brightness-20261024) |
| Compass | The operator reports that the everyday page currently gets no valid data; the cause has not been investigated. Before that there was only an uncalibrated relative heading with unverified accuracy. Calibration, mounting zero and tilt compensation are still to be done | [Compass](docs/COMPASS.md#operator-feedback-20261202) |
| Battery and charging | The watch face, battery page and charging screen share one voltage-based estimate, which since 2026-11-03 uses an empirical curve from a measured discharge; values carry a `~` and the charging segment is only a rough estimate. Plugging in USB while running shows the charging screen once | [Battery estimate](docs/BATTERY-ESTIMATE.md#usable-curve-20261103), [Battery page](docs/BATTERY-PAGE.md), [Charging screen](docs/CHARGING-UI.md) |
| Firmware update | A/B dual slots: a phone pushes a locally signed package with SiFli's SIFLI BLE app; the on-watch receiver shows a progress ring and a disconnect countdown, and a 3-second side-key hold exits. If a new version is not confirmed healthy after its trial boot, the watch automatically returns to the previous version. Verified on the Huangshanpai: rejection of wrong-board, wrong-signature and corrupted-body packages, automatic rollback, retransmission after disconnect, and settings kept across versions. Power loss during writing or while committing the boot record has not been verified | [OTA acceptance](docs/OTA-PREPARATION.md#ota-acceptance-close-20261120), [On-watch progress](docs/OTA-PREPARATION.md#ota-display-phone-20261120) |
| Wired development install | On a Huangshanpai running the project's A/B bootloader, writes the idle slot over the on-board USB, checks each block with an on-board CRC, then goes through the same trial boot and automatic rollback. Verified on the device: normal install, automatic rollback, and recovery after unplugging at a body-block boundary | [Wired A/B install](docs/OTA-PREPARATION.md#wired-ab-install-20261202) |
| Power off and on | Settings → System actions (系统操作) → Power off saves data, confirms charging is stopped, then enters Hibernate; hold KEY1 for about 2 seconds or plug in a valid charging cable to power on. Alarms and countdowns do not fire while off. The charge-stop failure path awaits a dedicated acceptance build; power-off current has not been measured | [Power off and on](docs/PM-EVENT-WAKE.md#hibernate-20261202) |

In the control center, **Find Phone and Water Eject** are icons only; **Mute** stores its own preference, and audio is not yet wired up. Health and sleep layouts do not imply real measurement capability. Each version's actual verification conditions are in the corresponding topic document; the full status entry is [STATUS](docs/STATUS.md#current).

<a id="start"></a>
## Getting started

### View the UI on a PC first

The host entry currently targets Windows. Prepare PowerShell 7, CMake, Ninja, UCRT64 GCC and the locked SDK following the [simulator guide](docs/SIMULATOR.md#启动), then run from the repository root:

```powershell
pwsh -NoProfile -ExecutionPolicy Bypass -File .\scripts\Simulate.ps1
```

The script builds the host program, runs CTest, then opens a simulator you can use with the mouse. The UI Demo uses demo data; sensor, BLE and power behavior is still verified on the target board. See the [simulator guide](docs/SIMULATOR.md) for dependencies and paths, and the [task guide](docs/VSCODE.md) for the VS Code entry.

### Develop on the Huangshanpai

1. Prepare the pinned SDK and official SCons environment following the [build guide](docs/BUILD.md#当前机器直接使用); reuse an existing environment as is.
2. Build the everyday product firmware:

   ```powershell
   pwsh -NoProfile -File .\scripts\Build.ps1 -Example product -Jobs 4
   ```

3. Check the actual board, display and wiring against the [hardware and power notes](docs/HARDWARE.md), then follow the [download flow](docs/FLASHING.md#current-flash-entry): use `Flash.ps1` for a full download from the vendor list; on a board already running the project's A/B bootloader, use the [wired A/B install](docs/OTA-PREPARATION.md#wired-ab-install-20261202) for everyday development. Build scripts never download to the device; building and downloading are separate steps.

### Start contributing with a small change

Read the [project rules](AGENTS.md) first, then find the target module through the [task index](PROJECT_INDEX.md). Good starting points are docs and media, UI interaction, host regression tests or on-board device support; see the [contributing guide](CONTRIBUTING.md) for validation and the PR flow.

<a id="hardware"></a>
## Hardware

| Item | Current platform |
|---|---|
| Dev board | LCSC Huangshanpai SF32LB52-ULP, board type pinned by the [SDK lock](sdk.lock.json) |
| Display and touch | 390×450 AMOLED, CO5300 / FT6146 |
| On-board capabilities in use | Native step counting and wrist events, LTR-303 ambient light, MMC5603NJ magnetometer, AW32001E charge management |
| Power | Per-version records exist for battery-only and USB conditions; wiring and actual conditions are in the [hardware notes](docs/HARDWARE.md) |
| Firmware and UI | Locked SiFli-SDK, official SCons, LVGL 9.4.0; project firmware selects the official Huangshanpai `_base` through the thin board in [boards/](boards/sf32lb52-lchspi-ulp/); the project's own A/B bootloader and update receiver; UI design sources use the official XML editor / export flow |

All software verification currently happens on the Huangshanpai dev board with an off-the-shelf display. Plans for audio, TF card and other resources are in the [on-board resource plan](docs/BOARD-RESOURCES.md).

### Next: self-designed B-R2 (no physical unit yet)

| Item | Status |
|---|---|
| Four circuit boards | Main board, rear flex board, crown riser board and crown horizontal contact board. Since 2026-12-01 they are handed to a human hardware engineer, who finalizes them starting from a schematic derived from the official Huangshanpai V1.2 schematic; the AI-generated sources, KiCad masters and reviews in the repository are reference only. See [hardware design](hardware/README.md) and [handoff package](hardware/handoff/b-r2/README.md) |
| Enclosure | Parametric FreeCAD studies, including a thinned closed-lid assembly, a centered crown and a rear-cover opening re-check, all as nominal geometry readback. A one-part-per-file resin (SLA) fit-trial package and checklist have been generated; no printed parts exist yet. See [enclosure studies](mechanical/b-enclosure/README.md) and [fit-trial package](mechanical/b-enclosure/2026-12-01/B-print-runner/README.md) |

<p align="center"><a href="docs/media/b-r2-thin-section.png"><img src="docs/media/b-r2-thin-section.png" width="80%" alt="Two X–Z sections of the thinned closed-lid B-R2 assembly showing the stack of display, main board, battery and crown, nominal CAD geometry, not a physical unit"></a></p>

<p align="center"><b>B-R2 thinned assembly sections · nominal CAD geometry, not a physical unit</b></p>

B-R2 has no prototype, on-board or wearing evidence of any kind; nothing above represents verified hardware capability.

<a id="structure"></a>
## Project layout

```text
apps/                    Firmware and simulator entry points
  product/               Everyday product firmware
  ui_demo/               UI demo with fixed data
  bringup/               Board-level diagnostics
  simulator/             Windows UI simulator
  ota_boot/              Project A/B bootloader: signature check, trial boot and automatic rollback
  ota_loader/            Standalone update receiver and on-watch progress UI
  ota_slot_probe/ etc.   Experimental probes from the OTA stage
boards/                  Project-local thin Huangshanpai board reusing the locked SDK's official _base; wristflow_board.h centralizes board signal definitions
core/                    Platform-independent models, protocols and state logic
ui/                      UI design and interaction
  xml/                   XML design sources and official generated output
  runtime/               Handwritten data binding, routing and lifecycle
integrations/gadgetbridge/ Small upstream patches for the phone side and test build entry
scripts/                 Build, simulator, OTA packaging and install, experiment capture and offline replay tools
tests/                   Host tests and replay fixtures
docs/                    Hardware, features, engineering map and verification records
hardware/                Self-designed B-R2 four-board design sources, reviews and handoff package
mechanical/              Enclosure FreeCAD studies and fit-trial packages
vendor/SiFli-SDK/        Pinned vendor SDK and its dependencies
```

Use the [engineering map](docs/ENGINEERING-MAP.md) to find specific code and ownership boundaries, and [PROJECT_INDEX](PROJECT_INDEX.md) to find documents by task. The split between XML and official generated C is described in the [UI workflow](docs/UI-DEMO.md).

## How the parts fit together

| Part | Responsibility |
|---|---|
| UI | XML describes the pages; a handwritten adapter layer handles interaction and binds data |
| Core logic | Maintains timer, configuration, protocol and state rules as host-testable logic |
| Product firmware | Connects on-board services such as RTC, storage, sensors, BLE and power |
| Phone integration | A Gadgetbridge-based test extension delivers notifications, time and weather |
| Boot and update | The project bootloader picks a slot from the dual boot records, verifies the signature and runs the trial boot and automatic rollback; the BLE receiver and the wired installer both write the idle slot and share the same records |
| Verification tools | Host tests, the simulator, historical byte replay and bounded on-device records each provide evidence |
| Hardware and enclosure | B-R2 board sources, handoff package and enclosure CAD are maintained separately from the firmware |

For more detailed design see the [product entry](docs/PRODUCT-RUNTIME.md), [UI runtime](docs/UI-RUNTIME.md), [OTA preparation and acceptance](docs/OTA-PREPARATION.md) and [target architecture](docs/ARCHITECTURE.md).

<a id="milestones"></a>
## Progress

These are records of stages already completed; the current task and next step are maintained only in [STATUS](docs/STATUS.md#current).

| Period | Highlights |
|---|---|
| September 2026 | Pinned SDK and build baseline; UI demo and Windows simulator entry |
| Early October | Notifications and weather, alarm, countdown, breathing and other features integrated step by step |
| Mid October | Battery page, charging display, native step persistence and raise-to-wake |
| October 22–25 | Control center, endurance mode, AOD, automatic brightness and uncalibrated compass; experiment tools consolidated into reusable entries |
| October 26 – November 3 | Step-counting on-device acceptance, common-Hanzi font subsetting and official EZIP image compression; persistent runtime records and full discharge logs, with the battery mapping switched to an empirical curve from a measured discharge |
| Early November | Wearable enclosure size studies; OTA route validation: package checks, A/B boot model, project bootloader and wired recovery |
| November 18–21 | A/B OTA on-device acceptance: signed packages, bad-package rejection, automatic rollback, Android push and retransmission after disconnect; on-watch progress receiver; charging screen now only appears when plugged in while running |
| Late November | Self-designed B-R2 four-board design, enclosure thinning and centered-crown studies |
| December 1–2 | B-R2 handed to a human hardware engineer and a resin fit-trial package generated; everyday power off and on ([#287](https://github.com/e-n-ye/wristflow/pull/287)); wired A/B development install ([#288](https://github.com/e-n-ye/wristflow/pull/288)) |

See the [commit history](https://github.com/e-n-ye/wristflow/commits/main/) and [merged PRs](https://github.com/e-n-ye/wristflow/pulls?q=is%3Apr+is%3Amerged) for all changes. Current and battery life, power loss during OTA writes, compass calibration, a physical B-R2 and more on-board resources are still to be verified or implemented.

## License and acknowledgements

The license for the repository's own code has not been decided yet. Third-party code and resources keep their original licenses: the SiFli-SDK root license is Apache-2.0 and the LVGL core used is MIT; sources and OFL notes for the Noto and Font Awesome font subsets are in the [font notes](ui/xml/fonts/README.md), and image sources are in the [image notes](ui/xml/images/README.md). Other components inside the SDK should be checked against their own license files.

The phone side maintains a bounded test extension on top of upstream Gadgetbridge; see the [integration notes](integrations/gadgetbridge/README.md) for an introduction and sources. The LVGL editor license and the graphics library license are described separately in the [editor document](docs/LVGL-PRO.md).

Thanks to SiFli-SDK, LVGL, Gadgetbridge and the font / icon projects. The page organization draws on projects such as InfiniTime, SmartKnob, wasp-os, ElectronBot, X-TRACK and Monica; choices and sources are kept in the [showcase record](docs/REPOSITORY-SHOWCASE.md). All images on this page come from WristFlow's own records.
