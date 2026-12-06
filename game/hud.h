#ifndef HUD_H
#define HUD_H
#include "stats.h"
#include "battle.h"
#include "banking.h"
void hud_init(void) USAGI_BANKED;
void hud_clear_enemy(uint8_t hp) USAGI_BANKED;
void hud_invalidate(void) USAGI_BANKED;
void hud_draw_top(const Stats *s,const Battle *b,uint16_t player,uint16_t camera) USAGI_BANKED;
void hud_draw(const Stats *s,const Battle *b,uint16_t player,uint16_t camera) USAGI_BANKED;
#endif
