#include "sysscope/dashboard.hpp"
#include <iomanip>
#include <iostream>

namespace sysscope {

static std::string bytes_string(std::uint64_t bytes) {
    const char* units[]={"B","KiB","MiB","GiB","TiB"}; int i=0;
    double v=static_cast<double>(bytes);
    while (v>=1024.0&&i<4) {v/=1024.0;++i;} 
    char buf[32]; snprintf(buf,sizeof(buf),"%.1f %s",v,units[i]); return buf;
}

void print_dashboard(const Snapshot& s,bool clear_screen) {
    if (clear_screen) std::cout << "\033[2J\033[H";
    std::cout << "SysScope - Linux System Monitor\n";
    std::cout << "Host: "<<s.system.hostname<<"  Kernel: "<<s.system.kernel<<"  Uptime: "<<static_cast<unsigned long long>(s.system.uptime_seconds)<<" s\n";
    std::cout << "Load: "<<std::fixed<<std::setprecision(2)<<s.system.load1<<" / "<<s.system.load5<<" / "<<s.system.load15<<" (1/5/15 min)\n\n";
    std::cout << "CPU total: "<<std::setprecision(1)<<s.cpu.total_utilization<<"%\n";
    for (std::size_t i=0;i<s.cpu.cores.size();++i) {
        double u=i<s.cpu.core_utilizations.size()?s.cpu.core_utilizations[i]:0.0;
        std::cout<<s.cpu.cores[i].name<<": "<<u<<"%  ";
        if ((i+1)%4==0) std::cout<<'\n';
    }
    if (!s.cpu.cores.empty()&&s.cpu.cores.size()%4!=0) std::cout<<'\n';
    double memu=s.memory.total_kib?100.0*(1.0-static_cast<double>(s.memory.available_kib)/s.memory.total_kib):0.0;
    std::cout << "\nMemory: "<<bytes_string(s.memory.used_kib*1024)<<" used / "<<bytes_string(s.memory.total_kib*1024)<<" ("<<memu<<"%)\n";
    std::cout<<"Available: "<<bytes_string(s.memory.available_kib*1024)<<"  Free: "<<bytes_string(s.memory.free_kib*1024)<<"\n";
    std::cout << "\nDisk:\n";
    for (const auto& d:s.disks) {
        double u=d.total_bytes?100.0*d.used_bytes/d.total_bytes:0.0;
        std::cout<<"  "<<d.path<<": "<<bytes_string(d.used_bytes)<<" / "<<bytes_string(d.total_bytes)<<" ("<<u<<"%)  avail "<<bytes_string(d.available_bytes)<<"\n";
    }
    std::cout << "\nNetwork:\n";
    for (const auto& n:s.network) {
        std::cout<<"  "<<n.name<<": RX "<<bytes_string(static_cast<std::uint64_t>(n.rx_bytes_per_second))<<"/s  TX "<<bytes_string(static_cast<std::uint64_t>(n.tx_bytes_per_second))<<"/s  ["<<bytes_string(n.counters.rx_bytes)<<" RX, "<<bytes_string(n.counters.tx_bytes)<<" TX]\n";
    }
    std::cout << "\nProcesses (PID  State  RSS  Name):\n";
    for (const auto& p:s.processes) std::cout<<"  "<<p.pid<<"  "<<p.state<<"  "<<bytes_string(p.rss_kib*1024)<<"  "<<p.name<<"\n";
    std::cout << std::flush;
}

} // namespace sysscope
