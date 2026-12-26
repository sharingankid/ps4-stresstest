// Draws the pictures of the README on a PC, with sample values: preview <folder>
#include "../src/app.h"
#include "../src/canvas.h"
#include "../src/gpu.h"
#include "../src/platform.h"
#include <math.h>
#include <stdio.h>
extern uint64_t g_clock_offset;
extern const char *g_fake_fw;
extern int g_fake_temp, g_fake_cores;
static void dump(const char *dir, const char *name) {
    char path[256];
    snprintf(path, sizeof(path), "%s/%s.ppm", dir, name);
    FILE *f = fopen(path, "wb");
    if (!f) return;
    fprintf(f, "P6\n%d %d\n255\n", CANVAS_W, CANVAS_H);
    for (int i = 0; i < CANVAS_W * CANVAS_H; i++) {
        const uint8_t *p = &g_canvas[i * 4];
        const uint8_t bg[3] = {28, 14, 10};
        for (int k = 0; k < 3; k++) fputc(p[k] + bg[k] * (255 - p[3]) / 255, f);
    }
    fclose(f);
}
int main(int argc, char **argv) {
    static const char *const kDirs[] = {"build", 0};
    const char *out = argc > 1 ? argv[1] : "build";
    g_fake_fw = "11.00"; g_fake_cores = 7; g_fake_temp = 44;
    gpu_init(); app_init(kDirs); app_tick(0);
    dump(out, "preview-menu");
    app_tick(BTN_CROSS);
    for (int s = 0; s < 280; s++) {                     // seven minutes of a 15-minute test
        g_clock_offset += 1500000;
        g_fake_temp = (int)(71.0 - 27.0 * exp(-s / 60.0) + 0.6 * sin(s * 0.06));
        app_tick(0);
        plat_sleep_us(20000);
    }
    for (int i = 0; i < 35; i++) { plat_sleep_us(100000); app_tick(0); }
    dump(out, "preview-test");
    app_tick(BTN_CIRCLE);
    return 0;
}
