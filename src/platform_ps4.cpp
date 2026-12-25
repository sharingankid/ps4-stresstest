#include "platform.h"
#include <orbis/libkernel.h>
#include <orbis/SystemService.h>
#include <stdio.h>
#include <string.h>

extern "C" {
// Exported by libkernel; not declared in the toolchain headers.
int sceKernelGetCpuTemperature(int *celsius);
int sceKernelGetSocSensorTemperature(int sensor, int *celsius);
}

uint64_t plat_time_us(void) { return sceKernelGetProcessTime(); }
void plat_sleep_us(unsigned us) { sceKernelUsleep(us); }
int plat_cpu_temp(int *c) { return sceKernelGetCpuTemperature(c) == 0 ? 0 : 1; }
int plat_soc_temp(int *c) { return sceKernelGetSocSensorTemperature(0, c) == 0 ? 0 : 1; }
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
