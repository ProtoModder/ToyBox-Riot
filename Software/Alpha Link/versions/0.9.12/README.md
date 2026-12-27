# Alpha Link 0.9.12 · PLA file checks

[← 0.9.11](../0.9.11/README.md) · [All versions](../../README.md#version-archive) · [0.9.13 →](../0.9.13/README.md) · [Riot gallery](media/README.md)

> [!WARNING]
> **Research archive only.** AI-assisted development. No public loader. Do not flash these files or use them to run a printer. [Shutdown evidence and limits](../../incident.md).

**Compiled checkpoint. Parser tests used local slices.**

## Why a file can fail

The [Rust parser](source/api/src/pla.rs) checks the Alpha Link PLA v1 profile, start and end sequences, movement, extrusion and progress. An unsupported command, move outside the permitted area or truncated ending can stop the check. The [panel](source/src/print_screen.h) shows the reason and offending line.

The [parser tests](source/api/src/pla_tests.rs) include local CLI slices and deliberately rejected inputs. The original pinned cube remains separate. A passing file check cannot establish mechanical clearance, adhesion or heater performance.

| Rejected move on line 24 | Check complete |
|---|---|
| [![Rejected move on line 24](media/panel/blocked.png)](media/panel/blocked.png) | [![Check complete](media/panel/checked.png)](media/panel/checked.png) |

*Offline simulation in ToyBox-Riot, theme #50.* [View the gallery](media/README.md)

## Snapshot

| Scope | Record |
|---|---|
| Milestone | `0.9.12-check` · 1,298,928 bytes · image withheld |
| Source | [Firmware](source/src/) · [Rust API](source/api/) |
| Changes | [Source inventory](changes.md) |
| Evidence | [4 records](logs/README.md) · [Public checksums](SHA256SUMS.txt) |

[Architecture](../../architecture.md) · [Publication policy](../../archive.md)
