#include "ram_collector.hpp"
#include <mach/mach.h>
#include <mach/vm_statistics.h>
#include <sys/sysctl.h>

namespace serverwatch {

RamMetrics RamCollector::collect() {
    RamMetrics metrics{};
    
    int mib[2] = {CTL_HW, HW_MEMSIZE};
    uint64_t physical_memory;
    size_t length = sizeof(physical_memory);
    
    if (sysctl(mib, 2, &physical_memory, &length, nullptr, 0) != 0) {
        return metrics;
    }
    
    metrics.total_mb = physical_memory / (1024 * 1024);
    
    vm_size_t page_size;
    mach_port_t mach_port = mach_host_self();
    host_page_size(mach_port, &page_size);
    
    vm_statistics64_data_t vm_stats;
    mach_msg_type_number_t count = HOST_VM_INFO64_COUNT;
    
    kern_return_t kr = host_statistics64(
        mach_port,
        HOST_VM_INFO64,
        reinterpret_cast<host_info64_t>(&vm_stats),
        &count
    );
    
    if (kr != KERN_SUCCESS) {
        return metrics;
    }
    
    uint64_t free_pages = vm_stats.free_count;
    uint64_t speculative_pages = vm_stats.speculative_count;
    
    uint64_t available_memory = (free_pages + speculative_pages) * page_size;
    uint64_t used_memory = physical_memory - available_memory;
    
    metrics.used_mb = used_memory / (1024 * 1024);
    metrics.used_percent = (static_cast<double>(metrics.used_mb) / 
                           static_cast<double>(metrics.total_mb)) * 100.0;
    
    return metrics;
}

}
