#include "history.h"
#include <stdio.h>
#include <stdlib.h>

void append_history(const PerformanceRecord* rec) {
    FILE* f = fopen("results/history.dat", "ab");
    if (!f) {
        perror("Failed to open history.dat for appending");
        return;
    }
    fwrite(rec, sizeof(PerformanceRecord), 1, f);
    fclose(f);
}

void view_history_trends(const char* algorithms[], int num_algos) {
    FILE* f = fopen("results/history.dat", "rb");
    if (!f) {
        printf("\nNo history found. Run some benchmarks first!\n");
        return;
    }
    
    printf("\n=== Historical Performance Ledger (Advanced) ===\n");
    printf("%-20s | %-21s | %-12s | %-12s | %-12s | %-12s\n", "Time", "Algorithm", "CPU Time (s)", "GPU Time (ms)", "Cache Miss", "Branch Miss");
    printf("------------------------------------------------------------------------------------------------------\n");
    
    PerformanceRecord rec;
    while (fread(&rec, sizeof(PerformanceRecord), 1, f) == 1) {
        char time_str[26];
        struct tm* tm_info = localtime(&rec.timestamp);
        strftime(time_str, 26, "%Y-%m-%d %H:%M:%S", tm_info);
        
        const char* algo_name = "Unknown";
        if (rec.algo_id >= 0 && rec.algo_id < num_algos) {
            algo_name = algorithms[rec.algo_id];
        }
        
        printf("%-20s | %-21s | %-12.6f | ", time_str, algo_name, rec.cpu_time);
        if (rec.gpu_time >= 0) {
            printf("%-12.4f | ", rec.gpu_time);
        } else {
            printf("%-12s | ", "N/A");
        }
        printf("%-12lld | %-12lld\n", rec.cache_misses, rec.branch_misses);
    }
    
    printf("======================================================================================================\n");
    fclose(f);
}
