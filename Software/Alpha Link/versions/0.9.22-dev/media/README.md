# Alpha Link 0.9.22-dev · Riot gallery

[Version notes](../README.md) · [Bridge code](../source/Bridge/) · [Printer UI](../source/src/ui.c) · [All versions](../../../README.md#version-archive)

**ToyBox-Riot, theme #50.** The Signature selector counts from zero and shows ID 49. This version’s Bridge ran with intercepted responses and the 320 × 240 display ran in a native test harness. Readings, profiles, filenames and history are examples. No printer received commands during capture.

## Live Z on two screens

[![Live Z in the Desktop Bridge](bridge/overview.png)](bridge/dashboard.png)

| Printer home | Printing at 42% | Live Z at −0.05 mm |
|:---:|:---:|:---:|
| [![Printer home](panel/home-49.png)](panel/home-49.png) | [![Printing at 42%](panel/matched.png)](panel/matched.png) | [![Live Z at −0.05 mm](panel/z-active.png)](panel/z-active.png) |

Both screens show the same synthetic gauge job at 42%. The saved offset is zero, so the applied change of −0.05 mm is also the total. The job has run for 5 min 11 s with 7 min 10 s remaining. This is the Desktop Live Z 1 interface.

[Full dashboard](bridge/dashboard.png) · [Inline controls](bridge/inline.png) · [Phone layout](bridge/live-phone.png) · [Jog & mesh during a print](bridge/plate-live.png) · [Tune](bridge/tune.png)

## Upload and review

[![Destination selector for a storage-only upload](bridge/upload.png)](bridge/upload.png)

| Selected SD file | After the Bridge check |
|:---:|:---:|
| [![Selected SD file](bridge/file.png)](bridge/file.png) | [![After the Bridge check](bridge/approve.png)](bridge/approve.png) |

The upload destination controls storage. The Bridge review shown here belongs to a specific file. The approval expires after two minutes and can be used once. Heat + print can start motion and heating. The printer’s own check and start screens are shown separately.

| Sample files | Check file | Separate start action |
|:---:|:---:|:---:|
| [![Sample files](panel/files.png)](panel/files.png) | [![Check file](panel/print-cta.png)](panel/print-cta.png) | [![Separate start action](panel/print-ready.png)](panel/print-ready.png) |

## Two plates and a shared grid

[![Height differences between two synthetic plates](bridge/height-map.png)](bridge/comparison.png)

The rear row is at the top. The comparison subtracts A from B at each point and excludes print offsets. Orange indicates a higher reading and blue a lower one.

| Center first | Ninth point | Finished draft |
|:---:|:---:|:---:|
| [![Center first](panel/guide-center.png)](panel/guide-center.png) | [![Ninth point](panel/guide-last.png)](panel/guide-last.png) | [![Finished draft](panel/guide-done.png)](panel/guide-done.png) |

| Arrival at the point | After a fine adjustment |
|:---:|:---:|
| [![Arrival at the point](panel/mesh-arrival.png)](panel/mesh-arrival.png) | [![After a fine adjustment](panel/mesh-adjusted.png)](panel/mesh-adjusted.png) |

| Busy | Loaded | Enabled |
|:---:|:---:|:---:|
| [![Busy](panel/profile-busy.png)](panel/profile-busy.png) | [![Loaded](panel/profile-loaded.png)](panel/profile-loaded.png) | [![Enabled](panel/active-slot.png)](panel/active-slot.png) |

[Jog & mesh](bridge/plate.png) · [Full comparison](bridge/comparison.png) · [Motion menu](panel/motion.png) · [Before Home](panel/lower.png)

## Settings and usage

[![Local plate names, inspection interval and upload preferences](bridge/operator.png)](bridge/settings.png)

[![Synthetic lifetime totals and interrupted-job notice](bridge/totals.png)](bridge/usage.png)

[Usage on a narrow screen](bridge/usage-phone.png) · [Printer settings](panel/settings.png) · [Filament tools](panel/filament.png)

## Theme selector

[![ToyBox-Riot selected for both surfaces](bridge/themes.png)](bridge/themes.png)

[Idle dashboard](bridge/idle.png)
