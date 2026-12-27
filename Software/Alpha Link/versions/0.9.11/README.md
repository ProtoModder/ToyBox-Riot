# Alpha Link 0.9.11 · Present print from the Bridge

[← 0.9.10](../0.9.10/README.md) · [All versions](../../README.md#version-archive) · [0.9.12 →](../0.9.12/README.md) · [Riot gallery](media/README.md)

> [!WARNING]
> **Research archive only.** AI-assisted development. No public loader. Do not flash these files or use them to run a printer. [Shutdown evidence and limits](../../incident.md).

**Installed. The operator confirmed presentation on the printer.**

## One built-in action, three entry points

The dashboard, Console and Macros page now offer **Present print** without taking one of the eight saved slots. The [job worker](source/src/remote_job.h) requires a fresh verified position, an idle link, zero heater target and drive, and a nozzle below 45 °C. Cooling and reviewing the result both use up the time available. The confirmation cannot extend it.

The [presentation routine](source/src/present_run.h) raises Z toward 90 mm if needed, retains a higher position and homes X and Y. It does not re-home Z. Motor release, reboot or loss of the link invalidate the reference.

**Bench record.** The operator confirmed travel to Z90 followed by X/Y homing. Separate checks after reboot showed the action locked in all three views. The [Bridge confirmation](../0.9.19/media/bridge/present.png) illustrates the later 0.9.19 UI.

| Moving to Z90 | Presentation complete |
|---|---|
| [![Moving to Z90](media/panel/present.png)](media/panel/present.png) | [![Presentation complete](media/panel/presented.png)](media/panel/presented.png) |

*Offline simulation in ToyBox-Riot, theme #50.* [View the gallery](media/README.md)

## Snapshot

| Scope | Record |
|---|---|
| Milestone | `0.9.11-present` · 1,292,976 bytes · image withheld |
| Source | [Firmware](source/src/) · [Rust API](source/api/) |
| Changes | [Source inventory](changes.md) |
| Evidence | [4 records](logs/README.md) · [Public checksums](SHA256SUMS.txt) |

[Architecture](../../architecture.md) · [Publication policy](../../archive.md)
