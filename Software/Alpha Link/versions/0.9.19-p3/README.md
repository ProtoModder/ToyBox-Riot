# Alpha Link 0.9.19-p3 · Split long first-layer moves

[← 0.9.19-p2](../0.9.19-p2/README.md) · [All milestones](../../README.md#version-archive) · [0.9.19-p4 →](../0.9.19-p4/README.md) · [Riot gallery](media/README.md)

> [!WARNING]
> **AI-assisted research build.** No public loader. Do not flash these files or use them to run a printer. [Shutdown evidence and limits](../../incident.md).

**Installed. File check passed. Two starts stopped at homing.**

## Why a valid first layer stopped

Three files contained long, slow deposition lines. At 5 mm/s and the minimum 50% Tune speed, the 14-second command budget allowed only 35 mm. The previous reader reported an extrusion limit. The [new reader](source/api/src/pla.rs) can divide a validated constant-Z XY extrusion into up to 16 absolute moves. The last piece reaches the original endpoint and extrusion value.

The [C reader interface](source/src/pla.h) reserves 304 bytes. A continuation can emit another move without consuming more input. File checking and [SD replay](source/src/sd_plan.h) account for each piece without changing the stored file.

| Offline case | First line rejected by p2 | Lines divided by p3 | Longest piece at 50% |
|---|---:|---:|---:|
| A | 864 | 89 | 7.520 s |
| B | 651 | 105 | 9.234 s |
| C | 600 | 95 | 9.234 s |

## A second problem surfaced on hardware

The printer checked 154,667 lines and reported 62 layers. Two supervised starts then stopped during homing before heating, both with reason 11. [p4](../0.9.19-p4/README.md) explains the unexpected extruder counter.

## Screen comparison

[![Checked file waiting for a separate tap](media/panel/print-ready.png)](media/README.md)

*Offline ToyBox-Riot simulations, theme #50. The screens use sample data.* [Full gallery](media/README.md)

## Snapshot

| Scope | Record |
|---|---|
| Private build | 0.9.19-p3 · 1,309,104 bytes · image withheld |
| Source | [Firmware](source/src/) · [Rust API](source/api/) · [Bridge](source/Bridge/) |
| Changes from 0.9.19-p2 | [0 added, 21 changed, 0 removed](changes.md) |
| Evidence | [11 records](logs/README.md) · [Public checksums](SHA256SUMS.txt) |

[Architecture](../../architecture.md) · [Publication policy](../../archive.md)
