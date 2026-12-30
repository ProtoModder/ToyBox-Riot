# Alpha Link 0.9.21-p6 · Direct actions and draft recovery

[← 0.9.21-p5](../0.9.21-p5/README.md) · [All milestones](../../README.md#version-archive) · [0.9.21-p7 →](../0.9.21-p7/README.md) · [Riot gallery](media/README.md)

> [!WARNING]
> **AI-assisted research build.** No public loader. Do not flash these files or use them to run a printer. [Shutdown evidence and limits](../../incident.md).

**Offline firmware revision. The repaired p6 checkpoint is archived here.**

## Direct controls

The [panel](source/src/ui.c) removes the hidden one-second tap delay. The file actions are **Check file** and **Heat + print**. Service controls can act on the first tap. Cancel print retains its yes/no prompt. The [macro editor](source/Bridge/Web/macros.js) adds Undo, draft recovery and access to the previous SD set. Selecting a step runs that step individually.

## Which p6 is archived?

Three local checkpoints share the same version label. The first two share an image. The second adds Bridge Live Z access. This entry uses the last repaired firmware and matching Bridge. The repairs preserve edits through heating, clear unusable layer schedules, keep unsupported Wi-Fi entries disabled after a failed scan, and fix two narrow-layout problems.

These changes were staged offline. The separate Live Z shortcut was also served on the earlier p4 Bridge. The next paired firmware installation was [p7](../0.9.21-p7/README.md).

## Screen comparison

| Check file | Heat + print |
|:---:|:---:|
| [![Check file](media/panel/print-cta.png)](media/panel/print-cta.png) | [![Heat + print](media/panel/print-ready.png)](media/panel/print-ready.png) |

*Offline ToyBox-Riot simulations, theme #50. The screens use sample data.* [Full gallery](media/README.md)

## Snapshot

| Scope | Record |
|---|---|
| Private build | 0.9.21-p6 · 1,328,688 bytes · image withheld |
| Source | [Firmware](source/src/) · [Rust API](source/api/) · [Bridge](source/Bridge/) |
| Changes from 0.9.21-p5 | [0 added, 29 changed, 0 removed](changes.md) |
| Evidence | [12 records](logs/README.md) · [Public checksums](SHA256SUMS.txt) |

[Architecture](../../architecture.md) · [Publication policy](../../archive.md)
