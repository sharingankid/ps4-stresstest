#include "report.h"
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <sys/stat.h>

static FILE *g_f = 0;
static char g_path[256] = "";

int report_open(const char *const *dirs, const char *model) {
    report_close();
    time_t now = time(0);
    struct tm tmv;
    memset(&tmv, 0, sizeof(tmv));
    localtime_r(&now, &tmv);
    for (int i = 0; dirs[i]; i++) {
        char dir[200];
        snprintf(dir, sizeof(dir), "%s/fournaise", dirs[i]);
        mkdir(dir, 0777);
        snprintf(g_path, sizeof(g_path), "%s/fournaise_%s_%04d%02d%02d_%02d%02d%02d.txt", dir, model,
                 tmv.tm_year + 1900, tmv.tm_mon + 1, tmv.tm_mday, tmv.tm_hour, tmv.tm_min, tmv.tm_sec);
        g_f = fopen(g_path, "w");
        if (g_f) return 1;
    }
    g_path[0] = 0;
    return 0;
}

void report_line(const char *fmt, ...) {
    if (!g_f) return;
    va_list ap;
    va_start(ap, fmt);
    vfprintf(g_f, fmt, ap);
    va_end(ap);
    fputc('\n', g_f);
    fflush(g_f);
    fsync(fileno(g_f));   // the console may power off from heat: keep what we have
}

const char *report_path(void) { return g_path; }
void report_close(void) { if (g_f) { fclose(g_f); g_f = 0; } }
