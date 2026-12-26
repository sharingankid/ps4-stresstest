// Stand-in for the graphics chip: computes what src/burn.s would, and can misbehave on demand.
#include "../src/gpu.h"
#include "../src/gpudrv.h"
#include "../src/platform.h"
#include <stdlib.h>
#include <string.h>
double g_gpu_speed = 1700;    // GFLOPS, about what a fat or a Slim should reach
int g_gpu_missing = 0;        // the driver cannot be used at all
int g_gpu_refuse = 0;         // batches are refused
int g_gpu_garbage = 0;        // the program does not run properly
int g_gpu_flip_batch = 0;     // one wrong bit in this batch
int g_gpu_hang_batch = 0;     // this batch never finishes
int g_gpu_late_batch = 0;     // one result of this batch reaches memory 2 ms after the signal
int g_gpu_submitted = 0;
static uint32_t *s_out[GPU_SLOTS];
static uint64_t s_ready[GPU_SLOTS], s_free = 0;      // one batch at a time, in order, like the chip
static int s_late[GPU_SLOTS];
int drv_init(void) { for (auto &o : s_out) if (!o) o = (uint32_t *)calloc(GPU_GROUPS * GPU_LANES, 4); return g_gpu_missing ? -1 : 0; }
int drv_submit(int slot, uint32_t loops, uint32_t seed) {
    if (g_gpu_refuse) return -5;
    const int n = ++g_gpu_submitted;
    uint32_t ref[64];
    gpu_reference(loops, seed, ref);
    for (uint32_t g = 0; g < GPU_GROUPS; g++) memcpy(s_out[slot] + g * GPU_LANES, ref, sizeof(ref));
    if (g_gpu_garbage) memset(s_out[slot], 0, GPU_GROUPS * GPU_LANES * 4);
    if (n == g_gpu_flip_batch) s_out[slot][12345] ^= 1u << 7;
    s_late[slot] = n == g_gpu_late_batch;
    if (s_late[slot]) s_out[slot][777] ^= 1u;
    const uint64_t now = plat_time_us(), start = s_free > now ? s_free : now;
    s_free = start + (uint64_t)((double)GPU_GROUPS * GPU_LANES * loops * 256.0 / (g_gpu_speed * 1000.0));
    s_ready[slot] = n == g_gpu_hang_batch ? ~0ull : s_free;
    return 0;
}
int drv_done(int slot) { return plat_time_us() >= s_ready[slot]; }
const uint32_t *drv_results(int slot) {
    if (s_late[slot] && plat_time_us() >= s_ready[slot] + 2000) { s_out[slot][777] ^= 1u; s_late[slot] = 0; }
    return s_out[slot];
}
