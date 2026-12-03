#include "sysscope/monitors.hpp"
#include <algorithm>
#include <cstdlib>
#include <dirent.h>
#include <fstream>
#include <sstream>

namespace sysscope {

std::optional<ProcessInfo> ProcessMonitor::parse_stat_and_status(int pid, std::istream& stat,
                                                                  std::istream& status,
                                                                  std::istream& comm) {
    std::string comm_name; std::getline(comm,comm_name);
    std::string line; std::getline(stat,line);
    if (line.empty()) {
        std::string key,value; std::string name;
        std::getline(status,name);
        // Name is handled below; malformed stat is not fatal.
        (void)name;
    }
    ProcessInfo p; p.pid=pid; p.name=comm_name;
    if (comm_name.empty()) {
        std::string key,val; while (std::getline(status,line)) {
            std::istringstream row(line); if (row>>key>>val) if (key=="Name:") p.name=val;
        }
    }
    // Parse state and RSS from status, which is simpler and remains accurate for ordinary users.
    status.clear(); status.seekg(0);
    std::string key,val;
    std::uint64_t kib=0;
    while (std::getline(status,line)) {
        std::istringstream row(line); row>>key;
        if (key=="State:" ) row>>val;
        else if (key=="VmRSS:") row>>kib;
    }
    if (!val.empty()) p.state=val[0];
    p.rss_kib=kib;
    if (p.name.empty()) p.name="[unknown]";
    return p;
}

std::vector<ProcessInfo> read_processes(const std::string& proc, ProcessMonitor::SortBy sort,
                                         std::size_t limit) {
    std::vector<ProcessInfo> result;
    DIR* dir=opendir(proc.c_str()); if (!dir) return result;
    while (dirent* entry=readdir(dir)) {
        char* end=nullptr; int pid=std::strtol(entry->d_name,&end,10);
        if (end==entry->d_name||*end!='\0'||pid<=0) continue;
        std::ifstream stat(proc+"/"+entry->d_name+"/stat");
        std::ifstream status(proc+"/"+entry->d_name+"/status");
        std::ifstream comm(proc+"/"+entry->d_name+"/comm");
        if (!status||!comm) continue;
        auto p=ProcessMonitor::parse_stat_and_status(pid,stat,status,comm);
        if (p) result.push_back(*p);
    }
    closedir(dir);
    if (sort==ProcessMonitor::SortBy::Memory)
        std::sort(result.begin(),result.end(),[](const ProcessInfo&a,const ProcessInfo&b){return a.rss_kib>b.rss_kib;});
    else std::sort(result.begin(),result.end(),[](const ProcessInfo&a,const ProcessInfo&b){return a.pid<b.pid;});
    if (result.size()>limit) result.resize(limit);
    return result;
}

std::optional<std::vector<ProcessInfo>> ProcessMonitor::sample(SortBy sort,std::size_t limit,
                                                               const std::string& proc) {
    return read_processes(proc,sort,limit);
}

} // namespace sysscope
