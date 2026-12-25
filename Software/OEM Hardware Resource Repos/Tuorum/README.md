# Toybox Alpha with a separate ESP12F

[Hardware selector](../README.md) · [All 22 files and wiki topics](files.md) · [Original project](https://github.com/tuorum/Toybox-3D-Printer-Info/tree/7a8fcb488ad08ef759131c606cd70c5a31f163ba) · [Field manual](https://github.com/ProtoModder/ToyBox-Riot/wiki/Tuorum-hardware-reference)

Tuorum documented two front-button Toybox printers and a later repair using a replacement board. Use these records to identify hardware, compare observations and understand where a setting came from. The three relevant pieces are the original controller, a separate Wi-Fi board and the Robin Nano used for the repair.

## Identify the boards

| Inspect | Photographs | What to record |
|---|---|---|
| Motion controller | [Top](https://github.com/tuorum/Toybox-3D-Printer-Info/blob/7a8fcb488ad08ef759131c606cd70c5a31f163ba/Printer%20Controller/Toybox-Controller-Top.jpg) · [Bottom](https://github.com/tuorum/Toybox-3D-Printer-Info/blob/7a8fcb488ad08ef759131c606cd70c5a31f163ba/Printer%20Controller/Toybox-Controller-Bottom.jpg) | Full chip marking, PCB markings and display connector |
| Separate ESP12F module | [Top](https://github.com/tuorum/Toybox-3D-Printer-Info/blob/7a8fcb488ad08ef759131c606cd70c5a31f163ba/Wifi%20Module/Toybox-Wifi-Module-Top.jpg) · [Bottom](https://github.com/tuorum/Toybox-3D-Printer-Info/blob/7a8fcb488ad08ef759131c606cd70c5a31f163ba/Wifi%20Module/Toybox-Wifi-Module-Bottom.jpg) | Module marking, microSD slot and cable destinations |
| Cooling | [Front fan](https://github.com/tuorum/Toybox-3D-Printer-Info/blob/7a8fcb488ad08ef759131c606cd70c5a31f163ba/Front-Cooling-Fan.jpg) · [Part fan](https://github.com/tuorum/Toybox-3D-Printer-Info/blob/7a8fcb488ad08ef759131c606cd70c5a31f163ba/Part-Cooling-Fan.jpg) | Fan location and connector orientation before comparing parts |

A touchscreen can appear on more than one layout. The useful distinction is where the radio and card slot sit. On the [Alpha Link test printer](../../Alpha%20Link/README.md), the ESP32 and SD slot were on the display board and the separate motion controller was an HC32F460.

### Why the chip name matters

The [source README](https://github.com/tuorum/Toybox-3D-Printer-Info/blob/7a8fcb488ad08ef759131c606cd70c5a31f163ba/README.md) mentions STM32F103VET6 in the board description, GD32F303VET6 in a unit note and STM32F303VET6 as a possible variant. The [controller wiki](https://github.com/tuorum/Toybox-3D-Printer-Info/wiki/Printer-Controller) instead records STM32F103VET6 and GD32F103VET6 on two printers. These reports do not establish a revision sequence. Read the whole marking. A shared VET6 suffix alone cannot select firmware.

Tuorum describes factory electronics related to the Robin Mini. The [repair account](https://github.com/tuorum/Toybox-3D-Printer-Info/wiki/My-Modifications) describes choosing a Robin Nano v1.2 for a damaged machine. The [three configuration families](../MKS_Robin_Nano_V1%20%28Tuorum%20Repo%29/README.md) belong with that repair research. The archive does not establish which build produced the controller binary.

**Check the connector pinout.** The [repair notes](https://github.com/tuorum/Toybox-3D-Printer-Info/wiki/My-Hardware-Mods) warn that the Robin Nano v1.2 Wi-Fi header places supply and ground differently from the original harness. A plug that fits can short the supply. These photographs identify parts and cannot verify the wiring of another unit.

## Serial paths and storage

| Observed path | What the record says | What to avoid inferring |
|---|---|---|
| [Legacy USB host connection](https://github.com/tuorum/Toybox-3D-Printer-Info/blob/7a8fcb488ad08ef759131c606cd70c5a31f163ba/README.md) | 250,000 baud reported for that session | The four-wire Wi-Fi connection uses the same protocol |
| [ESP12F to controller](https://github.com/tuorum/Toybox-3D-Printer-Info/blob/7a8fcb488ad08ef759131c606cd70c5a31f163ba/Wifi%20Module/README.md) | MKS serial framing at 115,200 baud during normal communication, with other rates reported in other phases | A USB terminal can substitute for the module |
| [ESP32 touchscreen to HC32](../../Alpha%20Link/versions/0.8.0/README.md) | Alpha Link recorded text command replies over UART at 250,000 baud | The same numerical rate implies compatible boards or electrical connections |

Tuorum [observed a raw print cache](https://github.com/tuorum/Toybox-3D-Printer-Info/blob/7a8fcb488ad08ef759131c606cd70c5a31f163ba/Wifi%20Module/README.md) on a nominal 128 MB card at byte 51,200 (0xC800, sector 100 with 512-byte sectors). Our separate [120 MiB LCD card study](../../Alpha%20Link/versions/0.5.0/README.md) found a [text-heavy region beginning at sector 10](../../Alpha%20Link/versions/0.5.0/logs/SD-Investigation/sectors.csv). The first text-heavy sector is not necessarily the start of a job. Preserve each original card privately. A raw cache may retain prior print data even if a computer cannot mount it.

## Slicing and command research

- [Print notes](https://github.com/tuorum/Toybox-3D-Printer-Info/blob/7a8fcb488ad08ef759131c606cd70c5a31f163ba/Toybox%20print%20settings%20-%20from%20g-code%20log.txt) combine observations from more than one job. A 200 by 200 bed shape appears in comments. That does not establish physical travel. See the [stock slicer comparison](https://github.com/ProtoModder/ToyBox-Riot/wiki/stock%E2%80%90slicer%E2%80%90settings).
- [Kiri:Moto profile](https://github.com/tuorum/Toybox-3D-Printer-Info/blob/7a8fcb488ad08ef759131c606cd70c5a31f163ba/toybox.km) and [sample job](https://github.com/tuorum/Toybox-3D-Printer-Info/blob/7a8fcb488ad08ef759131c606cd70c5a31f163ba/tb2.gcode) provide historical examples. Neither was tested as an OrcaSlicer preset or an Alpha Link job.
- [Command catalog](https://github.com/tuorum/Toybox-3D-Printer-Info/blob/7a8fcb488ad08ef759131c606cd70c5a31f163ba/Toybox-gcode-list-2.txt) includes features that depend on firmware configuration. Look for an actual command and reply on the relevant board before describing support. One example is the [HC32 settings report](../Toybox%20Alpha%20-%20ESP32%20and%20HC32F460/HC32F460/README.md).
- [ESP3D header](https://github.com/tuorum/Toybox-3D-Printer-Info/blob/7a8fcb488ad08ef759131c606cd70c5a31f163ba/Wifi%20Module/ESP3D-3.x-configuration.h) selects MKS serial and directly connected SD storage. It is a configuration artifact. There is no verified ESP3D migration or public Alpha Link loader here.

## Work with the pinned source

The [file index](files.md) works in a browser without downloading the firmware or card image. Git records the external project as a submodule at `7a8fcb488ad08ef759131c606cd70c5a31f163ba`. The main ToyBox-Riot archive and GitHub ZIP do not embed the submodule contents. The existing controller copies remain available independently.

For a local research checkout, run these commands from the root of a Git clone of ToyBox-Riot. The first command fetches the full upstream revision, including its binary files. Neither command communicates with a printer.

```sh
git submodule update --init -- "Software/OEM Hardware Resource Repos/Tuorum/upstream"
python "Software/OEM Hardware Resource Repos/Tuorum/verify.py"
```

The verifier checks Git object identities against the [inventory](inventory.json) and compares the eight files already in ToyBox-Riot. It makes no hardware, compatibility or safety claims. To update the reference, review the upstream changes and revise the pin, inventory, comparison and documentation together.

The upstream project remains under its author's terms. No repository-wide license was identified at this revision. Preserve source notices and confirm permissions before redistributing additional material. The original project credit remains in the [ToyBox-Riot README](../../../README.md).
