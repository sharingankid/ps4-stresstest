#include "../src/platform.h"
#include <time.h>
#include <unistd.h>
#include <stdio.h>
int g_fake_temp = 61;
uint64_t plat_time_us(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return (uint64_t)t.tv_sec * 1000000ull + t.tv_nsec / 1000; }
void plat_sleep_us(unsigned us) { usleep(us); }
int plat_cpu_temp(int *c) { *c = g_fake_temp; return 0; }
int plat_soc_temp(int *c) { *c = g_fake_temp - 4; return 0; }
int plat_is_pro(void) { return 0; }
int plat_cpu_freq_mhz(void) { return 1600; }
void plat_fw_string(char *o, size_t n) { snprintf(o, n, "PC"); }
int g_fake_lang = 0;
int plat_system_lang(void) { return g_fake_lang; }
