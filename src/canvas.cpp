#include "canvas.h"
#include "font_data.h"
#include <string.h>
#include <stdlib.h>

uint8_t g_canvas[CANVAS_W * CANVAS_H * 4];

void canvas_clear(void) { memset(g_canvas, 0, sizeof(g_canvas)); }

// Blend one premultiplied source pixel with coverage cov (0..255) over the canvas.
static inline void put(int x, int y, Color c, unsigned cov) {
    if ((unsigned)x >= CANVAS_W || (unsigned)y >= CANVAS_H) return;
    unsigned a = (c.a * cov + 127) / 255;
    if (!a) return;
    uint8_t *p = &g_canvas[(y * CANVAS_W + x) * 4];
    unsigned ia = 255 - a;
    p[0] = (uint8_t)((c.r * a + p[0] * ia + 127) / 255);
    p[1] = (uint8_t)((c.g * a + p[1] * ia + 127) / 255);
    p[2] = (uint8_t)((c.b * a + p[2] * ia + 127) / 255);
    p[3] = (uint8_t)(a + (p[3] * ia + 127) / 255);
}

void canvas_rect(int x, int y, int w, int h, Color c) {
    for (int j = y; j < y + h; j++)
        for (int i = x; i < x + w; i++) put(i, j, c, 255);
}

void canvas_frame(int x, int y, int w, int h, int t, Color c) {
    canvas_rect(x, y, w, t, c);
    canvas_rect(x, y + h - t, w, t, c);
    canvas_rect(x, y + t, t, h - 2 * t, c);
    canvas_rect(x + w - t, y + t, t, h - 2 * t, c);
}

void canvas_line(int x0, int y0, int x1, int y1, int thick, Color c) {
    int dx = abs(x1 - x0), dy = abs(y1 - y0);
    int steps = dx > dy ? dx : dy;
    if (steps == 0) { canvas_rect(x0, y0, thick, thick, c); return; }
    // Opaque stamp per step; overlapping stamps of a translucent colour would
    // darken, so callers use opaque colours for lines.
    for (int s = 0; s <= steps; s++) {
        int x = x0 + (x1 - x0) * s / steps, y = y0 + (y1 - y0) * s / steps;
        for (int j = 0; j < thick; j++)
            for (int i = 0; i < thick; i++) {
                if ((unsigned)(x + i) >= CANVAS_W || (unsigned)(y + j) >= CANVAS_H) continue;
                uint8_t *p = &g_canvas[((y + j) * CANVAS_W + x + i) * 4];
                p[0] = c.r; p[1] = c.g; p[2] = c.b; p[3] = c.a;
            }
    }
}

// Minimal UTF-8 decoder limited to Latin-1; anything else becomes '?'.
static unsigned next_cp(const unsigned char **s) {
    unsigned c = *(*s)++;
    if (c < 0x80) return c;
    if ((c & 0xE0) == 0xC0 && (**s & 0xC0) == 0x80) {
        unsigned cp = ((c & 0x1F) << 6) | (*(*s)++ & 0x3F);
        return cp < 256 ? cp : '?';
    }
    while ((**s & 0xC0) == 0x80) (*s)++;
    return '?';
}

int canvas_text_width(int big, const char *utf8) {
    const unsigned char *s = (const unsigned char *)utf8;
    int n = 0;
    while (*s) { next_cp(&s); n++; }
    return n * (big ? FONT_BIG_W : FONT_SMALL_W);
}

int canvas_text(int x, int y, int big, Color c, const char *utf8) {
    const unsigned char *s = (const unsigned char *)utf8;
    const int gw = big ? FONT_BIG_W : FONT_SMALL_W, gh = big ? FONT_BIG_H : FONT_SMALL_H;
    while (*s) {
        unsigned cp = next_cp(&s);
        if (cp >= 32) {
            const uint8_t *g = big ? font_big[cp - 32] : font_small[cp - 32];
            for (int j = 0; j < gh; j++)
                for (int i = 0; i < gw; i++) {
                    unsigned cov = g[j * gw + i];
                    if (cov) put(x + i, y + j, c, cov);
                }
        }
        x += gw;
    }
    return x;
}
