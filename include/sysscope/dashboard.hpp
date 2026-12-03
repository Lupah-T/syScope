#pragma once
#include "sysscope/aggregator.hpp"
#include "sysscope/config.hpp"
#include "sysscope/monitors.hpp"
#include "sysscope/types.hpp"

namespace sysscope {
void print_dashboard(const Snapshot& snapshot, bool clear_screen=true);
void run_interactive_dashboard(Config& config, DataAggregator& aggregator, ProcessMonitor& processes);
}
