# SysScope — UNCL3_N3RD

SysScope is a lightweight, root-free Linux system monitoring dashboard implemented in C++20. It reads native Linux interfaces and reports CPU, memory, processes, disk, network and system information.

## Build

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=RelWithDebInfo
cmake --build build -j
ctest --test-dir build --output-on-failure
```

## Run

```bash
./build/sysscope --snapshot
./build/sysscope --interval 1000
./build/sysscope --snapshot --processes 30 --sort pid --disk /home
./build/sysscope --help
```

Press Ctrl+C to stop live mode.

## Key concepts

- **CPU counters** are monotonically changing kernel time counters. Utilization is derived from their delta; it is not an instantaneous percentage stored by the kernel.
- **MemAvailable** is a practical estimate of memory usable without triggering swapping. **MemFree** is just memory currently unused and is not necessarily the best usage indicator.
- **Network counters** are cumulative bytes. Throughput is calculated by dividing counter differences by elapsed time.
- Process RSS is read from `/proc/<pid>/status`; disappearing processes are skipped without aborting collection.

See `docs/ARCHITECTURE.md` and `docs/LIMITATIONS.md`.

## Dependencies

Ubuntu 24.04:

```bash
sudo apt install libncurses-dev pkg-config cmake g++
```

## Controls

- `q` or `Esc`: quit
- `1`–`4`: CPU, memory, processes, disk/network views
- `0`: overview
- Arrow keys: move through process rows
- `m`, `c`, `p`: sort processes by memory, CPU, or PID
- `r` or `F5`: refresh
- `?` or `h`: help

CPU process percentages use successive `/proc/<pid>/stat` user+system tick samples. The first sample establishes a baseline.
