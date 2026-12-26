# Alpha Moon · How OrcaSlicer reached the ESP32

[Alpha Link](README.md) · [First Rust implementation](versions/0.6.0/source/api/src/lib.rs) · [Bridge UI](versions/0.9.1/media/README.md) · [Current file API](architecture.md#file-api)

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

| Version | Where OrcaSlicer sent the file | Where the file lived |
|---|---|---|
| [0.3.0–0.5.0](versions/0.3.0/source/Bridge/bridge.py) | The laptop Bridge exposed an OctoPrint-compatible receiver on loopback port 8766. | Laptop review library |
| [0.6.0](versions/0.6.0/README.md) | The display board accepted Moonraker-style requests on port 7125. The Bridge still provided storage. | Laptop review library |
| [0.6.1](versions/0.6.1/README.md) | A separate **Alpha Moon – Review Only** preset selected Moonraker (Klipper). The existing OctoPrint-compatible path remained available. | Laptop review library |
| [0.7.0](versions/0.7.0/README.md) | The ESP32 accepted direct transfers even with the laptop dashboard offline. | SD card on the display board |

The [0.9.1 Rust library](versions/0.9.1/source/api/src/lib.rs) continues this design. The [Bridge](versions/0.9.1/source/Bridge/) still provides the browser interface. The Rust component runs inside the display firmware.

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
