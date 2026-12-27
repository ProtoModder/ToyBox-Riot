# Alpha Link 0.9.17 · Print history on SD

[← 0.9.16](../0.9.16/README.md) · [All versions](../../README.md#version-archive) · [0.9.18 →](../0.9.18/README.md) · [Riot gallery](media/README.md)

> [!WARNING]
> **Research archive only.** AI-assisted development. No public loader. Do not flash these files or use them to run a printer. [Shutdown evidence and limits](../../incident.md).

**Compiled checkpoint. History rollover and damage were simulated.**

## Results that survive a restart

The [SD log](source/src/print_log.h) keeps up to 32 results in 512-byte records. The [Rust journal](source/api/src/journal.rs) checks integrity and orders entries by sequence. Sequence numbers establish order without a real-time clock. Printing time and total duration have separate fields.

The [0.9.19 Bridge results](../0.9.19/media/bridge/results.png) show example jobs and totals. The Bridge’s temperature timeline is a separate record. Wraparound, damaged records and populated results were simulated. On the installed 0.9.19 build the live history was empty.

[![Simulated print history in the later Bridge](../0.9.19/media/bridge/results.png)](../0.9.19/media/README.md#calibration-and-history)

*Illustrated with synthetic results from the 0.9.19 Bridge.*

## Snapshot

| Scope | Record |
|---|---|
| Milestone | `0.9.17-log` · 1,305,744 bytes · image withheld |
| Source | [Firmware](source/src/) · [Rust API](source/api/) |
| Changes | [Source inventory](changes.md) |
| Evidence | [4 records](logs/README.md) · [Public checksums](SHA256SUMS.txt) |

[Architecture](../../architecture.md) · [Publication policy](../../archive.md)
