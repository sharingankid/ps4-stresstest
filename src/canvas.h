// Fournaise - software canvas for the on-screen interface (RGBA8, premultiplied alpha).
#pragma once
#include <stdint.h>
#define CANVAS_W 1280
#define CANVAS_H 720
typedef struct { uint8_t r, g, b, a; } Color;
extern uint8_t g_canvas[CANVAS_W * CANVAS_H * 4];
void canvas_clear(void);                                    // fully transparent
void canvas_rect(int x, int y, int w, int h, Color c);       // alpha-blended fill
void canvas_frame(int x, int y, int w, int h, int t, Color c);
void canvas_line(int x0, int y0, int x1, int y1, int thick, Color c);
int  canvas_text(int x, int y, int big, Color c, const char *utf8); // returns end x
int  canvas_text_width(int big, const char *utf8);
