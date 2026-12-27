# Alpha Link 0.9.4 · Recognize the controller’s Z travel report

[← 0.9.3](../0.9.3/README.md) · [All versions](../../README.md#version-archive) · [0.9.5 →](../0.9.5/README.md) · [Architecture](../../architecture.md) · [Publication policy](../../archive.md)

> [!WARNING]
> **Research archive only.** AI-assisted development build. No public loader. Do not flash these files or use them to run a printer. [Shutdown evidence and limits](../../incident.md).

**Controller report captured and replayed offline**

The 0.9.3 diagnostic failed before the first move. A separate read-only check showed that the controller used a localized enabled marker in its travel report. It reported X80, Y80 and Z98. The first ASCII decoder failed at byte 20.

The [updated parser](source/src/present_run.h) recognizes that specific report and the reviewed enabled profiles with Z90 or Z98. Unknown, disabled and inconsistent reports block presentation. **The destination stayed at Z90.** A reported axis limit alone cannot establish clearance.

The [replay harness](source/ZLimits/replay.c) covered 600 single-bit corruptions and 75 truncations. The [cold diagnostic](source/ZLimits/cold.c) also changed the reply between checks. The public archive omits the private capture used by these tests.

## Snapshot

| Scope | Record |
|---|---|
| Private build | `0.9.4-macros` · 1,263,296 bytes · image withheld |
| Source | [Firmware](source/src/) · [Bridge UI](source/Bridge/) · [Rust API](source/api/) |
| Comparison with 0.9.3 | [2 added, 17 changed, 0 removed](changes.md) |
| Verification | [7 records](logs/README.md) · [Public checksums](SHA256SUMS.txt) |

The public checksums cover only the sanitized export. Device-specific inputs and deployment tools stay private.
