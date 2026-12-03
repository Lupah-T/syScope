#include "sysscope/calculations.hpp"
#include <algorithm>

namespace sysscope {

double cpu_utilization(const CpuCounters& before, const CpuCounters& after) {
    auto total = [](const CpuCounters& c) {
        return c.user+c.nice+c.system+c.idle+c.iowait+c.irq+c.softirq+c.steal;
    };
    auto idle = [](const CpuCounters& c) { return c.idle+c.iowait; };
    const std::uint64_t dt = total(after)-total(before);
    const std::uint64_t di = idle(after)-idle(before);
    if (dt == 0) return 0.0;
    return 100.0 * static_cast<double>(dt-di) / static_cast<double>(dt);
}

double memory_utilization(std::uint64_t total_kib, std::uint64_t available_kib) {
    if (total_kib == 0) return 0.0;
    const std::uint64_t used = total_kib - std::min(total_kib, available_kib);
    return 100.0 * static_cast<double>(used) / static_cast<double>(total_kib);
}

double disk_utilization(std::uint64_t total_bytes, std::uint64_t used_bytes) {
    if (total_bytes == 0) return 0.0;
    return 100.0 * static_cast<double>(std::min(total_bytes, used_bytes))/static_cast<double>(total_bytes);
}

std::pair<double,double> network_rate(std::uint64_t rx_before, std::uint64_t tx_before,
                                      std::uint64_t rx_after, std::uint64_t tx_after,
                                      double elapsed_seconds) {
    if (elapsed_seconds <= 0.0) return {0.0,0.0};
    auto counter_delta = [](std::uint64_t before, std::uint64_t after) {
        return after >= before ? after-before : std::uint64_t{0};
    }; // Counter reset or 32-bit rollover is ignored safely here.
    return {static_cast<double>(counter_delta(rx_before,rx_after))/elapsed_seconds,
            static_cast<double>(counter_delta(tx_before,tx_after))/elapsed_seconds};
}

MemorySnapshot calculate_memory(std::uint64_t total_kib, std::uint64_t free_kib,
                                std::uint64_t available_kib) {
    MemorySnapshot m;
    m.total_kib=total_kib;
    m.free_kib=free_kib;
    m.available_kib=available_kib;
    m.used_kib = total_kib - std::min(total_kib, available_kib);
    return m;
}

} // namespace sysscope
