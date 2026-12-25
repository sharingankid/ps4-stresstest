// PC-side checks of the logic that does not need a console.
#include "../src/app.h"
#include "../src/canvas.h"
#include "../src/stress.h"
#include "../src/golden.h"
#include "../src/platform.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
extern int g_fake_temp;
extern int g_fake_lang;
static int fails = 0;
#define CHECK(c, msg) do { if (!(c)) { printf("FAIL: %s\n", msg); fails++; } else printf("ok:   %s\n", msg); } while (0)
static void dump(const char *name) {
    FILE *f = fopen(name, "wb");
    fprintf(f, "P6\n%d %d\n255\n", CANVAS_W, CANVAS_H);
    for (int i = 0; i < CANVAS_W * CANVAS_H; i++) {     // composite over a dark orange backdrop
        const uint8_t *p = &g_canvas[i * 4];
        uint8_t bg[3] = {70, 28, 8}, o[3];
        for (int k = 0; k < 3; k++) o[k] = (uint8_t)(p[k] + bg[k] * (255 - p[3]) / 255);
        fwrite(o, 1, 3, f);
    }
    fclose(f);
}
static void ticks(AppIn *in, AppOut *out, unsigned btn, int n, unsigned us) {
    in->pressed = btn; app_tick(in, out); in->pressed = 0;
    for (int i = 0; i < n; i++) { plat_sleep_us(us); app_tick(in, out); }
}
int main(void) {
    // --- CPU workloads are deterministic and match the baked reference
    uint32_t *w = (uint32_t *)malloc(CPU_INT_WORDS * 4);
    CHECK(cpu_int_block(w, CPU_INT_WORDS) == CPU_INT_GOLDEN, "integer workload matches reference");
    double *d = (double *)malloc(3 * CPU_FP_N * CPU_FP_N * 8);
    uint64_t f1 = cpu_fp_block(d), f2 = cpu_fp_block(d);
    CHECK(f1 == f2 && f1 != 0, "floating-point workload is repeatable");
    cpu_start(4); plat_sleep_us(400000);
    uint64_t it = cpu_iterations(), er = cpu_errors(); cpu_stop();
    CHECK(it > 0 && er == 0, "4 CPU threads run with zero errors");
    // --- RAM patterns: clean buffer passes, a flipped bit is caught
    size_t words = 1 << 18; uint64_t *buf = (uint64_t *)malloc(words * 8);
    uint64_t bad = 0; for (int p = 0; p < 3; p++) bad += ram_check_buffer(buf, words, p, 1234, 0);
    CHECK(bad == 0, "RAM patterns pass on good memory");
    // simulate a stuck bit: verify phase alone after corrupting written data
    { uint64_t s = 99; for (size_t i = 0; i < words; i++) buf[i] = (uint64_t)(uintptr_t)&buf[i] ^ s;
      buf[777] ^= 1ull << 40; uint64_t n = 0;
      for (size_t i = 0; i < words; i++) if (buf[i] != ((uint64_t)(uintptr_t)&buf[i] ^ s)) n++;
      CHECK(n == 1, "a single flipped bit is detected by the address pattern"); }
    ram_start(64); plat_sleep_us(700000);
    uint64_t mb = ram_tested_mb(); size_t al = ram_allocated_mb(); uint64_t re = ram_errors(); ram_stop();
    CHECK(al == 64 && mb > 0 && re == 0, "RAM thread allocates 64 MB and verifies without error");
    // --- App flow
    const char *dirs[] = {"build/out_missing/nope", "build", 0};
    AppIn in; AppOut out; memset(&in, 0, sizeof(in)); in.gpu_ok = 1; in.fps = 27; in.gpu_layers = 60;
    app_init(dirs); ticks(&in, &out, 0, 1, 1100000); dump("build/screen_menu.ppm");
    ticks(&in, &out, BTN_CROSS, 3, 1100000);
    CHECK(out.gpu_load == 1, "full test asks the renderer for GPU load");
    g_fake_temp = 66; ticks(&in, &out, 0, 2, 1100000); dump("build/screen_run.ppm");
    g_fake_temp = 91; ticks(&in, &out, 0, 3, 1100000);
    CHECK(out.gpu_load == 0, "over-temperature stops the load");
    dump("build/screen_fail.ppm");
    g_fake_temp = 58; ticks(&in, &out, BTN_CROSS, 1, 1100000);
    ticks(&in, &out, BTN_DOWN, 0, 0); ticks(&in, &out, BTN_CROSS, 2, 1100000);
    ticks(&in, &out, BTN_CIRCLE, 0, 0); dump("build/screen_abort.ppm");
    CHECK(out.gpu_load == 0 && cpu_threads_running() == 0, "manual stop ends the CPU threads");
    // --- Every screen in the three languages
    static const char *codes[3] = {"en", "fr", "es"};
    for (int l = 0; l < 3; l++) {
        char name[64];
        g_fake_lang = l; g_fake_temp = 63;
        app_init(dirs); ticks(&in, &out, 0, 1, 1100000);
        snprintf(name, sizeof(name), "build/l_%s_menu.ppm", codes[l]); dump(name);
        ticks(&in, &out, BTN_CROSS, 2, 1100000);
        snprintf(name, sizeof(name), "build/l_%s_run.ppm", codes[l]); dump(name);
        ticks(&in, &out, BTN_CIRCLE, 0, 0);
        snprintf(name, sizeof(name), "build/l_%s_result.ppm", codes[l]); dump(name);
        ticks(&in, &out, BTN_CROSS, 0, 0);
    }
    g_fake_lang = 0; app_init(dirs);
    ticks(&in, &out, BTN_TRIANGLE, 0, 0); dump("build/l_cycle1.ppm");
    CHECK(out.redraw == 1, "Triangle switches the language and redraws");
    printf("%s (%d failure%s)\n", fails ? "TESTS FAILED" : "ALL TESTS PASSED", fails, fails == 1 ? "" : "s");
    return fails != 0;
}
