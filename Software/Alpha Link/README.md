# Alpha Link · ToyBox-Riot

[Project home](../../README.md) · [Software](../readme.md) · [Hardware resources](../OEM%20Hardware%20Resource%20Repos/Toybox%20Alpha%20-%20ESP32%20and%20HC32F460/README.md) · [How the system works](architecture.md) · [What was sanitized](archive.md)

> [!WARNING]
> **Development archive only. Alpha Link is not ready for use.** It was built and compiled with AI assistance. There is no public loader. Do not flash these snapshots or use them to run a printer. The [0.8.2 shutdown warning and later rechecks](incident.md#follow-up-tests) do not establish physical heater isolation.

Alpha Link is ToyBox-Riot’s experimental firmware for the **ESP32 touchscreen** on the Toybox Alpha. The test unit had an ESP32-WROOM-32-series module on display PCB `C-00072-X-X-15` and a separate HC32F460 motion controller. The display received sliced files, showed live status and supervised a local job. The motion controller kept its factory firmware. [Identify the hardware](https://github.com/ProtoModder/ToyBox-Riot/wiki/firmware%E2%80%90guides#alpha-link).

**Which project fits the hardware?** A basic display with a separate Wi-Fi module belongs to the [Jailbreak investigation](../readme.md#factory-board). The [SKR Pico conversion](../readme.md#skr-pico-conversion) replaces the controller. Check the display board and the motion controller together before choosing a project.

**Which Alpha 1 generation?** [Gen 1.5 and Gen 2](../OEM%20Hardware%20Resource%20Repos/alpha-1-generations.md) share the Alpha Link development target. Check the PCB revision on each machine. The earlier Gen 1 ESP8266 layout requires separate firmware research.

## Alpha Link 0.9.9 · Live Tune

[Latest snapshot](versions/0.9.9/README.md) · [What’s new](#whats-new) · [28 versions](#version-archive) · [Emulator research](emulators.md)

The Bridge and touchscreen share one job state. The dashboard shows the applied speed. **Tune** opens a draft for XY speed, nozzle target and an optional layer action. The printer still requires a local print start and a separate confirmation for each macro step.

[![Riot dashboard with the simulated cube at layer 63 of 150, a temperature trace and sample files](versions/0.9.9/media/bridge/dashboard.png)](versions/0.9.9/media/README.md)

| Printer home | Print status | Tune draft |
|:---:|:---:|:---:|
| [![ToyBox-Riot home screen](versions/0.9.9/media/panel/home.png)](versions/0.9.9/media/panel/home.png) | [![Simulated print at 42 percent](versions/0.9.9/media/panel/print.png)](versions/0.9.9/media/panel/print.png) | [![Draft pause after layer 75](versions/0.9.9/media/panel/tune.png)](versions/0.9.9/media/panel/tune.png) |

*Offline Bridge and touchscreen simulations in ToyBox-Riot, theme #50.* [Full gallery](versions/0.9.9/media/README.md) · [Mobile layout](versions/0.9.9/media/bridge/mobile.png) · [Bridge source](versions/0.9.9/source/Bridge/)

**The 0.9.9 hardware check was cold.** The display booted, passed four touch targets and matched the selected Riot theme. The final test checked storage readback and live status subscriptions. Heating, motion and tuning during a real print remain unverified on this build. [Test summary](versions/0.9.9/logs/Trial/summary.txt) · [Simulation scope](versions/0.9.9/logs/Trial/simulation.txt)

<details>
<summary>Compare the Tune controls, routine templates and SD library</summary>

| Tune on the Bridge | The same draft on the printer |
|---|---|
| [![Bridge Tune dialog](versions/0.9.9/media/bridge/tune-detail.png)](versions/0.9.9/media/bridge/tune.png) | ![Printer Tune screen](versions/0.9.9/media/panel/tune.png) |

Both drafts show 80% XY speed, a 207 °C target and a pause after layer 75. The settings are still pending.

| Routine templates | Layer viewer |
|---|---|
| [![Four routine templates](versions/0.9.9/media/bridge/routines.png)](versions/0.9.9/media/bridge/routines.png) | [![Spiral vase layer preview](versions/0.9.9/media/bridge/viewer.png)](versions/0.9.9/media/bridge/viewer.png) |
| **SD library** | **Theme selector** |
| [![Six sample toolpaths](versions/0.9.9/media/bridge/library.png)](versions/0.9.9/media/bridge/library.png) | [![Riot selected for both displays](versions/0.9.9/media/bridge/themes.png)](versions/0.9.9/media/bridge/themes.png) |

[Present print and motor release](versions/0.9.9/media/README.md#present-print-and-motor-release) · [Print history](versions/0.9.9/media/bridge/history.png) · [Mobile Tune](versions/0.9.9/media/bridge/mobile-tune.png)

</details>

## What's new

| Version | Change | Evidence |
|---|---|---|
| [0.9.9](versions/0.9.9/README.md) | Live Tune and routine templates | [Installed, cold checks passed, tuning simulated](versions/0.9.9/logs/README.md) |
| [0.9.8](versions/0.9.8/README.md) | ToyBox-Riot on the Bridge and touchscreen | [Offline Bridge and panel checks](versions/0.9.8/logs/README.md) |
| [0.9.7](versions/0.9.7/README.md) | Automatic motor release after five idle minutes | [Countdown and release observed on hardware](versions/0.9.7/logs/README.md) |
| [0.9.6](versions/0.9.6/README.md) | Present print moves to Macros page 3 | [Operator confirmed one presentation](versions/0.9.6/logs/README.md) |
| [0.9.5](versions/0.9.5/README.md) | Present print after Home all | [Both completion paths simulated](versions/0.9.5/logs/README.md) |
| [0.9.4](versions/0.9.4/README.md) | Recognize the controller’s Z travel report | [Controller report captured and replayed offline](versions/0.9.4/logs/README.md) |
| [0.9.3](versions/0.9.3/README.md) | Test Present on an empty bed | [Hardware stopped at 0% with error 13](versions/0.9.3/logs/README.md) |
| [0.9.2](versions/0.9.2/README.md) | Present print after a completed job | [Installed, presentation simulated](versions/0.9.2/logs/README.md) |

The [0.9.1 Home all lift](versions/0.9.1/README.md) preceded Present print. [0.9.6](versions/0.9.6/README.md) moved presentation to the third macro page. [0.9.7](versions/0.9.7/README.md) shortened the post-print window to five minutes, matching the idle motor timer.

## Uploads and print control

**The Bridge is optional for direct SD uploads.** OrcaSlicer sends files to the ESP32 using the Alpha Moon preset. The local dashboard and laptop library use the Bridge. A file transfer alone cannot start a job.

```mermaid
flowchart TD
    O[OrcaSlicer] -->|Moonraker upload| P[Alpha Link ESP32]
    B[Optional Bridge UI] -.->|Monitoring and tools| P
    P -->|Stores file| S[(Printer SD card)]
    P <-->|UART| M[HC32 motion controller]
```

[How the upload path changed across three generations](moonraker.md#how-the-transfer-path-changed) · [When the Bridge is required](moonraker.md#which-connection-does-what)

[Compare the three upload paths](moonraker.md#how-the-transfer-path-changed) · [Live status and tuning](moonraker.md#live-status-and-tuning)

## What happened on the bench

A supervised test of 0.8.2 produced a physical print. The operator paused, resumed and intentionally stopped at 5%. After 4,577 accepted commands, the immediate heater-off check raised a warning. The operator physically checked the printer and [confirmed a false positive](incident.md#operator-confirmed-false-positive). The target returned to zero and the measured temperature fell. The trial established physical printing on one unit. It did **not** establish clean cancellation, safe operation, completed print quality or compatibility with other units.

In a [later 0.8.6 trial](versions/0.8.6/README.md), the controller reported nonzero drive 80 ms after acknowledgment and zero drive at 285 and 445 ms. The supervised test ended early. We did not independently measure power cutoff.

[Read the incident timeline](incident.md) · [Review the ordered samples](versions/0.8.2/logs/Trial/retry-082.jsonl) · [Trace the reply parser](versions/0.8.2/source/src/stream.h)

[Compare cancellation on the original Pi host and Alpha Link](cancel-review.md) · [Proposed offline cases](cancel-cases.csv)

## Version archive

The 28 entries correspond to distinct saved ESP32 builds. The 497 evidence records include failures, repeated observations, offline rechecks and privacy summaries. Several records can cover one trial.

| Version | Change | Bench evidence | Files |
|---|---|---|---|
| [0.1.0](versions/0.1.0/README.md) | Display and laptop handshake | First boot and bridge | [Source](versions/0.1.0/source/) · [21 records](versions/0.1.0/logs/README.md) |
| [0.2.0](versions/0.2.0/README.md) | Touch input and calibration | Physical touch test | [Source](versions/0.2.0/source/) · [12 records](versions/0.2.0/logs/README.md) |
| [0.3.0](versions/0.3.0/README.md) | OrcaSlicer review library | Physical file list | [Source](versions/0.3.0/source/) · [18 records](versions/0.3.0/logs/README.md) |
| [0.4.0](versions/0.4.0/README.md) | Independent themes | Physical theme assignment | [Source](versions/0.4.0/source/) · [19 records](versions/0.4.0/logs/README.md) |
| [0.5.0](versions/0.5.0/README.md) | Cyberpunk collection and card discovery | Physical assignment and separate SD capture | [Source](versions/0.5.0/source/) · [37 records](versions/0.5.0/logs/README.md) |
| [0.6.0](versions/0.6.0/README.md) | [Rust Moonraker file API](moonraker.md) | Physical upload, lookup failed | [Source](versions/0.6.0/source/) · [19 records](versions/0.6.0/logs/README.md) |
| [0.6.1](versions/0.6.1/README.md) | Native upload verification | Physical upload and metadata retest | [Source](versions/0.6.1/source/) · [26 records](versions/0.6.1/logs/README.md) |
| [0.7.0](versions/0.7.0/README.md) | SD storage on the ESP32 display board | Physical SD transfer and reboot | [Source](versions/0.7.0/source/) · [38 records](versions/0.7.0/logs/README.md) |
| [0.7.1](versions/0.7.1/README.md) | First-boot Wi-Fi setup | Physical recovery, simulated save paths | [Source](versions/0.7.1/source/) · [25 records](versions/0.7.1/logs/README.md) |
| [0.8.0](versions/0.8.0/README.md) | Read-only print monitor | Live telemetry and separate homing probe | [Source](versions/0.8.0/source/) · [84 records](versions/0.8.0/logs/README.md) |
| [0.8.1](versions/0.8.1/README.md) | First supervised cube attempt | Stopped at 0% | [Source](versions/0.8.1/source/) · [45 records](versions/0.8.1/logs/README.md) |
| [0.8.2](versions/0.8.2/README.md) | First confirmed physical print | Canceled at 5%, operator confirmed false alarm | [Source](versions/0.8.2/source/) · [34 records](versions/0.8.2/logs/README.md) |
| [0.8.3](versions/0.8.3/README.md) | Separate heat and shutdown diagnostics | Cold checks passed, start rejected | [Source](versions/0.8.3/source/) · [6 records](versions/0.8.3/logs/README.md) |
| [0.8.4](versions/0.8.4/README.md) | Capture homing replies at print start | Canceled at 2%, shutdown warning | [Source](versions/0.8.4/source/) · [9 records](versions/0.8.4/logs/README.md) |
| [0.8.5](versions/0.8.5/README.md) | Recheck an early heater drive mismatch | Two starts rejected during homing | [Source](versions/0.8.5/source/) · [7 records](versions/0.8.5/logs/README.md) |
| [0.8.6](versions/0.8.6/README.md) | Homing after a canceled print | Print started, early cancel passed both rechecks | [Source](versions/0.8.6/source/) · [8 records](versions/0.8.6/logs/README.md) |
| [0.8.7](versions/0.8.7/README.md) | Touchscreen filament tools and color correction | Timed filament session completed | [Source](versions/0.8.7/source/) · [7 records](versions/0.8.7/logs/README.md) |
| [0.8.8](versions/0.8.8/README.md) | 205 °C filament tool experiment | Offline build and simulation only | [Source](versions/0.8.8/source/) · [5 records](versions/0.8.8/logs/README.md) |
| [0.9.0](versions/0.9.0/README.md) | Bridge macro editor and SD review | Installed, defaults read back | [Source](versions/0.9.0/source/) · [7 records](versions/0.9.0/logs/README.md) |
| [0.9.1](versions/0.9.1/README.md) | Home all with a 5 mm lift | Installed, Bridge and panel preview checked | [Source](versions/0.9.1/source/) · [7 records](versions/0.9.1/logs/README.md) |
| [0.9.2](versions/0.9.2/README.md) | Present print after a completed job | Installed, presentation simulated | [Source](versions/0.9.2/source/) · [7 records](versions/0.9.2/logs/README.md) |
| [0.9.3](versions/0.9.3/README.md) | Test Present on an empty bed | Hardware stopped at 0% with error 13 | [Source](versions/0.9.3/source/) · [7 records](versions/0.9.3/logs/README.md) |
| [0.9.4](versions/0.9.4/README.md) | Recognize the controller’s Z travel report | Controller report captured and replayed offline | [Source](versions/0.9.4/source/) · [7 records](versions/0.9.4/logs/README.md) |
| [0.9.5](versions/0.9.5/README.md) | Present print after Home all | Both completion paths simulated | [Source](versions/0.9.5/source/) · [7 records](versions/0.9.5/logs/README.md) |
| [0.9.6](versions/0.9.6/README.md) | Present print moves to Macros page 3 | Operator confirmed one presentation | [Source](versions/0.9.6/source/) · [7 records](versions/0.9.6/logs/README.md) |
| [0.9.7](versions/0.9.7/README.md) | Automatic motor release after five idle minutes | Countdown and release observed on hardware | [Source](versions/0.9.7/source/) · [8 records](versions/0.9.7/logs/README.md) |
| [0.9.8](versions/0.9.8/README.md) | ToyBox-Riot on the Bridge and touchscreen | Offline Bridge and panel checks | [Source](versions/0.9.8/source/) · [9 records](versions/0.9.8/logs/README.md) |
| [0.9.9](versions/0.9.9/README.md) | Live Tune and routine templates | Installed, cold checks passed, tuning simulated | [Source](versions/0.9.9/source/) · [11 records](versions/0.9.9/logs/README.md) |

## Explore by Feature

- **What can Tune change?** Compare the [two drafts](versions/0.9.9/media/README.md#one-job-on-two-screens) with the [job checks](architecture.md#live-tune).
- **Where is Present print?** See [the third macro page and idle timer](versions/0.9.9/media/README.md#present-print-and-motor-release).
- **Which theme is this?** [ToyBox-Riot](versions/0.9.8/README.md) is the 50th theme. The zero-based selector displays 49.
- **What can I see in the Bridge?** Browse the [desktop and mobile layouts](versions/0.9.9/media/README.md) and [browser code](versions/0.9.9/source/Bridge/Web/).
- **How do the display tools work?** Compare the [first filament session](versions/0.8.7/README.md) with the [offline 205 °C experiment](versions/0.8.8/README.md).
- **Can it choose between cloud and local jobs?** [The two emulators](emulators.md) support research. A selector remains a proposal pending legal review and testing.

- **How did OrcaSlicer reach the ESP32?** [Alpha Moon and the Rust Moonraker API](moonraker.md) traces the change from the laptop Bridge to direct SD uploads, including the memory budget and bench results.
- **How does the display read the machine?** See [the monitor](versions/0.8.0/README.md) and [the controller records](../OEM%20Hardware%20Resource%20Repos/Toybox%20Alpha%20-%20ESP32%20and%20HC32F460/HC32F460/README.md).
- **Which software actually moved the printer?** Read [the failed first attempt](versions/0.8.1/README.md) before [the partial retry](versions/0.8.2/README.md).
- **Are stock backups available?** [Three extracted ESP32 applications](../OEM%20Hardware%20Resource%20Repos/Toybox%20Alpha%20-%20ESP32%20and%20HC32F460/README.md) are kept with the OEM resources. No HC32 firmware image was recovered.

Historical filenames and status strings may describe a device as ready, installed or enabled. They describe that test session only. Public source has been edited for privacy and cannot reproduce the private images byte for byte.

[Contributing](../../CONTRIBUTING.md) · [Project license](../../LICENSE) · [Version inventory](inventory.json)
