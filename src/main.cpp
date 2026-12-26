// Fournaise - PS4 load test for checking a console after a repair.
// Original homebrew built with the OpenOrbis toolchain.
#include "app.h"
#include "gpu.h"
#include "platform.h"
#include "profile.h"
#include "video.h"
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
    if (scePadInit() != 0) { bootlog("pad: init failed"); return; }
    OrbisUserServiceInitializeParams param;
    param.priority = ORBIS_KERNEL_PRIO_FIFO_LOWEST;
    sceUserServiceInitialize(&param);
    sceUserServiceGetInitialUser(&user);
    s_pad = scePadOpen(user, 0, 0, 0);
    if (s_pad < 0) bootlog("pad: open failed 0x%x", s_pad);
}

static unsigned pad_pressed(void) {
    static const struct { unsigned pad, app; } kMap[] = {
        {ORBIS_PAD_BUTTON_UP, BTN_UP}, {ORBIS_PAD_BUTTON_DOWN, BTN_DOWN}, {ORBIS_PAD_BUTTON_LEFT, BTN_LEFT},
        {ORBIS_PAD_BUTTON_RIGHT, BTN_RIGHT}, {ORBIS_PAD_BUTTON_CROSS, BTN_CROSS}, {ORBIS_PAD_BUTTON_CIRCLE, BTN_CIRCLE},
        {ORBIS_PAD_BUTTON_L1, BTN_L1}, {ORBIS_PAD_BUTTON_R1, BTN_R1}, {ORBIS_PAD_BUTTON_TRIANGLE, BTN_TRIANGLE},
        {ORBIS_PAD_BUTTON_SQUARE, BTN_SQUARE}, {ORBIS_PAD_BUTTON_OPTIONS, BTN_OPTIONS}};
    if (s_pad < 0) return 0;
    OrbisPadData d;
    memset(&d, 0, sizeof(d));
    if (scePadReadState(s_pad, &d) != 0) return 0;
    unsigned now = 0;
    for (const auto &m : kMap) if (d.buttons & m.pad) now |= m.app;
    unsigned pressed = now & ~s_prev;
    s_prev = now;
    return pressed;
}

int main(void) {
    static const char *const kDirs[] = {"/mnt/usb0", "/mnt/usb1", "/data", 0};
    static const char *const kSettings[] = {"/data", "/mnt/usb0", "/mnt/usb1", 0};      // the console first: a drive comes and goes
    bootlog("Fournaise %s, package PS4 %s", APP_VERSION, MODEL_NAME);
    sceSysmoduleLoadModuleInternal(0x80000010u);          // system service, needed before hiding the splash
    plat_thread_is_control();                             // the screen always gets its turn
    int screen = video_init();
    gpu_init();
    sceSystemServiceHideSplashScreen();
    pad_init();
    app_init(kDirs, kSettings);
    for (;;) {
        const int changed = app_tick(pad_pressed());
        if (changed && screen) video_present();             // waits for the screen to refresh
        plat_sleep_us(changed > 1 ? 1000 : 33000);
    }
    return 0;
}
