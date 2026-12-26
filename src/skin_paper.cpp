// Skin "Paper". One picture for all the screens: the chart recorder of an industrial furnace. On top, the
// paper, where the temperature is drawn over the whole duration of the test. Below, the painted
// front plate, with the readings, which takes the colour of the verdict at the end. The two
// settings of a test are the two axes of the paper, and are changed there.
#include "skin_kit.h"
#include "video.h"

static const Rgb PAPER = 0xE4EBDD, GRID = 0xCBDDCB, GRID_STRONG = 0x9FC2A8, PRINT = 0x4A7560, INK = 0x12353B, PEN = 0xD8321F, HATCH = 0xE9B5A6,
                 PLATE = INK, PLATE_LINE = 0x2C4F55, ON_PLATE = 0xEDF2E8, DIM = 0xA3BDB9, AMBER = 0xF0B23C,
                 V_PASS = 0x14764A, V_PARTIAL = 0xE9AA2E, V_FAIL = 0xC42A17;
enum { LEFT = 96, RIGHT = 1824, X0 = 200, X1 = RIGHT, Y_TOP = 118, Y_BOTTOM = 608, PAPER_H = 668, T_LO = 30, T_HI = 100, TABLE = 1100, FOOT = 1026 };

static int hint(int x, unsigned which, const char *text, Rgb c) { return canvas_text(F_SMALL, kit_button(x, FOOT, which, c, 17), FOOT, c, text) + 48; }

// ------------------------------------------------------------------ paper
static float y_of(float celsius) {
    const float t = celsius < T_LO ? T_LO : celsius > T_HI ? T_HI : celsius;
    return Y_BOTTOM - (t - T_LO) * (Y_BOTTOM - Y_TOP) / (T_HI - T_LO);
}

static void draw_paper(int settable, int with_limit) {
    char b[64];
    canvas_rect(0, 0, CANVAS_W, PAPER_H, PAPER);
    const float m = g_motion.minutes, step = m < 7 ? 1.0f / 3 : 1;                     // one line per minute
    const int label = m < 7 ? 1 : m < 40 ? 5 : 10, per = m < 7 ? 3 : 1;
    for (int t = T_LO; t < T_HI; t += 2) canvas_rect(X0, (int)y_of((float)t), X1 - X0, 1, GRID);
    for (int pass = 0; pass < 2; pass++)
        for (int i = 0; i * step <= m + 0.01f; i++) {
            const int strong = i % (label * per) == 0;
            if (strong == pass) canvas_rect(X0 + (int)((X1 - X0) * i * step / m), Y_TOP, strong ? 2 : 1, Y_BOTTOM - Y_TOP, strong ? GRID_STRONG : GRID);
        }
    const int stop = (int)y_of(g_motion.limit);
    if (with_limit) canvas_hatch(X0, Y_TOP, X1 - X0, stop - Y_TOP, 15, HATCH);
    for (int t = T_LO; t <= T_HI; t += 10) {
        const int y = (int)y_of((float)t);
        canvas_rect(X0, y, X1 - X0, 2, GRID_STRONG);
        if (t % 20) continue;
        snprintf(b, sizeof(b), t == T_HI ? "%d\xC2\xA0°C" : "%d", t);
        canvas_text_right(F_SMALL, X0 - 18, y + 10, PRINT, b);
    }
    // The limit: nothing goes above this line.
    if (with_limit) {
        canvas_rect(X0, stop - 1, X1 - X0, 4, PEN);
        snprintf(b, sizeof(b), T(P_LIMIT), (int)(g_motion.limit + 0.5f));
        const int w = canvas_text_width(F_BODYB, b), pad = settable ? 76 : 16, x = X1 - w - pad, y = stop - 16;
        canvas_rect(x - pad, y - 33, w + 2 * pad, 48, PAPER);
        canvas_text(F_BODYB, x, y, PEN, b);
        if (settable) { kit_key(F_SMALL, x - 66, y, "L1", PEN); kit_key(F_SMALL, x + w + 14, y, "R1", PEN); }
    }
    // The time axis. Its last label is the duration.
    for (int t = 0; t < m - label * 0.4f; t += label) {
        snprintf(b, sizeof(b), "%d", t);
        const int x = X0 + (int)((X1 - X0) * t / m);
        if (x < X1 - 170) canvas_text(F_SMALL, x - canvas_text_width(F_SMALL, b) / 2, PAPER_H - 22, PRINT, b);
    }
    snprintf(b, sizeof(b), "%d\xC2\xA0min", (int)(m + 0.5f));
    const int x = canvas_text_right(F_BODYB, settable ? X1 - 34 : X1, PAPER_H - 20, INK, b);
    if (settable) {
        const float cy = PAPER_H - 32;
        canvas_triangle((float)x - 34, cy, (float)x - 14, cy - 12, (float)x - 14, cy + 12, INK);
        canvas_triangle(X1, cy, X1 - 20, cy - 12, X1 - 20, cy + 12, INK);
    }
}

static float s_curve[HIST_MAX];                           // the curve as heights on the paper, 0 where there is none
static float x_of(int sample) { return X0 + (float)(X1 - X0) * sample / HIST_MAX; }

static void draw_curve(const AppState &s) {
    const float *celsius = kit_curve(s);
    for (int i = 0; i < s.hist_n; i++) s_curve[i] = celsius[i] ? y_of(celsius[i]) : 0;
    canvas_curve(X0, (float)(X1 - X0) / HIST_MAX, s_curve, s.hist_n, 6, PEN);
}

// 1 when the curve passes through this box.
static int curve_in(const AppState &s, float left, float right, float top, float bottom) {
    for (int i = 0; i + 1 < s.hist_n; i++) {
        const float a = s_curve[i], b = s_curve[i + 1];
        if (a && b && x_of(i + 1) > left && x_of(i) < right && fmaxf(a, b) > top && fminf(a, b) < bottom) return 1;
    }
    return 0;
}

// Marks the highest reading, and writes it where the curve leaves room: after its end when the
// test was cut short, otherwise underneath.
static void draw_peak(const AppState &s) {
    char b[64];
    const int peak = kit_peak(s);
    snprintf(b, sizeof(b), T(P_MAX), s.temp_max);
    strncat(b, "\xC2\xA0°C", sizeof(b) - strlen(b) - 1);
    const int w = canvas_text_width(F_TITLE, b);
    const float x = x_of(peak < 0 ? 0 : peak), y = y_of((float)s.temp_max), end = x_of(s.hist_n) + 30, under_limit = y_of((float)s.limit_c) + 54;
    if (peak >= 0 && s_curve[peak]) canvas_line(x, y, x, s_curve[peak], 3, PEN);
    canvas_ring(x, y, 11, 11, PEN);
    float left = end, base = fmaxf(y + 17, under_limit);
    if (end + w > X1 - 20) {
        left = fminf(fmaxf(x - (float)w / 2, X0 + 20), (float)(X1 - 20 - w));
        for (base = y + 70; base < Y_BOTTOM - 20 && curve_in(s, left - 12, left + w + 12, base - 46, base + 14); base += 12) {}
    }
    canvas_text(F_TITLE, (int)left, (int)base, PEN, b);
}

static void header(const AppState &s, const char *title, const char *more) {
    const int x = canvas_text(F_TITLE, LEFT, 78, INK, title);
    canvas_text(F_BODY, x + 28, 78, PRINT, more);
    canvas_text_right(F_BODY, RIGHT, 78, INK, kit_console(s));
}

// ------------------------------------------------------------------ menu
static void draw_menu(const AppState &s) {
    char b[200];
    const int blocked = s.sel == K_GPU && !s.gpu_ready;
    draw_paper(1, 1);
    canvas_text(F_BODYB, LEFT, 78, INK, kit_console(s));
    snprintf(b, sizeof(b), T(P_VERSION), APP_VERSION);
    canvas_text_right(F_BODY, RIGHT, 78, PRINT, b);
    // The pen rests at the present temperature.
    if (s.temp_ok) {
        const float y = y_of((float)s.temp_now);
        canvas_ring(X0, y, 11, 11, PEN);
        snprintf(b, sizeof(b), "%d\xC2\xA0°C", s.temp_now);
        canvas_text(F_TITLE, X0 + 28, (int)y + 17, PEN, b);
    }
    // What the person has to know before starting takes the place of the name.
    int notices[3];
    const int n = kit_notices(s, notices);
    if (!n) canvas_text_right(F_HUGE, RIGHT - 8, Y_BOTTOM, GRID_STRONG, "Fournaise");      // stands on the time axis
    for (int i = 0; i < n; i++) {
        const int y = 452 + i * 64, w = canvas_text_width(F_BODYB, T(notices[i]));
        canvas_rect(RIGHT - w - 40, y - 40, w + 40, 58, PEN);
        canvas_text(F_BODYB, RIGHT - w - 20, y, PAPER, T(notices[i]));
    }

    canvas_rect(0, PAPER_H, CANVAS_W, CANVAS_H - PAPER_H, PLATE);
    for (int i = 0; i < K_COUNT; i++) {
        const int y = 752 + i * 62, on = i == s.sel;
        const int x = canvas_text(F_TITLE, LEFT + 46, y, on ? ON_PLATE : DIM, kit_kind(i));
        canvas_text(F_BODY, x + 22, y, DIM, kit_parts(i));
    }
    const float py = 752 + g_motion.row * 62 - 17;
    canvas_triangle(LEFT, py - 15, LEFT + 26, py, LEFT, py + 15, PEN);
    canvas_text_wrap(F_BODY, TABLE, 752, RIGHT - TABLE, 46, ON_PLATE, T(P_D_FULL + s.sel));
    if (blocked) canvas_text(F_BODYB, TABLE, 938, AMBER, T(P_NO_START));
    else canvas_text(F_TITLE, kit_button(TABLE, 938, BTN_CROSS, ON_PLATE, 28), 938, ON_PLATE, T(P_START));
    const int x = hint(hint(LEFT, BTN_TRIANGLE, T(S_LANG_NAME), DIM), BTN_SQUARE, T(P_DIAG), DIM);
    canvas_text(F_SMALL, kit_key(F_SMALL, x, FOOT, "OPTIONS", DIM) + 14, FOOT, DIM, kit_skin(s));
}

// ------------------------------------------------------------------ test
// One line per load: what it is, what it has done, how many errors.
static void draw_loads(const AppState &s, Rgb text, Rgb quiet, Rgb line, Rgb bad) {
    static const int kNames[] = {P_GPU, S_CPU, S_RAM};
    int value = 0;                                         // the second column follows the longest name
    for (int id : kNames) if (canvas_text_width(F_BODYB, T(id)) > value) value = canvas_text_width(F_BODYB, T(id));
    value += TABLE + 24;
    KitLoad loads[3];
    const int n = kit_loads(s, loads);
    for (int i = 0; i < n; i++) {
        const KitLoad &l = loads[i];
        const int y = 764 + i * 83;
        if (i) canvas_rect(TABLE, y - 60, RIGHT - TABLE, 2, line);
        canvas_text(F_BODYB, TABLE, y, text, T(l.name));
        const int end = l.done ? canvas_text_right(F_BODYB, RIGHT, y, l.errors ? bad : quiet, kit_errors(l.errors)) - 16 : (int)RIGHT;
        if (value + canvas_text_width(F_BODY, l.value) <= end) canvas_text(F_BODY, value, y, l.ok ? text : bad, l.value);   // a huge error count takes its place
    }
}

static void draw_run(const AppState &s, uint64_t now) {
    char b[160];
    draw_paper(0, s.temp_ok);
    header(s, kit_kind(s.kind), kit_parts(s.kind));
    const float done = (float)(now - s.t_start) / (float)(s.t_end - s.t_start), x = X0 + (X1 - X0) * (done > 1 ? 1 : done);
    const int pen = s.temp_ok ? (int)y_of((float)s.temp_now) : Y_TOP;
    canvas_rect((int)x - 1, pen, 2, Y_BOTTOM - pen, PEN);     // hangs from the pen down to the time axis
    draw_curve(s);
    if (s.temp_ok) canvas_ring(x, (float)pen, 11, 11, PEN);

    canvas_rect(0, PAPER_H, CANVAS_W, CANVAS_H - PAPER_H, PLATE);
    if (s.temp_ok) {
        const Rgb c = s.over_count ? AMBER : ON_PLATE;
        snprintf(b, sizeof(b), "%d", s.temp_now);
        const int end = canvas_text(F_HUGE, LEFT - 12, 930, c, b);
        if (s.temp_now < 100) {                              // three digits need the room, and the test is about to stop
            canvas_text(F_TIME, end + 4, 819, c, "°C");
            snprintf(b, sizeof(b), T(P_MAX), s.temp_max);
            canvas_text(F_TITLE, end + 10, 930, DIM, b);
        }
    } else {
        canvas_text(F_TITLE, LEFT, 770, ON_PLATE, T(S_TEMPERATURE));
        canvas_text(F_TITLE, LEFT, 832, AMBER, T(S_UNREADABLE));
    }
    canvas_text(F_TIME, 690, 819, ON_PLATE, s.timer);
    canvas_text(F_TITLE, 696, 930, DIM, kit_total(s));

    draw_loads(s, ON_PLATE, DIM, PLATE_LINE, AMBER);
    hint(LEFT, BTN_CIRCLE, T(P_STOP), DIM);
}

// ------------------------------------------------------------------ result
static void draw_result(const AppState &s) {
    static const struct { Rgb plate, text, quiet, line; } kLook[] = {
        {V_PASS, ON_PLATE, 0xC4E3D2, 0x3E9069}, {V_PARTIAL, INK, 0x4E4722, 0xC78C1C}, {V_FAIL, 0xFFF3EC, 0xFBD3C8, 0xDB5F4C}, {PLATE, ON_PLATE, DIM, PLATE_LINE}};
    const auto &look = kLook[s.result];
    char b[300];
    draw_paper(0, s.temp_max > 0);
    header(s, kit_kind(s.kind), kit_held(s));
    draw_curve(s);
    if (s.temp_max) draw_peak(s);
    else if (s.kind != K_RAM) {
        snprintf(b, sizeof(b), "%s %s", T(S_TEMPERATURE), T(S_UNREADABLE));
        canvas_text(F_TITLE, X0 + 28, 380, PEN, b);
    }

    canvas_rect(0, PAPER_H, CANVAS_W, CANVAS_H - PAPER_H, PLATE);
    canvas_clip(0, PAPER_H, (int)(CANVAS_W * g_motion.wipe), CANVAS_H);
    canvas_rect(0, PAPER_H, CANVAS_W, CANVAS_H - PAPER_H, look.plate);
    canvas_text(F_VERDICT, LEFT - 8, 850, look.text, kit_verdict(s));
    canvas_text_wrap(F_BODY, LEFT, 926, TABLE - LEFT - 60, 40, look.text, s.why);
    draw_loads(s, look.text, look.quiet, look.line, look.text);
    hint(LEFT, BTN_CROSS, T(P_BACK), look.quiet);
    canvas_text_right(F_SMALL, RIGHT, FOOT, look.quiet, kit_report(s));
    canvas_clip_off();
}

// ------------------------------------------------------------------ diagnostics
static void draw_diag(const AppState &s) {
    canvas_rect(0, 0, CANVAS_W, CANVAS_H, PAPER);
    header(s, T(P_DIAG), "Fournaise " APP_VERSION);
    KitRow rows[KIT_ROWS];
    const int count = kit_diagnostics(s, rows);
    int y = 148;
    for (int i = 0; i < count; i++, y += 42) {
        canvas_text(F_SMALL, LEFT, y, PRINT, T(rows[i].name));
        canvas_text(F_SMALL, 420, y, rows[i].bad ? PEN : INK, rows[i].value);
    }
    canvas_rect(LEFT, y - 14, RIGHT - LEFT, 2, GRID_STRONG);
    y += 34;
    const int room = (980 - y) / 34 + 1, n = bootlog_count();      // newest lines last, as many as fit
    for (int i = n > room ? n - room : 0; i < n; i++, y += 34) canvas_text(F_SMALL, LEFT, y, INK, bootlog_line(i));
    hint(LEFT, BTN_CIRCLE, T(P_BACK), PRINT);
}

void paper_draw(const AppState &s, uint64_t now) {
    if (s.scr == SCR_MENU) draw_menu(s);
    else if (s.scr == SCR_RUN) draw_run(s, now);
    else if (s.scr == SCR_RESULT) draw_result(s);
    else draw_diag(s);
}
