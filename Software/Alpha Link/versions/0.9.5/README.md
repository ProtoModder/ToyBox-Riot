# Alpha Link 0.9.5 · Present print after Home all

[← 0.9.4](../0.9.4/README.md) · [All versions](../../README.md#version-archive) · [0.9.6 →](../0.9.6/README.md) · [Architecture](../../architecture.md) · [Publication policy](../../archive.md)

> [!WARNING]
> **Research archive only.** AI-assisted development build. No public loader. Do not flash these files or use them to run a printer. [Shutdown evidence and limits](../../incident.md).

**Both completion paths simulated**

This version offered **Present print** after a completed single-step Home all macro as well as after the reviewed print. Finishing either operation opened a choice. Movement still required a separate confirmation.

| Completed operation | Time available | First verified step |
|---|---|---|
| Home all on an empty bed | 60 seconds | Z5 to Z10 |
| Reviewed cube after cooldown | 10 minutes | Z35 to Z40 |

Both paths continued in 5 mm steps to Z90 and then homed X and Y. The [Home all simulation](source/PresentEnd/home.c) exercised all 17 stop points. The [print replay](source/PresentEnd/finish.c) checked the completed job. The next version moves the action to its own macro page.

## Snapshot

| Scope | Record |
|---|---|
| Private build | `0.9.5-macros` · 1,260,352 bytes · image withheld |
| Source | [Firmware](source/src/) · [Bridge UI](source/Bridge/) · [Rust API](source/api/) |
| Comparison with 0.9.4 | [3 added, 22 changed, 0 removed](changes.md) |
| Verification | [7 records](logs/README.md) · [Public checksums](SHA256SUMS.txt) |

The public checksums cover only the sanitized export. Device-specific inputs and deployment tools stay private.
