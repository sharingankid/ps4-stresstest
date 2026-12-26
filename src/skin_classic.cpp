// Skin "Classic", the default one: dark panels, orange accents, fixed-width letters.
#include "canvas.h"
#include "lang.h"
#include "profile.h"
#include "ui.h"
#include "video.h"
#include <stdio.h>

typedef unsigned long long ull;
static const Rgb C_BACK = 0x1C0E0A, C_PANEL = 0x0E0C10, C_TEXT = 0xEBEBF0, C_DIM = 0xA0A5AF, C_ACCENT = 0xFF8A1E, C_OK = 0x46D26E,
                 C_BAD = 0xF0463C, C_WARN = 0xFACD3C, C_BAR = 0x32343E;

// This skin is laid out on a 1280x720 grid, drawn half as large again.
static int up(int v) { return (3 * v + 1) / 2; }
static void rect(int x, int y, int w, int h, Rgb c) { canvas_rect(up(x), up(y), up(x + w) - up(x), up(y + h) - up(y), c); }
static int text_width(int big, const char *s) { return canvas_text_width(big ? F_MONO_BIG : F_MONO, s) * 2 / 3; }
static int text(int x, int y, int big, Rgb c, const char *s) {                 // y: top of the line. Returns the end x
    canvas_text(big ? F_MONO_BIG : F_MONO, up(x), up(y) + (big ? 61 : 28), c, s);
    return x + text_width(big, s);
}
static void line_kv(int x, int *y, int kw, const char *k, const char *v, Rgb vc) {
    text(x, *y, 0, C_DIM, k);
    text(x + kw, *y, 0, vc, v);
    *y += 32;
}

static void draw_graph(const AppState &s, int x, int y, int w, int h) {
    rect(x, y, w, h, C_PANEL);
    text(x + 14, y + 8, 0, C_DIM, T(S_GRAPH_TITLE));
    const int gx = x + 54, gy = y + 54, gw = w - 68, gh = h - 74, lo = 30, hi = 100;
    for (int t = 40; t <= 100; t += 20) {
        const int py = gy + gh - (t - lo) * gh / (hi - lo);
        char b[8];
        snprintf(b, sizeof(b), "%d", t);
        text(x + 10, py - 12, 0, C_DIM, b);
        rect(gx, py, gw, 1, C_BAR);
    }
    const int ly = gy + gh - (s.limit_c - lo) * gh / (hi - lo);
    if (ly >= gy && ly <= gy + gh) rect(gx, ly, gw, 2, C_BAD);
    static float curve[HIST_MAX];
    int read = 0;
    for (int i = 0; i < s.hist_n; i++) {
        const int t = s.hist[i] < lo ? lo : s.hist[i] > hi ? hi : s.hist[i];
        curve[i] = s.hist[i] ? 1.5f * ((float)(gy + gh) - (float)((t - lo) * gh) / (hi - lo)) + 2 : 0;
        read += s.hist[i] != 0;
    }
    canvas_curve((float)up(gx), 1.5f * gw / HIST_MAX, curve, s.hist_n, 4.5f, C_ACCENT);
    if (!read && !s.temp_ok) text(gx + (gw - text_width(0, T(S_UNREADABLE))) / 2, gy + gh - (70 - lo) * gh / (hi - lo) - 12, 0, C_WARN, T(S_UNREADABLE));   // between two lines
}

static void draw_menu(const AppState &s) {
    char b[240], b2[64];
    rect(40, 50, 1200, 620, C_PANEL);
    rect(40, 50, 1200, 6, C_ACCENT);
    text(80, 76, 1, C_ACCENT, "FOURNAISE");
    snprintf(b, sizeof(b), T(S_SUBTITLE), MODEL_NAME, APP_VERSION);
    text(360, 98, 0, C_TEXT, b);
    text(1200 - text_width(0, T(S_LANG_NAME)), 98, 0, C_ACCENT, T(S_LANG_NAME));
    if (s.temp_ok) snprintf(b2, sizeof(b2), "%d °C", s.temp_now); else snprintf(b2, sizeof(b2), "%s", T(S_TEMP_UNREAD));
    snprintf(b, sizeof(b), "%s %s   |   CPU %d MHz   |   %s   |   %s", T(S_SYSTEM), s.fw, s.freq, b2, T(s.gpu_ready ? S_GPU_READY : S_GPU_OFF));
    text(80, 150, 0, C_DIM, b);
    int y = 190;
    if (s.is_pro != MODEL_EXPECT_PRO) { text(80, y, 0, C_WARN, T(s.is_pro ? S_WARN_IS_PRO : S_WARN_NOT_PRO)); y += 30; }
    if (!s.temp_ok) text(80, y, 0, C_WARN, T(S_WARN_NO_TEMP));
    y = 262;
    for (int i = 0; i < K_COUNT; i++, y += 52) {
        if (i == s.sel) { rect(70, y - 8, 1140, 44, C_BAR); rect(70, y - 8, 8, 44, C_ACCENT); }
        text(100, y, 0, i == s.sel ? C_TEXT : C_DIM, T(S_K_FULL + i));
        if (!s.gpu_ready && (i == K_FULL || i == K_GPU)) text(760, y, 0, C_WARN, T(i == K_FULL ? S_NO_GPU_LOAD : S_ONLY_UNAVAILABLE));
    }
    y += 16;
    snprintf(b, sizeof(b), T(S_DURATION), kDurations[s.dur_idx]);
    text(100, y, 0, C_TEXT, b);
    snprintf(b, sizeof(b), T(S_LIMIT), s.limit_c);
    text(600, y, 0, C_TEXT, b);
    text(80, 592, 0, C_DIM, T(S_MENU_HINT1));
    snprintf(b2, sizeof(b2), T(S_SKIN), T(S_SKIN_CLASSIC + s.skin));
    snprintf(b, sizeof(b), "%s   [Options] %s", T(S_MENU_HINT2), b2);
    text(80, 626, 0, C_DIM, b);
}

static void draw_run(const AppState &s, uint64_t now) {
    char b[160];
    const Figures &f = s.fig;
    const int kw = 240;
    const uint64_t el = now > s.t_start ? (now - s.t_start) / 1000000ull : 0, tot = (s.t_end - s.t_start) / 1000000ull;
    rect(40, 40, 640, 640, C_PANEL);
    rect(40, 40, 640, 6, C_ACCENT);
    text(64, 62, 0, C_ACCENT, "FOURNAISE  -  PS4 " MODEL_NAME);
    text(64, 96, 0, C_TEXT, T(S_K_FULL + s.kind));
    const int ex = text(64, 140, 1, C_TEXT, s.timer);
    snprintf(b, sizeof(b), "/ %02llu:%02llu", (ull)(tot / 60), (ull)(tot % 60));
    text(ex + 16, 164, 0, C_DIM, b);
    rect(64, 206, 592, 14, C_BAR);
    rect(64, 206, tot ? (int)(592.0 * (double)(el < tot ? el : tot) / (double)tot) : 0, 14, C_ACCENT);
    int y = 246;
    if (s.temp_ok) {
        snprintf(b, sizeof(b), T(S_TEMP_LINE), s.temp_now, s.temp_max, s.limit_c);
        line_kv(64, &y, kw, T(S_TEMPERATURE), b, s.temp_now >= s.limit_c - 5 ? C_WARN : C_TEXT);
    } else line_kv(64, &y, kw, T(S_TEMPERATURE), T(S_UNREADABLE), C_WARN);
    y += 10;
    if (s.use_gpu) {
        if (s.gpu == GPU_NOT_STARTED) line_kv(64, &y, kw, T(S_GPU_LOAD), T(S_GPU_FAILED), C_WARN);
        else if (f.gpu_batches == 0) line_kv(64, &y, kw, T(S_GPU_LOAD), T(S_GPU_STARTING), C_TEXT);
        else {
            snprintf(b, sizeof(b), T(S_GPU_LINE), f.gflops, (ull)f.gpu_batches);
            line_kv(64, &y, kw, T(S_GPU_LOAD), b, C_TEXT);
        }
        snprintf(b, sizeof(b), "%llu", (ull)f.gpu_err);
        line_kv(64, &y, kw, T(S_GPU_ERRORS), b, f.gpu_err ? C_BAD : f.gpu_batches ? C_OK : C_DIM);
    } else line_kv(64, &y, kw, T(S_GPU_LOAD), T(kind_wants(s.kind, K_GPU) ? S_UNAVAILABLE : S_NOT_ASKED), kind_wants(s.kind, K_GPU) ? C_WARN : C_DIM);
    y += 10;
    if (s.use_cpu) {
        snprintf(b, sizeof(b), T(S_CPU_LINE), f.cpu_threads, (ull)f.cpu_it);
        line_kv(64, &y, kw, T(S_CPU), b, C_TEXT);
        snprintf(b, sizeof(b), "%llu", (ull)f.cpu_err);
        line_kv(64, &y, kw, T(S_CPU_ERRORS), b, f.cpu_err ? C_BAD : C_OK);
    } else line_kv(64, &y, kw, T(S_CPU), T(S_NOT_ASKED), C_DIM);
    y += 10;
    if (s.use_ram) {
        snprintf(b, sizeof(b), T(S_RAM_LINE), (ull)f.ram_mb, f.ram_block_mb);
        line_kv(64, &y, kw, T(S_RAM), b, C_TEXT);
        snprintf(b, sizeof(b), "%llu", (ull)f.ram_err);
        line_kv(64, &y, kw, T(S_RAM_ERRORS), b, f.ram_err ? C_BAD : C_OK);
    } else line_kv(64, &y, kw, T(S_RAM), T(S_NOT_ASKED), C_DIM);
    text(64, 636, 0, C_DIM, T(S_STOP_HINT));
    draw_graph(s, 720, 40, 520, 640);
}

static void draw_result(const AppState &s) {
    char b[240];
    const Figures &f = s.fig;
    const int kw = 230;
    const Rgb sc = s.result == RES_PASS ? C_OK : s.result == RES_FAIL ? C_BAD : C_WARN;
    const int word = s.result == RES_PASS ? S_PASS : s.result == RES_PARTIAL ? S_PARTIAL : s.result == RES_FAIL ? S_FAIL : S_ABORT;
    rect(40, 40, 1200, 640, C_PANEL);
    rect(40, 40, 1200, 8, sc);
    text(80, 70, 1, sc, T(word));
    text(80, 136, 0, C_TEXT, s.why);
    int y = 190;
    snprintf(b, sizeof(b), T(S_CONSOLE_LINE), MODEL_NAME, s.fw); line_kv(80, &y, kw, T(S_CONSOLE), b, C_TEXT);
    line_kv(80, &y, kw, T(S_TEST), T(S_K_FULL + s.kind), C_TEXT);
    snprintf(b, sizeof(b), "%llu min %02llu s", (ull)(s.elapsed_s / 60), (ull)(s.elapsed_s % 60)); line_kv(80, &y, kw, T(S_ELAPSED), b, C_TEXT);
    if (s.temp_max) snprintf(b, sizeof(b), T(S_TEMP_MAX_LINE), s.temp_max, s.limit_c); else snprintf(b, sizeof(b), "%s", T(S_UNREADABLE));
    line_kv(80, &y, kw, T(S_TEMP_MAX), b, s.temp_max >= s.limit_c ? C_BAD : s.temp_max ? C_TEXT : C_WARN);
    if (kind_wants(s.kind, K_GPU)) {
        if (f.gpu_batches) snprintf(b, sizeof(b), T(S_GPU_RESULT), f.gflops, (ull)f.gpu_batches, (ull)f.gpu_err);
        else snprintf(b, sizeof(b), "%s", T(s.use_gpu ? S_GPU_FAILED : S_UNAVAILABLE));
        line_kv(80, &y, kw, T(S_GPU), b, f.gpu_err ? C_BAD : f.gpu_batches ? C_TEXT : C_WARN);
    }
    if (s.use_cpu) { snprintf(b, sizeof(b), T(S_CPU_RESULT), (ull)f.cpu_it, (ull)f.cpu_err); line_kv(80, &y, kw, T(S_CPU), b, f.cpu_err ? C_BAD : C_TEXT); }
    if (s.use_ram) { snprintf(b, sizeof(b), T(S_RAM_RESULT), (ull)f.ram_mb, f.ram_block_mb, (ull)f.ram_err); line_kv(80, &y, kw, T(S_RAM), b, f.ram_err ? C_BAD : f.ram_mb ? C_TEXT : C_WARN); }
    line_kv(80, &y, kw, T(S_REPORT), s.report[0] ? s.report : T(S_NOT_SAVED), s.report[0] ? C_DIM : C_WARN);
    draw_graph(s, 680, 450, 520, 210);
    text(80, 636, 0, C_DIM, T(S_BACK_HINT));
}

static void draw_diag(const AppState &s) {
    char b[200];
    const int kw = 230;
    rect(40, 40, 1200, 640, C_PANEL);
    rect(40, 40, 1200, 6, C_ACCENT);
    text(80, 62, 0, C_ACCENT, T(S_DIAG_TITLE));
    snprintf(b, sizeof(b), "Fournaise %s - PS4 %s", APP_VERSION, MODEL_NAME);
    text(80 + kw, 62, 0, C_TEXT, b);
    int y = 100;
    snprintf(b, sizeof(b), "%s   (CPU %d MHz, %s)", s.fw, s.freq, s.is_pro ? "Pro" : "standard"); line_kv(80, &y, kw, T(S_SYSTEM), b, C_TEXT);
    snprintf(b, sizeof(b), "%d / 8", s.cores); line_kv(80, &y, kw, T(S_DIAG_CPU), b, C_TEXT);
    if (s.temp_ok) snprintf(b, sizeof(b), "%d °C   (%s)", s.temp_now, s.temp_detail);
    else snprintf(b, sizeof(b), "%s   (%s)", T(S_UNREADABLE), s.temp_detail);
    line_kv(80, &y, kw, T(S_TEMPERATURE), b, s.temp_ok ? C_TEXT : C_WARN);
    line_kv(80, &y, kw, T(S_DIAG_LOG), bootlog_path()[0] ? bootlog_path() : T(S_NOT_SAVED), bootlog_path()[0] ? C_DIM : C_WARN);
    y += 8;
    rect(80, y, 1120, 1, C_BAR);
    y += 12;
    // Newest lines last, as many as fit.
    const int room = (620 - y) / 26, n = bootlog_count(), first = n > room ? n - room : 0;
    for (int i = first; i < n; i++, y += 26) text(80, y, 0, C_DIM, bootlog_line(i));
    text(80, 636, 0, C_DIM, T(S_DIAG_HINT));
}

void classic_draw(const AppState &s, uint64_t now) {
    canvas_rect(0, 0, CANVAS_W, CANVAS_H, C_BACK);
    if (s.scr == SCR_MENU) draw_menu(s);
    else if (s.scr == SCR_RUN) draw_run(s, now);
    else if (s.scr == SCR_RESULT) draw_result(s);
    else draw_diag(s);
}
