# Alpha Link 0.9.19 · Verified file check and recovery tests

[← 0.9.18](../0.9.18/README.md) · [All versions](../../README.md#version-archive) · [Riot gallery](media/README.md)

> [!WARNING]
> **Research archive only.** AI-assisted development. No public loader. Do not flash these files or use them to run a printer. [Shutdown evidence and limits](../../incident.md).

**Installed. A 50-layer file passed the touchscreen check with the heater off.**

## The hardware check stopped before printing

The test unit went directly from 0.9.11 to 0.9.19 on 27 December 2026. The ESP32 display changed. The factory HC32F460 motion firmware stayed in place. Two existing jobs and the macro bank matched their pre-update checksums.

| Observation | Recorded result |
|---|---|
| Direct SD upload and readback | 165,345 bytes, exact match |
| Touchscreen **Check file** | 6,607 lines, 50 layers at 0.20 mm, zero file errors |
| Slicer estimate | 12 min 21 s and 747.87 mm of filament |
| Heater at check | 21.41 °C measured, 0 °C target, zero drive |
| Job state | No print started or queued |

The Bridge and display agreed on the checked file. The [gallery](media/README.md) uses simulated data throughout, including printing, Tune, measurements and completed jobs.

## Cancellation and recovery

The [job worker](source/src/job.c) and [SD checker](source/src/checked_sd.h) handle cancellation during checking and storage synchronization. An incomplete check must lose its authorization before the card is released.

The final offline run covered 65 simulated storage and controller cases. A file-backed adapter reproduced interrupted writes and restored the prior bytes. No physical rollback or power-loss test was performed. Device images, backups and update tools remain private.

**Still open.** A supervised full print, measurements, pause and resume, cancellation, final shutdown and presentation at several heights, on-device rollback and upload from the slicer GUI. See [the earlier shutdown incident](../../incident.md).

[![Bridge on layer 21 of a simulated 50-layer job](media/bridge/dashboard.png)](media/README.md)

| Print status at 42% | Reset both draft |
|---|---|
| [![Print status at 42%](media/panel/live.png)](media/panel/live.png) | [![Reset both draft](media/panel/tune.png)](media/panel/tune.png) |

*Offline simulation in ToyBox-Riot, theme #50.* [View the gallery](media/README.md)

## Snapshot

| Scope | Record |
|---|---|
| Milestone | `0.9.19-recovery` · 1,305,888 bytes · image withheld |
| Source | [Firmware](source/src/) · [Rust API](source/api/) · [Bridge](source/Bridge/) |
| Changes | [Source inventory](changes.md) |
| Evidence | [11 records](logs/README.md) · [Public checksums](SHA256SUMS.txt) |

[Architecture](../../architecture.md) · [Publication policy](../../archive.md)
