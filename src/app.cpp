#include "app.h"
#include "canvas.h"
#include "gpu.h"
#include "lang.h"
#include "platform.h"
#include "profile.h"
#include "report.h"
#include "stress.h"
#include "video.h"
#include <stdio.h>
#include <string.h>

enum Screen { SCR_MENU, SCR_RUN, SCR_RESULT, SCR_DIAG };
enum Kind { K_FULL, K_CPU, K_GPU, K_RAM, K_COUNT };

static const int kKindStr[K_COUNT] = {S_K_FULL, S_K_CPU, S_K_GPU, S_K_RAM};
#define KIND_NAME(k) T(kKindStr[k])
static const int kDurations[] = {5, 15, 30, 60};
#define HIST_MAX 600
typedef unsigned long long ull;

static const Color C_PANEL = {12, 12, 18, 215}, C_TEXT = {235, 235, 240, 255}, C_DIM = {160, 165, 175, 255},
                   C_ACCENT = {255, 138, 30, 255}, C_OK = {70, 210, 110, 255}, C_BAD = {240, 70, 60, 255},
                   C_WARN = {250, 205, 60, 255}, C_BAR = {50, 52, 62, 255};

static struct {
    Screen scr;
    int sel, dur_idx, limit_c;
    const char *const *dirs;
    // sensors
    int temp_now, temp_ok;
    char temp_detail[96];                 // what each sensor answered
    uint64_t t_last_sample;
    // current test
    Kind kind;
    int use_cpu, use_gpu, use_ram;
    uint64_t t_start, t_end, t_last_log, t_last_hist, hist_period_us;
    int temp_max, over_count, hist_n;
    uint8_t hist[HIST_MAX];
    char timer[32];
    // result
    AppResult result;
    int reason;
    char missing[64];
    uint64_t r_elapsed_s, r_cpu_it, r_cpu_err, r_gpu_batches, r_gpu_err, r_ram_mb, r_ram_err;
    double r_gflops;
    size_t r_ram_alloc;
    // console
    char fw[32];
    int is_pro, freq, cores;
} A;

// ------------------------------------------------------------------ sensors
static int read_sensor(int (*read)(int *), const char *name, int *celsius) {
    const int rc = read(celsius);
    const size_t n = strlen(A.temp_detail);
    snprintf(A.temp_detail + n, sizeof(A.temp_detail) - n, rc ? "%s%s 0x%08x" : "%s%s %d", n ? ", " : "", name, rc ? rc : *celsius);
    return rc == 0 && *celsius >= 1 && *celsius <= 150;                                        // ignore nonsense
}

static int read_temp(void) {
    int c = 0, s = 0;
    A.temp_detail[0] = 0;
    const int okc = read_sensor(plat_cpu_temp, "CPU", &c), oks = read_sensor(plat_soc_temp, "SoC", &s);
    if (okc && oks) A.temp_now = c > s ? c : s;
    else if (okc || oks) A.temp_now = okc ? c : s;
    else if (read_sensor(plat_direct_temp, "ICC", &c)) A.temp_now = c;
    else return A.temp_ok = 0;
    return A.temp_ok = 1;
}

void app_init(const char *const *dirs) {
    memset(&A, 0, sizeof(A));
    A.scr = SCR_MENU;
    A.dur_idx = 1;
    A.limit_c = DEFAULT_LIMIT_C;
    A.dirs = dirs;
    A.result = RES_NONE;
    A.reason = -1;
    lang_set(plat_system_lang());
    plat_fw_string(A.fw, sizeof(A.fw));
    A.is_pro = plat_is_pro();
    A.freq = plat_cpu_freq_mhz();
    A.cores = plat_usable_cores();
    // One read first (it logs the per-sensor codes). If it fails, ask the loader to lift the
    // sandbox restrictions, look at the device again, and read once more.
    plat_sensor_visible();
    if (!read_temp() && plat_request_rights()) {
        plat_sensor_visible();
        read_temp();
    }
    bootlog("temperature: %s, %s", A.temp_ok ? "ready" : "unreadable", A.temp_detail);
}

// ------------------------------------------------------------------ test
static int wants(Kind k, Kind part) { return k == K_FULL || k == part; }

static void start_test(uint64_t now) {
    A.kind = (Kind)A.sel;
    if (A.kind == K_GPU && !gpu_available()) return;
    A.use_cpu = wants(A.kind, K_CPU);
    A.use_gpu = wants(A.kind, K_GPU) && gpu_available();
    A.use_ram = wants(A.kind, K_RAM);
    const uint64_t length = (uint64_t)kDurations[A.dur_idx] * APP_MINUTE_US;
    A.t_start = now;                                  // same clock reading as the rest of this tick
    A.t_end = now + length;
    A.t_last_log = A.t_last_hist = 0;
    A.hist_n = 0;
    A.hist_period_us = length / HIST_MAX;
    A.temp_max = A.temp_ok ? A.temp_now : 0;
    A.over_count = 0;
    A.reason = -1;
    A.result = RES_NONE;
    A.missing[0] = 0;
    stress_reset_counters();
    report_open(A.dirs, MODEL_NAME);
    report_line("Fournaise %s - PS4 %s - %s %s - %s", APP_VERSION, MODEL_NAME, T(S_SYSTEM), A.fw, T(A.is_pro ? S_LOG_PRO : S_LOG_STD));
    report_line(T(S_LOG_TEST), KIND_NAME(A.kind), kDurations[A.dur_idx], A.limit_c);
    if (wants(A.kind, K_GPU) && !A.use_gpu) report_line("%s", T(S_LOG_GPU_OFF));
    report_line("%s", T(S_LOG_COLUMNS));
    // One load thread per core: the memory test takes the last one, calculations the others.
    if (A.use_gpu) gpu_start();
    if (A.use_ram) ram_start(RAM_TARGET_MB, A.cores - 1);
    if (A.use_cpu) cpu_start(A.use_ram ? A.cores - 1 : A.cores);
    A.scr = SCR_RUN;
}

static void add_missing(int id) {
    size_t n = strlen(A.missing);
    snprintf(A.missing + n, sizeof(A.missing) - n, "%s%s", n ? ", " : "", T(id));
}

static const char *reason_text(void) {
    static char b[200];
    if (A.reason < 0) return "";
    if (A.reason == S_R_PARTIAL) { snprintf(b, sizeof(b), T(S_R_PARTIAL), A.missing); return b; }
    return T(A.reason);
}

static int result_str(void) {
    return A.result == RES_PASS ? S_PASS : A.result == RES_PARTIAL ? S_PARTIAL : A.result == RES_FAIL ? S_FAIL : S_ABORT;
}

// What went wrong so far, -1 when nothing did.
static int failure(void) {
    if (A.over_count >= 2) return S_R_LIMIT;
    if (cpu_errors() > 0) return S_R_CPU;
    if (ram_errors() > 0) return S_R_RAM;
    if (A.use_gpu && gpu_errors() > 0) return S_R_GPU;
    if (A.use_gpu && gpu_state() == GPU_HUNG) return S_R_GPU_HANG;
    return -1;
}

static void finish(AppResult result, int reason) {
    A.r_elapsed_s = (plat_time_us() - A.t_start) / 1000000ull;
    cpu_stop();
    ram_stop();
    if (A.use_gpu) gpu_stop();
    // Read everything once the loads have stopped: a chip that froze or a wrong result in the
    // last seconds is only known now, and it must not end up under a success.
    const int late = failure();
    if (late >= 0) { result = RES_FAIL; reason = late; }
    A.r_cpu_it = cpu_iterations(); A.r_cpu_err = cpu_errors();
    A.r_ram_mb = ram_tested_mb(); A.r_ram_err = ram_errors(); A.r_ram_alloc = ram_allocated_mb();
    const int gpu_ran = A.use_gpu && gpu_batches() > 0;
    A.r_gpu_batches = A.use_gpu ? gpu_batches() : 0;
    A.r_gpu_err = A.use_gpu ? gpu_errors() : 0;
    A.r_gflops = gpu_ran ? gpu_gflops_average() : 0;
    // A test that was asked for but never ran must not hide behind a success.
    if (result == RES_PASS) {
        if (wants(A.kind, K_GPU) && !gpu_ran) add_missing(S_GPU);
        if (A.use_cpu && A.r_cpu_it == 0) add_missing(S_CPU);
        if (A.use_ram && A.r_ram_mb == 0) add_missing(S_RAM);
        if (A.kind != K_RAM && !A.temp_max) add_missing(S_TEMPERATURE);     // half the point after a repair
        if (A.missing[0]) { result = RES_PARTIAL; reason = S_R_PARTIAL; }
    }
    A.result = result;
    A.reason = reason;
    report_line(T(S_LOG_RESULT), T(result_str()), reason_text());
    char peak[32];
    snprintf(peak, sizeof(peak), "%d C", A.temp_max);
    report_line(T(S_LOG_SUMMARY), (ull)A.r_elapsed_s, A.temp_max ? peak : T(S_UNREADABLE), A.r_gflops, (ull)A.r_gpu_err, (ull)A.r_cpu_it, (ull)A.r_cpu_err,
                (ull)A.r_ram_mb, (ull)A.r_ram_err);
    report_close();
    A.scr = SCR_RESULT;
}

// ------------------------------------------------------------------ drawing
static void draw_graph(int x, int y, int w, int h) {
    canvas_rect(x, y, w, h, C_PANEL);
    canvas_text(x + 14, y + 8, 0, C_DIM, T(S_GRAPH_TITLE));
    const int gx = x + 54, gy = y + 54, gw = w - 68, gh = h - 74, lo = 30, hi = 100;
    for (int t = 40; t <= 100; t += 20) {
        int py = gy + gh - (t - lo) * gh / (hi - lo);
        char b[8];
        snprintf(b, sizeof(b), "%d", t);
        canvas_text(x + 10, py - 12, 0, C_DIM, b);
        canvas_rect(gx, py, gw, 1, C_BAR);
    }
    int ly = gy + gh - (A.limit_c - lo) * gh / (hi - lo);
    if (ly >= gy && ly <= gy + gh) canvas_rect(gx, ly, gw, 2, C_BAD);
    for (int i = 1; i < A.hist_n; i++) {
        int t0 = A.hist[i - 1], t1 = A.hist[i];
        t0 = t0 < lo ? lo : t0 > hi ? hi : t0;
        t1 = t1 < lo ? lo : t1 > hi ? hi : t1;
        canvas_line(gx + (i - 1) * gw / HIST_MAX, gy + gh - (t0 - lo) * gh / (hi - lo),
                    gx + i * gw / HIST_MAX, gy + gh - (t1 - lo) * gh / (hi - lo), 3, C_ACCENT);
    }
    if (A.hist_n == 0 && !A.temp_ok) canvas_text(gx + (gw - canvas_text_width(0, T(S_UNREADABLE))) / 2, gy + gh - (70 - lo) * gh / (hi - lo) - 12, 0, C_WARN, T(S_UNREADABLE));   // between two lines
}

static void line_kv(int x, int *y, int kw, const char *k, const char *v, Color vc) {
    canvas_text(x, *y, 0, C_DIM, k);
    canvas_text(x + kw, *y, 0, vc, v);
    *y += 32;
}

static void draw_menu(void) {
    char b[240], b2[64];
    canvas_rect(40, 50, 1200, 620, C_PANEL);
    canvas_rect(40, 50, 1200, 6, C_ACCENT);
    canvas_text(80, 76, 1, C_ACCENT, "FOURNAISE");
    snprintf(b, sizeof(b), T(S_SUBTITLE), MODEL_NAME, APP_VERSION);
    canvas_text(360, 98, 0, C_TEXT, b);
    canvas_text(1200 - canvas_text_width(0, T(S_LANG_NAME)), 98, 0, C_ACCENT, T(S_LANG_NAME));
    if (A.temp_ok) snprintf(b2, sizeof(b2), "%d \xC2\xB0""C", A.temp_now); else snprintf(b2, sizeof(b2), "%s", T(S_TEMP_UNREAD));
    snprintf(b, sizeof(b), "%s %s   |   CPU %d MHz   |   %s   |   %s", T(S_SYSTEM), A.fw, A.freq, b2, T(gpu_available() ? S_GPU_READY : S_GPU_OFF));
    canvas_text(80, 150, 0, C_DIM, b);
    int y = 190;
    if (A.is_pro != MODEL_EXPECT_PRO) { canvas_text(80, y, 0, C_WARN, T(A.is_pro ? S_WARN_IS_PRO : S_WARN_NOT_PRO)); y += 30; }
    if (!A.temp_ok) canvas_text(80, y, 0, C_WARN, T(S_WARN_NO_TEMP));
    y = 262;
    for (int i = 0; i < K_COUNT; i++, y += 52) {
        if (i == A.sel) { canvas_rect(70, y - 8, 1140, 44, C_BAR); canvas_rect(70, y - 8, 8, 44, C_ACCENT); }
        canvas_text(100, y, 0, i == A.sel ? C_TEXT : C_DIM, KIND_NAME(i));
        if (!gpu_available() && (i == K_FULL || i == K_GPU)) canvas_text(760, y, 0, C_WARN, T(i == K_FULL ? S_NO_GPU_LOAD : S_ONLY_UNAVAILABLE));
    }
    y += 16;
    snprintf(b, sizeof(b), T(S_DURATION), kDurations[A.dur_idx]);
    canvas_text(100, y, 0, C_TEXT, b);
    snprintf(b, sizeof(b), T(S_LIMIT), A.limit_c);
    canvas_text(600, y, 0, C_TEXT, b);
    canvas_text(80, 592, 0, C_DIM, T(S_MENU_HINT1));
    canvas_text(80, 626, 0, C_DIM, T(S_MENU_HINT2));
}

static void draw_run(uint64_t now) {
    char b[160];
    const int kw = 240;
    const uint64_t el = now > A.t_start ? (now - A.t_start) / 1000000ull : 0, tot = (A.t_end - A.t_start) / 1000000ull;
    canvas_rect(40, 40, 640, 640, C_PANEL);
    canvas_rect(40, 40, 640, 6, C_ACCENT);
    canvas_text(64, 62, 0, C_ACCENT, "FOURNAISE  -  PS4 " MODEL_NAME);
    canvas_text(64, 96, 0, C_TEXT, KIND_NAME(A.kind));
    snprintf(A.timer, sizeof(A.timer), "%02llu:%02llu", (ull)(el / 60), (ull)(el % 60));
    int ex = canvas_text(64, 140, 1, C_TEXT, A.timer);
    snprintf(b, sizeof(b), "/ %02llu:%02llu", (ull)(tot / 60), (ull)(tot % 60));
    canvas_text(ex + 16, 164, 0, C_DIM, b);
    canvas_rect(64, 206, 592, 14, C_BAR);
    canvas_rect(64, 206, tot ? (int)(592.0 * (double)(el < tot ? el : tot) / (double)tot) : 0, 14, C_ACCENT);
    int y = 246;
    if (A.temp_ok) {
        snprintf(b, sizeof(b), T(S_TEMP_LINE), A.temp_now, A.temp_max, A.limit_c);
        line_kv(64, &y, kw, T(S_TEMPERATURE), b, A.temp_now >= A.limit_c - 5 ? C_WARN : C_TEXT);
    } else line_kv(64, &y, kw, T(S_TEMPERATURE), T(S_UNREADABLE), C_WARN);
    y += 10;
    if (A.use_gpu) {
        const GpuState st = gpu_state();
        if (st == GPU_NOT_STARTED) line_kv(64, &y, kw, T(S_GPU_LOAD), T(S_GPU_FAILED), C_WARN);
        else if (gpu_batches() == 0) line_kv(64, &y, kw, T(S_GPU_LOAD), T(S_GPU_STARTING), C_TEXT);
        else {
            snprintf(b, sizeof(b), T(S_GPU_LINE), gpu_gflops(), (ull)gpu_batches());
            line_kv(64, &y, kw, T(S_GPU_LOAD), b, C_TEXT);
        }
        snprintf(b, sizeof(b), "%llu", (ull)gpu_errors());
        line_kv(64, &y, kw, T(S_GPU_ERRORS), b, gpu_errors() ? C_BAD : gpu_batches() ? C_OK : C_DIM);
    } else line_kv(64, &y, kw, T(S_GPU_LOAD), T(wants(A.kind, K_GPU) ? S_UNAVAILABLE : S_NOT_ASKED), wants(A.kind, K_GPU) ? C_WARN : C_DIM);
    y += 10;
    if (A.use_cpu) {
        snprintf(b, sizeof(b), T(S_CPU_LINE), cpu_threads_running(), (ull)cpu_iterations());
        line_kv(64, &y, kw, T(S_CPU), b, C_TEXT);
        snprintf(b, sizeof(b), "%llu", (ull)cpu_errors());
        line_kv(64, &y, kw, T(S_CPU_ERRORS), b, cpu_errors() ? C_BAD : C_OK);
    } else line_kv(64, &y, kw, T(S_CPU), T(S_NOT_ASKED), C_DIM);
    y += 10;
    if (A.use_ram) {
        snprintf(b, sizeof(b), T(S_RAM_LINE), (ull)ram_tested_mb(), ram_allocated_mb());
        line_kv(64, &y, kw, T(S_RAM), b, C_TEXT);
        snprintf(b, sizeof(b), "%llu", (ull)ram_errors());
        line_kv(64, &y, kw, T(S_RAM_ERRORS), b, ram_errors() ? C_BAD : C_OK);
    } else line_kv(64, &y, kw, T(S_RAM), T(S_NOT_ASKED), C_DIM);
    canvas_text(64, 636, 0, C_DIM, T(S_STOP_HINT));
    draw_graph(720, 40, 520, 640);
}

static void draw_result(void) {
    char b[200];
    const int kw = 230;
    const Color sc = A.result == RES_PASS ? C_OK : A.result == RES_FAIL ? C_BAD : C_WARN;
    canvas_rect(40, 40, 1200, 640, C_PANEL);
    canvas_rect(40, 40, 1200, 8, sc);
    canvas_text(80, 70, 1, sc, T(result_str()));
    canvas_text(80, 136, 0, C_TEXT, reason_text());
    int y = 190;
    snprintf(b, sizeof(b), T(S_CONSOLE_LINE), MODEL_NAME, A.fw); line_kv(80, &y, kw, T(S_CONSOLE), b, C_TEXT);
    line_kv(80, &y, kw, T(S_TEST), KIND_NAME(A.kind), C_TEXT);
    snprintf(b, sizeof(b), "%llu min %02llu s", (ull)(A.r_elapsed_s / 60), (ull)(A.r_elapsed_s % 60)); line_kv(80, &y, kw, T(S_ELAPSED), b, C_TEXT);
    if (A.temp_max) snprintf(b, sizeof(b), T(S_TEMP_MAX_LINE), A.temp_max, A.limit_c); else snprintf(b, sizeof(b), "%s", T(S_UNREADABLE));
    line_kv(80, &y, kw, T(S_TEMP_MAX), b, A.temp_max >= A.limit_c ? C_BAD : A.temp_max ? C_TEXT : C_WARN);
    if (wants(A.kind, K_GPU)) {
        if (A.r_gpu_batches) snprintf(b, sizeof(b), T(S_GPU_RESULT), A.r_gflops, (ull)A.r_gpu_batches, (ull)A.r_gpu_err);
        else snprintf(b, sizeof(b), "%s", T(A.use_gpu ? S_GPU_FAILED : S_UNAVAILABLE));
        line_kv(80, &y, kw, T(S_GPU), b, A.r_gpu_err ? C_BAD : A.r_gpu_batches ? C_TEXT : C_WARN);
    }
    if (A.use_cpu) { snprintf(b, sizeof(b), T(S_CPU_RESULT), (ull)A.r_cpu_it, (ull)A.r_cpu_err); line_kv(80, &y, kw, T(S_CPU), b, A.r_cpu_err ? C_BAD : C_TEXT); }
    if (A.use_ram) { snprintf(b, sizeof(b), T(S_RAM_RESULT), (ull)A.r_ram_mb, A.r_ram_alloc, (ull)A.r_ram_err); line_kv(80, &y, kw, T(S_RAM), b, A.r_ram_err ? C_BAD : A.r_ram_mb ? C_TEXT : C_WARN); }
    if (report_path()[0]) snprintf(b, sizeof(b), "%s", report_path()); else snprintf(b, sizeof(b), "%s", T(S_NOT_SAVED));
    line_kv(80, &y, kw, T(S_REPORT), b, report_path()[0] ? C_DIM : C_WARN);
    draw_graph(680, 450, 520, 210);
    canvas_text(80, 636, 0, C_DIM, T(S_BACK_HINT));
}

static void draw_diag(void) {
    char b[200];
    const int kw = 230;
    canvas_rect(40, 40, 1200, 640, C_PANEL);
    canvas_rect(40, 40, 1200, 6, C_ACCENT);
    canvas_text(80, 62, 0, C_ACCENT, T(S_DIAG_TITLE));
    snprintf(b, sizeof(b), "Fournaise %s - PS4 %s", APP_VERSION, MODEL_NAME);
    canvas_text(80 + kw, 62, 0, C_TEXT, b);
    int y = 100;
    snprintf(b, sizeof(b), "%s   (CPU %d MHz, %s)", A.fw, A.freq, A.is_pro ? "Pro" : "standard"); line_kv(80, &y, kw, T(S_SYSTEM), b, C_TEXT);
    snprintf(b, sizeof(b), "%d / 8", A.cores); line_kv(80, &y, kw, T(S_DIAG_CPU), b, C_TEXT);
    if (A.temp_ok) snprintf(b, sizeof(b), "%d \xC2\xB0""C   (%s)", A.temp_now, A.temp_detail);
    else snprintf(b, sizeof(b), "%s   (%s)", T(S_UNREADABLE), A.temp_detail);
    line_kv(80, &y, kw, T(S_TEMPERATURE), b, A.temp_ok ? C_TEXT : C_WARN);
    line_kv(80, &y, kw, T(S_DIAG_LOG), bootlog_path()[0] ? bootlog_path() : T(S_NOT_SAVED), bootlog_path()[0] ? C_DIM : C_WARN);
    y += 8;
    canvas_rect(80, y, 1120, 1, C_BAR);
    y += 12;
    // Newest lines last, as many as fit.
    const int room = (620 - y) / 26, n = bootlog_count(), first = n > room ? n - room : 0;
    for (int i = first; i < n; i++, y += 26) canvas_text(80, y, 0, C_DIM, bootlog_line(i));
    canvas_text(80, 636, 0, C_DIM, T(S_DIAG_HINT));
}

// ------------------------------------------------------------------ tick
static void tick_menu(unsigned pressed, uint64_t now) {
    if (pressed & BTN_UP) A.sel = (A.sel + K_COUNT - 1) % K_COUNT;
    if (pressed & BTN_DOWN) A.sel = (A.sel + 1) % K_COUNT;
    if ((pressed & BTN_LEFT) && A.dur_idx > 0) A.dur_idx--;
    if ((pressed & BTN_RIGHT) && A.dur_idx < 3) A.dur_idx++;
    if ((pressed & BTN_L1) && A.limit_c > 60) A.limit_c--;
    if ((pressed & BTN_R1) && A.limit_c < 95) A.limit_c++;
    if (pressed & BTN_TRIANGLE) lang_set((lang_get() + 1) % LANG_COUNT);
    if (pressed & BTN_SQUARE) A.scr = SCR_DIAG;
    else if (pressed & BTN_CROSS) start_test(now);
}

static void tick_run(unsigned pressed, uint64_t now) {
    if (A.hist_n < HIST_MAX && now - A.t_last_hist >= A.hist_period_us && A.temp_ok) {
        A.t_last_hist = now;
        A.hist[A.hist_n++] = (uint8_t)A.temp_now;
    }
    if (now - A.t_last_log >= 10000000ull) {
        A.t_last_log = now;
        report_line("%llu;%d;%.0f;%llu;%llu;%llu;%llu;%llu;%llu", (ull)((now - A.t_start) / 1000000ull), A.temp_ok ? A.temp_now : -1,
                    A.use_gpu ? gpu_gflops() : 0.0, (ull)(A.use_gpu ? gpu_batches() : 0), (ull)(A.use_gpu ? gpu_errors() : 0),
                    (ull)cpu_iterations(), (ull)cpu_errors(), (ull)ram_tested_mb(), (ull)ram_errors());
    }
    const int wrong = failure();
    if (wrong >= 0) finish(RES_FAIL, wrong);
    else if (A.kind == K_GPU && gpu_state() == GPU_NOT_STARTED) finish(RES_PARTIAL, S_R_GPU_START);
    else if (pressed & BTN_CIRCLE) finish(RES_ABORT, S_R_ABORT);
    else if (now >= A.t_end) finish(RES_PASS, A.temp_max ? S_R_PASS : S_R_PASS_NO_TEMP);
}

int app_tick(unsigned pressed) {
    const uint64_t now = plat_time_us();
    int redraw = pressed != 0;
    if (now - A.t_last_sample >= 1000000ull) {       // sensors and screen once a second
        A.t_last_sample = now;
        redraw = 1;
        read_temp();
        if (A.scr == SCR_RUN && A.temp_ok) {
            if (A.temp_now > A.temp_max) A.temp_max = A.temp_now;
            A.over_count = A.temp_now >= A.limit_c ? A.over_count + 1 : 0;
        }
    }
    const Screen before = A.scr;
    if (A.scr == SCR_MENU) tick_menu(pressed, now);
    else if (A.scr == SCR_RUN) tick_run(pressed, now);
    else if (A.scr == SCR_RESULT) { if (pressed & BTN_CROSS) A.scr = SCR_MENU; }
    else if (pressed & (BTN_CIRCLE | BTN_SQUARE | BTN_CROSS)) A.scr = SCR_MENU;
    if (A.scr != before) redraw = 1;
    if (redraw) {
        canvas_clear();
        if (A.scr == SCR_MENU) draw_menu();
        else if (A.scr == SCR_RUN) draw_run(now);
        else if (A.scr == SCR_RESULT) draw_result();
        else draw_diag();
    }
    return redraw;
}

AppResult app_last_result(void) { return A.result; }
const char *app_timer_text(void) { return A.timer; }
int app_is_running(void) { return A.scr == SCR_RUN; }
