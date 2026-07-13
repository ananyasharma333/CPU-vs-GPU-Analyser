#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <sys/times.h>
#include <time.h>
#include <dlfcn.h>
#include <dirent.h>
#include "timer.h"
#include "reporter.h"
#include "history.h"
#include "profiler.h"

// Check if nvcc is installed without system() by fork/exec and pipe
int check_nvcc() {
    int pipefd[2];
    if (pipe(pipefd) == -1) return 0;
    
    pid_t pid = fork();
    if (pid < 0) return 0;
    
    if (pid == 0) {
        close(pipefd[0]);
        dup2(pipefd[1], STDOUT_FILENO);
        dup2(pipefd[1], STDERR_FILENO);
        char *args[] = {"nvcc", "--version", NULL};
        execvp(args[0], args);
        exit(1);
    } else {
        close(pipefd[1]);
        char buf[128];
        while (read(pipefd[0], buf, sizeof(buf)) > 0) {} // drain
        int status;
        waitpid(pid, &status, 0);
        return (WIFEXITED(status) && WEXITSTATUS(status) == 0);
    }
}

// Extract VmRSS from /proc/<pid>/status
long get_memory_rss(pid_t pid) {
    char path[256];
    snprintf(path, sizeof(path), "/proc/%d/status", pid);
    FILE* f = fopen(path, "r");
    if (!f) return 0;

    char line[256];
    long rss = 0;
    while (fgets(line, sizeof(line), f)) {
        if (strncmp(line, "VmRSS:", 6) == 0) {
            sscanf(line + 6, "%ld", &rss);
            break;
        }
    }
    fclose(f);
    return rss;
}

// Robust IPC Execution
int run_process_piped(char *const argv[], char* captured_output, size_t out_size, pid_t *out_pid, int *out_pipe_fd) {
    int pipefd[2];
    if (pipe(pipefd) == -1) return -1;
    
    pid_t pid = fork();
    if (pid < 0) return -1;
    
    if (pid == 0) {
        close(pipefd[0]);
        dup2(pipefd[1], STDOUT_FILENO);
        execvp(argv[0], argv);
        exit(1);
    } else {
        close(pipefd[1]);
        if (out_pid && out_pipe_fd) {
            *out_pid = pid;
            *out_pipe_fd = pipefd[0];
            return 0; // Async return for monitoring
        } else {
            // Synchronous block
            if (captured_output) {
                size_t total = 0;
                int n;
                while ((n = read(pipefd[0], captured_output + total, out_size - total - 1)) > 0) {
                    total += n;
                    if (total >= out_size - 1) break;
                }
                captured_output[total] = '\0';
            } else {
                char buf[1024];
                while (read(pipefd[0], buf, sizeof(buf)) > 0) {}
            }
            close(pipefd[0]);
            int status;
            waitpid(pid, &status, 0);
            return (WIFEXITED(status) ? WEXITSTATUS(status) : -1);
        }
    }
}

void execute_binary(const char* bin_path, double* wall_time, long* max_rss, double* cpu_usage, double* parsed_gpu_time, long* parsed_gpu_mem) {
    double start_time = get_time_seconds();
    
    struct tms tms_start, tms_end;
    times(&tms_start);
    
    pid_t pid;
    int pipe_fd;
    char *args[] = {(char*)bin_path, NULL};
    
    if (run_process_piped(args, NULL, 0, &pid, &pipe_fd) < 0) return;
    
    int status;
    long peak_rss = 0;
    char buffer[4096];
    size_t bytes_read = 0;
    
    while (1) {
        pid_t wpid = waitpid(pid, &status, WNOHANG);
        if (wpid == pid || wpid < 0) break;
        
        long current_rss = get_memory_rss(pid);
        if (current_rss > peak_rss) peak_rss = current_rss;
        
        int n = read(pipe_fd, buffer + bytes_read, sizeof(buffer) - bytes_read - 1);
        if (n > 0) bytes_read += n;
        usleep(1000);
    }
    
    int n;
    while ((n = read(pipe_fd, buffer + bytes_read, sizeof(buffer) - bytes_read - 1)) > 0) {
        bytes_read += n;
    }
    buffer[bytes_read] = '\0';
    close(pipe_fd);
    
    times(&tms_end);
    double end_time = get_time_seconds();
    *wall_time = end_time - start_time;
    if (peak_rss == 0) peak_rss = 1;
    *max_rss = peak_rss;
    
    long clk_tck = sysconf(_SC_CLK_TCK);
    double child_utime = (double)(tms_end.tms_cutime - tms_start.tms_cutime) / clk_tck;
    double child_stime = (double)(tms_end.tms_cstime - tms_start.tms_cstime) / clk_tck;
    double total_cpu_time = child_utime + child_stime;
    *cpu_usage = (*wall_time > 0.0) ? (total_cpu_time / *wall_time) * 100.0 : 0.0;
    
    if (parsed_gpu_time && parsed_gpu_mem) {
        char *line = strtok(buffer, "\n");
        while (line) {
            if (strstr(line, "[GPU Profiler] Kernel Time:")) sscanf(line, "[GPU Profiler] Kernel Time: %lf ms", parsed_gpu_time);
            else if (strstr(line, "[GPU Profiler] Memory footprint:")) sscanf(line, "[GPU Profiler] Memory footprint: %ld bytes", parsed_gpu_mem);
            line = strtok(NULL, "\n");
        }
    }
}

// DSO execution via fork to measure isolated memory & hardware counters
void execute_cpu_plugin(const char* so_path, double* wall_time, long* max_rss, double* cpu_usage, long long* cache_misses, long long* branch_misses) {
    int pipefd[2];
    if (pipe(pipefd) == -1) return;
    
    double start_time = get_time_seconds();
    struct tms tms_start, tms_end;
    times(&tms_start);
    
    pid_t pid = fork();
    if (pid < 0) return;
    
    if (pid == 0) {
        close(pipefd[0]);
        dup2(pipefd[1], STDOUT_FILENO);
        
        void *handle = dlopen(so_path, RTLD_LAZY);
        if (!handle) {
            printf("Error dlopen: %s\n", dlerror());
            exit(1);
        }
        void (*run_alg)() = dlsym(handle, "run_algorithm");
        if (!run_alg) {
            printf("Error dlsym: %s\n", dlerror());
            exit(1);
        }
        
        HardwareMetrics metrics;
        start_hardware_profiler();
        run_alg();
        stop_hardware_profiler(&metrics);
        
        printf("[HW Profiler] Cache Misses: %lld\n", metrics.cache_misses);
        printf("[HW Profiler] Branch Misses: %lld\n", metrics.branch_misses);
        
        dlclose(handle);
        exit(0);
    } else {
        close(pipefd[1]);
        int status;
        long peak_rss = 0;
        char buffer[4096];
        size_t bytes_read = 0;
        
        while (1) {
            pid_t wpid = waitpid(pid, &status, WNOHANG);
            if (wpid == pid || wpid < 0) break;
            long current_rss = get_memory_rss(pid);
            if (current_rss > peak_rss) peak_rss = current_rss;
            int n = read(pipefd[0], buffer + bytes_read, sizeof(buffer) - bytes_read - 1);
            if (n > 0) bytes_read += n;
            usleep(1000);
        }
        
        int n;
        while ((n = read(pipefd[0], buffer + bytes_read, sizeof(buffer) - bytes_read - 1)) > 0) bytes_read += n;
        buffer[bytes_read] = '\0';
        close(pipefd[0]);
        
        times(&tms_end);
        double end_time = get_time_seconds();
        *wall_time = end_time - start_time;
        if (peak_rss == 0) peak_rss = 1;
        *max_rss = peak_rss;
        
        long clk_tck = sysconf(_SC_CLK_TCK);
        double total_cpu_time = (double)(tms_end.tms_cutime - tms_start.tms_cutime + tms_end.tms_cstime - tms_start.tms_cstime) / clk_tck;
        *cpu_usage = (*wall_time > 0.0) ? (total_cpu_time / *wall_time) * 100.0 : 0.0;
        
        char *line = strtok(buffer, "\n");
        while (line) {
            if (strstr(line, "[HW Profiler] Cache Misses:")) sscanf(line, "[HW Profiler] Cache Misses: %lld", cache_misses);
            else if (strstr(line, "[HW Profiler] Branch Misses:")) sscanf(line, "[HW Profiler] Branch Misses: %lld", branch_misses);
            line = strtok(NULL, "\n");
        }
    }
}

void print_cmd_str(char *const argv[], char *out, size_t size) {
    out[0] = '\0';
    for (int i = 0; argv[i]; i++) {
        strncat(out, argv[i], size - strlen(out) - 1);
        strncat(out, " ", size - strlen(out) - 1);
    }
}

void compile_cpu(const char* base_name) {
    printf("\n--- CPU Compilation Pipeline (Plugin DSO): %s ---\n", base_name);
    char src[128], obj_i[128], obj_s[128], obj_o[128], exe[128];
    snprintf(src, sizeof(src), "cpu_programs/%s.c", base_name);
    snprintf(obj_i, sizeof(obj_i), "build/%s.i", base_name);
    snprintf(obj_s, sizeof(obj_s), "build/%s.s", base_name);
    snprintf(obj_o, sizeof(obj_o), "build/%s.o", base_name);
    snprintf(exe, sizeof(exe), "build/%s_cpu.so", base_name);
    
    char cmd_str[256];
    
    char *args1[] = {"gcc", "-fPIC", "-E", src, "-o", obj_i, NULL};
    print_cmd_str(args1, cmd_str, sizeof(cmd_str));
    int r1 = run_process_piped(args1, NULL, 0, NULL, NULL);
    print_compilation_step(1, cmd_str, r1 == 0);
    
    char *args2[] = {"gcc", "-fPIC", "-S", obj_i, "-o", obj_s, NULL};
    print_cmd_str(args2, cmd_str, sizeof(cmd_str));
    int r2 = run_process_piped(args2, NULL, 0, NULL, NULL);
    print_compilation_step(2, cmd_str, r2 == 0);
    
    char *args3[] = {"gcc", "-fPIC", "-c", obj_s, "-o", obj_o, NULL};
    print_cmd_str(args3, cmd_str, sizeof(cmd_str));
    int r3 = run_process_piped(args3, NULL, 0, NULL, NULL);
    print_compilation_step(3, cmd_str, r3 == 0);
    
    char *args4[] = {"gcc", "-shared", "-fPIC", obj_o, "-o", exe, NULL};
    print_cmd_str(args4, cmd_str, sizeof(cmd_str));
    int r4 = run_process_piped(args4, NULL, 0, NULL, NULL);
    print_compilation_step(4, cmd_str, r4 == 0);
}

int compile_gpu(const char* base_name) {
    printf("\n--- GPU Compilation Pipeline: %s ---\n", base_name);
    char src[128], obj_ptx[128], obj_cubin[128], obj_o[128], exe[128];
    snprintf(src, sizeof(src), "gpu_programs/%s.cu", base_name);
    snprintf(obj_ptx, sizeof(obj_ptx), "build/%s.ptx", base_name);
    snprintf(obj_cubin, sizeof(obj_cubin), "build/%s.cubin", base_name);
    snprintf(obj_o, sizeof(obj_o), "build/%s_gpu.o", base_name);
    snprintf(exe, sizeof(exe), "build/%s_gpu", base_name);
    
    char cmd_str[256];
    char *args1[] = {"nvcc", "-ptx", src, "-o", obj_ptx, NULL};
    print_cmd_str(args1, cmd_str, sizeof(cmd_str));
    int r1 = run_process_piped(args1, NULL, 0, NULL, NULL);
    print_compilation_step(1, cmd_str, r1 == 0);
    if (r1 != 0) return 0;
    
    char *args2[] = {"nvcc", "-cubin", obj_ptx, "-o", obj_cubin, NULL};
    print_cmd_str(args2, cmd_str, sizeof(cmd_str));
    int r2 = run_process_piped(args2, NULL, 0, NULL, NULL);
    print_compilation_step(2, cmd_str, r2 == 0);
    
    char *args3[] = {"nvcc", "-c", src, "-o", obj_o, NULL};
    print_cmd_str(args3, cmd_str, sizeof(cmd_str));
    int r3 = run_process_piped(args3, NULL, 0, NULL, NULL);
    print_compilation_step(3, cmd_str, r3 == 0);
    
    char *args4[] = {"nvcc", obj_o, "-o", exe, NULL};
    print_cmd_str(args4, cmd_str, sizeof(cmd_str));
    int r4 = run_process_piped(args4, NULL, 0, NULL, NULL);
    print_compilation_step(4, cmd_str, r4 == 0);
    return (r4 == 0);
}

int main() {
    printf("==========================================\n");
    printf(" CPU vs GPU Performance Analyzer (Plugin)\n");
    printf("==========================================\n");
    
    int has_nvcc = check_nvcc();
    if (!has_nvcc) {
        printf("WARNING: nvcc not found. GPU features will be skipped.\n");
    }
    
    char *mkdir_args[] = {"mkdir", "-p", "build", "results", NULL};
    run_process_piped(mkdir_args, NULL, 0, NULL, NULL);
    
    const char* algorithms[] = {
        "Array Sum", "Vector Addition", "Matrix Addition", "Matrix Multiplication",
        "Find Maximum", "Dot Product", "Scalar Multiplication", "Matrix Transpose"
    };
    const char* file_bases[] = {
        "array_sum", "vector_add", "matrix_add", "matrix_mult",
        "find_max", "dot_product", "scalar_mult", "matrix_transpose"
    };
    
    int choice = 0;
    while (1) {
        printf("\nSelect Algorithm to Profile:\n");
        for (int i = 0; i < 8; i++) printf("%d. %s\n", i + 1, algorithms[i]);
        printf("9. View Plugin Directory (build/)\n");
        printf("10. View History Trends\n");
        printf("11. Exit\n");
        printf("Choice: ");
        
        if (scanf("%d", &choice) != 1) {
            int c; while ((c = getchar()) != '\n' && c != EOF);
            continue;
        }
        
        if (choice == 11) break;
        if (choice == 10) { view_history_trends(algorithms, 8); continue; }
        if (choice == 9) {
            printf("\n--- Available Plugins in build/ ---\n");
            DIR *d;
            struct dirent *dir;
            d = opendir("build");
            if (d) {
                while ((dir = readdir(d)) != NULL) {
                    if (strstr(dir->d_name, ".so")) printf("  -> %s\n", dir->d_name);
                }
                closedir(d);
            }
            continue;
        }
        
        if (choice < 1 || choice > 8) {
            printf("Invalid choice.\n");
            continue;
        }
        
        int idx = choice - 1;
        const char* base_name = file_bases[idx];
        
        compile_cpu(base_name);
        int gpu_success = 0;
        if (has_nvcc) gpu_success = compile_gpu(base_name);
        
        double cpu_time = 0.0, cpu_usage = 0.0;
        long cpu_rss = 0;
        long long cache_misses = -1, branch_misses = -1;
        
        double gpu_time = -1.0, gpu_usage = 0.0;
        long gpu_rss = 0;
        
        char so_path[256];
        snprintf(so_path, sizeof(so_path), "./build/%s_cpu.so", base_name);
        
        if (access(so_path, F_OK) == 0) {
            printf("\nExecuting CPU Version (Plugin)...\n");
            execute_cpu_plugin(so_path, &cpu_time, &cpu_rss, &cpu_usage, &cache_misses, &branch_misses);
        } else {
            printf("\nCPU plugin '%s' not found.\n", so_path);
        }
        
        if (has_nvcc && gpu_success) {
            char bin_path[256];
            snprintf(bin_path, sizeof(bin_path), "./build/%s_gpu", base_name);
            if (access(bin_path, X_OK) == 0) {
                printf("\nExecuting GPU Version...\n");
                double parsed_gpu_ms = -1.0;
                long parsed_gpu_mem = -1;
                execute_binary(bin_path, &gpu_time, &gpu_rss, &gpu_usage, &parsed_gpu_ms, &parsed_gpu_mem);
                if (parsed_gpu_ms >= 0) gpu_time = parsed_gpu_ms / 1000.0;
                if (parsed_gpu_mem >= 0) gpu_rss = parsed_gpu_mem / 1024;
            } else {
                printf("\nGPU binary '%s' not found.\n", bin_path);
            }
        }
        
        print_results_table(algorithms[idx], cpu_time, cpu_rss, cpu_usage, cache_misses, branch_misses, gpu_time, gpu_rss, gpu_usage);
        print_speedup_bar(cpu_time, gpu_time);
        
        save_report_to_file(algorithms[idx], cpu_time, cpu_rss, cpu_usage, cache_misses, branch_misses, gpu_time, gpu_rss, gpu_usage);
        
        PerformanceRecord rec;
        rec.timestamp = time(NULL);
        rec.algo_id = idx;
        rec.cpu_time = cpu_time;
        rec.cpu_rss = cpu_rss;
        rec.cpu_usage = cpu_usage;
        rec.cache_misses = cache_misses;
        rec.branch_misses = branch_misses;
        rec.gpu_time = gpu_time;
        rec.gpu_rss = gpu_rss;
        rec.gpu_usage = gpu_usage;
        append_history(&rec);
    }
    return 0;
}
