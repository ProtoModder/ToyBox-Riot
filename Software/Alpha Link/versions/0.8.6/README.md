# Alpha Link 0.8.6 · Homing after a canceled print

[← 0.8.5](../0.8.5/README.md) · [All versions](../../README.md#version-archive) · [How it works](../../architecture.md) · [Publication policy](../../archive.md)

> [!WARNING]
> **Research archive only.** AI-assisted development build. No public loader. Do not flash these files or use them to operate a printer. [Shutdown evidence and limits](../../incident.md).

**Print started, early cancel passed both rechecks**

The previous canceled job ended with E 1.02943. The next home report rounded that to 1.03. The revised parser accepts the reviewed job’s bounded extruder coordinate while keeping the XYZ, step count, acknowledgment and idle checks. The later extruder reset still requires zero.

The [home reply](logs/Trial/homing.csv) passed in 2.289 seconds. The [supervised trial](logs/Trial/session.jsonl) reached running and stopped on plan line 596 after 591 acknowledged commands. The controller reported no fault.

| Time after heater-off acknowledgment | Sample | Target | Reported drive |
|---:|---:|---:|---:|
| 80 ms | 330 | 0 °C | 82 |
| 285 ms | 331 | 0 °C | 0 |
| 445 ms | 332 | 0 °C | 0 |

[Controller readings](logs/Trial/shutdown.csv) document an early cancellation on one unit. The test did not measure physical power cutoff or finish a print.

## Snapshot

| Scope | Record |
|---|---|
| Private build | `0.8.6-diag` · 1,237,520 bytes · image withheld |
| Source | [Firmware](source/src/) · [Bridge UI](source/Bridge/) · [Rust API](source/api/) |
| Comparison with 0.8.5 | [1 added, 11 changed, 0 removed](changes.md) |
| Verification | [8 records](logs/README.md) · [Public checksums](SHA256SUMS.txt) |

This export omits private inputs and deployment tools. The public checksums cover the sanitized files.
