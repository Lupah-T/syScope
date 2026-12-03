#pragma once
#include <chrono>
#include <string>
#include <vector>

namespace sysscope {

struct Config {
    std::chrono::milliseconds refresh_interval{1000};
    bool snapshot=false;
    std::size_t process_limit=20;
    std::string process_sort="memory";
    std::vector<std::string> disk_paths{"/"};
};

class ConfigParser {
public:
    static Config parse(int argc, char** argv);
    static void print_help(const char* program);
};

} // namespace sysscope
