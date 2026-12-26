// Skin "Motherboard". The screen is a printed circuit: on the left the parts under test, lit when the
// chosen test loads them, with the temperature marked on the main chip; on the right what the board
// has to say, in silkscreen. The temperature curve is a gold trace, the verdict an inspection label.
#include "skin_kit.h"
#include "video.h"

static const Rgb MASK = 0x0C5A3B, MASK_DARK = 0x084A2F, COPPER = 0x15704A, GOLD = 0xE6BB5A, GOLD_DARK = 0xA67E2E, SILK = 0xF1F5EC, DIM = 0xA9CFBA,
                 CHIP = 0x1C2022, CHIP_EDGE = 0x33393C, MARK = 0xD5DAD6, TIN = 0xBFC9CC, HOLE = 0x062A1B, RED = 0xFF6A4D, LED_OFF = 0x24513E;
enum { LEFT = 96, RIGHT = 1824, COL = 1010, FOOT = 1026, APU_X = 306, APU_Y = 322, APU = 420, G_TOP = 150, G_BOTTOM = 548, G_LEFT = COL + 58 };

// ------------------------------------------------------------------ the board
struct Part { int x, y, w, h; };
static const Part kRam[8] = {{326, 122, 170, 104}, {536, 122, 170, 104}, {832, 342, 104, 170}, {832, 552, 104, 170},
                             {536, 838, 170, 104}, {326, 838, 170, 104}, {96, 552, 104, 170}, {96, 342, 104, 170}};

// Seven traces from a memory chip to the main one, with the usual 45 degree shift.
static void bus(int k, float thick, Rgb c) {
    const Part &r = kRam[k];
    const int across = r.w > r.h, first = across ? (r.x < 516 ? 0 : 1) : (r.y < 532 ? 0 : 1);
    for (int i = 0; i < 7; i++) {
        const float a = (float)((across ? r.x : r.y) + 25 + i * 20), b = (float)((across ? APU_X : APU_Y) + 28 + first * 206 + i * 26), shift = fabsf(b - a);
        const float from = across ? (r.y < APU_Y ? r.y + r.h : r.y) : (r.x < APU_X ? r.x + r.w : r.x), to = across ? (r.y < APU_Y ? APU_Y : APU_Y + APU) : (r.x < APU_X ? APU_X : APU_X + APU);
        const float way = to > from ? 1.0f : -1.0f, turn = from + way * (fabsf(to - from) - shift) / 2;
        if (across) { canvas_line(a, from, a, turn, thick, c); canvas_line(a, turn, b, turn + way * shift, thick, c); canvas_line(b, turn + way * shift, b, to, thick, c); }
        else { canvas_line(from, a, turn, a, thick, c); canvas_line(turn, a, turn + way * shift, b, thick, c); canvas_line(turn + way * shift, b, to, b, thick, c); }
    }
}

static void pad(float x, float y, float r, Rgb c) { canvas_ring(x, y, r, r * 0.55f, c); canvas_ring(x, y, r * 0.45f, r, HOLE); }

static void draw_board(void) {
    if (canvas_restore(0xB0A2D)) return;
    canvas_rect(0, 0, CANVAS_W, CANVAS_H, MASK);
    // Traces that only pass by, under the solder mask, between the two halves of the screen.
    for (int i = 0; i < 4; i++) {
        const float x = 954.0f + i * 13;
        canvas_line(x, -10, x, 300 + i * 6.0f, 5, COPPER); canvas_line(x, 300 + i * 6.0f, x + 16, 316 + i * 6.0f, 5, COPPER);
        canvas_line(x + 16, 316 + i * 6.0f, x + 16, 700 - i * 6.0f, 5, COPPER); canvas_line(x + 16, 700 - i * 6.0f, x, 716 - i * 6.0f, 5, COPPER); canvas_line(x, 716 - i * 6.0f, x, 930 + i * 12.0f, 5, COPPER);
        canvas_ring(x, 930 + i * 12.0f, 9, 9, COPPER); canvas_ring(x, 930 + i * 12.0f, 4, 4, HOLE);
    }
    static const float kVia[][2] = {{60, 372}, {60, 408}, {60, 656}, {60, 692}, {1874, 300}, {1874, 336}, {1874, 372}, {1874, 700}, {1874, 736}};
    for (const auto &v : kVia) { canvas_ring(v[0], v[1], 10, 10, COPPER); canvas_ring(v[0], v[1], 4, 4, HOLE); }
    // Small parts in the corners: capacitors, quartz, coils, a memory
    static const float kCan[][3] = {{160, 190, 46}, {222, 268, 30}};
    for (const auto &c : kCan) {
        canvas_ring(c[0], c[1], c[2] + 9, 3, SILK); canvas_ring(c[0], c[1], c[2], c[2], TIN); canvas_ring(c[0], c[1], c[2], 4, 0x8E9A9E);
        canvas_clip((int)(c[0] - c[2]), (int)(c[1] - c[2]), (int)(c[0] - c[2] * 0.45f), (int)(c[1] + c[2])); canvas_ring(c[0], c[1], c[2] - 3, c[2], 0x4B565A); canvas_clip_off();
    }
    canvas_frame(772, 158, 142, 62, 31, 31, TIN); canvas_frame(780, 166, 126, 46, 23, 3, 0x8E9A9E); canvas_frame(762, 148, 162, 82, 40, 3, SILK);
    for (int i = 0; i < 3; i++) { canvas_rect(776 + i * 48, 262, 12, 20, TIN); canvas_rect(788 + i * 48, 262, 16, 20, 0x9A7B4F); canvas_rect(804 + i * 48, 262, 12, 20, TIN); }
    for (int i = 0; i < 2; i++) { canvas_frame(112 + i * 96.0f, 806 + i * 62.0f, 78, 78, 14, 39, 0x3B4144); canvas_ring(151 + i * 96.0f, 845 + i * 62.0f, 26, 4, 0x555D60); canvas_frame(104 + i * 96.0f, 798 + i * 62.0f, 94, 94, 8, 3, SILK); }
    for (int i = 0; i < 4; i++) { canvas_rect(784 + i * 30, 838, 12, 94, TIN); }
    canvas_rect(774, 850, 122, 70, CHIP); canvas_ring(790, 904, 6, 6, CHIP_EDGE); canvas_frame(764, 828, 142, 114, 4, 3, SILK);
    static const float kHole[][2] = {{40, 40}, {1880, 40}, {40, 1040}, {1880, 1040}};
    for (const auto &h : kHole) { canvas_ring(h[0], h[1], 26, 12, GOLD_DARK); canvas_ring(h[0], h[1], 15, 15, HOLE); }
    for (int k = 0; k < 8; k++) bus(k, 6, COPPER);
    // Memory chips
    for (const Part &r : kRam) {
        const int across = r.w > r.h;
        for (int i = 0; i < 7; i++) {
            const int at = (across ? r.x : r.y) + 19 + i * 20;
            if (across) { canvas_rect(at, r.y - 8, 12, 8, TIN); canvas_rect(at, r.y + r.h, 12, 8, TIN); } else { canvas_rect(r.x - 8, at, 8, 12, TIN); canvas_rect(r.x + r.w, at, 8, 12, TIN); }
        }
        canvas_rect(r.x, r.y, r.w, r.h, CHIP);
        canvas_rect(r.x, r.y, r.w, 3, CHIP_EDGE); canvas_rect(r.x, r.y, 3, r.h, CHIP_EDGE);
    }
    // Main chip: substrate, small capacitors, lid
    canvas_frame(APU_X - 12, APU_Y - 12, APU + 24, APU + 24, 6, 3, SILK);
    canvas_triangle(APU_X - 34, APU_Y - 34, APU_X - 14, APU_Y - 34, APU_X - 34, APU_Y - 14, SILK);
    canvas_rect(APU_X, APU_Y, APU, APU, 0x123F2D);
    for (int i = 0; i < 9; i++) for (int side = 0; side < 4; side++) {
        const int a = 34 + i * 41, x = side == 0 ? APU_X + 12 : side == 1 ? APU_X + APU - 26 : APU_X + a, y = side == 2 ? APU_Y + 12 : side == 3 ? APU_Y + APU - 26 : APU_Y + a;
        canvas_rect(x, y, side < 2 ? 14 : 22, side < 2 ? 22 : 14, TIN);
        canvas_rect(x + (side < 2 ? 0 : 6), y + (side < 2 ? 6 : 0), side < 2 ? 14 : 10, side < 2 ? 10 : 14, 0x9A7B4F);
    }
    canvas_frame(APU_X + 38, APU_Y + 38, APU - 76, APU - 76, 10, 400, CHIP);
    canvas_frame(APU_X + 38, APU_Y + 38, APU - 76, APU - 76, 10, 3, CHIP_EDGE);
    canvas_keep(0xB0A2D);
}

static void led(float x, float y, Rgb c, int on) {
    if (on) canvas_glow(x, y, 44, c, 0.55f);
    canvas_frame(x - 15, y - 9, 30, 18, 3, 9, TIN);
    canvas_frame(x - 9, y - 9, 18, 18, 2, 9, on ? c : LED_OFF);
}

// `kind`: which parts are at work or about to be. `number`: what is marked on the chip.
static void draw_parts(const AppState &s, Kind kind, const char *number, const char *under, Rgb c) {
    draw_board();
    const int ram = kind_wants(kind, K_RAM), live = s.scr == SCR_RUN;
    for (int k = 0; ram && k < 8; k++) bus(k, 6, GOLD);
    const int busy = live ? (int)((s.fig.ram_mb / 32) % 8) : -1;
    for (int k = 0; k < 8; k++) {
        const Part &r = kRam[k];
        const Rgb text = ram ? MARK : 0x6A7274;
        canvas_text_centre(F_SILK, r.x + r.w / 2, r.y + r.h / 2 + 12, text, "RAM");
        if (ram) canvas_ring((float)r.x + r.w - 17, (float)r.y + 17, 7, 7, s.fig.ram_err ? RED : busy < 0 || busy == k ? 0x6BF08E : 0x2E7A4A);
    }
    // The two halves of the main chip
    static const Kind kHalf[2] = {K_CPU, K_GPU};
    for (int i = 0; i < 2; i++) {
        const int on = kind_wants(kind, kHalf[i]) && (i == 0 || s.gpu_ready), x = APU_X + 62 + i * 152;
        canvas_frame((float)x, APU_Y + 60, 144, 48, 6, on ? 24.0f : 2.5f, on ? GOLD : 0x59605F);
        canvas_text_centre(F_SILK, x + 72, APU_Y + 97, on ? CHIP : 0x8B9391, kit_parts(kHalf[i]));
    }
    canvas_text_centre(F_SILK_HUGE, APU_X + APU / 2, APU_Y + 298, c, number);
    canvas_text_centre(F_SILK, APU_X + APU / 2, APU_Y + 356, c, under);
    canvas_text(F_SILK_BIG, LEFT, 84, SILK, kit_console(s));
}

static int hint(int x, unsigned which, const char *text) { return canvas_text(F_SILK, kit_button(x, FOOT, which, DIM, 18), FOOT, DIM, text) + 44; }

// ------------------------------------------------------------------ menu
static void draw_menu(const AppState &s) {
    char b[200], number[16];
    snprintf(number, sizeof(number), "%d", s.temp_now);
    draw_parts(s, (Kind)s.sel, s.temp_ok ? number : "", s.temp_ok ? "°C" : T(S_UNREADABLE), s.temp_ok ? MARK : RED);
    snprintf(b, sizeof(b), T(P_VERSION), APP_VERSION);
    canvas_text_right(F_SILK, RIGHT, 84, DIM, b);
    int notices[3];
    const int n = kit_notices(s, notices), top = n == 3 ? 392 : 322;                // three warnings push the rest down
    if (!n) canvas_text(F_SILK_TIME, COL - 6, 208, SILK, "Fournaise");
    for (int i = 0; i < n; i++) {                          // repair labels, stuck on the board
        canvas_rect(COL, 108 + i * 80, RIGHT - COL, 74, 0xF4E9C6);
        const char *text = T(notices[i]);
        canvas_text_wrap(F_SMALL, COL + 16, (canvas_text_width(F_SMALL, text) < RIGHT - COL - 32 ? 154 : 138) + i * 80, RIGHT - COL - 32, 32, 0x9B2413, text);
    }
    for (int i = 0; i < K_COUNT; i++) {
        const int y = top + i * 62, on = i == s.sel;
        pad(COL + 20, (float)y - 17, 20, on ? GOLD : COPPER);
        const int x = canvas_text(F_SILK_BIG, COL + 62, y, on ? SILK : DIM, kit_kind(i));
        canvas_text(F_SILK, x + 22, y, DIM, kit_parts(i));
    }
    canvas_ring(COL + 20, top - 17 + g_motion.row * 62, 13, 13, TIN);               // a drop of solder in the chosen hole
    // Duration: a row of switches, one of them up
    const int y0 = top + 292;
    canvas_rect(COL, y0, 300, 90, 0x1D4E9E);
    canvas_rect(COL, y0, 300, 4, 0x3B70C4);
    for (int i = 0; i < DURATION_COUNT; i++) {
        const int x = COL + 22 + i * 70, up = i == s.dur_idx;
        canvas_rect(x, y0 + 14, 46, 62, 0x123164);
        canvas_rect(x + 5, up ? y0 + 19 : y0 + 45, 36, 26, SILK);
        snprintf(b, sizeof(b), "%d", kDurations[i]);
        canvas_text_centre(F_SILK, x + 23, y0 - 14, up ? SILK : DIM, b);
    }
    canvas_text(F_SILK, COL + 300, y0 - 14, DIM, "min");
    const float ay = y0 + 45.0f;
    canvas_triangle(COL + 316, ay, COL + 336, ay - 12, COL + 336, ay + 12, SILK); canvas_triangle(COL + 374, ay, COL + 354, ay - 12, COL + 354, ay + 12, SILK);
    // Limit: a trimmer whose screw turns
    const float cx = 1500, cy = ay, angle = -2.2f + (g_motion.limit - 60) / 35 * 4.4f, dx = sinf(angle), dy = -cosf(angle);
    canvas_frame(cx - 48, cy - 48, 96, 96, 6, 48, 0x1D4E9E);
    canvas_ring(cx, cy, 36, 36, GOLD); canvas_ring(cx, cy, 36, 3, GOLD_DARK);
    canvas_line(cx - dx * 24, cy - dy * 24, cx + dx * 24, cy + dy * 24, 9, GOLD_DARK);
    canvas_ring(cx + dx * 27, cy + dy * 27, 5, 5, CHIP);
    snprintf(b, sizeof(b), T(P_LIMIT), (int)(g_motion.limit + 0.5f));
    canvas_text(F_SILK, 1570, (int)ay - 12, SILK, b);
    kit_key(F_SILK, 1570, (int)ay + 40, "L1", SILK); kit_key(F_SILK, 1644, (int)ay + 40, "R1", SILK);
    if (n < 3) canvas_text_wrap(F_SILK, COL, 782, RIGHT - COL, 42, DIM, T(P_D_FULL + s.sel));
    if (s.sel == K_GPU && !s.gpu_ready) canvas_text(F_SILK_BIG, COL, 958, RED, T(P_NO_START));
    else canvas_text(F_SILK_BIG, kit_button(COL, 958, BTN_CROSS, SILK, 28), 958, SILK, T(P_START));
    const int x = hint(hint(LEFT, BTN_TRIANGLE, T(S_LANG_NAME)), BTN_SQUARE, T(P_DIAG));
    canvas_text(F_SILK, kit_key(F_SILK, x, FOOT, "OPTIONS", DIM) + 14, FOOT, DIM, kit_skin(s));
}

// ------------------------------------------------------------------ curve
static float y_of(float celsius) {
    const float t = celsius < 30 ? 30 : celsius > 100 ? 100 : celsius;
    return G_BOTTOM - (t - 30) * (G_BOTTOM - G_TOP) / 70;
}
static float x_of(float sample) { return G_LEFT + (RIGHT - G_LEFT) * sample / HIST_MAX; }

static void draw_curve(const AppState &s, float head) {
    char b[32];
    canvas_tint(G_LEFT, G_TOP, RIGHT - G_LEFT, G_BOTTOM - G_TOP, MASK_DARK, 230);
    canvas_frame(G_LEFT, G_TOP, RIGHT - G_LEFT, G_BOTTOM - G_TOP, 0, 3, SILK);
    for (int t = 40; t < 100; t += 20) {
        const int y = (int)y_of((float)t);
        for (int x = G_LEFT + 14; x < RIGHT - 10; x += 26) canvas_rect(x, y - 1, 8, 3, COPPER);
        snprintf(b, sizeof(b), "%d", t);
        canvas_text_right(F_SILK, G_LEFT - 12, y + 11, DIM, b);
    }
    if (s.temp_max || s.temp_ok) {                         // keep-out area above the limit
        const int y = (int)y_of((float)s.limit_c);
        canvas_hatch(G_LEFT + 3, G_TOP + 3, RIGHT - G_LEFT - 6, y - G_TOP - 3, 16, 0x7A5A35);
        canvas_rect(G_LEFT, y - 2, RIGHT - G_LEFT, 4, RED);
        snprintf(b, sizeof(b), T(P_LIMIT), s.limit_c);
        const int w = canvas_text_width(F_SILK, b);
        canvas_rect(RIGHT - w - 26, y - 44, w + 23, 38, MASK_DARK);
        canvas_text(F_SILK, RIGHT - w - 14, y - 14, RED, b);
    }
    static float h[HIST_MAX];
    const float *celsius = kit_curve(s);
    for (int i = 0; i < s.hist_n; i++) h[i] = celsius[i] ? y_of(celsius[i]) : 0;
    const float step = (float)(RIGHT - G_LEFT) / HIST_MAX;
    canvas_curve(G_LEFT, step, h, s.hist_n, 16, HOLE);
    canvas_curve(G_LEFT, step, h, s.hist_n, 9, GOLD);
    if (s.scr == SCR_RUN && s.temp_ok) pad(head, y_of((float)s.temp_now), 17, GOLD);
    const int peak = kit_peak(s);
    if (s.scr == SCR_RESULT && peak >= 0) pad(x_of((float)peak), y_of((float)s.temp_max), 17, GOLD);
    if (!s.temp_ok && !s.temp_max) canvas_text_centre(F_SILK, (G_LEFT + RIGHT) / 2, (G_TOP + G_BOTTOM) / 2 + 30, RED, T(S_UNREADABLE));
}

// ------------------------------------------------------------------ test
static void draw_run(const AppState &s, uint64_t now) {
    char number[16], under[48];
    snprintf(number, sizeof(number), "%d", s.temp_now);
    snprintf(under, sizeof(under), T(P_MAX), s.temp_max);
    char unit[64];
    snprintf(unit, sizeof(unit), "°C, %s", under);
    draw_parts(s, s.kind, s.temp_ok ? number : "", s.temp_ok ? unit : T(S_UNREADABLE), s.temp_ok && !s.over_count ? MARK : RED);
    canvas_text_right(F_SILK, RIGHT, 84, SILK, kit_kind(s.kind));
    const float done = (float)(now - s.t_start) / (float)(s.t_end - s.t_start);
    draw_curve(s, G_LEFT + (RIGHT - G_LEFT) * (done > 1 ? 1 : done));
    const int x = canvas_text(F_SILK_TIME, COL - 4, 682, SILK, s.timer);
    canvas_text(F_SILK_BIG, x + 26, 682, DIM, kit_total(s));
    KitLoad loads[3];
    const int n = kit_loads(s, loads);
    for (int i = 0; i < n; i++) {
        const KitLoad &l = loads[i];
        const int y = 768 + i * 66;
        led(COL + 15, (float)y - 12, l.errors ? RED : l.ok ? 0x6BF08E : 0xFFC23C, l.done || !l.ok);
        canvas_text(F_SILK, COL + 48, y, SILK, T(l.name));
        const int end = l.done ? canvas_text_right(F_SILK, RIGHT, y, l.errors ? RED : DIM, kit_errors(l.errors)) - 14 : (int)RIGHT;
        if (COL + 312 + canvas_text_width(F_SILK, l.value) <= end) canvas_text(F_SILK, COL + 312, y, l.ok ? SILK : 0xFFC23C, l.value);
    }
    hint(LEFT, BTN_CIRCLE, T(P_STOP));
}

// ------------------------------------------------------------------ result
static void draw_result(const AppState &s) {
    static const Rgb kInk[4] = {0x0F7A45, 0xB26A00, 0xC22A17, 0x3A4A52};
    const Rgb ink = kInk[s.result];
    char number[16], under[64];
    snprintf(number, sizeof(number), "%d", s.temp_max);
    snprintf(under, sizeof(under), "°C %s", kit_max());
    draw_parts(s, s.kind, s.temp_max ? number : "", s.temp_max ? under : T(S_UNREADABLE), s.temp_max ? MARK : RED);
    char title[160];
    snprintf(title, sizeof(title), "%s, ", kit_kind(s.kind));
    strncat(title, kit_held(s), sizeof(title) - strlen(title) - 1);
    canvas_text_right(F_SILK, RIGHT, 84, SILK, title);
    draw_curve(s, 0);
    // The inspection label comes down on the board.
    const int h = (int)(384 * g_motion.wipe), y0 = 588;
    canvas_clip(0, y0, CANVAS_W, y0 + h);
    canvas_rect(COL + 7, y0 + 7, RIGHT - COL, 384, MASK_DARK);
    canvas_rect(COL, y0, RIGHT - COL, 384, 0xF7F4E8);
    canvas_rect(COL, y0, RIGHT - COL, 136, ink);
    canvas_text(F_SILK_TIME, COL + 26, y0 + 114, 0xFFFFFF, kit_verdict(s));
    canvas_text_wrap(F_SMALL, COL + 28, y0 + 172, RIGHT - COL - 56, 32, CHIP, s.why);
    KitLoad loads[3];
    const int n = kit_loads(s, loads);
    for (int i = 0; i < n; i++) {
        const KitLoad &l = loads[i];
        const int y = y0 + 262 + i * 49;
        canvas_rect(COL + 28, y - 38, RIGHT - COL - 56, 2, 0xD5CFB9);
        canvas_text(F_SILK, COL + 28, y, CHIP, T(l.name));
        const int end = l.done ? canvas_text_right(F_SILK, RIGHT - 28, y, l.errors ? 0xC22A17 : 0x6A6F68, kit_errors(l.errors)) - 14 : RIGHT - 28;
        if (COL + 290 + canvas_text_width(F_SILK, l.value) <= end) canvas_text(F_SILK, COL + 290, y, l.ok ? CHIP : 0xB26A00, l.value);
    }
    canvas_clip_off();
    hint(LEFT, BTN_CROSS, T(P_BACK));
    canvas_text_right(F_SMALL, RIGHT, FOOT, DIM, kit_report(s));
}

// ------------------------------------------------------------------ diagnostics
static void draw_diag(const AppState &s) {
    canvas_rect(0, 0, CANVAS_W, CANVAS_H, MASK);
    canvas_frame(48, 26, CANVAS_W - 96, CANVAS_H - 52, 12, 3, SILK);
    const int x = canvas_text(F_SILK_BIG, LEFT, 90, SILK, T(P_DIAG));
    canvas_text(F_SILK, x + 28, 90, DIM, "Fournaise " APP_VERSION);
    canvas_text_right(F_SILK, RIGHT, 90, SILK, kit_console(s));
    KitRow rows[KIT_ROWS];
    const int count = kit_diagnostics(s, rows);
    int y = 152;
    for (int i = 0; i < count; i++, y += 42) {
        canvas_text(F_SMALL, LEFT, y, DIM, T(rows[i].name));
        canvas_text(F_SMALL, 420, y, rows[i].bad ? RED : SILK, rows[i].value);
    }
    canvas_rect(LEFT, y - 14, RIGHT - LEFT, 3, COPPER);
    y += 34;
    const int room = (980 - y) / 34 + 1, n = bootlog_count();
    for (int i = n > room ? n - room : 0; i < n; i++, y += 34) canvas_text(F_SMALL, LEFT, y, SILK, bootlog_line(i));
    hint(LEFT, BTN_CIRCLE, T(P_BACK));
}

void board_draw(const AppState &s, uint64_t now) {
    if (s.scr == SCR_MENU) draw_menu(s);
    else if (s.scr == SCR_RUN) draw_run(s, now);
    else if (s.scr == SCR_RESULT) draw_result(s);
    else draw_diag(s);
}
