#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace sysscope {

struct CpuCounters {
    std::uint64_t user{0}, nice{0}, system{0}, idle{0}, iowait{0}, irq{0}, softirq{0}, steal{0};
};

struct CpuCoreSample {
    std::string name;
    CpuCounters counters;
};

struct CpuSnapshot {
    CpuCounters total;
    std::vector<CpuCoreSample> cores;
    double total_utilization{0.0};
    std::vector<double> core_utilizations;
};

struct MemorySnapshot {
    std::uint64_t total_kib{0};
    std::uint64_t free_kib{0};
    std::uint64_t available_kib{0};
    std::uint64_t used_kib{0};
};

struct ProcessInfo {
    int pid{0};
    std::string name;
    char state{'?'};
    std::uint64_t rss_kib{0};
    double cpu_percent{0.0};
};

struct DiskSnapshot {
    std::string path;
    std::uint64_t total_bytes{0};
    std::uint64_t used_bytes{0};
    std::uint64_t available_bytes{0};
};

struct NetworkCounters {
    std::uint64_t rx_bytes{0};
    std::uint64_t tx_bytes{0};
};

struct NetworkInterfaceSample {
    std::string name;
    NetworkCounters counters;
    double rx_bytes_per_second{0.0};
    double tx_bytes_per_second{0.0};
};

struct SystemSnapshot {
    std::string hostname;
    std::string kernel;
    double uptime_seconds{0.0};
    double load1{0.0}, load5{0.0}, load15{0.0};
};

struct Snapshot {
    CpuSnapshot cpu;
    MemorySnapshot memory;
    std::vector<ProcessInfo> processes;
    std::vector<DiskSnapshot> disks;
    std::vector<NetworkInterfaceSample> network;
    SystemSnapshot system;
};

struct ResultError {
    std::string message;
};

} // namespace sysscope
