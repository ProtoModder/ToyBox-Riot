# Alpha Link · ToyBox-Riot

[Project home](../../README.md) · [Software](../readme.md) · [Hardware resources](../OEM%20Hardware%20Resource%20Repos/Toybox%20Alpha%20-%20ESP32%20and%20HC32F460/README.md) · [How the system works](architecture.md) · [What was sanitized](archive.md)

> [!WARNING]
> **Development archive only. Alpha Link is not ready for use.** It was built and compiled with AI assistance. There is no public loader. Do not flash these snapshots or use them to run a printer. The [0.8.2 shutdown warning and later rechecks](incident.md#follow-up-tests) do not establish physical heater isolation.

Alpha Link is ToyBox-Riot’s experimental firmware for the **ESP32 touchscreen** on the Toybox Alpha. The test unit had an ESP32-WROOM-32-series module on display PCB `C-00072-X-X-15` and a separate HC32F460 motion controller. The display received sliced files, showed live status and supervised a local job. The motion controller kept its factory firmware. [Identify the hardware](https://github.com/ProtoModder/ToyBox-Riot/wiki/firmware%E2%80%90guides#alpha-link).

**Which project fits the hardware?** A basic display with a separate Wi-Fi module belongs to the [Jailbreak investigation](../readme.md#factory-board). The [SKR Pico conversion](../readme.md#skr-pico-conversion) replaces the controller. Check the display board and the motion controller together before choosing a project.

**Which Alpha 1 generation?** [Gen 1.5 and Gen 2](../OEM%20Hardware%20Resource%20Repos/alpha-1-generations.md) share the Alpha Link development target. Check the PCB revision on each machine. The earlier Gen 1 ESP8266 layout requires separate firmware research.

## Alpha Link 0.9.22-dev · Desktop Bridge and Live Z

[Latest snapshot](versions/0.9.22-dev/README.md) · [What’s new](#whats-new) · [56 milestones](#version-archive) · [Emulators](emulators.md) · [Host checks](archive.md#host-only-checks)

The Desktop Bridge now shows **Live Z** beside the running job. It also compares two named plates, tracks usage beyond the last 32 results and flags interrupted jobs for review. The [Live Z 1 update](versions/0.9.22-dev/README.md#live-z-1) changed the Desktop interface. The ESP32 firmware still reports **0.9.22-dev**.

[![Live Z in the Desktop Bridge](versions/0.9.22-dev/media/bridge/overview.png)](versions/0.9.22-dev/media/bridge/dashboard.png)

| Printer home | Printing at 42% | Live Z at −0.05 mm |
|:---:|:---:|:---:|
| [![Printer home](versions/0.9.22-dev/media/panel/home-49.png)](versions/0.9.22-dev/media/panel/home-49.png) | [![Printing at 42%](versions/0.9.22-dev/media/panel/matched.png)](versions/0.9.22-dev/media/panel/matched.png) | [![Live Z at −0.05 mm](versions/0.9.22-dev/media/panel/z-active.png)](versions/0.9.22-dev/media/panel/z-active.png) |

*ToyBox-Riot, theme #50. The Bridge and printer display show the same simulated print at 42%. The saved offset is zero and the job adjustment is −0.05 mm.* [Full gallery](versions/0.9.22-dev/media/README.md) · [Phone view](versions/0.9.22-dev/media/bridge/live-phone.png)

<details>
<summary>Compare two plates, review an SD file and see the new printer controls</summary>

**Plates A and B.** The height map shows one plate. The comparison shows B minus A at each point, before print offsets.

| Height map | Difference between plates |
|:---:|:---:|
| [![Height map](versions/0.9.22-dev/media/bridge/height-map.png)](versions/0.9.22-dev/media/bridge/height-map.png) | [![Difference between plates](versions/0.9.22-dev/media/bridge/comparison.png)](versions/0.9.22-dev/media/bridge/comparison.png) |

**File review.** The paired Bridge can request a start after a successful check. Its approval applies to one file, works once and expires after two minutes.

| Selected SD file | After the Bridge check |
|:---:|:---:|
| [![Selected SD file](versions/0.9.22-dev/media/bridge/file.png)](versions/0.9.22-dev/media/bridge/file.png) | [![After the Bridge check](versions/0.9.22-dev/media/bridge/approve.png)](versions/0.9.22-dev/media/bridge/approve.png) |

**Printer display.** A new fine Z adjustment is required at a revisited point. The guided sequence lifts after the last reading.

| Guided grid | Revisit a point | New reading |
|:---:|:---:|:---:|
| [![Guided grid](versions/0.9.22-dev/media/panel/guide-center.png)](versions/0.9.22-dev/media/panel/guide-center.png) | [![Revisit a point](versions/0.9.22-dev/media/panel/mesh-arrival.png)](versions/0.9.22-dev/media/panel/mesh-arrival.png) | [![New reading](versions/0.9.22-dev/media/panel/mesh-adjusted.png)](versions/0.9.22-dev/media/panel/mesh-adjusted.png) |

[Upload destinations](versions/0.9.22-dev/media/bridge/upload.png) · [Usage totals](versions/0.9.22-dev/media/bridge/totals.png) · [Profile selection](versions/0.9.22-dev/media/panel/active-slot.png) · [Theme selector](versions/0.9.22-dev/media/bridge/themes.png)

</details>

## What's new

On [0.9.21-p9](versions/0.9.21-p9/README.md), the operator confirmed several completed prints, including a raftless print with mesh compensation and a saved Z offset. The same Alpha V1.5 went straight from p9 to [0.9.22-dev](versions/0.9.22-dev/README.md). The installation preserved all 15 SD jobs, the macros, both grids and their offsets. A full print started from the new Bridge still needs verification.

**Reading the patch numbers.** The archive uses the repaired p6 checkpoint. Both p10 and p11 were staged offline. The project called the next installation p12, but its embedded identifier is **0.9.22-dev**. The table follows the embedded versions.

| Build | What changed | Evidence |
|---|---|---|
| [0.9.21](versions/0.9.21/README.md) | Signed correction uses a 0.20 mm paper reference and a separate bank of saved profiles. | [Changes](versions/0.9.21/changes.md) · [Records](versions/0.9.21/logs/README.md) |
| [0.9.21-p1](versions/0.9.21-p1/README.md) | Current, Set and Last distinguish a new measurement from a previous reading. | [Changes](versions/0.9.21-p1/changes.md) · [Records](versions/0.9.21-p1/logs/README.md) |
| [0.9.21-p2](versions/0.9.21-p2/README.md) | The fixed contact and spread cutoffs give way to checks on actual travel. | [Changes](versions/0.9.21-p2/changes.md) · [Records](versions/0.9.21-p2/logs/README.md) |
| [0.9.21-p3](versions/0.9.21-p3/README.md) | The mesh correction stays in effect throughout a checked job. | [Changes](versions/0.9.21-p3/changes.md) · [Records](versions/0.9.21-p3/logs/README.md) |
| [0.9.21-p4](versions/0.9.21-p4/README.md) | Live Z adjusts the current print. Each saved profile has its own offset. | [Changes](versions/0.9.21-p4/changes.md) · [Records](versions/0.9.21-p4/logs/README.md) |
| [0.9.21-p5](versions/0.9.21-p5/README.md) | Home groups Files, Motion, Filament and Settings. The grid and point editor have separate pages. | [Changes](versions/0.9.21-p5/changes.md) · [Records](versions/0.9.21-p5/logs/README.md) |
| [0.9.21-p6](versions/0.9.21-p6/README.md) | Service controls act directly. Macro editing gains Undo, draft recovery and access to the previous set. | [Changes](versions/0.9.21-p6/changes.md) · [Records](versions/0.9.21-p6/logs/README.md) |
| [0.9.21-p7](versions/0.9.21-p7/README.md) | A new 0.10 mm reference uses separate profiles. Tune handles concurrent edits and spent layer rules. | [Changes](versions/0.9.21-p7/changes.md) · [Records](versions/0.9.21-p7/logs/README.md) |
| [0.9.21-p8](versions/0.9.21-p8/README.md) | Set or Update advances through nine positions. Individual editing remains available. | [Changes](versions/0.9.21-p8/changes.md) · [Records](versions/0.9.21-p8/logs/README.md) |
| [0.9.21-p9](versions/0.9.21-p9/README.md) | An unhomed bed can move down one step. The PLA reader handles coincident slicer vertices. | [Changes](versions/0.9.21-p9/changes.md) · [Records](versions/0.9.21-p9/logs/README.md) |
| [0.9.21-p10](versions/0.9.21-p10/README.md) | Profile selection reports loaded, active and busy states while the card is in use. | [Changes](versions/0.9.21-p10/changes.md) · [Records](versions/0.9.21-p10/logs/README.md) |
| [0.9.21-p11](versions/0.9.21-p11/README.md) | Assisted point return, exact saved totals and a one-use Bridge print approval. | [Changes](versions/0.9.21-p11/changes.md) · [Records](versions/0.9.21-p11/logs/README.md) |
| [0.9.22-dev](versions/0.9.22-dev/README.md) | Named plates, optional startup restore, upload destinations, persistent totals, pause countdown and inline Live Z. | [Changes](versions/0.9.22-dev/changes.md) · [Records](versions/0.9.22-dev/logs/README.md) |

### Earlier changes through 0.9.20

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

A direct OrcaSlicer upload can reach the display board’s SD card without the Bridge. The Desktop upload menu also offers laptop review or printer SD. **Neither upload destination starts or queues a print.** The [0.9.14 profiles](versions/0.9.14/source/profiles/README.md) are unpaired examples.

| Stage | What it means in 0.9.22-dev |
|---|---|
| Stored | A file in the laptop library is for review. The printer checks files on its SD card. |
| Checked | **Check file** verifies the file and its toolpath. Only one checked job is held at a time. Changing compensation clears it. |
| Approved | A successful [paired Bridge check](versions/0.9.21-p11/README.md#bridge-print-review) grants one use for that SD file within two minutes. |
| Started | **Heat + print** on the touchscreen or the paired Bridge can start motion and heating. The reader verifies each 4 KiB block again while streaming. |
| Recorded | The printer keeps 32 recent results and separate totals. An interruption remains visible for review. The job does not restart automatically. |

Other service controls and saved macro steps can act on the first tap. **Cancel print** still asks for confirmation. A pause has a 60-second window.

[Three upload paths](moonraker.md#how-the-transfer-path-changed) · [When the Bridge is required](moonraker.md#which-connection-does-what) · [Live status and tuning](moonraker.md#live-status-and-tuning)

### What the current hardware test covered

[0.9.22-dev](versions/0.9.22-dev/README.md#hardware-record-and-open-checks) passed application readback on 30 December 2026. The paired Bridge returned 22 existing history records. Both compensation and optional startup restore were off. During a separate Home, the monitor briefly showed offline while the controller reported busy. Homing finished with a valid position and acknowledgment in 11.669 seconds. Offset retention after restart and recovery on a second unit remain open.

## What happened on the bench

The [p9 trial](versions/0.9.21-p9/README.md#physical-evidence) distinguishes completed prints from a separate 113-layer preflight. On [0.9.21-p8](versions/0.9.21-p8/README.md), the saved grid in slot A matched all nine draft readings.

On [0.9.19-p3](versions/0.9.19-p3/README.md), two attempts stopped at homing before heat. [0.9.19-p4](versions/0.9.19-p4/README.md) corrected the reply parser. The [SD result](versions/0.9.19-p4/logs/Trial/completion.json) records a complete job, and the development notes report zero target and drive at the end. Independent heater power isolation remains unverified.

A supervised test of 0.8.2 produced a physical print. The operator paused, resumed and intentionally stopped at 5%. After 4,577 accepted commands, the immediate heater-off check raised a warning. The operator physically checked the printer and [confirmed a false positive](incident.md#operator-confirmed-false-positive). The target returned to zero and the measured temperature fell. The trial established physical printing on one unit. It did **not** establish clean cancellation, safe operation, completed print quality or compatibility with other units.

In a [later 0.8.6 trial](versions/0.8.6/README.md), the controller reported nonzero drive 80 ms after acknowledgment and zero drive at 285 and 445 ms. The supervised test ended early. We did not independently measure power cutoff.

[Read the incident timeline](incident.md) · [Review the ordered samples](versions/0.8.2/logs/Trial/retry-082.jsonl) · [Trace the reply parser](versions/0.8.2/source/src/stream.h)

[Compare cancellation on the original Pi host and Alpha Link](cancel-review.md) · [Proposed offline cases](cancel-cases.csv)

## Version archive

The 56 milestones cover 55 distinct ESP32 builds and one unpaired slicer package. The 763 evidence records include failures, repeated observations, offline rechecks and privacy summaries. Several records can cover one trial.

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
| [0.9.21](versions/0.9.21/README.md) | Folded-paper mesh reference | Installed. Jog Home and two fine Z requests were observed in telemetry. | [Source](versions/0.9.21/source/) · [12 records](versions/0.9.21/logs/README.md) |
| [0.9.21-p1](versions/0.9.21-p1/README.md) | Rechecking a mesh point | Installed. Recheck behavior tested offline. | [Source](versions/0.9.21-p1/source/) · [12 records](versions/0.9.21-p1/logs/README.md) |
| [0.9.21-p2](versions/0.9.21-p2/README.md) | Wider mesh range | Installed. Nine measured points matched across interfaces. | [Source](versions/0.9.21-p2/source/) · [12 records](versions/0.9.21-p2/logs/README.md) |
| [0.9.21-p3](versions/0.9.21-p3/README.md) | Full-height compensation | Installed. The operator observed compensation. | [Source](versions/0.9.21-p3/source/) · [12 records](versions/0.9.21-p3/logs/README.md) |
| [0.9.21-p4](versions/0.9.21-p4/README.md) | Live Z and saved offsets | Installed. Both saved profiles and the selected offset were verified. | [Source](versions/0.9.21-p4/source/) · [12 records](versions/0.9.21-p4/logs/README.md) |
| [0.9.21-p5](versions/0.9.21-p5/README.md) | Larger touchscreen controls | Offline build. No installation recorded. | [Source](versions/0.9.21-p5/source/) · [12 records](versions/0.9.21-p5/logs/README.md) |
| [0.9.21-p6](versions/0.9.21-p6/README.md) | Direct actions and draft recovery | Offline firmware revision. The repaired p6 checkpoint is archived here. | [Source](versions/0.9.21-p6/source/) · [12 records](versions/0.9.21-p6/logs/README.md) |
| [0.9.21-p7](versions/0.9.21-p7/README.md) | Single-sheet calibration and Tune fixes | Installed with a fresh single-sheet profile bank. | [Source](versions/0.9.21-p7/source/) · [12 records](versions/0.9.21-p7/logs/README.md) |
| [0.9.21-p8](versions/0.9.21-p8/README.md) | Guided nine-point calibration | Installed. Nine readings were saved and verified as profile A. | [Source](versions/0.9.21-p8/source/) · [12 records](versions/0.9.21-p8/logs/README.md) |
| [0.9.21-p9](versions/0.9.21-p9/README.md) | Bed down before Home and retract accounting | Installed. The operator confirmed multiple prints, including a raftless job. | [Source](versions/0.9.21-p9/source/) · [12 records](versions/0.9.21-p9/logs/README.md) |
| [0.9.21-p10](versions/0.9.21-p10/README.md) | Profile selection during downloads | Staged only. The paired unit remained on p9. | [Source](versions/0.9.21-p10/source/) · [12 records](versions/0.9.21-p10/logs/README.md) |
| [0.9.21-p11](versions/0.9.21-p11/README.md) | Assisted return and Bridge print review | Frozen offline candidate. The paired unit skipped p11. | [Source](versions/0.9.21-p11/source/) · [12 records](versions/0.9.21-p11/logs/README.md) |
| [0.9.22-dev](versions/0.9.22-dev/README.md) | Desktop Bridge, plate comparisons and print history | Installed on one Alpha V1.5. Live Z 1 updated the Desktop interface. | [Source](versions/0.9.22-dev/source/) · [12 records](versions/0.9.22-dev/logs/README.md) |

## Explore by Feature

- **Which offset will print?** See [the saved offset, Live Z and total](versions/0.9.22-dev/media/README.md#live-z-on-two-screens). [Profile restore](versions/0.9.22-dev/README.md#data-that-survives-a-restart) is optional.
- **When can the Bridge start a print?** Compare the [file review screens](versions/0.9.22-dev/media/README.md#upload-and-review) and the [approval rules](#uploads-and-print-control).
- **Where is the mesh stored?** Compare [both screens](versions/0.9.22-dev/media/README.md) and the [two SD profiles](architecture.md#jog-and-manual-mesh).
- **Did a job finish?** See the [p4 result](versions/0.9.19-p4/README.md) and the [earlier homing failures](versions/0.9.19-p3/README.md).
- **What can be checked?** See the [PLA parser](versions/0.9.12/README.md), [Print confirmation](versions/0.9.19-p1/README.md) and [file metadata](versions/0.9.16/README.md).
- **Which history is saved?** Compare [SD results](versions/0.9.17/README.md) with [browser measurements](versions/0.9.19/media/README.md#calibration-and-history).
- **What can Tune change?** Compare the [two drafts](versions/0.9.19/media/README.md#one-job-on-two-screens) with the [job checks](architecture.md#live-tune).
- **Where is Present print?** Compare the [paired Bridge action](versions/0.9.11/README.md) with [the third macro page and idle timer](versions/0.9.9/media/README.md#present-print-and-motor-release).
- **Which theme is this?** [ToyBox-Riot](versions/0.9.8/README.md) is the 50th theme. The zero-based selector displays 49.
- **What can I see in the Bridge?** Browse the [desktop and mobile layouts](versions/0.9.22-dev/media/README.md) and [browser code](versions/0.9.22-dev/source/Bridge/Web/).
- **How do the display tools work?** Compare the [first filament session](versions/0.8.7/README.md) with the [offline 205 °C experiment](versions/0.8.8/README.md).
- **Can it choose between cloud and local jobs?** [The two emulators](emulators.md) support research. A selector remains a proposal pending legal review and testing.

- **How did OrcaSlicer reach the ESP32?** [Alpha Moon and the Rust Moonraker API](moonraker.md) traces the change from the laptop Bridge to direct SD uploads, including the memory budget and bench results.
- **How does the display read the machine?** See [the monitor](versions/0.8.0/README.md) and [the controller records](../OEM%20Hardware%20Resource%20Repos/Toybox%20Alpha%20-%20ESP32%20and%20HC32F460/HC32F460/README.md).
- **Which software actually moved the printer?** Read [the failed first attempt](versions/0.8.1/README.md) before [the partial retry](versions/0.8.2/README.md).
- **Are stock backups available?** [Three extracted ESP32 applications](../OEM%20Hardware%20Resource%20Repos/Toybox%20Alpha%20-%20ESP32%20and%20HC32F460/README.md) are kept with the OEM resources. No HC32 firmware image was recovered.

Historical filenames and status strings may describe a device as ready, installed or enabled. They describe that test session only. Public source has been edited for privacy and cannot reproduce the private images byte for byte.

[Contributing](../../CONTRIBUTING.md) · [Project license](../../LICENSE) · [Version inventory](inventory.json)
