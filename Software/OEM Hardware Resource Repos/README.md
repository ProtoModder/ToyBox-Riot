# Toybox Alpha hardware references

[Project home](../../README.md) · [Software](../readme.md) · [Field manual](https://github.com/ProtoModder/ToyBox-Riot/wiki)

[Firmware and hardware research](Firmware%20research/README.md) covers the model matrix, Marlin targets, firmware inventories and unresolved board assignments.

## Toybox Alpha 1 generations

[Compare Beta, Gen 1, Gen 1.5 and Gen 2](alpha-1-generations.md) before matching your boards to the records below. The secondary grille and mounting holes distinguish the two ESP32 enclosure styles. These community labels apply only to the Alpha 1.

## Start with the radio and the board markings

A touch panel alone does not identify an Alpha. Find the radio, the card slot and the full chip marking on the motion controller. Record those three details before using a wiring diagram, comparing a configuration or choosing a project.

| Observed layout | Evidence to compare | Scope |
|---|---|---|
| Raspberry Pi supplied with the printer, USB Wi-Fi adapter and reported Super Mini controller | [Original Pi application](Toybox%20Alpha%20-%20Raspberry%20Pi/README.md) | Separate motion and LCD serial ports. The Jailbreak project adds a Pi to a different setup. |
| Front button, separate ESP12F board with a microSD slot | [Tuorum’s controller and radio photographs](Tuorum/README.md#identify-the-boards) | Hardware research on two older units. The chip references disagree. |
| Basic display with a separate ESP beside a VET6 board | [ToyBox-Riot Jailbreak build](https://github.com/ProtoModder/ToyBox-Riot/wiki/Toybox-Alpha-Jail-Break-Mod) | Pi-hosted OctoPrint experiment. A separate radio alone does not establish a match. |
| ESP32 on touchscreen PCB `C-00072-X-X-15`, separate HC32F460 | [Stock application extracts and HC32 settings](Toybox%20Alpha%20-%20ESP32%20and%20HC32F460/README.md) · [Alpha Link](../Alpha%20Link/README.md) | Alpha Link is an AI-assisted development project with no public loader. It is not ready for use. |
| Robin Nano installed during a repair | [Configuration comparison](MKS_Robin_Nano_V1%20%28Tuorum%20Repo%29/README.md) | Replacement-board experiments. The factory controller in tuorum’s notes was a modified Robin Mini design. |
| SKR Pico installed with a Pi host | [Klipper conversion](../readme.md#skr-pico-conversion) | Separate replacement-board project |

## What is in this directory?

- [Tuorum](Tuorum/README.md) connects [all 22 files](Tuorum/files.md) and the author’s wiki to the corresponding hardware. The [local snapshot](Tuorum/source/) includes 21 original files. A separate [redacted ESP12F copy](Tuorum/redacted/README.md) preserves selected code for analysis only.
- [MKS Robin Nano V1 configuration notes](MKS_Robin_Nano_V1%20%28Tuorum%20Repo%29/README.md) retain the original project paths for the configurations, controller photos and binary.
- [Manufacturer reference collection](MKS-Robin-Nano-V1.X-master/) contains general MKS material. A matching board name is insufficient evidence for installing firmware.
- [ESP32 and HC32F460](Toybox%20Alpha%20-%20ESP32%20and%20HC32F460/README.md) contains three stock ESP32 application images. The HC32 record is a settings report. No complete controller recovery package is available.

[Report another layout](https://github.com/ProtoModder/ToyBox-Riot/issues) with the full chip marking and a description of the display and radio placement. Remove serial numbers, account details and network identifiers before sharing photos.
