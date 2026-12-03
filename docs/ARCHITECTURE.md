# Architecture

## Data flow

`main` -> `ConfigParser` -> `DataAggregator` -> specialized monitors -> `Snapshot` -> terminal dashboard.

Each monitor has the same responsibility pattern: read a Linux interface, parse changing kernel data safely, convert it to a small C++ data structure, and return `std::optional` or a `ResultError`-style failure when appropriate.

## Modules

- `CpuMonitor`: reads `/proc/stat` twice across time and compares busy versus idle counters.
- `MemoryMonitor`: parses `/proc/meminfo` and distinguishes free memory from available memory.
- `ProcessMonitor`: enumerates numeric `/proc` directories, reads `comm` and `status`, and handles race conditions.
- `DiskMonitor`: uses `statvfs` for mount capacity and availability.
- `NetworkMonitor`: parses `/proc/net/dev` and compares cumulative receive/transmit counters.
- `SystemInfoMonitor`: uses `gethostname`, `uname`, `sysinfo`, and `/proc/loadavg`.
- `DataAggregator`: owns monitor instances and creates a complete snapshot.
- `Dashboard`: owns ncurses rendering and keyboard interaction only; it consumes `Snapshot` values and never recomputes monitor data.

## Terminal UI

The ncurses session initializes terminal modes, color pairs, keyboard handling and window restoration. Views are numbered 1 through 4, with an overview as view zero. Process CPU percentages are sampled from successive process tick counts and wall-clock elapsed time in `ProcessMonitor`; first samples are zero until a baseline exists.

Parsing and calculations are separated from filesystem access where practical, allowing tests to use streams and synthetic counters.
