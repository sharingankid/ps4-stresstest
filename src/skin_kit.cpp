#include "skin_kit.h"
#include "video.h"
Motion g_motion = {DEFAULT_LIMIT_C, 15, 0, 1};

const char *kit_kind(int kind) {
    static char b[80];
    snprintf(b, sizeof(b), "%s", T(S_K_FULL + kind));      // "Full test (CPU + GPU + RAM)"
    if (char *end = strstr(b, " (")) *end = 0;
    return b;
}
const char *kit_parts(int kind) {
    static const char *const kParts[K_COUNT] = {"CPU + GPU + RAM", "CPU", "GPU", "RAM"};
    return kParts[kind];
}
const char *kit_console(const AppState &s) {
    static char b[96];
    snprintf(b, sizeof(b), T(S_CONSOLE_LINE), MODEL_LABEL, s.fw);
    return b;
}
const char *kit_grouped(ull n) {
    static char b[48];
    char d[24];
    const char *gap = lang_get() == LANG_EN ? "," : "\xC2\xA0";
    const int len = snprintf(d, sizeof(d), "%llu", n);
    b[0] = 0;
    for (int i = 0; i < len; i++) {
        const size_t at = strlen(b);
        snprintf(b + at, sizeof(b) - at, "%s%c", i && (len - i) % 3 == 0 && n >= 10000 ? gap : "", d[i]);
    }
    return b;
}
const char *kit_errors(ull n) {
    static char b[64];
    if (n < 2) return T(n ? P_ONE_ERROR : P_NO_ERROR);
    snprintf(b, sizeof(b), T(P_ERRORS), kit_grouped(n));
    return b;
}
static const char *gigabytes(ull mb) {
    static char b[24];
    snprintf(b, sizeof(b), mb < 10240 ? "%.1f" : "%.0f", (double)mb / 1024);
    if (lang_get() != LANG_EN) for (char *p = b; *p; p++) if (*p == '.') *p = ',';
    return b;
}
const char *kit_verdict(const AppState &s) { return T(s.result == RES_PASS ? P_V_PASS : s.result == RES_PARTIAL ? P_V_PARTIAL : s.result == RES_FAIL ? P_V_FAIL : P_V_ABORT); }

const char *kit_held(const AppState &s) {
    static char b[96];
    char whole[32], of[48];
    snprintf(whole, sizeof(whole), "%d\xC2\xA0min", s.minutes);
    snprintf(of, sizeof(of), T(P_OF_TIME), whole);
    if (s.result == RES_PASS || s.elapsed_s >= (ull)s.minutes * 60) snprintf(b, sizeof(b), "%s", whole);
    else snprintf(b, sizeof(b), "%llu\xC2\xA0min %02llu\xC2\xA0s %s", (ull)(s.elapsed_s / 60), (ull)(s.elapsed_s % 60), of);
    return b;
}
const char *kit_max(void) {
    static char b[16];
    snprintf(b, sizeof(b), "%s", T(P_MAX));
    b[strcspn(b, " ")] = 0;
    return b;
}
const char *kit_total(const AppState &s) {
    static char b[48];
    char total[16];
    snprintf(total, sizeof(total), "%02d:00", s.minutes);
    snprintf(b, sizeof(b), T(P_OF_TIME), total);
    return b;
}
const char *kit_skin(const AppState &s) {
    static char b[64];
    snprintf(b, sizeof(b), T(S_SKIN), T(S_SKIN_CLASSIC + s.skin));
    return b;
}
const char *kit_report(const AppState &s) {
    static char b[300];
    if (s.report[0]) snprintf(b, sizeof(b), T(P_REPORT), s.report); else snprintf(b, sizeof(b), "%s", T(P_NOT_SAVED));
    return b;
}

int kit_notices(const AppState &s, int ids[3]) {
    int n = 0;
    if (s.is_pro != MODEL_EXPECT_PRO) ids[n++] = s.is_pro ? P_N_IS_PRO : P_N_NOT_PRO;
    if (!s.temp_ok) ids[n++] = P_N_NO_TEMP;
    if (!s.gpu_ready) ids[n++] = P_N_NO_GPU;
    return n;
}

int kit_loads(const AppState &s, KitLoad out[3]) {
    const Figures &f = s.fig;
    const int over = s.scr == SCR_RESULT, waiting = over ? P_NO_RESULT : P_STARTING;
    int n = 0;
    if (kind_wants(s.kind, K_GPU)) {
        KitLoad &l = out[n++];
        const int failed = s.gpu == GPU_NOT_STARTED;
        l = {K_GPU, P_GPU, f.gpu_batches || (s.use_gpu && !failed && !over), "", f.gpu_batches, f.gpu_err};
        if (l.done) snprintf(l.value, sizeof(l.value), "%s GFLOPS", kit_grouped((ull)(f.gflops + 0.5)));
        else snprintf(l.value, sizeof(l.value), "%s", T(!s.use_gpu ? S_UNAVAILABLE : failed ? S_GPU_FAILED : waiting));
    }
    if (s.use_cpu) {
        KitLoad &l = out[n++];
        l = {K_CPU, S_CPU, f.cpu_it || !over, "", f.cpu_it, f.cpu_err};
        if (l.done) snprintf(l.value, sizeof(l.value), T(P_CPU_LINE), kit_grouped(f.cpu_it)); else snprintf(l.value, sizeof(l.value), "%s", T(waiting));
    }
    if (s.use_ram) {
        KitLoad &l = out[n++];
        l = {K_RAM, S_RAM, f.ram_mb || !over, "", f.ram_mb, f.ram_err};
        if (l.done) snprintf(l.value, sizeof(l.value), T(P_RAM_LINE), gigabytes(f.ram_mb)); else snprintf(l.value, sizeof(l.value), "%s", T(waiting));
    }
    return n;
}

const float *kit_curve(const AppState &s) {
    static float v[HIST_MAX];
    for (int i = 0; i < s.hist_n; i++) {
        int k = i < s.hist_n - 1 - i ? i : s.hist_n - 1 - i, n = 0, sum = 0;
        if (k > 3) k = 3;
        for (int j = i - k; j <= i + k; j++) if (s.hist[j]) { sum += s.hist[j]; n++; }
        v[i] = s.hist[i] ? (float)sum / n : 0;
    }
    return v;
}
int kit_peak(const AppState &s) {
    int peak = -1;
    for (int i = 0; i < s.hist_n; i++) if (s.hist[i] && (peak < 0 || s.hist[i] > s.hist[peak])) peak = i;
    return peak;
}

int kit_diagnostics(const AppState &s, KitRow out[KIT_ROWS]) {
    char now[48];
    if (s.temp_ok) snprintf(now, sizeof(now), "%d\xC2\xA0°C", s.temp_now); else snprintf(now, sizeof(now), "%s", T(S_UNREADABLE));
    for (int i = 0; i < KIT_ROWS; i++) out[i].bad = 0;
    out[0].name = S_SYSTEM; snprintf(out[0].value, sizeof(out[0].value), "%s, CPU %d\xC2\xA0MHz, %s", s.fw, s.freq, s.is_pro ? "Pro" : "standard");
    out[1].name = S_DIAG_CPU; snprintf(out[1].value, sizeof(out[1].value), "%d / 8", s.cores);
    out[2].name = S_TEMPERATURE; snprintf(out[2].value, sizeof(out[2].value), "%s (%s)", now, s.temp_detail);
    out[2].bad = !s.temp_ok;
    out[3].name = S_DIAG_LOG; snprintf(out[3].value, sizeof(out[3].value), "%s", bootlog_path()[0] ? bootlog_path() : T(S_UNAVAILABLE));
    // The typefaces of the skins, and where their notices are.
    out[4].name = P_TYPEFACE; snprintf(out[4].value, sizeof(out[4].value), "%s", "B612, Barlow, Jersey 10, Press Start 2P, Routed Gothic, Saira (SIL Open Font License 1.1)");
    out[5].name = P_LICENCES; snprintf(out[5].value, sizeof(out[5].value), "%s", "github.com/sharingankid/ps4-stresstest, assets/fonts (+ DejaVu, Spleen, Unscii)");
    return KIT_ROWS;
}

int kit_button(int x, int baseline, unsigned which, Rgb c, float r) {
    const float cx = x + r, cy = baseline - r * 0.62f, s = r * 0.42f, t = r * 0.16f;
    canvas_ring(cx, cy, r, t * 0.8f, c);
    if (which == BTN_CROSS) { canvas_line(cx - s, cy - s, cx + s, cy + s, t, c); canvas_line(cx - s, cy + s, cx + s, cy - s, t, c); }
    else if (which == BTN_CIRCLE) canvas_ring(cx, cy, s * 1.2f, t, c);
    else if (which == BTN_SQUARE) canvas_frame(cx - s, cy - s, 2 * s, 2 * s, 0, t, c);
    else {
        const float w = s * 1.15f, up = cy - s * 1.2f, down = cy + s * 0.8f;
        canvas_line(cx, up, cx + w, down, t, c); canvas_line(cx + w, down, cx - w, down, t, c); canvas_line(cx - w, down, cx, up, t, c);
    }
    return x + (int)(2 * r) + (int)(r * 0.6f);
}
int kit_key(FontId f, int x, int baseline, const char *name, Rgb c) {
    const int w = canvas_text_width(f, name) + 20, cap = canvas_cap(f);
    canvas_frame((float)x, (float)(baseline - 1 - cap - 8), (float)w, (float)(cap + 16), 9, 2.5f, c);
    canvas_text(f, x + 10, baseline - 1, c, name);
    return x + w;
}

void kit_button_dots(int x, int y, unsigned which, Rgb c) {
    static const char *const kCross[] = {"##.......##", "###.....###", ".###...###.", "..###.###..", "...#####...", "....###....", "...#####...", "..###.###..", ".###...###.", "###.....###", "##.......##"};
    static const char *const kCircle[] = {"...#####...", "..#######..", ".###...###.", "###.....###", "##.......##", "##.......##", "##.......##", "###.....###", ".###...###.", "..#######..", "...#####..."};
    static const char *const kSquare[] = {"###########", "###########", "##.......##", "##.......##", "##.......##", "##.......##", "##.......##", "##.......##", "##.......##", "###########", "###########"};
    static const char *const kTriangle[] = {".....#.....", "....###....", "....###....", "...##.##...", "...##.##...", "..##...##..", "..##...##..", ".##.....##.", ".##.....##.", "###########", "###########"};
    canvas_art(which == BTN_CROSS ? kCross : which == BTN_CIRCLE ? kCircle : which == BTN_SQUARE ? kSquare : kTriangle, 11, "#", &c, x, y, 3, 0);
}
