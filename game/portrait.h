#ifndef USAGI_PORTRAIT_H
#define USAGI_PORTRAIT_H
#include "banking.h"
#include <stdint.h>
#define HUD_PORTRAIT_TILE_BASE 194u
#define HUD_OBJ_TILE_BASE 206u
#define HUD_TEXT_TILE_BASE 230u
#define HUD_PORTRAIT_ALT_BASE 218u
#define HUD_TEXT_ALT_BASE 242u
#define HUD_AVATAR_BASE 194u
extern uint8_t hud_text_base;

extern uint8_t hud_portrait_base;
#define HUD_OBJ_PALETTE 5u
#define PORTRAIT_TILE_BASE 128u
#define PORTRAIT_TILE_ALT_BASE 134u
#define PORTRAIT_TILE_COLS 2u
#define PORTRAIT_TILE_ROWS 3u
#define PORTRAIT_TILE_COUNT (PORTRAIT_TILE_COLS*PORTRAIT_TILE_ROWS)
/* Separate ROM banks, one fixed reserved range of BG tiles in VRAM bank 1. */
void portrait_prepare_hud(void) USAGI_BANKED;
uint8_t portrait_upload_hud_sprite(uint8_t key) USAGI_BANKED;
uint8_t portrait_upload_hud(uint8_t key) USAGI_BANKED;
uint8_t portrait_upload_avatar_normal(uint8_t key) USAGI_BANKED;
uint8_t portrait_upload_avatar_alt(uint8_t key) USAGI_BANKED;
uint8_t portrait_upload_normal(uint8_t key,uint8_t base) USAGI_BANKED;
uint8_t portrait_upload_alt(uint8_t key,uint8_t base) USAGI_BANKED;
#endif
