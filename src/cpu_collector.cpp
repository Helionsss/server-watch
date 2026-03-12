#include "cpu_collector.hpp"
#include <mach/mach.h>
#include <mach/processor_info.h>
#include <mach/mach_host.h>
#include <thread>
#include <chrono>
#include <numeric>

namespace serverwatch {

struct CpuSnapshot {
    std::vector<uint64_t> user;
    std::vector<uint64_t> system;
    std::vector<uint64_t> idle;
    std::vector<uint64_t> nice;
};

static CpuSnapshot get_cpu_snapshot() {
    CpuSnapshot snapshot;
    
    host_name_port_t host_port = mach_host_self();
    natural_t processor_count;
    processor_cpu_load_info_t cpu_load_info;
    mach_msg_type_number_t cpu_info_count;
    
    kern_return_t kr = host_processor_info(
        host_port,
        PROCESSOR_CPU_LOAD_INFO,
        &processor_count,
        reinterpret_cast<processor_info_array_t*>(&cpu_load_info),
        &cpu_info_count
    );
    
    if (kr != KERN_SUCCESS) {
        return snapshot;
    }
    
    snapshot.user.resize(processor_count);
    snapshot.system.resize(processor_count);
    snapshot.idle.resize(processor_count);
    snapshot.nice.resize(processor_count);
    
    for (natural_t i = 0; i < processor_count; ++i) {
        snapshot.user[i] = cpu_load_info[i].cpu_ticks[CPU_STATE_USER];
        snapshot.system[i] = cpu_load_info[i].cpu_ticks[CPU_STATE_SYSTEM];
        snapshot.idle[i] = cpu_load_info[i].cpu_ticks[CPU_STATE_IDLE];
        snapshot.nice[i] = cpu_load_info[i].cpu_ticks[CPU_STATE_NICE];
    }
    
    vm_deallocate(mach_task_self(), 
                  reinterpret_cast<vm_address_t>(cpu_load_info),
                  cpu_info_count * sizeof(*cpu_load_info));
    
    return snapshot;
}

static double calculate_usage(uint64_t used_delta, uint64_t total_delta) {
    if (total_delta == 0) {
        return 0.0;
    }
    return (static_cast<double>(used_delta) / static_cast<double>(total_delta)) * 100.0;
}

CpuMetrics CpuCollector::collect() {
    CpuSnapshot snapshot1 = get_cpu_snapshot();
    
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    
    CpuSnapshot snapshot2 = get_cpu_snapshot();
    
    CpuMetrics metrics;
    size_t core_count = snapshot1.user.size();
    metrics.core_usage.resize(core_count);
    
    for (size_t i = 0; i < core_count; ++i) {
        uint64_t user_delta = snapshot2.user[i] - snapshot1.user[i];
        uint64_t system_delta = snapshot2.system[i] - snapshot1.system[i];
        uint64_t idle_delta = snapshot2.idle[i] - snapshot1.idle[i];
        uint64_t nice_delta = snapshot2.nice[i] - snapshot1.nice[i];
        
        uint64_t used_delta = user_delta + system_delta + nice_delta;
        uint64_t total_delta = used_delta + idle_delta;
        
        metrics.core_usage[i] = calculate_usage(used_delta, total_delta);
    }
    
    double sum = std::accumulate(metrics.core_usage.begin(), 
                                  metrics.core_usage.end(), 
                                  0.0);
    metrics.average_usage = sum / static_cast<double>(core_count);
    
    return metrics;
}

}
