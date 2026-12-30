# Alpha Link 0.9.21-p1 · Rechecking a mesh point

[← 0.9.21](../0.9.21/README.md) · [All milestones](../../README.md#version-archive) · [0.9.21-p2 →](../0.9.21-p2/README.md) · [Riot gallery](media/README.md)

> [!WARNING]
> **AI-assisted research build.** No public loader. Do not flash these files or use them to run a printer. [Shutdown evidence and limits](../../incident.md).

**Installed. Recheck behavior tested offline.**

## Returning to a recorded point

The [panel](source/src/plate_screen.h) and [Bridge](source/Bridge/Web/plate.js) separate the current Z coordinate, saved reading and last fine adjustment. A new 1 mm choice and a return near a measured point reduce the number of taps. An accepted jog wakes the serial worker and refreshes the position report. A verified ordinary Home can supply Jog with a position reference.

The simulated center return used 0.20 mm for Set and 0.19 mm for Last. After travel at Z5, the example approach ended at Z0.30. These are fixture coordinates, not a calibration for another printer.

## Screen comparison

| Current reading | Return to a point |
|:---:|:---:|
| [![Current reading](media/panel/plate-grid.png)](media/panel/plate-grid.png) | [![Return to a point](media/panel/plate-return.png)](media/panel/plate-return.png) |

*Offline ToyBox-Riot simulations, theme #50. The screens use sample data.* [Full gallery](media/README.md)

## Snapshot

| Scope | Record |
|---|---|
| Private build | 0.9.21-p1 · 1,323,152 bytes · image withheld |
| Source | [Firmware](source/src/) · [Rust API](source/api/) · [Bridge](source/Bridge/) |
| Changes from 0.9.21 | [0 added, 34 changed, 0 removed](changes.md) |
| Evidence | [12 records](logs/README.md) · [Public checksums](SHA256SUMS.txt) |

[Architecture](../../architecture.md) · [Publication policy](../../archive.md)
