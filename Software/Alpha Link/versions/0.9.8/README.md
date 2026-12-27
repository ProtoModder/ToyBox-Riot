# Alpha Link 0.9.8 · ToyBox-Riot on the Bridge and touchscreen

[← 0.9.7](../0.9.7/README.md) · [All versions](../../README.md#version-archive) · [0.9.9 →](../0.9.9/README.md) · [Architecture](../../architecture.md) · [Publication policy](../../archive.md)

> [!WARNING]
> **Research archive only.** AI-assisted development build. No public loader. Do not flash these files or use them to run a printer. [Shutdown evidence and limits](../../incident.md).

**Offline Bridge and panel checks**

**ToyBox-Riot** is the 50th theme. The [selector](source/Bridge/theme.js) numbers its entries from zero, so **Signature → ToyBox-Riot** shows ID `49`. The rabbit, wordmark and color palette carry across the Bridge and the 320 × 240 display.

[![Riot theme on the Bridge dashboard with a simulated idle motor countdown](media/bridge/dashboard.png)](media/README.md)

| Home | Print status | Idle countdown |
|---|---|---|
| ![Riot home menu](media/panel/home.png) | ![Simulated job at 42 percent](media/panel/print.png) | ![Motor release countdown](media/panel/idle-count.png) |

An older panel can keep its current theme while the Bridge previews Riot. The [gallery](media/README.md) uses the 0.9.8 Bridge and [simulated display](source/Riot/panel.c). The [next version](../0.9.9/README.md) records a physical theme match and introduces Tune.

## Snapshot

| Scope | Record |
|---|---|
| Private build | `0.9.8-macros` · 1,263,632 bytes · image withheld |
| Source | [Firmware](source/src/) · [Bridge UI](source/Bridge/) · [Rust API](source/api/) |
| Comparison with 0.9.7 | [8 added, 23 changed, 0 removed](changes.md) |
| Verification | [9 records](logs/README.md) · [Public checksums](SHA256SUMS.txt) |

The public checksums cover only the sanitized export. Device-specific inputs and deployment tools stay private.
