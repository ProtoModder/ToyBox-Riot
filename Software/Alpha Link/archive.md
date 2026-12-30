# Publication and verification

[Archive](README.md) · [Inventory](inventory.json) · [Hardware resources](../OEM%20Hardware%20Resource%20Repos/Toybox%20Alpha%20-%20ESP32%20and%20HC32F460/README.md)

> [!WARNING]
> **Development archive only. Alpha Link is not ready for use.** It was built and compiled with AI assistance. There is no public loader. Do not flash these snapshots or use them to run a printer. The [0.8.2 shutdown warning and later rechecks](incident.md#follow-up-tests) do not establish physical heater isolation.

## Provenance

The first seven snapshots cover 0.1.0 through 0.6.1. They came from the preserved development directories. For 0.1.0 and 0.2.0 the corresponding ZIP supplied the companion bridge. The next five came from the named 0.7.0 through 0.8.2 source checkpoints. The development candidate for 0.8.1 and first-print checkpoint for 0.8.2 did not introduce additional numbered firmware images. The trial evidence is filed with the applicable version.

The eight snapshots from 0.8.3 through 0.9.1 come from version-specific build directories. Each build output matched the corresponding private application image. The 0.9.0 and 0.9.1 snapshots use the companion Bridge and test sources saved for those builds. We carried forward shared font notices, theme artwork, example settings, dependencies and legacy test fixtures from the previous export. Changes compare the files present in these selected sets. These are research snapshots with private build dependencies removed.

For 0.9.2 through 0.9.9, each saved ESP32 image matched its versioned build output and private checksum. Each export uses the matching firmware sources and the companion Bridge saved for that version. Shared test fixtures, artwork and font notices carry forward. The 0.9.7 countdown uses elapsed milliseconds from the first retained observation. The original clock and device identifiers stay private.

Riot first appears in 0.9.8. The [0.9.8 gallery](versions/0.9.8/media/README.md) and [0.9.9 gallery](versions/0.9.9/media/README.md) use independent browser sessions with simulated responses and display frames rendered from each version’s C code. Both select the 50th theme, ID 49. The public 0.9.9 Rust fixture contains a synthetic thumbnail. The original job, derived layer table and device inputs stay private.

For 0.9.10 through 0.9.19, nine saved ESP32 images matched their version-specific build outputs and checksums. [0.9.14](versions/0.9.14/README.md) is a separate package of three unpaired OrcaSlicer templates. The inventory gives that entry a null private build size. The paired laptop’s profiles and package ZIP stay private.

The [0.9.10](versions/0.9.10/media/README.md) and [0.9.19](versions/0.9.19/media/README.md) galleries use their own Bridge code with synthetic responses and ToyBox-Riot selected on both surfaces. We found no matching intermediate Bridge snapshots. Links to a later interface name that version. Panel frames come from each numbered firmware checkpoint. The paired printer and real job data were never used for the screenshots.

Each new source inventory compares firmware with the preceding firmware build, skipping 0.9.14. Bridge changes compare the two nearest available Bridge snapshots. Selected host checks appear separately. The public Rust thumbnail and sample network settings carry forward from 0.9.9.

The four patches from 0.9.19-p1 to 0.9.19-p4 and the 0.9.20 build each have a separate saved image, checksum and source delta. We verified the changed files against their checkpoint manifests, then applied selected changes in order to the preceding sanitized export. The Bridge and panel captures use the matching version on an isolated host with ToyBox-Riot selected. Sample names replace private job names. The [p4 completion record](versions/0.9.19-p4/logs/Trial/completion.json) keeps eight outcome fields from SD history. Printer identity, job name and raw traces are withheld.

The first 42 application descriptors and private SHA-256 sidecars were checked before export. The next twelve builds cover 0.9.21 and p1 through p11. We checked each version against its image and checkpoint manifest and carried forward the unchanged public files. Three checkpoints shared the p6 label. The [p6 entry](versions/0.9.21-p6/README.md) uses the repaired image and its matching Bridge. Staged builds are labeled separately from installations.

For [0.9.22-dev](versions/0.9.22-dev/README.md) we checked the embedded image digest, matched the version and build identifier to the installation record, and verified both saved source archives. The project called this build p12. The later Desktop Live Z 1 change affected only [tune.js](versions/0.9.22-dev/source/Bridge/Web/tune.js). Both changes appear under the same firmware version. The Windows executable, pairing and discovery tools, updater and private installation records stay outside the export.

The inventory gives sizes for 55 ESP32 builds. Public checksums identify **sanitized bytes**. They cannot authenticate an installed application on another printer.

## What changed for publication

| Material | Treatment |
|---|---|
| ESP32 C, host Python, Rust and web assets | Selected from the corresponding version into a clean publication folder. Network examples use documentation addresses and a synthetic adapter identity. The built-in temporary portal address, loopback and protocol constants may remain. |
| Private inputs | No local device-key header, generated job fingerprint table, paired printer preset, user library, job file, Wi-Fi profile, unit calibration, raw card, NVS image or full flash dump |
| Device operations | No public loader, per-device installer, recovery tool, executable, deployable Alpha Link binary or pinned update script |
| Images | Generated theme art, panel renders and reviewed Bridge screenshots with synthetic files, telemetry and documentation addresses. No personal screen or camera captures. Font notices remain with snapshots that include the typeface data. |
| Testing | Relevant harnesses, protocol fixtures, verification logs and failure cases. Device-specific tests may depend on artifacts intentionally withheld. |
| Factory material | Separate [OEM folder](../OEM%20Hardware%20Resource%20Repos/Toybox%20Alpha%20-%20ESP32%20and%20HC32F460/README.md) containing extracted stock application ranges and the HC32 settings record. The stock files are distinct from this project’s code. |

## How to interpret logs

Each record has a treatment label. Ordered samples are relative to the beginning of the respective logger, not the beginning of the print. Some JSON fields were removed and development filenames were normalized. Original absolute host times, paths, credentials, file handles, personal identifiers and private digests are omitted or replaced where applicable. Values like `[digest]` are masks. Equality flags describe comparisons performed privately. Repeated names such as `sample.gcode` do not imply equal contents.

One early bridge log spans the first two versions. Another spans 0.7.0 through 0.8.2. Their partitions use approximate installation boundaries. The early SD and UART bench sessions are included with the engineering milestone they informed. A record can predate the firmware carrying it. An empty record means the original retained no bytes. A privacy summary identifies a record whose original contents cannot be published. Raw captures, operating system inventories, arbitrary command history, package caches and machine-specific provisioning data do not belong here.

## Host-only checks

The first twelve versions account for 21 Python suite runs and 91 Rust tests. Versions 0.8.3–0.9.1 added 20 Python suite runs and 196 Rust tests. Versions 0.9.2–0.9.9 added 33 Python suite runs and 217 Rust tests. Versions 0.9.8 and 0.9.9 also passed nine touchscreen harness runs in total.

For 0.9.10–0.9.19 we reran 355 Rust tests across nine firmware exports, six Bridge suites on each of two snapshots and offline panel renders on all nine. Generic templates matched the saved package. The [0.9.19 record](versions/0.9.19/logs/README.md) distinguishes the installed check from simulated storage, motion and rollback tests. Repeated cases across versions count separately. Your local toolchain may differ. These examples operate on files on a development computer. They do not install firmware.

The five builds from 0.9.19-p1 through 0.9.20 passed 223 Rust tests and 31 Python Bridge suite runs in total, including the new plate adapter suite. The touchscreen harness passed on all five builds. Offline browser checks selected the 50th theme on each Bridge. The [0.9.20 gallery](versions/0.9.20/media/README.md) shows simulated motion and profiles. The earlier [p4 result](versions/0.9.19-p4/README.md) covers a physical print without mesh compensation.

Across 0.9.21 through 0.9.22-dev, 711 Rust tests and 91 Bridge suite runs passed. The latter count includes seven suites on each of 13 snapshots. Repeated cases count separately. Some parser tests used local slicer inputs withheld from publication. Each display harness rendered the printer UI and each isolated browser used simulated responses. [The latest gallery](versions/0.9.22-dev/media/README.md) shows the same sample job in ToyBox-Riot on both screens. No live printer received the simulated requests.

From the Alpha Link directory, verify the exported files with Python 3.

```sh
python verify.py
```

With a Rust host toolchain installed, the following command exercises the most recent standalone parser and API tests.

```sh
cargo test --locked --offline --manifest-path versions/0.9.22-dev/source/api/Cargo.toml
```

The default run skips `pla::tests::orca_files`. The publication check included it using local CLI slices. Those files are withheld. Offline mode also requires any toolchain dependencies to be available locally.

The `Recheck` folders hold the publication-time results. Older build logs describe private builds. Reading those logs as a current installation recipe would omit private dependencies and recovery safeguards.

## Reporting an issue

Include the numbered version, board revision, whether the observation came from hardware or simulation, the relevant sample range, and the first and final fault codes. Omit account information, Wi-Fi data, screen codes, raw dumps and personal paths. Follow [the project contribution guide](../../CONTRIBUTING.md).
