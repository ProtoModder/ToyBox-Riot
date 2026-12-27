# Alpha Link 0.9.13 · A checked job on SD

[← 0.9.12](../0.9.12/README.md) · [All versions](../../README.md#version-archive) · [0.9.14 →](../0.9.14/README.md) · [Riot gallery](media/README.md)

> [!WARNING]
> **Research archive only.** AI-assisted development. No public loader. Do not flash these files or use them to run a printer. [Shutdown evidence and limits](../../incident.md).

**Compiled checkpoint. SD streaming was simulated.**

## What survives a check

The [SD verifier](source/src/checked_sd.h) compares the whole file with its upload digest and saves temporary checks for 4 KiB blocks. The [stream reader](source/src/stream.h) checks the blocks again as it reads the selected job. The original pinned cube keeps its own path.

Only one file can hold checked status in a boot. Another check replaces it. Reboot, card removal or an integrity failure invalidates it. The operator must reopen the file on the panel before preparation. Upload and **Check file** cannot start a job.

Execution was simulated. The [later hardware check](../0.9.19/logs/Trial/summary.txt) verified a file on 0.9.19.

| Check complete | Reopened job |
|---|---|
| [![Check complete](media/panel/checked.png)](media/panel/checked.png) | [![Reopened job](media/panel/review.png)](media/panel/review.png) |

*Offline simulation in ToyBox-Riot, theme #50.* [View the gallery](media/README.md)

## Snapshot

| Scope | Record |
|---|---|
| Milestone | `0.9.13-sd` · 1,300,944 bytes · image withheld |
| Source | [Firmware](source/src/) · [Rust API](source/api/) |
| Changes | [Source inventory](changes.md) |
| Evidence | [4 records](logs/README.md) · [Public checksums](SHA256SUMS.txt) |

[Architecture](../../architecture.md) · [Publication policy](../../archive.md)
