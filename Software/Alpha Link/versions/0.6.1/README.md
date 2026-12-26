# Alpha Link 0.6.1 · Native upload verification

[← 0.6.0](../0.6.0/README.md) · [All versions](../../README.md) · [Research notes](../../architecture.md) · [Publication policy](../../archive.md) · [0.7.0 →](../0.7.0/README.md)

> [!WARNING]
> **Development archive only. Alpha Link is not ready for use.** It was built and compiled with AI assistance. There is no public loader. Do not flash these snapshots or use them to run a printer. The [0.8.2 shutdown warning and later rechecks](../../incident.md#follow-up-tests) do not establish physical heater isolation.

**Rust file API · host adapter**

The follow-up evaluated the failure modes that matter after a successful upload. Can a client retrieve metadata under load, distinguish duplicates and recover after the laptop disappears?

| Scope | Record |
|---|---|
| Bench result | Physical upload and metadata retest |
| Source provenance | Historical release directory |
| Private application size | 963,568 bytes |
| Public material | [Source snapshot](source/) · [All 26 records](logs/README.md) · [Checksums](SHA256SUMS.txt) |
| Source file history | [Compared with 0.6.0, 0 added, 10 changed and 0 removed](changes.md) |

[Alpha Moon · OrcaSlicer preset and physical upload tests](../../moonraker.md)

## Design

### Follow the transaction

The C listener tracked the transition from offline to online for its session counter. The laptop adapter applied a peer check and maintained a separate data path for the panel. The isolated store tests exercised duplicate uploads and late fields in multipart bodies. Canonical names let the caller request metadata for the exact stored copy.

The [metadata run](logs/Installation/metadata.txt) made 60 requests, including requests during an upload. The recorded median was 78 ms and the 95th percentile was 110 ms. No errors were recorded in that run. These measurements describe this hardware and test traffic.

## Evidence and limits

The [transfer series](logs/Installation/load.txt) reached a synthetic 128 MiB upload in 163.297 seconds. Its 351 concurrent status samples reported no errors. This was a laptop-backed transfer. A later 120 MiB physical card cannot hold that payload.

The [negative cases](logs/Installation/hardware.txt) include refusing print, queue and control operations. [Offline behavior](logs/Installation/offline.txt) and [reconnection](logs/Installation/normal.txt) distinguish discovery from a usable storage root. The [OrcaSlicer check](logs/Installation/orca.txt) used a command-line slice. These are narrower tests than end-to-end compatibility with every client.

## Where to read the code

| Source | What to inspect |
|---|---|
| [src/moon.c](source/src/moon.c) | Link transitions and HTTP lifecycle |
| [api/src/lib.rs](source/api/src/lib.rs) | Discovery, file metadata and unsupported calls |
| [Bridge/library.py](source/Bridge/library.py) | Canonical file records and review metadata |
| [Bridge/test_store.py](source/Bridge/test_store.py) | Checksum, duplicate and interrupted transfer cases |

## Publication recheck

2 isolated Python test suites passed. The Rust recheck passed 5 tests. These checks used the sanitized files and temporary host fixtures. The display was neither flashed nor connected to the test harness.

[rust](logs/Recheck/rust.txt) · [test desk](logs/Recheck/test_desk.txt) · [test store](logs/Recheck/test_store.txt)

[← 0.6.0](../0.6.0/README.md) · [All versions](../../README.md) · [Research notes](../../architecture.md) · [Publication policy](../../archive.md) · [0.7.0 →](../0.7.0/README.md)
