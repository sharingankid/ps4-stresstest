// Draws the pictures of the README on a PC, with sample values: preview <folder> [language 0-2]
#include "../src/lang.h"
#include "samples.h"
#include <stdlib.h>
static const char *s_dir = "build";
static void save(AppState s, const char *name) {           // the same screen in every skin
    for (s.skin = 0; s.skin < SKIN_COUNT; s.skin++) {
        char path[256];
        rest(s);
        ui_draw(s, s.t_start + s.elapsed_s * 1000000ull);
        snprintf(path, sizeof(path), "%s/%s-%s.ppm", s_dir, ui_skin_file_name(s.skin), name);
        shot(path);
    }
}
int main(int argc, char **argv) {
    if (argc > 1) s_dir = argv[1];
    lang_set(argc > 2 ? atoi(argv[2]) : LANG_EN);
    AppState menu = sample(K_FULL, 15, 0, 46);
    menu.scr = SCR_MENU;
    save(menu, "menu");
    AppState run = sample(K_FULL, 15, 462, 79.2);
    run.scr = SCR_RUN;
    save(run, "test");
    AppState done = sample(K_FULL, 15, 900, 79.2);
    done.scr = SCR_RESULT; done.result = RES_PASS; done.report = "/mnt/usb0/fournaise/fournaise_SLIM_20261226_180512.txt";
    for (int i = 381; i < 386; i++) done.hist[i] = 82;
    done.temp_max = 82;
    snprintf(done.why, sizeof(done.why), "%s", T(S_R_PASS));
    save(done, "result");
    return 0;
}
