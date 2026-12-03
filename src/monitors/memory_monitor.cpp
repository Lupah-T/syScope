#include "sysscope/monitors.hpp"
#include "sysscope/calculations.hpp"
#include <fstream>
#include <sstream>

namespace sysscope {

std::optional<MemorySnapshot> MemoryMonitor::parse(std::istream& input) {
    std::uint64_t total=0,free=0,available=0;
    std::string key,unit; std::uint64_t value;
    std::string line;
    while (std::getline(input,line)) {
        std::istringstream row(line); if (!(row>>key>>value>>unit)) continue;
        if (key=="MemTotal:") total=value;
        else if (key=="MemFree:") free=value;
        else if (key=="MemAvailable:") available=value;
    }
    if (total==0) return std::nullopt;
    return calculate_memory(total,free,available);
}

std::optional<MemorySnapshot> MemoryMonitor::sample(const std::string& path) {
    std::ifstream input(path); if (!input) return std::nullopt;
    return parse(input);
}

} // namespace sysscope
