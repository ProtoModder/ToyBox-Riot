# Alpha Link 0.5.0 · Cyberpunk collection and card discovery

[← 0.4.0](../0.4.0/README.md) · [All versions](../../README.md) · [Research notes](../../architecture.md) · [Publication policy](../../archive.md) · [0.6.0 →](../0.6.0/README.md)

> [!WARNING]
> **Development archive only. Alpha Link is not ready for use.** It was built and compiled with AI assistance. There is no public loader. Do not flash these snapshots or use them to run a printer. The [0.8.2 shutdown warning and later rechecks](../../incident.md#follow-up-tests) do not establish physical heater isolation.

**49 appearances · SD investigation**

Twenty-four more themes extended the original catalog to 49 appearances. During the same development period, the SD slot on the ESP32 display board changed the storage plan for the project.

| Scope | Record |
|---|---|
| Bench result | Physical assignment and separate SD capture |
| Source provenance | Historical release directory |
| Private application size | 988,192 bytes |
| Public material | [Source snapshot](source/) · [All 37 records](logs/README.md) · [Checksums](SHA256SUMS.txt) |
| Source file history | [Compared with 0.4.0, 50 added, 9 changed and 0 removed](changes.md) |

[Alpha Moon · ESP32 memory budget and the Rust design decision](../../moonraker.md)

## Design

### Preserve existing assignments

The additional designs used IDs 25 through 48. Existing preferences retained their meaning, including Classic at zero. Each design paired a dashboard treatment with compact panel graphics. The [device assignment test](logs/Installation/device-themes.txt) exercised both destinations and restoration of the original preferences. The [graphics run](logs/Installation/graphics.txt) recorded 49 distinct panel renders and 490 simulated taps. The [contrast record](logs/Installation/contrast.txt) gives the scope of the palette check.

### What the card contained

Separate RAM diagnostics found 245,760 addressable 512-byte sectors on the display side. That is 120 MiB. The observed data resembled a raw print cache. The card was not ready to act as a normal file store. A complete private image was captured before later storage development.

## Evidence and limits

The [backup verification](logs/SD-Backup/verification.json) records 1,920 blocks of 65,536 bytes. A second physical read traversed the blocks in reverse order. The [public comparison](logs/SD-Backup/blocks.csv) retains the sector ranges and equality results while omitting content fingerprints. The raw cache, old jobs and recovery image stay private.

These captures document separate diagnostics. Version 0.5.0 still depended on laptop storage, and it did not format the card. Native storage first appeared in 0.7.0.

## Where to read the code

| Source | What to inspect |
|---|---|
| [Bridge/Art/](source/Bridge/Art/) | Generated theme backgrounds and motifs |
| [src/cyber.h](source/src/cyber.h) | Additional LCD artwork |
| [src/sprites.h](source/src/sprites.h) | Compact display assets |
| [Bridge/theme.js](source/Bridge/theme.js) | Selection logic shared with the earlier catalog |

## Publication recheck

1 isolated Python test suite passed. These checks used the sanitized files and temporary host fixtures. The display was neither flashed nor connected to the test harness.

[test desk](logs/Recheck/test_desk.txt)

[← 0.4.0](../0.4.0/README.md) · [All versions](../../README.md) · [Research notes](../../architecture.md) · [Publication policy](../../archive.md) · [0.6.0 →](../0.6.0/README.md)
