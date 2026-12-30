# Alpha Link 0.9.21-p9 · Bed down before Home and retract accounting

[← 0.9.21-p8](../0.9.21-p8/README.md) · [All milestones](../../README.md#version-archive) · [0.9.21-p10 →](../0.9.21-p10/README.md) · [Riot gallery](media/README.md)

> [!WARNING]
> **AI-assisted research build.** No public loader. Do not flash these files or use them to run a printer. [Shutdown evidence and limits](../../incident.md).

**Installed. The operator confirmed multiple prints, including a raftless job.**

## Before a position reference exists

The [jog worker](source/src/jog_run.h) accepts a single 1 mm bed-down request under the unhomed idle conditions. It does not home the axes, establish a reference or retry a lost reply. Other directions remain locked. The operator still has to verify actual clearance. The bench notes leave physical verification of this specific action open.

## A retract at coincident vertices

Two slicer files contained adjacent vertices rounded to the same XY position. After suppressing a minute stationary extrusion, the reader used the older E value to calculate the next retract. The [revised parser](source/api/src/pla.rs) accounts for the duplicate vertex. Both 113-layer files completed simulation with and without compensation. Another file still failed because its skirt exceeded Y travel.

## Physical evidence

The installed unit passed a 113-layer preflight. The operator separately confirmed multiple completed prints on p9, including a raftless job using a mesh and saved Z offset. The evidence does not identify the 113-layer preflight as a completed print. The later [0.9.22-dev installation](../0.9.22-dev/README.md) went directly from p9 to the preview.

## Screen comparison

| Unhomed controls | Jog with a reference |
|:---:|:---:|
| [![Unhomed controls](media/panel/lower.png)](media/panel/lower.png) | [![Jog with a reference](media/panel/plate-jog.png)](media/panel/plate-jog.png) |

*Offline ToyBox-Riot simulations, theme #50. The screens use sample data.* [Full gallery](media/README.md)

## Snapshot

| Scope | Record |
|---|---|
| Private build | 0.9.21-p9 · 1,337,488 bytes · image withheld |
| Source | [Firmware](source/src/) · [Rust API](source/api/) · [Bridge](source/Bridge/) |
| Changes from 0.9.21-p8 | [0 added, 32 changed, 0 removed](changes.md) |
| Evidence | [12 records](logs/README.md) · [Public checksums](SHA256SUMS.txt) |

[Architecture](../../architecture.md) · [Publication policy](../../archive.md)
