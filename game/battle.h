#ifndef BATTLE_H
#define BATTLE_H
#include "actor_command.h"
#include "stats.h"
#include "encounter.h"
#include "game_random.h"
#include "banking.h"
#define BATTLE_SLOTS 3u
/* Frame indices are below 0x50. Store the speaker variant in the spare bit. */
#define BATTLE_DIALOGUE_ALT 0x80u
typedef struct {
 ActorScript script;
 uint8_t health,width;
 uint16_t reaction_table,saved_cursor,saved_return;
 uint8_t saved_kind,aux_flags,stopped,pending_damage,reaction,graphics_bank;
 uint16_t target_world;
 uint8_t color,alternate,type;
 uint16_t wait_fn,wait_cursor;
 uint8_t last_input;
 uint16_t dispatch_table,saved_wait_fn,saved_wait_cursor;
 uint8_t saved_last_input;
} BattleUnit;
typedef struct {BattleUnit enemy[BATTLE_SLOTS];GameRandom random;uint8_t player_pending,player_reaction,player_flags;uint16_t hits_received,hits_landed;uint8_t last_stop,player_input,camera_speed,camera_hold,dialogue_selector,dialogue_timer;uint8_t player_vertical,player_sword,area_mode,route_request,sound_request,player_damage_disabled,dialogue_bank,dialogue_frame,player_push,hud_portrait,hud_previous,dialogue_passive;} Battle;
void battle_portrait_command(Battle *b,uint8_t key) USAGI_BANKED;
void battle_karma_sub(Battle *b,Stats *s,uint8_t amount) USAGI_BANKED;
void battle_reset(Battle *b) USAGI_BANKED;
void battle_bow(Battle *b,const Stats *s,uint16_t player,uint8_t facing,uint8_t reaction) USAGI_BANKED;
void battle_notify(Battle *b,uint16_t camera,uint8_t sender,uint8_t reaction) USAGI_BANKED;
uint8_t battle_dialogue(Battle *b,uint8_t base,uint8_t mask) USAGI_BANKED;
void battle_tick_actors(Battle *b,Stats *s,uint16_t player,uint16_t camera,uint8_t facing,uint8_t player_offset) USAGI_BANKED;
/* Original $4BC9 target check followed by $4A9E offscreen removal. */
void battle_after_frame(BattleUnit *u,uint16_t camera) USAGI_BANKED;
uint16_t battle_player_strike(Battle *b,const Stats *s,const ActorFrame *frame,uint8_t reach,
                              const uint8_t *operands,uint16_t cursor) USAGI_BANKED;
void battle_tick(Battle *b,Stats *s,uint16_t player,uint8_t camera,uint8_t facing,uint8_t player_offset) USAGI_BANKED;
/* Absolute original world and camera coordinates. */
void battle_tick_world(Battle *b,Stats *s,uint16_t player,uint16_t camera,uint8_t facing,uint8_t player_offset) USAGI_BANKED;
#endif
