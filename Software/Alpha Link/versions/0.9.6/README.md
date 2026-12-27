# Alpha Link 0.9.6 · Present print moves to Macros page 3

[← 0.9.5](../0.9.5/README.md) · [All versions](../../README.md#version-archive) · [0.9.7 →](../0.9.7/README.md) · [Architecture](../../architecture.md) · [Publication policy](../../archive.md)

> [!WARNING]
> **Research archive only.** AI-assisted development build. No public loader. Do not flash these files or use them to run a printer. [Shutdown evidence and limits](../../incident.md).

**Operator confirmed one presentation**

The completion-screen shortcut moved to **Macros → page 3 → Present print**. The first two pages kept all eight editable slots. Dismissing a successful result no longer discarded the position reference or extended its lifetime.

The [position checks](source/src/present_run.h) require a recent verified reference, matching readings and a cool, idle controller. Below Z90, the first step reaches the next 5 mm boundary. At or above Z90, the action leaves Z in place. Only X and Y home. Moving an axis by hand can invalidate the reference.

**The operator confirmed one successful run.** The starting height was not recorded. Separately, the [host sweep](source/MacroPage/anyz.c) covered 39,201 positions. All 3,201 simulated starts at or above Z90 skipped Z movement. [Later Riot screen showing page 3](../0.9.9/media/panel/page-three.png) · rendered with 0.9.9.

## Snapshot

| Scope | Record |
|---|---|
| Private build | `0.9.6-macros` · 1,257,120 bytes · image withheld |
| Source | [Firmware](source/src/) · [Bridge UI](source/Bridge/) · [Rust API](source/api/) |
| Comparison with 0.9.5 | [3 added, 27 changed, 3 removed](changes.md) |
| Verification | [7 records](logs/README.md) · [Public checksums](SHA256SUMS.txt) |

The public checksums cover only the sanitized export. Device-specific inputs and deployment tools stay private.
