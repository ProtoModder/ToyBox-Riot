# Alpha Link 0.8.1 · First supervised cube attempt

[← 0.8.0](../0.8.0/README.md) · [All versions](../../README.md) · [Research notes](../../architecture.md) · [Publication policy](../../archive.md) · [0.8.2 →](../0.8.2/README.md)

> [!WARNING]
> **Development archive only. Alpha Link is not ready for use.** It was built and compiled with AI assistance. There is no public loader. Do not flash these snapshots or use them to run a printer. The [0.8.2 shutdown warning and later rechecks](../../incident.md#follow-up-tests) do not establish physical heater isolation.

**Touchscreen start · one private plan**

This build introduced a real stream of motion and heating commands from the LCD card. It is preserved because its failure explains why the next version changed the serial parser.

| Scope | Record |
|---|---|
| Bench result | Stopped at 0% |
| Source provenance | Versioned source checkpoint |
| Private application size | 1,235,776 bytes |
| Public material | [Source snapshot](source/) · [All 45 records](logs/README.md) · [Checksums](SHA256SUMS.txt) |
| Source file history | [Compared with 0.8.0, 7 added, 18 changed and 0 removed](changes.md) |

## Design

### Where authority lived

A matched file could enter the preparation screen. The operator had to confirm a separate local start. Uploading or setting the slicer’s print flag could not issue that confirmation. The test application bound the job to one reviewed file and verified its blocks as it read them. The private job and its generated digest table have been omitted.

The screen displayed job name, time, progress and pause, resume and cancel controls. The UI harness tested all 49 themes and rejected actions for stale job identities. The [offline stream cases](logs/Print/streamtests.txt) exercised a full simulated job and injected faults. They simplified the serial replies.

## Evidence and limits

### Why 0% mattered

In the [first physical attempt](logs/Trial/cube.jsonl), the last captured heating sample reached 208.59 °C against a 210 °C target. The job stopped around 138 seconds, before the first nonzero progress marker. The monitor briefly went offline and later reported a zero target. [Additional readings](logs/Trial/after.jsonl) show cooling.

The original exchange was not recorded. A later replay reproduced the warning using the real two-line G92 reply. The old parser returned on the position report, leaving a 12-byte acknowledgement unread. The normal shutdown exchange then found a busy input buffer. A warning about unconfirmed heater shutdown could therefore obscure the communication fault. This remains evidence of a reproducible failure mechanism, not a full trace of that first run.

## Where to read the code

| Source | What to inspect |
|---|---|
| [src/job.c](source/src/job.c) | Job identity and control transitions |
| [src/card.c](source/src/card.c) | Reviewed plan and block checks |
| [src/stream.h](source/src/stream.h) | Command handling before the reply fix |
| [Print/testjob.c](source/Print/testjob.c) | Host-side stream harness with simulated replies |

## Publication recheck

2 isolated Python test suites passed. The Rust recheck passed 22 tests. These checks used the sanitized files and temporary host fixtures. The display was neither flashed nor connected to the test harness.

[rust](logs/Recheck/rust.txt) · [test desk](logs/Recheck/test_desk.txt) · [test store](logs/Recheck/test_store.txt)

[← 0.8.0](../0.8.0/README.md) · [All versions](../../README.md) · [Research notes](../../architecture.md) · [Publication policy](../../archive.md) · [0.8.2 →](../0.8.2/README.md)
