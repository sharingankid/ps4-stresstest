// PC preview: runs the real renderer and the real screens against the software GL stand-in.
#include "../src/app.h"
#include "../src/gfx.h"
#include "../src/platform.h"
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
void bootlog(const char *fmt, ...) { va_list ap; va_start(ap, fmt); vprintf(fmt, ap); va_end(ap); putchar('\n'); }
int main(void) {
    const char *dirs[] = {"build", 0};
    if (!gfx_init()) { printf("renderer init FAILED\n"); return 1; }
    AppIn in; AppOut out; memset(&in, 0, sizeof(in)); in.gpu_ok = 1;
    app_init(dirs);
    plat_sleep_us(1100000); app_tick(&in, &out); gfx_upload_canvas(); gfx_frame(0);            // frame 0: menu, idle scene
    in.pressed = BTN_CROSS; app_tick(&in, &out); in.pressed = 0;
    in.fps = 28; in.gpu_layers = 140; gfx_debug_set_layers(140);
    plat_sleep_us(1100000); app_tick(&in, &out); gfx_upload_canvas(); gfx_frame(1);            // frame 1: test running, loaded scene
    in.pressed = BTN_CIRCLE; app_tick(&in, &out);
    printf("renderer preview done, fault=%d\n", gfx_fault());
    return gfx_fault();
}
