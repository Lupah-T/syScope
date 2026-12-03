#include "sysscope/aggregator.hpp"

namespace sysscope {

DataAggregator::DataAggregator(std::vector<std::string> disk_paths):disk_paths_(std::move(disk_paths)) {}

Snapshot DataAggregator::collect() {
    Snapshot s;
    if (auto cpu=cpu_.sample()) s.cpu=*cpu;
    if (auto memory=memory_.sample()) s.memory=*memory;
    s.disks=disk_.sample(disk_paths_);
    if (auto network=network_.sample()) s.network=*network;
    if (auto system=system_.sample()) s.system=*system;
    return s;
}

} // namespace sysscope
