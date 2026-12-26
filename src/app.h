// Fournaise - application logic and screens (platform independent).
#pragma once
#include <stdint.h>
enum { BTN_UP = 1, BTN_DOWN = 2, BTN_LEFT = 4, BTN_RIGHT = 8, BTN_CROSS = 16, BTN_CIRCLE = 32, BTN_L1 = 64, BTN_R1 = 128,
       BTN_TRIANGLE = 256, BTN_SQUARE = 512 };
typedef enum { RES_NONE = -1, RES_PASS, RES_PARTIAL, RES_FAIL, RES_ABORT } AppResult;
void app_init(const char *const *report_dirs);
// pressed: buttons that went down since the last call. Returns 1 when g_canvas has changed.
int  app_tick(unsigned pressed);
// For the PC tests.
AppResult   app_last_result(void);
const char *app_timer_text(void);     // as last drawn
int         app_is_running(void);
