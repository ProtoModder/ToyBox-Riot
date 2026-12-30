# Alpha Link 0.9.21-p10 · Profile selection during downloads

[← 0.9.21-p9](../0.9.21-p9/README.md) · [All milestones](../../README.md#version-archive) · [0.9.21-p11 →](../0.9.21-p11/README.md) · [Riot gallery](media/README.md)

> [!WARNING]
> **AI-assisted research build.** No public loader. Do not flash these files or use them to run a printer. [Shutdown evidence and limits](../../incident.md).

**Staged only. The paired unit remained on p9.**

## When an SD download overlaps a tap

On p9 a download could hold the lock needed by a profile action. A failed tap could leave the panel unchanged without an explanation. The [storage gate](source/src/store_gate.h) separates operations that can use cached profile data from work that still needs exclusive storage access. The [panel](source/src/plate_screen.h) shows the loaded slot, active selection or a busy result.

**Load grid** copies values into the editable draft. **Enable** selects the saved map for compensation. One is not a prerequisite for the other. The revision was tested offline with overlapping operations. It was never installed on the paired unit.

## Screen comparison

| Busy | Loaded | Active |
|:---:|:---:|:---:|
| [![Busy](media/panel/profile-busy.png)](media/panel/profile-busy.png) | [![Loaded](media/panel/profile-loaded.png)](media/panel/profile-loaded.png) | [![Active](media/panel/active-slot.png)](media/panel/active-slot.png) |

*Offline ToyBox-Riot simulations, theme #50. The screens use sample data.* [Full gallery](media/README.md)

## Snapshot

| Scope | Record |
|---|---|
| Private build | 0.9.21-p10 · 1,337,984 bytes · image withheld |
| Source | [Firmware](source/src/) · [Rust API](source/api/) · [Bridge](source/Bridge/) |
| Changes from 0.9.21-p9 | [1 added, 26 changed, 0 removed](changes.md) |
| Evidence | [12 records](logs/README.md) · [Public checksums](SHA256SUMS.txt) |

[Architecture](../../architecture.md) · [Publication policy](../../archive.md)
