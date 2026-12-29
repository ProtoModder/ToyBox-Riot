# Alpha Link 0.9.20 · Bridge and printer screens

[Version notes](../README.md) · [Bridge source](../source/Bridge/) · [Panel code](../source/src/ui.c) · [Archive](../../../README.md)

**ToyBox-Riot, theme #50.** Both surfaces use selector ID 49. This version’s Bridge ran in an isolated browser with intercepted requests. Its 320 × 240 printer frames came from the C touchscreen test with simulated hardware. All readings, names and file sizes shown here are examples. No commands reached a printer.

## One map on two screens

[![Bridge Jog and mesh showing nine example contact heights](bridge/mesh.png)](bridge/mesh.png)

| Jog at Z 5.00 | Nine readings | SD profile A |
|:---:|:---:|:---:|
| [![Jog at Z 5.00](panel/plate-jog.png)](panel/plate-jog.png) | [![Nine readings](panel/plate-grid.png)](panel/plate-grid.png) | [![SD profile A](panel/plate-save.png)](panel/plate-save.png) |

The simulated center reads 0.20 mm. The highest and lowest readings are 0.21 and 0.14 mm. The Bridge shows the 0.07 mm spread and the panel shows the same nine values. These values have no calibration use.

[Phone-width layout](bridge/mesh-mobile.png) · [One recorded point](bridge/jog.png) · [Before homing](bridge/mesh-idle.png)

## Position and confirmation

| Jog on the idle page | Waiting for a reference | Home review |
|:---:|:---:|:---:|
| [![Jog on the idle page](panel/jog-idle.png)](panel/jog-idle.png) | [![Waiting for a reference](panel/jog-locked.png)](panel/jog-locked.png) | [![Home review](panel/jog-confirm.png)](panel/jog-confirm.png) |

The panel asks for confirmation before homing. The separate [Bridge Home all review](bridge/review.png) and [Present print review](bridge/present.png) describe different actions. The offline captures show UI states only.

## Print preflight

| Print on the file page | Checked and awaiting a new tap |
|:---:|:---:|
| [![Print on the file page](panel/print-cta.png)](panel/print-cta.png) | [![Checked and awaiting a new tap](panel/print-ready.png)](panel/print-ready.png) |

[File library](bridge/library.png) · [Example history](bridge/history.png) · [Physical completion on the preceding build](../../0.9.19-p4/README.md)

## Dashboard and theme

[![Bridge dashboard with example telemetry](bridge/dashboard.png)](bridge/dashboard.png)

[![Signature selector showing ToyBox-Riot](bridge/themes.png)](bridge/themes.png)
