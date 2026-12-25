#include "app.h"
#include "canvas.h"
#include "lang.h"
#include "platform.h"
#include "profile.h"
#include "report.h"
#include "stress.h"
#include <stdio.h>
#include <string.h>

enum Screen { SCR_MENU, SCR_RUN, SCR_RESULT };
enum Kind { K_FULL, K_CPU, K_GPU, K_RAM, K_COUNT };
enum Status { ST_PASS, ST_FAIL, ST_ABORT };

static const int kKindStr[K_COUNT] = {S_K_FULL, S_K_CPU, S_K_GPU, S_K_RAM};
#define KIND_NAME(k) T(kKindStr[k])
static const int kDurations[] = {5, 15, 30, 60};
#define HIST_MAX 600

static const Color C_PANEL = {12, 12, 18, 215}, C_TEXT = {235, 235, 240, 255}, C_DIM = {160, 165, 175, 255},
                   C_ACCENT = {255, 138, 30, 255}, C_OK = {70, 210, 110, 255}, C_BAD = {240, 70, 60, 255},
                   C_WARN = {250, 205, 60, 255}, C_BAR = {50, 52, 62, 255};

static struct {
    Screen scr;
    int sel, dur_idx, limit_c;
    const char *const *dirs;
    // run state
    Kind kind;
    uint64_t t_start, t_last_sample, t_last_log, t_last_draw, t_end;
    int temp_now, temp_max, temp_ok, over_count;
    uint8_t hist[HIST_MAX];
    int hist_n;
    uint64_t hist_period_us, t_last_hist;
    float fps_min, fps_last;
    int layers_max;
    int use_cpu, use_gpu, use_ram;
    // result
    Status status;
    int reason_id;
    uint64_t r_cpu_it, r_cpu_err, r_ram_mb, r_ram_err, r_ram_pass, r_elapsed_s;
    size_t r_ram_alloc;
    char fw[32];
    int is_pro, freq;
} A;

static int read_temp(int *out) {
    int c = 0, s = 0, okc = plat_cpu_temp(&c) == 0, oks = plat_soc_temp(&s) == 0;
    if (okc && (c < 1 || c > 150)) okc = 0;      // ignore nonsense readings
    if (oks && (s < 1 || s > 150)) oks = 0;
    if (!okc && !oks) return 0;
    *out = okc && oks ? (c > s ? c : s) : (okc ? c : s);
    return 1;
}

void app_init(const char *const *dirs) {
    memset(&A, 0, sizeof(A));
    A.scr = SCR_MENU;
    A.dur_idx = 1;
    A.limit_c = DEFAULT_LIMIT_C;
    A.dirs = dirs;
    plat_fw_string(A.fw, sizeof(A.fw));
    A.is_pro = plat_is_pro();
    A.freq = plat_cpu_freq_mhz();
    A.temp_ok = read_temp(&A.temp_now);
    lang_set(plat_system_lang());
}

static void start_test(const AppIn *in) {
    A.kind = (Kind)A.sel;
    A.use_cpu = A.kind == K_FULL || A.kind == K_CPU;
    A.use_gpu = (A.kind == K_FULL || A.kind == K_GPU) && in->gpu_ok;
    A.use_ram = A.kind == K_FULL || A.kind == K_RAM;
    A.t_start = plat_time_us();
    A.t_end = A.t_start + (uint64_t)kDurations[A.dur_idx] * 60ull * 1000000ull;
    A.t_last_sample = A.t_last_log = A.t_last_hist = 0;
    A.hist_n = 0;
    A.hist_period_us = (uint64_t)kDurations[A.dur_idx] * 60ull * 1000000ull / HIST_MAX;
    A.temp_max = 0; A.over_count = 0;
    A.fps_min = 0; A.layers_max = 0;
    A.reason_id = -1;
    stress_reset_counters();
    report_open(A.dirs, MODEL_NAME);
    report_line("Fournaise %s - PS4 %s - %s %s - %s", APP_VERSION, MODEL_NAME, T(S_SYSTEM), A.fw, T(A.is_pro ? S_LOG_PRO : S_LOG_STD));
    report_line(T(S_LOG_TEST), KIND_NAME(A.kind), kDurations[A.dur_idx], A.limit_c);
    if ((A.kind == K_FULL || A.kind == K_GPU) && !in->gpu_ok) report_line("%s", T(S_LOG_NO_GPU));
    report_line("%s", T(S_LOG_COLUMNS));
    // Leave one core to the render thread when the GPU is loaded too.
    if (A.use_cpu) cpu_start(A.use_gpu ? CPU_THREADS - 1 : CPU_THREADS);
    if (A.use_ram) ram_start(RAM_TARGET_MB);
    A.scr = SCR_RUN;
}

static void finish(Status st, int reason_id) {
    A.r_cpu_it = cpu_iterations(); A.r_cpu_err = cpu_errors();
    A.r_ram_mb = ram_tested_mb(); A.r_ram_err = ram_errors(); A.r_ram_pass = ram_passes();
    A.r_ram_alloc = ram_allocated_mb();
    cpu_stop(); ram_stop();
    A.r_elapsed_s = (plat_time_us() - A.t_start) / 1000000ull;
    A.status = st;
    A.reason_id = reason_id;
    report_line(T(S_LOG_RESULT), T(st == ST_PASS ? S_PASS : st == ST_FAIL ? S_FAIL : S_ABORT), T(reason_id));
    report_line(T(S_LOG_SUMMARY), (unsigned long long)A.r_elapsed_s, A.temp_max, (unsigned long long)A.r_cpu_it,
                (unsigned long long)A.r_cpu_err, (unsigned long long)A.r_ram_mb, (unsigned long long)A.r_ram_err);
    report_close();
    A.scr = SCR_RESULT;
}

// ------------------------------------------------------------------ drawing
static void draw_graph(int x, int y, int w, int h) {
    canvas_rect(x, y, w, h, C_PANEL);
    canvas_text(x + 14, y + 8, 0, C_DIM, T(S_GRAPH_TITLE));
    const int gx = x + 50, gy = y + 40, gw = w - 64, gh = h - 54, lo = 30, hi = 100;
    for (int t = 40; t <= 100; t += 20) {
        int py = gy + gh - (t - lo) * gh / (hi - lo);
        char b[8]; snprintf(b, sizeof(b), "%d", t);
        canvas_text(x + 10, py - 12, 0, C_DIM, b);
        canvas_rect(gx, py, gw, 1, C_BAR);
    }
    int ly = gy + gh - (A.limit_c - lo) * gh / (hi - lo);
    if (ly >= gy && ly <= gy + gh) canvas_rect(gx, ly, gw, 2, C_BAD);
    for (int i = 1; i < A.hist_n; i++) {
        int t0 = A.hist[i - 1], t1 = A.hist[i];
        if (t0 < lo) t0 = lo; if (t0 > hi) t0 = hi;
        if (t1 < lo) t1 = lo; if (t1 > hi) t1 = hi;
        canvas_line(gx + (i - 1) * gw / HIST_MAX, gy + gh - (t0 - lo) * gh / (hi - lo),
                    gx + i * gw / HIST_MAX, gy + gh - (t1 - lo) * gh / (hi - lo), 3, C_ACCENT);
    }
}

static void line_kv(int x, int *y, int kw, const char *k, const char *v, Color vc) {
    canvas_text(x, *y, 0, C_DIM, k);
    canvas_text(x + kw, *y, 0, vc, v);
    *y += 32;
}

static void draw_menu(const AppIn *in) {
    char b[240], b2[64];
    canvas_rect(40, 50, 1200, 620, C_PANEL);
    canvas_rect(40, 50, 1200, 6, C_ACCENT);
    canvas_text(80, 76, 1, C_ACCENT, "FOURNAISE");
    snprintf(b, sizeof(b), T(S_SUBTITLE), MODEL_NAME, APP_VERSION);
    canvas_text(360, 98, 0, C_TEXT, b);
    canvas_text(1200 - canvas_text_width(0, T(S_LANG_NAME)), 98, 0, C_ACCENT, T(S_LANG_NAME));
    if (A.temp_ok) snprintf(b2, sizeof(b2), "%d \xC2\xB0""C", A.temp_now); else snprintf(b2, sizeof(b2), "%s", T(S_TEMP_UNREAD));
    snprintf(b, sizeof(b), "%s %s   |   CPU %d MHz   |   %s   |   %s", T(S_SYSTEM), A.fw, A.freq, b2, T(in->gpu_ok ? S_GPU_READY : S_GPU_OFF));
    canvas_text(80, 150, 0, C_DIM, b);
    int y = 190;
    if (A.is_pro != MODEL_EXPECT_PRO) { canvas_text(80, y, 0, C_WARN, T(A.is_pro ? S_WARN_IS_PRO : S_WARN_NOT_PRO)); y += 30; }
    if (!A.temp_ok) { canvas_text(80, y, 0, C_WARN, T(S_WARN_NO_TEMP)); y += 30; }
    y = 262;
    for (int i = 0; i < K_COUNT; i++, y += 52) {
        if (i == A.sel) { canvas_rect(70, y - 8, 1140, 44, C_BAR); canvas_rect(70, y - 8, 8, 44, C_ACCENT); }
        canvas_text(100, y, 0, i == A.sel ? C_TEXT : C_DIM, KIND_NAME(i));
        if ((i == K_FULL || i == K_GPU) && !in->gpu_ok) canvas_text(760, y, 0, C_WARN, T(S_NO_GPU_LOAD));
    }
    y += 16;
    snprintf(b, sizeof(b), T(S_DURATION), kDurations[A.dur_idx]);
    canvas_text(100, y, 0, C_TEXT, b);
    snprintf(b, sizeof(b), T(S_LIMIT), A.limit_c);
    canvas_text(600, y, 0, C_TEXT, b);
    canvas_text(80, 626, 0, C_DIM, T(S_MENU_HINT));
}

static void draw_run(const AppIn *in, uint64_t now) {
    char b[160];
    const int kw = 240;
    uint64_t el = (now - A.t_start) / 1000000ull, tot = (A.t_end - A.t_start) / 1000000ull;
    canvas_rect(40, 40, 640, 640, C_PANEL);
    canvas_rect(40, 40, 640, 6, C_ACCENT);
    canvas_text(64, 62, 0, C_ACCENT, "FOURNAISE  -  PS4 " MODEL_NAME);
    canvas_text(64, 96, 0, C_TEXT, KIND_NAME(A.kind));
    snprintf(b, sizeof(b), "%02llu:%02llu", (unsigned long long)(el / 60), (unsigned long long)(el % 60));
    int ex = canvas_text(64, 140, 1, C_TEXT, b);
    snprintf(b, sizeof(b), "/ %02llu:%02llu", (unsigned long long)(tot / 60), (unsigned long long)(tot % 60));
    canvas_text(ex + 16, 164, 0, C_DIM, b);
    canvas_rect(64, 206, 592, 14, C_BAR);
    canvas_rect(64, 206, (int)(592 * (tot ? (double)el / tot : 0)), 14, C_ACCENT);
    int y = 246;
    if (A.temp_ok) {
        snprintf(b, sizeof(b), T(S_TEMP_LINE), A.temp_now, A.temp_max, A.limit_c);
        line_kv(64, &y, kw, T(S_TEMPERATURE), b, A.temp_now >= A.limit_c - 5 ? C_WARN : C_TEXT);
    } else line_kv(64, &y, kw, T(S_TEMPERATURE), T(S_UNREADABLE), C_WARN);
    y += 10;
    if (A.use_gpu) {
        snprintf(b, sizeof(b), T(S_FPS), in->fps);
        line_kv(64, &y, kw, T(S_DISPLAY), b, C_TEXT);
        snprintf(b, sizeof(b), T(S_LAYERS), in->gpu_layers, A.layers_max);
        line_kv(64, &y, kw, T(S_GPU_LOAD), b, in->gpu_fault ? C_BAD : C_TEXT);
    } else line_kv(64, &y, kw, T(S_GPU_LOAD), T(A.kind == K_FULL || A.kind == K_GPU ? S_UNAVAILABLE : S_NOT_ASKED), C_DIM);
    y += 10;
    if (A.use_cpu) {
        snprintf(b, sizeof(b), T(S_CPU_LINE), cpu_threads_running(), (unsigned long long)cpu_iterations());
        line_kv(64, &y, kw, T(S_CPU), b, C_TEXT);
        snprintf(b, sizeof(b), "%llu", (unsigned long long)cpu_errors());
        line_kv(64, &y, kw, T(S_CPU_ERRORS), b, cpu_errors() ? C_BAD : C_OK);
    } else line_kv(64, &y, kw, T(S_CPU), T(S_NOT_ASKED), C_DIM);
    y += 10;
    if (A.use_ram) {
        snprintf(b, sizeof(b), T(S_RAM_LINE), (unsigned long long)ram_tested_mb(), ram_allocated_mb());
        line_kv(64, &y, kw, T(S_RAM), b, C_TEXT);
        snprintf(b, sizeof(b), "%llu", (unsigned long long)ram_errors());
        line_kv(64, &y, kw, T(S_RAM_ERRORS), b, ram_errors() ? C_BAD : C_OK);
    } else line_kv(64, &y, kw, T(S_RAM), T(S_NOT_ASKED), C_DIM);
    canvas_text(64, 636, 0, C_DIM, T(S_STOP_HINT));
    draw_graph(720, 420, 520, 260);
}

static void draw_result(void) {
    char b[200];
    const int kw = 230;
    Color sc = A.status == ST_PASS ? C_OK : A.status == ST_FAIL ? C_BAD : C_WARN;
    canvas_rect(40, 40, 1200, 640, C_PANEL);
    canvas_rect(40, 40, 1200, 8, sc);
    canvas_text(80, 70, 1, sc, T(A.status == ST_PASS ? S_PASS : A.status == ST_FAIL ? S_FAIL : S_ABORT));
    canvas_text(80, 136, 0, C_TEXT, A.reason_id >= 0 ? T(A.reason_id) : "");
    int y = 190;
    snprintf(b, sizeof(b), T(S_CONSOLE_LINE), MODEL_NAME, A.fw); line_kv(80, &y, kw, T(S_CONSOLE), b, C_TEXT);
    line_kv(80, &y, kw, T(S_TEST), KIND_NAME(A.kind), C_TEXT);
    snprintf(b, sizeof(b), "%llu min %02llu s", (unsigned long long)(A.r_elapsed_s / 60), (unsigned long long)(A.r_elapsed_s % 60)); line_kv(80, &y, kw, T(S_ELAPSED), b, C_TEXT);
    if (A.temp_max) snprintf(b, sizeof(b), T(S_TEMP_MAX_LINE), A.temp_max, A.limit_c); else snprintf(b, sizeof(b), "%s", T(S_UNREADABLE));
    line_kv(80, &y, kw, T(S_TEMP_MAX), b, A.temp_max >= A.limit_c ? C_BAD : C_TEXT);
    if (A.use_gpu) { snprintf(b, sizeof(b), T(S_GPU_RESULT), A.layers_max, A.fps_min); line_kv(80, &y, kw, T(S_GPU), b, C_TEXT); }
    if (A.use_cpu) { snprintf(b, sizeof(b), T(S_CPU_RESULT), (unsigned long long)A.r_cpu_it, (unsigned long long)A.r_cpu_err); line_kv(80, &y, kw, T(S_CPU), b, A.r_cpu_err ? C_BAD : C_TEXT); }
    if (A.use_ram) { snprintf(b, sizeof(b), T(S_RAM_RESULT), (unsigned long long)A.r_ram_mb, A.r_ram_alloc, (unsigned long long)A.r_ram_err); line_kv(80, &y, kw, T(S_RAM), b, A.r_ram_err ? C_BAD : C_TEXT); }
    if (report_path()[0]) snprintf(b, sizeof(b), "%s", report_path()); else snprintf(b, sizeof(b), "%s", T(S_NOT_SAVED));
    line_kv(80, &y, kw, T(S_REPORT), b, report_path()[0] ? C_DIM : C_WARN);
    draw_graph(680, 450, 520, 210);
    canvas_text(80, 636, 0, C_DIM, T(S_BACK_HINT));
}

// ------------------------------------------------------------------ tick
void app_tick(const AppIn *in, AppOut *out) {
    uint64_t now = plat_time_us();
    int redraw = in->pressed != 0;
    out->gpu_load = 0;

    if (now - A.t_last_sample >= 1000000ull) {       // 1 Hz sensor sampling, all screens
        A.t_last_sample = now;
        A.temp_ok = read_temp(&A.temp_now);
        redraw = 1;
        if (A.scr == SCR_RUN) {
            if (A.temp_ok) {
                if (A.temp_now > A.temp_max) A.temp_max = A.temp_now;
                A.over_count = A.temp_now >= A.limit_c ? A.over_count + 1 : 0;
            }
            if (A.use_gpu) {
                A.fps_last = in->fps;
                if (now - A.t_start > 5000000ull && (A.fps_min == 0 || in->fps < A.fps_min)) A.fps_min = in->fps;
                if (in->gpu_layers > A.layers_max) A.layers_max = in->gpu_layers;
            }
        }
    }

    if (A.scr == SCR_MENU) {
        if (in->pressed & BTN_UP) A.sel = (A.sel + K_COUNT - 1) % K_COUNT;
        if (in->pressed & BTN_DOWN) A.sel = (A.sel + 1) % K_COUNT;
        if ((in->pressed & BTN_LEFT) && A.dur_idx > 0) A.dur_idx--;
        if ((in->pressed & BTN_RIGHT) && A.dur_idx < 3) A.dur_idx++;
        if ((in->pressed & BTN_L1) && A.limit_c > 60) A.limit_c--;
        if ((in->pressed & BTN_R1) && A.limit_c < 95) A.limit_c++;
        if (in->pressed & BTN_TRIANGLE) lang_set((lang_get() + 1) % LANG_COUNT);
        if (in->pressed & BTN_CROSS) start_test(in);
    } else if (A.scr == SCR_RUN) {
        out->gpu_load = A.use_gpu;
        if (A.hist_n < HIST_MAX && now - A.t_last_hist >= A.hist_period_us && A.temp_ok) {
            A.t_last_hist = now;
            A.hist[A.hist_n++] = (uint8_t)A.temp_now;
        }
        if (now - A.t_last_log >= 10000000ull) {
            A.t_last_log = now;
            report_line("%llu;%d;%.0f;%d;%llu;%llu;%llu;%llu", (unsigned long long)((now - A.t_start) / 1000000ull),
                        A.temp_ok ? A.temp_now : -1, in->fps, in->gpu_layers, (unsigned long long)cpu_iterations(),
                        (unsigned long long)cpu_errors(), (unsigned long long)ram_tested_mb(), (unsigned long long)ram_errors());
        }
        if (A.over_count >= 2) finish(ST_FAIL, S_R_LIMIT);
        else if (cpu_errors() > 0) finish(ST_FAIL, S_R_CPU);
        else if (ram_errors() > 0) finish(ST_FAIL, S_R_RAM);
        else if (A.use_gpu && in->gpu_fault) finish(ST_FAIL, S_R_GPU);
        else if (in->pressed & BTN_CIRCLE) finish(ST_ABORT, S_R_ABORT);
        else if (now >= A.t_end) finish(ST_PASS, A.temp_max ? S_R_PASS : S_R_PASS_NO_TEMP);
        if (A.scr != SCR_RUN) redraw = 1;
    } else {
        if (in->pressed & BTN_CROSS) { A.scr = SCR_MENU; redraw = 1; }
    }

    if (redraw) {
        canvas_clear();
        if (A.scr == SCR_MENU) draw_menu(in);
        else if (A.scr == SCR_RUN) draw_run(in, now);
        else draw_result();
    }
    out->redraw = redraw;
}
