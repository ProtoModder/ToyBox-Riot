# Alpha Link 0.9.21-p5 · Larger touchscreen controls

[← 0.9.21-p4](../0.9.21-p4/README.md) · [All milestones](../../README.md#version-archive) · [0.9.21-p6 →](../0.9.21-p6/README.md) · [Riot gallery](media/README.md)

> [!WARNING]
> **AI-assisted research build.** No public loader. Do not flash these files or use them to run a printer. [Shutdown evidence and limits](../../incident.md).

**Offline build. No installation recorded.**

## A new layout for the 320 × 240 display

The [Home page](source/src/ui.c) groups Files, Motion, Filament and Settings. Network, device, calibration and profile tools sit under Settings. The [mesh screen](source/src/plate_screen.h) gives the grid its own page, then opens an editor for the selected point. Current Z, the recorded value and the previous fine reading remain visible.

The display harness covered navigation, stale taps, profile handling and print controls across 50 themes. The firmware was compiled and exercised offline. The paired printer stayed on p4.

## Screen comparison

| Home | Motion | Settings |
|:---:|:---:|:---:|
| [![Home](media/panel/home-49.png)](media/panel/home-49.png) | [![Motion](media/panel/motion.png)](media/panel/motion.png) | [![Settings](media/panel/settings.png)](media/panel/settings.png) |

*Offline ToyBox-Riot simulations, theme #50. The screens use sample data.* [Full gallery](media/README.md)

## Snapshot

| Scope | Record |
|---|---|
| Private build | 0.9.21-p5 · 1,330,672 bytes · image withheld |
| Source | [Firmware](source/src/) · [Rust API](source/api/) · [Bridge](source/Bridge/) |
| Changes from 0.9.21-p4 | [0 added, 26 changed, 0 removed](changes.md) |
| Evidence | [12 records](logs/README.md) · [Public checksums](SHA256SUMS.txt) |

[Architecture](../../architecture.md) · [Publication policy](../../archive.md)
