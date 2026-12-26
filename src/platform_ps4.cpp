#include "platform.h"
#include "video.h"
#include <orbis/SystemService.h>
#include <orbis/libkernel.h>
#include <pthread.h>
#include <signal.h>
#include <stdio.h>
#include <string.h>

extern "C" {
// Exported by libkernel, missing from the toolchain headers.
int sceKernelGetCpuTemperature(int *celsius);
int sceKernelGetSocSensorTemperature(int sensor, int *celsius);
}
// Declared without their arguments in the toolchain headers.
static OrbisPthread self(void) { return ((OrbisPthread (*)(void))scePthreadSelf)(); }
static int set_cores(uint64_t mask) { return ((int (*)(OrbisPthread, uint64_t))scePthreadSetaffinity)(self(), mask); }
static int get_cores(uint64_t *mask) { return ((int (*)(OrbisPthread, uint64_t *))scePthreadGetaffinity)(self(), mask); }

uint64_t plat_time_us(void) { return sceKernelGetProcessTime(); }
void plat_sleep_us(unsigned us) { sceKernelUsleep(us); }

// ---------------------------------------------------------------- sensors
int plat_cpu_temp(int *c) { *c = 0; return sceKernelGetCpuTemperature(c); }
int plat_soc_temp(int *c) { *c = 0; return sceKernelGetSocSensorTemperature(0, c); }

// GoldHEN offers applications a documented call (its public plugin SDK): one system call with a
// command number. Command 0 returns the interface version, command 2 lifts the restrictions
// that ordinary applications run under.
static long hen_call(long command, void *data, bool *failed) {
    long result;
    unsigned char carry;
    // The system recognises its calls by this exact sequence of instructions.
    __asm__ volatile("movq $500, %%rax\n\tmovq %%rcx, %%r10\n\tsyscall\n\tsetc %1" : "=&a"(result), "=&r"(carry)
                     : "D"(command), "S"(data), "d"(0L) : "rcx", "r8", "r9", "r10", "r11", "memory", "cc");
    *failed = carry != 0;
    return result;
}

int plat_request_rights(void) {
    // Without GoldHEN the call does not exist, and the system closes an application that tries:
    // that signal is ignored meanwhile. 12 is its number here, signal.h has another system's.
    const int UNKNOWN_CALL = 12;
    struct sigaction ignore, before;
    memset(&ignore, 0, sizeof(ignore));
    ignore.sa_handler = SIG_IGN;
    if (sigaction(UNKNOWN_CALL, &ignore, &before)) { bootlog("rights: not requested, signal not ignored"); return 0; }
    bool failed = false;
    long version = hen_call(0, 0, &failed);
    sigaction(UNKNOWN_CALL, &before, 0);
    if (failed || version < 0x100 || version > 0xFFFF) { bootlog("rights: no GoldHEN interface (%ld)", version); return 0; }
    static uint8_t previous[256];                    // the call saves the former rights here
    long rc = hen_call(2, previous, &failed);
    bootlog("rights: GoldHEN interface %lx.%02lx, request %s (%ld)", version >> 8, version & 0xFF, failed || rc ? "refused" : "granted", rc);
    return !failed && rc == 0;
}

// ---------------------------------------------------------------- system
int plat_is_pro(void) { return sceKernelIsNeoMode() ? 1 : 0; }

int plat_cpu_freq_mhz(void) {
    long long v = sceKernelGetCpuFrequency();
    if (v > 100000) v /= 1000000;           // value reported in Hz
    return (v >= 500 && v <= 5000) ? (int)v : 0;
}

void plat_fw_string(char *out, size_t n) {
    OrbisKernelSwVersion v;
    memset(&v, 0, sizeof(v));
    if (sceKernelGetSystemSwVersion(&v) == 0 && v.i_version)
        snprintf(out, n, "%x.%02x", (v.i_version >> 24) & 0xFF, (v.i_version >> 16) & 0xFF);
    else
        snprintf(out, n, "?");
}

int plat_system_lang(void) {
    int32_t v = -1;
    if (sceSystemServiceParamGetInt(ORBIS_SYSTEM_SERVICE_PARAM_ID_LANG, &v) != 0) return 0;
    if (v == ORBIS_SYSTEM_PARAM_LANG_FRENCH || v == ORBIS_SYSTEM_PARAM_LANG_FRENCH_CA) return 1;
    if (v == ORBIS_SYSTEM_PARAM_LANG_SPANISH || v == ORBIS_SYSTEM_PARAM_LANG_SPANISH_LA) return 2;
    return 0;
}

// ---------------------------------------------------------------- threads
#define APP_CORES 7                  // the system keeps the eighth core for itself
enum { PRIO_CONTROL = 600, PRIO_LOAD = 767 };   // 256 is the most urgent, 767 the least, 700 the default

int plat_usable_cores(void) {
    static int s_count = 0;
    if (s_count) return s_count;
    uint64_t before = 0;
    int rc = get_cores(&before);
    int n = 0;
    while (n < APP_CORES && set_cores(1ull << n) == 0) n++;
    if (rc == 0 && before) set_cores(before);
    bootlog("cores: %d usable (default mask 0x%llx)", n, (unsigned long long)before);
    return s_count = n > 0 ? n : 6;
}

void plat_thread_is_load(int core) {
    set_cores(1ull << core);
    scePthreadSetprio(self(), PRIO_LOAD);
}

void plat_thread_is_control(void) {
    set_cores((1ull << plat_usable_cores()) - 1);
    scePthreadSetprio(self(), PRIO_CONTROL);
}

// ---------------------------------------------------------------- memory blocks
// The application heap is limited to about 450 MB; the rest of the memory is reached through
// "direct memory", which is what games use for their data.
#define MAX_BLOCKS 256
static struct { void *p; off_t where; size_t bytes; } s_blocks[MAX_BLOCKS];

void *plat_block_alloc(size_t bytes) {
    int i = 0;
    while (i < MAX_BLOCKS && s_blocks[i].p) i++;
    if (i == MAX_BLOCKS) return 0;
    const size_t align = 2 * 1024 * 1024;
    off_t where = 0;
    void *p = 0;
    if (sceKernelAllocateDirectMemory(0, sceKernelGetDirectMemorySize(), bytes, align, 0, &where)) return 0;
    if (sceKernelMapDirectMemory(&p, bytes, 0x03, 0, where, align)) { sceKernelReleaseDirectMemory(where, bytes); return 0; }
    s_blocks[i].p = p; s_blocks[i].where = where; s_blocks[i].bytes = bytes;
    return p;
}

void plat_block_free(void *p, size_t bytes) {
    for (int i = 0; i < MAX_BLOCKS; i++)
        if (p && s_blocks[i].p == p) {
            sceKernelMunmap(p, bytes);
            sceKernelReleaseDirectMemory(s_blocks[i].where, s_blocks[i].bytes);
            s_blocks[i].p = 0;
            return;
        }
}
