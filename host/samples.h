// Invented consoles and results, for the layout test and the pictures of the README.
#pragma once
#include "../src/canvas.h"
#include "../src/ui.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

static inline void shot(const char *path) {                // saves what is on the canvas
    FILE *f = fopen(path, "wb");
    if (!f) return;
    fprintf(f, "P6\n%d %d\n255\n", CANVAS_W, CANVAS_H);
    static uint8_t row[CANVAS_W * 3];
    for (int y = 0; y < CANVAS_H; y++) {
        for (int x = 0; x < CANVAS_W; x++) {
            const uint32_t p = g_canvas[y * CANVAS_W + x];
            row[x * 3] = (uint8_t)(p >> 16); row[x * 3 + 1] = (uint8_t)(p >> 8); row[x * 3 + 2] = (uint8_t)p;
        }
        fwrite(row, 1, sizeof(row), f);
    }
    fclose(f);
}

// Lets whatever moves come to rest.
static inline void rest(const AppState &s) { for (int i = 0; i < 60; i++) ui_animate(s, (uint64_t)i * 33000); }

// A test of this kind, `elapsed_s` seconds after its start, on a console that settles at `plateau`.
static inline AppState sample(Kind kind, int minutes, int elapsed_s, double plateau) {
    AppState s;
    memset(&s, 0, sizeof(s));
    s.kind = kind; s.sel = kind; s.minutes = minutes; s.limit_c = 85; s.temp_ok = 1; s.gpu_ready = 1; s.cores = 7; s.freq = 1600; s.result = RES_NONE; s.report = "";
    for (int i = 0; i < DURATION_COUNT; i++) if (kDurations[i] == minutes) s.dur_idx = i;
    snprintf(s.fw, sizeof(s.fw), "14.02");
    snprintf(s.temp_detail, sizeof(s.temp_detail), "CPU 0x80020002, SoC 0x80020002, ICC 0x80020002");
    s.use_cpu = kind_wants(kind, K_CPU); s.use_gpu = kind_wants(kind, K_GPU); s.use_ram = kind_wants(kind, K_RAM);
    s.t_start = 1000000; s.t_end = s.t_start + minutes * 60000000ull; s.elapsed_s = elapsed_s;
    s.hist_n = HIST_MAX * elapsed_s / (minutes * 60); if (s.hist_n > HIST_MAX) s.hist_n = HIST_MAX;
    s.temp_now = 46;
    for (int i = 0; i < s.hist_n; i++) {
        const double t = i * minutes * 60.0 / HIST_MAX;
        s.hist[i] = (uint8_t)(s.temp_now = (int)(plateau - (plateau - 46) * (0.45 * exp(-t / 22) + 0.55 * exp(-t / 120)) + 0.6 * sin(t * 0.021) + 0.5 * sin(t * 0.06 + 1)));
        if (s.temp_now > s.temp_max) s.temp_max = s.temp_now;
    }
    if (!s.temp_max) s.temp_max = s.temp_now;
    snprintf(s.timer, sizeof(s.timer), "%02d:%02d", elapsed_s / 60, elapsed_s % 60);
    s.gpu = s.use_gpu ? GPU_RUNNING : GPU_OFF;
    if (s.use_cpu) { s.fig.cpu_it = 4188ull * elapsed_s; s.fig.cpu_threads = s.use_ram ? 6 : 7; }
    if (s.use_gpu) { s.fig.gpu_batches = 87ull * elapsed_s; s.fig.gflops = 1550; }
    if (s.use_ram) { s.fig.ram_mb = 322ull * elapsed_s; s.fig.ram_block_mb = 4096; }
    return s;
}
