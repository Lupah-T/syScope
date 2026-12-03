# Known limitations and roadmap

## Limitations

- The first CPU and network sample establishes a baseline and reports no rate until the next sample.
- Process RSS and state are available only while a process remains readable.
- Network parsing supports Linux `/proc/net/dev`; interface order and names vary by kernel/configuration.
- Disk monitoring defaults to `/` and accepts one explicit custom path.
- Terminal rendering is intentionally simple and does not use a terminal UI library.
- Counter resets are handled conservatively rather than predicted as exact rollover events.

## Roadmap

- Unit tests for all `/proc` parsers using fixtures.
- Mount discovery with `/proc/self/mounts`.
- JSON snapshot output for scripting.
- `/sys/class/block` I/O and temperature support.
- Config file support and configurable column layout.
- IPC/threading if collection latency grows on systems with many processes.
