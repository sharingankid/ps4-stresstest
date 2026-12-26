#include "ui.h"
#include "skin_kit.h"
#include <sys/stat.h>

static const struct { const char *file; void (*draw)(const AppState &, uint64_t); int still; } kSkins[SKIN_COUNT] = {
    {"classic", classic_draw, 1}, {"paper", paper_draw, 0}, {"board", board_draw, 0}, {"meter", meter_draw, 0},
    {"bios", bios_draw, 1}, {"thermal", thermal_draw, 0}, {"rpg", rpg_draw, 0}};
const char *ui_skin_file_name(int skin) { return kSkins[skin].file; }

static int ease(float *v, float target, float k) {
    if (*v == target) return 0;
    *v += (target - *v) * k;
    if (fabsf(target - *v) < 0.002f * (1 + fabsf(target))) *v = target;
    return 1;
}

int ui_animate(const AppState &s, uint64_t now) {
    static struct { int ready, skin; Screen scr; uint64_t last; } was;
    const float step = 1 - expf(-(float)(now - was.last) / 70000.0f);
    const float k = was.ready && s.scr == SCR_MENU && s.skin == was.skin && !kSkins[s.skin].still ? step : 1;     // nothing moves during a test
    if (was.scr != s.scr || !was.ready) g_motion.wipe = 0;
    was = {1, s.skin, s.scr, now};
    const int moving = ease(&g_motion.limit, (float)s.limit_c, k) | ease(&g_motion.minutes, (float)(s.scr == SCR_MENU ? kDurations[s.dur_idx] : s.minutes), k)
                     | ease(&g_motion.row, (float)s.sel, k);
    if (s.scr == SCR_RESULT && ease(&g_motion.wipe, 1, step * 0.6f)) return !kSkins[s.skin].still;
    return moving && !kSkins[s.skin].still;
}

void ui_draw(const AppState &s, uint64_t now) { kSkins[s.skin].draw(s, now); }

int ui_load_skin(const char *const *dirs) {
    for (int i = 0; dirs[i]; i++) {
        char path[200], name[16] = "";
        snprintf(path, sizeof(path), "%s/fournaise/skin.txt", dirs[i]);
        FILE *f = fopen(path, "r");
        if (!f) continue;
        const int read = fscanf(f, "%15s", name);
        fclose(f);
        for (int k = 0; read == 1 && k < SKIN_COUNT; k++) if (!strcmp(name, kSkins[k].file)) return k;
    }
    return SKIN_CLASSIC;
}

void ui_save_skin(const char *const *dirs, int skin) {
    for (int i = 0; dirs[i]; i++) {
        char path[200];
        snprintf(path, sizeof(path), "%s/fournaise", dirs[i]);
        mkdir(path, 0777);
        snprintf(path, sizeof(path), "%s/fournaise/skin.txt", dirs[i]);
        FILE *f = fopen(path, "w");
        if (!f) continue;
        const int ok = fprintf(f, "%s\n", kSkins[skin].file) > 0;
        if (fclose(f) == 0 && ok) return;
    }
}
