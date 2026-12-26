// Runs compute batches through the console's own graphics driver, the one every game uses.
// No OpenGL library and no system shader is involved: the program is ours (src/burn.s).
#include "gpudrv.h"
#include "burn_shader.h"
#include "video.h"
#include <immintrin.h>
#include <orbis/libkernel.h>
#include <string.h>

extern "C" {
int32_t  sceGnmSubmitCommandBuffers(uint32_t count, void **draw, uint32_t *draw_bytes, void **constant, uint32_t *constant_bytes);
int32_t  sceGnmSubmitDone(void);
uint32_t sceGnmDispatchInitDefaultHardwareState(uint32_t *cmd, uint32_t dwords);
}

enum { MEM_CPU_CACHED = 0, MEM_GPU_FAST = 3, CPU_AND_GPU_RW = 0x33 };
#define COMMAND_DWORDS 1024u
#define RESULT_BYTES (GPU_GROUPS * GPU_LANES * 4u)

// Command packets and compute registers of the graphics chip (offsets in the shader block).
enum { OP_NOP = 0x10, OP_DISPATCH_DIRECT = 0x15, OP_EVENT_WRITE = 0x46, OP_EVENT_WRITE_EOP = 0x47, OP_SET_SH_REG = 0x76 };
enum { REG_START_X = 0x204, REG_NUM_THREAD_X = 0x207, REG_PGM_LO = 0x20C, REG_PGM_RSRC1 = 0x212, REG_TMPRING = 0x218, REG_USER_DATA_0 = 0x240 };

static struct { uint32_t *cmd; uint32_t *results; volatile uint64_t *fence; uint64_t expected; } s_slot[GPU_SLOTS];
static uint32_t *s_program = 0;
static uint64_t s_sequence = 0;

static void *gpu_memory(size_t bytes, int type) {
    const size_t align = 64 * 1024;
    bytes = (bytes + align - 1) / align * align;
    off_t where = 0;
    void *p = 0;
    int rc = sceKernelAllocateDirectMemory(0, sceKernelGetDirectMemorySize(), bytes, align, type, &where);
    if (rc) { bootlog("gpu: no direct memory, 0x%x", rc); return 0; }
    rc = sceKernelMapDirectMemory(&p, bytes, CPU_AND_GPU_RW, 0, where, align);
    if (rc) { bootlog("gpu: mapping refused, 0x%x", rc); return 0; }
    return p;
}

int drv_init(void) {
    s_program = (uint32_t *)gpu_memory(sizeof(burn_shader) + 1024, MEM_GPU_FAST);
    if (!s_program) return -1;
    memset(s_program, 0, sizeof(burn_shader) + 1024);
    memcpy(s_program, burn_shader, sizeof(burn_shader));
    uint8_t *fences = (uint8_t *)gpu_memory(4096, MEM_CPU_CACHED);
    if (!fences) return -1;
    memset(fences, 0, 4096);
    for (int i = 0; i < GPU_SLOTS; i++) {
        s_slot[i].cmd = (uint32_t *)gpu_memory(COMMAND_DWORDS * 4, MEM_CPU_CACHED);
        s_slot[i].results = (uint32_t *)gpu_memory(RESULT_BYTES, MEM_CPU_CACHED);
        if (!s_slot[i].cmd || !s_slot[i].results) return -1;
        memset(s_slot[i].results, 0, RESULT_BYTES);
        s_slot[i].fence = (volatile uint64_t *)(fences + 256 * i);   // one cache line each
    }
    _mm_sfence();
    bootlog("gpu: ready, program at %p", (void *)s_program);
    return 0;
}

static inline uint32_t packet(uint32_t op, uint32_t body, bool compute) {
    return 0xC0000000u | ((body - 1) << 16) | (op << 8) | (compute ? 2u : 0u);
}

static uint32_t *set_regs(uint32_t *c, uint32_t first, const uint32_t *values, uint32_t n) {
    *c++ = packet(OP_SET_SH_REG, n + 1, true);
    *c++ = first;
    for (uint32_t i = 0; i < n; i++) *c++ = values[i];
    return c;
}

int drv_submit(int slot, uint32_t loops, uint32_t seed) {
    auto &s = s_slot[slot];
    uint32_t *c = s.cmd;
    // The driver itself writes the default compute state, so that it is right for this console
    // (the Pro has twice as many shader engines).
    uint32_t used = sceGnmDispatchInitDefaultHardwareState(c, 256);
    if (used == 0 || used > 256) { bootlog("gpu: default state refused (%u)", used); return -1; }
    c += used;

    const uint64_t program = (uint64_t)(uintptr_t)s_program, results = (uint64_t)(uintptr_t)s.results;
    const uint32_t pgm[2] = {(uint32_t)(program >> 8), (uint32_t)(program >> 40)};
    const uint32_t rsrc[2] = {
        (24 / 4 - 1)            // vector registers, by 4
            | (16 / 8 - 1) << 6 // scalar registers, by 8
            | 0xC0u << 12       // round to nearest, flush tiny single-precision numbers
            | 1u << 21,         // clamp mode used by graphics programs
        6u << 1                 // six values handed over in s0-s5
            | 1u << 7};         // then the group number in s6
    const uint32_t threads[3] = {GPU_LANES, 1, 1}, start[3] = {0, 0, 0}, no_scratch = 0;
    const uint32_t user[6] = {
        (uint32_t)results, (uint32_t)(results >> 32) & 0xFFFF, RESULT_BYTES,       // raw buffer: address, size
        4u | 5u << 3 | 6u << 6 | 7u << 9 | 4u << 12 | 4u << 15,                      // 32-bit unsigned elements
        loops, seed};
    c = set_regs(c, REG_PGM_LO, pgm, 2);
    c = set_regs(c, REG_PGM_RSRC1, rsrc, 2);
    c = set_regs(c, REG_TMPRING, &no_scratch, 1);
    c = set_regs(c, REG_NUM_THREAD_X, threads, 3);
    c = set_regs(c, REG_START_X, start, 3);
    c = set_regs(c, REG_USER_DATA_0, user, 6);
    *c++ = packet(OP_DISPATCH_DIRECT, 4, true);
    *c++ = GPU_GROUPS; *c++ = 1; *c++ = 1;
    *c++ = 1u | 1u << 2;                          // run the program, starting from group 0
    *c++ = packet(OP_EVENT_WRITE, 1, false);
    *c++ = 7u | 4u << 8;                          // wait until every compute group has finished
    // End of batch: write the chip's caches back to memory, then our sequence number. This chip
    // generation can write the number before the caches are flushed; the open source drivers
    // send the event twice for that reason, so do we (the first number is one too low).
    s.expected = ++s_sequence;
    const uint64_t fence = (uint64_t)(uintptr_t)s.fence;
    for (uint64_t value = s.expected - 1; value <= s.expected; value++) {
        *c++ = packet(OP_EVENT_WRITE_EOP, 5, false);
        *c++ = 0x14u | 5u << 8 | 1u << 16 | 1u << 17;
        *c++ = (uint32_t)fence;
        *c++ = ((uint32_t)(fence >> 32) & 0xFFFF) | 2u << 29;
        *c++ = (uint32_t)value;
        *c++ = (uint32_t)(value >> 32);
    }
    uint32_t pad = (8 - (uint32_t)(c - s.cmd) % 8) % 8;           // whole groups of 8 words
    if (pad == 1) pad = 9;
    if (pad) { *c++ = packet(OP_NOP, pad - 1, false); while (--pad) *c++ = 0; }
    _mm_mfence();

    void *draw[1] = {s.cmd}, *constant[1] = {0};
    uint32_t draw_bytes[1] = {(uint32_t)(c - s.cmd) * 4}, constant_bytes[1] = {0};
    int32_t rc = sceGnmSubmitCommandBuffers(1, draw, draw_bytes, constant, constant_bytes);
    // Tells the system that a "frame" is complete. It has to hear it regularly, as from a game
    // running at 30 images per second; more often would only leave the chip waiting.
    static uint64_t last_done = 0;
    const uint64_t now = sceKernelGetProcessTime();
    if (now - last_done >= 33000) { sceGnmSubmitDone(); last_done = now; }
    if (rc) bootlog("gpu: batch refused, 0x%x", rc);
    return rc;
}

int drv_done(int slot) { return *s_slot[slot].fence == s_slot[slot].expected; }
const uint32_t *drv_results(int slot) { return s_slot[slot].results; }
