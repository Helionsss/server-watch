#pragma once

#include <cstdint>

namespace serverwatch {

struct RamMetrics {
    uint64_t used_mb;
    uint64_t total_mb;
    double used_percent;
};

class RamCollector {
public:
    RamMetrics collect();
};

}
