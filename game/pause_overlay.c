#include <gb/gb.h>
#include <gb/cgb.h>
#include "pause_overlay.h"
#include "hud_raster.h"
#include "menu_cursor.h"
#pragma bank 50

#define WINDOW_MAP ((volatile uint8_t *)0x9C00u)
#define WINDOW_ATTR ((volatile uint8_t *)0x9C00u)
#define MAP_ROWS 10u
#define STATUS_COLS 18u
#define OPTION_ROW(index) (2u + 2u * (index))
#define MAP_COLS 20u
#define FONT_BASE HUD_DIALOGUE_BLANK

static uint8_t saved_tiles[MAP_ROWS * MAP_COLS];
static uint8_t saved_attrs[MAP_ROWS * MAP_COLS];
static uint8_t saved_lcdc, saved_wy, saved_wx, saved_vbk, owned, drawn;

static uint8_t glyph(char value) {
    if (value >= 'A' && value <= 'Z') return (uint8_t)(FONT_BASE + 1u + value - 'A');
    if (value >= '0' && value <= '9') return (uint8_t)(FONT_BASE + 27u + value - '0');
    if (value == '?') return (uint8_t)(FONT_BASE + 37u);
    return FONT_BASE;
}

static void wait_overlay_vblank(void) {
    uint8_t line;
    /* Enabling the LCD can leave a pending VBlank callback at LY 0.
     * Start early enough for both status rows to fit in this VBlank. */
    do {
        wait_vbl_done();
        line = LY_REG;
    } while (line < 144u || line > 148u);
}

static void status_line(uint8_t *tiles, const char *text) {
    uint8_t i = 0, col;
    while (i < STATUS_COLS && text[i]) ++i;
    for (col = 0; col < STATUS_COLS; ++col) tiles[col] = FONT_BASE;
    tiles += (STATUS_COLS - i) / 2u;
    for (col = 0; col < i; ++col) tiles[col] = glyph(text[col]);
}

void pause_overlay_message(uint8_t message) USAGI_BANKED {
    static const char *const messages[][2] = {
        {"", "A SELECT  B BACK"},
        {"GAME SAVED", ""},
        {"SAVE WRITE FAILED", ""},
        {"NO VALID SAVE", ""},
        {"LOAD FAILED", ""},
        {"LOAD CHECKPOINT?", "A YES  B CANCEL"},
        {"ACTIVE ENCOUNTER", "CLEAR AREA TO SAVE"},
        {"FINISH DIALOGUE", "BEFORE SAVING"},
        {"WAIT FOR AREA", "TRANSITION"},
        {"WAIT FOR CAMERA", "TO UNLOCK"},
        {"CANNOT SAVE NOW", ""}
    };
    uint8_t tiles[STATUS_COLS * 2u];
    if (!owned || !drawn || message >= sizeof(messages) / sizeof(messages[0])) return;
    status_line(tiles, messages[message][0]);
    status_line(tiles + STATUS_COLS, messages[message][1]);
    wait_overlay_vblank();
    CRITICAL {
        VBK_REG = 0;
        set_win_tiles(1, 8, STATUS_COLS, 2, tiles);
        VBK_REG = saved_vbk;
    }
}

uint8_t pause_overlay_acquire(void) USAGI_BANKED {
    uint8_t row, col, index = 0;
    if (owned || !hud_raster_window_acquire()) return 0;
    saved_lcdc = LCDC_REG;
    saved_wy = WY_REG;
    saved_wx = WX_REG;
    saved_vbk = VBK_REG;
    DISPLAY_OFF;
    VBK_REG = 0;
    for (row = 0; row < MAP_ROWS; ++row) {
        for (col = 0; col < MAP_COLS; ++col) saved_tiles[index++] = WINDOW_MAP[row * 32u + col];
    }
    VBK_REG = 1;
    index = 0;
    for (row = 0; row < MAP_ROWS; ++row) {
        for (col = 0; col < MAP_COLS; ++col) saved_attrs[index++] = WINDOW_ATTR[row * 32u + col];
    }
    VBK_REG = saved_vbk;
    owned = 1;
    drawn = 0;
    return 1;
}

void pause_overlay_draw(uint8_t selection) USAGI_BANKED {
    static const char *const lines[] = {"RESUME", "SAVE GAME", "LOAD GAME"};
    uint8_t row, col;
    if (!owned) return;
    if (drawn) {
        wait_overlay_vblank();
        CRITICAL {
            VBK_REG = 0;
            for (row = 0; row < 3u; ++row)
                WINDOW_MAP[OPTION_ROW(row) * 32u + 4u] = row == selection ? MENU_CURSOR_TILE : FONT_BASE;
            VBK_REG = saved_vbk;
        }
        return;
    }
    DISPLAY_OFF;
    VBK_REG = 0;
    for (row = 0; row < MAP_ROWS; ++row)
        for (col = 0; col < MAP_COLS; ++col) WINDOW_MAP[row * 32u + col] = FONT_BASE;
    VBK_REG = 1;
    for (row = 0; row < MAP_ROWS; ++row)
        for (col = 0; col < MAP_COLS; ++col) WINDOW_ATTR[row * 32u + col] = 0x81u;
    VBK_REG = 0;
    LCDC_REG = (uint8_t)((saved_lcdc | 0x60u) & 0x7Fu);
    WY_REG = 64u;
    WX_REG = 7u;
    /* The existing compact dialogue font is already resident in bank 0. */
    set_bkg_data(MENU_CURSOR_TILE, 1, menu_cursor_tile);
    for (col = 0; col < 6u; ++col) WINDOW_MAP[7u + col] = glyph("PAUSED"[col]);
    for (row = 0; row < 3u; ++row) {
        const char *line = lines[row];
        for (col = 0; line[col]; ++col) WINDOW_MAP[OPTION_ROW(row) * 32u + 6u + col] = glyph(line[col]);
        if (row == selection) WINDOW_MAP[OPTION_ROW(row) * 32u + 4u] = MENU_CURSOR_TILE;
    }
    LCDC_REG |= 0x80u;
    drawn = 1;
    pause_overlay_message(PAUSE_MESSAGE_NONE);
}

void pause_overlay_release(void) USAGI_BANKED {
    uint8_t row, col, index = 0;
    if (!owned) return;
    DISPLAY_OFF;
    VBK_REG = 0;
    for (row = 0; row < MAP_ROWS; ++row)
        for (col = 0; col < MAP_COLS; ++col) WINDOW_MAP[row * 32u + col] = saved_tiles[index++];
    VBK_REG = 1;
    index = 0;
    for (row = 0; row < MAP_ROWS; ++row)
        for (col = 0; col < MAP_COLS; ++col) WINDOW_ATTR[row * 32u + col] = saved_attrs[index++];
    VBK_REG = saved_vbk;
    WY_REG = saved_wy;
    WX_REG = saved_wx;
    LCDC_REG = saved_lcdc;
    owned = 0;
    drawn = 0;
    hud_raster_window_release();
    DISPLAY_ON;
}
