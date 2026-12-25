Toybox Alpha | Display board SD backup
[time]
Image         Toybox-Alpha-SD-private.img
Bytes         125,829,120 (120 MiB)
Geometry      245,760 sectors of 512 bytes, LBA 0 through 245,759 inclusive
Card          SD memory, product field SS04G, MID 0x03, OID 0x5344
Interface     ESP32 SDMMC slot 1, 1-bit, 20 MHz via CH340 USB serial
SHA-256       [digest]
Keep this backup private. It may include data from old print jobs.
The ZIP and the image on the laptop are two copies on the same physical disk.
What is preserved
The IMG contains the whole addressable card, including sector zero, raw job data,
padding and blank sectors. Runs of identical FF or 00 bytes were sent as fill
records only after the reader examined the whole block. Every reconstructed block
was checked against the SHA-256 digest calculated on the ESP32. No sectors were
skipped. This image covers the SD card only. It excludes the ESP32's internal flash
and the motion controller.
Verification
Two physical reads. The first went forward and the second read the same data in
reverse block order. For each 64 KiB block, all 16 groups of eight sectors were
read again in reverse group order and placed at the original offsets. The ESP32
calculated a fresh SHA-256 digest. All 1,920 second-read digests matched the first
read and the saved image. The image also matches the partition geometry, padding,
six end-marker positions and trailing fill from the earlier survey.
The initial USB pattern test stopped before any data was saved. After adjustment
two 64 KiB test patterns passed before the copy. Data-block retries = 1.
See blocks.csv for the block comparisons and capture.log for acquisition details.
The RAM reader issued no card write or erase commands. The display rebooted into
Alpha Link 0.5.0 and reconnected in review mode. Motion and printing stayed off.
Handling
Treat this as a whole-device raw image. The old partition entry is misleading
because the normal FAT32 boot area contains printer data. Decline any requests
to initialize, repair or format the image or the original card. No restore was
attempted. Preserve the original card and use a separate card for future testing.
To check an extracted copy in PowerShell from the folder containing the image
    Get-FileHash -Algorithm SHA256 -LiteralPath '.\Toybox-Alpha-SD-private.img'
The result must equal the SHA-256 above, ignoring letter case.
