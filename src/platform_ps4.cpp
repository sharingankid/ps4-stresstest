#include "platform.h"
#include "hen.h"
#include "video.h"
#include <orbis/SystemService.h>
#include <errno.h>
#include <fcntl.h>
#include <orbis/libkernel.h>
#include <pthread.h>
#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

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
// Some descriptions of these functions give a 64-bit result: leave room for it.
int plat_cpu_temp(int *c) { int v[2] = {0, 0}; const int rc = sceKernelGetCpuTemperature(v); *c = v[0]; return rc; }
int plat_soc_temp(int *c) { int v[2] = {0, 0}; const int rc = sceKernelGetSocSensorTemperature(0, v); *c = v[0]; return rc; }

#define SENSOR_FILE "/dev/icc_thermal"
#define SENSOR_READ 0x40019003ul          // the driver returns one byte, nothing is sent to it

int plat_sensor_visible(void) {
    const int fd = sceKernelOpen(SENSOR_FILE, O_RDONLY, 0);
    bootlog("sensor: %s, 0x%x", fd >= 0 ? "visible" : "hidden", fd);
    if (fd >= 0) sceKernelClose(fd);
    return fd >= 0;
}

int plat_direct_temp(int *c) {
    static int s_fd = -1;
    *c = 0;
    if (s_fd < 0) s_fd = sceKernelOpen(SENSOR_FILE, O_RDONLY, 0);
    if (s_fd < 0) return s_fd;
    uint8_t answer[16] = {0};
    const int rc = ioctl(s_fd, SENSOR_READ, answer);
    *c = answer[0];
    return rc ? errno : 0;
}

// GoldHEN offers applications a documented call (its public plugin SDK): one system call with a
// command number. Command 0 returns the interface version, command 2 lifts the restrictions
// that ordinary applications run under.
static long hen_call(long command, void *data, int *carry_out) {
    long result;
    int carry;
    register long r10 __asm__("r10") = 0;              // the call takes no fourth argument
    __asm__ volatile("syscall" : "=a"(result), "=@ccc"(carry)
                     : "a"(500L), "D"(command), "S"(data), "d"(0L), "r"(r10)
                     : "rcx", "r8", "r9", "r11", "memory", "cc");
    *carry_out = carry;
    return result;
}

int plat_request_rights(void) {
    // Without GoldHEN the call does not exist, and the system closes an application that tries:
    // that signal is ignored meanwhile. 12 is its number here, signal.h has another system's.
    const int UNKNOWN_CALL = 12;                      // SIGSYS: a console without the call raises it
    struct sigaction ignore, before;
    memset(&ignore, 0, sizeof(ignore));
    ignore.sa_handler = SIG_IGN;
    const int masked = sigaction(UNKNOWN_CALL, &ignore, &before) == 0;
    int carry = 0;
    const long version = hen_call(0, 0, &carry);
    if (!hen_interface_present(version)) {
        if (masked) sigaction(UNKNOWN_CALL, &before, 0);
        bootlog("rights: no loader interface (value %ld, carry %d)", version, carry);
        return 0;
    }
    // The loader answered. Ask it to lift the restrictions: this raises our rights AND moves us
    // out of the application sandbox, so the temperature device becomes reachable.
    static uint8_t previous[256];                     // the call saves the former rights here
    const int before_uid = (int)getuid();
    const long rc = hen_call(2, previous, &carry);
    if (masked) sigaction(UNKNOWN_CALL, &before, 0);
    const int granted = !carry && rc == 0;
    bootlog("rights: loader %lx.%02lx, jailbreak %s (rc %ld), user %d to %d", version >> 8, version & 0xFF,
            granted ? "granted" : "refused", rc, before_uid, (int)getuid());
    return granted;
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
