# Robin Nano V1 · Configuration comparison

[Hardware selector](../README.md) · [Tuorum research guide](../Tuorum/README.md) · [Full source index](../Tuorum/files.md)

**Identify the board first.** Tuorum described the original controller as a modified Robin Mini and separately [documented a Robin Nano v1.2 replacement](https://github.com/tuorum/Toybox-3D-Printer-Info/wiki/My-Modifications). These files describe several configurations. Their presence does not establish that any particular printer uses one of them.

**Wiring warning.** Tuorum [reported different supply and ground positions on the replacement Wi-Fi header](https://github.com/tuorum/Toybox-3D-Printer-Info/wiki/My-Hardware-Mods). Verify the exact board and harness before connecting power.

## What the files actually specify

These numbers are transcribed from the named files. They are useful for comparing software assumptions. They do not establish safe travel, thermal limits or calibration for any physical printer.

| Configuration | X / Y settings and Z maximum (mm) | X / Y / Z steps per unit | E entry | Serial setting |
|---|---|---|---|---|
| [Legacy text](MKS_Robin_Nano_V1_old_firmware/robin_nano_cfg.txt) | 80 / 80 / 94 | 94 / 94 / 385 | 92.617 | See the legacy config |
| [MKS Marlin 2.x](MKS_Marlin_2x/Configuration.h#L920) | [80 / 84 / 94](MKS_Marlin_2x/Configuration.h#L1362-L1371) | 94.1177 / 94.1177 / 390 | No fourth value in this initializer | [250,000](MKS_Marlin_2x/Configuration.h#L118) |
| [Marlin 2.1.2](Marlin-2.1.2/Configuration.h#L1170) | [76 / 80 / 94](Marlin-2.1.2/Configuration.h#L1696-L1705) | 93.5 / 93.4 / 390 | 92.617 | [115,200](Marlin-2.1.2/Configuration.h#L114) |

The legacy text uses axis maxima. Both Marlin headers set X and Y maxima from the respective bed sizes. The MKS header has only three entries in the indicated steps initializer. Filling the missing extruder entry from another branch would change the evidence. Read each main header with its own [MKS advanced header](MKS_Marlin_2x/Configuration_adv.h) or [Marlin 2.1.2 advanced header](Marlin-2.1.2/Configuration_adv.h).

## Which machine was tested?

Earlier ToyBox-Riot notes reported a test on a GD32F303VET6. The [original project README](https://github.com/tuorum/Toybox-3D-Printer-Info/blob/7a8fcb488ad08ef759131c606cd70c5a31f163ba/README.md) and [controller wiki](https://github.com/tuorum/Toybox-3D-Printer-Info/wiki/Printer-Controller) mention different F103 and F303 parts. A build manifest connecting the controller image here to an exact chip, board and source revision is missing. The GD32 report cannot verify support for an STM32, or vice versa.

The [top](Toybox-Controller-Top.jpg) and [bottom](Toybox-Controller-Bottom.jpg) photographs are visual references. The [archived controller binary](Toybox-ALPHA-main-controller-firmeware.bin) has the same bytes as tuorum’s copy. The spelling in that filename is intentional. It is not a verified factory recovery image or an Alpha Link build.

## Installation status

The former generic SD and USB procedures lacked a verified mapping between this image and the bootloader on the target printer. Do not use a filename, connector shape or VET6 suffix as evidence of compatibility. Keep a private backup of your own controller and settings. [Compare the configurations with the observed HC32 runtime report](https://github.com/ProtoModder/ToyBox-Riot/wiki/eeprom%E2%80%90and%E2%80%90klipper%E2%80%90settings).

## Source history

Configuration files by [tuorum](https://github.com/tuorum/Toybox-3D-Printer-Info), previously integrated with permission as recorded in the [original ToyBox-Riot notes](https://github.com/ProtoModder/ToyBox-Riot/blob/36683041714d0a183b3fb9116d905c6d139bd777/Software/OEM%20Hardware%20Resource%20Repos/MKS_Robin_Nano_V1%20%28Tuorum%20Repo%29/README.md). Seven existing artifacts are byte-identical to the pinned source. The text configuration has different line endings. No configuration, photo or binary in this directory was replaced.

[Marlin documentation](https://marlinfw.org/docs/) · [Report a discrepancy](https://github.com/ProtoModder/ToyBox-Riot/issues)
