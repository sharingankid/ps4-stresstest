#include "video.h"
#include <pthread.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#define KEEP 24
#define WIDTH 160
#ifndef LOG_DIRS
#define LOG_DIRS {"/mnt/usb0", "/mnt/usb1", "/data", 0}
#endif
static char s_lines[KEEP][WIDTH];
static int s_total = 0;
static FILE *s_file = 0;
static char s_path[128] = "";
static pthread_mutex_t s_lock = PTHREAD_MUTEX_INITIALIZER;

int bootlog_count(void) { return s_total < KEEP ? s_total : KEEP; }
const char *bootlog_line(int i) { return s_lines[(s_total - bootlog_count() + i) % KEEP]; }
const char *bootlog_path(void) { return s_path; }

static void open_file(void) {
    static const char *const dirs[] = LOG_DIRS;
    for (int i = 0; dirs[i] && !s_file; i++) {
        snprintf(s_path, sizeof(s_path), "%s/fournaise", dirs[i]);
        mkdir(s_path, 0777);
        snprintf(s_path, sizeof(s_path), "%s/fournaise/boot.log", dirs[i]);
        s_file = fopen(s_path, "w");
    }
    if (!s_file) { s_path[0] = 0; return; }
    // Lines written before the file could be opened are not lost.
    for (int i = 0; i < bootlog_count() - 1; i++) fprintf(s_file, "%s\n", bootlog_line(i));
}

void bootlog(const char *fmt, ...) {
    char line[WIDTH];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(line, sizeof(line), fmt, ap);
    va_end(ap);
    pthread_mutex_lock(&s_lock);
    memcpy(s_lines[s_total % KEEP], line, sizeof(line));
    s_total++;
    printf("[fournaise] %s\n", line);
    if (!s_file) open_file();
    if (s_file) { fprintf(s_file, "%s\n", line); fflush(s_file); fsync(fileno(s_file)); }
    pthread_mutex_unlock(&s_lock);
}
