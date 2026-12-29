# Alpha Link 0.9.20 · XYZ jog and manual bed mesh

[← 0.9.19-p4](../0.9.19-p4/README.md) · [All milestones](../../README.md#version-archive) · [Riot gallery](media/README.md)

> [!WARNING]
> **AI-assisted research build.** No public loader. Do not flash these files or use them to run a printer. [Shutdown evidence and limits](../../incident.md).

**Installed. Status and already-off request verified without motion.**

## What changed on each screen

The [Bridge](source/Bridge/Web/plate.js) and [touchscreen](source/src/plate_screen.h) share the ESP32’s current position and draft. The panel separates **Jog**, **Mesh** and **SD**. The Bridge displays all three together. Coarse movement uses 1, 5 or 10 mm steps. Fine Z has its own 0.01, 0.05 and 0.10 mm selection.

The [motion worker](source/src/jog_run.h) handles one request at a time and checks position and step counts. Ordinary taps do not queue for later. A current reference is required for jogging. The position report describes controller coordinates. It cannot confirm physical direction or clearance.

## From nine readings to a profile

The front row appears at the bottom on both screens. The ESP32 records the controller position at each point. The interfaces do not supply the contact height. A complete map needs nine readings with a spread of at most 0.50 mm.

The [SD store](source/src/plate_store.h) keeps slots A and B with checksums, alternating records and readback. **Save** writes a slot. **Load** copies a slot into the draft. **Enable** selects compensation. Switching it on or off clears the checked file. Reboot leaves compensation off.

The [Rust interpolator](source/api/src/plate.rs) keeps logical coordinates separate from corrected Z. It holds the nearest grid edge outside the measured rectangle, rounds correction to 0.0025 mm steps, applies it fully through 1 mm and fades to zero at 5 mm. The original SD bytes stay intact. The relative map cannot determine the absolute nozzle gap.

## Evidence and limits

The ESP32 and Bridge reported 0.9.20 after installation. A live plate read and a request to turn off an already-disabled profile succeeded without motion. The offline run included 66 controller and storage cases, profile recovery and 33 further simulations with saved slices and synthetic heights.

**Still unverified on hardware** — jog direction, bed clearance, measurement repeatability, absolute reference and compensated first-layer quality. The [completed 62-layer print](../0.9.19-p4/README.md) occurred on p4 before this feature. No real plate measurements are included.

## Screen comparison

[![Bridge showing the simulated nine-point mesh](media/bridge/mesh.png)](media/README.md)

| Jog at Z 5.00 | Nine readings | SD profile A |
|:---:|:---:|:---:|
| [![Jog at Z 5.00](media/panel/plate-jog.png)](media/panel/plate-jog.png) | [![Nine readings](media/panel/plate-grid.png)](media/panel/plate-grid.png) | [![SD profile A](media/panel/plate-save.png)](media/panel/plate-save.png) |

*Offline ToyBox-Riot simulations, theme #50. The screens use sample data.* [Full gallery](media/README.md)

## Snapshot

| Scope | Record |
|---|---|
| Private build | 0.9.20 · 1,320,768 bytes · image withheld |
| Source | [Firmware](source/src/) · [Rust API](source/api/) · [Bridge](source/Bridge/) |
| Changes from 0.9.19-p4 | [11 added, 34 changed, 0 removed](changes.md) |
| Evidence | [12 records](logs/README.md) · [Public checksums](SHA256SUMS.txt) |

[Architecture](../../architecture.md) · [Publication policy](../../archive.md)
