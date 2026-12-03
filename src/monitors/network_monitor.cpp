#include "sysscope/monitors.hpp"
#include "sysscope/calculations.hpp"
#include <chrono>
#include <fstream>
#include <sstream>

namespace sysscope {

static std::chrono::steady_clock::time_point& network_clock() {
    static std::chrono::steady_clock::time_point p=std::chrono::steady_clock::now();
    return p;
}

bool NetworkMonitor::parse(std::istream& input, std::vector<NetworkInterfaceSample>& out) {
    out.clear(); std::string line;
    std::getline(input,line); std::getline(input,line);
    while (std::getline(input,line)) {
        auto colon=line.find(':'); if (colon==std::string::npos) continue;
        std::string name=line.substr(0,colon); while (!name.empty()&&name.front()==' ') name.erase(name.begin());
        std::istringstream values(line.substr(colon+1));
        std::uint64_t rx=0,tx=0; std::uint64_t unused;
        if (!(values>>rx)) continue;
        for (int i=0;i<7;++i) values>>unused;
        if (!(values>>tx)) continue;
        NetworkInterfaceSample s; s.name=name; s.counters={rx,tx}; out.push_back(s);
    }
    return !out.empty();
}

std::optional<std::vector<NetworkInterfaceSample>> NetworkMonitor::sample(const std::string& path) {
    std::ifstream input(path); if (!input) return std::nullopt;
    std::vector<NetworkInterfaceSample> out;
    if (!parse(input,out)) return std::nullopt;
    auto now=std::chrono::steady_clock::now();
    double elapsed=std::chrono::duration<double>(now-network_clock()).count();
    network_clock()=now;
    for (auto& s:out) {
        auto it=previous_.find(s.name);
        if (it!=previous_.end()) {
            auto r=network_rate(it->second.rx_bytes,it->second.tx_bytes,s.counters.rx_bytes,s.counters.tx_bytes,elapsed);
            s.rx_bytes_per_second=r.first; s.tx_bytes_per_second=r.second;
        }
        previous_[s.name]=s.counters;
    }
    return out;
}

} // namespace sysscope
