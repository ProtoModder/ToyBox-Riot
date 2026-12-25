# Tuorum source index

[Research guide](README.md) · [Board comparison](../README.md) · [Checksums and provenance](inventory.json)

The [bundled folder](source/) contains 21 of the 22 files from [tuorum’s revision `7a8fcb4`](https://github.com/tuorum/Toybox-3D-Printer-Info/tree/7a8fcb488ad08ef759131c606cd70c5a31f163ba). Each linked filename opens the local copy. The original filenames, file contents and directory layout are preserved. The full ESP12F capture is excluded because a device image can contain private configuration.

Seven of the eight older controller files in ToyBox-Riot match byte for byte. The legacy settings text differs only in line endings. The comparison column links those earlier copies.

**Historical material only.** The controller binary has no verified recovery target. The sample job requests heat. The blank card image contains no partitions, filesystem or recovery data.

| Local file or excluded path | Contents and provenance | Older ToyBox-Riot copy |
|---|---|---|
| [README.md](source/README.md) | Project notes and early hardware observations · [Original](https://github.com/tuorum/Toybox-3D-Printer-Info/blob/7a8fcb488ad08ef759131c606cd70c5a31f163ba/README.md) | — |
| [Front-Cooling-Fan.jpg](source/Front-Cooling-Fan.jpg) | Front fan identification photo · [Original](https://github.com/tuorum/Toybox-3D-Printer-Info/blob/7a8fcb488ad08ef759131c606cd70c5a31f163ba/Front-Cooling-Fan.jpg) | — |
| [Part-Cooling-Fan.jpg](source/Part-Cooling-Fan.jpg) | Part cooling fan identification photo · [Original](https://github.com/tuorum/Toybox-3D-Printer-Info/blob/7a8fcb488ad08ef759131c606cd70c5a31f163ba/Part-Cooling-Fan.jpg) | — |
| [Printer Controller/README.md](source/Printer%20Controller/README.md) | Controller family on the two front-button printers · [Original](https://github.com/tuorum/Toybox-3D-Printer-Info/blob/7a8fcb488ad08ef759131c606cd70c5a31f163ba/Printer%20Controller/README.md) | — |
| [Printer Controller/Toybox-Controller-Top.jpg](source/Printer%20Controller/Toybox-Controller-Top.jpg) | Controller component side · [Original](https://github.com/tuorum/Toybox-3D-Printer-Info/blob/7a8fcb488ad08ef759131c606cd70c5a31f163ba/Printer%20Controller/Toybox-Controller-Top.jpg) | [Identical](../MKS_Robin_Nano_V1%20%28Tuorum%20Repo%29/Toybox-Controller-Top.jpg) |
| [Printer Controller/Toybox-Controller-Bottom.jpg](source/Printer%20Controller/Toybox-Controller-Bottom.jpg) | Controller underside · [Original](https://github.com/tuorum/Toybox-3D-Printer-Info/blob/7a8fcb488ad08ef759131c606cd70c5a31f163ba/Printer%20Controller/Toybox-Controller-Bottom.jpg) | [Identical](../MKS_Robin_Nano_V1%20%28Tuorum%20Repo%29/Toybox-Controller-Bottom.jpg) |
| [Printer Controller/Toybox-ALPHA-main-controller-firmeware.bin](source/Printer%20Controller/Toybox-ALPHA-main-controller-firmeware.bin) | Controller binary of uncertain build and target · [Original](https://github.com/tuorum/Toybox-3D-Printer-Info/blob/7a8fcb488ad08ef759131c606cd70c5a31f163ba/Printer%20Controller/Toybox-ALPHA-main-controller-firmeware.bin) | [Identical](../MKS_Robin_Nano_V1%20%28Tuorum%20Repo%29/Toybox-ALPHA-main-controller-firmeware.bin) |
| [Printer Controller/MKS_Robin_Nano_V1/MKS_Marlin_2x/Configuration.h](source/Printer%20Controller/MKS_Robin_Nano_V1/MKS_Marlin_2x/Configuration.h) | MKS Marlin board and motion settings · [Original](https://github.com/tuorum/Toybox-3D-Printer-Info/blob/7a8fcb488ad08ef759131c606cd70c5a31f163ba/Printer%20Controller/MKS_Robin_Nano_V1/MKS_Marlin_2x/Configuration.h) | [Identical](../MKS_Robin_Nano_V1%20%28Tuorum%20Repo%29/MKS_Marlin_2x/Configuration.h) |
| [Printer Controller/MKS_Robin_Nano_V1/MKS_Marlin_2x/Configuration_adv.h](source/Printer%20Controller/MKS_Robin_Nano_V1/MKS_Marlin_2x/Configuration_adv.h) | Companion advanced settings for MKS Marlin · [Original](https://github.com/tuorum/Toybox-3D-Printer-Info/blob/7a8fcb488ad08ef759131c606cd70c5a31f163ba/Printer%20Controller/MKS_Robin_Nano_V1/MKS_Marlin_2x/Configuration_adv.h) | [Identical](../MKS_Robin_Nano_V1%20%28Tuorum%20Repo%29/MKS_Marlin_2x/Configuration_adv.h) |
| [Printer Controller/MKS_Robin_Nano_V1/Marlin-2.1.2/Configuration.h](source/Printer%20Controller/MKS_Robin_Nano_V1/Marlin-2.1.2/Configuration.h) | Marlin 2.1.2 board and motion settings · [Original](https://github.com/tuorum/Toybox-3D-Printer-Info/blob/7a8fcb488ad08ef759131c606cd70c5a31f163ba/Printer%20Controller/MKS_Robin_Nano_V1/Marlin-2.1.2/Configuration.h) | [Identical](../MKS_Robin_Nano_V1%20%28Tuorum%20Repo%29/Marlin-2.1.2/Configuration.h) |
| [Printer Controller/MKS_Robin_Nano_V1/Marlin-2.1.2/Configuration_adv.h](source/Printer%20Controller/MKS_Robin_Nano_V1/Marlin-2.1.2/Configuration_adv.h) | Companion advanced settings for Marlin 2.1.2 · [Original](https://github.com/tuorum/Toybox-3D-Printer-Info/blob/7a8fcb488ad08ef759131c606cd70c5a31f163ba/Printer%20Controller/MKS_Robin_Nano_V1/Marlin-2.1.2/Configuration_adv.h) | [Identical](../MKS_Robin_Nano_V1%20%28Tuorum%20Repo%29/Marlin-2.1.2/Configuration_adv.h) |
| [Printer Controller/MKS_Robin_Nano_V1/MKS_Robin_Nano_V1_old_firmware/robin_nano_cfg.txt](source/Printer%20Controller/MKS_Robin_Nano_V1/MKS_Robin_Nano_V1_old_firmware/robin_nano_cfg.txt) | Older Robin configuration, separate syntax · [Original](https://github.com/tuorum/Toybox-3D-Printer-Info/blob/7a8fcb488ad08ef759131c606cd70c5a31f163ba/Printer%20Controller/MKS_Robin_Nano_V1/MKS_Robin_Nano_V1_old_firmware/robin_nano_cfg.txt) | [Line endings differ](../MKS_Robin_Nano_V1%20%28Tuorum%20Repo%29/MKS_Robin_Nano_V1_old_firmware/robin_nano_cfg.txt) |
| [Wifi Module/README.md](source/Wifi%20Module/README.md) | ESP12F functions, serial interfaces and raw cache · [Original](https://github.com/tuorum/Toybox-3D-Printer-Info/blob/7a8fcb488ad08ef759131c606cd70c5a31f163ba/Wifi%20Module/README.md) | — |
| [Wifi Module/Toybox-Wifi-Module-Top.jpg](source/Wifi%20Module/Toybox-Wifi-Module-Top.jpg) | Wi-Fi board component side · [Original](https://github.com/tuorum/Toybox-3D-Printer-Info/blob/7a8fcb488ad08ef759131c606cd70c5a31f163ba/Wifi%20Module/Toybox-Wifi-Module-Top.jpg) | — |
| [Wifi Module/Toybox-Wifi-Module-Bottom.jpg](source/Wifi%20Module/Toybox-Wifi-Module-Bottom.jpg) | Wi-Fi board underside · [Original](https://github.com/tuorum/Toybox-3D-Printer-Info/blob/7a8fcb488ad08ef759131c606cd70c5a31f163ba/Wifi%20Module/Toybox-Wifi-Module-Bottom.jpg) | — |
| [Wifi Module/ESP3D-3.x-configuration.h](source/Wifi%20Module/ESP3D-3.x-configuration.h) | ESP3D configuration experiment · [Original](https://github.com/tuorum/Toybox-3D-Printer-Info/blob/7a8fcb488ad08ef759131c606cd70c5a31f163ba/Wifi%20Module/ESP3D-3.x-configuration.h) | — |
| `Wifi Module/toybox-wifimodule-esp12f-rom.bin` | **Excluded for privacy.** Full device capture, checksum only. | — |
| [Toybox print settings - from g-code log.txt](source/Toybox%20print%20settings%20-%20from%20g-code%20log.txt) | Print observations from multiple jobs · [Original](https://github.com/tuorum/Toybox-3D-Printer-Info/blob/7a8fcb488ad08ef759131c606cd70c5a31f163ba/Toybox%20print%20settings%20-%20from%20g-code%20log.txt) | — |
| [Toybox-gcode-list-2.txt](source/Toybox-gcode-list-2.txt) | Candidate commands, including conditional features · [Original](https://github.com/tuorum/Toybox-3D-Printer-Info/blob/7a8fcb488ad08ef759131c606cd70c5a31f163ba/Toybox-gcode-list-2.txt) | — |
| [tb2.gcode](source/tb2.gcode) | Historical print job that requests heat on the first line. Inspect as text only. · [Original](https://github.com/tuorum/Toybox-3D-Printer-Info/blob/7a8fcb488ad08ef759131c606cd70c5a31f163ba/tb2.gcode) | — |
| [toybox-blank-sdcard.img.zip](source/toybox-blank-sdcard.img.zip) | Blank 120 MiB image verified to contain only zero bytes · [Original](https://github.com/tuorum/Toybox-3D-Printer-Info/blob/7a8fcb488ad08ef759131c606cd70c5a31f163ba/toybox-blank-sdcard.img.zip) | — |
| [toybox.km](source/toybox.km) | Kiri:Moto profile supplied by the original project · [Original](https://github.com/tuorum/Toybox-3D-Printer-Info/blob/7a8fcb488ad08ef759131c606cd70c5a31f163ba/toybox.km) | — |

## Companion wiki

The source repository and wiki have separate histories. The links below follow the author’s live pages. The research notes used wiki revision `6bfa0b2b6c93`.

| Topic | Author’s notes | How it informs ToyBox-Riot |
|---|---|---|
| Orientation | [Home](https://github.com/tuorum/Toybox-3D-Printer-Info/wiki/Home) · [Wiki and sidebar](https://github.com/tuorum/Toybox-3D-Printer-Info/wiki) | Background and project structure |
| Printer layout | [Hardware](https://github.com/tuorum/Toybox-3D-Printer-Info/wiki/Toybox-Hardware) · [Controller](https://github.com/tuorum/Toybox-3D-Printer-Info/wiki/Printer-Controller) | Front-button units, separate radio, uncertain board variants |
| Wireless storage | [Wi-Fi module](https://github.com/tuorum/Toybox-3D-Printer-Info/wiki/WiFi-Module) | Serial path and raw SD cache |
| Repair | [Modifications](https://github.com/tuorum/Toybox-3D-Printer-Info/wiki/My-Modifications) · [Hardware changes](https://github.com/tuorum/Toybox-3D-Printer-Info/wiki/My-Hardware-Mods) | Replacement controller, fan and hotend observations |
| Alternative firmware | [Firmware work](https://github.com/tuorum/Toybox-3D-Printer-Info/wiki/My-Firmware-Mods) | Planned work and historical configuration families |

The [existing Marlin directory](../MKS_Robin_Nano_V1%20%28Tuorum%20Repo%29/README.md) keeps its paths. Its overview is maintained by ToyBox-Riot. The original upstream controller README is a different document.
