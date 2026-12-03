#include "sysscope/monitors.hpp"
#include <algorithm>
#include <charconv>
#include <chrono>
#include <cstdlib>
#include <dirent.h>
#include <fstream>
#include <sstream>
#include <unistd.h>

namespace sysscope {

std::optional<ProcessInfo> ProcessMonitor::parse_stat_and_status(int pid, std::istream& stat,
                                                                  std::istream& status,
                                                                  std::istream& comm) {
    std::string comm_name; std::getline(comm,comm_name);
    std::string line; std::getline(stat,line);

    ProcessInfo p; p.pid=pid; p.name=comm_name;
    if (!line.empty()) {
        auto close=line.rfind(')');
        if (close!=std::string::npos) {
            std::istringstream fields(line.substr(close+2));
            std::string state;
            if (fields>>state) p.state=state.empty()?'?':state[0];
            std::vector<std::string> rest;
            std::string field;
            while (fields>>field) rest.push_back(field);
            // /proc/<pid>/stat fields 14 and 15 follow the comm and state fields.
            if (rest.size()>=13) {
                std::uint64_t utime=0,stime=0;
                std::from_chars(rest[11].data(),rest[11].data()+rest[11].size(),utime);
                std::from_chars(rest[12].data(),rest[12].data()+rest[12].size(),stime);
                p.cpu_percent=static_cast<double>(utime+stime);
            }
        }
    }

    status.clear(); status.seekg(0);
    std::string key,val;
    std::uint64_t kib=0;
    while (std::getline(status,line)) {
        std::istringstream row(line); row>>key;
        if (key=="State:") row>>val;
        else if (key=="VmRSS:") row>>kib;
    }
    if (!val.empty()) p.state=val[0];
    p.rss_kib=kib;

    if (p.name.empty()) {
        status.clear(); status.seekg(0);
        while (std::getline(status,line)) {
            std::istringstream row(line); if (row>>key>>val) if (key=="Name:") p.name=val;
        }
    }
    if (p.name.empty()) p.name="[unknown]";
    return p;
}

std::optional<std::vector<ProcessInfo>> ProcessMonitor::sample(SortBy sort,std::size_t limit,
                                                               const std::string& proc) {
    std::vector<ProcessInfo> result;
    DIR* dir=opendir(proc.c_str());
    if (!dir) return result;

    const auto now=std::chrono::steady_clock::now();
    const double elapsed=previous_time_.time_since_epoch().count()==0
        ? 0.0
        : std::chrono::duration<double>(now-previous_time_).count();
    const long ticks_per_second=std::max(1L,sysconf(_SC_CLK_TCK));

    while (dirent* entry=readdir(dir)) {
        char* end=nullptr;
        const int pid=std::strtol(entry->d_name,&end,10);
        if (end==entry->d_name||*end!='\0'||pid<=0) continue;

        std::ifstream stat(proc+"/"+entry->d_name+"/stat");
        std::ifstream status(proc+"/"+entry->d_name+"/status");
        std::ifstream comm(proc+"/"+entry->d_name+"/comm");
        if (!status||!comm) continue;

        auto p=parse_stat_and_status(pid,stat,status,comm);
        if (!p) continue;

        const std::uint64_t absolute_ticks=static_cast<std::uint64_t>(p->cpu_percent);
        const auto previous=previous_ticks_.find(pid);
        if (elapsed>0.0&&previous!=previous_ticks_.end()&&absolute_ticks>=previous->second) {
            p->cpu_percent=100.0*static_cast<double>(absolute_ticks-previous->second)
                           /(static_cast<double>(ticks_per_second)*elapsed);
        } else {
            p->cpu_percent=0.0;
        }
        previous_ticks_[pid]=absolute_ticks;
        result.push_back(*p);
    }
    closedir(dir);

    previous_time_=now;

    if (sort==SortBy::Memory)
        std::sort(result.begin(),result.end(),[](const ProcessInfo&a,const ProcessInfo&b){return a.rss_kib>b.rss_kib;});
    else if (sort==SortBy::Cpu)
        std::sort(result.begin(),result.end(),[](const ProcessInfo&a,const ProcessInfo&b){return a.cpu_percent>b.cpu_percent;});
    else
        std::sort(result.begin(),result.end(),[](const ProcessInfo&a,const ProcessInfo&b){return a.pid<b.pid;});

    if (result.size()>limit) result.resize(limit);
    return result;
}

} // namespace sysscope
