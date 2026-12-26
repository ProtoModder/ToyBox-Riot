# Alpha Link 0.1.0 · Display and laptop handshake

[All versions](../../README.md) · [Research notes](../../architecture.md) · [Publication policy](../../archive.md) · [0.2.0 →](../0.2.0/README.md)

> [!WARNING]
> **Development archive only. Alpha Link is not ready for use.** It was built and compiled with AI assistance. There is no public loader. Do not flash these snapshots or use them to run a printer. The [0.8.2 shutdown warning and later rechecks](../../incident.md#follow-up-tests) do not establish physical heater isolation.

**Outbound status only**

The first replacement application answered a narrow question. Could the ESP32 touchscreen start independently, draw a legible status screen and reach a local service without involving the motion controller?

| Scope | Record |
|---|---|
| Bench result | First boot and bridge |
| Source provenance | Historical release directory with its matching archived bridge |
| Private application size | 714,368 bytes |
| Public material | [Source snapshot](source/) · [All 21 records](logs/README.md) · [Checksums](SHA256SUMS.txt) |
| Source file history | [First recorded version](changes.md) |

## Design

### A recognizable reply

The display initialized a landscape 320 × 240 panel, attempted to join the saved station network and sent an HTTP request to the laptop. The request identified Alpha Link and closed the connection after a single response. A successful status code alone could describe almost any web server. The client also looked for a line containing `ALPHA-LINK-1` in the response body. Only then did it show **LINK OK**.

The bridge had two audiences. The laptop’s own status page used loopback. The panel connected through a separate listener with a device filter. Its older protocol rehearsal used synthetic inputs and refused registration. A successful local check-in says nothing about a vendor account or cloud session.

## Evidence and limits

| Observation | Interpretation |
|---|---|
| [Bridge baseline](logs/Bridge/validation.txt) | The deliberate rejection predates a real panel session. |
| [First installation](logs/Installation/flash.log) | The ESP32 reset and returned status over USB. |
| [Before restart](logs/Installation/before-restart.json) and [after restart](logs/Installation/after-restart.json) | The bridge counter moved from 12 to 22 and recent contact returned. |
| [HTTP fixture](logs/Recheck/test_link.txt) | An isolated client exercised request and response handling on loopback. |

No touch coordinates, file contents, print starts, heat or motion passed through the handshake. A lit screen alone could not establish whether a person could operate it. That became the next experiment.

## Where to read the code

| Source | What to inspect |
|---|---|
| [src/main.c](source/src/main.c) | Network state and the exact response check |
| [src/panel.c](source/src/panel.c) | Display initialization and drawing operations |
| [Bridge/bridge.py](source/Bridge/bridge.py) | Host filters and the diagnostic response |
| [Bridge/rehearsal.py](source/Bridge/rehearsal.py) | Fictional, in-memory protocol fixtures |

## Publication recheck

2 isolated Python test suites passed. These checks used the sanitized files and temporary host fixtures. The display was neither flashed nor connected to the test harness.

[test bridge](logs/Recheck/test_bridge.txt) · [test link](logs/Recheck/test_link.txt)

[All versions](../../README.md) · [Research notes](../../architecture.md) · [Publication policy](../../archive.md) · [0.2.0 →](../0.2.0/README.md)
