# Alpha Link 0.8.4 · Capture homing replies at print start

[← 0.8.3](../0.8.3/README.md) · [All versions](../../README.md#version-archive) · [How it works](../../architecture.md) · [Publication policy](../../archive.md)

> [!WARNING]
> **Research archive only.** AI-assisted development build. No public loader. Do not flash these files or use them to operate a printer. [Shutdown evidence and limits](../../incident.md).

**Canceled at 2%, shutdown warning**

The [homing trace test](source/HomingDiag/trace_test.c) exercises the parser with a simulated serial link. On the printer, the [recorded exchange](logs/Trial/homing.csv) passed both the position and acknowledgment checks in 2.291 seconds.

The operator canceled at 2%. The [last reading](logs/Trial/shutdown.csv) showed zero target and reported drive 86, 58 ms after acknowledgment. A later reading showed zero drive, with a gap in between. The [session](logs/Trial/session.jsonl) and [drive observer](logs/Trial/drive.jsonl) overlap. They describe the same trial.

## Snapshot

| Scope | Record |
|---|---|
| Private build | `0.8.4-diag` · 1,237,392 bytes · image withheld |
| Source | [Firmware](source/src/) · [Bridge UI](source/Bridge/) · [Rust API](source/api/) |
| Comparison with 0.8.3 | [3 added, 15 changed, 0 removed](changes.md) |
| Verification | [9 records](logs/README.md) · [Public checksums](SHA256SUMS.txt) |

This export omits private inputs and deployment tools. The public checksums cover the sanitized files.
