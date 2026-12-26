# Alpha Link 0.8.7 · Touchscreen filament tools and color correction

[← 0.8.6](../0.8.6/README.md) · [All versions](../../README.md#version-archive) · [How it works](../../architecture.md) · [Publication policy](../../archive.md)

> [!WARNING]
> **Research archive only.** AI-assisted development build. No public loader. Do not flash these files or use them to operate a printer. [Shutdown evidence and limits](../../incident.md).

**Timed filament session completed**

The panel added local **Motors off** and **Load / Unload** controls. The color-order change restored the expected orange accent on the test display. The comparison below shows the effect of exchanging the red and blue channels.

![Foundry idle screen with orange and blue accents](media/foundry.png)

The [first filament session](logs/Trial/session.jsonl) reached the 200 °C target and ended automatically. The [drive readings](logs/Trial/shutdown.csv) were 87 at 57 ms and zero at 268 and 428 ms after acknowledgment. Fourteen of 66 running readings fell below the movement threshold. The log cannot establish individual taps, filament travel or physical motor release.

## Snapshot

| Scope | Record |
|---|---|
| Private build | `0.8.7-tools` · 1,245,488 bytes · image withheld |
| Source | [Firmware](source/src/) · [Bridge UI](source/Bridge/) · [Rust API](source/api/) |
| Comparison with 0.8.6 | [10 added, 16 changed, 1 removed](changes.md) |
| Verification | [7 records](logs/README.md) · [Public checksums](SHA256SUMS.txt) |

This export omits private inputs and deployment tools. The public checksums cover the sanitized files.
