# Alpha Link 0.9.19 · Bridge and printer screens

[Version notes](../README.md) · [Panel source](../source/src/ui.c) · [Archive](../../../README.md)

**ToyBox-Riot, theme #50.** The selector counts from zero and shows 49. The 320 × 240 frames come from this version’s touchscreen code running on a host with simulated hardware. All job states and readings are examples.

The [Bridge](../source/Bridge/) ran in an isolated browser with simulated responses. No printer received a command. Narrow views illustrate the layout only. The paired dashboard runs on the laptop.

[![Dashboard](bridge/dashboard.png)](bridge/dashboard.png)

## Check and reopen

A rejected move identifies the line to review. A successful check marks just one job. The operator must reopen it on the printer before preparation.

| Rejected move on line 24 | Check complete |
|---|---|
| [![Rejected move on line 24](panel/blocked.png)](panel/blocked.png) | [![Check complete](panel/checked.png)](panel/checked.png) |

| Check result | Reopened job |
|---|---|
| [![Check result](bridge/check-result.png)](bridge/check-result.png) | [![Reopened job](panel/review.png)](panel/review.png) |

[Checked metadata](bridge/checked.png) · [File library](bridge/library.png) · [Layer viewer](bridge/viewer.png)

## One job on two screens

Both screens show the gauge at layer 21 of 50. The current target is 210 °C. The draft proposes 80% XY speed and 207 °C, then restores 100% and 210 °C after layer 30.

| Print status at 42% | Reset both draft |
|---|---|
| [![Print status at 42%](panel/live.png)](panel/live.png) | [![Reset both draft](panel/tune.png)](panel/tune.png) |

[![Tune draft](bridge/tune-detail.png)](bridge/tune-detail.png)

[Full dialog in context](bridge/tune.png) · [Idle](bridge/idle.png) · [Narrow dashboard](bridge/mobile.png) · [Narrow Tune](bridge/mobile-tune.png)

## Calibration and history

The measurements below are examples. The calibration page keeps measurements in the browser. History reads job results from the printer’s SD card. The temperature timeline belongs to the Bridge.

[![Calibration block and sample measurements](bridge/calibration.png)](bridge/calibration.png)

[![Job results](bridge/results.png)](bridge/results.png)

[Full history](bridge/history.png) · [Narrow calibration view](bridge/mobile-calibration.png)

## Console and presentation

These are 0.9.19 views of the paired commands introduced in [0.9.10](../../0.9.10/README.md) and [0.9.11](../../0.9.11/README.md). The idle timer and the confirmation have separate deadlines.

| Command reference | Present print confirmation |
|---|---|
| [![Command list](bridge/commands.png)](bridge/commands.png) | [![Present print review](bridge/present.png)](bridge/present.png) |

| Home | Idle timer |
|---|---|
| [![Home](panel/home.png)](panel/home.png) | [![Idle timer](panel/idle.png)](panel/idle.png) |

| Moving to Z90 | Presentation complete |
|---|---|
| [![Moving to Z90](panel/present.png)](panel/present.png) | [![Presentation complete](panel/presented.png)](panel/presented.png) |

[Console](bridge/console.png) · [Saved macros](bridge/saved.png) · [Macro editor](bridge/editor.png) · [Templates](bridge/routines.png) · [Machine](bridge/machine.png)

## Theme selector

[![Signature theme selector](bridge/themes.png)](bridge/themes.png)
