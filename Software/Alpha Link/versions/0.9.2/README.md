# Alpha Link 0.9.2 · Present print after a completed job

[← 0.9.1](../0.9.1/README.md) · [All versions](../../README.md#version-archive) · [0.9.3 →](../0.9.3/README.md) · [Architecture](../../architecture.md) · [Publication policy](../../archive.md)

> [!WARNING]
> **Research archive only.** AI-assisted development build. No public loader. Do not flash these files or use them to run a printer. [Shutdown evidence and limits](../../incident.md).

**Installed, presentation simulated**

The first **Present print** button appeared on the result screen after the reviewed cube finished. It required a successful local print, a fresh result, a cool nozzle below 45 °C and a second confirmation. The offer expired after ten minutes. A canceled print or a file scan could not unlock it.

The [presentation routine](source/src/present_run.h) expected the cube to finish at Z35. It checked the travel report and position, advanced in 5 mm steps to Z90, then homed X and Y only. The [screen test](source/Present/panel.c) exercises dismissal, expiry and the temperature boundary.

The ESP32 update was verified. The [33 host scenarios](logs/Trial/summary.txt) covered each of the 11 stop points. They did not establish physical clearance.

## Snapshot

| Scope | Record |
|---|---|
| Private build | `0.9.2-macros` · 1,260,256 bytes · image withheld |
| Source | [Firmware](source/src/) · [Bridge UI](source/Bridge/) · [Rust API](source/api/) |
| Comparison with 0.9.1 | [4 added, 25 changed, 0 removed](changes.md) |
| Verification | [7 records](logs/README.md) · [Public checksums](SHA256SUMS.txt) |

The public checksums cover only the sanitized export. Device-specific inputs and deployment tools stay private.
