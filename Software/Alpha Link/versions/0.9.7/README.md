# Alpha Link 0.9.7 · Automatic motor release after five idle minutes

[← 0.9.6](../0.9.6/README.md) · [All versions](../../README.md#version-archive) · [0.9.8 →](../0.9.8/README.md) · [Architecture](../../architecture.md) · [Publication policy](../../archive.md)

> [!WARNING]
> **Research archive only.** AI-assisted development build. No public loader. Do not flash these files or use them to run a printer. [Shutdown evidence and limits](../../incident.md).

**Countdown and release observed on hardware**

After an operation that may energize the motors, the ESP32 counts five minutes of verified idle time. Browsing the menu and polling from the Bridge leave the timer running. A busy controller or interrupted telemetry requires a fresh interval. A successful manual release cancels the countdown.

The [idle timer](source/src/motor_idle.h) clears the position reference on release. The post-print presentation window dropped from ten minutes to five. The window following homing or presentation stayed at 60 seconds. The [host tests](source/IdleMotors/timeout.c) cover interruptions and uncertain replies.

**The operator observed the release.** The [79 filtered samples](logs/Trial/countdown.csv) start with 261 seconds remaining and end with controller acknowledgment. The trace covers only the final part of the interval. Stepper current was not measured. [Later Riot countdown screen](../0.9.9/media/panel/idle-count.png) · rendered with 0.9.9.

## Snapshot

| Scope | Record |
|---|---|
| Private build | `0.9.7-macros` · 1,258,944 bytes · image withheld |
| Source | [Firmware](source/src/) · [Bridge UI](source/Bridge/) · [Rust API](source/api/) |
| Comparison with 0.9.6 | [3 added, 25 changed, 0 removed](changes.md) |
| Verification | [8 records](logs/README.md) · [Public checksums](SHA256SUMS.txt) |

The public checksums cover only the sanitized export. Device-specific inputs and deployment tools stay private.
