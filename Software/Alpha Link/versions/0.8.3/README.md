# Alpha Link 0.8.3 · Separate heat and shutdown diagnostics

[← 0.8.2](../0.8.2/README.md) · [All versions](../../README.md#version-archive) · [How it works](../../architecture.md) · [Publication policy](../../archive.md)

> [!WARNING]
> **Research archive only.** AI-assisted development build. No public loader. Do not flash these files or use them to operate a printer. [Shutdown evidence and limits](../../incident.md).

**Cold checks passed, start rejected**

The display records the first thermal fault separately from the shutdown decision. The [stream logic](source/src/stream.h) keeps the request, acknowledgment and controller reading so a later zero reading cannot erase the first failure.

At idle, the display and API reported advancing readings with zero target and drive. In the [next start](logs/Trial/session.jsonl), the operator observed homing, but the parser rejected the exchange on plan line 6. Three commands had been acknowledged. Reason 11 stopped the sequence before it requested heat. This attempt could not test heated cancellation.

## Snapshot

| Scope | Record |
|---|---|
| Private build | `0.8.3-diag` · 1,235,680 bytes · image withheld |
| Source | [Firmware](source/src/) · [Bridge UI](source/Bridge/) · [Rust API](source/api/) |
| Comparison with 0.8.2 | [0 added, 16 changed, 1 removed](changes.md) |
| Verification | [6 records](logs/README.md) · [Public checksums](SHA256SUMS.txt) |

This export omits private inputs and deployment tools. The public checksums cover the sanitized files.
