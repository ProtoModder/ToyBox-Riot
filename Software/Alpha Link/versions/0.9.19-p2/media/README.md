# Alpha Link 0.9.19-p2 · Bridge and printer screens

[Version notes](../README.md) · [Bridge source](../source/Bridge/) · [Panel code](../source/src/ui.c) · [Archive](../../../README.md)

**ToyBox-Riot, theme #50.** Both surfaces use selector ID 49. This version’s Bridge ran in an isolated browser with intercepted requests. Its 320 × 240 printer frames came from the C touchscreen test with simulated hardware. All readings, names and file sizes shown here are examples. No commands reached a printer.

## Print preflight

| Print on the file page | Checked and awaiting a new tap |
|:---:|:---:|
| [![Print on the file page](panel/print-cta.png)](panel/print-cta.png) | [![Checked and awaiting a new tap](panel/print-ready.png)](panel/print-ready.png) |

The example uses a placeholder file size and a slicer estimate. The result waits for a new tap. No completed print is shown.

## Home all

[![Home all confirmation](bridge/review.png)](bridge/review.png)

The action name appears on the confirmation button. Compare [the p1 checkbox](../../0.9.19-p1/media/bridge/review.png).

## Dashboard and theme

[![Bridge dashboard with example telemetry](bridge/dashboard.png)](bridge/dashboard.png)

[![Signature selector showing ToyBox-Riot](bridge/themes.png)](bridge/themes.png)
