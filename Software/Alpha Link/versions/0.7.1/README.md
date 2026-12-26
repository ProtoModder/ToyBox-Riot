# Alpha Link 0.7.1 · First-boot Wi-Fi setup

[← 0.7.0](../0.7.0/README.md) · [All versions](../../README.md) · [Research notes](../../architecture.md) · [Publication policy](../../archive.md) · [0.8.0 →](../0.8.0/README.md)

> [!WARNING]
> **Development archive only. Alpha Link is not ready for use.** It was built and compiled with AI assistance. There is no public loader. Do not flash these snapshots or use them to run a printer. The [0.8.2 shutdown warning and later rechecks](../../incident.md#follow-up-tests) do not establish physical heater isolation.

**Browser provisioning · no touch keyboard**

The display could present a short-lived setup network and a setup code. A browser handled network selection and typing, leaving the small LCD to show progress.

| Scope | Record |
|---|---|
| Bench result | Physical recovery, simulated save paths |
| Source provenance | Versioned source checkpoint |
| Private application size | 1,169,472 bytes |
| Public material | [Source snapshot](source/) · [All 25 records](logs/README.md) · [Checksums](SHA256SUMS.txt) |
| Source file history | [Compared with 0.7.0, 6 added, 12 changed and 0 removed](changes.md) |

## Design

### Setup state machine

The station tries its saved configuration first. Without a usable profile, the firmware can start an open temporary access point with a randomized suffix. The display shows an eight-digit setup code and a certificate fingerprint. The HTTP endpoint provides directions. The configuration page uses HTTPS. The ordinary file service stays out of the setup flow.

The setup window is bounded to ten minutes. The code separates validating a submitted profile from persisting the working network. A rejected profile or a canceled attempt must not be treated as a successful replacement. The local setup code has no role in vendor cloud pairing.

## Evidence and limits

The [live radio trial](logs/Wifi/livewifi.txt) covered joining the temporary network, a scan, denial of the wrong code and origin, an unreachable test network, cancellation, and recovery of the existing connection. The tester verified the certificate through USB. Setup credentials, profiles and the device-specific USB utility are absent here.

The [profile harness](logs/Wifi/profiletest.txt) recorded 6,930 packet combinations and display checks across all 49 themes. [Persistence simulations](logs/Wifi/persistence_test.txt) and [browser fixtures](logs/Wifi/webtest.txt) complement the physical trial. A blank first boot, successful permanent network replacement and a full expiry on hardware remain unverified.

## Where to read the code

| Source | What to inspect |
|---|---|
| [src/setup.c](source/src/setup.c) | Radio transitions, certificate generation and persistence |
| [src/provision.h](source/src/provision.h) | Profile packet format and bounds |
| [src/setup.html](source/src/setup.html) | Browser form and SSID rendering |
| [Wifi/profiletest.c](source/Wifi/profiletest.c) | Host-side input and rendering tests |

## Publication recheck

2 isolated Python test suites passed. The Rust recheck passed 8 tests. These checks used the sanitized files and temporary host fixtures. The display was neither flashed nor connected to the test harness.

[rust](logs/Recheck/rust.txt) · [test desk](logs/Recheck/test_desk.txt) · [test store](logs/Recheck/test_store.txt)

[← 0.7.0](../0.7.0/README.md) · [All versions](../../README.md) · [Research notes](../../architecture.md) · [Publication policy](../../archive.md) · [0.8.0 →](../0.8.0/README.md)
