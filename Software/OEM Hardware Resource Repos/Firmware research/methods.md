# Reproducing the research

Snapshot on 2026-12-25 UTC against [ToyBox-Riot 4fc37836](https://github.com/ProtoModder/ToyBox-Riot/tree/4fc37836cfc536ef0345fd2ed48990fe0c9dce7f). The [build record](builds.md) covers the subsequent compilation work. The [release](https://github.com/ProtoModder/ToyBox-Riot/releases/tag/hc32-research-1) contains the newly compiled applications and corresponding build sources. Raw FCC files, bare mirrors, third-party firmware downloads and local indexes remain in separate storage.

| Mirror | Branches | Tags | Reachable commits | Unique selected blobs screened | Marker hits |
|---|---:|---:|---:|---:|---:|
| [ToyboxLabs3d Marlin](https://github.com/ToyboxLabs3d/Toybox-Marlin) | 18 | 28 | 21,401 | 61,788 | 399 |
| [ericwong-person Marlin](https://github.com/ericwong-person/Toybox-Marlin) | 17 | 7 | 21,259 | 61,585 | 205 |
| [CuraEngine](https://github.com/ToyboxLabs3d/CuraEngine) | 104 | 175 | 15,496 | 36 | 0 |
| [Rinkhals](https://github.com/rinkhals-community/Rinkhals) | 46 | 143 | 1,168 | 385 | 74 |

Counts overlap between repositories. All mirrors passed git fsck --full --no-dangling. The log scan included all reachable commits, root diffs and individual merge parents, checked against git rev-list --all --count. It indexed commit subjects and selected changed paths, including build/configuration, board, serial, G-code, storage and firmware extensions. Unique selected blobs were scanned for vendor, MCU, product and protocol strings. The changes table retains aliases. The marker index records one traversal example per blob. Diff rows may repeat across merge parents.

This automated survey can miss unmarked code, renamed files, embedded data or external build products. Manual review concentrated on the named Marlin environments, hardware headers, protocol and package metadata. No full semantic audit of every change was performed. The 27 candidate blobs in each Marlin mirror include upstream bootloaders and example material. No Toybox recovery build was established. GitHub release lists for both Marlin repositories and CuraEngine were empty at collection.

## Reading the tables

- [boards.csv](boards.csv) separates FCC samples, source configurations, observed machines and replacement boards. The manufacturer column describes the role specified in the adjacent evidence field. An empty entry means the survey could not assign a manufacturer for that record.
- [builds.json](builds.json) and [the release checksums](SHA256SUMS.txt) cover the published HC32 applications. [fcc.csv](fcc.csv) covers the valid FCC attachments separately from the initial package research.

- branches.csv distinguishes ref object IDs from peeled commits. The board column includes alternatives inside preprocessor guards. pins.csv uses source line numbers from 4fd4fb4910. Conditional definitions must be read in context.
- baseline.csv locates selected existing file types relative to project root. packages.csv uses the original outer hash and a separate SWU hash. Join its source column to provenance.csv for UTC, request URL and file identity. Source keys are the first 16 hex digits of SHA-256 of the requested URL.
- The local archive retains one directory per URL. record.json identifies the underlying response, including failed downloads. Original filename aliases are hard links where a service returned a generic endpoint name. Never trust an extension or HTTP status alone. HTML error pages can end in .pdf.
- Local index/sources.csv includes redirects, transport failures and rejected objects. unique-downloads.csv and unique-swu.csv group by content digest, retaining all origins and original wrappers. members.csv distinguishes encrypted names from CRC-checked data. MSI tables and APK paths are separate metadata inventories.
- A SHA-256 match establishes byte identity. It cannot attest to vendor origin, authenticity, hardware fit or a safe recovery path. The package inventory records third-party files as evidence. Their presence in a local collection does not confer permission to redistribute them.
