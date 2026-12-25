// Fournaise - PS4 load test for checking a console after a repair.
// Original homebrew built with the OpenOrbis toolchain.
#include "app.h"
#include "canvas.h"
#include "gfx.h"
#include "platform.h"
#include "profile.h"
#include <orbis/Pad.h>
#include <orbis/Sysmodule.h>
#include <orbis/SystemService.h>
#include <orbis/UserService.h>
#include <orbis/libkernel.h>
#include <string.h>

static int s_pad = -1;
static unsigned s_prev = 0;

static void pad_init(void) {
    int user = 0;
    if (scePadInit() != 0) { bootlog("scePadInit failed"); return; }
    OrbisUserServiceInitializeParams param;
    param.priority = ORBIS_KERNEL_PRIO_FIFO_LOWEST;
    sceUserServiceInitialize(&param);
    sceUserServiceGetInitialUser(&user);
    s_pad = scePadOpen(user, 0, 0, 0);
    if (s_pad < 0) bootlog("scePadOpen failed 0x%x", s_pad);
}

static unsigned pad_pressed(void) {
    if (s_pad < 0) return 0;
    OrbisPadData d;
    memset(&d, 0, sizeof(d));
    if (scePadReadState(s_pad, &d) != 0) return 0;
    unsigned b = 0;
    if (d.buttons & ORBIS_PAD_BUTTON_UP) b |= BTN_UP;
    if (d.buttons & ORBIS_PAD_BUTTON_DOWN) b |= BTN_DOWN;
    if (d.buttons & ORBIS_PAD_BUTTON_LEFT) b |= BTN_LEFT;
    if (d.buttons & ORBIS_PAD_BUTTON_RIGHT) b |= BTN_RIGHT;
    if (d.buttons & ORBIS_PAD_BUTTON_CROSS) b |= BTN_CROSS;
    if (d.buttons & ORBIS_PAD_BUTTON_CIRCLE) b |= BTN_CIRCLE;
    if (d.buttons & ORBIS_PAD_BUTTON_L1) b |= BTN_L1;
    if (d.buttons & ORBIS_PAD_BUTTON_R1) b |= BTN_R1;
    if (d.buttons & ORBIS_PAD_BUTTON_TRIANGLE) b |= BTN_TRIANGLE;
    unsigned edge = b & ~s_prev;
    s_prev = b;
    return edge;
}

int main(void) {
    static const char *const kDirs[] = {"/mnt/usb0", "/mnt/usb1", "/data", 0};
    bootlog("Fournaise %s - build PS4 %s", APP_VERSION, MODEL_NAME);
    sceSysmoduleLoadModuleInternal(0x80000010u);          // system service, needed before hiding the splash
    int gpu = gfx_init();
    int sw = 0;
    if (!gpu) {
        bootlog("GPU renderer unavailable, switching to the software display");
        sw = swv_init();
    }
    sceSystemServiceHideSplashScreen();
    pad_init();
    app_init(kDirs);

    AppIn in;
    AppOut out;
    memset(&in, 0, sizeof(in));
    memset(&out, 0, sizeof(out));
    for (;;) {
        in.pressed = pad_pressed();
        in.gpu_ok = gpu;
        in.fps = gpu ? gfx_fps() : 0;
        in.gpu_layers = gpu ? gfx_layers() : 0;
        in.gpu_fault = gpu ? gfx_fault() : 0;
        app_tick(&in, &out);
        if (gpu) {
            if (out.redraw) gfx_upload_canvas();
            gfx_frame(out.gpu_load);
        } else {
            if (out.redraw && sw) swv_present();
            plat_sleep_us(33000);
        }
    }
    return 0;
}
