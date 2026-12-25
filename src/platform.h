// Fournaise - thin platform layer so the logic can be compiled and tested on a PC.
#pragma once
#include <stdint.h>
#include <stddef.h>
uint64_t plat_time_us(void);
void     plat_sleep_us(unsigned us);
// Temperatures in degrees Celsius. Return 0 on success, non-zero if unavailable.
int      plat_cpu_temp(int *celsius);
int      plat_soc_temp(int *celsius);
int      plat_is_pro(void);                 // 1 on PS4 Pro hardware
int      plat_cpu_freq_mhz(void);           // 0 if unknown
void     plat_fw_string(char *out, size_t n);
int      plat_system_lang(void);            // 0 English, 1 French, 2 Spanish
