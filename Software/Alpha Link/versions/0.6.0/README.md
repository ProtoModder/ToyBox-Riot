# Alpha Link 0.6.0 · First native file API

[← 0.5.0](../0.5.0/README.md) · [All versions](../../README.md) · [Research notes](../../architecture.md) · [Publication policy](../../archive.md) · [0.6.1 →](../0.6.1/README.md)

> [!WARNING]
> **Development archive only. Alpha Link is not ready for use.** It was built and compiled with AI assistance. There is no public loader. Do not flash these snapshots or use them to run a printer. The [0.8.2 shutdown warning and later rechecks](../../incident.md#follow-up-tests) do not establish physical heater isolation.

**Rust on ESP32 · laptop-backed storage**

The slicer-facing HTTP endpoint moved onto the ESP32 display controller. This experiment separated the identity of the printer from the place that stored uploaded bytes.

| Scope | Record |
|---|---|
| Bench result | Physical upload, lookup failed |
| Source provenance | Historical release directory |
| Private application size | 963,552 bytes |
| Public material | [Source snapshot](source/) · [All 19 records](logs/README.md) · [Checksums](SHA256SUMS.txt) |
| Source file history | [Compared with 0.5.0, 7 added, 7 changed and 0 removed](changes.md) |

[Alpha Moon · First Rust implementation of the Moonraker file API](../../moonraker.md)

## Design

### What ran where

The C layer owned ESP-IDF networking and request handling. A Rust static library classified routes and rendered bounded responses without an allocator. Discovery and a small set of file operations mirrored the part of Moonraker needed by the test client. A laptop adapter still owned the review library.

When the laptop disappeared, the ESP32 could still identify itself. The [offline capture](logs/Installation/offline.txt) distinguishes reachability from storage availability. A client could not infer that a printer was ready to move from a successful discovery response. No Klipper runtime was installed.

## Evidence and limits

### An important failed test

The [load log](logs/Installation/load.txt) includes successful transfers and an assertion failure. A metadata request expected HTTP 200 and received 502. The failure occurred after earlier payloads had already transferred. A blind retry could duplicate an upload, so the archive preserves both the transfer results and the failing lookup.

The [hardware record](logs/Installation/hardware.txt) covers discovery, malformed input, contention and interrupted requests. The [host test run](logs/Recheck/rust.txt) covers five Rust tests. Passing the parser tests and observing a transaction failure are compatible results. The transport and storage boundary needed its own follow-up.

## Where to read the code

| Source | What to inspect |
|---|---|
| [src/moon.c](source/src/moon.c) | ESP32 HTTP listener and storage transactions |
| [api/src/lib.rs](source/api/src/lib.rs) | Rust route selection and response formatting |
| [Bridge/bridge.py](source/Bridge/bridge.py) | Host adapter |
| [Bridge/test_store.py](source/Bridge/test_store.py) | Isolated storage contract |

## Publication recheck

2 isolated Python test suites passed. The Rust recheck passed 5 tests. These checks used the sanitized files and temporary host fixtures. The display was neither flashed nor connected to the test harness.

[rust](logs/Recheck/rust.txt) · [test desk](logs/Recheck/test_desk.txt) · [test store](logs/Recheck/test_store.txt)

[← 0.5.0](../0.5.0/README.md) · [All versions](../../README.md) · [Research notes](../../architecture.md) · [Publication policy](../../archive.md) · [0.6.1 →](../0.6.1/README.md)
