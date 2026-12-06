#ifndef ACTOR_COMMAND_H
#define ACTOR_COMMAND_H
#include "actor_frame.h"
typedef struct { ActorFrame frame; uint16_t return_cursor; uint8_t repeat, field_2718, kind_flags, facing_adjust; } ActorScript;
typedef uint8_t (*ScriptRead)(void *,uint16_t,uint8_t *);
/* 1: command advanced; 0: unsupported or unreadable, no mutation. */
uint8_t actor_command(ActorScript *s, uint16_t camera,uint16_t player,uint8_t player_offset,ScriptRead read,void *ctx);
/* Execute control records until an ordinary frame, or stop safely. */
uint8_t actor_script_next(ActorScript *s,uint16_t camera,uint16_t player,uint8_t player_offset,ScriptRead read,void *ctx);
#endif
