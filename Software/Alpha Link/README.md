# Alpha Link · ToyBox-Riot

[Project home](../../README.md) · [Software](../readme.md) · [Hardware resources](../OEM%20Hardware%20Resource%20Repos/Toybox%20Alpha%20-%20ESP32%20and%20HC32F460/README.md) · [How the system works](architecture.md) · [What was sanitized](archive.md)

> [!WARNING]
> **Development archive only. Alpha Link is not ready for use.** It was built and compiled with AI assistance. There is no public loader. Do not flash these snapshots or use them to run a printer. The [0.8.2 shutdown warning and later rechecks](incident.md#follow-up-tests) do not establish physical heater isolation.

Alpha Link is ToyBox-Riot’s experimental firmware for the **ESP32 touchscreen** on the Toybox Alpha. The test unit had an ESP32-WROOM-32-series module on display PCB `C-00072-X-X-15` and a separate HC32F460 motion controller. The display received sliced files, showed live status and supervised a local job. The motion controller kept its factory firmware. [Identify the hardware](https://github.com/ProtoModder/ToyBox-Riot/wiki/firmware%E2%80%90guides#alpha-link).

**Which project fits the hardware?** A basic display with a separate Wi-Fi module belongs to the [Jailbreak investigation](../readme.md#factory-board). The [SKR Pico conversion](../readme.md#skr-pico-conversion) replaces the controller. Check the display board and the motion controller together before choosing a project.

**Which Alpha 1 generation?** [Gen 1.5 and Gen 2](../OEM%20Hardware%20Resource%20Repos/alpha-1-generations.md) share the Alpha Link development target. Check the PCB revision on each machine. The earlier Gen 1 ESP8266 layout requires separate firmware research.

## Alpha Link 0.9.19 · Checked files on SD

[Latest snapshot](versions/0.9.19/README.md) · [What’s new](#whats-new) · [38 milestones](#version-archive) · [Emulators](emulators.md) · [Verification](archive.md)

**The printer checked all 50 layers of a PLA gauge with the heater off.** The uploaded file matched on readback. The touchscreen and Bridge agreed on the result. The [0.9.19 hardware check](versions/0.9.19/logs/Trial/summary.txt) stopped before printing.

[![Riot dashboard tracking a simulated 50-layer gauge on layer 21](versions/0.9.19/media/bridge/dashboard.png)](versions/0.9.19/media/README.md)

| Checked file | Print status at 42% | Reset both draft |
|:---:|:---:|:---:|
| [![Checked file](versions/0.9.19/media/panel/checked.png)](versions/0.9.19/media/panel/checked.png) | [![Print status at 42%](versions/0.9.19/media/panel/live.png)](versions/0.9.19/media/panel/live.png) | [![Reset both draft](versions/0.9.19/media/panel/tune.png)](versions/0.9.19/media/panel/tune.png) |

*Offline Bridge and printer simulations in ToyBox-Riot, theme #50.* [Full gallery](versions/0.9.19/media/README.md) · [Theme selector](versions/0.9.19/media/bridge/themes.png) · [Narrow layout](versions/0.9.19/media/bridge/mobile.png)

<details>
<summary>Compare the file review, Tune, calibration and history screens</summary>

| Bridge file details | Reopened on the printer |
|:---:|:---:|
| [![Bridge file details](versions/0.9.19/media/bridge/checked.png)](versions/0.9.19/media/bridge/checked.png) | [![Reopened on the printer](versions/0.9.19/media/panel/review.png)](versions/0.9.19/media/panel/review.png) |

| Restore after layer 30 | Example SD history |
|:---:|:---:|
| [![Restore after layer 30](versions/0.9.19/media/bridge/tune-detail.png)](versions/0.9.19/media/bridge/tune-detail.png) | [![Example SD history](versions/0.9.19/media/bridge/results.png)](versions/0.9.19/media/bridge/results.png) |

[![Calibration block with example measurements](versions/0.9.19/media/bridge/calibration.png)](versions/0.9.19/media/bridge/calibration.png)

[Console](versions/0.9.19/media/bridge/console.png) · [Saved macros](versions/0.9.19/media/bridge/saved.png) · [Present print](versions/0.9.19/media/bridge/present.png) · [Layer viewer](versions/0.9.19/media/bridge/viewer.png) · [Measurement log](versions/0.9.19/media/bridge/mobile-calibration.png)

</details>

The paired Bridge now shows checked file details, recent results and a calibration worksheet. During a simulated print, **Reset both** restored full XY speed and a 210 °C target after a chosen layer. Starting a job still requires the touchscreen.

## What's new

The test printer went from 0.9.11 directly to 0.9.19. Between them, six firmware checkpoints were compiled and one slicer package was saved. The archived Bridge snapshots for this series are [0.9.10](versions/0.9.10/media/README.md) and [0.9.19](versions/0.9.19/media/README.md).

| Version | Change since [0.9.9](versions/0.9.9/README.md) | Review |
|---|---|---|
| [0.9.10](versions/0.9.10/README.md) | Six controller queries and separate reviews for saved actions | [Changes](versions/0.9.10/changes.md) · [Evidence](versions/0.9.10/logs/README.md) |
| [0.9.11](versions/0.9.11/README.md) | A cold, time-limited presentation request on the paired laptop | [Changes](versions/0.9.11/changes.md) · [Evidence](versions/0.9.11/logs/README.md) |
| [0.9.12](versions/0.9.12/README.md) | Line numbers and reasons for rejected PLA files | [Changes](versions/0.9.12/changes.md) · [Evidence](versions/0.9.12/logs/README.md) |
| [0.9.13](versions/0.9.13/README.md) | One checked job per boot, with verification during reads | [Changes](versions/0.9.13/changes.md) · [Evidence](versions/0.9.13/logs/README.md) |
| [0.9.14](versions/0.9.14/README.md) | Unpaired machine, process and filament templates for CLI slicing | [Changes](versions/0.9.14/changes.md) · [Evidence](versions/0.9.14/logs/README.md) |
| [0.9.15](versions/0.9.15/README.md) | Pause, return and final lift use the selected job | [Changes](versions/0.9.15/changes.md) · [Evidence](versions/0.9.15/logs/README.md) |
| [0.9.16](versions/0.9.16/README.md) | Checked layer count, slicer estimate and extrusion in file metadata | [Changes](versions/0.9.16/changes.md) · [Evidence](versions/0.9.16/logs/README.md) |
| [0.9.17](versions/0.9.17/README.md) | The last 32 results on SD, separate from temperature history | [Changes](versions/0.9.17/changes.md) · [Evidence](versions/0.9.17/logs/README.md) |
| [0.9.18](versions/0.9.18/README.md) | A measurement log and a one-time speed and temperature reset | [Changes](versions/0.9.18/changes.md) · [Evidence](versions/0.9.18/logs/README.md) |
| [0.9.19](versions/0.9.19/README.md) | A verified 50-layer file, cancellation fixes and offline rollback tests | [Changes](versions/0.9.19/changes.md) · [Evidence](versions/0.9.19/logs/README.md) |

## Uploads and print control

**The Bridge is optional for direct SD uploads.** The [experimental OrcaSlicer profiles](versions/0.9.14/source/profiles/README.md) describe a restricted PLA format. The project tested CLI slicing and direct upload separately. The interactive Send dialog remains unverified.

```mermaid
flowchart TD
    O[OrcaSlicer] -->|Moonraker upload| P[Alpha Link ESP32]
    B[Optional Bridge UI] -.->|Monitoring and tools| P
    P -->|Stores file| S[(Printer SD card)]
    P <-->|UART| M[HC32 motion controller]
```

1. **Stored.** The ESP32 writes the file to a ready SD card. Both upload choices stop at storage.
2. **Checked.** The panel checks the file and reports a reason and line on failure. Only one job holds checked status. Reboot, card removal or an integrity failure clears it.
3. **Reopened.** The operator reopens the checked file. Preparation and print start require local actions. The reader verifies each 4 KiB block while streaming.
4. **Recorded.** The card keeps up to 32 results. The Bridge’s temperature timeline and browser calibration notes are separate.

[Three upload paths](moonraker.md#how-the-transfer-path-changed) · [When the Bridge is required](moonraker.md#which-connection-does-what) · [Live status and tuning](moonraker.md#live-status-and-tuning)

### What the current hardware test covered

The [0.9.19 record](versions/0.9.19/README.md) covers installation, controller reports, existing jobs and macros, upload and a complete file check. A full print, physical pause and resume, cancellation, shutdown, presentation at different heights and on-device rollback remain open. The [0.9.11 presentation](versions/0.9.11/README.md) was a separate observation.

## What happened on the bench

A supervised test of 0.8.2 produced a physical print. The operator paused, resumed and intentionally stopped at 5%. After 4,577 accepted commands, the immediate heater-off check raised a warning. The operator physically checked the printer and [confirmed a false positive](incident.md#operator-confirmed-false-positive). The target returned to zero and the measured temperature fell. The trial established physical printing on one unit. It did **not** establish clean cancellation, safe operation, completed print quality or compatibility with other units.

In a [later 0.8.6 trial](versions/0.8.6/README.md), the controller reported nonzero drive 80 ms after acknowledgment and zero drive at 285 and 445 ms. The supervised test ended early. We did not independently measure power cutoff.

[Read the incident timeline](incident.md) · [Review the ordered samples](versions/0.8.2/logs/Trial/retry-082.jsonl) · [Trace the reply parser](versions/0.8.2/source/src/stream.h)

[Compare cancellation on the original Pi host and Alpha Link](cancel-review.md) · [Proposed offline cases](cancel-cases.csv)

## Version archive

The 38 milestones cover 37 distinct ESP32 builds and one unpaired slicer package. The 550 evidence records include failures, repeated observations, offline rechecks and privacy summaries. Several records can cover one trial.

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
| [0.9.10](versions/0.9.10/README.md) | Bridge console and saved macros | Installed. Six read-only queries passed on the controller. | [Source](versions/0.9.10/source/) · [11 records](versions/0.9.10/logs/README.md) |
| [0.9.11](versions/0.9.11/README.md) | Present print from the Bridge | Installed. The operator confirmed presentation on the printer. | [Source](versions/0.9.11/source/) · [4 records](versions/0.9.11/logs/README.md) |
| [0.9.12](versions/0.9.12/README.md) | PLA file checks | Compiled checkpoint. Parser tests used local slices. | [Source](versions/0.9.12/source/) · [4 records](versions/0.9.12/logs/README.md) |
| [0.9.13](versions/0.9.13/README.md) | A checked job on SD | Compiled checkpoint. SD streaming was simulated. | [Source](versions/0.9.13/source/) · [4 records](versions/0.9.13/logs/README.md) |
| [0.9.14](versions/0.9.14/README.md) | Experimental OrcaSlicer PLA profiles | Unpaired profile package. CLI slicing only. | [Source](versions/0.9.14/source/) · [3 records](versions/0.9.14/logs/README.md) |
| [0.9.15](versions/0.9.15/README.md) | Motion and shutdown for checked jobs | Compiled checkpoint. Motion and fault paths were simulated. | [Source](versions/0.9.15/source/) · [4 records](versions/0.9.15/logs/README.md) |
| [0.9.16](versions/0.9.16/README.md) | Checked file metadata | Compiled checkpoint. Metadata and subscriptions were tested offline. | [Source](versions/0.9.16/source/) · [4 records](versions/0.9.16/logs/README.md) |
| [0.9.17](versions/0.9.17/README.md) | Print history on SD | Compiled checkpoint. History rollover and damage were simulated. | [Source](versions/0.9.17/source/) · [4 records](versions/0.9.17/logs/README.md) |
| [0.9.18](versions/0.9.18/README.md) | Calibration and Reset both | Compiled checkpoint. Active tuning was simulated. | [Source](versions/0.9.18/source/) · [4 records](versions/0.9.18/logs/README.md) |
| [0.9.19](versions/0.9.19/README.md) | Verified file check and recovery tests | Installed. A 50-layer file passed the touchscreen check with the heater off. | [Source](versions/0.9.19/source/) · [11 records](versions/0.9.19/logs/README.md) |

## Explore by Feature

- **What can be checked?** See the [PLA parser](versions/0.9.12/README.md), [reopened job](versions/0.9.13/README.md) and [file metadata](versions/0.9.16/README.md).
- **Which history is saved?** Compare [SD results](versions/0.9.17/README.md) with [browser measurements](versions/0.9.19/media/README.md#calibration-and-history).
- **What can Tune change?** Compare the [two drafts](versions/0.9.19/media/README.md#one-job-on-two-screens) with the [job checks](architecture.md#live-tune).
- **Where is Present print?** Compare the [paired Bridge action](versions/0.9.11/README.md) with [the third macro page and idle timer](versions/0.9.9/media/README.md#present-print-and-motor-release).
- **Which theme is this?** [ToyBox-Riot](versions/0.9.8/README.md) is the 50th theme. The zero-based selector displays 49.
- **What can I see in the Bridge?** Browse the [desktop and mobile layouts](versions/0.9.19/media/README.md) and [browser code](versions/0.9.19/source/Bridge/Web/).
- **How do the display tools work?** Compare the [first filament session](versions/0.8.7/README.md) with the [offline 205 °C experiment](versions/0.8.8/README.md).
- **Can it choose between cloud and local jobs?** [The two emulators](emulators.md) support research. A selector remains a proposal pending legal review and testing.

- **How did OrcaSlicer reach the ESP32?** [Alpha Moon and the Rust Moonraker API](moonraker.md) traces the change from the laptop Bridge to direct SD uploads, including the memory budget and bench results.
- **How does the display read the machine?** See [the monitor](versions/0.8.0/README.md) and [the controller records](../OEM%20Hardware%20Resource%20Repos/Toybox%20Alpha%20-%20ESP32%20and%20HC32F460/HC32F460/README.md).
- **Which software actually moved the printer?** Read [the failed first attempt](versions/0.8.1/README.md) before [the partial retry](versions/0.8.2/README.md).
- **Are stock backups available?** [Three extracted ESP32 applications](../OEM%20Hardware%20Resource%20Repos/Toybox%20Alpha%20-%20ESP32%20and%20HC32F460/README.md) are kept with the OEM resources. No HC32 firmware image was recovered.

Historical filenames and status strings may describe a device as ready, installed or enabled. They describe that test session only. Public source has been edited for privacy and cannot reproduce the private images byte for byte.

[Contributing](../../CONTRIBUTING.md) · [Project license](../../LICENSE) · [Version inventory](inventory.json)
