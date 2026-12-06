#ifndef MENU_CURSOR_H
#define MENU_CURSOR_H
#include "hud_raster.h"

/* BG bank 0, directly after the 42 dialogue glyphs. */
#define MENU_CURSOR_TILE (HUD_DIALOGUE_BLANK + 42u)
static const uint8_t menu_cursor_tile[] = {
    0,255, 32,255, 48,255, 56,255, 60,255, 56,255, 48,255, 32,255
};
#endif
