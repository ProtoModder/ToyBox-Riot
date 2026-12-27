# Alpha Link 0.9.18 · Calibration and Reset both

[← 0.9.17](../0.9.17/README.md) · [All versions](../../README.md#version-archive) · [0.9.19 →](../0.9.19/README.md) · [Riot gallery](media/README.md)

> [!WARNING]
> **Research archive only.** AI-assisted development. No public loader. Do not flash these files or use them to run a printer. [Shutdown evidence and limits](../../incident.md).

**Compiled checkpoint. Active tuning was simulated.**

## A one-time reset after a layer

**Reset both** schedules a return to 100% XY speed and 210 °C at the next layer boundary after the chosen layer. The [touchscreen](source/src/tune_screen.h) distinguishes that action from clearing a draft. The [job worker](source/src/job.c) needs another layer for the action to take effect.

The example shows layer 21 of 50, with an 80% speed and 207 °C draft through layer 30. Compare the [0.9.19 Bridge dialog](../0.9.19/media/bridge/tune-detail.png). Active tuning was simulated.

## Calibration

The Bridge exports a 20 × 20 × 10 mm STL, keeps the last 20 measurement sets in that browser and exports CSV. The [later Bridge source](../0.9.19/source/Bridge/Web/calibration.js) and [calibration view](../0.9.19/media/bridge/calibration.png) illustrate the feature. Example measurements demonstrate the form only.

| Print status at 42% | Reset both draft |
|---|---|
| [![Print status at 42%](media/panel/live.png)](media/panel/live.png) | [![Reset both draft](media/panel/tune.png)](media/panel/tune.png) |

*Offline simulation in ToyBox-Riot, theme #50.* [View the gallery](media/README.md)

## Snapshot

| Scope | Record |
|---|---|
| Milestone | `0.9.18-tune` · 1,305,776 bytes · image withheld |
| Source | [Firmware](source/src/) · [Rust API](source/api/) |
| Changes | [Source inventory](changes.md) |
| Evidence | [4 records](logs/README.md) · [Public checksums](SHA256SUMS.txt) |

[Architecture](../../architecture.md) · [Publication policy](../../archive.md)
