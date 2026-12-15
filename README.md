# monitor_in_c

A lightweight Linux system monitor for the terminal, written in pure C with
no external dependencies. It renders a retro "OUTPOST CONTROL STATION" panel
using raw ANSI escape sequences and reads live system statistics directly from
the `/proc` filesystem.

```
┌──────────────────────────────────────────────┐
│          OUTPOST CONTROL STATION             │
└──────────────────────────────────────────────┘
HOST       : outpost
UPTIME     : 03:24:11
CLOCK      : 2026-12-15 21:04:55
LOAD       : 0.14 0.22 0.19
PROCS      : 2 running / 312 total
TCP        : 7 listening / 3 established
CPU   [██████░░░░░░░░░░░░░░]  28.4%  user 21.0% / sys 7.4%
MEM   [████░░░░░░░░░░░░░░░░]  19.8%  3.2 GiB / 16.0 GiB
refresh: 1s | ctrl-c to exit
```

## Requirements

- Linux with `/proc` mounted
- A C11-capable compiler (gcc or clang)
- GNU make

## Build

```sh
make              # optimized build -> build/outpost
make debug        # -O0 -g3 build
make release      # -O3 -DNDEBUG build
make test         # build and run the unit tests
```

Override the compiler or install location as needed:

```sh
make CC=clang PREFIX=$HOME/.local
make install      # installs to $(PREFIX)/bin/outpost
```

## Usage

```sh
./build/outpost                # refresh every second
./build/outpost -i 5           # refresh every 5 seconds
./build/outpost --help
./build/outpost --version
```

Press `Ctrl-C` to exit; the cursor and screen state are restored cleanly
(`SIGTERM` is handled the same way).

## Project layout

```
monitor_in_c/
├── Makefile
├── include/
│   ├── ansi.h        terminal escape-code wrappers
│   ├── monitor.h     /proc parsers (FILE*-based, unit-testable)
│   ├── station.h     high-level snapshot collection
│   └── ui.h          rendering layer
├── src/
│   ├── ansi.c
│   ├── monitor.c     CPU / memory / loadavg / uptime / TCP parsers
│   ├── station.c     assembles a full system snapshot
│   ├── ui.c          boxes, meters, colors
│   └── main.c        option parsing, signals, main loop
└── tests/
    └── test_monitor.c   hermetic unit tests (fmemopen fixtures)
```

### Design notes

- **Layering:** `monitor` only parses text streams, `station` owns the
  collection context (previous CPU sample for rate computation), `ui` only
  renders. Parsers take a `FILE*` so tests feed them fixture data through
  `fmemopen()` without touching the real `/proc`.
- **No dependencies:** no ncurses — the UI is plain ANSI/VT100 escape codes,
  which keeps the binary small and works over SSH.
- **CPU usage** is computed as the delta between two `/proc/stat` samples,
  so it reads 0% on the very first frame until the baseline is established.
- **Clean exit:** `SIGINT`/`SIGTERM` set a flag; the main loop unwinds and
  restores the cursor via `atexit`-registered cleanup.

## License

MIT — see [LICENSE](LICENSE).