# How Alpha Link divides the work

[Archive](README.md) · [Trial timeline](incident.md) · [Publication and checks](archive.md)

> [!WARNING]
> **Development archive only. Alpha Link is not ready for use.** It was built and compiled with AI assistance. There is no public loader. Do not flash these snapshots or use them to run a printer. The [0.8.2 shutdown warning and later rechecks](incident.md#follow-up-tests) do not establish physical heater isolation.

## Four boundaries

```mermaid
flowchart LR
    O[OrcaSlicer] -->|file upload| H[ESP32 HTTP service]
    H --> R[Rust routes and response formatting]
    H -->|verified file transactions| D[LCD board SD card]
    L[Optional laptop Bridge] -.->|files, status and job requests| H
    D --> J[Local job reader]
    T[Touchscreen] -->|operator confirmation| J
    J --> U[UART owner]
    U <-->|serial commands and reports| M[Factory motion controller]
    U -->|samples and job state| T
```

In 0.9.22-dev, direct uploads to a ready SD card work without the Bridge. The web dashboard and laptop review library still depend on it. [Three diagrams](moonraker.md#how-the-transfer-path-changed) show how the receiver moved to the ESP32 in 0.6.0 and storage followed in 0.7.0. The supervised job stream first appeared in 0.8.1.

### Bridge UI and macros

The [Bridge](versions/0.9.22-dev/source/Bridge/bridge.py) serves the dashboard on loopback and separates it from the panel-facing adapter. Its [telemetry history](versions/0.9.22-dev/source/Bridge/telemetry.py) keeps samples and job transitions. The [browser viewer](versions/0.9.22-dev/source/Bridge/Web/viewer.js) draws extrusion paths locally. [Browse the screens](versions/0.9.22-dev/media/README.md).

The [macro editor](versions/0.9.22-dev/source/Bridge/Web/macros.js) retains drafts, offers Undo and can recover the previous set. The [Bridge protocol](versions/0.9.22-dev/source/Bridge/macros.py) checks the expected revision before writing and the [panel store](versions/0.9.22-dev/source/src/macro_store.h) reads back alternating copies. Syncing a set does not run it. Selecting an individual saved step can run it immediately.

The [restricted console](versions/0.9.22-dev/source/Bridge/commands.py) offers six idle queries and a short list of service operations. Since [0.9.21-p6](versions/0.9.21-p6/README.md), some actions can take effect on the first tap. The [ESP32 worker](versions/0.9.22-dev/source/src/remote_job.h) checks machine state separately. A Bridge acknowledgment alone cannot establish physical movement. Cancel print retains a separate prompt.

The [Desktop views](versions/0.9.22-dev/source/Bridge/Web/operations.js) add plate names, usage totals, inspection reminders and a choice of upload destinations. The operator can review interrupted jobs. No screen can restore a motion stream from a history row.

The [service and printer emulators](emulators.md) run separately. A cloud or local source selector is outside the 0.9.22-dev data path.

### Live Tune

For a running job, the [paired Bridge](versions/0.9.22-dev/source/Bridge/tune.py) and [touchscreen](versions/0.9.22-dev/source/src/tune_screen.h) can each submit a draft. The [Rust API](versions/0.9.22-dev/source/api/src/live.rs) validates the requested fields and session. The [job manager](versions/0.9.22-dev/source/src/job.c) checks the current phase and revision before accepting an edit. The [stream worker](versions/0.9.22-dev/source/src/stream.h) reports applied values separately. The saved file stays unchanged.

A layer rule can pause once, restore full speed or [restore both](versions/0.9.18/README.md) 100% XY speed and 210 °C. The action needs a following layer boundary. A changed job invalidates the previous draft. [See both Tune views](versions/0.9.19/media/README.md#one-job-on-two-screens). The [four routine templates](versions/0.9.9/README.md#routine-templates) populate the macro editor independently of Tune.

[Live Z 1](versions/0.9.22-dev/source/Bridge/Web/tune.js) shows three numbers on the dashboard and in Jog & mesh. The saved profile offset plus the temporary adjustment equals the displayed total. Live Z accepts a single pending adjustment and has its own revision. In the [matched example](versions/0.9.22-dev/media/README.md#live-z-on-two-screens) the values are 0.00, −0.05 and −0.05 mm. After completion or clean cancellation a separate save action stores the previous total as an absolute offset. It does not add the adjustment twice.

### Position and idle state

[Present print](versions/0.9.6/README.md) uses a recent verified position reference. A coordinate reply alone cannot establish it. Below Z90, the routine moves in segments to Z90. At or above Z90 it leaves Z unchanged. The final home covers X and Y only. The [five-minute idle timer](versions/0.9.7/README.md) runs on the ESP32, independent of the dashboard. Motor release invalidates that reference. [Filtered countdown samples](versions/0.9.7/logs/Trial/countdown.csv)

The [paired presentation request](versions/0.9.11/README.md) uses the same position reference as the panel. Starting with [p2](versions/0.9.19-p2/README.md), the controller must report a fresh idle state with zero heater target and drive. The nozzle may still be hot. The operator observed one presentation on 0.9.11. The current build still needs physical checks at different heights.

### Jog and manual mesh

The [Bridge](versions/0.9.22-dev/source/Bridge/Web/plate.js) and [display](versions/0.9.22-dev/source/src/plate_screen.h) share a draft of nine manual readings. The guided sequence starts in the center. Individual editing remains available. On a return visit, the [jog worker](versions/0.9.22-dev/source/src/jog_run.h) leaves a margin. Update needs a fresh fine adjustment. The final point ends with a lift. A limited bed-down action before homing does not establish position.

| State | What changes |
|---|---|
| Draft | The [single-sheet reference](versions/0.9.21-p7/README.md) is 0.10 mm. It uses a separate bank from the earlier folded-paper reference. |
| Saved A or B | The [SD store](versions/0.9.22-dev/source/src/plate_store.h) keeps a grid and a signed offset per slot. **Load grid** copies a grid into the draft. |
| Enabled | **Enable** selects a saved map for compensation. A busy card, a loaded draft and an active profile have distinct [display states](versions/0.9.21-p10/media/README.md). |
| On restart | [Startup restore](versions/0.9.22-dev/source/src/plate_pin.h) defaults to off. A matching card, slot, grid, revision and offset are required. An unresolved interruption blocks restoration. |

The [Rust grid](versions/0.9.22-dev/source/api/src/plate.rs) interpolates across the measured area and holds the nearest edge value outside it. [p2](versions/0.9.21-p2/README.md) replaced fixed contact and spread cutoffs with travel checks. Since [p3](versions/0.9.21-p3/README.md), correction applies at every layer without fading. File checking and streaming use the same correction. The original SD file remains unchanged. The [plate comparison](versions/0.9.22-dev/media/README.md#two-plates-and-a-shared-grid) shows the difference in readings before print offsets.

### Display and input

The driver configures a 320 × 240 display. In the archived [panel code](versions/0.9.22-dev/source/src/panel.c), display selection uses GPIO0, data/command GPIO5, clock GPIO12, MOSI GPIO22, backlight GPIO23, touch selection GPIO32 and MISO GPIO39. The LCD and touch devices share SPI. The software configures 20 MHz for the LCD and 2 MHz for touch. These are values in the tested code, not a verified schematic or a wiring guide.

The [UI](versions/0.9.22-dev/source/src/ui.c) groups Files, Motion, Filament and Settings on Home. It separates the grid from the point editor. The [print screen](versions/0.9.22-dev/source/src/print_screen.h) renders an immutable view of the latest known job. Simulation can check target rectangles, formatting and transitions. It cannot measure physical alignment or establish whether a mechanical move succeeded.

### File API

[Alpha Moon and OrcaSlicer](moonraker.md) documents the original ESP32 resource budget, the C and Rust boundary and the move from the laptop library to SD storage. The design kept the slicer interface independent of the motion controller.

The [Rust library](versions/0.9.22-dev/source/api/src/lib.rs) and [C HTTP layer](versions/0.9.22-dev/source/src/moon.c) share a fixed memory layout. Keep the C size checks and [Rust layout tests](versions/0.9.22-dev/source/api/src/tests.rs) together. The reported service is a limited Moonraker-compatible subset. There is no Klipper host, general-purpose command console or full Moonraker implementation.

| Surface | Meaning in the late builds |
|---|---|
| `/server/info` | Discovery and the limits of the subset |
| `/server/files/roots`, `/server/files/list` | Storage visibility and records, dependent on store readiness |
| `/server/files/metadata` | Stored identity and, for checked files, `alpha_checked`, layers, estimated time and filament total |
| `/server/files/upload` | Multipart transfer and validation. Print and queue flags do not authorize a start. |
| `/alpha/status` | UI, storage, controller and job snapshots. Version 0.8.2 adds fault provenance. |
| Printer info, object queries and WebSocket | Six supported objects and one read-only subscription client in 0.9.22-dev |
| Tune, pause, resume and cancel | Paired client, current job revision and permitted job phase required. |
| Paired SD review | A successful Bridge check issues file-specific approval for one start within two minutes. Only an explicit Heat + print request can use it. |

A client must distinguish an HTTP response, a stored file, a prepared selection, an active job and physical motion. Success at any one step leaves the others unproven.

### Local storage and trust

The [card implementation](versions/0.9.22-dev/source/src/card.c) guards access to the LCD board’s store. Its available space, upload ceiling and 64 metadata slots are distinct limits. A download matching the original demonstrates byte preservation. It says nothing about whether the commands are appropriate for the machine.

The original physical trial used one file with a whole-file identity and 794 block digests. The prepared plan differed from the original slicer submission. The two were kept as separate records. General G-code execution is outside the evidence here. The private job and generated identity table have been excluded.

### Checked files and history

The [PLA parser](versions/0.9.22-dev/source/api/src/pla.rs) accepts a restricted input format. The [SD verifier](versions/0.9.22-dev/source/src/checked_sd.h) checks the upload digest, then records temporary hashes for 4 KiB blocks. Only one checked job can be held at a time during a boot. A new check, card removal or a failed integrity check replaces or clears that state. The touchscreen separates **Check file** and **Heat + print**. The [paired file review](versions/0.9.22-dev/source/Bridge/Web/desk.js) also separates checking and starting. A file upload, a preview or an expired approval cannot start a print. Changing compensation clears the checked file. The [reader](versions/0.9.22-dev/source/src/stream.h) verifies blocks again during execution.

The [SD plan](versions/0.9.22-dev/source/src/sd_plan.h) tracks the job’s own layers and available Z clearance. A canceled check must discard incomplete permission before releasing storage. The [0.9.19 hardware check](versions/0.9.19/README.md) ended before printing. The [p3 reader](versions/0.9.19-p3/README.md) addressed long, slow extrusion moves. The [p4 reply parser](versions/0.9.19-p4/README.md) allowed the supervised job to pass homing and finish 62 layers.

| Record | Location | What it keeps |
|---|---|---|
| [Job results](versions/0.9.22-dev/source/src/print_log.h) | Printer SD | 32 CRC-protected records ordered by sequence. Printing time and total duration are separate. |
| [Usage and interruptions](versions/0.9.22-dev/source/src/continuity.h) | Printer SD | Totals survive rotation of the 32 results. An unfinished job leaves a review record. |
| [Temperature history](versions/0.9.22-dev/source/Bridge/telemetry.py) | Bridge | Temperature samples and job transitions |
| [Calibration](versions/0.9.22-dev/source/Bridge/Web/calibration.js) | Browser | Last 20 measurement sets for a 20 × 20 × 10 mm block, with CSV export |

### Factory controller

The [monitor](versions/0.9.22-dev/source/src/monitor.c) owns the UART and publishes temperature and controller time. [Job control](versions/0.9.22-dev/source/src/job.c) isolates user actions from progress updates. The [stream](versions/0.9.22-dev/source/src/stream.h) keeps a single outstanding line and waits for explicit acknowledgement. The motion controller can queue accepted work, so accepted command count is not a position sensor.

During a [0.9.22-dev Home](versions/0.9.22-dev/README.md#hardware-record-and-open-checks), the temperature sample expired before the motion controller finished its reply. Five busy reports preceded a valid position and acknowledgment at 11.669 seconds. The monitor briefly showed offline. Distinguishing a busy controller from a lost connection remains open.

A future backend needs separate definitions for file readiness, homing state, active job, cancellation, heater demand and confirmed off. Keep the client contract independent of whether those facts came from the HC32 or another controller. A value that has not been measured must remain unknown. No alternate backend was validated here.
