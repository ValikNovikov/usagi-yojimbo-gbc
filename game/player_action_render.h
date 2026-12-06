#ifndef USAGI_PLAYER_ACTION_RENDER_H
#define USAGI_PLAYER_ACTION_RENDER_H
#include "player_action.h"
#include "banking.h"
void player_action_render_at(const PlayerAction *p,uint16_t position,uint16_t camera,int16_t y_offset) USAGI_BANKED;
void player_action_render(const PlayerAction *p,uint16_t camera,int16_t y_offset) USAGI_BANKED;
void player_death_render(int16_t left,int16_t y_offset,uint8_t tick) USAGI_BANKED;
#endif
