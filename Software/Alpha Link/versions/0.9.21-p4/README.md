# Alpha Link 0.9.21-p4 · Live Z and saved offsets

[← 0.9.21-p3](../0.9.21-p3/README.md) · [All milestones](../../README.md#version-archive) · [0.9.21-p5 →](../0.9.21-p5/README.md) · [Riot gallery](media/README.md)

> [!WARNING]
> **AI-assisted research build.** No public loader. Do not flash these files or use them to run a printer. [Shutdown evidence and limits](../../incident.md).

**Installed. Both saved profiles and the selected offset were verified.**

## Two adjustments with different lifetimes

[Live Z](source/Bridge/Web/tune.js) offers 0.01, 0.05 and 0.10 mm adjustments in either direction for the active job. Only one change can be pending. The [touchscreen](source/src/tune_screen.h) shows the applied value separately from speed and nozzle settings. Each SD profile also holds a saved offset that persists independently.

The installed check covered both profiles, the macro bank and nine SD jobs. The Bridge and display agreed on the selected offset. The host comparisons used simulated motion. The later [Live Z 1 view](../0.9.22-dev/media/README.md) exposes the steps directly on the dashboard.

## Screen comparison

| Current print | Saved profile offset |
|:---:|:---:|
| [![Current print](media/panel/plate-live.png)](media/panel/plate-live.png) | [![Saved profile offset](media/panel/plate-trim.png)](media/panel/plate-trim.png) |

*Offline ToyBox-Riot simulations, theme #50. The screens use sample data.* [Full gallery](media/README.md)

## Snapshot

| Scope | Record |
|---|---|
| Private build | 0.9.21-p4 · 1,329,040 bytes · image withheld |
| Source | [Firmware](source/src/) · [Rust API](source/api/) · [Bridge](source/Bridge/) |
| Changes from 0.9.21-p3 | [0 added, 41 changed, 0 removed](changes.md) |
| Evidence | [12 records](logs/README.md) · [Public checksums](SHA256SUMS.txt) |

[Architecture](../../architecture.md) · [Publication policy](../../archive.md)
