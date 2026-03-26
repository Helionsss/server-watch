#pragma once

#include <cstdint>

namespace serverwatch {

struct DiskMetrics {
    uint64_t used_gb;
    uint64_t total_gb;
    double used_percent;
};

class DiskCollector {
public:
    DiskMetrics collect();
};

}
