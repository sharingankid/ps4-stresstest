#include "canvas.h"
#include "font_data.h"
#include <math.h>
#include <string.h>

// The packed glyphs, as they come out of tools/gen_font.py.
__asm__(".section .rodata\n.balign 16\nkFontData:\n.incbin \"src/font_data.bin\"\n.previous\n");
extern "C" __attribute__((visibility("hidden"))) const uint8_t kFontData[];
static constexpr int kOrder[] = {FONT_ORDER};
static constexpr bool same_order(int i = 0) { return i == (int)(sizeof(kOrder) / sizeof(kOrder[0])) || (kOrder[i] == i && same_order(i + 1)); }
static_assert(same_order(), "FontId and tools/gen_font.py list the fonts in a different order");

alignas(16) uint32_t g_canvas[CANVAS_W * CANVAS_H];
static int s_x0 = 0, s_y0 = 0, s_x1 = CANVAS_W, s_y1 = CANVAS_H, s_missing = 0;

void canvas_clip(int x0, int y0, int x1, int y1) {
    s_x0 = x0 < 0 ? 0 : x0; s_y0 = y0 < 0 ? 0 : y0;
    s_x1 = x1 > CANVAS_W ? CANVAS_W : x1; s_y1 = y1 > CANVAS_H ? CANVAS_H : y1;
    if (s_x1 < s_x0) s_x1 = s_x0;
    if (s_y1 < s_y0) s_y1 = s_y0;
}
void canvas_clip_off(void) { canvas_clip(0, 0, CANVAS_W, CANVAS_H); }

// amount: 0 (nothing) to 256 (solid)
static inline void mix(uint32_t *p, Rgb c, unsigned amount) {
    const uint32_t d = *p, rest = 256 - amount;
    const uint32_t rb = (((c & 0xFF00FF) * amount + (d & 0xFF00FF) * rest) >> 8) & 0xFF00FF;
    const uint32_t g = (((c & 0x00FF00) * amount + (d & 0x00FF00) * rest) >> 8) & 0x00FF00;
    *p = 0xFF000000u | rb | g;
}
static inline void cover(int x, int y, Rgb c, float a) {
    if (a > 0) mix(&g_canvas[y * CANVAS_W + x], c, a >= 1 ? 256 : (unsigned)(a * 256));
}

void canvas_rect(int x, int y, int w, int h, Rgb c) {
    const int x0 = x > s_x0 ? x : s_x0, y0 = y > s_y0 ? y : s_y0;
    const int x1 = x + w < s_x1 ? x + w : s_x1, y1 = y + h < s_y1 ? y + h : s_y1;
    for (int j = y0; j < y1; j++) {
        uint32_t *row = &g_canvas[j * CANVAS_W];
        for (int i = x0; i < x1; i++) row[i] = 0xFF000000u | c;
    }
}

void canvas_tint(int x, int y, int w, int h, Rgb c, int amount) {
    for (int j = y > s_y0 ? y : s_y0; j < y + h && j < s_y1; j++)
        for (int i = x > s_x0 ? x : s_x0; i < x + w && i < s_x1; i++) mix(&g_canvas[j * CANVAS_W + i], c, (unsigned)amount);
}

static uint32_t s_backdrop[CANVAS_W * CANVAS_H], s_backdrop_key = 0;
int canvas_restore(uint32_t key) {
    if (!key || key != s_backdrop_key) return 0;
    memcpy(g_canvas, s_backdrop, sizeof(g_canvas));
    return 1;
}
void canvas_keep(uint32_t key) { memcpy(s_backdrop, g_canvas, sizeof(g_canvas)); s_backdrop_key = key; }

// Calls dist(x, y) for every pixel of the box: negative inside the shape, in pixels.
template <class F> static void shape(float bx0, float by0, float bx1, float by1, Rgb c, F dist) {
    int x0 = (int)floorf(bx0) - 1, y0 = (int)floorf(by0) - 1, x1 = (int)ceilf(bx1) + 1, y1 = (int)ceilf(by1) + 1;
    if (x0 < s_x0) x0 = s_x0;
    if (y0 < s_y0) y0 = s_y0;
    if (x1 > s_x1) x1 = s_x1;
    if (y1 > s_y1) y1 = s_y1;
    for (int y = y0; y < y1; y++) for (int x = x0; x < x1; x++) cover(x, y, c, 0.5f - dist(x + 0.5f, y + 0.5f));
}

void canvas_hatch(int x, int y, int w, int h, int period, Rgb c) {
    for (int j = y > s_y0 ? y : s_y0; j < y + h && j < s_y1; j++)
        for (int i = x > s_x0 ? x : s_x0; i < x + w && i < s_x1; i++) {
            const int t = (i + j) % period;
            if (t < 3) cover(i, j, c, t == 1 ? 1.0f : 0.4f);
        }
}

void canvas_line(float x0, float y0, float x1, float y1, float thick, Rgb c) {
    const float dx = x1 - x0, dy = y1 - y0, len = dx * dx + dy * dy, r = thick / 2, reach = r + 1;
    const float left = fminf(x0, x1) - reach, right = fmaxf(x0, x1) + reach;
    // On each row, only the pixels near the line are looked at.
    const float spread = fabsf(dy) > 0.01f ? reach * sqrtf(len) / fabsf(dy) : 0;
    for (int y = (int)floorf(fminf(y0, y1) - reach); y <= (int)ceilf(fmaxf(y0, y1) + reach); y++) {
        if (y < s_y0 || y >= s_y1) continue;
        float a = left, b = right;
        if (spread > 0) {
            const float at = x0 + (y + 0.5f - y0) * dx / dy;
            a = fmaxf(a, at - spread); b = fminf(b, at + spread);
            // Near the ends, the round tip sticks out of that band.
            if (y < fminf(y0, y1) + reach || y > fmaxf(y0, y1) - reach) { a = left > at - 2 * spread ? left : at - 2 * spread; b = right < at + 2 * spread ? right : at + 2 * spread; }
        }
        for (int x = (int)floorf(a) > s_x0 ? (int)floorf(a) : s_x0; x <= (int)ceilf(b) && x < s_x1; x++) {
            float t = len > 0 ? ((x + 0.5f - x0) * dx + (y + 0.5f - y0) * dy) / len : 0;
            t = t < 0 ? 0 : t > 1 ? 1 : t;
            const float ex = x + 0.5f - x0 - t * dx, ey = y + 0.5f - y0 - t * dy;
            cover(x, y, c, r + 0.5f - sqrtf(ex * ex + ey * ey));
        }
    }
}

void canvas_ring(float cx, float cy, float radius, float thick, Rgb c) {
    shape(cx - radius, cy - radius, cx + radius, cy + radius, c, [=](float x, float y) {
        const float d = sqrtf((x - cx) * (x - cx) + (y - cy) * (y - cy)) - radius;
        return fmaxf(d, -d - thick);
    });
}

void canvas_frame(float x, float y, float w, float h, float radius, float thick, Rgb c) {
    const float cx = x + w / 2, cy = y + h / 2;
    const auto dist = [=](float px, float py) {
        const float qx = fabsf(px - cx) - w / 2 + radius, qy = fabsf(py - cy) - h / 2 + radius;
        const float ox = fmaxf(qx, 0), oy = fmaxf(qy, 0), d = sqrtf(ox * ox + oy * oy) + fminf(fmaxf(qx, qy), 0) - radius;
        return fmaxf(d, -d - thick);
    };
    // Only the edge needs that much care: the middle is either empty or solid.
    const int solid = thick >= fminf(w, h) / 2;
    const float edge = (solid ? radius : fmaxf(radius, thick)) + 2;
    if (w < 4 * edge || h < 4 * edge) { shape(x, y, x + w, y + h, c, dist); return; }
    const float in = floorf(edge);
    const int x0 = s_x0, y0 = s_y0, x1 = s_x1, y1 = s_y1, l = (int)floorf(x + in), t = (int)floorf(y + in), r = (int)ceilf(x + w - in), b = (int)ceilf(y + h - in);
    const auto part = [&](int ax, int ay, int bx, int by) {
        canvas_clip(ax > x0 ? ax : x0, ay > y0 ? ay : y0, bx < x1 ? bx : x1, by < y1 ? by : y1);
        shape(x, y, x + w, y + h, c, dist);
    };
    part(-1, -1, CANVAS_W + 1, t); part(-1, b, CANVAS_W + 1, CANVAS_H + 1); part(-1, t, l, b); part(r, t, CANVAS_W + 1, b);
    canvas_clip(x0, y0, x1, y1);
    if (solid) canvas_rect(l, t, r - l, b - t, c);
}

void canvas_triangle(float x0, float y0, float x1, float y1, float x2, float y2, Rgb c) {
    if ((x1 - x0) * (y2 - y0) - (y1 - y0) * (x2 - x0) < 0) { float t = x1; x1 = x2; x2 = t; t = y1; y1 = y2; y2 = t; }
    const auto side = [](float ax, float ay, float bx, float by, float x, float y) {
        const float ex = bx - ax, ey = by - ay;
        return ((x - ax) * ey - (y - ay) * ex) / sqrtf(ex * ex + ey * ey);
    };
    shape(fminf(x0, fminf(x1, x2)), fminf(y0, fminf(y1, y2)), fmaxf(x0, fmaxf(x1, x2)), fmaxf(y0, fmaxf(y1, y2)), c, [=](float x, float y) {
        return fmaxf(side(x0, y0, x1, y1, x, y), fmaxf(side(x1, y1, x2, y2, x, y), side(x2, y2, x0, y0, x, y)));
    });
}

void canvas_polygon(const float (*p)[2], int n, Rgb c) {
    float nx[8], ny[8], off[8], x0 = 1e9f, y0 = 1e9f, x1 = -1e9f, y1 = -1e9f;
    for (int i = 0; i < n; i++) {
        const float *a = p[i], *b = p[(i + 1) % n], ex = b[0] - a[0], ey = b[1] - a[1], len = sqrtf(ex * ex + ey * ey);
        nx[i] = ey / len; ny[i] = -ex / len; off[i] = a[0] * nx[i] + a[1] * ny[i];
        x0 = fminf(x0, a[0]); y0 = fminf(y0, a[1]); x1 = fmaxf(x1, a[0]); y1 = fmaxf(y1, a[1]);
    }
    shape(x0, y0, x1, y1, c, [&](float x, float y) {
        float d = -1e9f;
        for (int i = 0; i < n; i++) d = fmaxf(d, x * nx[i] + y * ny[i] - off[i]);
        return d;
    });
}

void canvas_glow(float cx, float cy, float radius, Rgb c, float strength) {
    const float k = 1 / (radius * radius);
    for (int y = (int)(cy - radius) > s_y0 ? (int)(cy - radius) : s_y0; y < cy + radius && y < s_y1; y++)
        for (int x = (int)(cx - radius) > s_x0 ? (int)(cx - radius) : s_x0; x < cx + radius && x < s_x1; x++) {
            const float d = 1 - ((x - cx) * (x - cx) + (y - cy) * (y - cy)) * k;
            if (d > 0) cover(x, y, c, d * d * strength);
        }
}

void canvas_art(const char *const *rows, int n, const char *keys, const Rgb *colours, int x, int y, int size, int mirror) {
    for (int j = 0; j < n; j++) {
        const int w = (int)strlen(rows[j]);
        for (int i = 0; i < w;) {
            const char k = rows[j][i];
            int run = 1;
            while (i + run < w && rows[j][i + run] == k) run++;
            const char *at = k == '.' ? 0 : strchr(keys, k);
            if (at) canvas_rect(x + (mirror ? w - i - run : i) * size, y + j * size, run * size, size, colours[at - keys]);
            i += run;
        }
    }
}

void canvas_curve(float x0, float step, const float *h, int n, float thick, Rgb c) {
    const float r = thick / 2, reach = r + 1;
    for (int x = (int)floorf(x0 - reach); x <= (int)(x0 + (n - 1) * step + reach); x++) {
        if (x < s_x0 || x >= s_x1) continue;
        const float px = x + 0.5f - x0;
        int first = (int)floorf((px - reach) / step), last = (int)floorf((px + reach) / step);
        if (first < 0) first = 0;
        if (last > n - 2) last = n - 2;
        float top = CANVAS_H, bottom = 0;
        for (int i = first; i <= last; i++) if (h[i] && h[i + 1]) { top = fminf(top, fminf(h[i], h[i + 1])); bottom = fmaxf(bottom, fmaxf(h[i], h[i + 1])); }
        for (int y = (int)(top - reach); y <= (int)(bottom + reach); y++) {
            if (y < s_y0 || y >= s_y1) continue;
            float near = 1e9f;                             // squared distance to the closest piece
            for (int i = first; i <= last; i++) {
                if (!h[i] || !h[i + 1]) continue;
                const float dy = h[i + 1] - h[i], ex = px - i * step, ey = y + 0.5f - h[i];
                float t = (ex * step + ey * dy) / (step * step + dy * dy);
                t = t < 0 ? 0 : t > 1 ? 1 : t;
                near = fminf(near, (ex - t * step) * (ex - t * step) + (ey - t * dy) * (ey - t * dy));
            }
            cover(x, y, c, r + 0.5f - sqrtf(near));
        }
    }
}

// ------------------------------------------------------------------ text
static unsigned next_code(const char **s) {
    const unsigned char *p = (const unsigned char *)*s;
    unsigned c = *p++, more = c >= 0xF0 ? 3 : c >= 0xE0 ? 2 : c >= 0xC0 ? 1 : 0;
    if (more) c &= 0x3F >> more;
    while (more-- && (*p & 0xC0) == 0x80) c = (c << 6) | (*p++ & 0x3F);
    *s = (const char *)p;
    return c == 0xA0 ? ' ' : c;                            // no-break space: same width, never a line end
}

static const Glyph *find(const Font &f, unsigned code) {
    int lo = 0, hi = f.count - 1;
    while (lo <= hi) {
        const int mid = (lo + hi) / 2;
        if (f.glyphs[mid].code == code) return &f.glyphs[mid];
        if (f.glyphs[mid].code < code) lo = mid + 1; else hi = mid - 1;
    }
    s_missing++;
    return 0;
}
int canvas_missing_glyphs(void) { return s_missing; }

static void draw_glyph(const Glyph &g, int x, int y, Rgb c) {
    const uint8_t *p = kFontData + g.offset;
    for (int j = y; j < y + g.h; j++) {
        const int row = j >= s_y0 && j < s_y1;
        for (int i = x; i < x + g.w;) {
            const int t = *p++, n = (t & 0x80 ? t & 0x7F : t & 0x3F) + 1;
            if (t & 0x80) {
                for (int k = 0; k < n; k++, i++, p++) if (row && i >= s_x0 && i < s_x1) mix(&g_canvas[j * CANVAS_W + i], c, *p + (*p >> 7));
            } else {
                if ((t & 0x40) && row) for (int k = i < s_x0 ? s_x0 : i; k < i + n && k < s_x1; k++) g_canvas[j * CANVAS_W + k] = 0xFF000000u | c;
                i += n;
            }
        }
    }
}

#ifdef CANVAS_TRACE
void (*g_text_trace)(FontId, int, int, int, int, const char *) = 0;
#endif
int canvas_text(FontId id, int x, int baseline, Rgb c, const char *s) {
    const Font &f = kFonts[id];
    int pen = x * 64;
#ifdef CANVAS_TRACE
    const char *whole = s;
#endif
    while (*s) {
        const Glyph *g = find(f, next_code(&s));
        if (!g) continue;
        if (g->w) draw_glyph(*g, (pen + 32) / 64 + g->x, baseline + g->y, c);
        pen += g->advance;
    }
#ifdef CANVAS_TRACE
    if (g_text_trace && pen > x * 64) g_text_trace(id, x, baseline - f.cap, (pen + 63) / 64, baseline, whole);
#endif
    return (pen + 63) / 64;
}

int canvas_text_width(FontId id, const char *s) {
    int w = 0;
    while (*s) if (const Glyph *g = find(kFonts[id], next_code(&s))) w += g->advance;
    return (w + 63) / 64;
}

int canvas_text_centre(FontId id, int middle, int baseline, Rgb c, const char *s) { return canvas_text(id, middle - canvas_text_width(id, s) / 2, baseline, c, s); }
int canvas_cap(FontId id) { return kFonts[id].cap; }

int canvas_text_right(FontId id, int right, int baseline, Rgb c, const char *s) {
    const int x = right - canvas_text_width(id, s);
    canvas_text(id, x, baseline, c, s);
    return x;
}

// The next word, with the mark that French sets apart from it.
static size_t word_length(const char *s) {
    const size_t n = strcspn(s, " ");
    return s[n] && s[n + 1] && strchr(":;!?", s[n + 1]) ? n + 2 : n;
}

// Lays the lines out, draws them when asked, returns how many there are.
static int lay_out(FontId id, int x, int baseline, int width, int line, Rgb c, const char *s, int draw) {
    char row[256] = "";
    int lines = 0;
    while (*s) {
        const size_t used = strlen(row), word = word_length(s);
        char longer[256];
        if (used + word + 2 > sizeof(longer)) break;
        memcpy(longer, row, used);
        if (used) longer[used] = ' ';
        memcpy(longer + used + (used > 0), s, word);
        longer[used + (used > 0) + word] = 0;
        if (used && canvas_text_width(id, longer) > width) {
            if (draw) canvas_text(id, x, baseline + lines * line, c, row);
            lines++;
            row[0] = 0;
            continue;
        }
        strcpy(row, longer);
        s += word;
        while (*s == ' ') s++;
    }
    if (row[0]) { if (draw) canvas_text(id, x, baseline + lines * line, c, row); lines++; }
    return lines;
}

int canvas_text_lines(FontId id, int width, const char *s) { return lay_out(id, 0, 0, width, 0, 0, s, 0); }
void canvas_text_wrap(FontId id, int x, int baseline, int width, int line, Rgb c, const char *s) {
    const int lines = lay_out(id, x, baseline, width, line, c, s, 0);
    // In two lines, a sentence reads best when cut after a comma or a colon.
    const char *cut = 0;
    for (const char *p = s; lines == 2 && (p = strpbrk(p, ",:")) != 0; p++) {
        char head[256];
        if (p[1] != ' ' || (size_t)(p + 2 - s) > sizeof(head)) continue;
        memcpy(head, s, p + 1 - s);
        head[p + 1 - s] = 0;
        static int gap;
        const int a = canvas_text_width(id, head), b = canvas_text_width(id, p + 2), d = a > b ? a - b : b - a;
        if (a > width || b > width || (cut && d >= gap)) continue;
        cut = p;
        gap = d;
    }
    if (cut) {
        char head[256];
        memcpy(head, s, cut + 1 - s);
        head[cut + 1 - s] = 0;
        canvas_text(id, x, baseline, c, head);
        canvas_text(id, x, baseline + line, c, cut + 2);
        return;
    }
    int fit = width;                                       // the narrowest column with as many lines
    while (lines > 1 && fit > width / 3 && lay_out(id, x, baseline, fit - 16, line, c, s, 0) == lines) fit -= 16;
    lay_out(id, x, baseline, fit, line, c, s, 1);
}
