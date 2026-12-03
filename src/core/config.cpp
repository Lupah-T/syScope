#include "sysscope/config.hpp"
#include <charconv>
#include <iostream>
#include <stdexcept>

namespace sysscope {

Config ConfigParser::parse(int argc, char** argv) {
    Config c;
    for (int i=1;i<argc;++i) {
        std::string arg=argv[i];
        if (arg=="-h"||arg=="--help") { print_help(argv[0]); std::exit(0); }
        else if (arg=="-s"||arg=="--snapshot") c.snapshot=true;
        else if (arg=="-i"||arg=="--interval") {
            if (++i>=argc) throw std::invalid_argument("--interval requires milliseconds");
            int value=0; auto r=std::from_chars(argv[i],argv[i]+std::string(argv[i]).size(),value);
            if (r.ec!=std::errc{}||value<100) throw std::invalid_argument("refresh interval must be at least 100 ms");
            c.refresh_interval=std::chrono::milliseconds(value);
        } else if (arg=="-n"||arg=="--processes") {
            if (++i>=argc) throw std::invalid_argument("--processes requires a count");
            std::size_t value=0; auto s=std::from_chars(argv[i],argv[i]+std::string(argv[i]).size(),value);
            if (s.ec!=std::errc{}||value>200) throw std::invalid_argument("process count must be between 0 and 200");
            c.process_limit=value;
        } else if (arg=="--sort") {
            if (++i>=argc) throw std::invalid_argument("--sort requires memory or pid");
            c.process_sort=argv[i];
            if (c.process_sort!="memory"&&c.process_sort!="pid"&&c.process_sort!="cpu") throw std::invalid_argument("sort must be cpu, memory or pid");
        } else if (arg=="--disk") {
            if (++i>=argc) throw std::invalid_argument("--disk requires a path");
            c.disk_paths={argv[i]};
        } else throw std::invalid_argument("unknown option: "+arg);
    }
    return c;
}

void ConfigParser::print_help(const char* program) {
    std::cout << "Usage: " << program << " [options]\n"
              << "  -s, --snapshot       Print one sample and exit\n"
              << "  -i, --interval MS    Refresh interval (minimum 100 ms)\n"
              << "  -n, --processes N    Number of processes (0-200)\n"
              << "      --sort TYPE      Sort processes by cpu, memory, or pid\n"
              << "      --disk PATH      Filesystem to inspect\n";
}

} // namespace sysscope
