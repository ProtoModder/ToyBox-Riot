# Alpha Link 0.7.0 · SD storage on the ESP32 display board

[← 0.6.1](../0.6.1/README.md) · [All versions](../../README.md) · [Research notes](../../architecture.md) · [Publication policy](../../archive.md) · [0.7.1 →](../0.7.1/README.md)

> [!WARNING]
> **Development archive only. Alpha Link is not ready for use.** It was built and compiled with AI assistance. There is no public loader. Do not flash these snapshots or use them to run a printer. The [0.8.2 shutdown warning and later rechecks](../../incident.md#follow-up-tests) do not establish physical heater isolation.

**SD-backed file service · uploads only**

This version removed the laptop from the primary file path. The ESP32 could accept, verify, list and return files while the dashboard service was stopped.

| Scope | Record |
|---|---|
| Bench result | Physical SD transfer and reboot |
| Source provenance | Versioned source checkpoint |
| Private application size | 1,032,496 bytes |
| Public material | [Source snapshot](source/) · [All 38 records](logs/README.md) · [Checksums](SHA256SUMS.txt) |
| Source file history | [Compared with 0.6.1, 5 added, 13 changed and 0 removed](changes.md) |

[Alpha Moon · Moving the Moonraker file store to the display SD card](../../moonraker.md)

## Design

### A dedicated review store

The original card contents had already been captured privately. The separate [provisioning record](logs/Provisioning/provision.log) describes the FAT16 preparation and full readback on that one card. The application recognized a marked store and handled uploads through a bounded catalog. Its 64 slots, 2 MiB reserve and 110 MiB upper bound constrained file acceptance. Current free space could lower the effective limit.

A transfer was checked after storage. Duplicate submitted names acquired separate records. An interrupted request was expected to release its space, and a competing storage request could be refused. The [invalid-input run](logs/Installation/invalid.txt) and [limit checks](logs/Installation/guards.txt) cover these paths.

## Evidence and limits

| Payload | Recorded upload | Evidence |
|---|---:|---|
| 63,516-byte slice | 0.390 s | [First transfer](logs/Installation/smoke.txt) |
| 32 MiB synthetic payload | 161.234 s | [Transfer series](logs/Installation/load.txt) |

The same load run recorded 767 status polls with zero failures and a 94 ms 95th percentile. After reset, [five records were checked](logs/Installation/reboot.txt). The dashboard could be offline during a transfer. USB bench power was sufficient for these storage checks. Nothing here demonstrates execution of an uploaded job.

## Where to read the code

| Source | What to inspect |
|---|---|
| [src/card.c](source/src/card.c) | Card checks, catalog, limits and storage transactions |
| [src/moon.c](source/src/moon.c) | HTTP file transport and response status |
| [Bridge/sdweb.py](source/Bridge/sdweb.py) | Dashboard access to the panel store |
| [api/src/form.rs](source/api/src/form.rs) | Bounded multipart processing |

## Publication recheck

2 isolated Python test suites passed. The Rust recheck passed 8 tests. These checks used the sanitized files and temporary host fixtures. The display was neither flashed nor connected to the test harness.

[rust](logs/Recheck/rust.txt) · [test desk](logs/Recheck/test_desk.txt) · [test store](logs/Recheck/test_store.txt)

[← 0.6.1](../0.6.1/README.md) · [All versions](../../README.md) · [Research notes](../../architecture.md) · [Publication policy](../../archive.md) · [0.7.1 →](../0.7.1/README.md)
