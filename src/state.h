// Fournaise - what the application knows. app.cpp writes it, ui.cpp only reads it.
#pragma once
#include "app.h"
#include "gpu.h"
#include <stddef.h>
#include <stdint.h>

enum Screen { SCR_MENU, SCR_RUN, SCR_RESULT, SCR_DIAG };
enum Kind { K_FULL, K_CPU, K_GPU, K_RAM, K_COUNT };  // same order as their names in lang.h
static const int kDurations[] = {5, 15, 30, 60};      // minutes
#define DURATION_COUNT 4
#define HIST_MAX 600

// What the loads have done: live during a test, final afterwards (gflops is then the average).
struct Figures {
    uint64_t cpu_it, cpu_err, gpu_batches, gpu_err, ram_mb, ram_err;
    double gflops;
    int cpu_threads;
    size_t ram_block_mb;
};

struct AppState {
    Screen scr;
    int skin, sel, dur_idx, limit_c;
    const char *const *dirs;
    // sensors
    int temp_now, temp_ok;
    char temp_detail[96];                 // what each sensor answered
    uint64_t t_last_sample;
    // current test
    Kind kind;
    int minutes, use_cpu, use_gpu, use_ram;
    GpuState gpu;
    Figures fig;
    uint64_t t_start, t_end, t_last_log;
    int temp_max, over_count, hist_n;
    uint8_t hist[HIST_MAX];               // temperature over the whole planned duration, 0 = not read
    char timer[32];
    // result
    AppResult result;
    char why[200], missing[64];           // one sentence, in the current language
    uint64_t elapsed_s;
    const char *report;                   // path of the report, "" when it could not be written
    // console
    char fw[32];
    int is_pro, freq, cores, gpu_ready;
};

static inline int kind_wants(Kind k, Kind part) { return k == K_FULL || k == part; }
