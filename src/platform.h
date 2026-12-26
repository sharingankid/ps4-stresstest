// Fournaise - thin platform layer so the logic can be compiled and tested on a PC.
#pragma once
#include <stddef.h>
#include <stdint.h>

uint64_t plat_time_us(void);
void     plat_sleep_us(unsigned us);

// Temperatures in degrees Celsius. Return 0 on success, otherwise the system's error code.
int      plat_cpu_temp(int *celsius);
int      plat_soc_temp(int *celsius);
int      plat_direct_temp(int *celsius);    // straight from the sensor's device file
// The system hides that file from ordinary applications.
int      plat_sensor_visible(void);         // 1 when it can be opened
int      plat_request_rights(void);         // asks the homebrew loader, 1 if granted

int      plat_is_pro(void);                 // 1 when running in PS4 Pro mode
int      plat_cpu_freq_mhz(void);           // 0 if unknown
void     plat_fw_string(char *out, size_t n);
int      plat_system_lang(void);            // 0 English, 1 French, 2 Spanish

// Threads. The console never takes a core back from a busy thread of the same priority, so
// every load thread runs at the lowest priority, on a core of its own, and the threads that
// drive the screen and the GPU run above them.
int      plat_usable_cores(void);
void     plat_thread_is_load(int core);     // called by a load thread, on itself
void     plat_thread_is_control(void);      // called by a thread that must always get its turn

// Large blocks for the memory test, taken outside the small application heap.
void    *plat_block_alloc(size_t bytes);
void     plat_block_free(void *block, size_t bytes);
