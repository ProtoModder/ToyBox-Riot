# The first two heated attempts

[Archive](README.md) · [0.8.1](versions/0.8.1/README.md) · [0.8.2](versions/0.8.2/README.md)

> [!WARNING]
> **Development archive only. Alpha Link is not ready for use.** It was built and compiled with AI assistance. There is no public loader. Do not flash these snapshots or use them to run a printer. The [0.8.2 shutdown warning and later rechecks](incident.md#follow-up-tests) do not establish physical heater isolation.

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

<a name="why-the-warning-was-likely-a-false-positive"></a>

### Operator-confirmed false positive

**The operator physically checked the printer and confirmed that the 0.8.2 heater warning was a false positive.** The operator intentionally canceled at 5%. The warning followed the cancellation. The operator observed no heater fault or thermal runaway during this incident.

**Likely cause.** The firmware appears to have checked heater drive too soon after shutdown. The original log did not record drive, so it cannot establish the exact timing.

The [0.8.2 cancellation path](versions/0.8.2/source/src/stream.h#L197-L209) cleared the hot state, requested heater-off and checked the first reply immediately after acknowledgment. It made the decision without waiting for a second drive reading. A nonzero drive reading with a zero target could trigger code 7, a fallback off request and code 10. The [panel](versions/0.8.2/source/src/print_screen.h#L190-L192) displayed **“Check heater power!”**

The falling nozzle temperature was evidence of cooling. The [low-temperature check](versions/0.8.2/source/src/stream.h#L69-L81) required the hot state, which the cancellation path had already cleared.

| Offline replay at 209.84 °C and zero target | First and final codes |
|---|---|
| Drive zero at first check | 0 and 0, canceled |
| Drive 31 at first check, zero on the next poll | 7 and 10, warning retained |
| Drive stayed at 31 | 7 and 10, warning retained |

The replay used 31 as a simulated value. The original log omitted drive, so it cannot distinguish the last two cases. The [0.8.5 change](versions/0.8.5/source/src/stream.h#L151-L187) kept the immediate off request and first check. It added two timed rechecks only for an isolated early drive mismatch. The later hardware readings below show why that distinction mattered.

### How to read the diagnostics

The [reason enum](versions/0.8.2/source/src/job.h) supplies the numbers. The plan line counts text lines, including comments. The acknowledgement counter includes accepted plan commands. Progress comes from slicer markers. Those three numbers need not agree.

- **5** means the temperature query failed. **6** is a command response failure.
- **7** is a composite temperature, target or output validation failure. It does not by itself mean that the 220 °C threshold was crossed.
- **9** records a time limit. **10** requires treating shutdown as unconfirmed. **11** is a failed home check.

The [earlier Pi software review](cancel-review.md) separates the UI state change, sender stop and controller evidence. Its warmup warning suggests an offline test case. It does not diagnose this printer.

## Follow-up tests

| Build | What the test added | Evidence |
|---|---|---|
| [0.8.3](versions/0.8.3/README.md) | Separated the first fault from the shutdown decision. The next start stopped during homing before heat was requested. | [Session](versions/0.8.3/logs/Trial/session.jsonl) |
| [0.8.4](versions/0.8.4/README.md) | A cancellation at 2% showed zero target but drive 86 after 58 ms. A gap hid the transition to zero. | [Reading](versions/0.8.4/logs/Trial/shutdown.csv) |
| [0.8.5](versions/0.8.5/README.md) | Added two bounded rechecks for an early drive mismatch. A retained E coordinate caused two start rejections. | [Homing observations](versions/0.8.5/logs/Trial/homing.csv) |
| [0.8.6](versions/0.8.6/README.md) | Accepted the retained coordinate within the reviewed bounds. A supervised early cancellation passed both rechecks. | [Three readings](versions/0.8.6/logs/Trial/shutdown.csv) |
| [0.8.7](versions/0.8.7/README.md) | A timed filament session ended with zero reported drive on both rechecks. | [Filament readings](versions/0.8.7/logs/Trial/shutdown.csv) |

### What the rechecks establish

On 0.8.6 the controller reported drive 82 at 80 ms, then zero at 285 and 445 ms after acknowledgment. The target was zero throughout those three readings. This gives direct evidence of what the controller reported during a later cancellation. It cannot fill the missing samples from 0.8.2 or establish the instant electrical power stopped.

Independent power isolation and thermal protection remain unverified. The early cancellation did not demonstrate a finished print. The [comparison with the Pi host](cancel-review.md) gives further context.
