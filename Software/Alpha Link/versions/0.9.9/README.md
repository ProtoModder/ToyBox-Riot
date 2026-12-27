# Alpha Link 0.9.9 · Live Tune and routine templates

[← 0.9.8](../0.9.8/README.md) · [All versions](../../README.md#version-archive) · [Architecture](../../architecture.md) · [Publication policy](../../archive.md)

> [!WARNING]
> **Research archive only.** AI-assisted development build. No public loader. Do not flash these files or use them to run a printer. [Shutdown evidence and limits](../../incident.md).

**Installed, cold checks passed, tuning simulated**

**Live Tune** puts a running job’s settings on the Bridge and the printer. The same simulated job appears below at layer 63 of 150. Its draft calls for 80% XY speed, a 207 °C target and a single pause after layer 75. The screenshots show an edit before Apply.

[![ToyBox-Riot dashboard showing the simulated print at 42 percent](media/bridge/dashboard.png)](media/README.md)

| Bridge draft | Touchscreen draft |
|---|---|
| [![Bridge Tune dialog](media/bridge/tune-detail.png)](media/bridge/tune.png) | ![Touchscreen Tune screen with matching settings](media/panel/tune.png) |

[Full gallery](media/README.md) · [Mobile Tune](media/bridge/mobile-tune.png) · [Panel UI](source/src/tune_screen.h) · [Bridge UI](source/Bridge/Web/tune.js)

## What can change during a job?

| Control | Scope in this build |
|---|---|
| XY speed | 50–100% in 5% steps. Only eligible moves change. The stored file, extrusion distances, retracts and Z travel stay unchanged. |
| Nozzle | A running hot job can request 205–210 °C. The worker checks the reply and reported target. |
| Layer action | Pause once or restore 100% after a selected layer through 149. The pause timeout remains 60 seconds. |
| Job state | Pause, resume and cancel depend on the current phase and job revision. A stale edit requires a fresh review. |

The [job manager](source/src/job.c) checks the request again before the [stream worker](source/src/stream.h) acts. A request can be accepted before the new value appears in telemetry. Flow, fan and Z offset remain unavailable. OrcaSlicer only uploads files. The touchscreen still starts the single reviewed job.

## Routine templates

The [Bridge editor](source/Bridge/Web/macros.js) adds four drafts. Choosing one edits a draft. Saving to the Bridge and syncing to the card are separate actions. Each step still requires confirmation at the printer.

| Template | Sequence |
|---|---|
| Change filament | Unload → Load → Purge → Cooldown |
| Nozzle cleanup | Preheat → Purge → Cooldown |
| Prepare PLA | Home → Load → Purge → Cooldown |
| Finish service | Cooldown → Motors off |

[![Four routine templates in the simulated Bridge editor](media/bridge/routines.png)](media/README.md#routine-templates)

## What was verified?

The [cold hardware check](logs/Trial/summary.txt) covered boot, four touch targets, the Riot theme, SD readback and status subscriptions. The final combined test received 23 notifications. The largest observed gap was 1.209 seconds.

**Heating, motion, in-print adjustments and live job controls remain unverified on hardware for this build.** The [host simulations](logs/Trial/simulation.txt) used synthetic controller replies. The [Alpha Moon notes](../../moonraker.md#live-status-and-tuning) explain which calls belong to the paired Bridge.

The original job, layer index and thumbnail stay private. The public Rust tests use a synthetic cube image. The two Tune screenshots use the same draft values in isolated simulations.

## Snapshot

| Scope | Record |
|---|---|
| Private build | `0.9.9-moon` · 1,287,552 bytes · image withheld |
| Source | [Firmware](source/src/) · [Bridge UI](source/Bridge/) · [Rust API](source/api/) |
| Comparison with 0.9.8 | [11 added, 20 changed, 0 removed](changes.md) |
| Verification | [11 records](logs/README.md) · [Public checksums](SHA256SUMS.txt) |

The public checksums cover only the sanitized export. Device-specific inputs and deployment tools stay private.
