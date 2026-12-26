# Alpha Link 0.8.8 · 205 °C filament tool experiment

[← 0.8.7](../0.8.7/README.md) · [All versions](../../README.md#version-archive) · [How it works](../../architecture.md) · [Publication policy](../../archive.md)

> [!WARNING]
> **Research archive only.** AI-assisted development build. No public loader. Do not flash these files or use them to operate a printer. [Shutdown evidence and limits](../../incident.md).

**Offline build and simulation only**

The 0.8.7 session hovered around the lower edge of its movement window. This [tool implementation](source/src/tools_run.h) targeted 205 °C and required four consecutive qualifying samples in the 200–210 °C range before enabling a tap.

![Simulated 205 degree Load and Unload screen with a countdown](media/filament.png)

**Offline preview.** The displayed values are simulated. The test printer retained 0.8.7 for this step. The [stream cases](logs/Build/stream.txt) describe host simulations.

## Snapshot

| Scope | Record |
|---|---|
| Private build | `0.8.8-tools` · 1,245,488 bytes · image withheld |
| Source | [Firmware](source/src/) · [Bridge UI](source/Bridge/) · [Rust API](source/api/) |
| Comparison with 0.8.7 | [0 added, 15 changed, 1 removed](changes.md) |
| Verification | [5 records](logs/README.md) · [Public checksums](SHA256SUMS.txt) |

This export omits private inputs and deployment tools. The public checksums cover the sanitized files.
