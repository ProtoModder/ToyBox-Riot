# The first two heated attempts

[Archive](README.md) · [0.8.1](versions/0.8.1/README.md) · [0.8.2](versions/0.8.2/README.md)

> [!WARNING]
> **Development archive only. Alpha Link is not ready for use.** It was built and compiled with AI assistance. There is no public loader. Do not flash these snapshots or use them to run a printer. The most recent physical test ended with an unresolved heater shutdown warning.

## Attempt one · a shutdown warning at 0%

The [first log](versions/0.8.1/logs/Trial/cube.jsonl) begins during warmup. At 137 seconds the reported nozzle was 208.59 °C. The controller readings then disappeared briefly. The job stopped and the target returned to zero. There is no raw UART trace of the failing exchange.

The next command after the local warmup wait was an extruder coordinate reset. In a [separate cold diagnostic](versions/0.8.2/logs/LinkFix/cold-session.txt), M114 reported an E coordinate already at zero. The controller returned a position report and an acknowledgement for the reset. The 0.8.1 parser expected the extra position line only during homing.

| Offline reproduction | Normal off writes | Fallback writes | Unread bytes | Outcome |
|---|---:|---:|---:|---|
| [Old parser, captured reply](versions/0.8.2/logs/LinkFix/before.txt) | 0 | 1 | 12 | Unconfirmed off |
| [Revised parser, same reply](versions/0.8.2/logs/LinkFix/after.txt) | 1 | 0 | 0 | Simulated plan completed |

The captured reply reproduced the symptom. Other causes in the original run cannot be excluded.

## Attempt two · operator cancellation at 5%

Version 0.8.2 passed the previous failure point. A person observed physical printing. The [retry log](versions/0.8.2/logs/Trial/retry-082.jsonl) shows the job pause, resume and advance to 5%. The operator reported canceling it. The sampled sequence jumps from running to error. No sample directly records the button press.

| Evidence | What it establishes | What remains unknown |
|---|---|---|
| 4,577 commands acknowledged | The serial stream advanced | Final position and work still queued |
| Target 0, temperature 209.84 °C | The observed target changed | Actual heater drive at the first check |
| First cause 7, final reason 10 | Thermal validation failed and off was unconfirmed | Which individual predicate failed |
| Two unavailable controller readings | A gap in telemetry | Peak temperature and electrical state during the gap |
| Final sample 44.78 °C and idle | Observed cooling | Independent thermal protection, completed part and clean cancellation |

### How to read the diagnostics

The [reason enum](versions/0.8.2/source/src/job.h) supplies the numbers. The plan line counts text lines, including comments. The acknowledgement counter includes accepted plan commands. Progress comes from slicer markers. Those three numbers need not agree.

- **5** means the temperature query failed. **6** is a command response failure.
- **7** is a composite temperature, target or output validation failure. It does not by itself mean that the 220 °C threshold was crossed.
- **9** records a time limit. **10** requires treating shutdown as unconfirmed. **11** is a failed home check.

The [earlier Pi software review](cancel-review.md) separates the UI state change, sender stop and controller evidence. Its warmup warning suggests an offline test case. It does not diagnose this printer.

### Work remaining before another heated trial

Instrument the order of the off request, acknowledgement and fresh heater reports, including drive output and sample age. Replay a stale response, delayed output transition, link loss and real nonzero demand in the offline harness. Require a clear distinction between a canceled job and a fault. Preserve the existing warning when shutdown is uncertain. Independent power isolation and thermal protection remain unverified. No public use or deployment is supported.
