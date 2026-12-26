// Skin "BIOS". Everything is a character in a cell, as in the set-up and memory-test programs of old PCs:
// 80 columns of 24 x 48 pixels, the sixteen colours of the time, and a help panel on the right.
#include "skin_kit.h"
#include "video.h"

static const Rgb BLUE = 0x0000AA, GREY = 0xAAAAAA, WHITE = 0xFFFFFF, YELLOW = 0xFFFF55, RED = 0xAA0000, BLACK = 0x000000, CYAN = 0x55FFFF, GREEN = 0x00AA00, LIME = 0x55FF55, PINK = 0xFF5555, DARK = 0x5555FF;
enum { CW = 24, CH = 48, TOP = 12 };

static int put(int col, int row, Rgb c, const char *text) { return canvas_text(F_SCREEN, col * CW, TOP + row * CH + 36, c, text) / CW; }     // returns the next column
static int put_right(int col, int row, Rgb c, const char *text) { return canvas_text_right(F_SCREEN, col * CW, TOP + row * CH + 36, c, text) / CW; }
static void fill(int col, int row, int w, int h, Rgb c) { canvas_rect(col * CW, TOP + row * CH, w * CW, h * CH, c); }
static int width(const char *text) { return canvas_text_width(F_SCREEN, text) / CW; }
static void wrap(int col, int row, int w, Rgb c, const char *text) { canvas_text_wrap(F_SCREEN, col * CW, TOP + row * CH + 36, w * CW, CH, c, text); }

// The empty part of a bar.
static void track(int col, int row, int w) {
    char b[50 * 3 + 1];
    for (int i = 0; i < w; i++) memcpy(b + i * 3, "▒", 3);
    b[w * 3] = 0;
    put(col, row, DARK, b);
}

// Lines go through the middle of the cells, doubled for the frames.
static void rule(int col, int row, int w, Rgb c) { canvas_rect(col * CW, TOP + row * CH + 22, w * CW, 3, c); }
static void frame(int col, int row, int w, int h, Rgb c) {
    for (int k = 0; k < 2; k++) canvas_frame(col * CW + 6.0f + k * 9, TOP + row * CH + 15.0f + k * 9, w * CW - 12.0f - k * 18, h * CH - 30.0f - k * 18, 0, 3, c);
}

static void draw_top(const AppState &s) {
    canvas_rect(0, 0, CANVAS_W, CANVAS_H, BLUE);
    fill(3, 1, 74, 1, GREY);
    put(4, 1, BLACK, "Fournaise " APP_VERSION);
    put_right(76, 1, BLACK, kit_console(s));
}
static int legend(int col, int row, const char *mark, const char *text, Rgb key, Rgb c) { return put(put(col, row, key, mark) + 1, row, c, text) + 3; }
static int arrows(int col, int row, int upright, const char *text, Rgb key, Rgb c) {
    static const char *const kUpDown[] = {".....#.....", "....###....", "...#####...", "..#######..", "...........", "...........", "..#######..", "...#####...", "....###....", ".....#....."};
    static const char *const kSides[] = {"...........", "...#...#...", "..##...##..", ".###...###.", "####...####", ".###...###.", "..##...##..", "...#...#...", "...........", "..........."};
    canvas_art(upright ? kUpDown : kSides, 10, "#", &key, col * CW + 6, TOP + row * CH + 9, 3, 0);
    return put(col + 3, row, c, text) + 3;
}
// The face buttons, two cells wide: a font this narrow would squash them.
static int button(int col, int row, unsigned which, const char *text, Rgb key, Rgb c) {
    kit_button_dots(col * CW + 6, TOP + row * CH + 7, which, key);
    return put(col + 3, row, c, text) + 3;
}

// ------------------------------------------------------------------ menu
static void draw_menu(const AppState &s) {
    char b[200];
    draw_top(s);
    frame(3, 2, 74, 16, WHITE);
    canvas_rect(50 * CW + 10, TOP + 2 * CH + 27, 3, 15 * CH - 8, WHITE);
    for (int i = 0; i < K_COUNT; i++) {
        const int on = i == s.sel, row = 4 + i;
        if (on) fill(5, row, 44, 1, RED);
        put(6, row, on ? WHITE : YELLOW, kit_kind(i));
        put_right(48, row, on ? WHITE : GREY, kit_parts(i));
    }
    rule(5, 8, 44, DARK);
    put(6, 9, YELLOW, T(S_ELAPSED));
    snprintf(b, sizeof(b), "[%d min]", kDurations[s.dur_idx]);
    put(32, 9, WHITE, b);
    put_right(48, 9, CYAN, "◄ ►");
    snprintf(b, sizeof(b), T(P_LIMIT), s.limit_c);
    b[strcspn(b, "0123456789")] = 0;                       // "Stops at"
    put(6, 10, YELLOW, b);
    snprintf(b, sizeof(b), "[%d °C]", s.limit_c);
    put(32, 10, WHITE, b);
    put_right(48, 10, CYAN, "L1 R1");
    rule(5, 11, 44, DARK);
    put(6, 12, YELLOW, T(S_TEMPERATURE));
    if (s.temp_ok) snprintf(b, sizeof(b), "%d °C", s.temp_now); else snprintf(b, sizeof(b), "%s", T(S_UNREADABLE));
    put(32, 12, s.temp_ok ? WHITE : PINK, b);
    // The temperature between 30 and 100 degrees, with the limit
    const int x0 = 6 * CW, w = 42 * CW, y = TOP + 14 * CH;
    track(6, 14, 42);
    if (s.temp_ok) canvas_rect(x0, y, (s.temp_now - 30) * w / 70, CH, LIME);
    canvas_rect(x0 + (s.limit_c - 30) * w / 70, y - 6, 6, CH + 12, PINK);
    put(6, 15, GREY, "30"); put_right(48, 15, GREY, "100");
    // Help panel
    int notices[3];
    const int n = kit_notices(s, notices);
    if (!n) wrap(52, 4, 23, WHITE, T(P_D_FULL + s.sel));
    for (int i = 0, row = 4; i < n; i++) {
        const char *text = T(notices[i]);
        wrap(52, row, 23, i & 1 ? WHITE : YELLOW, text);
        row += canvas_text_lines(F_SCREEN, 23 * CW, text) + (n < 3);
    }
    const int blocked = s.sel == K_GPU && !s.gpu_ready;
    int col = arrows(4, 18, 1, T(S_TEST), WHITE, GREY);
    col = arrows(col, 18, 0, T(S_ELAPSED), WHITE, GREY);
    if (blocked) put(col, 18, PINK, T(P_NO_START)); else button(col, 18, BTN_CROSS, T(P_START), WHITE, YELLOW);
    col = button(4, 19, BTN_TRIANGLE, T(S_LANG_NAME), WHITE, GREY);
    col = button(col, 19, BTN_SQUARE, T(P_DIAG), WHITE, GREY);
    legend(col, 19, "OPTIONS", kit_skin(s), WHITE, GREY);
}

// ------------------------------------------------------------------ curve, one character wide per step
static void draw_graph(const AppState &s, int row, int rows) {
    enum { FIRST = 8, WIDE = 69 };
    const float *celsius = kit_curve(s);
    const int y1 = TOP + (row + rows) * CH, h = rows * CH;
    const auto y_of = [&](float t) { return y1 - (int)((t < 30 ? 0 : t > 100 ? 70 : t - 30) * h / 70); };
    for (int t = 40; t <= 100; t += 20) {
        char b[8];
        snprintf(b, sizeof(b), "%d", t);
        const int y = y_of((float)t);
        if (t < 100 || rows > 5) canvas_text_right(F_SCREEN, (FIRST - 1) * CW, y + 14 + (t == 100 ? 16 : 0), GREY, b);
        for (int c = 0; c < WIDE; c++) canvas_rect((FIRST + c) * CW + 9, y, 6, 3, DARK);
    }
    for (int c = 0; c < WIDE; c++) {
        const int i = c * HIST_MAX / WIDE;
        if (i >= s.hist_n || !celsius[i]) continue;
        const int top = (y_of(celsius[i]) - TOP) / 6 * 6 + TOP;                      // eighths of a character
        const int hot = celsius[i] >= s.limit_c;
        canvas_rect((FIRST + c) * CW, top, CW, y1 - top, hot ? RED : 0x00AAAA);
        canvas_rect((FIRST + c) * CW, top, CW, 6, hot ? PINK : CYAN);
    }
    if (s.temp_ok || s.temp_max) canvas_rect(FIRST * CW, y_of((float)s.limit_c) - 2, WIDE * CW, 4, PINK);
    canvas_rect(FIRST * CW, y1, WIDE * CW, 3, GREY);
    if (!s.temp_ok && !s.temp_max) put(FIRST + 24, row + rows / 2, PINK, T(S_UNREADABLE));
}

static void draw_loads(const AppState &s, int row, Rgb name, Rgb value, Rgb quiet, Rgb bad) {
    KitLoad loads[3];
    const int n = kit_loads(s, loads);
    for (int i = 0; i < n; i++) {
        const KitLoad &l = loads[i];
        put(5, row + i, name, T(l.name));
        put(22, row + i, l.ok ? value : bad, l.value);
        if (l.done) put_right(75, row + i, l.errors ? bad : quiet, kit_errors(l.errors));
    }
}

static void big(int col, int row, Rgb c, const char *text) { canvas_text(F_SCREEN_BIG, col * CW, TOP + row * CH + 144, c, text); }

// ------------------------------------------------------------------ test
static void draw_run(const AppState &s, uint64_t now) {
    char b[120];
    draw_top(s);
    const float done = (float)(now - s.t_start) / (float)(s.t_end - s.t_start);
    const int percent = (int)(100 * (done > 1 ? 1 : done));
    put(5, 3, YELLOW, T(S_K_FULL + s.kind));
    const int col = put(5, 4, WHITE, s.timer);
    put(col + 1, 4, GREY, kit_total(s));
    snprintf(b, sizeof(b), "%d%%", percent);
    put_right(54, 4, WHITE, b);
    track(5, 5, 49);
    fill(5, 5, 49 * percent / 100, 1, LIME);
    if (s.temp_ok) {
        const Rgb c = s.over_count ? PINK : YELLOW;
        snprintf(b, sizeof(b), "%d", s.temp_now);
        const int end = 58 + 4 * width(b);
        big(58, 2, c, b);
        put(end + 1, 3, c, "°C");
        snprintf(b, sizeof(b), T(P_MAX), s.temp_max);
        if (s.temp_now < 100) put(end + 1, 5, GREY, b);
    } else { put(58, 3, YELLOW, T(S_TEMPERATURE)); put(58, 4, PINK, T(S_UNREADABLE)); }
    rule(4, 6, 72, DARK);
    draw_loads(s, 7, YELLOW, WHITE, GREY, PINK);
    rule(4, 10, 72, DARK);
    draw_graph(s, 11, 7);
    fill(3, 19, 74, 1, GREY);
    button(4, 19, BTN_CIRCLE, T(P_STOP), RED, BLACK);
    snprintf(b, sizeof(b), T(P_LIMIT), s.limit_c);
    if (s.temp_ok) put_right(76, 19, BLACK, b);
}

// ------------------------------------------------------------------ result
static void draw_result(const AppState &s) {
    static const struct { Rgb box, text, value, quiet, bad; } kLook[4] = {
        {GREEN, WHITE, WHITE, 0xCFF5CF, YELLOW}, {0xAA5500, WHITE, WHITE, 0xFFE3C2, YELLOW}, {RED, WHITE, WHITE, 0xFFC9C9, YELLOW}, {0x008888, WHITE, WHITE, 0xC9F3F3, YELLOW}};
    const auto &look = kLook[s.result];
    char b[200];
    draw_top(s);
    draw_graph(s, 14, 4);
    canvas_tint(5 * CW, TOP + 3 * CH, 73 * CW, 10 * CH + 24, BLACK, 150);                 // the shadow of the box
    fill(3, 2, 74, 11, look.box);
    frame(3, 2, 74, 11, WHITE);
    // Written over the frame: the test above, the report below
    snprintf(b, sizeof(b), " %s, ", kit_kind(s.kind));
    strncat(b, kit_held(s), sizeof(b) - strlen(b) - 2);
    strcat(b, " ");
    fill(5, 2, width(b), 1, look.box);
    put(5, 2, WHITE, b);
    snprintf(b, sizeof(b), " %s ", kit_report(s));
    fill(5, 12, width(b), 1, look.box);
    put(5, 12, look.quiet, b);
    big(5, 3, look.text, kit_verdict(s));
    if (s.temp_max) {
        snprintf(b, sizeof(b), "%d", s.temp_max);
        big(61, 3, look.text, b);
        put(70, 4, look.quiet, "°C"); put(70, 6, look.quiet, kit_max());
    }
    wrap(5, 7, 70, look.text, s.why);
    draw_loads(s, 9, look.text, look.value, look.quiet, look.bad);
    fill(3, 19, 74, 1, GREY);
    button(4, 19, BTN_CROSS, T(P_BACK), RED, BLACK);
}

// ------------------------------------------------------------------ diagnostics
static void draw_diag(const AppState &s) {
    draw_top(s);
    KitRow rows[KIT_ROWS];
    const int count = kit_diagnostics(s, rows);
    int row = 3;
    for (int i = 0; i < count; i++) {
        put(4, row, YELLOW, T(rows[i].name));
        wrap(22, row, 54, rows[i].bad ? PINK : WHITE, rows[i].value);
        row += canvas_text_lines(F_SCREEN, 54 * CW, rows[i].value);
    }
    rule(4, row++, 72, DARK);
    const int room = 19 - row, n = bootlog_count();
    for (int i = n > room ? n - room : 0; i < n; i++, row++) {
        char b[73];
        snprintf(b, sizeof(b), "%s", bootlog_line(i));
        put(4, row, GREY, b);
    }
    fill(3, 19, 74, 1, GREY);
    button(4, 19, BTN_CIRCLE, T(P_BACK), RED, BLACK);
}

void bios_draw(const AppState &s, uint64_t now) {
    if (s.scr == SCR_MENU) draw_menu(s);
    else if (s.scr == SCR_RUN) draw_run(s, now);
    else if (s.scr == SCR_RESULT) draw_result(s);
    else draw_diag(s);
}
