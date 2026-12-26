// Fournaise - the skins. Each one draws every screen, from the same state and in every language.
#pragma once
#include "state.h"
enum Skin { SKIN_CLASSIC, SKIN_PAPER, SKIN_BOARD, SKIN_METER, SKIN_BIOS, SKIN_THERMAL, SKIN_RPG, SKIN_COUNT };       // the first one is the default; same order as their names in lang.h
int  ui_animate(const AppState &s, uint64_t now);         // 1 while something is still moving
void ui_draw(const AppState &s, uint64_t now);            // paints the whole canvas
const char *ui_skin_file_name(int skin);                  // "classic", "paper"...

// The skin chosen last time, kept in <folder>/fournaise/skin.txt. NULL-terminated lists of folders.
int  ui_load_skin(const char *const *dirs);
void ui_save_skin(const char *const *dirs, int skin);

void classic_draw(const AppState &s, uint64_t now);
void paper_draw(const AppState &s, uint64_t now);
void board_draw(const AppState &s, uint64_t now);
void meter_draw(const AppState &s, uint64_t now);
void bios_draw(const AppState &s, uint64_t now);
void thermal_draw(const AppState &s, uint64_t now);
void rpg_draw(const AppState &s, uint64_t now);
