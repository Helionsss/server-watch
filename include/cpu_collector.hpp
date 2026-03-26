#pragma once

#include <vector>
#include <cstdint>

namespace serverwatch {

struct CpuMetrics {
    std::vector<double> core_usage;
    double average_usage;
};

class CpuCollector {
public:
    CpuMetrics collect();
};

}
