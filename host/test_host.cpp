// PC-side checks of everything that does not need a console.
#include "../src/app.h"
#include "../src/canvas.h"
#include "../src/golden.h"
#include "../src/hen.h"
#include "../src/gpu.h"
#include "../src/platform.h"
#include "../src/profile.h"
#include "../src/stress.h"
#include "../src/ui.h"
#include "../src/video.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
extern int g_fake_temp, g_fake_temp_error, g_fake_direct, g_fake_rights, g_rights_asked, g_fake_no_blocks;
extern int g_gpu_missing, g_gpu_refuse, g_gpu_garbage, g_gpu_flip_batch, g_gpu_hang_batch, g_gpu_late_batch, g_gpu_submitted;
static const char *const kDirs[] = {"build/out_missing/nope", "build", 0}, *const kSettings[] = {"build/out_missing/nope", "build", 0};
static const char *const kSkinFile = "build/fournaise/skin.txt";
static int fails = 0;
#define CHECK(c, msg) do { if (!(c)) { printf("FAIL: %s\n", msg); fails++; } else printf("ok:   %s\n", msg); } while (0)

static void fresh(void) {
    g_fake_temp = 61; g_fake_direct = g_fake_temp_error = g_fake_rights = g_rights_asked = g_fake_no_blocks = 0;
    g_gpu_missing = g_gpu_refuse = g_gpu_garbage = g_gpu_flip_batch = g_gpu_hang_batch = g_gpu_late_batch = g_gpu_submitted = 0;
}
static void boot(void) { gpu_init(); app_init(kDirs, kSettings); app_tick(0); }
static void run_until_result(int limit_ms) { for (int i = 0; i < limit_ms / 10 && app_is_running(); i++) { plat_sleep_us(10000); app_tick(0); } }
// Starts menu entry n (0 full, 1 CPU, 2 GPU, 3 RAM): "5 minutes" lasts 1.5 s here, "15 minutes" 4.5 s.
static void launch(int n, int longer = 0) {
    for (int i = 0; i < n; i++) app_tick(BTN_DOWN);
    if (!longer) app_tick(BTN_LEFT);
    app_tick(BTN_CROSS);
}

int main(void) {
    // --- Workloads
    // The bug the console hit: the loader answered 256 (version 1.00) but the old code read a
    // stray carry flag as failure and skipped the rights request.
    CHECK(hen_interface_present(256) && hen_interface_present(0x100) && hen_interface_present(0x200),
          "a loader version is recognised as present");
    CHECK(!hen_interface_present(78) && !hen_interface_present(-38) && !hen_interface_present(0x80020002L),
          "a system-call error number is not mistaken for a loader");

    uint32_t *w = (uint32_t *)malloc(CPU_INT_WORDS * 4);
    CHECK(cpu_int_block(w, CPU_INT_WORDS) == CPU_INT_GOLDEN, "integer workload matches reference");
    double *d = (double *)malloc(3 * CPU_FP_N * CPU_FP_N * 8);
    uint64_t f1 = cpu_fp_block(d), f2 = cpu_fp_block(d);
    CHECK(f1 == f2 && f1 != 0, "floating-point workload is repeatable");
    size_t words = 1 << 18; uint64_t *buf = (uint64_t *)malloc(words * 8), bad = 0;
    for (int p = 0; p < 3; p++) bad += ram_check_buffer(buf, words, p, 1234, 0);
    CHECK(bad == 0, "memory patterns pass on good memory");
    uint32_t a[64], b[64], c[64];
    gpu_reference(100, 0, a); gpu_reference(100, 0, b); gpu_reference(100, 1, c);
    CHECK(!memcmp(a, b, 256) && memcmp(a, c, 256), "GPU reference is repeatable and depends on the seed");

    // --- The bug seen on the console: the timer must be right on the very first image
    fresh(); boot(); launch(0);
    printf("      first image after start shows %s\n", app_timer_text());
    CHECK(!strcmp(app_timer_text(), "00:00"), "timer starts at 00:00");
    app_tick(BTN_CIRCLE);
    CHECK(app_last_result() == RES_ABORT && cpu_threads_running() == 0, "stopping by hand ends the test");

    // --- GPU speed: found by calibration, then measured
    extern double g_gpu_speed;
    static const double speeds[] = {1700, 3900};
    for (double speed : speeds) {
        fresh(); g_gpu_speed = speed; boot(); launch(2, 1); run_until_result(20000);
        const double measured = gpu_gflops_average();
        printf("      simulated %.0f GFLOPS, measured %.0f\n", speed, measured);
        CHECK(app_last_result() == RES_PASS && measured > speed * 0.93 && measured < speed * 1.03, "GPU speed is measured correctly");
    }
    g_gpu_speed = 1700;

    // --- Verdicts (durations are shortened in this build)
    fresh(); boot(); launch(0); run_until_result(20000);
    CHECK(app_last_result() == RES_PASS && gpu_batches() > 0 && ram_tested_mb() > 0, "full test passes when every load ran");
    fresh(); g_gpu_missing = 1; boot(); launch(0); run_until_result(20000);
    CHECK(app_last_result() == RES_PARTIAL, "full test without GPU is reported as partial, not passed");
    fresh(); g_gpu_missing = 1; boot(); launch(2);
    CHECK(!app_is_running(), "GPU test refuses to start without a GPU driver");
    fresh(); g_gpu_garbage = 1; boot(); launch(0); run_until_result(20000);
    CHECK(app_last_result() == RES_PARTIAL, "a GPU program that never worked gives partial, not a hardware failure");
    fresh(); g_gpu_refuse = 1; boot(); launch(2); run_until_result(20000);
    CHECK(app_last_result() == RES_PARTIAL, "GPU test that cannot start says so");
    fresh(); g_fake_no_blocks = 1; boot(); launch(3); run_until_result(20000);
    CHECK(app_last_result() == RES_PARTIAL, "memory test without memory is partial, not passed");
    fresh(); g_gpu_flip_batch = 40; boot(); launch(2); run_until_result(20000);
    CHECK(app_last_result() == RES_FAIL && gpu_errors() == 1, "one wrong bit in one GPU batch is caught");
    fresh(); g_gpu_flip_batch = 1; boot(); launch(2); run_until_result(20000);
    CHECK(app_last_result() == RES_FAIL && gpu_errors() == 1, "one wrong bit in the very first batch is caught too");
    fresh(); g_gpu_late_batch = 40; boot(); launch(2); run_until_result(20000);
    CHECK(app_last_result() == RES_PASS && gpu_errors() == 0, "a result that arrives late is not called an error");
    fresh(); g_gpu_hang_batch = 40; boot(); launch(2); run_until_result(20000);
    CHECK(app_last_result() == RES_FAIL, "a GPU that stops answering just before the end fails the test");
    fresh(); boot(); launch(1, 1); g_fake_temp = 91; run_until_result(20000);
    CHECK(app_last_result() == RES_FAIL, "too hot stops the test");
    fresh(); boot(); launch(1, 1); run_until_result(20000);
    CHECK(app_last_result() == RES_PASS, "the same test passes when it is not too hot");

    // --- Screen: once a second during a test, so that drawing takes nothing from the loads
    fresh(); boot(); launch(1, 1);
    int drawn = 0;
    for (int i = 0; i < 200; i++) { plat_sleep_us(10000); drawn += app_tick(0) != 0; }
    printf("      %d images in two seconds of test\n", drawn);
    CHECK(drawn >= 1 && drawn <= 4, "the screen is redrawn once a second during a test");
    app_tick(BTN_OPTIONS); app_tick(BTN_CIRCLE);           // the paper skin is the one that moves
    int moving = 0, still = 0;
    for (int i = 0; i < 60; i++) { plat_sleep_us(33000); const int r = app_tick(0); moving += r == 2; still = r == 2 ? 0 : still + 1; }
    CHECK(moving > 3 && moving < 40 && still > 10, "the verdict unrolls, then the screen rests");

    // --- Skins
    const auto kept = [](const char *name) { char b[16] = ""; if (FILE *f = fopen(kSkinFile, "r")) { if (fscanf(f, "%15s", b) != 1) b[0] = 0; fclose(f); } return !strcmp(b, name); };
    const auto pixel = [] { return g_canvas[1000 * CANVAS_W + 20] & 0xFFFFFF; };
    remove(kSkinFile); fresh(); boot();
    const uint32_t classic = pixel();
    CHECK(classic == 0x1C0E0A, "the original look is the default");
    uint32_t seen = classic;
    int each = 1;
    for (int k = 1; k < SKIN_COUNT; k++) { app_tick(BTN_OPTIONS); each &= pixel() != seen && kept(ui_skin_file_name(k)); seen = pixel(); }
    CHECK(each, "Options goes through every skin and keeps each choice");
    boot();
    CHECK(pixel() == seen && kept(ui_skin_file_name(SKIN_COUNT - 1)), "the chosen skin is back at the next launch");
    launch(1, 1); app_tick(BTN_OPTIONS);
    CHECK(app_is_running() && pixel() == classic && kept("classic"), "the first skin follows the last one, and a test goes on meanwhile");
    app_tick(BTN_CIRCLE);
    if (FILE *f = fopen(kSkinFile, "w")) { fputs("something else\n", f); fclose(f); }
    boot();
    CHECK(pixel() == classic, "an unknown skin name gives the default one");
    remove(kSkinFile);

    // --- Sensors
    fresh(); g_fake_temp_error = (int)0x80020001; boot(); app_tick(BTN_SQUARE);
    CHECK(g_rights_asked == 1, "rights are requested when the sensors refuse");
    fresh(); g_fake_temp_error = (int)0x80020001; boot(); launch(0); run_until_result(20000);
    CHECK(app_last_result() == RES_PARTIAL, "full test without temperature is partial, not passed");
    fresh(); g_fake_temp_error = (int)0x80020001; boot(); launch(3); run_until_result(20000);
    CHECK(app_last_result() == RES_PASS, "memory test alone does not need the temperature");
    fresh(); g_fake_temp_error = (int)0x80020001; g_fake_rights = 1; boot(); launch(1, 1); g_fake_temp = 91; run_until_result(20000);
    CHECK(app_last_result() == RES_FAIL, "once rights are granted the automatic stop works");
    fresh(); g_fake_temp_error = (int)0x80020001; g_fake_direct = 1; boot(); launch(1, 1); g_fake_temp = 91; run_until_result(20000);
    CHECK(app_last_result() == RES_FAIL, "the device file takes over when the library refuses");
    fresh(); boot();
    CHECK(g_rights_asked == 0, "no rights are requested when the sensors answer");

    printf("%s (%d failure%s)\n", fails ? "TESTS FAILED" : "ALL TESTS PASSED", fails, fails == 1 ? "" : "s");
    return fails != 0;
}
