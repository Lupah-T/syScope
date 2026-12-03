#include "sysscope/monitors.hpp"
#include "sysscope/calculations.hpp"
#include <cctype>
#include <fstream>
#include <sstream>

namespace sysscope {

static bool parse_cpu_line(const std::string& line, CpuCounters& c) {
    std::istringstream in(line); std::string tag;
    std::uint64_t vals[8]={};
    if (!(in>>tag)) return false;
    for (int i=0;i<8&&!tag.empty();++i) if (!(in>>vals[i])) break;
    c={vals[0],vals[1],vals[2],vals[3],vals[4],vals[5],vals[6],vals[7]};
    return true;
}

std::optional<CpuSnapshot> CpuMonitor::sample(const std::string& proc_stat) {
    std::ifstream input(proc_stat);
    if (!input) return std::nullopt;
    CpuSnapshot result; std::string line;
    while (std::getline(input,line)) {
        if (line.rfind("cpu",0)==0) {
            if (line.rfind("cpu",0)==0 && line.size()>3 && std::isdigit(static_cast<unsigned char>(line[3]))) {
                CpuCoreSample core; core.name=line.substr(0,line.find(' '));
                if (parse_cpu_line(line,core.counters)) {
                    result.cores.push_back(core);
                }
            } else {
                parse_cpu_line(line,result.total);
            }
        }
    }
    if (!initialized_) {
        previous_total_=result.total;
        for (const auto& c:result.cores) previous_cores_[c.name]=c.counters;
        initialized_=true;
        return result;
    }
    result.total_utilization=cpu_utilization(previous_total_,result.total);
    previous_total_=result.total;
    for (auto& core:result.cores) {
        auto it=previous_cores_.find(core.name);
        double u=(it!=previous_cores_.end())?cpu_utilization(it->second,core.counters):0.0;
        result.core_utilizations.push_back(u);
        previous_cores_[core.name]=core.counters;
    }
    return result;
}

} // namespace sysscope
