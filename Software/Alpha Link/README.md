# Alpha Link · ToyBox-Riot

[Project home](../../README.md) · [Software](../readme.md) · [Hardware resources](../OEM%20Hardware%20Resource%20Repos/Toybox%20Alpha%20-%20ESP32%20and%20HC32F460/README.md) · [How the system works](architecture.md) · [What was sanitized](archive.md)

> [!WARNING]
> **Development archive only. Alpha Link is not ready for use.** It was built and compiled with AI assistance. There is no public loader. Do not flash these snapshots or use them to run a printer. The [0.8.2 shutdown warning and later rechecks](incident.md#follow-up-tests) do not establish physical heater isolation.

Alpha Link is ToyBox-Riot’s experimental firmware for the **ESP32 touchscreen** on the Toybox Alpha. The test unit had an ESP32-WROOM-32-series module on display PCB `C-00072-X-X-15` and a separate HC32F460 motion controller. The display received sliced files, showed live status and supervised a local job. The motion controller kept its factory firmware. [Identify the hardware](https://github.com/ProtoModder/ToyBox-Riot/wiki/firmware%E2%80%90guides#alpha-link).

**Which project fits the hardware?** A basic display with a separate Wi-Fi module belongs to the [Jailbreak investigation](../readme.md#factory-board). The [SKR Pico conversion](../readme.md#skr-pico-conversion) replaces the controller. Check the display board and the motion controller together before choosing a project.

**Which Alpha 1 generation?** [Gen 1.5 and Gen 2](../OEM%20Hardware%20Resource%20Repos/alpha-1-generations.md) share the Alpha Link development target. Check the PCB revision on each machine. The earlier Gen 1 ESP8266 layout requires separate firmware research.

## Alpha Link 0.9.20 · Jog & mesh

[Latest snapshot](versions/0.9.20/README.md) · [What’s new](#whats-new) · [43 milestones](#version-archive) · [Emulators](emulators.md) · [Verification](archive.md)

**[0.9.19-p4 finished a physical print](versions/0.9.19-p4/README.md)** on the test printer. The operator confirmed the part. SD history recorded 62 of 62 layers, 124,340 commands and 1 h 17 min 31 s.

**[0.9.20 adds Jog & mesh](versions/0.9.20/README.md)** to the Bridge and touchscreen. They share a nine-point map and two profiles on SD. This build passed a live status check without motion. Physical jog direction, clearance and first-layer correction still need testing.

[![Bridge Jog and mesh, with a nine-point map and two SD profile slots](versions/0.9.20/media/bridge/mesh.png)](versions/0.9.20/media/README.md)

| Jog at Z 5.00 | Nine readings | SD profile A |
|:---:|:---:|:---:|
| [![Jog at Z 5.00](versions/0.9.20/media/panel/plate-jog.png)](versions/0.9.20/media/panel/plate-jog.png) | [![Nine readings](versions/0.9.20/media/panel/plate-grid.png)](versions/0.9.20/media/panel/plate-grid.png) | [![SD profile A](versions/0.9.20/media/panel/plate-save.png)](versions/0.9.20/media/panel/plate-save.png) |

*Offline Bridge and touchscreen captures in ToyBox-Riot, theme #50. Both screens show the same example map.* [Full gallery](versions/0.9.20/media/README.md) · [Phone layout](versions/0.9.20/media/bridge/mesh-mobile.png) · [Theme selector](versions/0.9.20/media/bridge/themes.png)

<details>
<summary>See the dashboard, homing review and print confirmation</summary>

[![Riot dashboard showing the Jog and mesh navigation item](versions/0.9.20/media/bridge/dashboard.png)](versions/0.9.20/media/bridge/dashboard.png)

| Idle page | Before homing | Home review |
|:---:|:---:|:---:|
| [![Idle page](versions/0.9.20/media/panel/jog-idle.png)](versions/0.9.20/media/panel/jog-idle.png) | [![Before homing](versions/0.9.20/media/panel/jog-locked.png)](versions/0.9.20/media/panel/jog-locked.png) | [![Home review](versions/0.9.20/media/panel/jog-confirm.png)](versions/0.9.20/media/panel/jog-confirm.png) |

| Print on the file page | Checked and awaiting a new tap |
|:---:|:---:|
| [![Print on the file page](versions/0.9.20/media/panel/print-cta.png)](versions/0.9.20/media/panel/print-cta.png) | [![Checked and awaiting a new tap](versions/0.9.20/media/panel/print-ready.png)](versions/0.9.20/media/panel/print-ready.png) |

The file check runs from **Print**. Starting a job still takes a fresh **Heat + print** tap on the touchscreen.

[Home all](versions/0.9.20/media/bridge/review.png) · [Present print](versions/0.9.20/media/bridge/present.png) · [One recorded point](versions/0.9.20/media/bridge/jog.png) · [SD library](versions/0.9.20/media/bridge/library.png) · [History](versions/0.9.20/media/bridge/history.png)

</details>

## What's new

The four patches and 0.9.20 were installed on the paired test unit on 28 December 2026. Each snapshot includes the matching Bridge and touchscreen code.

| Version | What changed | Review |
|---|---|---|
| [0.9.19-p1](versions/0.9.19-p1/README.md) | Print checks the file before a fresh Heat + print tap. The reader gains raft, variable layer and part fan support. | [Changes](versions/0.9.19-p1/changes.md) · [Evidence](versions/0.9.19-p1/logs/README.md) |
| [0.9.19-p2](versions/0.9.19-p2/README.md) | Home and retry distinguish residual warmth from heater output. Each paired action has one review. | [Changes](versions/0.9.19-p2/changes.md) · [Evidence](versions/0.9.19-p2/logs/README.md) |
| [0.9.19-p3](versions/0.9.19-p3/README.md) | The reader divides long extrusion moves without editing the SD file. | [Changes](versions/0.9.19-p3/changes.md) · [Evidence](versions/0.9.19-p3/logs/README.md) |
| [0.9.19-p4](versions/0.9.19-p4/README.md) | The home parser accepts a retained extruder counter. A supervised job finished all 62 layers. | [Changes](versions/0.9.19-p4/changes.md) · [Evidence](versions/0.9.19-p4/logs/README.md) |
| [0.9.20](versions/0.9.20/README.md) | Bridge and panel share nine readings and two SD profiles. Compensation fades with height. | [Changes](versions/0.9.20/changes.md) · [Evidence](versions/0.9.20/logs/README.md) |

### Earlier changes through 0.9.19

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

**The Bridge is optional for direct SD uploads.** The project recorded a direct OrcaSlicer upload to the printer. The [0.9.14 templates](versions/0.9.14/source/profiles/README.md) are unpaired examples for offline study. The later parser added raft layers, variable Z steps and part cooling.

```mermaid
flowchart TD
    O[OrcaSlicer] -->|Moonraker upload| P[Alpha Link ESP32]
    B[Optional Bridge UI] -.->|Monitoring and tools| P
    P -->|Stores file| S[(Printer SD card)]
    P <-->|UART| M[HC32 motion controller]
```

1. **Stored.** Both upload choices save the file. Neither queues a job.
2. **Checked.** On an unchecked file, **Print** runs integrity and toolpath checks. The firmware can hold one checked job per boot. Switching compensation on or off clears it.
3. **Confirmed.** The result offers **Heat + print**. A fresh touch is required. The reader checks each 4 KiB block again during streaming.
4. **Recorded.** The card keeps 32 recent results separately from Bridge temperature history and browser measurements.

[Three upload paths](moonraker.md#how-the-transfer-path-changed) · [When the Bridge is required](moonraker.md#which-connection-does-what) · [Live status and tuning](moonraker.md#live-status-and-tuning)

### What the current hardware test covered

[0.9.20](versions/0.9.20/README.md) reported its version on both surfaces, returned plate status and accepted an off request while compensation was already off. The movement, profile recovery and compensated replay tests ran offline. The [gallery](versions/0.9.20/media/README.md) uses synthetic readings.

## What happened on the bench

On [p3](versions/0.9.19-p3/README.md), two attempts stopped at homing before heat. [p4](versions/0.9.19-p4/README.md) corrected the reply parser. The [SD result](versions/0.9.19-p4/logs/Trial/completion.json) records a complete job, and the development notes report zero target and drive at the end. Independent heater power isolation remains unverified.

A supervised test of 0.8.2 produced a physical print. The operator paused, resumed and intentionally stopped at 5%. After 4,577 accepted commands, the immediate heater-off check raised a warning. The operator physically checked the printer and [confirmed a false positive](incident.md#operator-confirmed-false-positive). The target returned to zero and the measured temperature fell. The trial established physical printing on one unit. It did **not** establish clean cancellation, safe operation, completed print quality or compatibility with other units.

In a [later 0.8.6 trial](versions/0.8.6/README.md), the controller reported nonzero drive 80 ms after acknowledgment and zero drive at 285 and 445 ms. The supervised test ended early. We did not independently measure power cutoff.

[Read the incident timeline](incident.md) · [Review the ordered samples](versions/0.8.2/logs/Trial/retry-082.jsonl) · [Trace the reply parser](versions/0.8.2/source/src/stream.h)

[Compare cancellation on the original Pi host and Alpha Link](cancel-review.md) · [Proposed offline cases](cancel-cases.csv)

## Version archive

The 43 milestones cover 42 distinct ESP32 builds and one unpaired slicer package. The 607 evidence records include failures, repeated observations, offline rechecks and privacy summaries. Several records can cover one trial.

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
| [0.9.19-p1](versions/0.9.19-p1/README.md) | Print from the check result, rafts and part cooling | Installed. Fan operation and print start confirmed. | [Source](versions/0.9.19-p1/source/) · [11 records](versions/0.9.19-p1/logs/README.md) |
| [0.9.19-p2](versions/0.9.19-p2/README.md) | Warm retries and one Bridge confirmation | Installed. Warm starts were simulated. | [Source](versions/0.9.19-p2/source/) · [11 records](versions/0.9.19-p2/logs/README.md) |
| [0.9.19-p3](versions/0.9.19-p3/README.md) | Split long first-layer moves | Installed. File check passed. Two starts stopped at homing. | [Source](versions/0.9.19-p3/source/) · [11 records](versions/0.9.19-p3/logs/README.md) |
| [0.9.19-p4](versions/0.9.19-p4/README.md) | Homing fix and a completed 62-layer print | Installed. Operator confirmed a physical print. | [Source](versions/0.9.19-p4/source/) · [12 records](versions/0.9.19-p4/logs/README.md) |
| [0.9.20](versions/0.9.20/README.md) | XYZ jog and manual bed mesh | Installed. Status and already-off request verified without motion. | [Source](versions/0.9.20/source/) · [12 records](versions/0.9.20/logs/README.md) |

## Explore by Feature

- **Where is the mesh stored?** Compare [both screens](versions/0.9.20/media/README.md) and the [two SD profiles](architecture.md#jog-and-manual-mesh).
- **Did a job finish?** See the [p4 result](versions/0.9.19-p4/README.md) and the [earlier homing failures](versions/0.9.19-p3/README.md).
- **What can be checked?** See the [PLA parser](versions/0.9.12/README.md), [Print confirmation](versions/0.9.19-p1/README.md) and [file metadata](versions/0.9.16/README.md).
- **Which history is saved?** Compare [SD results](versions/0.9.17/README.md) with [browser measurements](versions/0.9.19/media/README.md#calibration-and-history).
- **What can Tune change?** Compare the [two drafts](versions/0.9.19/media/README.md#one-job-on-two-screens) with the [job checks](architecture.md#live-tune).
- **Where is Present print?** Compare the [paired Bridge action](versions/0.9.11/README.md) with [the third macro page and idle timer](versions/0.9.9/media/README.md#present-print-and-motor-release).
- **Which theme is this?** [ToyBox-Riot](versions/0.9.8/README.md) is the 50th theme. The zero-based selector displays 49.
- **What can I see in the Bridge?** Browse the [desktop and mobile layouts](versions/0.9.20/media/README.md) and [browser code](versions/0.9.20/source/Bridge/Web/).
- **How do the display tools work?** Compare the [first filament session](versions/0.8.7/README.md) with the [offline 205 °C experiment](versions/0.8.8/README.md).
- **Can it choose between cloud and local jobs?** [The two emulators](emulators.md) support research. A selector remains a proposal pending legal review and testing.

- **How did OrcaSlicer reach the ESP32?** [Alpha Moon and the Rust Moonraker API](moonraker.md) traces the change from the laptop Bridge to direct SD uploads, including the memory budget and bench results.
- **How does the display read the machine?** See [the monitor](versions/0.8.0/README.md) and [the controller records](../OEM%20Hardware%20Resource%20Repos/Toybox%20Alpha%20-%20ESP32%20and%20HC32F460/HC32F460/README.md).
- **Which software actually moved the printer?** Read [the failed first attempt](versions/0.8.1/README.md) before [the partial retry](versions/0.8.2/README.md).
- **Are stock backups available?** [Three extracted ESP32 applications](../OEM%20Hardware%20Resource%20Repos/Toybox%20Alpha%20-%20ESP32%20and%20HC32F460/README.md) are kept with the OEM resources. No HC32 firmware image was recovered.

Historical filenames and status strings may describe a device as ready, installed or enabled. They describe that test session only. Public source has been edited for privacy and cannot reproduce the private images byte for byte.

[Contributing](../../CONTRIBUTING.md) · [Project license](../../LICENSE) · [Version inventory](inventory.json)
