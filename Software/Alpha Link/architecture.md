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
    L[Optional laptop Bridge] -.->|appearance, files and status| H
    D --> J[Local job reader]
    T[Touchscreen] -->|operator confirmation| J
    J --> U[UART owner]
    U <-->|serial commands and reports| M[Factory motion controller]
    U -->|samples and job state| T
```

In 0.9.1, direct uploads to a ready SD card work without the Bridge. The web dashboard and laptop review library still depend on it. [Three diagrams](moonraker.md#how-the-transfer-path-changed) show how the receiver moved to the ESP32 in 0.6.0 and storage followed in 0.7.0. The supervised job stream first appeared in 0.8.1.

### Bridge UI and macros

The [Bridge](versions/0.9.1/source/Bridge/bridge.py) serves the dashboard on loopback and separates it from the panel-facing adapter. Its [telemetry history](versions/0.9.1/source/Bridge/telemetry.py) keeps samples and job transitions. The [browser viewer](versions/0.9.1/source/Bridge/Web/viewer.js) draws extrusion paths locally. [Browse the screens](versions/0.9.1/media/README.md).

The [editor](versions/0.9.1/source/Bridge/Web/macros.js) works with a fixed set of operations. The [Bridge protocol](versions/0.9.1/source/Bridge/macros.py) checks the expected revision before writing. The [panel store](versions/0.9.1/source/src/macro_store.h) reads back alternating copies. A sync does not run a macro. [The touchscreen](versions/0.9.1/source/src/macro_screen.h) prompts for each step. [Home all](versions/0.9.1/source/src/tools_run.h) rechecks the cold state between homing and the 5 mm lift.

The [service and printer emulators](emulators.md) run separately. A cloud or local source selector is outside the 0.9.1 data path.

### Display and input

The driver configures a 320 × 240 display. In the late [panel code](versions/0.8.2/source/src/panel.c), display selection uses GPIO0, data/command GPIO5, clock GPIO12, MOSI GPIO22, backlight GPIO23, touch selection GPIO32 and MISO GPIO39. The LCD and touch devices share SPI. The software configures 20 MHz for the LCD and 2 MHz for touch. These are values in the tested code, not a verified schematic or a wiring guide.

The [UI](versions/0.8.2/source/src/ui.c) owns page transitions and action confirmation. The [print screen](versions/0.8.2/source/src/print_screen.h) renders an immutable view of the latest known job. Simulation can check target rectangles, formatting and transitions. It cannot measure physical alignment or establish whether a mechanical move succeeded.

### File API

[Alpha Moon and OrcaSlicer](moonraker.md) documents the original ESP32 resource budget, the C and Rust boundary and the move from the laptop library to SD storage. The design kept the slicer interface independent of the motion controller.

The [Rust library](versions/0.8.2/source/api/src/lib.rs) and [C HTTP layer](versions/0.8.2/source/src/moon.c) share a fixed memory layout. Keep the C size checks and [Rust layout tests](versions/0.8.2/source/api/src/tests.rs) together. The reported service is a limited Moonraker-compatible subset. There is no Klipper host, general-purpose command console or full Moonraker implementation.

| Surface | Meaning in the late builds |
|---|---|
| `/server/info` | Discovery and the limits of the subset |
| `/server/files/roots`, `/server/files/list` | Storage visibility and records, dependent on store readiness |
| `/server/files/metadata` | Lookup by the stored identity |
| `/server/files/upload` | Multipart transfer and validation. Print and queue flags do not authorize a start. |
| `/alpha/status` | UI, storage, controller and job snapshots. Version 0.8.2 adds fault provenance. |

A client must distinguish an HTTP response, a stored file, a prepared selection, an active job and physical motion. Success at any one step leaves the others unproven.

### Local storage and trust

The [card implementation](versions/0.8.2/source/src/card.c) guards access to the LCD board’s store. Its available space, upload ceiling and 64 metadata slots are distinct limits. A download matching the original demonstrates byte preservation. It says nothing about whether the commands are appropriate for the machine.

The original physical trial used one file with a whole-file identity and 794 block digests. The prepared plan differed from the original slicer submission. The two were kept as separate records. General G-code execution is outside the evidence here. The private job and generated identity table have been excluded.

### Factory controller

The [monitor](versions/0.8.2/source/src/monitor.c) owns the UART and publishes temperature and controller time. [Job control](versions/0.8.2/source/src/job.c) isolates user actions from progress updates. The [stream](versions/0.8.2/source/src/stream.h) keeps a single outstanding line and waits for explicit acknowledgement. The motion controller can queue accepted work, so accepted command count is not a position sensor.

A future backend needs separate definitions for file readiness, homing state, active job, cancellation, heater demand and confirmed off. Keep the client contract independent of whether those facts came from the HC32 or another controller. A value that has not been measured must remain unknown. No alternate backend was validated here.
