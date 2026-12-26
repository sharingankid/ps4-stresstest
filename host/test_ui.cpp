// Draws every kind of screen with ordinary and extreme values, in every skin and in the three
// languages, and checks that no text leaves the visible area of a TV, touches another one or lacks
// a letter.
#include "../src/canvas.h"
#include "../src/lang.h"
#include "../src/skin_kit.h"
#include "samples.h"
#include <chrono>
#include <string.h>
struct Box { int x0, y0, x1, y1; char text[120]; };
static Box s_box[400];
static int s_count = 0, s_bad = 0, s_screens = 0;
static void trace(FontId, int x0, int y0, int x1, int y1, const char *text) {
    if (s_count == 400) return;
    Box &b = s_box[s_count++];
    b = {x0, y0, x1, y1, ""};
    snprintf(b.text, sizeof(b.text), "%s", text);
}
static int s_skin = 0;
static void check(AppState s, const char *kind) {
    char name[80];
    s.skin = s_skin;
    snprintf(name, sizeof(name), "%s_%s", ui_skin_file_name(s_skin), kind);
    rest(s);
    s_count = 0;
    const int missing = canvas_missing_glyphs();
    g_text_trace = trace; ui_draw(s, s.t_start + s.elapsed_s * 1000000ull); g_text_trace = 0;
    s_screens++;
    if (canvas_missing_glyphs() != missing) { printf("FAIL: %s (%s): a letter is missing from the font\n", name, T(S_LANG_NAME)); s_bad++; }
    for (int i = 0; i < s_count; i++) {
        const Box &a = s_box[i];
        if (a.x0 < 80 || a.x1 > 1840 || a.y0 < 36 || a.y1 > 1044) { printf("FAIL: %s (%s): \"%s\" leaves the visible area (%d to %d)\n", name, T(S_LANG_NAME), a.text, a.x0, a.x1); s_bad++; }
        for (int j = 0; j < i; j++) {
            const Box &b = s_box[j];
            if (a.x0 < b.x1 + 4 && b.x0 < a.x1 + 4 && a.y0 < b.y1 && b.y0 < a.y1) { printf("FAIL: %s (%s): \"%s\" touches \"%s\"\n", name, T(S_LANG_NAME), a.text, b.text); s_bad++; }
        }
    }
    // Without errors, every load of the test shows its name, its work and its error count.
    const Figures &f = s.fig;
    if (s.skin != SKIN_CLASSIC && (s.scr == SCR_RUN || s.scr == SCR_RESULT) && !f.cpu_err && !f.gpu_err && !f.ram_err) {
        KitLoad loads[3];
        const int n = kit_loads(s, loads);
        const auto shown = [](const char *text) { int k = 0; for (int i = 0; i < s_count; i++) k += strstr(s_box[i].text, text) != 0; return k; };
        for (int i = 0; i < n; i++)
            if (!shown(loads[i].value) || (loads[i].done && shown(kit_errors(0)) < 1)) { printf("FAIL: %s (%s): \"%s\" is not shown\n", name, T(S_LANG_NAME), loads[i].value); s_bad++; }
    }
    char path[200];
    snprintf(path, sizeof(path), "build/ui/%s_%d.ppm", name, lang_get());
    shot(path);
}
static void result(AppState s, AppResult r, int reason, const char *name) {
    s.scr = SCR_RESULT; s.result = r; s.report = "/mnt/usb0/fournaise/fournaise_SLIM_20261226_180512.txt";
    char missing[64];
    snprintf(missing, sizeof(missing), "%s, %s, %s", T(S_GPU), T(S_RAM), T(S_TEMPERATURE));
    if (reason == S_R_PARTIAL) snprintf(s.why, sizeof(s.why), T(reason), missing);
    else snprintf(s.why, sizeof(s.why), "%s", T(reason));
    check(s, name);
}
int main(void) {
    for (s_skin = 0; s_skin < SKIN_COUNT; s_skin++) for (int l = 0; l < LANG_COUNT; l++) {
        lang_set(l);
        char name[64];
        for (int k = 0; k < K_COUNT; k++) for (int d = 0; d < DURATION_COUNT; d++) {
            AppState s = sample((Kind)k, kDurations[d], 0, 46);
            s.scr = SCR_MENU; s.limit_c = d == 0 ? 60 : d == 1 ? 85 : 95;
            snprintf(name, sizeof(name), "menu%d%d", k, d); check(s, name);
            s.temp_ok = 0; s.gpu_ready = 0; s.is_pro = 1;
            snprintf(name, sizeof(name), "menuwarn%d%d", k, d); check(s, name);
            for (int part = 0; part < 4; part++) {
                static const int kAt[4] = {0, 40, 97, 100};
                AppState r = sample((Kind)k, kDurations[d], kDurations[d] * 60 * kAt[part] / 100, 80);
                r.scr = SCR_RUN;
                snprintf(name, sizeof(name), "run%d%d%d", k, d, part); check(r, name);
            }
        }
        AppState hour = sample(K_FULL, 60, 3600, 80);
        hour.scr = SCR_RUN; hour.temp_now = hour.temp_max = 101; hour.over_count = 1; check(hour, "run_hot");
        hour.over_count = 0; hour.temp_ok = 0; hour.temp_max = 79; memset(hour.hist + HIST_MAX / 2, 0, HIST_MAX / 2); check(hour, "run_lost");      // the sensor stops answering
        hour.temp_max = 0; memset(hour.hist, 0, HIST_MAX); hour.use_gpu = 0; hour.fig.gpu_batches = 0; check(hour, "run_blind");
        result(sample(K_FULL, 15, 900, 79.5), RES_PASS, S_R_PASS, "pass");
        result(sample(K_FULL, 60, 3600, 79.5), RES_PASS, S_R_PASS_NO_TEMP, "pass60");
        result(sample(K_RAM, 5, 300, 55), RES_PASS, S_R_PASS, "pass_ram");
        result(sample(K_FULL, 15, 80, 80), RES_ABORT, S_R_ABORT, "abort");
        result(sample(K_FULL, 60, 0, 80), RES_ABORT, S_R_ABORT, "abort0");
        result(sample(K_FULL, 60, 3400, 80), RES_ABORT, S_R_ABORT, "abort_late");
        result(sample(K_FULL, 15, 300, 85.5), RES_FAIL, S_R_LIMIT, "hot");
        AppState bad = sample(K_FULL, 60, 3599, 80);
        bad.fig.gpu_err = 1; bad.fig.cpu_err = 987654321; bad.fig.ram_err = 123456; bad.fig.gflops = 4123;
        result(bad, RES_FAIL, S_R_RAM, "errors"); result(bad, RES_FAIL, S_R_GPU_HANG, "hang");
        AppState late = sample(K_FULL, 15, 300, 95.5);
        late.limit_c = 95; result(late, RES_FAIL, S_R_LIMIT, "hot95");
        AppState blind = sample(K_FULL, 15, 900, 80);
        blind.temp_ok = blind.temp_max = 0; blind.use_gpu = 0; blind.fig.gpu_batches = blind.fig.cpu_it = blind.fig.ram_mb = 0; memset(blind.hist, 0, sizeof(blind.hist));
        result(blind, RES_PARTIAL, S_R_PARTIAL, "partial");
        AppState dead = sample(K_GPU, 5, 2, 60);
        dead.gpu = GPU_NOT_STARTED; dead.fig.gpu_batches = 0;
        result(dead, RES_PARTIAL, S_R_GPU_START, "gpu_dead");
        AppState diag = sample(K_FULL, 15, 0, 46);
        diag.scr = SCR_DIAG; check(diag, "diag"); diag.temp_ok = 0; check(diag, "diag_blind");
    }
    printf("%s %d screens, no text out of view, missing or on top of another\n", s_bad ? "FAIL:" : "ok:  ", s_screens);
    for (int k = 0; k < SKIN_COUNT; k++) {
        AppState s = sample(K_FULL, 15, 900, 79.5);
        s.scr = SCR_RUN; s.skin = k;
        const auto t0 = std::chrono::steady_clock::now();
        for (int i = 0; i < 100; i++) ui_draw(s, s.t_end);
        printf("      %s skin: one image takes %.1f ms here\n", ui_skin_file_name(k), std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count() / 100);
    }
    return s_bad != 0;
}
