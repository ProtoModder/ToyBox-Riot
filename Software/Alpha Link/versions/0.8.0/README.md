# Alpha Link 0.8.0 · Read-only print monitor

[← 0.7.1](../0.7.1/README.md) · [All versions](../../README.md) · [Research notes](../../architecture.md) · [Publication policy](../../archive.md) · [0.8.1 →](../0.8.1/README.md)

> [!WARNING]
> **Development archive only. Alpha Link is not ready for use.** It was built and compiled with AI assistance. There is no public loader. Do not flash these snapshots or use them to run a printer. The [0.8.2 shutdown warning and later rechecks](../../incident.md#follow-up-tests) do not establish physical heater isolation.

**HC32 serial telemetry · no job streamer**

The touchscreen began presenting live nozzle temperature, target and elapsed time from the factory controller. The same status snapshot fed the web dashboard.

| Scope | Record |
|---|---|
| Bench result | Live telemetry and separate homing probe |
| Source provenance | Versioned source checkpoint |
| Private application size | 1,193,152 bytes |
| Public material | [Source snapshot](source/) · [All 84 records](logs/README.md) · [Checksums](SHA256SUMS.txt) |
| Source file history | [Compared with 0.7.1, 11 added, 15 changed and 0 removed](changes.md) |

## Design

### Establishing the serial link

The ESP32 used UART1 with GPIO17 as TX and GPIO16 as RX at 250,000 baud, 8N1. A single task owned the link. It established identity with M115 and polled M105 and M31. The [captured identity](logs/M115/response.uart.txt) reports one Toybox extruder. The response does not identify the controller firmware build.

The decoder accepts fragmented frames, applies a bounded response window and discards stale data. The UI can display a temperature without inventing a print timer. [Sixty physical samples](logs/Monitor/samples.json) and a [browser disconnect test](logs/Monitor/webtest.txt) document distinct layers of that behavior.

## Evidence and limits

### Separate commissioning evidence

The earlier diagnostic sessions are grouped here because they established the serial contract. They ran separately from the installed monitor. The [supervised homing reply](logs/Homing/G28-response.uart.txt) returned X80, Y80, Z0 after two busy messages. The [post-home endstops](logs/Homing/M119-after-response.uart.txt) reported X-max, Y-max and Z-min triggered. This is one observation on one assembled printer. It cannot establish an advertised print envelope or a safe toolpath.

The [replayed decoder tests](logs/Recheck/rust.txt) cover 21 cases. The shipping monitor had no arbitrary G-code endpoint or local file execution path. A successful M105 exchange alone cannot verify independent heater protection.

## Where to read the code

| Source | What to inspect |
|---|---|
| [src/monitor.c](source/src/monitor.c) | Serial ownership, timing and freshness |
| [api/src/factory.rs](source/api/src/factory.rs) | Typed reply decoding and error handling |
| [api/src/factory/fixtures/](source/api/src/factory/fixtures/) | Captured protocol bytes for offline tests |
| [src/print_screen.h](source/src/print_screen.h) | Temperature history and display states |

## Publication recheck

2 isolated Python test suites passed. The Rust recheck passed 21 tests. These checks used the sanitized files and temporary host fixtures. The display was neither flashed nor connected to the test harness.

[rust](logs/Recheck/rust.txt) · [test desk](logs/Recheck/test_desk.txt) · [test store](logs/Recheck/test_store.txt)

[← 0.7.1](../0.7.1/README.md) · [All versions](../../README.md) · [Research notes](../../architecture.md) · [Publication policy](../../archive.md) · [0.8.1 →](../0.8.1/README.md)
