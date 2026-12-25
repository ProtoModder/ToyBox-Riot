# Toybox Alpha with a separate ESP12F

[Hardware selector](../README.md) · [All 22 files and wiki topics](files.md) · [Original project](https://github.com/tuorum/Toybox-3D-Printer-Info/tree/7a8fcb488ad08ef759131c606cd70c5a31f163ba) · [Field manual](https://github.com/ProtoModder/ToyBox-Riot/wiki/Tuorum-hardware-reference)

Tuorum documented two front-button Toybox printers and a later repair using a replacement board. Use these records to identify hardware, compare observations and understand where a setting came from. The three relevant pieces are the original controller, a separate Wi-Fi board and the Robin Nano used for the repair.

**Included in the [ToyBox-Riot ZIP](https://github.com/ProtoModder/ToyBox-Riot/archive/refs/heads/main.zip).** Browse the [local source files](source/) or use the [annotated index](files.md). The [redacted ESP12F copy](redacted/README.md) preserves selected program code at its original offsets. The raw device image is excluded for privacy. **Never flash the redacted file.**

## Identify the boards

| Motion controller | Separate ESP12F board |
|---|---|
| [![Original controller, top view](source/Printer%20Controller/Toybox-Controller-Top.jpg)](source/Printer%20Controller/Toybox-Controller-Top.jpg) | [![ESP12F board, radio side](source/Wifi%20Module/Toybox-Wifi-Module-Top.jpg)](source/Wifi%20Module/Toybox-Wifi-Module-Top.jpg) |

| Inspect | Photographs | What to record |
|---|---|---|
| Motion controller | [Top](source/Printer%20Controller/Toybox-Controller-Top.jpg) · [Bottom](source/Printer%20Controller/Toybox-Controller-Bottom.jpg) | Full chip marking, PCB markings and display connector |
| Separate ESP12F module | [Top](source/Wifi%20Module/Toybox-Wifi-Module-Top.jpg) · [Bottom](source/Wifi%20Module/Toybox-Wifi-Module-Bottom.jpg) | Module marking, microSD slot and cable destinations |
| Cooling | [Front fan](source/Front-Cooling-Fan.jpg) · [Part fan](source/Part-Cooling-Fan.jpg) | Fan location and connector orientation before comparing parts |

A touchscreen can appear on more than one layout. The useful distinction is where the radio and card slot sit. On the [Alpha Link test printer](../../Alpha%20Link/README.md), the ESP32 and SD slot were on the display board and the separate motion controller was an HC32F460.

### Why the chip name matters

The [source README](source/README.md) mentions STM32F103VET6 in the board description, GD32F303VET6 in a unit note and STM32F303VET6 as a possible variant. The [controller wiki](https://github.com/tuorum/Toybox-3D-Printer-Info/wiki/Printer-Controller) instead records STM32F103VET6 and GD32F103VET6 on two printers. These reports do not establish a revision sequence. Read the whole marking. A shared VET6 suffix alone cannot select firmware.

Tuorum describes factory electronics related to the Robin Mini. The [repair account](https://github.com/tuorum/Toybox-3D-Printer-Info/wiki/My-Modifications) describes choosing a Robin Nano v1.2 for a damaged machine. The [three configuration families](../MKS_Robin_Nano_V1%20%28Tuorum%20Repo%29/README.md) belong with that repair research. The archive does not establish which build produced the controller binary.

**Check the connector pinout.** The [repair notes](https://github.com/tuorum/Toybox-3D-Printer-Info/wiki/My-Hardware-Mods) warn that the Robin Nano v1.2 Wi-Fi header places supply and ground differently from the original harness. A plug that fits can short the supply. These photographs identify parts and cannot verify the wiring of another unit.

## Serial paths and storage

| Observed path | What the record says | What to avoid inferring |
|---|---|---|
| [Legacy USB host connection](source/README.md) | 250,000 baud reported for that session | The four-wire Wi-Fi connection uses the same protocol |
| [ESP12F to controller](source/Wifi%20Module/README.md) | MKS serial framing at 115,200 baud during normal communication, with other rates reported in other phases | A USB terminal can substitute for the module |
| [ESP32 touchscreen to HC32](../../Alpha%20Link/versions/0.8.0/README.md) | Alpha Link recorded text command replies over UART at 250,000 baud | The same numerical rate implies compatible boards or electrical connections |

Tuorum [observed a raw print cache](source/Wifi%20Module/README.md) on a nominal 128 MB card at byte 51,200 (0xC800, sector 100 with 512-byte sectors). Our separate [120 MiB LCD card study](../../Alpha%20Link/versions/0.5.0/README.md) found a [text-heavy region beginning at sector 10](../../Alpha%20Link/versions/0.5.0/logs/SD-Investigation/sectors.csv). The first text-heavy sector is not necessarily the start of a job. Preserve each original card privately. A raw cache may retain prior print data even if a computer cannot mount it.

The bundled [blank card image](source/toybox-blank-sdcard.img.zip) expands to exactly 125,829,120 zero bytes. It contains no filesystem, boot record or factory jobs. It cannot restore a printer’s data.

## Slicing and command research

- [Print notes](source/Toybox%20print%20settings%20-%20from%20g-code%20log.txt) combine observations from more than one job. A 200 by 200 bed shape appears in comments. That does not establish physical travel. See the [stock slicer comparison](https://github.com/ProtoModder/ToyBox-Riot/wiki/stock%E2%80%90slicer%E2%80%90settings).
- [Kiri:Moto profile](source/toybox.km) and [sample job](source/tb2.gcode) provide historical examples. The sample requests heat on its first line. Inspect it as text only. Neither file is a tested OrcaSlicer preset or Alpha Link job.
- [Command catalog](source/Toybox-gcode-list-2.txt) includes features that depend on firmware configuration. Look for an actual command and reply on the relevant board before describing support. One example is the [HC32 settings report](../Toybox%20Alpha%20-%20ESP32%20and%20HC32F460/HC32F460/README.md).
- [ESP3D header](source/Wifi%20Module/ESP3D-3.x-configuration.h) selects MKS serial and directly connected SD storage. It is a configuration artifact. There is no verified ESP3D migration or public Alpha Link loader here.

<a name="work-with-the-pinned-source"></a>

## Verify the bundled files

The [source folder](source/) is part of ordinary clones and GitHub ZIP downloads. No submodule or network access is needed after download. From the ToyBox-Riot root, run this optional check with Python 3.9 or newer.

```sh
python "Software/OEM Hardware Resource Repos/Tuorum/verify.py"
```

The [verifier](verify.py) checks the exact file set, sizes and SHA-256 digests against the [inventory](inventory.json). It checks that the omitted ranges in the research copy contain only erased bytes. It also compares the eight older controller copies, allowing for line-ending differences in text. It never opens a printer connection or executes the sample job. A successful check confirms file integrity only.

## Source and permission

[Tuorum’s Toybox-3D-Printer-Info](https://github.com/tuorum/Toybox-3D-Printer-Info/tree/7a8fcb488ad08ef759131c606cd70c5a31f163ba) is the source of the files in this folder. The ToyBox-Riot maintainer reports receiving verbal permission from tuorum to include this material here. The upstream notices and attribution remain intact. No new license is assigned to third-party material by this import.

The snapshot records revision `7a8fcb488ad08ef759131c606cd70c5a31f163ba`. Its [companion wiki](files.md#companion-wiki) has a separate history. The original project credit remains in the [ToyBox-Riot README](../../../README.md).
