# Toybox boards, manufacturers and firmware

[HC32 builds and checksums](builds.md) · [Download the research release](https://github.com/ProtoModder/ToyBox-Riot/releases/tag/hc32-research-1) · [FCC photos and reports](phase2.md) · [Hardware guide](../README.md)

**Four HC32 motion applications were built from Toybox’s Marlin source.** All four reproduced byte for byte. No printer was connected. These builds contain no ESP32 software, bootloader or factory backup. No image has been matched against a vendor binary or validated on a retail unit.

**The Alpha 3 name is ambiguous.** Internal photo 8568507 shows a V2.3 board. Toybox’s `Alpha3` software selects V1.5, the marking on the *Alpha 2* filing sample. This evidence does not establish compatibility with either printer.

## Retail machines and manufacturer evidence

The [Alpha 1 hardware guide](../alpha-1-generations.md) uses community labels for four configurations within the Alpha 1 family. Its Gen 2 label is separate from the Alpha 2 retail model below. Gen 1.5 also does not identify a board marked V1.5.

Each FCC report identifies the manufacturer declared for the submitted product. It does not establish who designed the PCB or which parts shipped in every production run. The [FCC index](fcc.csv) records 76 exhibits across six filings. For a blocked attachment, look up the ID in the [FCC equipment search](https://www.fcc.gov/oet/ea/fccid) and use the exhibit number.

| Machine | Manufacturer evidence | Board evidence | Firmware status |
|---|---|---|---|
| Original | **Unconfirmed.** [Createbot Super Mini](evidence.md#createbot-and-makerbase) is a candidate. The archive names Zhejiang Createbot. Its relationship to Ningbo Createbot remains unresolved. | [Raspberry Pi host](../Toybox%20Alpha%20-%20Raspberry%20Pi/README.md) with distinct motion and LCD serial links. | The 2017 Super Mini ZIP contains FTDI drivers. No matching printer firmware found. |
| Alpha 1 / older units | **Unconfirmed.** [Makerbase MKS Robin Mini](evidence.md#createbot-and-makerbase) is a comparison board. | [Community photos](../Tuorum/README.md#identify-the-boards) show a separate ESP12F. Model numbering and STM32/GD32 chip reports conflict. | One 512 KiB controller capture in two locations. The redacted radio file is unsuitable for use. |
| Alpha 2 | **Wuhu R3D Technology Co., Ltd.** · [7406050 p. 1](https://apps.fcc.gov/eas/GetApplicationAttachment.html?id=7406050) | [7406000 pp. 1–3](https://apps.fcc.gov/eas/GetApplicationAttachment.html?id=7406000) · ESP32-HC V1.5 | No verified Alpha 2 target. Matching the `Alpha3` board marking alone is insufficient. |
| Alpha 3 | **Wuhu R3D Technology Co., Ltd.** · [8568508 p. 1](https://apps.fcc.gov/eas/GetApplicationAttachment.html?id=8568508) | [8568507 pp. 2–4](https://apps.fcc.gov/eas/GetApplicationAttachment.html?id=8568507) · ESP32-HC V2.3 | No V2.3 target identified. The similarly named build selects a different board. |
| Alpha 4 | **Jia Xing De Import and Export Co., Ltd.** · [9472807 p. 1](https://apps.fcc.gov/eas/GetApplicationAttachment.html?id=9472807) | [9472777 pp. 1–3](https://apps.fcc.gov/eas/GetApplicationAttachment.html?id=9472777) · ESP32-HC V2.4 | The revision matches the `Alpha4` configuration. [Builds 214 and 221](builds.md) use the CS1237 probe path. Installed version unknown. |
| Comet | **Wuhu R3D Technology Co., Ltd.** · [7723378 p. 1](https://apps.fcc.gov/eas/GetApplicationAttachment.html?id=7723378) | [7723372 pp. 2–5](https://apps.fcc.gov/eas/GetApplicationAttachment.html?id=7723372) · TOYBOX Rev 16 and a separate SPI display | No verified product target. A link to `Charlie` remains unproven. |
| Luna | **Shenzhen Anycubic Technology Co., Ltd.** is the original KX grantee. [Toybox identifies a modified Kobra X](https://maketoys.zendesk.com/hc/en-us/articles/54175490499348-What-kind-of-printer-is-Luna). See [9428018](https://apps.fcc.gov/eas/GetApplicationAttachment.html?id=9428018) and [9428020](https://apps.fcc.gov/eas/GetApplicationAttachment.html?id=9428020). | [KX exhibit 8931137 pp. 4–5](https://apps.fcc.gov/eas/GetApplicationAttachment.html?id=8931137) shows K4_SENSORLESS_V1_8. The Luna filing reuses the KX authorization. No separate Luna PCB photo. | [KX packages](packages.csv) are reference material only. [Toybox describes its own update process](https://maketoys.zendesk.com/hc/en-us/articles/55876811309716-Luna-updates-calibration-and-error-messages). |

## Development targets and other units

| Identity | What the evidence establishes | Limit |
|---|---|---|
| `Alpha3` | [Build 10](builds.md) selects ESP32-HC V1.5. | No retail assignment. |
| `Charlie` | [Build 101](builds.md) selects V4.1. Source history credits Createbot in [b7aca707cb](https://github.com/ToyboxLabs3d/Toybox-Marlin/commit/b7aca707cb914a59cf11de513ebca4d4eff61d45) and [ab65e5c7ad](https://github.com/ToyboxLabs3d/Toybox-Marlin/commit/ab65e5c7adea42e2a27d2fa6d62eb9504a76c3f3). | Commit messages support a contribution, without identifying a retail product or factory. |
| ESP32-HC V4.0 | A [pin header](https://github.com/ToyboxLabs3d/Toybox-Marlin/blob/4fd4fb4910e10f4ccf9f7b471602c0910441fc75/Marlin/src/pins/hc32f4/pins_ESP32_HC_V4_0.h) and base environment exist. | No named product selects this board. Its pins differ from V4.1. No binary produced. |
| Luna prototype | [9def1052df](https://github.com/ToyboxLabs3d/Toybox-Marlin/commit/9def1052df884821cd9814689b0d2e18add04370) describes a second prototype. [Luna-Given-to-CB-8.3.25](https://github.com/ToyboxLabs3d/Toybox-Marlin/tree/bc2d597142f18ed704ae27d027a865588252fe87) has Alpha3 and Charlie environments. | No link established to retail Luna firmware. |
| [Alpha Link test unit](../Toybox%20Alpha%20-%20ESP32%20and%20HC32F460/README.md) | C-00072-X-X-15 ESP32 display and HC32F460 motion controller. | Single unit of unresolved generation. See the [cancellation incident](../../Alpha%20Link/incident.md). |

[Board database](boards.csv) · [Architecture and host protocol](architecture.md) · [Git branches and tags](branches.csv) · [File provenance](provenance.csv) · [Build records](builds.json) · [Release checksums](SHA256SUMS.txt)

## Firmware inventory and rights

The December 2026 survey preserved [15 KX downloads](packages.csv) representing 11 distinct update payloads. See the [package and OEM evidence](evidence.md) for label discrepancies, encrypted contents and the limits of this comparison.

1. **Toybox OEM extracts.** [Three ESP32 applications](../Toybox%20Alpha%20-%20ESP32%20and%20HC32F460/README.md) are 4.0.2, 4.0.5 and 5.1.3b707. Their existing partition record applies to one unit. No new factory restore image was authenticated.
2. **Community captures.** [Baseline hashes](baseline.csv) show two paths for the same 524,288-byte controller dump, SHA-256 starting dad773443956. The ESP12F copy is redacted. Keep the original privacy precautions.
3. **Official source.** ToyboxLabs3d Marlin uses GPLv3 and CuraEngine uses AGPLv3. The latter is a slicer. The ericwong-person Marlin fork is tracked independently. Read file notices and licenses at the recorded revisions.
4. **Related OEM material.** [KX downloads](packages.csv), Makerbase hardware, Createbot drivers, manuals and software stay in the separate local archive. No redistribution permission inferred. FTDI limits its drivers to products based on FTDI parts.
5. **Generic upstream.** Historical AVR and JGAurora bootloaders, K8200 example, slicer HEX files and the Makerbase Robin_mini.bin are comparison material.
6. **Community modifications.** [Alpha Link](../../Alpha%20Link/README.md) remains experimental. Rinkhals has an MIT root license with separate third-party terms. The [KX status page](https://rinkhals-community.github.io/Rinkhals/printers/kobra-x/) listed it as unsupported at collection.
7. **Unverified.** Folder labels, alleged chip variants, unknown OEM lots and filenames without independent evidence stay separate from known images.

## Research priorities

1. **Resolve the unit before assigning a firmware family.** Collect matched enclosure model, PCB front and rear, module, MCU suffix, flash marking and connector photos. Start with Alpha 2 and Comet. Reconcile the 103/303 conflict on earlier units and locate V4.0 hardware.
2. **Resolve the observed V2.3 board.** The [FCC archive](phase2.md) is complete for the six public lists. Compare the Alpha 3 sample with independently dated retail hardware.
3. **Establish recovery evidence.** Seek vendor-published recovery images, bootloader and partition documentation, motion firmware and auxiliary images for each revision. Preserve provenance and remove personal data before any sharing.
4. **Test host behavior offline.** Use recorded, sanitized serial traces for acknowledgments, line wrap, pause, resend and cancel. Require independent heater shutdown evidence before considering live operation.
5. **Compare versions.** Locate official Alpha 4 build 219 if it existed. Numeric tags jump from 218 to 220. Seek signed Toybox release manifests and a supported Luna local interface. No release gap can be inferred solely from missing tags.

[Evidence notes and source limitations](evidence.md) · [Raw pin declarations](pins.csv) · [Reproduction](methods.md)
