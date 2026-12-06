#ifndef BATTLE_RENDER_H
#define BATTLE_RENDER_H
#include "battle.h"
void battle_render_begin(void) USAGI_BANKED;
void battle_render_end(void) USAGI_BANKED;
void battle_render_snapshot(const Battle *b,uint16_t logic_camera) USAGI_BANKED;
void battle_render_smooth(const Battle *b,uint16_t camera,uint16_t logic_camera,uint8_t fraction,uint16_t previous_view,uint16_t target_view) USAGI_BANKED;
void battle_render_world(const Battle *b,uint16_t camera,uint16_t logic_camera) USAGI_BANKED;
uint8_t battle_avatar(uint8_t bank,uint8_t frame) USAGI_BANKED;
uint8_t battle_portrait(uint8_t bank,uint8_t frame,uint8_t base) USAGI_BANKED;
#endif
