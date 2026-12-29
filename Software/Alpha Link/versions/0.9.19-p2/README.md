# Alpha Link 0.9.19-p2 · Warm retries and one Bridge confirmation

[← 0.9.19-p1](../0.9.19-p1/README.md) · [All milestones](../../README.md#version-archive) · [0.9.19-p3 →](../0.9.19-p3/README.md) · [Riot gallery](media/README.md)

> [!WARNING]
> **AI-assisted research build.** No public loader. Do not flash these files or use them to run a printer. [Shutdown evidence and limits](../../incident.md).

**Installed. Warm starts were simulated.**

## Why the old gate blocked retries

The original temperature check prevented homing or retrying while the nozzle was cooling after cancellation. The [controller checks](source/src/tools_run.h) and [job stream](source/src/stream.h) now distinguish a warm nozzle from an active heater. The retry path requires a dismissed result, a fresh idle reading, zero target, zero drive and a temperature from 5 °C to below 220 °C. The nozzle can still be hot.

## What changed on the laptop

The [Bridge confirmation](source/Bridge/Web/commands.js) replaces the checkbox and generic second step with a single action-specific confirmation. Home all, Present print, Motors off and saved steps still require review. Stale, expired, changed and repeated requests are rejected. The [presentation routine](source/src/present_run.h) still needs a valid reference and only homes X and Y.

Two 62-layer jobs and one 59-layer reference exercised warm restart at 210 °C and Home and Present at 90 °C in simulation. These checks did not request movement or heat from the physical unit.

## Screen comparison

| p1 checkbox | p2 single confirmation |
|:---:|:---:|
| [![p1 checkbox](../0.9.19-p1/media/bridge/review.png)](../0.9.19-p1/media/bridge/review.png) | [![p2 single confirmation](media/bridge/review.png)](media/bridge/review.png) |

*Offline ToyBox-Riot simulations, theme #50. The screens use sample data.* [Full gallery](media/README.md)

## Snapshot

| Scope | Record |
|---|---|
| Private build | 0.9.19-p2 · 1,308,288 bytes · image withheld |
| Source | [Firmware](source/src/) · [Rust API](source/api/) · [Bridge](source/Bridge/) |
| Changes from 0.9.19-p1 | [0 added, 29 changed, 0 removed](changes.md) |
| Evidence | [11 records](logs/README.md) · [Public checksums](SHA256SUMS.txt) |

[Architecture](../../architecture.md) · [Publication policy](../../archive.md)
