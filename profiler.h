#ifndef PROFILER_H
#define PROFILER_H

typedef struct {
    long long cache_misses;
    long long branch_misses;
} HardwareMetrics;

int start_hardware_profiler();
void stop_hardware_profiler(HardwareMetrics* metrics);

#endif // PROFILER_H
