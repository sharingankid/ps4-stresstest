#include "stress.h"
#include "platform.h"
#include "golden.h"
#include <pthread.h>
#include <stdlib.h>
#include <string.h>
#include <atomic>

// ---------------------------------------------------------------- CPU
static inline uint32_t rotl32(uint32_t v, int s) { return (v << s) | (v >> (32 - s)); }

uint64_t cpu_int_block(uint32_t *w, size_t n) {
    uint32_t x = 0x9E3779B9u;
    for (size_t i = 0; i < n; i++) {            // fill with a xorshift sequence
        x ^= x << 13; x ^= x >> 17; x ^= x << 5;
        w[i] = x;
    }
    uint64_t acc = 0xCBF29CE484222325ull;
    for (int round = 0; round < 6; round++) {    // mix: multiplies, rotates, table lookups
        for (size_t i = 0; i < n; i++) {
            uint32_t a = w[i], b = w[(i * 7 + 3) % n];
            a = rotl32(a * 0x85EBCA6Bu + b, 11) ^ (b >> 3);
            w[i] = a;
            acc = (acc ^ a) * 0x100000001B3ull;
            acc ^= acc >> 29;
        }
    }
    return acc;
}

uint64_t cpu_fp_block(double *s) {
    const int N = CPU_FP_N;
    double *A = s, *B = s + N * N, *C = s + 2 * N * N;
    for (int i = 0; i < N * N; i++) {
        A[i] = 0.5 + (double)((i * 37) % 101) / 101.0;
        B[i] = 1.25 - (double)((i * 53) % 89) / 97.0;
    }
    for (int rep = 0; rep < 3; rep++) {
        for (int i = 0; i < N; i++)
            for (int j = 0; j < N; j++) {
                double acc = 0.0;
                for (int k = 0; k < N; k++) acc += A[i * N + k] * B[k * N + j];
                C[i * N + j] = acc / (double)N;
            }
        for (int i = 0; i < N * N; i++) { A[i] = C[i] * 0.75 + 0.125; }
    }
    uint64_t h = 0;
    for (int i = 0; i < N * N; i++) {
        uint64_t bits;
        memcpy(&bits, &C[i], sizeof(bits));
        h = (h ^ bits) * 0x9E3779B97F4A7C15ull;
        h ^= h >> 31;
    }
    return h;
}

#define MAX_THREADS 16
static pthread_t g_cpu_thr[MAX_THREADS];
static int g_cpu_n = 0;
static volatile int g_cpu_run = 0;
static std::atomic<uint64_t> g_cpu_iter{0}, g_cpu_err{0};
static uint64_t g_fp_ref = 0;

static void *cpu_worker(void *core) {
    plat_thread_is_load((int)(intptr_t)core);
    uint32_t *wi = (uint32_t *)malloc(CPU_INT_WORDS * sizeof(uint32_t));
    double *wf = (double *)malloc(3 * CPU_FP_N * CPU_FP_N * sizeof(double));
    if (!wi || !wf) { g_cpu_err++; free(wi); free(wf); return 0; }
    while (g_cpu_run) {
        if (cpu_int_block(wi, CPU_INT_WORDS) != CPU_INT_GOLDEN) g_cpu_err++;
        if (cpu_fp_block(wf) != g_fp_ref) g_cpu_err++;
        g_cpu_iter++;
    }
    free(wi); free(wf);
    return 0;
}

void cpu_start(int threads) {
    if (g_cpu_n) return;
    if (threads > MAX_THREADS) threads = MAX_THREADS;
    g_cpu_iter = 0; g_cpu_err = 0;
    double *wf = (double *)malloc(3 * CPU_FP_N * CPU_FP_N * sizeof(double));
    // Reference = two cold runs that must agree with each other.
    g_fp_ref = wf ? cpu_fp_block(wf) : 0;
    if (!wf || cpu_fp_block(wf) != g_fp_ref) g_cpu_err++;
    free(wf);
    g_cpu_run = 1;
    for (int i = 0; i < threads; i++)
        if (pthread_create(&g_cpu_thr[g_cpu_n], 0, cpu_worker, (void *)(intptr_t)i) == 0) g_cpu_n++;
}

void cpu_stop(void) {
    g_cpu_run = 0;
    for (int i = 0; i < g_cpu_n; i++) pthread_join(g_cpu_thr[i], 0);
    g_cpu_n = 0;
}
uint64_t cpu_iterations(void) { return g_cpu_iter.load(); }
uint64_t cpu_errors(void) { return g_cpu_err.load(); }
int cpu_threads_running(void) { return g_cpu_n; }

// ---------------------------------------------------------------- RAM
static inline uint64_t xs64(uint64_t *s) {
    uint64_t x = *s; x ^= x << 13; x ^= x >> 7; x ^= x << 17; return *s = x;
}

uint64_t ram_check_buffer(uint64_t *buf, size_t words, int pattern, uint64_t seed,
                          const volatile int *keep) {
    uint64_t bad = 0, s = seed | 1;
    // Pattern 0: each word holds its own address mixed with the seed (catches addressing faults).
    // Pattern 1: complement of pattern 0 (every bit sees both values across the two).
    // Pattern 2: pseudo-random data.
    for (size_t i = 0; i < words; i++) {
        uint64_t v = pattern == 2 ? xs64(&s) : ((uint64_t)(uintptr_t)&buf[i] ^ seed);
        buf[i] = pattern == 1 ? ~v : v;
        if ((i & 0xFFFFF) == 0 && keep && !*keep) return bad;
    }
    s = seed | 1;
    for (size_t i = 0; i < words; i++) {
        uint64_t v = pattern == 2 ? xs64(&s) : ((uint64_t)(uintptr_t)&buf[i] ^ seed);
        if (buf[i] != (pattern == 1 ? ~v : v)) bad++;
        if ((i & 0xFFFFF) == 0 && keep && !*keep) return bad;
    }
    return bad;
}

#define RAM_CHUNK_MB 32
#define RAM_MAX_CHUNKS 160
static uint64_t *g_chunks[RAM_MAX_CHUNKS];
static int g_nchunks = 0;
static pthread_t g_ram_thr;
static int g_ram_started = 0;
static volatile int g_ram_run = 0;
static size_t g_ram_target = 0;
static std::atomic<uint64_t> g_ram_mb{0}, g_ram_err{0}, g_ram_pass{0};
static std::atomic<size_t> g_ram_alloc{0};

static void *ram_worker(void *core) {
    plat_thread_is_load((int)(intptr_t)core);
    const size_t words = (size_t)RAM_CHUNK_MB * 1024 * 1024 / 8;
    while (g_ram_run && g_nchunks < RAM_MAX_CHUNKS &&
           (size_t)(g_nchunks + 1) * RAM_CHUNK_MB <= g_ram_target) {
        uint64_t *p = (uint64_t *)plat_block_alloc(words * 8);
        if (!p) break;
        g_chunks[g_nchunks++] = p;
        g_ram_alloc = (size_t)g_nchunks * RAM_CHUNK_MB;
    }
    uint64_t seed = 0xA5A5F00DCAFE1234ull ^ plat_time_us();
    while (g_ram_run && g_nchunks > 0) {
        for (int pat = 0; pat < 3 && g_ram_run; pat++)
            for (int c = 0; c < g_nchunks && g_ram_run; c++) {
                uint64_t bad = ram_check_buffer(g_chunks[c], words, pat, seed + c, &g_ram_run);
                if (bad) g_ram_err += bad;
                if (g_ram_run) g_ram_mb += RAM_CHUNK_MB;
            }
        if (g_ram_run) { g_ram_pass++; seed = seed * 6364136223846793005ull + 1442695040888963407ull; }
    }
    for (int c = 0; c < g_nchunks; c++) plat_block_free(g_chunks[c], words * 8);
    g_nchunks = 0;
    return 0;
}

void ram_start(size_t target_mb, int core) {
    if (g_ram_started) return;
    g_ram_mb = 0; g_ram_err = 0; g_ram_pass = 0; g_ram_alloc = 0;
    g_ram_target = target_mb; g_ram_run = 1;
    if (pthread_create(&g_ram_thr, 0, ram_worker, (void *)(intptr_t)core) == 0) g_ram_started = 1;
    else g_ram_run = 0;
}
void ram_stop(void) {
    g_ram_run = 0;
    if (g_ram_started) pthread_join(g_ram_thr, 0);
    g_ram_started = 0;
}
uint64_t ram_tested_mb(void) { return g_ram_mb.load(); }
uint64_t ram_errors(void) { return g_ram_err.load(); }
uint64_t ram_passes(void) { return g_ram_pass.load(); }
size_t ram_allocated_mb(void) { return g_ram_alloc.load(); }

void stress_reset_counters(void) {
    g_cpu_iter = 0; g_cpu_err = 0;
    g_ram_mb = 0; g_ram_err = 0; g_ram_pass = 0; g_ram_alloc = 0;
}
