# Alpha Moon · How OrcaSlicer reached the ESP32

[Alpha Link](README.md) · [First Rust implementation](versions/0.6.0/source/api/src/lib.rs) · [Bridge UI](versions/0.9.22-dev/media/README.md) · [Current file API](architecture.md#file-api)

**The Bridge is optional for direct SD uploads in 0.9.22-dev.** The ESP32 can store a file directly on a ready card. The project recorded direct OrcaSlicer upload to printer SD in the 0.9.19-p4 workflow. Upload never starts the machine. The paired Bridge now has a separate SD file review and start request. [Compare the three diagrams](#how-the-transfer-path-changed) · [Compare the presets](#which-connection-does-what)

In Alpha Link 0.3.0, OrcaSlicer sent files to the laptop. By 0.6.0, it could address the touchscreen board directly. We called the new path **Alpha Moon**. We implemented the Moonraker discovery and file operations OrcaSlicer needed in a small Rust library on the ESP32. The factory HC32F460 continued to handle motion.

## Why a small Rust library?

Two constraints shaped the 0.5.0 design review. The ESP32 had limited space alongside Wi-Fi and the touchscreen, and we wanted to keep the slicer interface stable if we later changed motion controllers.

The [upstream Moonraker server](https://github.com/Arksine/moonraker#readme) runs in Python with Tornado and talks to Klippy over a Unix domain socket. Its [installation guide](https://moonraker.readthedocs.io/en/latest/installation/) describes a Linux host. Our display board ran ESP-IDF and FreeRTOS. We kept those drivers and implemented a subset of the HTTP API instead of bringing that host environment onto the display.

| Resource at the 0.5.0 decision point | What the team knew |
|---|---|
| Total flash | 4 MiB shared by firmware, settings and storage |
| Alpha Link application slot | [1,966,080 bytes](versions/0.5.0/source/partitions.csv), with a separate slot retained for the factory application |
| Space left in that slot | [988,192 bytes used](versions/0.5.0/README.md), leaving **977,888 bytes** (about 955 KiB) |
| Working memory | No external PSRAM enabled. The build report could not tell us how much heap would remain once Wi-Fi, sockets and tasks were active. |

The review identified a resource budget and a runtime mismatch. We have no measured size for a full Moonraker build on this board. The feasibility review recommended a focused API from the outset.

## How the transfer path changed

Single solid arrows trace the file transfer. Dotted arrows show previews and management features. The UART connection in the last diagram carries controller commands and reports, separately from the upload.

### 0.3.0–0.5.0 · The Bridge received the upload

```mermaid
flowchart TD
    O[OrcaSlicer] -->|OctoPrint upload| B[Bridge on laptop]
    B -->|Stores file| L[(Laptop library)]
    B -.->|File list and previews| P[ESP32 touchscreen]
```

The [laptop Bridge](versions/0.3.0/source/Bridge/bridge.py) accepted the file through its OctoPrint-compatible receiver and kept it in the review library. The touchscreen displayed a list and previews. **The Bridge had to be running to receive the upload.**

### 0.6.0–0.6.1 · The printer received the upload

```mermaid
flowchart TD
    O[OrcaSlicer] -->|Moonraker upload| P[Alpha Link ESP32]
    P -->|Forwards file| B[Bridge on laptop]
    B -->|Stores file| L[(Laptop library)]
```

[0.6.0](versions/0.6.0/README.md) moved the Moonraker-compatible endpoint to the ESP32. OrcaSlicer could now address the printer directly, but **the Bridge was still required for storage**. With the laptop offline the ESP32 could [answer discovery requests](versions/0.6.0/logs/Installation/offline.txt) without accepting files. [0.6.1](versions/0.6.1/README.md) verified uploads and metadata under load.

### 0.7.0–0.9.22-dev · The printer received and stored the upload

```mermaid
flowchart TD
    O[OrcaSlicer] -->|Moonraker upload| P[Alpha Link ESP32]
    B[Optional Bridge UI] -.->|Monitoring and tools| P
    P -->|Stores file| S[(Printer SD card)]
    P <-->|UART| M[HC32 motion controller]
```

[0.7.0](versions/0.7.0/README.md) moved storage to the display board’s SD card. **The Bridge became optional for direct uploads.** In [0.9.22-dev](versions/0.9.22-dev/source/src/moon.c) the ESP32 writes to the card when it reports ready. The separate UART link lets the display talk to the factory controller. Uploading alone never starts a print.

## Which connection does what?

| OrcaSlicer connection | Destination | Does the Bridge need to run? |
|---|---|---|
| **Alpha Moon** · Moonraker (Klipper), previously labeled **Alpha Moon - Review Only** | ESP32 on port 7125 → ready printer SD card | **No** |
| **Alpha Link - Review Only** · OctoPrint | Laptop on loopback port 8766 → laptop review library | **Yes** |

The [0.9.14 package](versions/0.9.14/source/profiles/README.md) contains machine, process and PLA definitions for the restricted parser. The generic machine profile names the Moonraker protocol. It has no paired address. The 0.9.22-dev Machine page lists **Alpha Link PLA 0.4** and **0.20 Standard** for this path.

The [Desktop upload dialog](versions/0.9.22-dev/source/Bridge/Web/desk.js) is separate from those two OrcaSlicer presets. **Laptop · review only** stores the file in the library. The matching panel also offers a **printer SD** destination. Neither choice issues a start request. [Compare the file screens](versions/0.9.22-dev/media/README.md#upload-and-review).

If the card is unavailable, the [firmware checks storage status](versions/0.9.22-dev/source/src/moon.c). A compatible online Bridge can provide storage in some states. A card fault or unavailable store can cause rejection. A successful connection test alone does not establish where a file was saved.

## Live status and tuning

[0.9.9](versions/0.9.9/README.md) adds a limited job interface alongside the existing upload path. The [Rust code](versions/0.9.22-dev/source/api/src/live.rs) selects fields and formats replies. The [ESP32 transport](versions/0.9.22-dev/source/src/moon_live.h) handles HTTP and one read-only WebSocket client. The [Bridge](versions/0.9.22-dev/source/Bridge/tune.py) checks for a compatible panel.

| Interface | Limit |
|---|---|
| Printer info and object queries | Print statistics, virtual SD state, extruder, pause state, movement and Alpha Tune |
| Status subscription | One read-only client, updates up to once per second |
| Tune and job controls | A paired Bridge can request a bounded adjustment, pause, resume or cancellation for the current job. A stale edit is rejected. |
| Live Z | The active job has a temporary adjustment. The dashboard shows this alongside the saved profile offset and the combined value. |
| File metadata | The original reviewed job has a thumbnail. A checked file can report `alpha_checked`, `layer_count`, `estimated_time` and `filament_total`. |

**OrcaSlicer still uploads only.** The touchscreen and paired Bridge have separate job controls. A successful request records acceptance. The operator must check the applied values separately. The [0.9.9 cold test](versions/0.9.9/logs/Trial/summary.txt) checked subscriptions and file readback. [In-print controls](versions/0.9.9/logs/Trial/simulation.txt) were tested in simulation only.

### From uploaded to checked

A file can appear in the SD list before it passes a check. [0.9.12](versions/0.9.12/README.md) introduced the PLA parser. [0.9.13](versions/0.9.13/README.md) tied one checked job to the current boot. [0.9.16](versions/0.9.16/README.md) exposed the resulting metadata. The slicer estimate and actual printing time are distinct.

The [0.9.19 check](versions/0.9.19/README.md) verified an exact 165,345-byte readback and 50 layers. The heater stayed off. The operator did not start a print. [SD results](versions/0.9.17/README.md) and the [layer reset](versions/0.9.18/README.md) have separate simulation evidence.

### Print after upload

[0.9.19-p1](versions/0.9.19-p1/README.md) combined the touchscreen Print action with a file check. [0.9.19-p3](versions/0.9.19-p3/README.md) split long extrusion moves during validation and replay. The operator confirmed a [completed print on 0.9.19-p4](versions/0.9.19-p4/README.md). [0.9.20](versions/0.9.20/README.md) introduced two mesh profiles. Enabling or disabling compensation clears the file check. The [0.9.21-p9 evidence](versions/0.9.21-p9/README.md#physical-evidence) includes a raftless print with compensation and a saved offset.

[0.9.21-p11](versions/0.9.21-p11/README.md#bridge-print-review) added a paired Bridge review. **Check file** validates the selected SD file. After success, **Heat + print** can use that approval once within two minutes. That explicit action can start motion and heating. The touchscreen has its own check and start controls. The Moonraker upload API cannot issue this approval.

The paired unit went from p9 to [0.9.22-dev](versions/0.9.22-dev/README.md). Its installation and storage checks do not establish a completed Bridge-started print.

## Where the code lives

- **C and ESP-IDF** · [The HTTP listener](versions/0.6.0/source/src/moon.c) owns sockets, request handling and file transfers. [CMake](versions/0.6.0/source/src/CMakeLists.txt) links the Xtensa static library `libalpha_moon.a` into the application.
- **Rust** · [The original code](versions/0.6.0/source/api/src/lib.rs) uses `no_std` on the device and writes replies into bounded buffers without a Rust heap allocator. The [linked symbols](versions/0.6.1/logs/Installation/symbols.txt) show the two entry points, `alpha_route` and `alpha_render`.
- **OrcaSlicer** · The device implements discovery at `/server/info` and file roots, upload, listing and metadata under `/server/files/`. The separate `/alpha/status` endpoint reports Alpha Link diagnostics. See the [route table](architecture.md#file-api).

The review builds reported Klippy as disconnected. A file could be saved successfully while a subsequent print-start request was refused. The [hardware tests](versions/0.6.1/logs/Installation/hardware.txt) check these outcomes separately. The project did not install Klipper or port the full Moonraker server.

## What the bench tests established

The first transfer tests exposed a problem with metadata lookup. [0.6.0 transferred the file but returned HTTP 502 on a metadata lookup](versions/0.6.0/logs/Installation/load.txt). The [0.6.1 retest](versions/0.6.1/logs/Installation/metadata.txt) completed 60 metadata requests without errors, including lookups during upload.

[OrcaSlicer 2.5.4 produced a slice from the command line](versions/0.6.1/logs/Installation/orca.txt). The team then [replayed the upload with curl](versions/0.6.1/logs/Installation/curl.txt) and a test client against the physical ESP32. This run did not exercise OrcaSlicer’s interactive Send dialog.

| Test | Result | Storage |
|---|---|---|
| [0.6.1 load test](versions/0.6.1/logs/Installation/load.txt) | 128 MiB in 163.297 seconds. All 351 concurrent status polls succeeded. The device reported a minimum free heap of 95,736 bytes. | Laptop |
| [0.7.0 first SD transfer](versions/0.7.0/logs/Installation/smoke.txt) | A 63,516-byte file uploaded in 0.390 seconds and matched on download. | Display SD card |

The 0.6.1 application occupied [963,568 bytes](versions/0.6.1/README.md). That figure covers the entire firmware image, including the display and networking code. The transfer tests demonstrate file handling only.

[Version archive](README.md#version-archive) · [Publication and verification](archive.md)
