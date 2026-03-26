#pragma once

#include <string>
#include <vector>
#include <cstdint>

namespace serverwatch {

struct ProcessInfo {
    int pid;
    std::string name;
    double cpu_percent;
    uint64_t memory_bytes;
};

struct ProcessMetrics {
    std::vector<ProcessInfo> top_processes;
};

class ProcessCollector {
public:
    ProcessMetrics collect(size_t top_n = 10);
};

}
