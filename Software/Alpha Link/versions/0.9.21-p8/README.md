# Alpha Link 0.9.21-p8 · Guided nine-point calibration

[← 0.9.21-p7](../0.9.21-p7/README.md) · [All milestones](../../README.md#version-archive) · [0.9.21-p9 →](../0.9.21-p9/README.md) · [Riot gallery](media/README.md)

> [!WARNING]
> **AI-assisted research build.** No public loader. Do not flash these files or use them to run a printer. [Shutdown evidence and limits](../../incident.md).

**Installed. Nine readings were saved and verified as profile A.**

## Guided or individual measurement

The [Bridge](source/Bridge/Web/plate.js) and [panel](source/src/plate_screen.h) now offer a guided sequence starting at the center. Set or Update records the point, lifts and advances. At this checkpoint the ninth point finishes in place. A later [p11 change](../0.9.21-p11/README.md) lifts after the last reading.

The operator can leave the guide with the draft intact and select individual squares. Saved profiles remain separate. On the installed build, all nine readings were recorded and the copy in slot A matched the draft. The public gallery uses synthetic measurements.

## Screen comparison

| Start at the center | Last point | Complete draft |
|:---:|:---:|:---:|
| [![Start at the center](media/panel/guide-center.png)](media/panel/guide-center.png) | [![Last point](media/panel/guide-last.png)](media/panel/guide-last.png) | [![Complete draft](media/panel/guide-done.png)](media/panel/guide-done.png) |

*Offline ToyBox-Riot simulations, theme #50. The screens use sample data.* [Full gallery](media/README.md)

## Snapshot

| Scope | Record |
|---|---|
| Private build | 0.9.21-p8 · 1,336,288 bytes · image withheld |
| Source | [Firmware](source/src/) · [Rust API](source/api/) · [Bridge](source/Bridge/) |
| Changes from 0.9.21-p7 | [0 added, 32 changed, 0 removed](changes.md) |
| Evidence | [12 records](logs/README.md) · [Public checksums](SHA256SUMS.txt) |

[Architecture](../../architecture.md) · [Publication policy](../../archive.md)
