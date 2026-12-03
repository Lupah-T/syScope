#pragma once
#include <chrono>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>
#include "sysscope/types.hpp"

namespace sysscope {

class CpuMonitor {
public:
    std::optional<CpuSnapshot> sample(const std::string& proc_stat="/proc/stat");
private:
    CpuCounters previous_total_{};
    std::unordered_map<std::string,CpuCounters> previous_cores_;
    bool initialized_=false;
};

class MemoryMonitor {
public:
    static std::optional<MemorySnapshot> parse(std::istream& input);
    std::optional<MemorySnapshot> sample(const std::string& path="/proc/meminfo");
};

class ProcessMonitor {
public:
    enum class SortBy {Memory, Pid, Cpu};
    std::optional<std::vector<ProcessInfo>> sample(SortBy sort=SortBy::Memory,
                                                   std::size_t limit=20,
                                                   const std::string& proc="/proc");
    static std::optional<ProcessInfo> parse_stat_and_status(int pid, std::istream& stat,
                                                             std::istream& status,
                                                             std::istream& comm);
private:
    std::unordered_map<int,std::uint64_t> previous_ticks_{};
    std::chrono::steady_clock::time_point previous_time_{};
};

class DiskMonitor {
public:
    std::vector<DiskSnapshot> sample(const std::vector<std::string>& paths);
};

class NetworkMonitor {
public:
    std::optional<std::vector<NetworkInterfaceSample>> sample(const std::string& path="/proc/net/dev");
    static bool parse(std::istream& input, std::vector<NetworkInterfaceSample>& out);
private:
    std::unordered_map<std::string,NetworkCounters> previous_{};
};

class SystemInfoMonitor {
public:
    std::optional<SystemSnapshot> sample();
};

} // namespace sysscope
