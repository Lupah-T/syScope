#pragma once
#include "sysscope/types.hpp"
#include "sysscope/monitors.hpp"
#include <vector>

namespace sysscope {

class DataAggregator {
public:
    DataAggregator(std::vector<std::string> disk_paths={"/"});
    Snapshot collect();
private:
    CpuMonitor cpu_; MemoryMonitor memory_; ProcessMonitor processes_; DiskMonitor disk_; NetworkMonitor network_; SystemInfoMonitor system_;
    std::vector<std::string> disk_paths_;
};

} // namespace sysscope
