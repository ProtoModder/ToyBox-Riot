# Phase 2 • The Alpha 4 build and the FCC evidence

The [factory source](https://github.com/ToyboxLabs3d/Toybox-Marlin/tree/1fc80f0d4f3da700f465d9dce9e0b27a0f8fca67) and the [Alpha 4 internal photos](https://fccid.io/2BGPC-ALPHA4/Internal-Photos/09-Alpha-4-Internal-Photos-9472777) agree on **ESP32-HC V2.4**. The Alpha 2 and Alpha 3 filings show why product names alone are insufficient for firmware selection.

## What the photographs show

Page numbers refer to the PDF file, including when a report has separately numbered sections. The [exhibit inventory](fcc.csv) contains the full source links, SHA-256 values, sizes and collection dates. Each observation applies to a submitted sample.

| Filing | Internal exhibit | Observations | Test report |
|---|---|---|---|
| Alpha 2 | [7406000](https://fccid.io/2BGPC-ALPHA2/Internal-Photos/Internal-photos-7406000) | pp. 1–2 black ESP32-HC V1.5. Page 3 shows ESP32-D0WD and a Z-marked 25VQ32BSIG memory package. | 7406050 p. 1 names Wuhu R3D Technology. |
| Alpha 3 | [8568507](https://fccid.io/2BGPC-ALPHA3/Internal-Photos/Internal-photos-8568507) | pp. 2 and 4 green ESP32-HC V2.3. Page 3 shows ESP32-D0WD V3, ESP PSRAM64H and an XMC 25UH32-series part. | 8568508 p. 1 names Wuhu R3D Technology. |
| Alpha 4 | [9472777](https://fccid.io/2BGPC-ALPHA4/Internal-Photos/09-Alpha-4-Internal-Photos-9472777) | p. 1 black ESP32-HC V2.4, visible LEVELING, SWD, ESP32 UPDATE, TF, X-MOTOR and Y-MOTOR labels. Page 3 shows ESP32-D0WD V3, ESP PSRAM64H, XMC 25UH32-series and AMS1117-3.3. | 9472807 p. 1 names Jia Xing De Import and Export Co., Ltd. The report field does not identify the board designer. |
| Comet | [7723372](https://fccid.io/2BGPC-COMET/Internal-Photos/Internal-photos-7723372) | p. 2 separate 2.8 TFT SPI 240x320 V1.2. Pages 3–4 show a white TOYBOX Rev 16 board with Left Z, Right Z, E0 and LCD markings, plus a cabled antenna. Page 5 shows ESP32-D0WD V3. | 7723378 p. 1 names Wuhu R3D Technology. No direct tie to Charlie. |
| Kobra X | [8931137](https://fccid.io/2BOQB-KX/Internal-Photos/Internal-Photos-8931137) | p. 4 K4_SENSORLESS_V1_8, 20251022, SiliconGo package marking. Page 5 shows ATBM6162 on the blue radio module. | 8931139 groups Kobra X, X Combo, Kobra 4 and 4 Combo for the declared circuit and RF design. |
| Luna | [2BGPC-LU](https://fccid.io/2BGPC-LU) | No separate internal photos. Toybox’s 9428018 and Anycubic’s 9428020 identify the original KX grant and declare electrical equivalence for certification. | External photo 9428019 is byte-identical to KX 8931133. Actual Luna PCB lot and firmware remain unverified. |

**Compatibility correction.** The Git environment called Alpha3 selects V1.5. The FCC Alpha 3 sample shows V2.3, and the FCC Alpha 2 sample shows V1.5. No V2.3 selector was found in the official mirror’s checked configuration, HC32 pin paths and PlatformIO definitions. No alias between the retail and development names is established. Do not select an Alpha 2 or 3 binary from these names alone.

The Alpha boards in these exhibits place the radio and motion electronics on one PCB. Keep the project’s separately observed C-00072-X-X-15 display unit in its own record. The motion MCU package suffixes are indistinct on the FCC frames. The Alpha 4 pin header names HC32F460KCTA in a comment. Treat that as a source assertion pending a legible component photograph. Similar motion pin names do not resolve probe, storage or bootloader differences.

## Repeatable local build

The tags `A4-factory-release-version` and `214` resolve to `1fc80f0d4f3da700f465d9dce9e0b27a0f8fca67`. Both the source and compiled image report Toybox-marlin build 214, version 1.0.0. Build 221 is a later branch snapshot.

| Check | Result |
|---|---|
| Compile | PlatformIO 6.1.18 · Python 3.11.9 · Windows x64 · Arm GCC 12.3.1 · target Alpha4 |
| Target | HC32F460C_ASD_HC_V2_4 · CS1237 probe · serial port 1 at 250000 baud |
| Application | 103,512 bytes of 237,568 declared application bytes · linked at 0x6000 · 20,056 bytes reported RAM |
| Ordinary builds | Three differing bytes in the M115 time string |
| Fixed timestamp | Two independent checkouts plus a rebuild from the preserved source and dependency kit produced the same BIN |
| BIN SHA-256 | `e1830990f006e68a656290b668aeaab4c44848cb317ca3354f28380994400694` |

Use a clean checkout and a dedicated PlatformIO core directory. The [package record](alpha4-packages.json) pins the dependency archives and distinguishes the DDL archive tag 2.2.3 from the package manifest version 2.2.2. The following PowerShell commands assume the tagged source directory and matching tools. They compile only.

```powershell
$env:SOURCE_DATE_EPOCH = '1782171510'
$env:TZ = 'UTC'
python -m platformio run -e Alpha4
Get-FileHash .pio/build/Alpha4/firmware.bin -Algorithm SHA256
```

The chosen epoch is the commit time. Only the application BIN has demonstrated byte reproducibility. ELF debugging information includes local paths. The build was also regenerated from the ELF with objcopy. The upstream SPI library warns that HC32F460 support was untested. No vendor BIN, recovery image or live unit was used to validate the build.

## Archive coverage and next evidence

The [official FCC search](https://www.fcc.gov/oet/ea/fccid) returned 76 public attachments across six filings. The official lists added Alpha 3 agent letter 8568517 and KX RF exhibit 8931187 to the 74 earlier links. All 493 pages rendered at preview resolution. All five internal-photo hashes matched FCCID.io metadata. Three pairs have matching SHA-256 values, giving 73 unique PDFs. The other pairs are the Alpha 3/4 antenna files 8568514 and 9472808, and KX exposure exhibits 8931143 and 8931187. FCC PDFs and extracted photos remain in local storage. The [research release](https://github.com/ProtoModder/ToyBox-Riot/releases/tag/hc32-research-1) contains locally compiled Marlin applications and build sources. See [all four builds](builds.md).

1. Obtain a dated Alpha 4 V2.4 unit record with a readable MCU, stock build identity and manufacturer-supplied recovery information. A factory-issued hash or binary would allow a separate comparison.
2. Match a physical Alpha 3 V2.3 unit to its stock motion identity. Look for a corresponding source revision or manufacturer statement before attempting any mapping to V1.5.
3. Keep Comet Rev 16 and the Charlie V4.1 source configuration separate. Seek explicit cross-reference evidence. Keep KX software separate from Luna regardless of regulatory equivalence.
