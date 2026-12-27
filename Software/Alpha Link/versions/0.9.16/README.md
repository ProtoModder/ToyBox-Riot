# Alpha Link 0.9.16 · Checked file metadata

[← 0.9.15](../0.9.15/README.md) · [All versions](../../README.md#version-archive) · [0.9.17 →](../0.9.17/README.md) · [Riot gallery](media/README.md)

> [!WARNING]
> **Research archive only.** AI-assisted development. No public loader. Do not flash these files or use them to run a printer. [Shutdown evidence and limits](../../incident.md).

**Compiled checkpoint. Metadata and subscriptions were tested offline.**

## Which numbers came from the slicer?

The [file API](source/api/src/lib.rs) can report a checked file’s layer count, estimated time and filament total. `alpha_checked` identifies a current Alpha Link check. The estimate is a prediction, distinct from elapsed print time.

The [display adapter](source/src/moon_live.h) and [Rust status code](source/api/src/live.rs) support object queries and subscriptions. Neither uploads nor subscriptions grant permission to start a print. The [0.9.19 Bridge](../0.9.19/media/bridge/checked.png) shows how the later desktop presents the checked file.

| Check complete | Reopened job |
|---|---|
| [![Check complete](media/panel/checked.png)](media/panel/checked.png) | [![Reopened job](media/panel/review.png)](media/panel/review.png) |

*Offline simulation in ToyBox-Riot, theme #50.* [View the gallery](media/README.md)

## Snapshot

| Scope | Record |
|---|---|
| Milestone | `0.9.16-moon` · 1,303,200 bytes · image withheld |
| Source | [Firmware](source/src/) · [Rust API](source/api/) |
| Changes | [Source inventory](changes.md) |
| Evidence | [4 records](logs/README.md) · [Public checksums](SHA256SUMS.txt) |

[Architecture](../../architecture.md) · [Publication policy](../../archive.md)
