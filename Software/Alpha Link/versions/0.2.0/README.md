# Alpha Link 0.2.0 · Touch input and calibration

[← 0.1.0](../0.1.0/README.md) · [All versions](../../README.md) · [Research notes](../../architecture.md) · [Publication policy](../../archive.md) · [0.3.0 →](../0.3.0/README.md)

> [!WARNING]
> **Development archive only. Alpha Link is not ready for use.** It was built and compiled with AI assistance. There is no public loader. Do not flash these snapshots or use them to run a printer. The [0.8.2 shutdown warning and later rechecks](../../incident.md#follow-up-tests) do not establish physical heater isolation.

**Interactive panel · no print controls**

The next build put the interface on the printer. A user could navigate pages, test the digitizer and recover from an incorrect touch mapping without a working network.

| Scope | Record |
|---|---|
| Bench result | Physical touch test |
| Source provenance | Historical release directory with its matching archived bridge |
| Private application size | 757,856 bytes |
| Public material | [Source snapshot](source/) · [All 12 records](logs/README.md) · [Checksums](SHA256SUMS.txt) |
| Source file history | [Compared with 0.1.0, 4 added, 8 changed and 0 removed](changes.md) |

## Design

### Sharing one bus

The LCD and touch controller use separate selection lines on a shared SPI bus. The panel driver distinguished display writes from touch reads and used a lower clock for input. A working backlight could coexist with a missing digitizer, so the panel reported ADC availability separately.

Calibration and validation were distinct. The calibration view collected samples at known points. The test view required the operator to reach each of four targets. A held contact offered a recovery route when coordinate mapping made ordinary buttons hard to reach. The laptop received counters, letting an observer check progress independently of the pixels on the LCD.

## Evidence and limits

The operator saw all four targets turn green and a **Passed** result. The [ordered panel samples](logs/Installation/panel-status.jsonl) show the count reaching four on tap 32. The [boot log](logs/Installation/flash.log) separately records the ADC and network transitions.

The [renderer tests](logs/Installation/preview-tests.txt) exercised long holds, invalid calibration, cancellation, timeouts and swapped or flipped axes. Those cases were simulated. One successful physical mapping does not establish calibration quality on another panel. File browsing and control over jobs were still outside this version.

## Where to read the code

| Source | What to inspect |
|---|---|
| [src/panel.c](source/src/panel.c) | SPI selection, sampling and drawing |
| [src/ui.c](source/src/ui.c) | Targets, coordinate mapping and navigation |
| [src/main.c](source/src/main.c) | Polling and transmission of touch state |
| [Bridge/test_link.py](source/Bridge/test_link.py) | Loopback check of the panel contract |

## Publication recheck

2 isolated Python test suites passed. These checks used the sanitized files and temporary host fixtures. The display was neither flashed nor connected to the test harness.

[test bridge](logs/Recheck/test_bridge.txt) · [test link](logs/Recheck/test_link.txt)

[← 0.1.0](../0.1.0/README.md) · [All versions](../../README.md) · [Research notes](../../architecture.md) · [Publication policy](../../archive.md) · [0.3.0 →](../0.3.0/README.md)
