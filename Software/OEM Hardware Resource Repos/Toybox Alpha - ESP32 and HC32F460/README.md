# Toybox Alpha · ESP32 touchscreen and HC32F460 motion controller

[Project home](../../../README.md) · [Software](../../readme.md) · [Alpha Link research](../../Alpha%20Link/README.md)

> [!WARNING]
> **Hardware research only.** No public loader is available. These are extracted OEM application images, not complete restore packages. Do not flash them as full-device backups. The separate Alpha Link project was built and compiled with AI assistance and is not ready for use.

The [Alpha Link test unit](https://github.com/ProtoModder/ToyBox-Riot/wiki/firmware%E2%80%90guides#alpha-link) had an ESP32-WROOM-32-series module on touchscreen PCB `C-00072-X-X-15` and a separate HC32F460 motion controller. The ESP32 reported revision 1 and 4 MiB external flash. The CH340 serial connection reached the display. The motion controller was reached through a second UART.

## Stock ESP32 application images

| Observed version | Source slot | Extracted bytes | Segments | SDK descriptor |
|---|---|---:|---:|---|
| [4.0.2](ESP32/Toybox-Alpha-4.0.2-app.bin) | app0 | 1,579,872 | 5 | v3.3.5 |
| [4.0.5](ESP32/Toybox-Alpha-4.0.5-app.bin) | app1 | 1,582,240 | 5 | v3.3.5 |
| [5.1.3b707](ESP32/Toybox-Alpha-5.1.3b707-app.bin) | app0 | 1,310,928 | 6 | 5.4.1 |

[Machine-readable descriptors](ESP32/manifest.json) · [SHA-256 checksums](ESP32/SHA256SUMS.txt) · [Observed partition map](logs/Discovery/layout.txt)

### Which backup contained which application?

| Capture | First application slot | Second application slot |
|---|---|---|
| Before the stock Wi-Fi update | 4.0.2 | 4.0.5, selected |
| Following the stock update | 5.1.3b707, selected | 4.0.5, unchanged |
| Before replacement software | 5.1.3b707 | 4.0.5 |

Both early descriptors contain the same framework build string. The UI version literals distinguish 4.0.2 from 4.0.5. The 5.x descriptor includes a longer build suffix, preserved in the manifest. The [update verification](logs/PostUpdate/verification.txt) and [pre-change record](logs/PreChange/verification.txt) describe the captures.

Each file starts at its application header and ends after the appended image digest. The export checked the segment boundaries, ESP checksum and embedded SHA-256 digest. It compared the repeated application ranges across the captures. The same application appears once in the archive. Source offsets in the manifest describe where it was observed on the sampled device.

**Omitted by construction** are bootloader, flash partition table, boot-selection sectors, nonvolatile settings, device calibration, unused slot tails, filesystem, SD card and full-chip images. No stock application bytes were patched. The stock applications can contain manufacturer hostnames, certificate material and network defaults. The absence of personalized settings does not make these safe to execute.

### Verify a download without a device

From the ESP32 directory, use a local checksum tool such as `sha256sum -c SHA256SUMS.txt`. On Windows, `Get-FileHash -Algorithm SHA256 -LiteralPath .\Toybox-Alpha-4.0.5-app.bin` computes the corresponding value for comparison. These checks establish file identity relative to this archive. They cannot establish compatibility with another printer.

## Controller and logs

[HC32F460 settings and limitations](HC32F460/README.md) · [Index of 56 evidence records](logs/README.md)

The only controller backup available is a runtime settings report. No HC32 executable, bootloader or complete EEPROM image was obtained. Additional UART traces are filed with the [Alpha Link monitor study](../../Alpha%20Link/versions/0.8.0/README.md).

The logs include filtered fields and privacy summaries. Host inventories, raw eFuse values, account or network details, and sensitive literal tables are excluded. The application binaries are third-party OEM materials supplied for redistribution with the contributor’s permission. Original rights remain with their respective holders. This repository makes no claim that the project’s license relicenses those binaries.
