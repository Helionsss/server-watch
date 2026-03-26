#include "process_collector.hpp"
#include <libproc.h>
#include <sys/proc_info.h>
#include <sys/sysctl.h>
#include <mach/mach.h>
#include <algorithm>
#include <thread>
#include <chrono>

namespace serverwatch {

struct ProcessData {
    int pid;
    std::string name;
    double cpu_percent;
    uint64_t memory_bytes;
    uint64_t cpu_time;
};

static std::vector<int> get_all_pids() {
    std::vector<int> pids;
    
    int mib[4] = {CTL_KERN, KERN_PROC, KERN_PROC_ALL, 0};
    size_t size;
    
    if (sysctl(mib, 4, nullptr, &size, nullptr, 0) < 0) {
        return pids;
    }
    
    std::vector<kinfo_proc> processes(size / sizeof(kinfo_proc));
    
    if (sysctl(mib, 4, processes.data(), &size, nullptr, 0) < 0) {
        return pids;
    }
    
    size_t count = size / sizeof(kinfo_proc);
    pids.reserve(count);
    
    for (size_t i = 0; i < count; ++i) {
        pids.push_back(processes[i].kp_proc.p_pid);
    }
    
    return pids;
}

static std::string get_process_name(int pid) {
    char path_buffer[PROC_PIDPATHINFO_MAXSIZE];
    
    if (proc_pidpath(pid, path_buffer, sizeof(path_buffer)) <= 0) {
        return "unknown";
    }
    
    std::string path(path_buffer);
    size_t last_slash = path.find_last_of('/');
    
    if (last_slash != std::string::npos) {
        return path.substr(last_slash + 1);
    }
    
    return path;
}

static ProcessData get_process_info(int pid) {
    ProcessData data;
    data.pid = pid;
    data.name = get_process_name(pid);
    data.cpu_percent = 0.0;
    data.memory_bytes = 0;
    data.cpu_time = 0;
    
    struct proc_taskinfo task_info;
    
    int result = proc_pidinfo(pid, PROC_PIDTASKINFO, 0, &task_info, sizeof(task_info));
    
    if (result != sizeof(task_info)) {
        return data;
    }
    
    data.memory_bytes = task_info.pti_resident_size;
    data.cpu_time = task_info.pti_total_user + task_info.pti_total_system;
    
    return data;
}

static double calculate_cpu_percent(const ProcessData& before, const ProcessData& after, 
                                    uint64_t elapsed_ns) {
    if (elapsed_ns == 0) {
        return 0.0;
    }
    
    uint64_t cpu_delta = after.cpu_time - before.cpu_time;
    double percent = (static_cast<double>(cpu_delta) / static_cast<double>(elapsed_ns)) * 100.0;
    
    return percent;
}

ProcessMetrics ProcessCollector::collect(size_t top_n) {
    ProcessMetrics metrics;
    
    auto pids = get_all_pids();
    
    std::vector<ProcessData> processes_before;
    processes_before.reserve(pids.size());
    
    for (int pid : pids) {
        auto data = get_process_info(pid);
        if (data.pid > 0) {
            processes_before.push_back(data);
        }
    }
    
    auto start_time = std::chrono::steady_clock::now();
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    auto end_time = std::chrono::steady_clock::now();
    
    auto elapsed = std::chrono::duration_cast<std::chrono::nanoseconds>(end_time - start_time);
    
    std::vector<ProcessData> processes_after;
    
    for (const auto& before : processes_before) {
        auto after = get_process_info(before.pid);
        if (after.pid > 0) {
            after.cpu_percent = calculate_cpu_percent(before, after, elapsed.count());
            processes_after.push_back(after);
        }
    }
    
    std::sort(processes_after.begin(), processes_after.end(),
              [](const ProcessData& a, const ProcessData& b) {
                  return a.cpu_percent > b.cpu_percent;
              });
    
    size_t count = std::min(top_n, processes_after.size());
    metrics.top_processes.reserve(count);
    
    for (size_t i = 0; i < count; ++i) {
        ProcessInfo info;
        info.pid = processes_after[i].pid;
        info.name = processes_after[i].name;
        info.cpu_percent = processes_after[i].cpu_percent;
        info.memory_bytes = processes_after[i].memory_bytes;
        metrics.top_processes.push_back(info);
    }
    
    return metrics;
}

}
