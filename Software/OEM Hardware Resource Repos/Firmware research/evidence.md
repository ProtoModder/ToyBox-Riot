# Evidence and unresolved claims

[Matrix](README.md) · [Download records](provenance.csv) · [Firmware inventory](packages.csv)

## Kobra X and retail Luna

The [Luna motherboard article](https://maketoys.zendesk.com/hc/en-us/articles/51297443368084-System-driver-motherboard-installation-tutorial) identifies the following service connections. The numbers are from the service diagram and are not electrical pin numbers.

| 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 |
|---|---|---|---|---|---|---|---|---|
| Accelerometer | Bed temperature | Y motor | Wi-Fi antenna | Touchscreen | Tag reader | Bed control | Power | Ground |

The other labeled connections are CAM, Printhead, X-axis and Z-axis. No MCU or flash marking follows from this list. Copies of all three Toybox articles were recovered through Zendesk's public article API after direct HTML requests failed.

[The mirror](https://rinkhals.firmwareforge.org/) had three KX versions. Each SWU matched the nested update.swu from [Raccoon Engineering](https://www.raccoonengineering.com/kobra-x-firmware/) at the same version, using full SHA-256. The nine ZIPs passed outer CRC inspection. All SWUs had readable ZIP directories and encrypted file entries. We did not authenticate, decrypt or test the inner payloads.

| Evidence | Result |
|---|---|
| 1.1.5.7, 1.1.5.9, 1.2.0.4, 1.2.0.6 | Three files apiece, including setup.tar.gz and setup.sig. No component version inferred. |
| 1.2.1.1 | Directory lists MCU 1.3.3, motor 1.6.01 and nozzle 1.2.9. |
| 2.0.1.9 | Additional [Drive folder](https://drive.google.com/drive/folders/1wsh-Rmm3iHwJkNqUxN0YT1EdSBre688t). MCU 1.3.5, motor 1.6.03 and nozzle 1.2.9 by name. |
| 2.0.2.1, 2.0.2.2, 2.0.2.8, 2.0.3.0 | See per-file component strings in packages.csv. The later packages expose NAND and eMMC OTA tar names. A directory listing does not identify which storage is installed. |
| [Drive collection](https://drive.google.com/drive/folders/1RhOhEmEnSxnshcnQUwMOMGBashxQByF9) | Also lists 1.1.5.7, 1.2.0.6, V2.0.2.2, 2.0.2.8, 2.0.3.0, cover CAD files and an upgrade guide. The pause download equals 2.0.2.1. The camera file has a distinct digest and an unknown build. Folder names do not prove behavior. |

## Createbot and Makerbase

- The [archived Chinese listing](https://web.archive.org/web/20260420120208/https://www.china3dprinter.cn/download/rjxz_1.html) dates 创立德super mini驱动文件 to 2017-03-20. The [archived file](https://web.archive.org/web/20200124090630id_/http://china3dprinter.cn/hander/download.ashx?url=/UploadFiles/201703/45489048.zip) is 875,617 bytes. SHA-256 is c5805bf757b133766d0e8d48a46ffdd0416b4beb7283157434937117ea32483c.
- All 23 files passed ZIP CRC. FTDI CDM 2.06.00 includes i386 and amd64 drivers, DLLs, libraries, header, catalogues, INF files and release documentation. The bus INF dates the driver to 2009-10-22 and includes VID 0403 with PIDs 6001, 6010 and 6011. No printer image, updater or model-specific settings appeared.
- The Chinese manual 17550096.pdf, PDF page 8, shows CH341SER.INF and USB-SERIAL CH340. The [English Super Mini manual](https://www.createbot.net/handler/download.ashx?url=/UploadFiles/202109/22446587.pdf) describes USB printing. These are software clues. The generic Chinese adjustment guide 18678947.pdf, page 2, shows JP14, END, 5V, GND and driver heatsinks. Its exact machine is uncertain.
- [Createbot software](https://www.createbot.net/download/3.html) includes 56822728.zip and 20718209.rar. Each MSI File table lists 17 Ultimaker HEX files and one Witbox HEX file, plus FTDI and CH341 material. The Wi-Fi RAR 93811461 contains APP.apk. These were inspected as data. A separate 2020 catalogue capture was truncated and rejected.
- The Chinese archive names Zhejiang Createbot and gives Ningbo and Wuhu addresses. The [Wuhu profile](https://www.3dzyk.cn/space-uid-95622.html) names 芜湖市爱三迪电子科技有限公司. Similar addresses and branding do not prove legal identity with Ningbo Createbot Technology or a common controller across production runs.
- [Makerbase Robin Mini V2.0_004](https://github.com/makerbase-mks/MKS-Robin-mini/tree/38016acffc282493a66f469bb76a2237f62ef95b/hardware) has a BOM listing STM32F103VET6, W25Q64BVSSI and CH340G. The schematic, both PCB sides, dimensions, pin header and example firmware are preserved separately. This reference does not settle the conflicting STM32F103VET6, GD32F103VET6 and F303 reports for Toybox.

## FCC coverage

All 76 public exhibits from the six official listings were recovered. The [exhibit index](fcc.csv) gives a URL, retrieval date, byte count and SHA-256 for each file. See [photograph and report findings](phase2.md) for page numbers. The initial mirror search listed 74 items and returned no usable PDFs. For example, the mirror returned an 8,810-byte HTTP 403 page for 9472778. The index records the valid copy from the FCC.

| Filing | Internal photo exhibit | Official attachments |
|---|---|---:|
| [Alpha 2](https://fccid.io/2BGPC-ALPHA2) | 7406000 | 12 |
| [Comet](https://fccid.io/2BGPC-COMET) | 7723372 | 12 |
| [Alpha 3](https://fccid.io/2BGPC-ALPHA3) | 8568507 | 13 |
| [Anycubic KX](https://fccid.io/2BOQB-KX) | 8931137 | 15 |
| [Luna](https://fccid.io/2BGPC-LU) | Change of ID, refer to KX | 9 |
| [Alpha 4](https://fccid.io/2BGPC-ALPHA4) | 9472777 | 15 |

## Other searches

Chinese and Gitee searches used 创立德, 爱三迪, 主板, 固件下载, 刷机 and 固件备份. Russian, German, Japanese, Korean and Polish searches surfaced the existing community baseline, unrelated CreatBot products and regional manuals. The Korean KX manual was archived. No independent Toybox flash dump was verified in these results. The older rinkhals.thedju.net endpoint failed locally.
