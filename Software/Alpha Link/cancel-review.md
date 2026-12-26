# What cancellation tells us about Alpha Link

[Alpha Link archive](README.md) · [0.8.2 incident](incident.md) · [Original Pi software](../OEM%20Hardware%20Resource%20Repos/Toybox%20Alpha%20-%20Raspberry%20Pi/README.md) · [Offline review cases](cancel-cases.csv)

**A cancel request, a stopped sender and a confirmed heater shutdown are separate events.** The older Raspberry Pi application shows how those events can diverge. Alpha Link 0.8.2 already checks the heater separately. The 0.8.2 trial ended in a warning. [Later controller readings](incident.md#follow-up-tests) document a separate cancellation on 0.8.6.

This review uses existing evidence. No firmware changed and no new hardware trial took place. Alpha Link remains experimental, with no public loader.

## Two routes through the older application

The references below apply to either of the two identical trees in the private SD export.

| Stage | Source evidence | What it establishes |
|---|---|---|
| Operator input | `toybox.py` lines 177–183 | A short button press while printing calls the client cancellation path. |
| Client state | `client/toyboxClient.py` lines 225–228, 254–262 and 315–322 | One route sets a pending state. The button route sets a canceled state before calling the printer handler. A completion callback also handles cancellation. |
| Stop request | `printerHandler/printerHandler.py` lines 142–146, `bencore/bencore.py` lines 587–592 and `bencore/printJob.py` lines 25–27 | The request sets a flag on the sender's job object. |
| Remaining work | `bencore/printJob.py` lines 50–57 and 103–113 | The sender checks the immediate queue before selecting another file line and handles pending replies before invoking the finish callback. |
| Cleanup | `bencore/bencore.py` lines 472–497 and 499–518 | Both outcomes share cleanup. Outside demo mode the later cleanup definition requests heater-off and also issues motion commands. Do not transplant that sequence into Alpha Link. |

A developer note in `printerHandler/printerHandler.py` lines 16–17 warns that heating could continue after cancellation until later cleanup. Another note in `bencore/bencore.py` lines 12–22 raises a disconnect concern. These notes do not establish timing, cause or frequency.

## What 0.8.2 did

The [sender](versions/0.8.2/source/src/stream.h#L185-L212) checks the stop state. If the run still has heating active, it requests heater-off, checks the acknowledgement and then requests a reading. [Validation](versions/0.8.2/source/src/stream.h#L69-L81) considers temperature, target and reported drive. The [reason codes](versions/0.8.2/source/src/job.h#L7-L15) distinguish the first failure from the final warning.

During the [partial cube trial](incident.md), the operator canceled at 5%. The first fault was 7 and the final warning was 10. The recorded target was zero at 209.84 °C, followed by two missing telemetry samples. The log omitted drive output. Later cooling does not show the exact moment heater demand stopped. Fault 7 combines several checks, so it cannot establish a 220 °C trip by itself.

**The Pi warning concerns warmup. The ESP32 cancellation occurred during printing after a pause and resume.** A common cause remains unproven.

## What to capture in an offline replay

The [eight scenarios](cancel-cases.csv) are proposed checks. None has been run as part of this review. Use synthetic events only. Record monotonic time, current phase, cancel request, last normal job line, pending replies, off request, matching acknowledgement, sample age, temperature, target, drive, first fault and final state.

The UI should be able to distinguish a requested stop from a stopped sender and a confirmed zero-demand report. Missing or stale readings cannot confirm shutdown. Preserve the warning and existing interlocks whenever confirmation is missing. A controller report still cannot establish electrical isolation.
