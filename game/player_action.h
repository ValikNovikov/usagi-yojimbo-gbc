#ifndef USAGI_PLAYER_ACTION_H
#define USAGI_PLAYER_ACTION_H
#include "battle.h"
#include "banking.h"
#define PLAYER_DEATH_TICKS 36u
#define PLAYER_ACTION_NONE 0u
#define PLAYER_ACTION_JUMP 1u
#define PLAYER_ACTION_BOW 2u
#define PLAYER_ACTION_SWORD 3u
#define PLAYER_ACTION_MOVE 4u
#define PLAYER_ACTION_INTERACT 5u
#define PLAYER_ACTION_EQUIP 6u
#define PLAYER_ACTION_REACTION 7u

typedef struct {
 ActorFrame frame;
 uint8_t kind,armed,fault,bow_signal,sound,reach;
 uint8_t last_input,repeat;
 uint16_t return_cursor,wait_cursor,wait_predicate;
 uint16_t saved_cursor,saved_return,saved_wait;
 uint8_t saved_kind,damage_enabled,damage,aux,graphics,dispatched,defeated,framed;
 uint16_t saved_wait_cursor;
 uint8_t saved_last_input,reverse_recoil;
} PlayerAction;

/* Resolve $5C against the current frame and return the next script address. */
typedef uint16_t (*PlayerStrike)(const ActorFrame *,uint8_t,const uint8_t *,uint16_t);
uint16_t player_action_entry(uint8_t input,uint8_t armed) USAGI_BANKED;
uint8_t player_action_begin(PlayerAction *p,ActorPosition pos,uint8_t facing,uint8_t vertical,uint8_t input,uint8_t armed) USAGI_BANKED;
uint8_t player_death_frame(uint8_t tick) USAGI_BANKED;
void player_action_toggle(PlayerAction *p) USAGI_BANKED;
/* Battle and stats are optional for isolated animation traces. */
uint8_t player_action_tick(PlayerAction *p,uint16_t camera,uint8_t input,uint8_t scrolling,
                           Battle *battle,Stats *stats,PlayerStrike strike) USAGI_BANKED;
#endif
