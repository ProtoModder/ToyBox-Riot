# Alpha Link 0.9.21-p7 · Single-sheet calibration and Tune fixes

[← 0.9.21-p6](../0.9.21-p6/README.md) · [All milestones](../../README.md#version-archive) · [0.9.21-p8 →](../0.9.21-p8/README.md) · [Riot gallery](media/README.md)

> [!WARNING]
> **AI-assisted research build.** No public loader. Do not flash these files or use them to run a printer. [Shutdown evidence and limits](../../incident.md).

**Installed with a fresh single-sheet profile bank.**

## A new measurement bank

The [grid](source/api/src/plate.rs) uses one 0.10 mm sheet. The previous folded-paper profiles and offsets remain separate. The [jog worker](source/src/jog_run.h) checks an assisted descent and allows a deliberate center recheck. The UI identifies the enabled mesh and its applied offset.

The [Tune controls](source/Bridge/Web/tune.js) handle edits made on the other screen and avoid resubmitting an already consumed layer action. Live Z retains a separate revision. The installation check confirmed fresh slots, zero trim and preserved SD data. A simulated idle heater-off request exercised the no-motion path.

## Screen comparison

| Idle heater controls | Center recheck |
|:---:|:---:|
| [![Idle heater controls](media/panel/idle-heat.png)](media/panel/idle-heat.png) | [![Center recheck](media/panel/recheck.png)](media/panel/recheck.png) |

*Offline ToyBox-Riot simulations, theme #50. The screens use sample data.* [Full gallery](media/README.md)

## Snapshot

| Scope | Record |
|---|---|
| Private build | 0.9.21-p7 · 1,333,776 bytes · image withheld |
| Source | [Firmware](source/src/) · [Rust API](source/api/) · [Bridge](source/Bridge/) |
| Changes from 0.9.21-p6 | [1 added, 45 changed, 0 removed](changes.md) |
| Evidence | [12 records](logs/README.md) · [Public checksums](SHA256SUMS.txt) |

[Architecture](../../architecture.md) · [Publication policy](../../archive.md)
