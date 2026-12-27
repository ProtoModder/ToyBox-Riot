# Alpha Link 0.9.9 · Bridge and printer screens

[Version notes](../README.md) · [Bridge source](../source/Bridge/) · [Touchscreen source](../source/src/ui.c) · [Archive](../../../README.md)

**ToyBox-Riot is theme #50.** The selector starts at zero and shows **49 / ToyBox-Riot** under Signature. Both screens use that selection. This gallery pairs an isolated browser with 320 × 240 frames from the display simulator. Filenames, readings, addresses and job states are examples. No printer received commands during capture.

[![Bridge dashboard in the Riot theme](bridge/dashboard.png)](bridge/dashboard.png)

## One job on two screens

The dashboard and printer show the same simulated cube at 42%. The job has run for 30 minutes and 23 seconds. The Tune draft proposes 80% XY speed, a 207 °C target and a pause after layer 75. The current display still shows the applied 210 °C target.

| Print status | Tune draft |
|---|---|
| ![Panel job at 42 percent](panel/print.png) | ![Panel Tune draft at layer 63](panel/tune.png) |

[![Bridge draft with a pause after layer 75](bridge/tune-detail.png)](bridge/tune.png)

[See the entire desktop](bridge/tune.png) · [Compare the idle dashboard](bridge/idle.png) · [Customize dashboard cards](bridge/layout.png)

## Routine templates

The four templates populate a draft. Saving, syncing and confirming a step on the touchscreen are separate actions.

[![Change filament, Nozzle cleanup, Prepare PLA and Finish service](bridge/routines.png)](bridge/routines.png)

| Edit a routine | Preview Home all |
|---|---|
| [![Macro editor and panel preview](bridge/editor.png)](bridge/editor.png) | [![Home all in the editor](bridge/home.png)](bridge/home.png) |
| ![First page of macro slots](panel/macros.png) | ![Panel confirmation for Home all](panel/home-all.png) |

## Present print and motor release

These 0.9.9 views show the page introduced in [0.9.6](../../0.9.6/README.md) and the countdown added in [0.9.7](../../0.9.7/README.md).

| Page 3 | Confirmation |
|---|---|
| ![Present print on the third macro page](panel/page-three.png) | ![Confirm the axes are untouched](panel/confirm.png) |
| **Idle countdown** | **Controller acknowledgment** |
| ![Countdown on the idle screen](panel/idle-count.png) | ![Motors off status](panel/motors-off.png) |

## Files and diagnostics

| SD library | Layer viewer |
|---|---|
| [![Tiles with sample shapes](bridge/library.png)](bridge/library.png) | [![Simulated spiral vase at layer 150](bridge/viewer.png)](bridge/viewer.png) |
| **History** | **Temperature trace** |
| [![Job events](bridge/history.png)](bridge/history.png) | [![Trace for one job](bridge/trace.png)](bridge/trace.png) |
| **Machine** | **Console** |
| [![Storage and printer status](bridge/machine.png)](bridge/machine.png) | [![Simulated events](bridge/console.png)](bridge/console.png) |

## Narrow layouts

| Dashboard | Tune |
|---|---|
| ![Narrow status dashboard](bridge/mobile.png) | ![Narrow Tune dialog](bridge/mobile-tune.png) |

[Full narrow macro editor](bridge/mobile-editor.png) · [Riot home screen](panel/home.png)

## Theme selector

[![Signature theme selected for both the Bridge and touchscreen](bridge/themes.png)](bridge/themes.png)

The theme preview uses example artwork. A matched label here describes the simulated display. The [publication notes](../../../archive.md) explain what was withheld.
