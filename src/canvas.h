// Fournaise - software canvas: the whole interface is drawn here, at the size of the screen.
#pragma once
#include <stdint.h>
#define CANVAS_W 1920
#define CANVAS_H 1080
typedef uint32_t Rgb;                                     // 0xRRGGBB
extern uint32_t g_canvas[CANVAS_W * CANVAS_H];            // 0xFFRRGGBB, the layout of the video output

void canvas_clip(int x0, int y0, int x1, int y1);         // nothing is drawn outside
void canvas_clip_off(void);
void canvas_rect(int x, int y, int w, int h, Rgb c);
void canvas_tint(int x, int y, int w, int h, Rgb c, int amount);                  // 0 (nothing) to 256 (solid)
void canvas_hatch(int x, int y, int w, int h, int period, Rgb c);
void canvas_line(float x0, float y0, float x1, float y1, float thick, Rgb c);     // rounded ends
void canvas_ring(float cx, float cy, float radius, float thick, Rgb c);           // thick >= radius: disc
void canvas_frame(float x, float y, float w, float h, float radius, float thick, Rgb c);
void canvas_triangle(float x0, float y0, float x1, float y1, float x2, float y2, Rgb c);
void canvas_polygon(const float (*p)[2], int n, Rgb c);   // convex, clockwise on screen, up to 8 corners
void canvas_glow(float cx, float cy, float radius, Rgb c, float strength);        // light that fades with distance
// Pixel art: one letter per pixel, '.' for nothing, anything else looked up in `keys` for its colour.
void canvas_art(const char *const *rows, int n, const char *keys, const Rgb *colours, int x, int y, int size, int mirror);

// A backdrop that takes long to draw is kept aside, under a number of its own.
int  canvas_restore(uint32_t key);                        // 1 when the backdrop with this number is back
void canvas_keep(uint32_t key);                           // remembers the canvas as it is
// A curve through n heights, one every `step` pixels from x0. A height of 0 leaves a gap.
void canvas_curve(float x0, float step, const float *y, int n, float thick, Rgb c);

enum FontId { F_MONO, F_MONO_BIG, F_SMALL, F_BODY, F_BODYB, F_TITLE, F_TIME, F_VERDICT, F_HUGE, F_SILK, F_SILK_BIG, F_SILK_TIME, F_SILK_HUGE,
              F_DOTS, F_DOTS_BIG, F_CASE, F_CASE_BIG, F_SCREEN, F_SCREEN_BIG, F_HEAT, F_HEAT_BIG, F_HEAT_TIME, F_HEAT_HUGE, F_PIXEL_SMALL, F_PIXEL, F_PIXEL_BIG, F_PIXEL_HUGE, F_PIXEL_TITLE };
int  canvas_text(FontId f, int x, int baseline, Rgb c, const char *utf8);         // returns the end x
int  canvas_text_right(FontId f, int right, int baseline, Rgb c, const char *utf8);   // returns the start x
int  canvas_text_width(FontId f, const char *utf8);
// Splits a sentence into as few lines as `width` allows, of about the same length.
void canvas_text_wrap(FontId f, int x, int baseline, int width, int line, Rgb c, const char *utf8);
int  canvas_text_lines(FontId f, int width, const char *utf8);       // how many lines that makes
int  canvas_text_centre(FontId f, int middle, int baseline, Rgb c, const char *utf8);    // returns the end x
int  canvas_cap(FontId f);                                // height of the capitals
int  canvas_missing_glyphs(void);                         // characters asked for that a font does not have
#ifdef CANVAS_TRACE
extern void (*g_text_trace)(FontId f, int x0, int y0, int x1, int y1, const char *utf8);  // PC tests: every text drawn
#endif
