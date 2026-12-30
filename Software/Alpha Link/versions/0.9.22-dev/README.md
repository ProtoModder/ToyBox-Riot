# Alpha Link 0.9.22-dev · Desktop Bridge, plate comparisons and print history

[← 0.9.21-p11](../0.9.21-p11/README.md) · [All milestones](../../README.md#version-archive) · [Riot gallery](media/README.md)

> [!WARNING]
> **AI-assisted research build.** No public loader. Do not flash these files or use them to run a printer. [Shutdown evidence and limits](../../incident.md).

**Installed on one Alpha V1.5. Live Z 1 updated the Desktop interface.**

## What changed on V1.5

The Windows Desktop Bridge gained named plates, an upload destination and inspection reminders. The [operator views](source/Bridge/Web/operations.js) compare plate heights, show usage totals and flag interrupted jobs for review. A pause countdown exposes the existing 60-second window. The factory HC32F460 motion firmware stayed in place.

Uploads go to laptop review or to printer SD. Neither destination starts a job. The [paired file review](source/Bridge/Web/desk.js) separates **Check file** and **Heat + print**. Only the latter requests a start. Approval belongs to the selected SD file and expires after two minutes. Some other controls act immediately.

## Live Z 1

The later Desktop change updated [the Bridge Tune script](source/Bridge/Web/tune.js) without changing the ESP32 image. The dashboard and Jog & mesh now show adjustment buttons, the saved offset, the current change and their total. The gallery shows a synthetic job, including a −0.05 mm change on Mesh A. The offline test intercepted all control requests.

## Data that survives a restart

The [usage records](source/src/continuity.h) retain totals beyond the 32 recent history rows. An interrupted job is a record for review. It does not resume automatically. Optional [startup profile restore](source/src/plate_pin.h) defaults to off. The card, slot, grid, revision and offset must still match. A mismatch or unresolved interruption leaves compensation disabled.

## Hardware record and open checks

The paired V1.5 went directly from p9 to this preview on 30 December 2026. The project calls it p12. The installed firmware identifier is **0.9.22-dev**. Application readback passed. All 15 SD jobs matched across the update, together with the macro bank, saved grids and offsets. The Bridge returned 22 existing history records. The active profile and startup restore were both off.

A separate Home operation briefly showed the monitor as offline. The trace recorded five busy replies, a valid position and a final acknowledgment in 11.669 seconds. The previous temperature sample aged out while the serial worker waited for homing. The display still needs to distinguish a busy controller from a lost link.

The record verifies installation and communication. A complete print started from this Bridge, first-layer results, saved offset retention through a restart and recovery on a second machine remain open. See the [p9 physical evidence](../0.9.21-p9/README.md). Private Desktop executables, pairing and discovery code, update packages, recovery tools and machine data are excluded.

## Screen comparison

[![Live Z in the Desktop Bridge](media/bridge/overview.png)](media/bridge/dashboard.png)

| Printer home | Printing at 42% | Live Z at −0.05 mm |
|:---:|:---:|:---:|
| [![Printer home](media/panel/home-49.png)](media/panel/home-49.png) | [![Printing at 42%](media/panel/matched.png)](media/panel/matched.png) | [![Live Z at −0.05 mm](media/panel/z-active.png)](media/panel/z-active.png) |

*Offline ToyBox-Riot simulations, theme #50. The screens use sample data.* [Full gallery](media/README.md)

## Snapshot

| Scope | Record |
|---|---|
| Private build | 0.9.22-dev · 1,345,616 bytes · image withheld |
| Source | [Firmware](source/src/) · [Rust API](source/api/) · [Bridge](source/Bridge/) |
| Changes from 0.9.21-p11 | [5 added, 38 changed, 0 removed](changes.md) |
| Evidence | [12 records](logs/README.md) · [Public checksums](SHA256SUMS.txt) |

[Architecture](../../architecture.md) · [Publication policy](../../archive.md)
