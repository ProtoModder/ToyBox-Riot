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

In 0.9.20, direct uploads to a ready SD card work without the Bridge. The web dashboard and laptop review library still depend on it. [Three diagrams](moonraker.md#how-the-transfer-path-changed) show how the receiver moved to the ESP32 in 0.6.0 and storage followed in 0.7.0. The supervised job stream first appeared in 0.8.1.

### Bridge UI and macros

The [Bridge](versions/0.9.20/source/Bridge/bridge.py) serves the dashboard on loopback and separates it from the panel-facing adapter. Its [telemetry history](versions/0.9.20/source/Bridge/telemetry.py) keeps samples and job transitions. The [browser viewer](versions/0.9.20/source/Bridge/Web/viewer.js) draws extrusion paths locally. [Browse the screens](versions/0.9.20/media/README.md).

The [editor](versions/0.9.20/source/Bridge/Web/macros.js) works with a fixed set of operations. The [Bridge protocol](versions/0.9.20/source/Bridge/macros.py) checks the expected revision before writing. The [panel store](versions/0.9.20/source/src/macro_store.h) reads back alternating copies. A sync does not run a macro. The [touchscreen](versions/0.9.20/source/src/macro_screen.h) prompts for each step. Since [0.9.10](versions/0.9.10/README.md), the paired laptop can also request a saved step after a separate confirmation. An unsaved draft cannot execute. Feed and retract require physical taps. [Home all](versions/0.9.20/source/src/tools_run.h) rechecks the heater-off state between homing and the 5 mm lift.

The [restricted console](versions/0.9.20/source/Bridge/commands.py) offers six idle queries. The [p2 review](versions/0.9.19-p2/README.md) uses one confirmation per service action or saved step. Jogging has a separate set of controls. The [ESP32 worker](versions/0.9.20/source/src/remote_job.h) rechecks the machine state. Browser confirmation alone cannot establish that a move took place.

The [service and printer emulators](emulators.md) run separately. A cloud or local source selector is outside the 0.9.20 data path.

### Live Tune

A local print starts at the touchscreen. For a running job, the [paired Bridge](versions/0.9.20/source/Bridge/tune.py) and [touchscreen](versions/0.9.20/source/src/tune_screen.h) can each submit a draft. The [Rust API](versions/0.9.20/source/api/src/live.rs) validates the requested fields and session. The [job manager](versions/0.9.20/source/src/job.c) checks the current phase and revision before accepting an edit. The [stream worker](versions/0.9.20/source/src/stream.h) reports applied values separately. The saved file stays unchanged.

A layer rule can pause once, restore full speed or [restore both](versions/0.9.18/README.md) 100% XY speed and 210 °C. The action needs a following layer boundary. A changed job invalidates the previous draft. [See both Tune views](versions/0.9.19/media/README.md#one-job-on-two-screens). The [four routine templates](versions/0.9.9/README.md#routine-templates) populate the macro editor independently of Tune.

### Position and idle state

[Present print](versions/0.9.6/README.md) uses a recent verified position reference. A coordinate reply alone cannot establish it. Below Z90, the routine moves in segments to Z90. At or above Z90 it leaves Z unchanged. The final home covers X and Y only. The [five-minute idle timer](versions/0.9.7/README.md) runs on the ESP32, independent of the dashboard. Motor release invalidates that reference. [Filtered countdown samples](versions/0.9.7/logs/Trial/countdown.csv)

The [paired presentation request](versions/0.9.11/README.md) uses the same position reference as the panel. Starting with [p2](versions/0.9.19-p2/README.md), the controller must report a fresh idle state with zero heater target and drive. The nozzle may still be hot. The 20-second confirmation cannot extend the reference lifetime. The operator observed one presentation on 0.9.11. The final build still needs physical checks at different heights.

### Jog and manual mesh

The [Bridge view](versions/0.9.20/source/Bridge/Web/plate.js) and [panel pages](versions/0.9.20/source/src/plate_screen.h) display one ESP32 draft. The [plate report](versions/0.9.20/source/src/plate_http.h) includes position, reference time, draft, stored maps and active slot. The [Bridge adapter](versions/0.9.20/source/Bridge/plate.py) uses typed requests. The [motion worker](versions/0.9.20/source/src/jog_run.h) processes one action at a time. It checks reported position and step counts before recording a point. A controller reply cannot verify actual travel.

| State | Meaning |
|---|---|
| Draft | Nine possible readings, rear row first. The front is at the bottom of both screens. |
| Slots A and B | The [SD store](versions/0.9.20/source/src/plate_store.h) verifies writes against alternating records. Saving and loading leave compensation unchanged. |
| Active profile | Explicit selection for checked jobs. Changing compensation invalidates the previous file check. Reboot leaves compensation off. |

The [Rust grid](versions/0.9.20/source/api/src/plate.rs) interpolates between measured contacts. It holds edge values outside the grid, applies the full correction through 1 mm, then fades it out by 5 mm. Logical coordinates and original SD bytes stay unchanged. The [example map](versions/0.9.20/media/README.md) uses synthetic heights. Physical direction, clearance and correction remain unverified.

### Display and input

The driver configures a 320 × 240 display. In the archived [panel code](versions/0.9.20/source/src/panel.c), display selection uses GPIO0, data/command GPIO5, clock GPIO12, MOSI GPIO22, backlight GPIO23, touch selection GPIO32 and MISO GPIO39. The LCD and touch devices share SPI. The software configures 20 MHz for the LCD and 2 MHz for touch. These are values in the tested code, not a verified schematic or a wiring guide.

The [UI](versions/0.9.20/source/src/ui.c) owns page transitions and action confirmation. The [print screen](versions/0.9.20/source/src/print_screen.h) renders an immutable view of the latest known job. Simulation can check target rectangles, formatting and transitions. It cannot measure physical alignment or establish whether a mechanical move succeeded.

### File API

[Alpha Moon and OrcaSlicer](moonraker.md) documents the original ESP32 resource budget, the C and Rust boundary and the move from the laptop library to SD storage. The design kept the slicer interface independent of the motion controller.

The [Rust library](versions/0.9.20/source/api/src/lib.rs) and [C HTTP layer](versions/0.9.20/source/src/moon.c) share a fixed memory layout. Keep the C size checks and [Rust layout tests](versions/0.9.20/source/api/src/tests.rs) together. The reported service is a limited Moonraker-compatible subset. There is no Klipper host, general-purpose command console or full Moonraker implementation.

| Surface | Meaning in the late builds |
|---|---|
| `/server/info` | Discovery and the limits of the subset |
| `/server/files/roots`, `/server/files/list` | Storage visibility and records, dependent on store readiness |
| `/server/files/metadata` | Stored identity and, for checked files, `alpha_checked`, layers, estimated time and filament total |
| `/server/files/upload` | Multipart transfer and validation. Print and queue flags do not authorize a start. |
| `/alpha/status` | UI, storage, controller and job snapshots. Version 0.8.2 adds fault provenance. |
| Printer info, object queries and WebSocket | Six supported objects and one read-only subscription client in 0.9.20 |
| Tune, pause, resume and cancel | Paired client, current job revision and permitted job phase required. No remote start. |

A client must distinguish an HTTP response, a stored file, a prepared selection, an active job and physical motion. Success at any one step leaves the others unproven.

### Local storage and trust

The [card implementation](versions/0.9.20/source/src/card.c) guards access to the LCD board’s store. Its available space, upload ceiling and 64 metadata slots are distinct limits. A download matching the original demonstrates byte preservation. It says nothing about whether the commands are appropriate for the machine.

The original physical trial used one file with a whole-file identity and 794 block digests. The prepared plan differed from the original slicer submission. The two were kept as separate records. General G-code execution is outside the evidence here. The private job and generated identity table have been excluded.

### Checked files and history

The [PLA parser](versions/0.9.20/source/api/src/pla.rs) accepts a restricted input format. The [SD verifier](versions/0.9.20/source/src/checked_sd.h) checks the upload digest, then records temporary hashes for 4 KiB blocks. At most one job is checked per boot. A new check, card removal or a failed integrity check replaces or clears that state. Since [p1](versions/0.9.19-p1/README.md), the Print action checks a new file. Its result requires a fresh Heat + print tap. Enabling or disabling compensation clears the checked file. The [reader](versions/0.9.20/source/src/stream.h) verifies blocks again during execution.

The [SD plan](versions/0.9.20/source/src/sd_plan.h) tracks the job’s own layers and available Z clearance. A canceled check must discard incomplete permission before releasing storage. The [0.9.19 hardware check](versions/0.9.19/README.md) ended before printing. The [p3 reader](versions/0.9.19-p3/README.md) addressed long, slow extrusion moves. The [p4 reply parser](versions/0.9.19-p4/README.md) allowed the supervised job to pass homing and finish 62 layers.

| Record | Location | What it keeps |
|---|---|---|
| [Job results](versions/0.9.20/source/src/print_log.h) | Printer SD | 32 CRC-protected records ordered by sequence. Printing time and total duration are separate. |
| [Temperature history](versions/0.9.20/source/Bridge/telemetry.py) | Bridge | Temperature samples and job transitions |
| [Calibration](versions/0.9.20/source/Bridge/Web/calibration.js) | Browser | Last 20 measurement sets for a 20 × 20 × 10 mm block, with CSV export |

### Factory controller

The [monitor](versions/0.9.20/source/src/monitor.c) owns the UART and publishes temperature and controller time. [Job control](versions/0.9.20/source/src/job.c) isolates user actions from progress updates. The [stream](versions/0.9.20/source/src/stream.h) keeps a single outstanding line and waits for explicit acknowledgement. The motion controller can queue accepted work, so accepted command count is not a position sensor.

A future backend needs separate definitions for file readiness, homing state, active job, cancellation, heater demand and confirmed off. Keep the client contract independent of whether those facts came from the HC32 or another controller. A value that has not been measured must remain unknown. No alternate backend was validated here.
