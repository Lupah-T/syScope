#include "sysscope/config.hpp"
#include "sysscope/aggregator.hpp"
#include "sysscope/dashboard.hpp"
#include <csignal>
#include <iostream>
#include <thread>

static volatile std::sig_atomic_t stopping=false;
static void handle_signal(int) { stopping=true; }

int main(int argc,char** argv) {
    try {
        auto config=sysscope::ConfigParser::parse(argc,argv);
        std::signal(SIGINT,handle_signal);
        std::signal(SIGTERM,handle_signal);
        sysscope::DataAggregator aggregator(config.disk_paths);
        sysscope::ProcessMonitor processes;
        do {
            auto snapshot=aggregator.collect();
            auto sort=config.process_sort=="pid"?sysscope::ProcessMonitor::SortBy::Pid:sysscope::ProcessMonitor::SortBy::Memory;
            if (auto ps=processes.sample(sort,config.process_limit)) snapshot.processes=*ps;
            sysscope::print_dashboard(snapshot,!config.snapshot);
            if (config.snapshot) break;
            std::this_thread::sleep_for(config.refresh_interval);
        } while (!stopping);
        if (!config.snapshot) std::cout<<"\nSysScope stopped.\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr<<"Error: "<<error.what()<<"\n";
        return 1;
    }
}
