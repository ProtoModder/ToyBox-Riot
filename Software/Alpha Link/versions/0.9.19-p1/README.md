# Alpha Link 0.9.19-p1 · Print from the check result, rafts and part cooling

[← 0.9.19](../0.9.19/README.md) · [All milestones](../../README.md#version-archive) · [0.9.19-p2 →](../0.9.19-p2/README.md) · [Riot gallery](media/README.md)

> [!WARNING]
> **AI-assisted research build.** No public loader. Do not flash these files or use them to run a printer. [Shutdown evidence and limits](../../incident.md).

**Installed. Fan operation and print start confirmed.**

## A separate tap starts the job

Previously, the file had to be reopened after a successful check. The [file screen](source/src/ui.c) now starts validation when the operator selects **Print** on an unchecked file. The [result screen](source/src/print_screen.h) shows the filename, layer count, estimate and **Heat + print**. A touch held through the check cannot start the job. A file that is already checked can go straight to confirmation. Uploading only stores a file.

## What the reader accepts

The [PLA reader](source/api/src/pla.rs) now accepts raft layers and individual Z steps from 0.05 to 0.40 mm within the existing nominal height limit. It recognizes the single part fan and bounded speed values. The [stream worker](source/src/stream.h) handles fan shutdown on exit. The original fixed test cube keeps its separate path. Bed heating and arbitrary command streams remain outside this profile.

## Physical evidence

The operator confirmed the fan turned and a supervised print started after the touchscreen checked 156,587 lines and 62 layers. The fan test began and ended with zero heater target and drive. The completed job was recorded later on [p4](../0.9.19-p4/README.md).

## Screen comparison

| Print on the file page | Checked and awaiting a new tap |
|:---:|:---:|
| [![Print on the file page](media/panel/print-cta.png)](media/panel/print-cta.png) | [![Checked and awaiting a new tap](media/panel/print-ready.png)](media/panel/print-ready.png) |

*Offline ToyBox-Riot simulations, theme #50. The screens use sample data.* [Full gallery](media/README.md)

## Snapshot

| Scope | Record |
|---|---|
| Private build | 0.9.19-p1 · 1,308,192 bytes · image withheld |
| Source | [Firmware](source/src/) · [Rust API](source/api/) · [Bridge](source/Bridge/) |
| Changes from 0.9.19 | [0 added, 30 changed, 0 removed](changes.md) |
| Evidence | [11 records](logs/README.md) · [Public checksums](SHA256SUMS.txt) |

[Architecture](../../architecture.md) · [Publication policy](../../archive.md)
