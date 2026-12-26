// Skin "Thermal camera". The board as an infrared camera would show it. The picture is computed from
// the one temperature that is read, and says so: it is an illustration, not a second measurement.
// The parts loaded by the test are the ones that glow, and the curve is a strip of the same colours.
#include "skin_kit.h"
#include "video.h"

enum { LEFT = 96, RIGHT = 1824, FOOT = 1026, CELL = 8, GW = CANVAS_W / CELL + 1, GH = CANVAS_H / CELL + 1, LO = 22, HI = 100,
       BAR_X = 1748, BAR_W = 34, BAR_TOP = 150, BAR_BOTTOM = 800, S_TOP = 872, S_BOTTOM = 976 };
static const Rgb WHITE = 0xFFFFFF, DIM = 0xC9BBD6, SHADE = 0x07020F, RED = 0xFF5A48, AMBER = 0xFFC44D;

// ------------------------------------------------------------------ colours
static uint32_t s_iron[256], s_grey[256];
static void draw_palette(void) {
    static const struct { float at; int r, g, b; } kStop[] = {{0, 6, 2, 18}, {0.10f, 24, 8, 66}, {0.26f, 88, 12, 140}, {0.44f, 172, 22, 124}, {0.60f, 226, 66, 48}, {0.74f, 248, 134, 18}, {0.88f, 253, 208, 62}, {1, 255, 252, 228}};
    for (int i = 0; i < 256; i++) {
        const float t = i / 255.0f;
        int k = 0;
        while (t > kStop[k + 1].at) k++;
        const float f = (t - kStop[k].at) / (kStop[k + 1].at - kStop[k].at);
        const auto mix = [&](int a, int b) { return (uint32_t)((float)a + (float)(b - a) * f + 0.5f); };
        s_grey[i] = 0xFF000000u | (uint32_t)(10 + i * 3 / 5) * 0x010101u;
        s_iron[i] = 0xFF000000u | mix(kStop[k].r, kStop[k + 1].r) << 16 | mix(kStop[k].g, kStop[k + 1].g) << 8 | mix(kStop[k].b, kStop[k + 1].b);
    }
}
static Rgb colour(float celsius) {
    const int i = (int)((celsius - LO) * 255 / (HI - LO));
    return s_iron[i < 0 ? 0 : i > 255 ? 255 : i] & 0xFFFFFF;
}

// ------------------------------------------------------------------ picture
enum { M_BOARD, M_CPU, M_GPU, M_RAM, M_POWER, M_HALO, MAPS };
static float s_map[MAPS][GH][GW];
static float ramp(float v, float soft) { const float t = v / soft * 0.5f + 0.5f; return t <= 0 ? 0 : t >= 1 ? 1 : t * t * (3 - 2 * t); }
static float box(float x, float y, float x0, float y0, float x1, float y1, float soft) { return ramp(x - x0, soft) * ramp(x1 - x, soft) * ramp(y - y0, soft) * ramp(y1 - y, soft); }

static void prepare(void) {
    if (s_iron[255]) return;
    draw_palette();
    for (int j = 0; j < GH; j++) for (int i = 0; i < GW; i++) {
        const float x = (float)i * CELL, y = (float)j * CELL;
        float board = box(x, y, 850, 96, 1690, 850, 40);
        for (int k = 0; k < 4; k++) { const float dx = x - (k & 1 ? 1650 : 890), dy = y - (k & 2 ? 812 : 134), d = dx * dx + dy * dy; if (d < 900) board *= d / 900; }     // cold screw holes
        board *= 0.86f + 0.14f * box(x, y, 880, 600, 940, 840, 14) + 0.10f * (((int)(x / 40) + (int)(y / 56)) % 3 == 0);
        s_map[M_BOARD][j][i] = board;
        s_map[M_CPU][j][i] = box(x, y, 1010, 210, 1250, 520, 34);
        s_map[M_GPU][j][i] = box(x, y, 1250, 210, 1490, 520, 34);
        float ram = 0, power = 0;
        for (int k = 0; k < 8; k++) ram += box(x, y, 975.0f + (k % 4) * 142, 616.0f + (k / 4) * 104, 1081.0f + (k % 4) * 142, 688.0f + (k / 4) * 104, 26);
        for (int k = 0; k < 5; k++) { const float dx = x - 1590, dy = y - 226 - k * 68, d = (dx * dx + dy * dy) / 1300; power += d < 1 ? (1 - d) : 0; }
        s_map[M_RAM][j][i] = ram; s_map[M_POWER][j][i] = power;
        const float hx = (x - 1250) / 330, hy = (y - 365) / 270;
        s_map[M_HALO][j][i] = expf(-(hx * hx + hy * hy));
    }
}

// `t`: the hottest point, 0 when nothing could be read. The board is then drawn in grey, since no colour
// would be true. `seed` changes the grain, once per refresh.
static void draw_picture(const AppState &s, Kind kind, float t, unsigned seed) {
    prepare();
    const uint32_t *shade = t > 0 ? s_iron : s_grey;
    if (t <= 0) t = 62;
    const int busy = s.scr != SCR_MENU, cpu = busy && kind_wants(kind, K_CPU), gpu = busy && kind_wants(kind, K_GPU) && s.use_gpu, ram = busy && kind_wants(kind, K_RAM);
    const float w[MAPS] = {0.24f, cpu ? 0.62f : 0.40f, gpu ? 0.62f : 0.40f, ram ? 0.46f : 0.16f, cpu || gpu ? 0.42f : 0.12f, 0.38f};
    static int heat[GH][GW];                              // palette index, 16.16 fixed point
    const float scale = 255.0f / (HI - LO) * 65536;
    for (int j = 0; j < GH; j++) for (int i = 0; i < GW; i++) {
        float v = 0;
        for (int m = 0; m < MAPS; m++) v += w[m] * s_map[m][j][i];
        if (v > 1) v = 1;
        seed = seed * 1664525u + 1013904223u;
        const float grain = (float)(seed >> 24) / 255 - 0.5f, c = 24 + (t - 24) * v + grain * 1.1f;
        const float at = (c - LO) * scale;
        heat[j][i] = at < 0 ? 0 : at > 255.0f * 65536 ? 255 * 65536 : (int)at;
    }
    for (int y = 0; y < CANVAS_H; y++) {
        const int j = y / CELL, f = y % CELL;
        uint32_t *out = &g_canvas[y * CANVAS_W];
        int a = heat[j][0] + (heat[j + 1][0] - heat[j][0]) * f / CELL;
        for (int i = 0; i + 1 < GW; i++) {
            const int b = heat[j][i + 1] + (heat[j + 1][i + 1] - heat[j][i + 1]) * f / CELL, step = (b - a) / CELL;
            for (int k = 0; k < CELL; k++) out[i * CELL + k] = shade[(a + step * k) >> 16];
            a = b;
        }
    }
}

// ------------------------------------------------------------------ overlay
// White on a coloured picture: every text comes with its own shadow.
static int text(FontId f, int x, int y, Rgb c, const char *b) {
#ifdef CANVAS_TRACE
    const auto keep = g_text_trace; g_text_trace = 0;
#endif
    canvas_text(f, x + 2, y + 3, SHADE, b);
#ifdef CANVAS_TRACE
    g_text_trace = keep;
#endif
    return canvas_text(f, x, y, c, b);
}
static int text_right(FontId f, int x, int y, Rgb c, const char *b) { const int at = x - canvas_text_width(f, b); text(f, at, y, c, b); return at; }
static int hint(int x, unsigned which, const char *b) { return text(F_HEAT, kit_button(x, FOOT, which, WHITE, 18), FOOT, WHITE, b) + 44; }

// Corners of a measuring area.
static void area(float x0, float y0, float x1, float y1) {
    for (int pass = 0; pass < 2; pass++) {
        const Rgb c = pass ? WHITE : SHADE;
        const float o = pass ? 0 : 2, t = 5, l = 44;
        for (int k = 0; k < 4; k++) {
            const float x = (k & 1 ? x1 : x0) + o, y = (k & 2 ? y1 : y0) + o, dx = k & 1 ? -l : l, dy = k & 2 ? -l : l;
            canvas_line(x, y, x + dx, y, t, c); canvas_line(x, y, x, y + dy, t, c);
        }
    }
}
// The crosshair on the main chip, dark once the picture under it is nearly white.
static void spot(const AppState &s, int hottest, const char *label) {
    const float x = 1250, y = 365;
    const int bright = hottest > 86;
    for (int pass = bright; pass < 2; pass++) {
        const Rgb c = pass && !bright ? WHITE : SHADE;
        const float o = pass ? 0 : 2;
        canvas_ring(x + o, y + o, 22, 4, c);
        canvas_line(x - 44 + o, y + o, x - 14 + o, y + o, 4, c); canvas_line(x + 14 + o, y + o, x + 44 + o, y + o, 4, c);
        canvas_line(x + o, y - 44 + o, x + o, y - 14 + o, 4, c); canvas_line(x + o, y + 14 + o, x + o, y + 44 + o, 4, c);
    }
    if (!label) return;
    canvas_tint((int)x + 56, (int)y - 32, canvas_text_width(F_HEAT_BIG, label) + 28, 64, SHADE, 150);
    canvas_text(F_HEAT_BIG, (int)x + 70, (int)y + 18, s.temp_ok || s.temp_max ? WHITE : RED, label);
}

static void scale_bar(const AppState &s, float limit, float now) {
    char b[16];
    canvas_rect(BAR_X - 4, BAR_TOP - 4, BAR_W + 8, BAR_BOTTOM - BAR_TOP + 8, SHADE);
    for (int y = BAR_TOP; y < BAR_BOTTOM; y++) canvas_rect(BAR_X, y, BAR_W, 1, colour(HI - (float)(y - BAR_TOP) * (HI - LO) / (BAR_BOTTOM - BAR_TOP)));
    const auto y_of = [](float t) { return BAR_BOTTOM - (int)((t - LO) * (BAR_BOTTOM - BAR_TOP) / (HI - LO)); };
    text_right(F_HEAT, BAR_X + BAR_W, BAR_TOP - 18, WHITE, "100 °C");
    text_right(F_HEAT, BAR_X + BAR_W, BAR_BOTTOM + 38, WHITE, "22 °C");
    if (s.temp_ok || s.temp_max) {
        const int y = y_of(limit);
        canvas_rect(BAR_X - 14, y - 2, BAR_W + 28, 5, WHITE);
        snprintf(b, sizeof(b), "%d", (int)(limit + 0.5f));
        text_right(F_HEAT, BAR_X - 24, y + 11, WHITE, b);
    }
    if (now > 0) { const float y = (float)y_of(now > HI ? HI : now); canvas_triangle(BAR_X + BAR_W + 6, y, BAR_X + BAR_W + 28, y - 13, BAR_X + BAR_W + 28, y + 13, WHITE); }
}

// The whole duration as a strip: height and colour both follow the temperature.
static void strip(const AppState &s, int shown) {
    canvas_tint(LEFT, S_TOP, RIGHT - LEFT, S_BOTTOM - S_TOP, SHADE, 170);
    const float *celsius = kit_curve(s);
    for (int x = LEFT; x < RIGHT; x++) {
        const int i = (x - LEFT) * HIST_MAX / (RIGHT - LEFT);
        if (i >= s.hist_n || !celsius[i]) continue;
        const int h = (int)((celsius[i] - LO) * (S_BOTTOM - S_TOP) / (HI - LO));
        canvas_rect(x, S_BOTTOM - h, 1, h, colour(celsius[i]));
        canvas_rect(x, S_BOTTOM - h - 2, 1, 4, WHITE);
    }
    if (!shown) return;
    const int y = S_BOTTOM - (s.limit_c - LO) * (S_BOTTOM - S_TOP) / (HI - LO);
    for (int x = LEFT; x < RIGHT; x += 18) canvas_rect(x, y - 1, 10, 3, WHITE);
}

static void loads(const AppState &s, int y, int step) {
    static const int kNames[] = {P_GPU, S_CPU, S_RAM};
    int value = 0;
    for (int id : kNames) if (canvas_text_width(F_HEAT, T(id)) > value) value = canvas_text_width(F_HEAT, T(id));
    KitLoad l[3];
    const int n = kit_loads(s, l), right = 860;
    for (int i = 0; i < n; i++, y += step) {
        text(F_HEAT, LEFT, y, DIM, T(l[i].name));
        const int end = l[i].done ? text_right(F_HEAT, right, y, l[i].errors ? RED : DIM, kit_errors(l[i].errors)) - 14 : right;
        if (LEFT + value + 26 + canvas_text_width(F_HEAT, l[i].value) <= end) text(F_HEAT, LEFT + value + 26, y, l[i].ok ? WHITE : AMBER, l[i].value);
    }
}
static void caption(int read) { if (read) text_right(F_HEAT, 1690, 852, DIM, T(H_SIMULATED)); }

// ------------------------------------------------------------------ menu
static void draw_menu(const AppState &s, unsigned seed) {
    char b[200];
    draw_picture(s, (Kind)s.sel, s.temp_ok ? (float)s.temp_now : 0, seed);
    text(F_HEAT, LEFT, 84, WHITE, kit_console(s));
    snprintf(b, sizeof(b), T(P_VERSION), APP_VERSION);
    text_right(F_HEAT, 1690, 84, DIM, b);
    // The area moves to the parts that the chosen test loads
    static const float kArea[K_COUNT + 1][4] = {{930, 160, 1650, 808}, {992, 190, 1250, 540}, {1250, 190, 1508, 540}, {946, 592, 1540, 808}, {946, 592, 1540, 808}};
    const int k = (int)g_motion.row;
    const float f = g_motion.row - k;
    float a[4];
    for (int i = 0; i < 4; i++) a[i] = kArea[k][i] + (kArea[k + 1][i] - kArea[k][i]) * f;
    area(a[0], a[1], a[2], a[3]);
    if (s.temp_ok) snprintf(b, sizeof(b), "%d °C", s.temp_now); else snprintf(b, sizeof(b), "%s", T(S_UNREADABLE));
    spot(s, s.temp_ok ? s.temp_now : 0, b);
    scale_bar(s, g_motion.limit, s.temp_ok ? (float)s.temp_now : 0);
    caption(s.temp_ok);

    int notices[3];
    const int n = kit_notices(s, notices);
    if (!n) text(F_HEAT_TIME, LEFT - 6, 226, WHITE, "Fournaise");
    for (int i = 0, y = 132; i < n; i++, y += 80) {
        canvas_tint(LEFT, y, 760, 74, 0xB3190A, 225);
        canvas_text_wrap(F_SMALL, LEFT + 16, y + (canvas_text_width(F_SMALL, T(notices[i])) < 728 ? 46 : 32), 728, 32, WHITE, T(notices[i]));
    }
    const int top = n == 3 ? 446 : 344;
    for (int i = 0; i < K_COUNT; i++) {
        const int y = top + i * 68, on = i == s.sel;
        const int x = text(F_HEAT_BIG, LEFT + 34, y, on ? WHITE : DIM, kit_kind(i));
        text(F_HEAT, x + 20, y, DIM, kit_parts(i));
    }
    for (int i = 0; i < 46; i++) canvas_rect(LEFT, top - 40 + (int)(g_motion.row * 68) + i, 12, 1, colour(98 - i * 0.9f));      // white hot at the top
    if (n < 3) canvas_text_wrap(F_HEAT, LEFT, 624, 760, 42, DIM, T(P_D_FULL + s.sel));
    // Settings
    const int y = 806;
    canvas_triangle(LEFT, y - 17, LEFT + 20, y - 30, LEFT + 20, y - 4, WHITE);
    snprintf(b, sizeof(b), "%d min", (int)(g_motion.minutes + 0.5f));
    const int e = text(F_HEAT_BIG, LEFT + 34, y, WHITE, b);
    canvas_triangle((float)e + 34, y - 17, (float)e + 14, y - 30, (float)e + 14, y - 4, WHITE);
    const int kx = kit_key(F_HEAT, 420, y - 4, "L1", WHITE);
    snprintf(b, sizeof(b), T(P_LIMIT), (int)(g_motion.limit + 0.5f));
    kit_key(F_HEAT, text(F_HEAT, kx + 16, y - 4, WHITE, b) + 16, y - 4, "R1", WHITE);
    if (s.sel == K_GPU && !s.gpu_ready) text(F_HEAT_BIG, LEFT, 916, AMBER, T(P_NO_START));
    else text(F_HEAT_BIG, kit_button(LEFT, 916, BTN_CROSS, WHITE, 28), 916, WHITE, T(P_START));
    const int x = hint(hint(LEFT, BTN_TRIANGLE, T(S_LANG_NAME)), BTN_SQUARE, T(P_DIAG));
    text(F_HEAT, kit_key(F_HEAT, x, FOOT, "OPTIONS", WHITE) + 14, FOOT, WHITE, kit_skin(s));
}

// ------------------------------------------------------------------ test
static void draw_run(const AppState &s, uint64_t now, unsigned seed) {
    char b[64];
    draw_picture(s, s.kind, s.temp_ok ? (float)s.temp_now : 0, seed);
    text(F_HEAT, LEFT, 84, WHITE, kit_console(s));
    text_right(F_HEAT, 1690, 84, WHITE, kit_kind(s.kind));
    spot(s, s.temp_ok ? s.temp_now : 0, 0);
    scale_bar(s, (float)s.limit_c, s.temp_ok ? (float)s.temp_now : 0);
    caption(s.temp_ok);
    if (s.temp_ok) {
        snprintf(b, sizeof(b), "%d", s.temp_now);
        const int end = text(F_HEAT_HUGE, LEFT - 12, 334, s.over_count ? RED : WHITE, b);
        text(F_HEAT_TIME, end + 12, 214, WHITE, "°C");
        snprintf(b, sizeof(b), T(P_MAX), s.temp_max);
        text(F_HEAT_BIG, end + 18, 334, DIM, b);
    } else text(F_HEAT_TIME, LEFT, 260, RED, T(S_UNREADABLE));
    const int x = text(F_HEAT_TIME, LEFT - 4, 494, WHITE, s.timer);
    text(F_HEAT_BIG, x + 24, 494, DIM, kit_total(s));
    loads(s, 594, 58);
    strip(s, s.temp_ok || s.temp_max);
    const float done = (float)(now - s.t_start) / (float)(s.t_end - s.t_start);
    canvas_rect(LEFT + (int)((RIGHT - LEFT) * (done > 1 ? 1 : done)) - 1, S_TOP - 8, 4, S_BOTTOM - S_TOP + 16, WHITE);
    hint(LEFT, BTN_CIRCLE, T(P_STOP));
    snprintf(b, sizeof(b), "%d min", s.minutes);
    text_right(F_HEAT, RIGHT, FOOT, DIM, b);
}

// ------------------------------------------------------------------ result
static void draw_result(const AppState &s, unsigned seed) {
    static const Rgb kPlate[4] = {0x12804A, 0xB87400, 0xC22316, 0x33405C};
    char b[200];
    draw_picture(s, s.kind, (float)s.temp_max, seed);
    text(F_HEAT, LEFT, 84, WHITE, kit_console(s));
    snprintf(b, sizeof(b), "%s, ", kit_kind(s.kind));
    strncat(b, kit_held(s), sizeof(b) - strlen(b) - 1);
    text_right(F_HEAT, 1690, 84, WHITE, b);
    if (s.temp_max) { snprintf(b, sizeof(b), T(P_MAX), s.temp_max); strncat(b, " °C", sizeof(b) - strlen(b) - 1); } else snprintf(b, sizeof(b), "%s", T(S_UNREADABLE));
    spot(s, s.temp_max, b);
    scale_bar(s, (float)s.limit_c, (float)s.temp_max);
    caption(s.temp_max);
    canvas_clip(0, 0, LEFT + (int)(760 * g_motion.wipe), CANVAS_H);
    canvas_rect(LEFT, 148, 760, 190, kPlate[s.result]);
    canvas_text(F_HEAT_TIME, LEFT + 28, 286, WHITE, kit_verdict(s));
    canvas_clip_off();
    canvas_text_wrap(F_HEAT, LEFT, 400, 760, 44, WHITE, s.why);
    loads(s, 548, 60);
    strip(s, s.temp_max > 0);
    hint(LEFT, BTN_CROSS, T(P_BACK));
    text_right(F_SMALL, RIGHT, FOOT, DIM, kit_report(s));
}

// ------------------------------------------------------------------ diagnostics
static void draw_diag(const AppState &s) {
    prepare();
    canvas_rect(0, 0, CANVAS_W, CANVAS_H, 0x12062E);
    for (int x = 0; x < CANVAS_W; x++) canvas_rect(x, 0, 1, 10, colour(LO + (float)x * (HI - LO) / CANVAS_W));
    const int x = text(F_HEAT_BIG, LEFT, 90, WHITE, T(P_DIAG));
    text(F_HEAT, x + 24, 90, DIM, "Fournaise " APP_VERSION);
    text_right(F_HEAT, RIGHT, 90, WHITE, kit_console(s));
    KitRow rows[KIT_ROWS];
    const int count = kit_diagnostics(s, rows);
    int y = 152;
    for (int i = 0; i < count; i++, y += 40) {
        canvas_text(F_SMALL, LEFT, y, DIM, T(rows[i].name));
        canvas_text(F_SMALL, 420, y, rows[i].bad ? RED : WHITE, rows[i].value);
    }
    canvas_rect(LEFT, y - 14, RIGHT - LEFT, 2, 0x58268C);
    y += 32;
    const int room = (980 - y) / 34 + 1, n = bootlog_count();
    for (int i = n > room ? n - room : 0; i < n; i++, y += 34) canvas_text(F_SMALL, LEFT, y, WHITE, bootlog_line(i));
    hint(LEFT, BTN_CIRCLE, T(P_BACK));
}

void thermal_draw(const AppState &s, uint64_t now) {
    const unsigned seed = (unsigned)(now / 1000000) * 2654435761u + 1;
    if (s.scr == SCR_MENU) draw_menu(s, seed);
    else if (s.scr == SCR_RUN) draw_run(s, now, seed);
    else if (s.scr == SCR_RESULT) draw_result(s, seed);
    else draw_diag(s);
}
