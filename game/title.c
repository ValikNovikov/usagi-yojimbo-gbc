#include <gb/gb.h>
#include <gb/cgb.h>
#include "title.h"
#include "title_data.h"
#include "audio.h"
#include "talk_ui.h"
#include "checkpoint_sram.h"
#include "menu_cursor.h"
#pragma bank 49
uint8_t title_phase;
uint8_t title_choice;
static uint8_t continue_valid,menu_selection;

#define CONTINUE_ROW 10u
#define NEW_GAME_ROW 12u
#define CURSOR_COL 5u

static void draw_label(uint8_t y, uint8_t x, const char *label, uint8_t palette) {
    uint8_t tiles[20], attrs[20], i;
    for (i = 0; i < 20u; ++i) {
        tiles[i] = HUD_DIALOGUE_BLANK;
        attrs[i] = palette;
    }
    for (i = 0; i < 20u - x && label[i]; ++i)
        if (label[i] != ' ') tiles[x + i] = HUD_DIALOGUE_BLANK + 1u + label[i] - 'A';
    set_bkg_tiles(0, y, 20, 1, tiles);
    VBK_REG = 1;
    set_bkg_tiles(0, y, 20, 1, attrs);
    VBK_REG = 0;
}

static void draw_cursor(void) {
    set_bkg_tile_xy(CURSOR_COL, CONTINUE_ROW, menu_selection ? HUD_DIALOGUE_BLANK : MENU_CURSOR_TILE);
    set_bkg_tile_xy(CURSOR_COL, NEW_GAME_ROW, menu_selection ? MENU_CURSOR_TILE : HUD_DIALOGUE_BLANK);
}

static void draw_start_options(void) {
    /* Dialogue pixels use color 2 for the blank and 3 for the ink.
     * Match color 2 to the solid backdrop in the title art's palette. */
    static const uint16_t palettes[] = {0, 0, 23950, 0, 0, 0, 23950, 0x3528};
    uint8_t blank[100] = {0};
    /* Erase the baked-in PLAY and TITLE ART instructions below the logo. */
    set_bkg_tiles(0, 10, 20, 5, blank);
    set_bkg_palette(1, 2, palettes);
    talk_invalidate();
    talk_init();
    set_bkg_data(MENU_CURSOR_TILE, 1, menu_cursor_tile);
    draw_label(CONTINUE_ROW, 7u, "CONTINUE", continue_valid ? 1u : 2u);
    draw_label(NEW_GAME_ROW, 7u, "NEW GAME", 1u);
    if (!continue_valid) draw_label(15u, 4u, "NO SAVE DATA", 2u);
    draw_cursor();
}
/* Use bank 0 for title tiles. The gameplay sprite cache in VRAM bank 1 survives.
 * The gameplay BG, HUD and dialogue tiles must be restored after leaving here. */
void title_show(uint8_t phase) USAGI_BANKED {
    DISPLAY_OFF;
    HIDE_WIN;
    HIDE_SPRITES;
    LCDC_REG &= (uint8_t)~0x18u;
    move_bkg(0,0);
    VBK_REG=0;
    if(phase==TITLE_SPLASH){
        set_bkg_data(0,TITLE_SPLASH_COUNT,title_splash_tiles);
        set_bkg_palette(0,8,title_splash_palette);
        set_bkg_tiles(0,0,20,18,title_splash_map);
        VBK_REG=1;
        set_bkg_tiles(0,0,20,18,title_splash_attrs);
    }else{
        set_bkg_data(0,TITLE_MENU_COUNT,title_menu_tiles);
        set_bkg_palette(0,8,title_menu_palette);
        set_bkg_tiles(0,0,20,18,title_menu_map);
        VBK_REG=1;
        set_bkg_tiles(0,0,20,18,title_menu_attrs);
    }
    VBK_REG=0;
    if(phase==TITLE_MENU)draw_start_options();
    title_phase=phase;
    SHOW_BKG;
    DISPLAY_ON;
}
void title_run(uint8_t entry) USAGI_BANKED {
    uint8_t old=0,keys,pressed,ready=0;
    uint16_t frames=0;
    continue_valid=checkpoint_available();
    menu_selection=(continue_valid&&entry!=TITLE_ENTRY_RESTART)?0u:1u;
    title_choice=TITLE_CHOICE_NEW_GAME;
    title_show(entry==TITLE_ENTRY_GAME_OVER?TITLE_MENU:TITLE_SPLASH);
    while(1){
        audio_service();
        wait_vbl_done();
        keys=joypad(); pressed=keys&(uint8_t)~old;old=keys;
        if(!ready){
            if(!keys){ready=1;old=0;}
            continue;
        }
        if(title_phase==TITLE_SPLASH){
            if(++frames>=180u || (pressed&(J_START|J_A))){
                title_show(TITLE_MENU);ready=0;
            }
        }else if(pressed&(J_UP|J_DOWN|J_LEFT|J_RIGHT)){
            if(continue_valid){
                menu_selection^=1u;
                CRITICAL {draw_cursor();}
            }
        }else if(pressed&(J_START|J_A)){
            if(menu_selection!=0u||continue_valid){
                title_choice=menu_selection==0u?TITLE_CHOICE_CONTINUE:TITLE_CHOICE_NEW_GAME;
                title_phase=TITLE_PLAYING;
                return;
            }
        }else if(pressed&J_B){
            title_show(TITLE_SPLASH);frames=0;ready=0;
        }
    }
}
