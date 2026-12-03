#include <cassert>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <sstream>
#include "sysscope/calculations.hpp"
#include "sysscope/monitors.hpp"

using namespace sysscope;

#define CHECK(expression) do { if (!(expression)) { std::cerr << "Test failed: " #expression "\n"; std::exit(1); } } while (0)

static void cpu_tests() {
    CpuCounters b{100,10,50,800,20,5,5,5};
    CpuCounters a{110,10,60,900,30,5,5,5};
    double u=cpu_utilization(b,a);
    CHECK(std::abs(u-(20.0/130.0*100.0))<0.001);
}

static void memory_tests() {
    CHECK(std::abs(memory_utilization(1000,250)-75.0)<0.001);
    CHECK(memory_utilization(0,0)==0.0);
    std::stringstream mem("MemTotal: 1000 kB\nMemFree: 100 kB\nMemAvailable: 250 kB\n");
    auto parsed=MemoryMonitor::parse(mem);
    CHECK(parsed);
    CHECK(parsed->total_kib==1000&&parsed->free_kib==100&&parsed->available_kib==250);
    std::stringstream bad("this is malformed\n"); CHECK(!MemoryMonitor::parse(bad));
}

static void network_tests() {
    auto r=network_rate(100,200,150,300,10.0);
    CHECK(std::abs(r.first-5.0)<0.001&&std::abs(r.second-10.0)<0.001);
    r=network_rate(100,200,100,200,0.0); CHECK(r.first==0&&r.second==0);
}

static void network_parse_test() {
    std::stringstream dev("Inter-| receive ...\n face |bytes packets errs drop fifo frame compressed multicast|bytes packets errs drop fifo frame compressed multicast\n lo: 100 10 0 0 0 0 0 0 200 20 0 0 0 0 0 0\n");
    std::vector<NetworkInterfaceSample> out;
    CHECK(NetworkMonitor::parse(dev,out)&&out.size()==1&&out[0].name=="lo");
}

static void process_test() {
    std::stringstream stat("ignored");
    std::stringstream status("Name: bash\nState: S (sleeping)\nVmRSS: 2048 kB\n");
    std::stringstream comm("bash\n");
    auto p=ProcessMonitor::parse_stat_and_status(123,stat,status,comm);
    CHECK(p&&p->pid==123&&p->name=="bash"&&p->state=='S'&&p->rss_kib==2048);
}

static void process_disappearance_test() {
    ProcessMonitor monitor;
    auto result=monitor.sample(ProcessMonitor::SortBy::Pid,20,"/definitely/missing/proc");
    CHECK(result&&result->empty());
}

int main() {
    cpu_tests(); memory_tests(); network_tests(); network_parse_test(); process_test(); process_disappearance_test();
    CHECK(std::abs(disk_utilization(100,75)-75.0)<0.001);
    return 0;
}
