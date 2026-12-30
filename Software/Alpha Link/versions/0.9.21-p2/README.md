# Alpha Link 0.9.21-p2 · Wider mesh range

[← 0.9.21-p1](../0.9.21-p1/README.md) · [All milestones](../../README.md#version-archive) · [0.9.21-p3 →](../0.9.21-p3/README.md) · [Riot gallery](media/README.md)

> [!WARNING]
> **AI-assisted research build.** No public loader. Do not flash these files or use them to run a printer. [Shutdown evidence and limits](../../incident.md).

**Installed. Nine measured points matched across interfaces.**

## What changed in the range checks

The panel, Bridge, [SD store](source/src/plate_store.h) and [Rust grid](source/api/src/plate.rs) no longer reject a reading solely because it exceeds 1.50 mm or the map spans more than 0.50 mm. The travel and corrected-motion checks still apply.

A simulation recorded a 2.20 mm point and exercised a 2.06 mm spread through save, reload and enable. The installed unit reported the same nine measured points through both APIs. Replaying the measurements exposed a separate issue with fading the correction over the first layers. [p3](../0.9.21-p3/README.md) addresses it.

## Screen comparison

| Midpoint recheck | Profile controls |
|:---:|:---:|
| [![Midpoint recheck](media/panel/plate-return.png)](media/panel/plate-return.png) | [![Profile controls](media/panel/plate-save.png)](media/panel/plate-save.png) |

*Offline ToyBox-Riot simulations, theme #50. The screens use sample data.* [Full gallery](media/README.md)

## Snapshot

| Scope | Record |
|---|---|
| Private build | 0.9.21-p2 · 1,323,120 bytes · image withheld |
| Source | [Firmware](source/src/) · [Rust API](source/api/) · [Bridge](source/Bridge/) |
| Changes from 0.9.21-p1 | [0 added, 26 changed, 0 removed](changes.md) |
| Evidence | [12 records](logs/README.md) · [Public checksums](SHA256SUMS.txt) |

[Architecture](../../architecture.md) · [Publication policy](../../archive.md)
