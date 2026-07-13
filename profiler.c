#include "profiler.h"
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <sys/ioctl.h>
#include <linux/perf_event.h>
#include <sys/syscall.h>

static int fd_cache = -1;
static int fd_branch = -1;

static long sys_perf_event_open(struct perf_event_attr *hw_event, pid_t pid, int cpu, int group_fd, unsigned long flags) {
    return syscall(__NR_perf_event_open, hw_event, pid, cpu, group_fd, flags);
}

int start_hardware_profiler() {
    struct perf_event_attr pe;

    memset(&pe, 0, sizeof(struct perf_event_attr));
    pe.type = PERF_TYPE_HARDWARE;
    pe.size = sizeof(struct perf_event_attr);
    pe.config = PERF_COUNT_HW_CACHE_MISSES;
    pe.disabled = 1;
    pe.exclude_kernel = 1;
    pe.exclude_hv = 1;

    fd_cache = sys_perf_event_open(&pe, 0, -1, -1, 0);
    
    memset(&pe, 0, sizeof(struct perf_event_attr));
    pe.type = PERF_TYPE_HARDWARE;
    pe.size = sizeof(struct perf_event_attr);
    pe.config = PERF_COUNT_HW_BRANCH_MISSES;
    pe.disabled = 1;
    pe.exclude_kernel = 1;
    pe.exclude_hv = 1;

    fd_branch = sys_perf_event_open(&pe, 0, -1, -1, 0);
    
    if (fd_cache != -1) {
        ioctl(fd_cache, PERF_EVENT_IOC_RESET, 0);
        ioctl(fd_cache, PERF_EVENT_IOC_ENABLE, 0);
    }
    if (fd_branch != -1) {
        ioctl(fd_branch, PERF_EVENT_IOC_RESET, 0);
        ioctl(fd_branch, PERF_EVENT_IOC_ENABLE, 0);
    }
    
    return (fd_cache != -1 || fd_branch != -1);
}

void stop_hardware_profiler(HardwareMetrics* metrics) {
    metrics->cache_misses = 0;
    metrics->branch_misses = 0;

    if (fd_cache != -1) {
        ioctl(fd_cache, PERF_EVENT_IOC_DISABLE, 0);
        if (read(fd_cache, &metrics->cache_misses, sizeof(long long)) == -1) {
            metrics->cache_misses = -1;
        }
        close(fd_cache);
        fd_cache = -1;
    }
    
    if (fd_branch != -1) {
        ioctl(fd_branch, PERF_EVENT_IOC_DISABLE, 0);
        if (read(fd_branch, &metrics->branch_misses, sizeof(long long)) == -1) {
            metrics->branch_misses = -1;
        }
        close(fd_branch);
        fd_branch = -1;
    }
}
