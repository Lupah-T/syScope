#include "sysscope/monitors.hpp"
#include "sysscope/calculations.hpp"
#include <sys/statvfs.h>

namespace sysscope {

std::vector<DiskSnapshot> DiskMonitor::sample(const std::vector<std::string>& paths) {
    std::vector<DiskSnapshot> result;
    for (const auto& path:paths) {
        struct statvfs info{};
        if (statvfs(path.c_str(),&info)!=0) continue;
        const std::uint64_t fragment=info.f_frsize ? info.f_frsize : info.f_bsize;
        DiskSnapshot d;
        d.path=path;
        d.total_bytes=fragment*info.f_blocks;
        d.available_bytes=fragment*info.f_bavail;
        d.used_bytes=(d.total_bytes>d.available_bytes)?d.total_bytes-d.available_bytes:0;
        result.push_back(d);
    }
    return result;
}

} // namespace sysscope
