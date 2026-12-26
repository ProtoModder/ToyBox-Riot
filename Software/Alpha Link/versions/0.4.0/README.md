# Alpha Link 0.4.0 · Independent themes

[← 0.3.0](../0.3.0/README.md) · [All versions](../../README.md) · [Research notes](../../architecture.md) · [Publication policy](../../archive.md) · [0.5.0 →](../0.5.0/README.md)

> [!WARNING]
> **Development archive only. Alpha Link is not ready for use.** It was built and compiled with AI assistance. There is no public loader. Do not flash these snapshots or use them to run a printer. The [0.8.2 shutdown warning and later rechecks](../../incident.md#follow-up-tests) do not establish physical heater isolation.

**25 appearances · review only**

The theme studio added 24 choices alongside Classic. A laptop and its paired panel could share a palette or keep different appearances.

| Scope | Record |
|---|---|
| Bench result | Physical theme assignment |
| Source provenance | Historical release directory |
| Private application size | 768,800 bytes |
| Public material | [Source snapshot](source/) · [All 19 records](logs/README.md) · [Checksums](SHA256SUMS.txt) |
| Source file history | [Compared with 0.3.0, 56 added, 6 changed and 0 removed](changes.md) |

## Design

### How a choice reached the panel

Each theme had a numeric identity. The browser could preview an assignment, store a preference for either endpoint or set both together. The service exposed the requested panel choice, and the display returned the applied identifier on a later check-in. That round trip matters because a successful browser save cannot prove the panel redrew.

The browser used CSS and preview artwork while the ESP32 used compact palette data and display primitives. The two renderers shared identifiers. Geometry and touch targets remained independent of the selected colors. Favorites lived in the browser, separate from the assigned appearance.

## Evidence and limits

| Test | Recorded result |
|---|---|
| [Palette check](logs/Installation/contrast.txt) | 25 palettes, minimum reported contrast of 5.26 on the tested base and tile pairs after RGB565 conversion |
| [Renderer exercise](logs/Installation/graphics.txt) | 25 distinct renders and 250 simulated taps, including rejection of an invalid ID |
| [Live assignments](logs/Installation/device-themes.txt) | The panel acknowledged shared, panel-only, dashboard-only and reset assignments |

The contrast measurement covers the sampled combinations. It cannot establish visibility in every lighting condition. The theme state did not expand the file receiver’s permissions.

## Where to read the code

| Source | What to inspect |
|---|---|
| [Bridge/themes.json](source/Bridge/themes.json) | Palette catalog for the browser |
| [Bridge/theme.js](source/Bridge/theme.js) | Preview and independent assignments |
| [src/skins.h](source/src/skins.h) | Embedded theme data |
| [src/ui.c](source/src/ui.c) | LCD rendering and interaction |

## Publication recheck

1 isolated Python test suite passed. These checks used the sanitized files and temporary host fixtures. The display was neither flashed nor connected to the test harness.

[test desk](logs/Recheck/test_desk.txt)

[← 0.3.0](../0.3.0/README.md) · [All versions](../../README.md) · [Research notes](../../architecture.md) · [Publication policy](../../archive.md) · [0.5.0 →](../0.5.0/README.md)
