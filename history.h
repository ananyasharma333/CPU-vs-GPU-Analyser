#ifndef HISTORY_H
#define HISTORY_H

#include <time.h>

typedef struct {
    time_t timestamp;
    int algo_id;
    double cpu_time;
    long cpu_rss;
    double cpu_usage;
    long long cache_misses;
    long long branch_misses;
    double gpu_time;
    long gpu_rss;
    double gpu_usage;
} PerformanceRecord;

void append_history(const PerformanceRecord* rec);
void view_history_trends(const char* algorithms[], int num_algos);

#endif // HISTORY_H
