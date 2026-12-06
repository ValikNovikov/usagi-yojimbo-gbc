#ifndef SPRITE_RENDER_H
#define SPRITE_RENDER_H
#include <stdint.h>
#include "banking.h"
/* All sprite graphics live in VRAM bank 1. OAM is dynamically allocated. */
void sprite_frame_start(void) USAGI_BANKED;
void sprite_hud_emit(void) USAGI_BANKED;
void sprite_frame_end(void) USAGI_BANKED;
void sprite_frame_end_at(uint8_t scroll) USAGI_BANKED;
void sprite_player_init(void) USAGI_BANKED;
void sprite_player_pose(uint8_t pose,uint16_t world,uint16_t camera,uint8_t facing,int16_t foot) USAGI_BANKED;
uint32_t sprite_upload(uint8_t base,uint8_t cells,const uint8_t *data);
void sprite_emit(uint8_t base,uint8_t cols,uint8_t rows,uint32_t mask,int16_t left,int16_t top,uint8_t facing,uint8_t palette);
#endif
