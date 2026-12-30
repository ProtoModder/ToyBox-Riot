# Alpha Link 0.9.21-p3 · Full-height compensation

[← 0.9.21-p2](../0.9.21-p2/README.md) · [All milestones](../../README.md#version-archive) · [0.9.21-p4 →](../0.9.21-p4/README.md) · [Riot gallery](media/README.md)

> [!WARNING]
> **AI-assisted research build.** No public loader. Do not flash these files or use them to run a printer. [Shutdown evidence and limits](../../incident.md).

**Installed. The operator observed compensation.**

## Keeping layer height consistent

The [interpolator](source/api/src/plate.rs) preserves the common signed offset and local variation throughout a checked print. At a fixed XY position, a nominal 0.20 mm rise now remains 0.20 mm at every layer. Outside the measured rectangle the nearest edge value applies. Checking and [streaming](source/src/stream.h) use the same correction without rewriting the SD file.

A 400-layer simulation checked the repeated rise. The saved profile survived installation and the operator observed compensation during supervised runs. First-layer gap adjustment continued in [p4](../0.9.21-p4/README.md).

## Screen comparison

| Measured grid | Point editor |
|:---:|:---:|
| [![Measured grid](media/panel/plate-grid.png)](media/panel/plate-grid.png) | [![Point editor](media/panel/plate-return.png)](media/panel/plate-return.png) |

*Offline ToyBox-Riot simulations, theme #50. The screens use sample data.* [Full gallery](media/README.md)

## Snapshot

| Scope | Record |
|---|---|
| Private build | 0.9.21-p3 · 1,324,144 bytes · image withheld |
| Source | [Firmware](source/src/) · [Rust API](source/api/) · [Bridge](source/Bridge/) |
| Changes from 0.9.21-p2 | [0 added, 25 changed, 0 removed](changes.md) |
| Evidence | [12 records](logs/README.md) · [Public checksums](SHA256SUMS.txt) |

[Architecture](../../architecture.md) · [Publication policy](../../archive.md)
