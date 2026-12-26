# Alpha Link 0.3.0 · OrcaSlicer review library

[← 0.2.0](../0.2.0/README.md) · [All versions](../../README.md) · [Research notes](../../architecture.md) · [Publication policy](../../archive.md) · [0.4.0 →](../0.4.0/README.md)

> [!WARNING]
> **Development archive only. Alpha Link is not ready for use.** It was built and compiled with AI assistance. There is no public loader. Do not flash these snapshots or use them to run a printer. The [0.8.2 shutdown warning and later rechecks](../../incident.md#follow-up-tests) do not establish physical heater isolation.

**Laptop storage · OctoPrint-style uploads**

This was the first version where slicing a part could lead to a file on the LCD. The computer accepted the upload, retained the bytes and returned a small description to the printer.

| Scope | Record |
|---|---|
| Bench result | Physical file list |
| Source provenance | Historical release directory |
| Private application size | 761,456 bytes |
| Public material | [Source snapshot](source/) · [All 18 records](logs/README.md) · [Checksums](SHA256SUMS.txt) |
| Source file history | [Compared with 0.2.0, 2 added, 7 changed and 3 removed](changes.md) |

[Alpha Moon · Original OctoPrint-compatible Bridge](../../moonraker.md)

## Design

### Data flow

1. An OctoPrint-compatible HTTP handler accepted the slicer’s multipart request on the laptop.
2. The library inspected the submitted name and contents and extracted fields such as layer count, time estimates and preview data when available.
3. A bounded panel response carried the file list or the selected thumbnail. Missing artwork had its own state.
4. Archiving changed visibility. Restoring a record made it visible again without a second upload.

A request carrying a print flag still ended at storage. The upload response and the network client were separate from any path capable of starting a job.

## Evidence and limits

The [slicer fixture](logs/Installation/orca-slice.txt) recorded 15 layers and an estimated 4 minutes 28 seconds. It tested a multipart submission over loopback. It did not exercise a person clicking Send in the desktop application.

In the [physical sync test](logs/Installation/display-sync.txt), file counts advanced from zero to one to two, then returned to zero when the test files were archived. The display and laptop agreed on the first entry. [Receiver checks](logs/Installation/receiver.txt) covered duplicate names and incomplete transfers. The [offline preview](logs/Installation/preview.txt) covered pagination, long names and a missing image.

The laptop remained the source of truth. If it disconnected, a displayed preview could not establish that the file was still available.

## Where to read the code

| Source | What to inspect |
|---|---|
| [Bridge/library.py](source/Bridge/library.py) | File identity, metadata, archive and restore |
| [Bridge/bridge.py](source/Bridge/bridge.py) | Upload permissions and panel responses |
| [Bridge/dashboard.html](source/Bridge/dashboard.html) | Browser review workflow |
| [src/ui.c](source/src/ui.c) | List, details and offline states |

## Publication recheck

1 isolated Python test suite passed. These checks used the sanitized files and temporary host fixtures. The display was neither flashed nor connected to the test harness.

[test desk](logs/Recheck/test_desk.txt)

[← 0.2.0](../0.2.0/README.md) · [All versions](../../README.md) · [Research notes](../../architecture.md) · [Publication policy](../../archive.md) · [0.4.0 →](../0.4.0/README.md)
