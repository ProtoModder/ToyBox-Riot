# Alpha Link 0.9.19-p4 · Homing fix and a completed 62-layer print

[← 0.9.19-p3](../0.9.19-p3/README.md) · [All milestones](../../README.md#version-archive) · [0.9.20 →](../0.9.20/README.md) · [Riot gallery](media/README.md)

> [!WARNING]
> **AI-assisted research build.** No public loader. Do not flash these files or use them to run a printer. [Shutdown evidence and limits](../../incident.md).

**Installed. Operator confirmed a physical print.**

## A complete physical print

On 28 December 2026, the operator confirmed a finished part. The printer’s SD history recorded the following result before manual mesh compensation was introduced.

| Observation | Recorded result |
|---|---:|
| Layers | 62 of 62 |
| Acknowledged commands | 124,340 |
| Printing time | 1 h 17 min 31 s |
| Final state | Complete, 100% |
| Reason | 0 |

The operator record also reports that heater target and drive returned to zero. This was one successful job. It does not establish independent power isolation, dimensional accuracy or repeatability. [Sanitized result](logs/Trial/completion.json) · [Earlier shutdown evidence](../../incident.md)

## Why homing failed on p3

The controller returned the expected XYZ position and counts along with an extruder counter retained from an earlier job. The [reply parser](source/src/stream.h) now checks that counter as a signed two-decimal number independently of the previous file. It still requires the expected XYZ coordinates and counts, one position line, an acknowledgment and an idle controller.

Both captured replies failed the old parser and passed this one. The [host simulation](source/GeneralPrint/machine.c) retains the counter during homing and checks that extrusion is reset before feeding. The original files and slicer settings were unchanged.

## Screen comparison

[![Checked file waiting for a separate tap](media/panel/print-ready.png)](media/README.md)

*Offline ToyBox-Riot simulations, theme #50. The screens use sample data.* [Full gallery](media/README.md)

## Snapshot

| Scope | Record |
|---|---|
| Private build | 0.9.19-p4 · 1,309,056 bytes · image withheld |
| Source | [Firmware](source/src/) · [Rust API](source/api/) · [Bridge](source/Bridge/) |
| Changes from 0.9.19-p3 | [0 added, 18 changed, 0 removed](changes.md) |
| Evidence | [12 records](logs/README.md) · [Public checksums](SHA256SUMS.txt) |

[Architecture](../../architecture.md) · [Publication policy](../../archive.md)
