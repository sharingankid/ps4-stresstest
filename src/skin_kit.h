// Fournaise - what several skins need: words and figures ready to draw, and the shared motion.
#pragma once
#include "canvas.h"
#include "lang.h"
#include "profile.h"
#include "ui.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
typedef unsigned long long ull;

// Values that the skins may show on their way to the state, instead of jumping.
struct Motion { float limit, minutes, row, wipe; };       // wipe: 0 to 1 when a result appears
extern Motion g_motion;

// Texts returned here live until the next call of the same function.
const char *kit_kind(int kind);                           // "Full test"
const char *kit_parts(int kind);                          // "CPU + GPU + RAM"
const char *kit_console(const AppState &s);               // "PS4 Slim, system 14.02"
const char *kit_grouped(ull n);                           // 3 768 591, but 1550
const char *kit_errors(ull n);                            // "0 errors"
const char *kit_verdict(const AppState &s);               // "Passed"
const char *kit_held(const AppState &s);                  // "15 min", or "1 min 20 s of 15 min"
const char *kit_max(void);                                // "max", without its figure
const char *kit_total(const AppState &s);                 // "of 15:00"
const char *kit_skin(const AppState &s);                  // "Skin: Paper"
const char *kit_report(const AppState &s);                // "Report: <path>"
int  kit_notices(const AppState &s, int ids[3]);          // what to know before a test; returns how many

// One line per load of the test, in the order graphics chip, processor, memory.
struct KitLoad { Kind part; int name, ok; char value[80]; ull done, errors; };    // ok: 0 when it could not run
int  kit_loads(const AppState &s, KitLoad out[3]);

// The curve, one point per sample, in degrees; 0 where the sensor was not read. The sensor gives
// whole degrees, so each point is the average of its neighbours, the last one excepted.
const float *kit_curve(const AppState &s);
int  kit_peak(const AppState &s);                         // sample of the highest reading, -1 if none

// Diagnostics: the lines at the top of the page.
struct KitRow { int name; char value[200]; int bad; };
enum { KIT_ROWS = 6 };
int  kit_diagnostics(const AppState &s, KitRow out[KIT_ROWS]);

// The buttons as they look on the controller. Both return the x where a text can follow.
int  kit_button(int x, int baseline, unsigned which, Rgb c, float r);
void kit_button_dots(int x, int y, unsigned which, Rgb c);                        // the same as pixel art, 33 x 33
int  kit_key(FontId f, int x, int baseline, const char *name, Rgb c);             // a button with its name on it
