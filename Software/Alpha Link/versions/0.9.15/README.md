# Alpha Link 0.9.15 · Motion and shutdown for checked jobs

[← 0.9.14](../0.9.14/README.md) · [All versions](../../README.md#version-archive) · [0.9.16 →](../0.9.16/README.md) · [Riot gallery](media/README.md)

> [!WARNING]
> **Research archive only.** AI-assisted development. No public loader. Do not flash these files or use them to run a printer. [Shutdown evidence and limits](../../incident.md).

**Compiled checkpoint. Motion and fault paths were simulated.**

## Motion follows the checked file

The [SD plan](source/src/sd_plan.h) uses the selected file’s layers, coordinates and final height. The [job worker](source/src/job.c) tracks pause, position checks, return, cancellation and shutdown. The finish sequence accounts for remaining Z clearance. Presentation still requires its own confirmation.

The [parser](source/api/src/pla.rs) and [stream reader](source/src/stream.h) support replay of the checked plan. Controller replies and fault paths were simulated. Physical pause, return, cancellation, shutdown and clearance at different heights still need observation.

[![The selected file and its own layer count](media/panel/review.png)](media/README.md)

*The 0.9.15 panel shows the selected job. Motion and shutdown were tested separately in simulation.*

## Snapshot

| Scope | Record |
|---|---|
| Milestone | `0.9.15-motion` · 1,302,160 bytes · image withheld |
| Source | [Firmware](source/src/) · [Rust API](source/api/) |
| Changes | [Source inventory](changes.md) |
| Evidence | [4 records](logs/README.md) · [Public checksums](SHA256SUMS.txt) |

[Architecture](../../architecture.md) · [Publication policy](../../archive.md)
