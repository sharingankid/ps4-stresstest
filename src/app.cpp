#include "app.h"
#include "gpu.h"
#include "lang.h"
#include "platform.h"
#include "profile.h"
#include "report.h"
#include "state.h"
#include "stress.h"
#include "ui.h"
#include "video.h"
#include <stdio.h>
#include <string.h>

typedef unsigned long long ull;
static AppState A;
static const char *const *s_settings_dirs;

// ------------------------------------------------------------------ sensors
static int read_sensor(int (*read)(int *), const char *name, int *celsius) {
    const int rc = read(celsius);
    const size_t n = strlen(A.temp_detail);
    snprintf(A.temp_detail + n, sizeof(A.temp_detail) - n, rc ? "%s%s 0x%08x" : "%s%s %d", n ? ", " : "", name, rc ? rc : *celsius);
    return rc == 0 && *celsius >= 1 && *celsius <= 150;                                        // ignore nonsense
}

static int read_temp(void) {
    int c = 0, s = 0;
    A.temp_detail[0] = 0;
    const int okc = read_sensor(plat_cpu_temp, "CPU", &c), oks = read_sensor(plat_soc_temp, "SoC", &s);
    if (okc && oks) A.temp_now = c > s ? c : s;
    else if (okc || oks) A.temp_now = okc ? c : s;
    else if (read_sensor(plat_direct_temp, "ICC", &c)) A.temp_now = c;
    else return A.temp_ok = 0;
    return A.temp_ok = 1;
}

void app_init(const char *const *dirs, const char *const *settings_dirs) {
    memset(&A, 0, sizeof(A));
    A.scr = SCR_MENU;
    A.dur_idx = 1;
    A.limit_c = DEFAULT_LIMIT_C;
    A.dirs = dirs;
    A.report = "";
    A.result = RES_NONE;
    lang_set(plat_system_lang());
    plat_fw_string(A.fw, sizeof(A.fw));
    A.is_pro = plat_is_pro();
    A.freq = plat_cpu_freq_mhz();
    A.cores = plat_usable_cores();
    A.gpu_ready = gpu_available();
    // One read first (it logs the per-sensor codes). If it fails, ask the loader to lift the
    // sandbox restrictions, look at the device again, and read once more.
    plat_sensor_visible();
    if (!read_temp() && plat_request_rights()) {
        plat_sensor_visible();
        read_temp();
    }
    s_settings_dirs = settings_dirs;                       // after the rights: they open more folders
    A.skin = ui_load_skin(s_settings_dirs);
    bootlog("temperature: %s, %s", A.temp_ok ? "ready" : "unreadable", A.temp_detail);
}

// ------------------------------------------------------------------ test
static void start_test(uint64_t now) {
    A.kind = (Kind)A.sel;
    if (A.kind == K_GPU && !A.gpu_ready) return;
    A.use_cpu = kind_wants(A.kind, K_CPU);
    A.use_gpu = kind_wants(A.kind, K_GPU) && A.gpu_ready;
    A.use_ram = kind_wants(A.kind, K_RAM);
    A.minutes = kDurations[A.dur_idx];
    const uint64_t length = (uint64_t)A.minutes * APP_MINUTE_US;
    A.t_start = now;                                  // same clock reading as the rest of this tick
    A.t_end = now + length;
    A.t_last_log = 0;
    A.hist_n = 0;
    A.temp_max = A.temp_ok ? A.temp_now : 0;
    A.over_count = 0;
    A.result = RES_NONE;
    A.missing[0] = A.why[0] = 0;
    stress_reset_counters();
    report_open(A.dirs, MODEL_NAME);
    report_line("Fournaise %s - PS4 %s - %s %s - %s", APP_VERSION, MODEL_NAME, T(S_SYSTEM), A.fw, T(A.is_pro ? S_LOG_PRO : S_LOG_STD));
    report_line(T(S_LOG_TEST), T(S_K_FULL + A.kind), A.minutes, A.limit_c);
    if (kind_wants(A.kind, K_GPU) && !A.use_gpu) report_line("%s", T(S_LOG_GPU_OFF));
    report_line("%s", T(S_LOG_COLUMNS));
    // One load thread per core: the memory test takes the last one, calculations the others.
    if (A.use_gpu) gpu_start();
    if (A.use_ram) ram_start(RAM_TARGET_MB, A.cores - 1);
    if (A.use_cpu) cpu_start(A.use_ram ? A.cores - 1 : A.cores);
    A.scr = SCR_RUN;
}

static void add_missing(int id) {
    size_t n = strlen(A.missing);
    snprintf(A.missing + n, sizeof(A.missing) - n, "%s%s", n ? ", " : "", T(id));
}

static int result_str(void) {
    return A.result == RES_PASS ? S_PASS : A.result == RES_PARTIAL ? S_PARTIAL : A.result == RES_FAIL ? S_FAIL : S_ABORT;
}

// What went wrong so far, -1 when nothing did.
static int failure(void) {
    if (A.over_count >= 2) return S_R_LIMIT;
    if (cpu_errors() > 0) return S_R_CPU;
    if (ram_errors() > 0) return S_R_RAM;
    if (A.use_gpu && gpu_errors() > 0) return S_R_GPU;
    if (A.use_gpu && gpu_state() == GPU_HUNG) return S_R_GPU_HANG;
    return -1;
}

static void read_figures(int final) {
    Figures &f = A.fig;
    f.cpu_it = cpu_iterations(); f.cpu_err = cpu_errors();
    f.ram_mb = ram_tested_mb(); f.ram_err = ram_errors();
    if (!final) { f.cpu_threads = cpu_threads_running(); f.ram_block_mb = ram_allocated_mb(); }
    A.gpu = A.use_gpu ? gpu_state() : GPU_OFF;
    f.gpu_batches = A.use_gpu ? gpu_batches() : 0;
    f.gpu_err = A.use_gpu ? gpu_errors() : 0;
    f.gflops = !f.gpu_batches ? 0 : final ? gpu_gflops_average() : gpu_gflops();
}

static void finish(AppResult result, int reason) {
    A.elapsed_s = (plat_time_us() - A.t_start) / 1000000ull;
    cpu_stop();
    ram_stop();
    if (A.use_gpu) gpu_stop();
    // Read everything once the loads have stopped: a chip that froze or a wrong result in the
    // last seconds is only known now, and it must not end up under a success.
    const int late = failure();
    if (late >= 0) { result = RES_FAIL; reason = late; }
    read_figures(1);
    // A test that was asked for but never ran must not hide behind a success.
    if (result == RES_PASS) {
        if (kind_wants(A.kind, K_GPU) && !A.fig.gpu_batches) add_missing(S_GPU);
        if (A.use_cpu && A.fig.cpu_it == 0) add_missing(S_CPU);
        if (A.use_ram && A.fig.ram_mb == 0) add_missing(S_RAM);
        if (A.kind != K_RAM && !A.temp_max) add_missing(S_TEMPERATURE);     // half the point after a repair
        if (A.missing[0]) { result = RES_PARTIAL; reason = S_R_PARTIAL; }
    }
    A.result = result;
    if (reason == S_R_PARTIAL) snprintf(A.why, sizeof(A.why), T(reason), A.missing);
    else snprintf(A.why, sizeof(A.why), "%s", T(reason));
    report_line(T(S_LOG_RESULT), T(result_str()), A.why);
    char peak[32];
    snprintf(peak, sizeof(peak), "%d C", A.temp_max);
    report_line(T(S_LOG_SUMMARY), (ull)A.elapsed_s, A.temp_max ? peak : T(S_UNREADABLE), A.fig.gflops, (ull)A.fig.gpu_err, (ull)A.fig.cpu_it, (ull)A.fig.cpu_err,
                (ull)A.fig.ram_mb, (ull)A.fig.ram_err);
    report_close();
    A.report = report_path();
    A.scr = SCR_RESULT;
}

// ------------------------------------------------------------------ tick
static void tick_menu(unsigned pressed, uint64_t now) {
    if (pressed & BTN_UP) A.sel = (A.sel + K_COUNT - 1) % K_COUNT;
    if (pressed & BTN_DOWN) A.sel = (A.sel + 1) % K_COUNT;
    if ((pressed & BTN_LEFT) && A.dur_idx > 0) A.dur_idx--;
    if ((pressed & BTN_RIGHT) && A.dur_idx < DURATION_COUNT - 1) A.dur_idx++;
    if ((pressed & BTN_L1) && A.limit_c > 60) A.limit_c--;
    if ((pressed & BTN_R1) && A.limit_c < 95) A.limit_c++;
    if (pressed & BTN_TRIANGLE) lang_set((lang_get() + 1) % LANG_COUNT);
    if (pressed & BTN_SQUARE) A.scr = SCR_DIAG;
    else if (pressed & BTN_CROSS) start_test(now);
}

static void tick_run(unsigned pressed, uint64_t now) {
    const uint64_t length = A.t_end - A.t_start;
    while (A.hist_n < HIST_MAX && (uint64_t)A.hist_n * length <= (now - A.t_start) * HIST_MAX) A.hist[A.hist_n++] = (uint8_t)(A.temp_ok ? A.temp_now : 0);
    if (now - A.t_last_log >= 10000000ull) {
        A.t_last_log = now;
        report_line("%llu;%d;%.0f;%llu;%llu;%llu;%llu;%llu;%llu", (ull)((now - A.t_start) / 1000000ull), A.temp_ok ? A.temp_now : -1,
                    A.use_gpu ? gpu_gflops() : 0.0, (ull)(A.use_gpu ? gpu_batches() : 0), (ull)(A.use_gpu ? gpu_errors() : 0),
                    (ull)cpu_iterations(), (ull)cpu_errors(), (ull)ram_tested_mb(), (ull)ram_errors());
    }
    const int wrong = failure();
    if (wrong >= 0) finish(RES_FAIL, wrong);
    else if (A.kind == K_GPU && gpu_state() == GPU_NOT_STARTED) finish(RES_PARTIAL, S_R_GPU_START);
    else if (pressed & BTN_CIRCLE) finish(RES_ABORT, S_R_ABORT);
    else if (now >= A.t_end) finish(RES_PASS, A.temp_max ? S_R_PASS : S_R_PASS_NO_TEMP);
}

int app_tick(unsigned pressed) {
    const uint64_t now = plat_time_us();
    int redraw = pressed != 0;
    if (now - A.t_last_sample >= 1000000ull) {       // sensors and screen once a second
        A.t_last_sample = now;
        redraw = 1;
        read_temp();
        if (A.scr == SCR_RUN && A.temp_ok) {
            if (A.temp_now > A.temp_max) A.temp_max = A.temp_now;
            A.over_count = A.temp_now >= A.limit_c ? A.over_count + 1 : 0;
        }
    }
    if (pressed & BTN_OPTIONS) {                           // on any screen
        A.skin = (A.skin + 1) % SKIN_COUNT;
        ui_save_skin(s_settings_dirs, A.skin);
    }
    const Screen before = A.scr;
    if (A.scr == SCR_MENU) tick_menu(pressed, now);
    else if (A.scr == SCR_RUN) tick_run(pressed, now);
    else if (A.scr == SCR_RESULT) { if (pressed & BTN_CROSS) A.scr = SCR_MENU; }
    else if (pressed & (BTN_CIRCLE | BTN_SQUARE | BTN_CROSS)) A.scr = SCR_MENU;
    if (A.scr == SCR_RUN) {
        const ull elapsed = now > A.t_start ? (now - A.t_start) / 1000000ull : 0;
        snprintf(A.timer, sizeof(A.timer), "%02llu:%02llu", elapsed / 60, elapsed % 60);
        read_figures(0);
    }
    const int moving = ui_animate(A, now);
    if (!moving && !redraw && A.scr == before) return 0;
    ui_draw(A, now);
    return 1 + moving;
}

AppResult app_last_result(void) { return A.result; }
const char *app_timer_text(void) { return A.timer; }
int app_is_running(void) { return A.scr == SCR_RUN; }
