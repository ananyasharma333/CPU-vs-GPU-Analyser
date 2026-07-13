#include "reporter.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void print_compilation_step(int step_num, const char* command, int success) {
    printf("[Step %d] %s\n", step_num, command);
    if (success) {
        printf("  -> Success\n");
    } else {
        printf("  -> Failed\n");
    }
}

void print_results_table(const char* algo_name, double cpu_time, long cpu_rss, double cpu_usage, long long cache_misses, long long branch_misses, double gpu_time, long gpu_rss, double gpu_usage) {
    printf("\n=== Performance Results: %s ===\n", algo_name);
    printf("%-10s | %-12s | %-12s | %-12s\n", "Device", "Time (s)", "Memory (KB)", "Usage (%)");
    printf("------------------------------------------------------\n");
    printf("%-10s | %-12.6f | %-12ld | %-12.2f\n", "CPU", cpu_time, cpu_rss, cpu_usage);
    
    if (gpu_time >= 0.0) {
        printf("%-10s | %-12.6f | %-12ld | %-12.2f\n", "GPU", gpu_time, gpu_rss, gpu_usage);
    } else {
        printf("%-10s | %-12s | %-12s | %-12s\n", "GPU", "N/A", "N/A", "N/A");
    }
    printf("------------------------------------------------------\n");
    printf("Hardware Profiler (CPU):\n");
    printf("  -> Cache Misses:  %lld\n", cache_misses);
    printf("  -> Branch Misses: %lld\n", branch_misses);
    printf("======================================================\n");
}

void print_speedup_bar(double cpu_time, double gpu_time) {
    printf("\n=== Speedup Visualization ===\n");
    if (gpu_time < 0.0) {
        printf("GPU not available for speedup comparison.\n");
        return;
    }
    
    double max_time = (cpu_time > gpu_time) ? cpu_time : gpu_time;
    if (max_time <= 0.0) max_time = 0.000001;

    int max_chars = 32;
    int cpu_chars = (int)((cpu_time / max_time) * max_chars);
    int gpu_chars = (int)((gpu_time / max_time) * max_chars);

    printf("CPU: |");
    for (int i = 0; i < cpu_chars; i++) printf("█");
    printf("\n");

    printf("GPU: |");
    for (int i = 0; i < gpu_chars; i++) printf("█");
    printf("\n");
}

void save_report_to_file(const char* algo_name, double cpu_time, long cpu_rss, double cpu_usage, long long cache_misses, long long branch_misses, double gpu_time, long gpu_rss, double gpu_usage) {
    char filename[256];
    snprintf(filename, sizeof(filename), "results/%s_report.txt", algo_name);
    
    FILE* f = fopen(filename, "w");
    if (!f) {
        perror("Failed to open report file for writing");
        return;
    }
    
    fprintf(f, "=== Performance Results: %s ===\n", algo_name);
    fprintf(f, "Device     | Time (s)     | Memory (KB)  | Usage (%%)\n");
    fprintf(f, "------------------------------------------------------\n");
    fprintf(f, "CPU        | %-12.6f | %-12ld | %-12.2f\n", cpu_time, cpu_rss, cpu_usage);
    
    if (gpu_time >= 0.0) {
        fprintf(f, "GPU        | %-12.6f | %-12ld | %-12.2f\n", gpu_time, gpu_rss, gpu_usage);
    } else {
        fprintf(f, "GPU        | N/A          | N/A          | N/A\n");
    }
    fprintf(f, "------------------------------------------------------\n");
    fprintf(f, "Hardware Profiler (CPU):\n");
    fprintf(f, "  -> Cache Misses:  %lld\n", cache_misses);
    fprintf(f, "  -> Branch Misses: %lld\n", branch_misses);
    fprintf(f, "======================================================\n");
    
    fclose(f);
    printf("\nReport saved to %s\n", filename);
}
