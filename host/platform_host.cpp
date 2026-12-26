// PC version of the platform layer, with knobs for the tests.
#include "../src/platform.h"
#include <pthread.h>
#include <sched.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
uint64_t g_clock_offset = 0;            // lets the tests and the preview jump ahead in time
const char *g_fake_fw = "PC";
int g_fake_temp = 61, g_fake_temp_error = 0, g_fake_rights = 0, g_rights_asked = 0, g_fake_lang = 0, g_fake_cores = 3, g_fake_no_blocks = 0;
uint64_t plat_time_us(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return (uint64_t)t.tv_sec * 1000000ull + (uint64_t)t.tv_nsec / 1000 + g_clock_offset; }
void plat_sleep_us(unsigned us) { usleep(us); }
// The sensor's device is hidden from the application sandbox; lifting the restrictions (granted
// rights) makes it reachable, and a fresh read then succeeds.
int plat_sensor_visible(void) { return !g_fake_temp_error || (g_fake_rights && g_rights_asked); }
static int temp(int *c, int v) {
    if (!plat_sensor_visible()) return g_fake_temp_error;
    *c = v;
    return 0;
}
int plat_cpu_temp(int *c) { return temp(c, g_fake_temp); }
int plat_soc_temp(int *c) { return temp(c, g_fake_temp - 4); }
int g_fake_direct = 0;                   // the device file answers even when the library refuses
int plat_direct_temp(int *c) { if (!g_fake_direct) return g_fake_temp_error; *c = g_fake_temp; return 0; }
int plat_request_rights(void) { g_rights_asked++; return g_fake_rights; }
int plat_is_pro(void) { return 0; }
int plat_cpu_freq_mhz(void) { return 1600; }
void plat_fw_string(char *o, size_t n) { snprintf(o, n, "%s", g_fake_fw); }
int plat_system_lang(void) { return g_fake_lang; }
int plat_usable_cores(void) { return g_fake_cores; }
// Same rule as on the console when the process runs under the real-time policy.
static void priority(int value) {
    if (sched_getscheduler(0) != SCHED_FIFO) return;
    struct sched_param p;
    memset(&p, 0, sizeof(p));
    p.sched_priority = value;
    pthread_setschedparam(pthread_self(), SCHED_FIFO, &p);
}
void plat_thread_is_load(int) { priority(1); }
void plat_thread_is_control(void) { priority(20); }
void *plat_block_alloc(size_t bytes) { return g_fake_no_blocks ? 0 : malloc(bytes); }
void plat_block_free(void *p, size_t) { free(p); }
