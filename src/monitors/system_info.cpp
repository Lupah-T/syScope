#include "sysscope/monitors.hpp"
#include <fstream>
#include <unistd.h>
#include <sys/sysinfo.h>
#include <sys/utsname.h>
#include <limits.h>

namespace sysscope {

std::optional<SystemSnapshot> SystemInfoMonitor::sample() {
    SystemSnapshot s;
    char host[HOST_NAME_MAX+1]={};
    s.hostname=(gethostname(host,sizeof(host)-1)==0)?host:"[unknown]";
    struct utsname uts{};
    if (uname(&uts)==0) s.kernel=uts.release;
    struct sysinfo info{};
    if (sysinfo(&info)==0) s.uptime_seconds=static_cast<double>(info.uptime);
    std::ifstream load("/proc/loadavg");
    if (load) load>>s.load1>>s.load5>>s.load15;
    return s;
}

} // namespace sysscope
