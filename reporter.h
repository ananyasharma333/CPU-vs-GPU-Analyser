#ifndef REPORTER_H
#define REPORTER_H

void print_compilation_step(int step_num, const char* command, int success);
void print_results_table(const char* algo_name, double cpu_time, long cpu_rss, double cpu_usage, long long cache_misses, long long branch_misses, double gpu_time, long gpu_rss, double gpu_usage);
void print_speedup_bar(double cpu_time, double gpu_time);
void save_report_to_file(const char* algo_name, double cpu_time, long cpu_rss, double cpu_usage, long long cache_misses, long long branch_misses, double gpu_time, long gpu_rss, double gpu_usage);

#endif // REPORTER_H
