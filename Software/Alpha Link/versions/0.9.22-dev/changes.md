# 0.9.22-dev · Source inventory

[Version notes](README.md) · [Earlier version](../0.9.21-p11/README.md) · [Checksums](SHA256SUMS.txt)

Named plates, optional startup restore, upload destinations, persistent totals, pause countdown and inline Live Z.

Compared with 0.9.21-p11, 5 added, 38 changed, 0 removed. The table compares the selected public source and fixtures. Unchanged files carry forward from the preceding snapshot.

| Status | File | Earlier | This snapshot |
|---|---|---|---|
| Changed | `Bridge/Web/commands.js` | [prior](../0.9.21-p11/source/Bridge/Web/commands.js) | [view](source/Bridge/Web/commands.js) |
| Changed | `Bridge/Web/desk.js` | [prior](../0.9.21-p11/source/Bridge/Web/desk.js) | [view](source/Bridge/Web/desk.js) |
| Changed | `Bridge/Web/macros.js` | [prior](../0.9.21-p11/source/Bridge/Web/macros.js) | [view](source/Bridge/Web/macros.js) |
| Added | `Bridge/Web/operations.css` | — | [view](source/Bridge/Web/operations.css) |
| Added | `Bridge/Web/operations.js` | — | [view](source/Bridge/Web/operations.js) |
| Changed | `Bridge/Web/plate.js` | [prior](../0.9.21-p11/source/Bridge/Web/plate.js) | [view](source/Bridge/Web/plate.js) |
| Changed | `Bridge/Web/tune.js` | [prior](../0.9.21-p11/source/Bridge/Web/tune.js) | [view](source/Bridge/Web/tune.js) |
| Changed | `Bridge/bridge.py` | [prior](../0.9.21-p11/source/Bridge/bridge.py) | [view](source/Bridge/bridge.py) |
| Changed | `Bridge/commands.py` | [prior](../0.9.21-p11/source/Bridge/commands.py) | [view](source/Bridge/commands.py) |
| Changed | `Bridge/dashboard.html` | [prior](../0.9.21-p11/source/Bridge/dashboard.html) | [view](source/Bridge/dashboard.html) |
| Changed | `Bridge/macros.py` | [prior](../0.9.21-p11/source/Bridge/macros.py) | [view](source/Bridge/macros.py) |
| Added | `Bridge/operations.py` | — | [view](source/Bridge/operations.py) |
| Changed | `Bridge/plate.py` | [prior](../0.9.21-p11/source/Bridge/plate.py) | [view](source/Bridge/plate.py) |
| Changed | `Bridge/sdweb.py` | [prior](../0.9.21-p11/source/Bridge/sdweb.py) | [view](source/Bridge/sdweb.py) |
| Changed | `Bridge/tune.py` | [prior](../0.9.21-p11/source/Bridge/tune.py) | [view](source/Bridge/tune.py) |
| Changed | `CMakeLists.txt` | [prior](../0.9.21-p11/source/CMakeLists.txt) | [view](source/CMakeLists.txt) |
| Changed | `GeneralPrint/machine.c` | [prior](../0.9.21-p11/source/GeneralPrint/machine.c) | [view](source/GeneralPrint/machine.c) |
| Changed | `api/Cargo.lock` | [prior](../0.9.21-p11/source/api/Cargo.lock) | [view](source/api/Cargo.lock) |
| Changed | `api/Cargo.toml` | [prior](../0.9.21-p11/source/api/Cargo.toml) | [view](source/api/Cargo.toml) |
| Changed | `api/src/commands.rs` | [prior](../0.9.21-p11/source/api/src/commands.rs) | [view](source/api/src/commands.rs) |
| Changed | `api/src/lib.rs` | [prior](../0.9.21-p11/source/api/src/lib.rs) | [view](source/api/src/lib.rs) |
| Changed | `api/src/live.rs` | [prior](../0.9.21-p11/source/api/src/live.rs) | [view](source/api/src/live.rs) |
| Changed | `api/src/tests.rs` | [prior](../0.9.21-p11/source/api/src/tests.rs) | [view](source/api/src/tests.rs) |
| Changed | `src/card.c` | [prior](../0.9.21-p11/source/src/card.c) | [view](source/src/card.c) |
| Changed | `src/card.h` | [prior](../0.9.21-p11/source/src/card.h) | [view](source/src/card.h) |
| Added | `src/continuity.h` | — | [view](source/src/continuity.h) |
| Changed | `src/job.h` | [prior](../0.9.21-p11/source/src/job.h) | [view](source/src/job.h) |
| Changed | `src/jog_job.h` | [prior](../0.9.21-p11/source/src/jog_job.h) | [view](source/src/jog_job.h) |
| Changed | `src/jog_run.h` | [prior](../0.9.21-p11/source/src/jog_run.h) | [view](source/src/jog_run.h) |
| Changed | `src/main.c` | [prior](../0.9.21-p11/source/src/main.c) | [view](source/src/main.c) |
| Changed | `src/moon.c` | [prior](../0.9.21-p11/source/src/moon.c) | [view](source/src/moon.c) |
| Changed | `src/moon.h` | [prior](../0.9.21-p11/source/src/moon.h) | [view](source/src/moon.h) |
| Changed | `src/moon_live.h` | [prior](../0.9.21-p11/source/src/moon_live.h) | [view](source/src/moon_live.h) |
| Changed | `src/plate.h` | [prior](../0.9.21-p11/source/src/plate.h) | [view](source/src/plate.h) |
| Changed | `src/plate_http.h` | [prior](../0.9.21-p11/source/src/plate_http.h) | [view](source/src/plate_http.h) |
| Added | `src/plate_pin.h` | — | [view](source/src/plate_pin.h) |
| Changed | `src/plate_screen.h` | [prior](../0.9.21-p11/source/src/plate_screen.h) | [view](source/src/plate_screen.h) |
| Changed | `src/plate_store.h` | [prior](../0.9.21-p11/source/src/plate_store.h) | [view](source/src/plate_store.h) |
| Changed | `src/print_log.h` | [prior](../0.9.21-p11/source/src/print_log.h) | [view](source/src/print_log.h) |
| Changed | `src/print_screen.h` | [prior](../0.9.21-p11/source/src/print_screen.h) | [view](source/src/print_screen.h) |
| Changed | `src/stream.h` | [prior](../0.9.21-p11/source/src/stream.h) | [view](source/src/stream.h) |
| Changed | `src/ui.c` | [prior](../0.9.21-p11/source/src/ui.c) | [view](source/src/ui.c) |
| Changed | `src/ui.h` | [prior](../0.9.21-p11/source/src/ui.h) | [view](source/src/ui.h) |
