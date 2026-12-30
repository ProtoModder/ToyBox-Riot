# Alpha Link 0.9.21 · Folded-paper mesh reference

[← 0.9.20](../0.9.20/README.md) · [All milestones](../../README.md#version-archive) · [0.9.21-p1 →](../0.9.21-p1/README.md) · [Riot gallery](media/README.md)

> [!WARNING]
> **AI-assisted research build.** No public loader. Do not flash these files or use them to run a printer. [Shutdown evidence and limits](../../incident.md).

**Installed. Jog Home and two fine Z requests were observed in telemetry.**

## A known reference for each point

The [grid calculation](source/api/src/plate.rs) now measures each contact against a 0.20 mm folded-paper reference. This allows a signed correction at each point. The [panel](source/src/plate_screen.h) identifies the reference and the Bridge shows the resulting corrections. This revision keeps its saved profiles separate from 0.9.20.

The installation record covers application readback and unchanged flash regions. A touchscreen Home and two fine Z jogs appeared in controller telemetry. Reported coordinates alone cannot establish mechanical clearance. The [later single-sheet revision](../0.9.21-p7/README.md) uses a different reference.

## Screen comparison

| Folded-paper reference | SD profiles |
|:---:|:---:|
| [![Folded-paper reference](media/panel/plate-grid.png)](media/panel/plate-grid.png) | [![SD profiles](media/panel/plate-save.png)](media/panel/plate-save.png) |

*Offline ToyBox-Riot simulations, theme #50. The screens use sample data.* [Full gallery](media/README.md)

## Snapshot

| Scope | Record |
|---|---|
| Private build | 0.9.21 · 1,321,104 bytes · image withheld |
| Source | [Firmware](source/src/) · [Rust API](source/api/) · [Bridge](source/Bridge/) |
| Changes from 0.9.20 | [0 added, 30 changed, 0 removed](changes.md) |
| Evidence | [12 records](logs/README.md) · [Public checksums](SHA256SUMS.txt) |

[Architecture](../../architecture.md) · [Publication policy](../../archive.md)
