// Skin "RPG". The test as a battle: the parts of the console against Fournaise, a cast-iron furnace that
// is as angry as the console is hot. All of it is original pixel art, built from dots of 6 pixels.
#include "skin_kit.h"
#include "video.h"
#include <stdlib.h>

enum { DOT = 6, LEFT = 84, RIGHT = 1836, LINE = 50, PAD = 36, FOOT = 1026 };
static const Rgb INK = 0xF8F4DE, SOFT = 0x9ED0C4, GOLD = 0xFFD24A, FILL = 0x0E3A40, LIT = 0x1C5A5E, NIGHT = 0x100812, GOOD = 0x86E05A, BAD = 0xFF7A62;

// ------------------------------------------------------------------ sprites
// A sprite is a sheet of letters, one per dot, each letter being a colour.
enum { SW = 96, SH = 78 };
static char s_dot[SH][SW];
static Rgb tint(char c) {
    static const struct { char key; Rgb c; } kTint[] = {
        {'k', 0x140A18}, {'i', 0x2E2938}, {'j', 0x494257}, {'l', 0x6C6379}, {'m', 0x988DA0}, {'n', 0xD6CBD3},          // iron
        {'q', 0x1C0710}, {'r', 0xB4231B}, {'o', 0xF4661C}, {'y', 0xFFC63C}, {'w', 0xFFF7CE},                            // fire
        {'u', 0x96601A}, {'g', 0xE2A62A}, {'G', 0xFFDC74},                                                              // brass
        {'d', 0x64748A}, {'s', 0xA4B4C4}, {'S', 0xE0E9EF}, {'b', 0x2C4CA4}, {'B', 0x6490EC}, {'e', 0x9C1F1C}, {'R', 0xE8442E},
        {'v', 0x39186A}, {'p', 0x5E30A6}, {'P', 0x9A68E8}, {'c', 0x3FC3D2}, {'C', 0xB9FBF4}, {'z', 0x115031}, {'t', 0x1E7E4B}, {'T', 0x48C47A},
        {'x', 0x22252D}, {'X', 0x454B58}, {'W', 0xFFFFFF}, {'a', 0xF4E8C8}, {'A', 0xC8B081}, {'h', 0x6A3E21}, {'H', 0xA06A38}, {'f', 0x6A6070}, {'F', 0xA79DAA}};
    static Rgb table[128];
    if (!table['W']) for (const auto &t : kTint) table[(int)t.key] = t.c;
    return table[(int)c];
}
static void clear(void) { memset(s_dot, 0, sizeof(s_dot)); }
static void dots(int x, int y, int w, int h, char c) {
    for (int j = y < 0 ? 0 : y; j < y + h && j < SH; j++) for (int i = x < 0 ? 0 : x; i < x + w && i < SW; i++) s_dot[j][i] = c;
}
static void disc(int cx, int cy, int r, char c) { for (int j = -r; j <= r; j++) for (int i = -r; i <= r; i++) if (i * i + j * j <= r * r + r / 2) dots(cx + i, cy + j, 1, 1, c); }
static void limb(int x0, int y0, int x1, int y1, int w, char c) {
    const int n = abs(x1 - x0) > abs(y1 - y0) ? abs(x1 - x0) : abs(y1 - y0);
    for (int k = 0; k <= n; k++) dots(x0 + (n ? (x1 - x0) * k / n : 0), y0 + (n ? (y1 - y0) * k / n : 0), w, w, c);
}
static void outline(void) {
    for (int j = 0; j < SH; j++) for (int i = 0; i < SW; i++) {
        if (s_dot[j][i]) continue;
        const auto full = [&](int x, int y) { return x >= 0 && y >= 0 && x < SW && y < SH && s_dot[y][x] && s_dot[y][x] != 'k'; };
        if (full(i - 1, j) || full(i + 1, j) || full(i, j - 1) || full(i, j + 1)) s_dot[j][i] = 'k';
    }
}
enum Pose { UPRIGHT, LYING, LEAVING, SHADE };             // SHADE: a part that takes no part
// Puts the sheet on the screen, its `w` first columns and `h` first rows, standing on `floor`.
static void put(int x, int floor, int w, int h, Pose pose) {
    for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) {
        const char c = s_dot[j][i];
        if (!c) continue;
        const int a = pose == LYING ? h - 1 - j : pose == LEAVING ? w - 1 - i : i, b = pose == LYING ? i - w : j - h;
        canvas_rect(x + a * DOT, floor + b * DOT, DOT, DOT, pose == SHADE ? (c == 'k' ? 0x5B4668 : 0x23152C) : tint(c));
    }
}

// The processor: a knight whose armour is the metal lid of the chip.
static void draw_knight(int out) {
    clear();
    dots(9, 32, 6, 3, 'b'); dots(20, 32, 6, 3, 'b'); dots(9, 32, 6, 1, 'B'); dots(20, 32, 6, 1, 'B'); dots(10, 29, 3, 3, 'd'); dots(21, 29, 3, 3, 'd');
    for (int y = 14; y < 28; y += 3) { dots(3, y, 3, 2, 'u'); dots(29, y, 3, 2, 'u'); dots(3, y, 3, 1, 'G'); dots(29, y, 3, 1, 'G'); }
    dots(6, 12, 23, 18, 'b'); dots(6, 12, 23, 1, 'B'); dots(6, 12, 1, 18, 'B');
    dots(8, 14, 19, 14, 's'); dots(8, 14, 19, 2, 'S'); dots(8, 14, 2, 14, 'S'); dots(10, 26, 17, 2, 'd'); dots(25, 16, 2, 12, 'd');
    dots(12, 18, 15, 6, 'k'); if (out) { dots(16, 21, 4, 1, 'd'); dots(21, 21, 4, 1, 'd'); } else { dots(17, 19, 2, 4, 'C'); dots(22, 19, 2, 4, 'C'); }
    dots(13, 9, 9, 3, 'd'); dots(13, 9, 9, 1, 'S');
    dots(9, 5, 10, 4, 'R'); dots(6, 7, 6, 4, 'R'); dots(4, 9, 5, 5, 'e'); dots(15, 7, 6, 2, 'e'); dots(9, 5, 7, 1, 'o');
    if (!out) {
        dots(35, 3, 4, 18, 's'); dots(35, 3, 2, 18, 'S'); dots(36, 1, 2, 2, 'S'); dots(32, 21, 10, 2, 'g'); dots(32, 21, 10, 1, 'G'); dots(36, 23, 2, 5, 'h'); dots(36, 28, 2, 2, 'g');
        dots(30, 24, 9, 3, 'd'); dots(30, 24, 9, 1, 's');
    }
    outline();
}
// The graphics chip: a mage who draws triangles and cubes.
static void draw_mage(int out) {
    static const char *const kCube[] = {"....C....", "..CCCCC..", "CCCCCCCCC", "ccCCCCCBB", "ccccCBBBB", "ccccBBBBB", "ccccBBBBB", "ccccBBBBB", "..ccBBB..", "....B...."};
    clear();
    for (int y = 23; y < 35; y++) { const int half = 8 + (y - 23) / 2; dots(17 - half, y, 2 * half, 1, 'p'); dots(17 - half, y, 3, 1, 'P'); dots(14 + half, y, 3, 1, 'v'); }
    dots(4, 34, 26, 1, 'g'); dots(15, 25, 4, 9, 'v');
    dots(8, 14, 18, 11, 'x'); dots(8, 14, 18, 1, 'X');
    for (int y = 16; y < 25; y += 3) { dots(6, y, 2, 1, 'G'); dots(26, y, 2, 1, 'G'); }
    if (out) { dots(14, 20, 4, 1, 'u'); dots(20, 20, 4, 1, 'u'); } else { dots(15, 18, 2, 4, 'y'); dots(21, 18, 2, 4, 'y'); }
    for (int y = 0; y < 12; y++) { const int w = 3 + y * 3 / 2, x = 17 - w / 2 - (11 - y) / 3; dots(x, y, w, 1, 'p'); dots(x, y, 1 + w / 5, 1, 'P'); dots(x + w - 1 - w / 5, y, 1 + w / 5, 1, 'v'); }
    dots(8, 10, 18, 2, 'g'); dots(8, 10, 18, 1, 'G');
    dots(2, 12, 30, 3, 'p'); dots(2, 12, 30, 1, 'P'); dots(2, 14, 30, 1, 'v');
    for (int k = 0; k < 3; k++) dots(16 - k, 5 + k, 1 + 2 * k, 1, 'C');
    if (!out) {
        dots(36, 11, 2, 24, 'H'); dots(37, 11, 1, 24, 'h'); dots(28, 25, 9, 3, 'P'); dots(28, 27, 9, 1, 'v');
        for (int j = 0; j < 10; j++) for (int i = 0; i < 9; i++) if (kCube[j][i] != '.') dots(32 + i, 2 + j, 1, 1, kCube[j][i]);
    }
    outline();
}
// The memory: an archivist who writes everything down and reads it again.
static void draw_archivist(int out) {
    clear();
    dots(8, 32, 6, 3, 'h'); dots(20, 32, 6, 3, 'h'); dots(8, 32, 6, 1, 'H'); dots(20, 32, 6, 1, 'H'); dots(10, 30, 3, 2, 'u'); dots(21, 30, 3, 2, 'u');
    for (int x = 4; x < 31; x += 2) if (x < 14 || x > 17) dots(x, 28, 1, 3, 'G');
    dots(2, 10, 31, 18, 't'); dots(2, 10, 31, 1, 'T'); dots(2, 10, 1, 18, 'T'); dots(2, 27, 31, 1, 'z'); dots(32, 11, 1, 17, 'z'); dots(2, 17, 1, 3, 0); dots(32, 17, 1, 3, 0);
    for (int k = 0; k < 3; k++) { dots(4 + k * 10, 12, 8, 5, 'x'); dots(4 + k * 10, 12, 8, 1, 'X'); }
    for (int k = 0; k < 2; k++) { const int x = 12 + k * 9; dots(x, 18, 7, 6, 'G'); dots(x + 1, 19, 5, 4, 'W'); if (out) dots(x + 1, 21, 5, 1, 'k'); else dots(x + 3, 20, 2, 3, 'k'); }
    dots(19, 20, 2, 1, 'G'); dots(5, 20, 7, 1, 'g');
    if (!out) {
        dots(23, 25, 17, 8, 'h'); dots(24, 24, 7, 8, 'a'); dots(32, 24, 7, 8, 'a'); dots(31, 25, 1, 8, 'A');
        for (int k = 0; k < 3; k++) { dots(25, 26 + 2 * k, 5, 1, 'A'); dots(33, 26 + 2 * k, 5 - k, 1, 'A'); }
    }
    dots(9, 4, 13, 5, 'h'); dots(9, 4, 13, 1, 'H'); dots(6, 8, 19, 2, 'h'); dots(6, 8, 19, 1, 'H'); dots(9, 7, 13, 1, 'g');
    limb(23, 7, 28, 1, 1, 'W'); limb(24, 7, 29, 1, 1, 'S');                               // a quill in the hat
    outline();
}
enum { HERO_W = 43, HERO_H = 36, HERO_X = 104, HERO_STEP = 290 };
static const Kind kTeam[3] = {K_CPU, K_GPU, K_RAM};
static void draw_hero(Kind part, int x, int floor, Pose pose) {
    const int out = pose == LYING;
    if (part == K_CPU) draw_knight(out); else if (part == K_GPU) draw_mage(out); else draw_archivist(out);
    put(x, floor, out ? 34 : HERO_W, HERO_H, pose);
}

// The furnace. `heat` goes from 0 (cold) to 1 (the limit).
enum Mood { ASLEEP, AWAKE, FURIOUS, BEATEN };
static float grain(unsigned a, unsigned b) { a = (a * 374761393u + b * 668265263u) ^ 0x5bf03635u; a = (a ^ (a >> 13)) * 1274126177u; return (float)((a ^ (a >> 16)) & 0xFFFF) / 65535; }
static void flames(int x0, int x1, int base, float tall, unsigned seed) {
    for (int x = x0; x < x1; x++) {
        const float at = (float)(x - x0) / (float)(x1 - x0 - 1), arch = 0.45f + 0.55f * sinf(3.1416f * at), a = grain((unsigned)x / 3, seed), b = grain((unsigned)x / 3 + 1, seed), f = (float)(x % 3) / 3;
        const int h = (int)(tall * arch * (0.55f + 0.6f * (a + (b - a) * f)) + 0.5f);
        for (int k = 0; k < h; k++) { const float v = (float)k / (float)h; dots(x, base - 1 - k, 1, 1, v < 0.28f ? 'w' : v < 0.55f ? 'y' : v < 0.8f ? 'o' : 'r'); }
    }
}
static void draw_boss(int x, int floor, float heat, Mood mood, unsigned seed) {
    enum { CX = 46, TOP = 20, BOTTOM = 63 };
    static const uint8_t kGrain[2][2] = {{0, 2}, {3, 1}};
    static const char kIron[] = "ijlmn";
    clear();
    if (heat > 1.1f) heat = 1.1f;
    if (mood == BEATEN) { disc(64, 4, 3, 'F'); disc(70, 2, 2, 'f'); }                                       // the last smoke
    else if (heat > 0.25f) { const int d = (int)(seed & 1); disc(63 + d, 5, 3, 'f'); disc(69 + d, 3, 2, 'f'); if (heat > 0.6f) disc(62 - d, 2, 2, 'F'); }
    // chimney
    dots(56, 9, 11, 12, 'j'); dots(56, 9, 3, 12, 'l'); dots(64, 9, 3, 12, 'i'); dots(54, 7, 15, 3, 'l'); dots(54, 7, 15, 1, 'n'); dots(65, 8, 4, 2, 'j');
    if (mood != BEATEN && heat > 0.62f) flames(20, 53, TOP - 1, 3 + 15 * (heat - 0.62f) / 0.4f, seed);
    // arms with tongs for hands, up when it is furious
    const int up = mood == FURIOUS, down = mood == BEATEN || mood == ASLEEP;
    for (int k = 0; k < 2; k++) {
        const int side = k ? 1 : -1, sx = CX + side * 30, ex = CX + side * 40, ey = down ? 47 : 43, hx = CX + side * (down ? 38 : 41), hy = up ? 28 : down ? 57 : 36;
        limb(sx - 2, 37, ex - 2, ey, 5, 'j'); limb(ex - 2, ey, hx - 2, hy, 4, 'l');
        disc(ex, ey + 1, 3, 'm');
        const int way = hy < ey ? -1 : 1;
        limb(hx - 4, hy, hx - 5, hy + way * 5, 2, 'n'); limb(hx + 2, hy, hx + 3, hy + way * 5, 2, 'n');
    }
    // legs
    for (int k = 0; k < 2; k++) { const int lx = k ? CX + 13 : CX - 23; dots(lx, 65, 10, 8, 'j'); dots(lx, 65, 3, 8, 'l'); dots(lx - 2, 73, 14, 3, 'l'); dots(lx - 2, 73, 14, 1, 'm'); dots(lx + 7, 65, 3, 8, 'i'); }
    // belly
    for (int y = TOP; y < BOTTOM; y++) {
        const float v = (float)(y - TOP) / (BOTTOM - TOP), half = 25 + 7.5f * sinf(3.1416f * (0.08f + 0.84f * v));
        for (int i = (int)(CX - half); i <= (int)(CX + half); i++) {
            const float n = ((float)i - CX) / half, l = 3.7f - 3.4f * (n + 0.42f) * (n + 0.42f) - 1.1f * v + (float)kGrain[y & 1][i & 1] / 4.0f - 0.4f;
            dots(i, y, 1, 1, kIron[l < 0 ? 0 : l > 4 ? 4 : (int)l]);
        }
    }
    // top and bottom plates with their rivets
    for (int k = 0; k < 2; k++) {
        const int y = k ? BOTTOM - 1 : TOP - 2, half = k ? 29 : 28;
        dots(CX - half, y, 2 * half + 1, 4, 'l'); dots(CX - half, y, 2 * half + 1, 1, 'n'); dots(CX + half / 2, y + 1, half / 2 + 1, 3, 'j'); dots(CX - half, y + 3, 2 * half + 1, 1, 'i');
        for (int i = CX - half + 3; i < CX + half - 1; i += 6) dots(i, y + 1, 2, 2, 'm');
    }
    // eyes under heavy brows
    for (int k = 0; k < 2; k++) for (int i = 0; i < 13; i++) {
        const int in = k ? i : 12 - i, ex = (k ? CX + 4 : CX - 16) + i;                    // 0 beside the nose
        if (mood == BEATEN) { if (in > 1 && in < 10) { dots(ex, 24 + in, 1, 2, 'q'); dots(ex, 36 - in, 1, 2, 'q'); } continue; }
        const int slope = mood == FURIOUS ? 6 : mood == AWAKE ? 4 : 0, brow = 27 + slope - slope * in / 12;
        if (mood == ASLEEP) { if (in > 1 && in < 11) dots(ex, 31 + (in > 3 && in < 9), 1, 2, 'q'); continue; }
        const int low = in < 1 || in > 11 ? 33 : in < 3 || in > 9 ? 35 : 36;
        for (int y = brow; y < low; y++) dots(ex, y, 1, 1, y == brow || y == low - 1 || in < 1 || in > 11 ? 'o' : 'y');
        if (in > 2 && in < 7) for (int y = brow + 1; y < low - 1; y++) dots(ex, y, 1, 1, in > 3 && in < 6 ? 'q' : 'w');
        dots(ex, brow - 3, 1, 3, 'i'); dots(ex, brow - 3, 1, 1, 'l');
    }
    // the door is its mouth, the grate its teeth
    for (int y = 39; y < 60; y++) for (int i = CX - 21; i <= CX + 21; i++) {
        const auto inside = [&](int w, int top, int bottom) { const int dx = abs(i - CX), r = 7; if (dx > w || y < top || y > bottom) return false; const int cx = dx - (w - r), cy = top + r - y; return cx <= 0 || cy <= 0 || cx * cx + cy * cy <= r * r + 4; };
        if (inside(18, 42, 57)) dots(i, y, 1, 1, 'q');
        else if (inside(20, 40, 59)) dots(i, y, 1, 1, y < 42 || i < CX - 18 ? 'n' : 'l');
    }
    dots(CX - 23, 45, 3, 3, 'm'); dots(CX - 23, 53, 3, 3, 'm'); dots(CX + 20, 47, 3, 7, 'g'); dots(CX + 20, 47, 1, 7, 'G');       // hinges and handle
    if (mood == BEATEN) { dots(CX - 17, 56, 35, 2, 'f'); for (int i = 0; i < 9; i++) dots(CX - 15 + i * 4, 55, 2, 1, i & 1 ? 'F' : 'r'); }    // ashes and embers
    else flames(CX - 17, CX + 18, 58, 3 + 12 * (heat < 0.12f ? 0.12f : heat), seed);
    for (int k = 0; k < 4; k++) for (int j = 0; j < 5; j++) {                                // teeth
        dots(CX - 16 + k * 9 + j / 2, 42 + j + (k == 0 || k == 3), 5 - j / 2 * 2, 1, j == 0 ? 'l' : 'm');
        if (k < 3) dots(CX - 11 + k * 9 + (4 - j) / 2, 53 + j, 5 - (4 - j) / 2 * 2, 1, j == 4 ? 'l' : 'm');
    }
    outline();
    put(x, floor, SW, 77, UPRIGHT);
}

// ------------------------------------------------------------------ scene
enum { BOSS_X = 1236 };
// The forge: a brick wall and a paved floor, lit by the fire in a few steps.
static void draw_forge(int floor, float light) {
    static const Rgb kWall[] = {0x150A1B, 0x1F0F26, 0x2E1630, 0x452038, 0x66303C, 0x8E463C, 0xB96A40}, kFloor[] = {0x0F0D1D, 0x191429, 0x271C36, 0x3B273F, 0x583745, 0x7E4F46, 0xAB7347};
    static const uint8_t kGrain[4][4] = {{0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}};
    static uint32_t row[CANVAS_W];
    const int ledge = floor / DOT;
    for (int j = 0; j < CANVAS_H / DOT; j++) {
        for (int i = 0; i < CANVAS_W / DOT; i++) {
            const float dx = (float)i - (BOSS_X + 280) / DOT, dy = ((float)j - (ledge - 24)) * 1.25f, near = expf(-(dx * dx + dy * dy) / 7200);
            float l = 0.55f + (0.9f + 4.3f * light) * near;
            const Rgb *ramp = kWall;
            if (j < ledge) {
                const int course = (j + 4) / 10, shift = i + (course & 1) * 12, brick = shift / 24;
                l += 0.7f * grain((unsigned)course, (unsigned)brick) + ((j + 4) % 10 == 0 ? 0.35f : 0);
                if ((j + 4) % 10 == 9 || shift % 24 == 23) l -= 1.1f;
            } else {
                ramp = kFloor;
                const int deep = j - ledge, band = deep < 3 ? 0 : deep < 9 ? 1 : deep < 19 ? 2 : deep < 34 ? 3 : 4, edge = deep == 3 || deep == 9 || deep == 19 || deep == 34;
                const float spread = 1 + (float)deep * 0.035f, tile = ((float)i - 160) / spread / 26 + 100 + 0.5f * (float)(band & 1);
                l += 0.5f + 0.5f * grain((unsigned)band + 40, (unsigned)tile) - (edge ? 0.9f : 0) - (tile - (float)(int)tile < 0.045f ? 0.9f : 0);
                if (deep == 0) l += 1.1f;
            }
            const int step = (int)(l + (float)kGrain[j & 3][i & 3] / 16);
            const uint32_t c = 0xFF000000u | ramp[step < 0 ? 0 : step > 6 ? 6 : step];
            for (int k = 0; k < DOT; k++) row[i * DOT + k] = c;
        }
        for (int k = 0; k < DOT; k++) memcpy(&g_canvas[(j * DOT + k) * CANVAS_W], row, sizeof(row));
    }
}
static void window(int x, int y, int w, int h) {
    canvas_rect(x + 6, y, w - 12, h, NIGHT); canvas_rect(x, y + 6, w, h - 12, NIGHT); canvas_rect(x + 3, y + 3, w - 6, h - 6, NIGHT);
    canvas_rect(x + 9, y + 6, w - 18, h - 12, INK); canvas_rect(x + 6, y + 9, w - 12, h - 18, INK);
    canvas_rect(x + 12, y + 12, w - 24, h - 24, FILL); canvas_rect(x + 12, y + 12, w - 24, 3, LIT); canvas_rect(x + 12, y + 12, 3, h - 24, LIT);
}
static float heat_of(const AppState &s) { return s.temp_ok ? (float)(s.temp_now - 35) / (float)(s.limit_c - 35) : 0.5f; }

// ------------------------------------------------------------------ text
// Over the scene, letters carry a dark outline as thick as their dots.
static int outlined(FontId f, int x, int y, int thick, Rgb c, const char *b) {
#ifdef CANVAS_TRACE
    const auto keep = g_text_trace; g_text_trace = 0;
#endif
    for (int j = -1; j <= 2; j++) for (int i = -1; i <= 1; i++) canvas_text(f, x + i * thick, y + j * thick, NIGHT, b);
#ifdef CANVAS_TRACE
    g_text_trace = keep;
#endif
    return canvas_text(f, x, y, c, b);
}
static int hint(int x, int y, unsigned which, Rgb c, const char *b) { kit_button_dots(x, y - 32, which, GOLD); return canvas_text(F_PIXEL, x + 46, y, c, b); }
static int key(int x, int y, const char *name) {
    const int w = canvas_text_width(F_PIXEL_SMALL, name) + 24;
    canvas_rect(x + 3, y - 33, w - 6, 39, GOLD); canvas_rect(x, y - 30, w, 33, GOLD);
    canvas_text(F_PIXEL_SMALL, x + 13, y - 4, NIGHT, name);
    return x + w;
}
static void arrow(int x, int y, int left) { for (int k = 0; k < 6; k++) canvas_rect(left ? x + k * 3 : x + 15 - k * 3, y - 17 - k * 3, 3, 6 + k * 6, GOLD); }

// ------------------------------------------------------------------ menu
static void draw_menu(const AppState &s, unsigned seed) {
    enum { FLOOR = 584, TOP = 604, TALL = 260, BAR = 880, MID = 948 };
    char b[200];
    const float heat = heat_of(s);
    const int glow = !s.temp_ok ? 2 : heat < 0 ? 0 : heat > 1 ? 6 : (int)(heat * 6);
    const uint32_t backdrop = 0x4F0100u + (uint32_t)glow;
    if (!canvas_restore(backdrop)) {
        draw_forge(FLOOR, 0.2f + (float)glow / 7);
        static const Rgb kFire[7] = {0xFFF7CE, 0xFFE68C, 0xFFD24A, 0xFFAE32, 0xFF8424, 0xEC5520, 0xC8361C};
#ifdef CANVAS_TRACE
        const auto keep = g_text_trace; g_text_trace = 0;
#endif
        for (int j = -1; j <= 2; j++) for (int i = -1; i <= 1; i++) canvas_text(F_PIXEL_TITLE, 96 + i * 9, 186 + j * 9, NIGHT, "FOURNAISE");
        for (int k = 0; k < 7; k++) { canvas_clip(0, 186 - 126 - 18 + k * 18, CANVAS_W, k == 6 ? 220 : 186 - 126 + k * 18); canvas_text(F_PIXEL_TITLE, 96, 186, kFire[k], "FOURNAISE"); }
        canvas_clip_off();
#ifdef CANVAS_TRACE
        g_text_trace = keep;
#endif
        canvas_keep(backdrop);
    }
    draw_boss(BOSS_X, FLOOR, heat, s.temp_ok && heat < 0.45f ? ASLEEP : heat > 0.95f ? FURIOUS : AWAKE, seed);
    for (int k = 0; k < 3; k++) {
        const int fights = kind_wants((Kind)s.sel, kTeam[k]) && (kTeam[k] != K_GPU || s.gpu_ready);
        draw_hero(kTeam[k], HERO_X + k * HERO_STEP, FLOOR + (k == 1 ? 6 : 0), fights ? UPRIGHT : SHADE);
    }
    window(LEFT, TOP, 846, TALL);
    for (int i = 0; i < K_COUNT; i++) {
        const int y = TOP + 66 + i * LINE, on = i == s.sel;
        canvas_text(F_PIXEL, LEFT + PAD + 48, y, on ? GOLD : INK, kit_kind(i));
        canvas_text_right(F_PIXEL, LEFT + 846 - PAD, y, on ? GOLD : SOFT, kit_parts(i));
    }
    const int cy = TOP + 66 + (int)(g_motion.row * LINE);
    for (int k = 0; k < 4; k++) canvas_rect(LEFT + PAD + k * 6, cy - 27 + k * 3, 6, 24 - k * 6, GOLD);
    // What the test does, or what to know before it
    int notices[3], lines = 0;
    const int n = kit_notices(s, notices), x = LEFT + 864, w = RIGHT - x;
    for (int i = 0; i < n; i++) lines += canvas_text_lines(F_PIXEL, w - 2 * PAD, T(notices[i]));
    const int tall = n && lines * LINE + 60 > TALL ? lines * LINE + 60 : TALL;
    window(x, TOP + TALL - tall, w, tall);
    if (!n) canvas_text_wrap(F_PIXEL, x + PAD, TOP + 66, w - 2 * PAD, LINE, INK, T(P_D_FULL + s.sel));
    for (int i = 0, y = TOP + TALL - tall + 66; i < n; i++) {
        canvas_text_wrap(F_PIXEL, x + PAD, y, w - 2 * PAD, LINE, i & 1 ? INK : BAD, T(notices[i]));
        y += canvas_text_lines(F_PIXEL, w - 2 * PAD, T(notices[i])) * LINE;
    }
    // Settings
    window(LEFT, BAR, RIGHT - LEFT, 100);
    arrow(LEFT + PAD, MID, 1);
    snprintf(b, sizeof(b), "%d min", (int)(g_motion.minutes + 0.5f));
    int e = canvas_text(F_PIXEL, LEFT + PAD + 34, MID, INK, b);
    arrow(e + 12, MID, 0);
    e = key(420, MID, "L1");
    snprintf(b, sizeof(b), T(P_LIMIT), (int)(g_motion.limit + 0.5f));
    e = canvas_text(F_PIXEL, e + 16, MID, INK, b);
    key(e + 16, MID, "R1");
    if (s.sel == K_GPU && !s.gpu_ready) canvas_text_right(F_PIXEL, RIGHT - PAD, MID, BAD, T(P_NO_START));
    else hint(RIGHT - PAD - 46 - canvas_text_width(F_PIXEL, T(P_START)), MID, BTN_CROSS, GOLD, T(P_START));
    e = hint(LEFT + 6, FOOT, BTN_TRIANGLE, INK, T(S_LANG_NAME));
    e = hint(e + 44, FOOT, BTN_SQUARE, INK, T(P_DIAG));
    canvas_text(F_PIXEL, key(e + 44, FOOT, "OPTIONS") + 16, FOOT, INK, kit_skin(s));
    snprintf(b, sizeof(b), "%s, ", kit_console(s));
    snprintf(b + strlen(b), sizeof(b) - strlen(b), T(P_VERSION), APP_VERSION);
    canvas_text_right(F_PIXEL_SMALL, RIGHT - 6, FOOT - 4, SOFT, b);
}

// ------------------------------------------------------------------ windows shared by the battle and its end
enum { FIGURES_W = 1010, FIGURES_H = 3 * LINE + 60 };
static void draw_figures(const AppState &s, int y) {
    static const int kNames[] = {P_GPU, S_CPU, S_RAM};
    int value = 0;
    for (int id : kNames) if (canvas_text_width(F_PIXEL, T(id)) > value) value = canvas_text_width(F_PIXEL, T(id));
    window(LEFT, y, FIGURES_W, FIGURES_H);
    KitLoad l[3];
    const int n = kit_loads(s, l), x = LEFT + PAD, right = LEFT + FIGURES_W - PAD;
    for (int i = 0; i < n; i++) {
        const int at = y + 66 + i * LINE;
        canvas_text(F_PIXEL, x, at, SOFT, T(l[i].name));
        const int end = l[i].done ? canvas_text_right(F_PIXEL, right, at, l[i].errors ? BAD : SOFT, kit_errors(l[i].errors)) - 14 : right;
        if (x + value + 26 + canvas_text_width(F_PIXEL, l[i].value) <= end) canvas_text(F_PIXEL, x + value + 26, at, l[i].ok ? INK : GOLD, l[i].value);
    }
}
// The curve in bricks of fire, up to the limit.
static void draw_history(const AppState &s, int y) {
    enum { LO = 30, HI = 118 };
    const int x0 = LEFT + FIGURES_W + 18, w = RIGHT - x0, left = x0 + 18, right = RIGHT - 18, base = y + FIGURES_H - 18, top = y + 18;
    window(x0, y, w, FIGURES_H);
    const float *celsius = kit_curve(s);
    const int wide = (right - left) / DOT;
    const auto rows = [&](float t) { return (int)((t - LO) * (float)((base - top) / DOT) / (HI - LO) + 0.5f); };
    for (int c = 0; c < wide; c++) {
        const int i = c * HIST_MAX / wide;
        if (i >= s.hist_n || !celsius[i]) continue;
        const int h = rows(celsius[i]);
        for (int k = 0; k < h; k++) {
            const float t = LO + (float)k * (HI - LO) / (float)((base - top) / DOT);
            canvas_rect(left + c * DOT, base - (k + 1) * DOT, DOT, DOT, k == h - 1 ? tint('w') : t > (float)s.limit_c - 12 ? tint('y') : t > (float)s.limit_c - 32 ? tint('o') : tint('r'));
        }
    }
    if (!s.temp_ok && !s.temp_max) { canvas_text_centre(F_PIXEL, (left + right) / 2, (top + base) / 2 + 15, BAD, T(S_UNREADABLE)); return; }
    char b[16];
    snprintf(b, sizeof(b), "%d °C", s.limit_c);
    const int line = base - rows((float)s.limit_c) * DOT;
    for (int c = 0; c < wide; c += 3) canvas_rect(left + c * DOT, line, 2 * DOT, 3, BAD);
    canvas_text(F_PIXEL_SMALL, left + 6, line - 8, BAD, b);
}

// ------------------------------------------------------------------ battle
static void draw_run(const AppState &s, uint64_t now, unsigned seed) {
    enum { FLOOR = 704, TOP = 730 };
    char b[64];
    const float heat = heat_of(s);
    const int glow = heat < 0 ? 0 : heat > 1 ? 6 : (int)(heat * 6);
    const uint32_t backdrop = 0x4F0200u + (uint32_t)glow;
    if (!canvas_restore(backdrop)) { draw_forge(FLOOR, 0.25f + (float)glow / 7); canvas_keep(backdrop); }
    const int beat = (int)(seed & 1);
    draw_boss(BOSS_X - beat * DOT, FLOOR, heat, s.over_count || heat > 0.95f ? FURIOUS : AWAKE, seed);
    KitLoad l[3];
    const int n = kit_loads(s, l);
    for (int k = 0, at = 0; k < 3; k++) {
        const KitLoad *mine = 0;
        for (int i = 0; i < n; i++) if (l[i].part == kTeam[k]) mine = &l[i];
        if (!mine) continue;
        const int x = HERO_X + (n == 1 ? 2 : at) * HERO_STEP, step = mine->ok && ((beat + at) & 1), y = FLOOR + (at == 1 ? 6 : 0);
        at++;
        draw_hero(kTeam[k], x + step * 2 * DOT, y, mine->ok ? UPRIGHT : SHADE);
        if (!mine->ok) continue;
        // life: full as long as the part makes no mistake
        const int hx = x + 24, hy = y - HERO_H * DOT - 34, life = mine->errors ? 5 : 30;
        canvas_rect(hx - 6, hy - 6, 30 * DOT + 12, 24, NIGHT); canvas_rect(hx, hy, life * DOT, 12, mine->errors ? BAD : GOOD); canvas_rect(hx, hy, life * DOT, 3, mine->errors ? 0xFFC0B0 : 0xD4FFB0);
        if (!step) continue;
        // what it throws at the furnace
        const int fx = 1110 + at * 34, fy = FLOOR - 170 - at * 62;
        if (kTeam[k] == K_CPU) for (int i = 0; i < 9; i++) { canvas_rect(fx + i * DOT, fy + i * DOT, 3 * DOT, DOT, 0xFFFFFF); canvas_rect(fx + i * DOT - 12, fy + i * DOT + 18, 2 * DOT, DOT, tint('C')); }
        else if (kTeam[k] == K_GPU) for (int i = 0; i < 9; i++) { canvas_rect(fx + 54 - i * DOT, fy + i * DOT, DOT, DOT, tint('C')); canvas_rect(fx + 54 + i * DOT, fy + i * DOT, DOT, DOT, tint('c')); canvas_rect(fx + 6 + i * 2 * DOT, fy + 9 * DOT, 2 * DOT, DOT, tint('C')); }
        else for (int i = 0; i < 3; i++) { canvas_rect(fx + i * 42, fy + 24 - i * 18, 30, 36, tint('A')); canvas_rect(fx + i * 42, fy + 24 - i * 18, 24, 30, tint('a')); canvas_rect(fx + 6 + i * 42, fy + 36 - i * 18, 12, 3, tint('A')); }
    }
    // Time
    const float done = (float)(now - s.t_start) / (float)(s.t_end - s.t_start);
    window(LEFT, 42, 700, 184);
    canvas_text(F_PIXEL, LEFT + PAD, 102, SOFT, kit_kind(s.kind));
    int e = canvas_text(F_PIXEL_BIG, LEFT + PAD, 186, INK, s.timer);
    canvas_text(F_PIXEL, e + 20, 186, SOFT, kit_total(s));
    canvas_rect(LEFT + PAD, 200, 700 - 2 * PAD, 6, NIGHT); canvas_rect(LEFT + PAD, 200, (int)((700 - 2 * PAD) * (done > 1 ? 1 : done)), 6, GOLD);
    // Temperature, the strength of the furnace
    const int x = 802, w = RIGHT - x, inner = x + PAD;
    window(x, 42, w, 184);
    if (s.temp_ok) {
        const Rgb c = s.over_count ? BAD : INK;
        snprintf(b, sizeof(b), "%d", s.temp_now);
        e = canvas_text(F_PIXEL_HUGE, inner, 194, c, b);
        canvas_text(F_PIXEL_BIG, e + 4, 134, c, "°C");
        const int gx = inner + 420, gw = RIGHT - PAD - gx, end = s.temp_now > 100 ? 100 : s.temp_now;
        canvas_text(F_PIXEL, gx, 102, GOLD, "Fournaise");
        snprintf(b, sizeof(b), T(P_MAX), s.temp_max);
        canvas_text_right(F_PIXEL, RIGHT - PAD, 102, SOFT, b);
        canvas_rect(gx, 126, gw, 42, NIGHT);
        for (int px = 6; px < (end - 30) * gw / 70 - 6; px += DOT) canvas_rect(gx + px, 132, DOT, 30, tint(30 + px * 70 / gw > s.limit_c - 12 ? 'y' : 30 + px * 70 / gw > s.limit_c - 32 ? 'o' : 'r'));
        canvas_rect(gx + 6, 132, (end - 30) * gw / 70 > 12 ? (end - 30) * gw / 70 - 12 : 0, 6, 0xFFF0B8);
        canvas_rect(gx + (s.limit_c - 30) * gw / 70 - 3, 114, 6, 66, INK);
    } else { canvas_text(F_PIXEL, inner, 102, SOFT, T(S_TEMPERATURE)); canvas_text(F_PIXEL_BIG, inner, 186, BAD, T(S_UNREADABLE)); }
    draw_figures(s, TOP);
    draw_history(s, TOP);
    hint(LEFT + 6, FOOT, BTN_CIRCLE, INK, T(P_STOP));
    snprintf(b, sizeof(b), T(P_LIMIT), s.limit_c);
    if (s.temp_ok) canvas_text_right(F_PIXEL, RIGHT - 6, FOOT, SOFT, b);
}

// ------------------------------------------------------------------ result
static void draw_result(const AppState &s) {
    enum { FLOOR = 530, TOP = 764 };
    static const Rgb kWord[4] = {GOOD, GOLD, BAD, 0xBFD0E8};
    static const Mood kMood[4] = {BEATEN, AWAKE, FURIOUS, AWAKE};
    char b[200];
    const uint32_t backdrop = 0x4F0300u + (uint32_t)s.result;
    if (!canvas_restore(backdrop)) { draw_forge(FLOOR, s.result == RES_PASS ? 0.05f : s.result == RES_FAIL ? 1.15f : 0.5f); canvas_keep(backdrop); }
    draw_boss(BOSS_X, FLOOR, s.result == RES_PASS ? 0 : s.result == RES_FAIL ? 1.1f : 0.55f, kMood[s.result], 7);
    KitLoad l[3];
    const int n = kit_loads(s, l);
    int wrong = 0;
    for (int i = 0; i < n; i++) wrong += l[i].errors != 0;
    if (s.result == RES_PASS) for (int k = 0; k < 26; k++) {                                 // sparks of victory
        const int x = LEFT + 12 + k * 44 + (int)(grain((unsigned)k, 5) * 5) * DOT, y = 306 + (int)(grain((unsigned)k, 9) * 26) * DOT, big = k % 3 == 0;
        const Rgb c = k % 4 ? GOLD : 0xFFFFFF;
        canvas_rect(x, y - big * DOT, DOT, DOT + 2 * big * DOT, c); canvas_rect(x - big * DOT, y, DOT + 2 * big * DOT, DOT, c);
    }
    for (int k = 0, at = 0; k < 3; k++) {
        const KitLoad *mine = 0;
        for (int i = 0; i < n; i++) if (l[i].part == kTeam[k]) mine = &l[i];
        if (!mine) continue;
        const int x = HERO_X + (n == 1 ? 1 : at) * HERO_STEP;
        const Pose pose = !mine->ok ? SHADE : s.result == RES_ABORT ? LEAVING : s.result == RES_FAIL && (mine->errors || !wrong) ? LYING : UPRIGHT;
        draw_hero(kTeam[k], x, FLOOR + (at == 1 ? 6 : 0) - (s.result == RES_PASS ? (at == 1 ? 3 : 1) * DOT : 0), pose);
        at++;
    }
    canvas_clip(0, 0, LEFT + (int)((RIGHT - LEFT) * g_motion.wipe), CANVAS_H);
    outlined(F_PIXEL_HUGE, LEFT + 12, 214, 9, kWord[s.result], kit_verdict(s));
    canvas_clip_off();
    snprintf(b, sizeof(b), "%s, ", kit_kind(s.kind));
    strncat(b, kit_held(s), sizeof(b) - strlen(b) - 1);
    outlined(F_PIXEL, LEFT + 12, 278, 3, INK, b);
    // What happened, and how hot it got
    window(LEFT, 550, RIGHT - LEFT, 3 * LINE + 50);
    int right = RIGHT - PAD;
    if (s.temp_max) {
        snprintf(b, sizeof(b), "%d °C", s.temp_max);
        const int at = canvas_text_right(F_PIXEL_BIG, right, 696, INK, b);
        canvas_text_right(F_PIXEL, right, 612, SOFT, kit_max());
        right = at - 48;
        canvas_rect(at - 36, 574, 3, 152, LIT);
    }
    const int width = right - LEFT - PAD, lines = canvas_text_lines(F_PIXEL, width, s.why), first = 610 + (lines < 2 ? 24 : 0);
    canvas_text(F_PIXEL, LEFT + PAD, first, kWord[s.result], T(Q_PASS + s.result));
    canvas_text_wrap(F_PIXEL, LEFT + PAD, first + LINE, width, LINE, INK, s.why);
    draw_figures(s, TOP);
    draw_history(s, TOP);
    hint(LEFT + 6, FOOT + 6, BTN_CROSS, INK, T(P_BACK));
    canvas_text_right(F_PIXEL_SMALL, RIGHT - 6, FOOT + 2, SOFT, kit_report(s));
}

// ------------------------------------------------------------------ diagnostics
static void draw_diag(const AppState &s) {
    const uint32_t backdrop = 0x4F0400u;
    if (!canvas_restore(backdrop)) { draw_forge(980, 0.1f); canvas_keep(backdrop); }
    window(LEFT, 42, RIGHT - LEFT, 930);
    const int x = canvas_text(F_PIXEL, LEFT + PAD, 106, GOLD, T(P_DIAG));
    canvas_text(F_PIXEL, x + 24, 106, SOFT, "Fournaise " APP_VERSION);
    canvas_text_right(F_PIXEL, RIGHT - PAD, 106, INK, kit_console(s));
    KitRow rows[KIT_ROWS];
    const int count = kit_diagnostics(s, rows);
    int y = 162;
    for (int i = 0; i < count; i++, y += 36) {
        canvas_text(F_PIXEL_SMALL, LEFT + PAD, y, SOFT, T(rows[i].name));
        canvas_text(F_PIXEL_SMALL, LEFT + PAD + 250, y, rows[i].bad ? BAD : INK, rows[i].value);
    }
    canvas_rect(LEFT + PAD, y - 12, RIGHT - LEFT - 2 * PAD, 3, LIT);
    y += 30;
    const int room = (940 - y) / 34 + 1, n = bootlog_count();
    for (int i = n > room ? n - room : 0; i < n; i++, y += 34) canvas_text(F_PIXEL_SMALL, LEFT + PAD, y, INK, bootlog_line(i));
    hint(LEFT + 6, FOOT, BTN_CIRCLE, INK, T(P_BACK));
}

void rpg_draw(const AppState &s, uint64_t now) {
    const unsigned seed = (unsigned)(now / 1000000);
    if (s.scr == SCR_MENU) draw_menu(s, seed);
    else if (s.scr == SCR_RUN) draw_run(s, now, seed);
    else if (s.scr == SCR_RESULT) draw_result(s);
    else draw_diag(s);
}
