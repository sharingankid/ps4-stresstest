#include "gpu.h"
#include "gpudrv.h"
#include "platform.h"
#include "video.h"
#include <pthread.h>
#include <string.h>
#include <atomic>

#define SEEDS 4                      // successive batches differ, so stale results are noticed
#define TARGET_US 12000u             // length of one batch once calibrated
#define TIMEOUT_US 5000000u
#ifndef GPU_MAX_LOOPS
#define GPU_MAX_LOOPS 4096u          // far above what 12 ms need on any model
#endif
#define FLOPS_PER_LOOP (8.0 * 16.0 * 2.0)

static int s_available = 0, s_started = 0;
static pthread_t s_thread;
static volatile int s_run = 0;
static std::atomic<int> s_state{GPU_OFF};
static std::atomic<uint64_t> s_batches{0}, s_errors{0};
static std::atomic<double> s_now{0}, s_average{0};

// Same arithmetic as src/burn.s: a product rounded to 32 bits, then a subtraction. The build
// must not merge the two (-ffp-contract=off).
void gpu_reference(uint32_t loops, uint32_t seed, uint32_t out[64]) {
    const uint32_t K = 0x9e3779b1u;
    for (uint32_t lane = 0; lane < 64; lane++) {
        float x[16];
        uint32_t h = (seed ^ lane) * K, sum = 0;
        for (int r = 0; r < 16; r++) {
            h = h * K + 0x7f4a7c15u;
            uint32_t bits = (h >> 9) | 0x3f800000u;
            float f;
            memcpy(&f, &bits, 4);
            x[r] = f - 1.5f;
        }
        for (uint32_t l = 0; l < loops; l++) {
            for (int step = 0; step < 8; step++)
                for (int r = 0; r < 16; r++) { float p = x[r] * x[r]; x[r] = 1.9f - p; }
            for (int r = 0; r < 16; r++) { uint32_t bits; memcpy(&bits, &x[r], 4); sum ^= bits; }
            sum *= K;
        }
        out[lane] = sum;
    }
}

static uint64_t wrong_words(const uint32_t *results, const uint32_t ref[64]) {
    uint64_t bad = 0;
    for (uint32_t g = 0; g < GPU_GROUPS; g++, results += GPU_LANES)
        if (memcmp(results, ref, GPU_LANES * 4) != 0)
            for (uint32_t i = 0; i < GPU_LANES; i++) bad += results[i] != ref[i];
    return bad;
}

// Wrong results are looked at twice: one that was still on its way to memory is late, not wrong.
static uint64_t check_batch(int slot, const uint32_t ref[64]) {
    const uint64_t first = wrong_words(drv_results(slot), ref);
    if (first == 0) return 0;
    plat_sleep_us(5000);
    const uint64_t bad = wrong_words(drv_results(slot), ref);
    if (bad != first) bootlog("gpu: %llu results were late", (unsigned long long)(first - bad));
    return bad;
}

// 1 when the batch is finished, 0 when the chip does not answer.
static int wait_batch(int slot) {
    const uint64_t t0 = plat_time_us();
    while (!drv_done(slot)) {
        if (plat_time_us() - t0 > TIMEOUT_US) return 0;
        plat_sleep_us(200);
    }
    return 1;
}

static int timed_batch(uint32_t loops, uint32_t seed, uint64_t *us) {
    const uint64_t t0 = plat_time_us();
    if (drv_submit(0, loops, seed)) return 0;
    if (!wait_batch(0)) { bootlog("gpu: no answer to a batch of %u loops", loops); return 0; }
    *us = plat_time_us() - t0;
    return 1;
}

static void *gpu_worker(void *) {
    plat_thread_is_control();
    uint32_t loops = 16, ref[SEEDS][64];
    uint64_t us = 0;
    // A small batch first: does the chip answer, and does it compute like the processor?
    bootlog("gpu: first batch");
    if (!timed_batch(loops, 0, &us)) { s_state = GPU_NOT_STARTED; return 0; }
    gpu_reference(loops, 0, ref[0]);
    uint64_t bad = check_batch(0, ref[0]);
    bootlog("gpu: first batch done in %llu us, %llu wrong results of %u", (unsigned long long)us, (unsigned long long)bad, GPU_GROUPS * GPU_LANES);
    if (bad == (uint64_t)GPU_GROUPS * GPU_LANES) {      // nothing right: our program did not run properly
        bootlog("gpu: results %08x %08x, expected %08x %08x", drv_results(0)[0], drv_results(0)[1], ref[0][0], ref[0][1]);
        s_state = GPU_NOT_STARTED;
        return 0;
    }
    s_errors += bad;
    // Then find how many loops keep the chip busy for about TARGET_US.
    for (int i = 0; i < 3 && s_run; i++) {
        double next = (double)loops * TARGET_US / (double)(us ? us : 1);
        loops = next < 16 ? 16 : next > GPU_MAX_LOOPS ? GPU_MAX_LOOPS : (uint32_t)next;
        if (!timed_batch(loops, 0, &us)) { s_state = GPU_NOT_STARTED; return 0; }
    }
    for (uint32_t s = 0; s < SEEDS; s++) gpu_reference(loops, s, ref[s]);
    bootlog("gpu: %u loops, %llu us per batch", loops, (unsigned long long)us);

    const double flops = (double)GPU_GROUPS * GPU_LANES * loops * FLOPS_PER_LOOP;
    uint32_t seed[GPU_SLOTS], next_seed = 0;
    int in_flight = 0;
    for (; in_flight < GPU_SLOTS && s_run; in_flight++) {
        seed[in_flight] = next_seed++ % SEEDS;
        if (drv_submit(in_flight, loops, seed[in_flight])) { s_state = GPU_NOT_STARTED; return 0; }
    }
    s_state = GPU_RUNNING;
    const uint64_t t_begin = plat_time_us();
    uint64_t t_window = t_begin, in_window = 0;
    for (int slot = 0; s_run; slot = (slot + 1) % GPU_SLOTS) {
        if (!wait_batch(slot)) { bootlog("gpu: the chip stopped answering"); s_state = GPU_HUNG; return 0; }
        bad = check_batch(slot, ref[seed[slot]]);
        if (bad) {
            if (s_errors == 0) bootlog("gpu: wrong results: %llu, in batch %llu", (unsigned long long)bad, (unsigned long long)s_batches + 1);
            s_errors += bad;
        }
        s_batches++;
        in_window++;
        const uint64_t now = plat_time_us();
        s_average = flops * (double)s_batches / (double)(now - t_begin + 1) / 1000.0;
        if (now - t_window >= 1000000u) {
            s_now = flops * (double)in_window / (double)(now - t_window) / 1000.0;
            t_window = now;
            in_window = 0;
        } else if (t_window == t_begin) s_now = s_average.load();       // first second
        seed[slot] = next_seed++ % SEEDS;
        if (drv_submit(slot, loops, seed[slot])) { s_state = GPU_HUNG; return 0; }
    }
    for (int i = 0; i < in_flight; i++)                 // leave the chip idle
        if (!wait_batch(i)) { bootlog("gpu: the chip stopped answering"); s_state = GPU_HUNG; }
    return 0;
}

int gpu_init(void) { return s_available = drv_init() == 0; }
int gpu_available(void) { return s_available; }

void gpu_start(void) {
    if (s_started || !s_available) return;
    s_batches = 0; s_errors = 0; s_now = 0; s_average = 0;
    s_state = GPU_STARTING;
    s_run = 1;
    if (pthread_create(&s_thread, 0, gpu_worker, 0) == 0) s_started = 1;
    else { s_run = 0; s_state = GPU_NOT_STARTED; }
}

void gpu_stop(void) {
    s_run = 0;
    if (s_started) pthread_join(s_thread, 0);
    s_started = 0;
}

GpuState gpu_state(void) { return (GpuState)s_state.load(); }
double gpu_gflops(void) { return s_now.load(); }
double gpu_gflops_average(void) { return s_average.load(); }
uint64_t gpu_batches(void) { return s_batches.load(); }
uint64_t gpu_errors(void) { return s_errors.load(); }
