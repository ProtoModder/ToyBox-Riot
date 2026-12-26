# Toybox Alpha 1 — Hardware Generation Identification

[Hardware references](README.md) · [Project home](../../README.md) · [Field manual](https://github.com/ProtoModder/ToyBox-Riot/wiki)

**Beta, Gen 1, Gen 1.5 and Gen 2 are four community-defined generations of the Toybox Alpha 1.** An Alpha 1 Gen 2 is still an Alpha 1. The [retail Alpha 2](Firmware%20research/README.md#retail-machines-and-manufacturer-evidence) is a separate model. The generation labels also differ from PCB revision numbers.

This classification draws on historical research, physical differences between enclosures and known electronics configurations. Start with the underside of the printer. Look for the secondary ventilation grille and check whether the second set of four mounting holes has screws, is empty or is absent.

## Compare the four generations

| Feature | Beta | Gen 1 | Gen 1.5 | Gen 2 |
|---|---|---|---|---|
| Host controller | Raspberry Pi | ESP8266 | ESP32-WROOM | ESP32-WROOM |
| Motion controller | CreatBot Super Mini board¹ | Robin Nano-based board² | HC32F460 | HC32F460 |
| Wi-Fi | USB adapter | ESP8266 | Integrated ESP32 | Integrated ESP32 |
| Secondary ventilation grille | Unconfirmed | Present | Present | Absent |
| Secondary mounting holes | Unconfirmed | Four populated | Four unpopulated | Absent |

¹ **Beta board identification.** The community classification associates the Beta with the CreatBot Super Mini platform. The [historical research](Firmware%20research/evidence.md#createbot-and-makerbase) uses the spelling *Createbot*. The exact manufacturer and board match remain unconfirmed.

² **Gen 1 board identification.** The table records the community’s Robin Nano-based classification. Tuorum describes a [modified Robin Mini in the original printer](https://github.com/tuorum/Toybox-3D-Printer-Info/wiki/Printer-Controller) and a [Robin Nano v1.2 fitted during a repair](https://github.com/tuorum/Toybox-3D-Printer-Info/wiki/My-Modifications). Check the board in the individual machine.

## Compare the undersides

Find the smaller grille to the left of the two tall columns of slots. Look just above its first slot, then at both ends of the short slot lower down. Those are the four mounting positions to compare.

| Gen 1 pattern · Four screws | Gen 1.5 pattern · Four empty holes |
|:---:|:---:|
| <img src="../../docs/alpha-1/gen-1-wide.png" width="300" alt="Underside with the secondary grille at left and the main vents at right"> | <img src="../../docs/alpha-1/gen-1-5-wide.png" width="300" alt="Underside with the same secondary grille and unused mounting positions"> |
| <img src="../../docs/alpha-1/gen-1-screws.png" width="198" alt="Two silver screw heads above the top slot and two flanking the short slot"> | <img src="../../docs/alpha-1/gen-1-5-holes.png" width="198" alt="Two empty holes above the top slot and two flanking the short slot"> |
| eBay listing photo | ShopGoodwill listing photo |

**Gen 2** omits this smaller grille and its four mounting holes. The Beta grille layout remains unconfirmed.

These are direct crops from listing screenshots. They show the enclosure features only. A previous owner may have removed screws, so check the Wi-Fi module and controller markings before choosing a project.

## What to look for

### Beta

The reported factory setup paired a Raspberry Pi host with a Super Mini motion board and an external USB Wi-Fi adapter. A Pi added later for OctoPrint can look similar. The original Beta SD card dump is preserved on Google Drive. The [public Pi software notes](Toybox%20Alpha%20-%20Raspberry%20Pi/README.md) describe the application files exported from the card.

### Gen 1

Look for the physical front button, a separate ESP8266 Wi-Fi controller and two sets of four mounting holes underneath. Both sets have screws. The secondary ventilation grille is present. Compare the [controller and ESP12F board photographs](Tuorum/README.md#identify-the-boards) with the actual unit.

**[Original Jailbreak demo](https://github.com/ProtoModder/ToyBox-Riot/wiki/Toybox-Alpha-Jail-Break-Mod#the-original-jailbreak-in-action).** ProtoModder confirmed that the printer in the video has a VET6 motion controller and a separate ESP8266. The front button and Wi-Fi layout match Gen 1. ProtoModder added the Raspberry Pi Zero 2 to run OctoPrint. The Beta shipped with a Pi.

### Gen 1.5

The interface moved to an ESP32-WROOM paired with an HC32F460 motion controller. The enclosure retained the earlier tooling. The secondary ventilation grille remains and the second set of four mounting holes is empty.

### Gen 2

The revised enclosure omits both the secondary ventilation grille and the second set of mounting holes. Gen 2 shares the [ESP32-WROOM and HC32F460 architecture](Toybox%20Alpha%20-%20ESP32%20and%20HC32F460/README.md) with Gen 1.5.

## Development implications

| Alpha 1 generation | Development focus |
|---|---|
| Beta | Preserve historical firmware and study the original Raspberry Pi software. |
| Gen 1 | Develop firmware separately and investigate ESP8266 compatibility. |
| Gen 1.5 and Gen 2 | Share the [Alpha Link](../Alpha%20Link/README.md) development target, subject to verification of each PCB revision. |

> [!IMPORTANT]
> Enclosure features give a preliminary identification only. Before installing firmware or attempting recovery, confirm the PCB identifiers, full MCU markings and flash layout on the individual printer. A shared development target does not establish that two boards can use the same firmware image.
