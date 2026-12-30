# Alpha Link 0.9.21-p11 · Assisted return and Bridge print review

[← 0.9.21-p10](../0.9.21-p10/README.md) · [All milestones](../../README.md#version-archive) · [0.9.22-dev →](../0.9.22-dev/README.md) · [Riot gallery](media/README.md)

> [!WARNING]
> **AI-assisted research build.** No public loader. Do not flash these files or use them to run a printer. [Shutdown evidence and limits](../../incident.md).

**Frozen offline candidate. The paired unit skipped p11.**

## A fresh reading on each visit

The [jog worker](source/src/jog_run.h) uses the more conservative applicable reading when returning to a measured point. It leaves a margin and requires a new fine Z adjustment before Update becomes available. A previous reading, automatic approach or coarse step cannot substitute for that adjustment. The last guided point finishes lifted. This remains a manual measurement.

## A total rather than a second adjustment

The [profile controls](source/Bridge/Web/plate.js) can save an absolute signed offset. Live Z remains temporary during a job. After completion or a clean cancellation, a separate action can save the previous applied total to the appropriate profile.

## Bridge print review

The [paired file view](source/Bridge/Web/desk.js) separates **Check file** from **Heat + print**. A successful Bridge check creates a one-use approval for the selected SD file that expires after two minutes. Uploading, opening the file and passing the check cannot start a print on their own. The explicit print request can start motion and heating.

The team froze p11 after offline tests. The live unit remained on p9 until [0.9.22-dev](../0.9.22-dev/README.md).

## Screen comparison

| After travel | Ready to update |
|:---:|:---:|
| [![After travel](media/panel/mesh-arrival.png)](media/panel/mesh-arrival.png) | [![Ready to update](media/panel/mesh-adjusted.png)](media/panel/mesh-adjusted.png) |

*Offline ToyBox-Riot simulations, theme #50. The screens use sample data.* [Full gallery](media/README.md)

## Snapshot

| Scope | Record |
|---|---|
| Private build | 0.9.21-p11 · 1,341,488 bytes · image withheld |
| Source | [Firmware](source/src/) · [Rust API](source/api/) · [Bridge](source/Bridge/) |
| Changes from 0.9.21-p10 | [0 added, 35 changed, 0 removed](changes.md) |
| Evidence | [12 records](logs/README.md) · [Public checksums](SHA256SUMS.txt) |

[Architecture](../../architecture.md) · [Publication policy](../../archive.md)
