#include "disk_collector.hpp"
#include <sys/statvfs.h>

namespace serverwatch {

DiskMetrics DiskCollector::collect() {
    DiskMetrics metrics{};
    
    struct statvfs stat;
    
    if (statvfs("/", &stat) != 0) {
        return metrics;
    }
    
    uint64_t block_size = stat.f_frsize;
    uint64_t total_blocks = stat.f_blocks;
    uint64_t free_blocks = stat.f_bfree;
    
    uint64_t total_bytes = total_blocks * block_size;
    uint64_t free_bytes = free_blocks * block_size;
    uint64_t used_bytes = total_bytes - free_bytes;
    
    metrics.total_gb = total_bytes / (1024 * 1024 * 1024);
    metrics.used_gb = used_bytes / (1024 * 1024 * 1024);
    metrics.used_percent = (static_cast<double>(metrics.used_gb) / 
                           static_cast<double>(metrics.total_gb)) * 100.0;
    
    return metrics;
}

}
