# Alpha Link 0.9.3 · Test Present on an empty bed

[← 0.9.2](../0.9.2/README.md) · [All versions](../../README.md#version-archive) · [0.9.4 →](../0.9.4/README.md) · [Architecture](../../architecture.md) · [Publication policy](../../archive.md)

> [!WARNING]
> **Research archive only.** AI-assisted development build. No public loader. Do not flash these files or use them to run a printer. [Shutdown evidence and limits](../../incident.md).

**Hardware stopped at 0% with error 13**

Testing the final movement previously required a completed cube. **Test Present** introduced a separate empty-bed diagnostic with its own confirmation and initial homing sequence. That initial home is specific to the diagnostic. The normal post-print path continued to preserve the Z reference.

The [diagnostic harness](source/TestPresent/run.c) covered 36 scenarios, including all 18 possible stop points. The [touchscreen tests](source/TestPresent/panel.c) covered cooldown, rejection and stale state.

**The physical test stopped at 0% with error 13.** The controller’s limits reply did not match the decoder. [The next snapshot](../0.9.4/README.md) documents the recorded reply and the regression tests.

## Snapshot

| Scope | Record |
|---|---|
| Private build | `0.9.3-macros` · 1,262,688 bytes · image withheld |
| Source | [Firmware](source/src/) · [Bridge UI](source/Bridge/) · [Rust API](source/api/) |
| Comparison with 0.9.2 | [4 added, 21 changed, 0 removed](changes.md) |
| Verification | [7 records](logs/README.md) · [Public checksums](SHA256SUMS.txt) |

The public checksums cover only the sanitized export. Device-specific inputs and deployment tools stay private.
