# Alpha Link 0.8.5 · Recheck an early heater drive mismatch

[← 0.8.4](../0.8.4/README.md) · [All versions](../../README.md#version-archive) · [How it works](../../architecture.md) · [Publication policy](../../archive.md)

> [!WARNING]
> **Research archive only.** AI-assisted development build. No public loader. Do not flash these files or use them to operate a printer. [Shutdown evidence and limits](../../incident.md).

**Two starts rejected during homing**

The [shutdown check](source/src/stream.h) allows two fresh readings when an early response shows zero target but nonzero drive. Both must show zero target and drive inside the 750 ms window. A prior fault or invalid response still prevents this recovery.

Two [homing attempts](logs/Trial/homing.csv) stopped before the print could test that change. Each returned 101 bytes, with 12 pending when the parser stopped. The position report retained E 1.03 from the canceled job. The old check expected E 0.00. The [session log](logs/Trial/session.jsonl) includes other operations, so a completed operation alone does not establish a successful print.

## Snapshot

| Scope | Record |
|---|---|
| Private build | `0.8.5-diag` · 1,237,376 bytes · image withheld |
| Source | [Firmware](source/src/) · [Bridge UI](source/Bridge/) · [Rust API](source/api/) |
| Comparison with 0.8.4 | [0 added, 16 changed, 0 removed](changes.md) |
| Verification | [7 records](logs/README.md) · [Public checksums](SHA256SUMS.txt) |

This export omits private inputs and deployment tools. The public checksums cover the sanitized files.
