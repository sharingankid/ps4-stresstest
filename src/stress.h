// Fournaise - CPU and RAM load generators with result checking.
#pragma once
#include <stdint.h>
#include <stddef.h>

// ---- CPU ----
// Deterministic integer workload; the result must always equal CPU_INT_GOLDEN.
uint64_t cpu_int_block(uint32_t *scratch, size_t words);
// Deterministic floating-point workload; every run must return the same bits.
uint64_t cpu_fp_block(double *scratch);
#define CPU_INT_WORDS 16384u
#define CPU_FP_N 40

void     cpu_start(int threads);              // one thread per core, from core 0
void     cpu_stop(void);
uint64_t cpu_iterations(void);
uint64_t cpu_errors(void);
int      cpu_threads_running(void);
void     stress_reset_counters(void);   // zero the CPU and RAM counters (tests stopped)

// ---- RAM ----
// Fill/verify one buffer with pattern number `pattern` (0..2). Returns mismatching words.
uint64_t ram_check_buffer(uint64_t *buf, size_t words, int pattern, uint64_t seed,
                          const volatile int *keep_going);
void     ram_start(size_t target_mb, int core);
void     ram_stop(void);
uint64_t ram_tested_mb(void);     // cumulative MB written+verified
uint64_t ram_errors(void);
uint64_t ram_passes(void);
size_t   ram_allocated_mb(void);
