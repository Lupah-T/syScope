#pragma once

#include <cstdint>
#include <optional>
#include <vector>
#include "sysscope/types.hpp"

namespace sysscope {

double cpu_utilization(const CpuCounters& before, const CpuCounters& after);
double memory_utilization(std::uint64_t total_kib, std::uint64_t available_kib);
double disk_utilization(std::uint64_t total_bytes, std::uint64_t used_bytes);
std::pair<double,double> network_rate(std::uint64_t rx_before, std::uint64_t tx_before,
                                      std::uint64_t rx_after, std::uint64_t tx_after,
                                      double elapsed_seconds);
MemorySnapshot calculate_memory(std::uint64_t total_kib, std::uint64_t free_kib,
                                std::uint64_t available_kib);

} // namespace sysscope
