# Alpha Link 0.9.10 · Bridge console and saved macros

[← 0.9.9](../0.9.9/README.md) · [All versions](../../README.md#version-archive) · [0.9.11 →](../0.9.11/README.md) · [Riot gallery](media/README.md)

> [!WARNING]
> **Research archive only.** AI-assisted development. No public loader. Do not flash these files or use them to run a printer. [Shutdown evidence and limits](../../incident.md).

**Installed. Six read-only queries passed on the controller.**

## What the console can do

The paired laptop can query temperature, position, endstops, firmware identity, factory SD status and print time while the printer is idle. The [console](source/Bridge/Web/commands.js) shows the controller reply. A position report alone cannot establish a homed reference.

Home all, Motors off and Cooldown require a separate review. The [Bridge](source/Bridge/commands.py) reads the eight saved slots from the card. Each physical step needs a fresh confirmation, valid for at most 20 seconds. A changed slot or an unsaved editor draft cannot use a previous confirmation. Feed and retract still require touches at the printer.

The [query handler](source/src/remote_query.h) and [job worker](source/src/remote_job.h) restrict the available commands. There is no arbitrary serial console or remote print start.

**Bench record.** The six queries returned replies and the slot picker loaded. This check requested no motion or heat.

[![Paired console and controller replies](media/bridge/console.png)](media/README.md)

*Offline simulation in ToyBox-Riot, theme #50.* [View the gallery](media/README.md)

## Snapshot

| Scope | Record |
|---|---|
| Milestone | `0.9.10-bridge` · 1,292,592 bytes · image withheld |
| Source | [Firmware](source/src/) · [Rust API](source/api/) · [Bridge](source/Bridge/) |
| Changes | [Source inventory](changes.md) |
| Evidence | [11 records](logs/README.md) · [Public checksums](SHA256SUMS.txt) |

[Architecture](../../architecture.md) · [Publication policy](../../archive.md)
