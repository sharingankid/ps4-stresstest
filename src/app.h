// Fournaise - application logic and screens (platform independent).
#pragma once
#include <stdint.h>
enum { BTN_UP = 1, BTN_DOWN = 2, BTN_LEFT = 4, BTN_RIGHT = 8, BTN_CROSS = 16, BTN_CIRCLE = 32, BTN_L1 = 64, BTN_R1 = 128, BTN_TRIANGLE = 256 };
typedef struct {
    unsigned pressed;      // buttons that went down since the last tick
    float fps;             // measured by the renderer
    int gpu_layers;        // current adaptive GPU load
    int gpu_ok;            // 1 if the GPU renderer is running
    int gpu_fault;         // 1 if the renderer reported an error
} AppIn;
typedef struct {
    int gpu_load;          // 1: renderer should saturate the GPU
    int redraw;            // 1: canvas changed
} AppOut;
void app_init(const char *const *report_dirs);
void app_tick(const AppIn *in, AppOut *out);
