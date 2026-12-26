// Skin "Multimeter". The instrument of the repair bench fills the screen: a liquid-crystal display, whose
// unlit segments still show, and a rotary switch that chooses the test. A lead is plugged into every
// part under test, and at the end the display is lit with the colour of the verdict.
#include "skin_kit.h"
#include "video.h"

static const Rgb CASE = 0xF4BE2C, CASE_DARK = 0xD19A10, PRINT = 0x26251F, SOFT = 0x6B5612, RUBBER = 0x2B2D2C, RUBBER_LIGHT = 0x474B49, WHITE = 0xF5F3E6,
                 GLASS = 0xBAC5A4, INK = 0x1D291B;
enum { L = 130, R = 1202, TOP = 126, BOTTOM = 746, KNOB_X = 1570, KNOB_Y = 440, KEYS = 846 };
static Rgb s_glass = GLASS, s_ghost, s_faint;             // colours of the display, which depend on its light

static Rgb blend(Rgb a, Rgb b, float t) {
    const auto part = [&](int shift) { const float x = (float)(a >> shift & 255), y = (float)(b >> shift & 255); return (Rgb)(x + (y - x) * t + 0.5f) << shift; };
    return part(16) | part(8) | part(0);
}

// ------------------------------------------------------------------ display
// One digit of seven segments, leaning a little. GHOST draws what stays visible of the unlit ones.
enum { GHOST = -2, NONE = -1 };
static void digit(float x, float y, float w, float h, float t, int value) {
    if (value == NONE) return;
    static const unsigned char kLit[10] = {0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F};
    const float g = t * 0.12f, m = h / 2, k = t / 2;
    const auto put = [&](int bit, float x0, float y0, float x1, float y1) {        // from one tip of the segment to the other
        if (value != GHOST && !(kLit[value] >> bit & 1)) return;
        float p[6][2];
        if (y0 == y1) { const float q[6][2] = {{x0 + g, y0}, {x0 + g + k, y0 - k}, {x1 - g - k, y0 - k}, {x1 - g, y0}, {x1 - g - k, y0 + k}, {x0 + g + k, y0 + k}}; memcpy(p, q, sizeof(p)); }
        else { const float q[6][2] = {{x0, y0 + g}, {x0 + k, y0 + g + k}, {x0 + k, y1 - g - k}, {x0, y1 - g}, {x0 - k, y1 - g - k}, {x0 - k, y0 + g + k}}; memcpy(p, q, sizeof(p)); }
        for (auto &v : p) v[0] += (y + h - v[1]) * 0.07f;
        canvas_polygon(p, 6, value == GHOST ? s_ghost : INK);
    };
    const float l = x + k, r = x + w - k, a = y + k, b = y + m, d = y + h - k;
    put(0, l, a, r, a); put(1, r, a, r, b); put(2, r, b, r, d); put(3, l, d, r, d); put(4, l, b, l, d); put(5, l, a, l, b); put(6, l, b, r, b);
}
static float number(float x, float y, float w, float h, float t, int value, int digits, int zeros) {     // returns the end x
    for (int i = digits - 1, p = 1; i >= 0; i--, p *= 10) digit(x + i * (w + t * 0.9f), y, w, h, t, value < 0 ? value : value >= p || p == 1 || zeros ? value / p % 10 : (int)NONE);
    return x + digits * (w + t * 0.9f);
}
static void degrees(float x, float y, float h) {          // the unit, drawn like the digits
    canvas_ring(x + h * 0.16f, y + h * 0.16f, h * 0.17f, h * 0.09f, INK);
    const float t = h * 0.13f, l = x + h * 0.5f, r = l + h * 0.42f;
    canvas_line(r, y + t / 2, l + t, y + t / 2, t, INK); canvas_line(l, y + t * 1.2f, l, y + h - t * 1.2f, t, INK); canvas_line(l + t, y + h - t / 2, r, y + h - t / 2, t, INK);
}

static void draw_glass(Rgb light) {
    s_glass = light; s_ghost = blend(light, INK, 0.075f); s_faint = blend(light, INK, 0.62f);
    canvas_frame(72, 72, 1188, 728, 30, 400, RUBBER);
    canvas_frame(96, 96, 1140, 680, 14, 400, light);
    canvas_rect(110, 96, 1112, 6, blend(light, INK, 0.22f)); canvas_rect(110, 102, 1112, 5, blend(light, INK, 0.1f));
}

// The curve, in the squares of a dot matrix.
static void draw_trend(const AppState &s) {
    enum { CELL = 5, COLS = (R - L) / CELL, ROWS = 28, Y0 = BOTTOM - ROWS * CELL };
    const float *celsius = kit_curve(s);
    const auto row = [](float t) { const int r = (int)((100 - t) * ROWS / 70); return r < 0 ? 0 : r > ROWS - 1 ? ROWS - 1 : r; };
    canvas_rect(L, Y0, COLS * CELL - 1, ROWS * CELL - 1, s_ghost);
    for (int c = 0; c <= COLS; c++) canvas_rect(L + c * CELL - 1, Y0, 1, ROWS * CELL, s_glass);
    for (int r = 0; r <= ROWS; r++) canvas_rect(L, Y0 + r * CELL - 1, COLS * CELL, 1, s_glass);
    const auto dot = [&](int c, int r) { canvas_rect(L + c * CELL, Y0 + r * CELL, CELL - 1, CELL - 1, INK); };
    if (s.temp_ok || s.temp_max) for (int c = 0; c < COLS; c += 4) { dot(c, row((float)s.limit_c)); dot(c + 1, row((float)s.limit_c)); }
    int before = -1;
    for (int c = 0; c < COLS; c++) {
        const int i = c * HIST_MAX / COLS;
        if (i >= s.hist_n) break;
        if (!celsius[i]) { before = -1; continue; }
        const int r = row(celsius[i]);
        for (int k = before < 0 ? r : r < before ? r : before + 1; k <= (before < 0 ? r : r < before ? before - 1 : r); k++) dot(c, k);
        if (r == before) dot(c, r);
        before = r;
    }
}

static void draw_loads(const AppState &s, int y) {
    static const int kNames[] = {P_GPU, S_CPU, S_RAM};
    int value = 0;
    for (int id : kNames) if (canvas_text_width(F_DOTS, T(id)) > value) value = canvas_text_width(F_DOTS, T(id));
    value += L + 18;
    KitLoad loads[3];
    const int n = kit_loads(s, loads);
    for (int i = 0; i < n; i++, y += 46) {
        const KitLoad &l = loads[i];
        canvas_text(F_DOTS, L, y, INK, T(l.name));
        const int end = l.done ? canvas_text_right(F_DOTS, R, y, INK, kit_errors(l.errors)) : (int)R;
        if (l.errors) canvas_rect(end, y + 5, R - end, 5, INK);
        if (value + canvas_text_width(F_DOTS, l.value) + 6 <= end) canvas_text(F_DOTS, value, y, l.ok ? INK : s_faint, l.value);
    }
}

// ------------------------------------------------------------------ front panel
static float angle(float i) { return (-60 + 40 * i) * 0.0174533f; }
static void draw_knob(float position) {
    canvas_ring(KNOB_X, KNOB_Y, 158, 158, RUBBER);
    canvas_ring(KNOB_X, KNOB_Y, 158, 5, RUBBER_LIGHT);
    const float a = angle(position), dx = sinf(a), dy = -cosf(a);
    canvas_line(KNOB_X - dx * 94, KNOB_Y - dy * 94, KNOB_X + dx * 94, KNOB_Y + dy * 94, 98, RUBBER_LIGHT);
    canvas_line(KNOB_X - dx * 94, KNOB_Y - dy * 94, KNOB_X + dx * 94, KNOB_Y + dy * 94, 84, 0x383C3A);
    canvas_line(KNOB_X + dx * 66, KNOB_Y + dy * 66, KNOB_X + dx * 122, KNOB_Y + dy * 122, 12, CASE);
}

// Everything that stays put on a screen: panel, labels, leads, glass.
static void draw_case(const AppState &s, Kind kind, Rgb light) {
    canvas_rect(0, 0, CANVAS_W, CANVAS_H, CASE);
    canvas_rect(0, 0, CANVAS_W, 14, 0xFBD35B); canvas_rect(0, CANVAS_H - 14, CANVAS_W, 14, CASE_DARK);
    canvas_text_centre(F_CASE_BIG, KNOB_X, 116, PRINT, "Fournaise");
    // Rotary switch
    static const char *const kLabel[K_COUNT] = {0, "CPU", "GPU", "RAM"};
    for (int i = 0; i < K_COUNT; i++) {
        const float a = angle((float)i), dx = sinf(a), dy = -cosf(a);
        canvas_line(KNOB_X + dx * 176, KNOB_Y + dy * 176, KNOB_X + dx * 192, KNOB_Y + dy * 192, 7, PRINT);
        const char *text = i ? kLabel[i] : T(M_ALL);
        const int on = i == (int)kind, w = canvas_text_width(F_CASE_BIG, text), x = KNOB_X + (int)(dx * (208 + w / 2 + (on ? 14 : 0))), y = KNOB_Y + (int)(dy * 236) + 16;
        if (on) canvas_frame((float)x - w / 2 - 14, (float)y - 44, (float)w + 28, 56, 10, 40, PRINT);
        canvas_text_centre(F_CASE_BIG, x, y, on ? CASE : PRINT, text);
    }
    canvas_ring(KNOB_X + 5, KNOB_Y + 9, 160, 160, CASE_DARK);
    // One socket per part, with a lead when it is under test
    static const struct { Kind part; Rgb lead, light; } kSocket[3] = {{K_CPU, 0xC8321F, 0xE9705C}, {K_GPU, 0x2B2D2C, 0x5A5F5C}, {K_RAM, 0x1F5FA8, 0x5E9BE0}};
    canvas_text_centre(F_CASE, KNOB_X, 684, PRINT, kit_console(s));
    for (int i = 0; i < 3; i++) {
        const float x = KNOB_X - 160.0f + i * 160, y = 826;
        const int in = kind_wants(kind, kSocket[i].part) && (kSocket[i].part != K_GPU || s.gpu_ready);
        canvas_text_centre(F_CASE, (int)x, 758, PRINT, kLabel[i + 1]);
        canvas_ring(x, y, 50, 50, RUBBER); canvas_ring(x, y, 50, 6, kSocket[i].lead);
        canvas_ring(x, y, 21, 21, 0x0E0F0E); canvas_ring(x, y, 21, 5, 0xB9B6A6);
        if (!in) continue;
        canvas_line(x, y + 60, x + (i - 1) * 26.0f, 1100, 26, kSocket[i].lead);
        canvas_frame(x - 33, y - 33, 66, 150, 26, 80, kSocket[i].lead);
        canvas_frame(x - 20, y - 22, 9, 122, 4, 9, kSocket[i].light);
        for (int k = 0; k < 3; k++) canvas_rect((int)x - 26, (int)y + 68 + k * 14, 52, 5, blend(kSocket[i].lead, 0, 0.35f));
    }
    draw_glass(light);
}

// Four keys under the display: the buttons of the controller, with what each one does printed below.
static void key(int i, unsigned which, const char *name, const char *text) {
    const int x = 72 + i * 303, w = 279;
    canvas_frame((float)x + 3, KEYS + 6, (float)w, 66, 16, 60, CASE_DARK);
    canvas_frame((float)x, KEYS, (float)w, 66, 16, 60, RUBBER);
    if (name) { const int k = canvas_text_width(F_CASE, name) + 20; kit_key(F_CASE, x + (w - k) / 2, KEYS + 43, name, WHITE); }
    else if (which) kit_button(x + w / 2 - 22, KEYS + 47, which, WHITE, 22);
    if (text) canvas_text_centre(F_CASE, x + w / 2, KEYS + 108, PRINT, text);
}

// ------------------------------------------------------------------ menu
static void draw_menu(const AppState &s) {
    char b[200];
    const uint32_t backdrop = 0x3E7E300u + (uint32_t)s.sel * 2 + (s.gpu_ready > 0) + ((uint32_t)lang_get() << 4);
    if (!canvas_restore(backdrop)) {
        draw_case(s, (Kind)s.sel, GLASS);
        number(L, 198, 132, 230, 34, GHOST, 3, 0); number(790, 200, 60, 100, 15, GHOST, 2, 0); number(790, 328, 60, 100, 15, GHOST, 2, 0);
        canvas_keep(backdrop);
    }
    draw_knob(g_motion.row);
    canvas_text(F_DOTS, L, 164, INK, kit_kind(s.sel));
    snprintf(b, sizeof(b), T(P_VERSION), APP_VERSION);
    canvas_text_right(F_DOTS, R, 164, s_faint, b);
    const float end = number(L, 198, 132, 230, 34, s.temp_ok ? s.temp_now : (int)NONE, 3, 0);
    if (s.temp_ok) degrees(end + 6, 200, 92);
    // Settings, in small digits
    const float dx = number(790, 200, 60, 100, 15, kDurations[s.dur_idx], 2, 0);
    canvas_triangle(744, 250, 766, 236, 766, 264, INK);
    canvas_text(F_DOTS, (int)dx + 14, 299, INK, "min");
    canvas_triangle(dx + 122, 250, dx + 100, 236, dx + 100, 264, INK);
    const float lx = number(790, 328, 60, 100, 15, (int)(g_motion.limit + 0.5f), 2, 0);
    kit_key(F_DOTS, 694, 392, "L1", INK); kit_key(F_DOTS, (int)lx + 98, 392, "R1", INK);
    degrees(lx + 14, 330, 62);
    int notices[3];
    const int n = kit_notices(s, notices);
    if (n) {
        int lines = 0;
        for (int i = 0; i < n; i++) lines += canvas_text_lines(F_DOTS, R - L - 48, T(notices[i]));
        const int line = lines > 5 ? 42 : 46;                                           // three warnings fill the display
        for (int i = 0, y = lines > 5 ? 470 : 486; i < n; i++) {
            const char *text = T(notices[i]);
            canvas_frame(L, (float)y - 33, 34, 38, 6, 30, INK); canvas_text(F_DOTS, L + 5, y, s_glass, "!");
            canvas_text_wrap(F_DOTS, L + 48, y, R - L - 48, line, INK, text);
            y += canvas_text_lines(F_DOTS, R - L - 48, text) * line + 6;
        }
    } else {
        canvas_text_wrap(F_DOTS, L, 490, R - L, 46, INK, T(P_D_FULL + s.sel));
        // The temperature against the limit, as the bar of an analogue meter
        const auto at = [](float t) { return L + 10 + (int)((t - 30) * (R - L - 20) / 70); };
        for (int t = 30; t <= 100; t += 10) { canvas_rect(at((float)t) - 2, 676, 4, t % 20 ? 12 : 20, INK); if (t % 20 == 0 && t < 100) { snprintf(b, sizeof(b), "%d", t); canvas_text_centre(F_DOTS, at((float)t), 664, INK, b); } }
        for (int x = L + 10; x < R - 14; x += 14) canvas_rect(x, 702, 10, 40, x < at((float)s.temp_now) ? INK : s_ghost);
        const float lim = (float)at(g_motion.limit);
        canvas_triangle(lim, 700, lim - 13, 676, lim + 13, 676, INK);
    }
    if (s.sel == K_GPU && !s.gpu_ready) key(0, 0, 0, T(S_UNAVAILABLE)); else key(0, BTN_CROSS, 0, T(P_START));
    key(1, BTN_TRIANGLE, 0, T(S_LANG_NAME)); key(2, BTN_SQUARE, 0, T(P_DIAG)); key(3, 0, "OPTIONS", kit_skin(s));
}

// ------------------------------------------------------------------ test
static void draw_run(const AppState &s) {
    char b[64];
    const uint32_t backdrop = 0x3E7E200u + (uint32_t)s.kind * 2 + (s.over_count > 0) + ((uint32_t)lang_get() << 4);
    s_glass = s.over_count ? 0xF0A58E : GLASS; s_ghost = blend(s_glass, INK, 0.075f); s_faint = blend(s_glass, INK, 0.62f);
    if (!canvas_restore(backdrop)) {
        draw_case(s, s.kind, s_glass);
        draw_knob((float)s.kind);
        number(L, 198, 132, 230, 34, GHOST, 3, 0); number(790, 200, 60, 100, 15, GHOST, 2, 0); number(790 + 2 * 73.5f + 30, 200, 60, 100, 15, GHOST, 2, 0);
        key(0, BTN_CIRCLE, 0, T(P_STOP)); key(1, 0, 0, 0); key(2, 0, 0, 0); key(3, 0, 0, 0);
        canvas_keep(backdrop);
    }
    canvas_text(F_DOTS, L, 164, INK, kit_kind(s.kind));
    snprintf(b, sizeof(b), T(P_LIMIT), s.limit_c);
    canvas_text_right(F_DOTS, R, 164, INK, s.temp_ok ? b : T(S_UNREADABLE));
    const float end = number(L, 198, 132, 230, 34, s.temp_ok ? s.temp_now : (int)NONE, 3, 0);
    if (s.temp_ok) degrees(end + 6, 200, 92);
    int m = 0, sec = 0;
    sscanf(s.timer, "%d:%d", &m, &sec);
    const float x = number(790, 200, 60, 100, 15, m, 2, 1);
    canvas_frame(x + 8, 224, 14, 14, 2, 14, INK); canvas_frame(x + 5, 264, 14, 14, 2, 14, INK);
    number(x + 30, 200, 60, 100, 15, sec, 2, 1);
    canvas_text(F_DOTS, 790, 356, INK, kit_total(s));
    snprintf(b, sizeof(b), T(P_MAX), s.temp_max);
    if (s.temp_max) canvas_text(F_DOTS, 790, 414, INK, b);
    draw_loads(s, 484);
    draw_trend(s);
}

// ------------------------------------------------------------------ result
static void draw_result(const AppState &s) {
    static const Rgb kLight[4] = {0x8EDB86, 0xF7C955, 0xF58C74, GLASS};
    char b[96];
    draw_case(s, s.kind, blend(GLASS, kLight[s.result], g_motion.wipe));
    draw_knob((float)s.kind);
    snprintf(b, sizeof(b), "%s, ", kit_kind(s.kind));
    strncat(b, kit_held(s), sizeof(b) - strlen(b) - 1);
    canvas_text_right(F_DOTS, R, 162, INK, b);
    canvas_text(F_DOTS_BIG, L, 320, INK, kit_verdict(s));
    canvas_text_wrap(F_DOTS, L, 376, R - L, 44, INK, s.why);
    draw_loads(s, 482);
    draw_trend(s);
    if (s.temp_max) { snprintf(b, sizeof(b), T(P_MAX), s.temp_max); strncat(b, "\xC2\xA0°C", sizeof(b) - strlen(b) - 1); }
    else snprintf(b, sizeof(b), "%s %s", T(S_TEMPERATURE), T(S_UNREADABLE));
    const int w = canvas_text_width(F_DOTS, b);                                      // under the curve
    canvas_rect(R - w - 24, BOTTOM - 54, w + 20, 46, s_glass);
    canvas_text(F_DOTS, R - w - 14, BOTTOM - 18, INK, b);
    key(0, BTN_CROSS, 0, T(P_BACK)); key(1, 0, 0, 0); key(2, 0, 0, 0); key(3, 0, 0, 0);
    canvas_text(F_CASE, 84, 1018, SOFT, kit_report(s));
}

// ------------------------------------------------------------------ diagnostics
static void draw_diag(const AppState &s) {
    canvas_rect(0, 0, CANVAS_W, CANVAS_H, CASE);
    canvas_text(F_CASE_BIG, 96, 84, PRINT, T(P_DIAG));
    canvas_text_right(F_CASE, 1824, 84, PRINT, kit_console(s));
    canvas_text(F_CASE, 96 + canvas_text_width(F_CASE_BIG, T(P_DIAG)) + 24, 84, SOFT, "Fournaise " APP_VERSION);
    canvas_frame(72, 108, 1776, 868, 26, 500, RUBBER);
    canvas_frame(90, 126, 1740, 832, 12, 500, GLASS);
    KitRow rows[KIT_ROWS];
    const int count = kit_diagnostics(s, rows);
    int y = 174;
    for (int i = 0; i < count; i++, y += 40) {
        canvas_text(F_SMALL, 118, y, 0x55624C, T(rows[i].name));
        canvas_text(F_SMALL, 440, y, INK, rows[i].value);
    }
    canvas_rect(118, y - 14, 1684, 3, 0x8F9B7E);
    y += 32;
    const int room = (940 - y) / 34 + 1, n = bootlog_count();
    for (int i = n > room ? n - room : 0; i < n; i++, y += 34) canvas_text(F_SMALL, 118, y, INK, bootlog_line(i));
    canvas_text(F_CASE, kit_button(96, 1026, BTN_CIRCLE, PRINT, 18), 1026, PRINT, T(P_BACK));
}

void meter_draw(const AppState &s, uint64_t) {
    if (s.scr == SCR_MENU) draw_menu(s);
    else if (s.scr == SCR_RUN) draw_run(s);
    else if (s.scr == SCR_RESULT) draw_result(s);
    else draw_diag(s);
}
