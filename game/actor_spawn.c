#include "actor_spawn.h"
#include <string.h>

#ifdef USAGI_GBC
#pragma bank 7
#endif
typedef struct {uint8_t type,vertical,kind,health,width,color;uint16_t cursor,reaction;uint8_t graphics,alternate;} ActorTemplate;
#include "world_spawn_data.h"
uint8_t actor_spawn(Battle *b,uint8_t type,uint8_t spawn_x,uint8_t target_offset,uint16_t camera) USAGI_BANKED{
 uint8_t i,j;const ActorTemplate *t;BattleUnit *u;
 for(i=0;i<BATTLE_SLOTS;i++)if(!(b->enemy[i].script.frame.flags&64u))break;
 if(i==BATTLE_SLOTS)return 0;
 for(j=0;j<sizeof(templates)/sizeof(templates[0]);j++)if(templates[j].type==type)break;
 if(j==sizeof(templates)/sizeof(templates[0]))return 0;
 t=&templates[j];u=&b->enemy[i];memset(u,0,sizeof(*u));
 /* $5436, slot indexes 1..3. Original actor slot 0 is player. */
 u->script.frame.position.world=(uint16_t)(camera+(uint16_t)spawn_x*8u);
 u->script.frame.step.vertical=(uint8_t)(t->vertical+slot_vertical[i]);
 u->script.frame.step.delay=slot_delay[i];u->script.frame.step.cursor=t->cursor;
 u->script.frame.flags=64;u->script.kind_flags=t->kind;u->script.field_2718=45;
 u->script.facing_adjust=(uint8_t)(40u-t->width);u->health=t->health;u->width=t->width;
 u->reaction_table=t->reaction;u->graphics_bank=t->graphics;u->color=t->color;u->alternate=t->alternate;u->type=t->type;
 u->target_world=target_offset?(uint16_t)(camera+(uint16_t)target_offset*8u):0xffffu;
 return (uint8_t)(i+1u);
}
void actor_seed_random(Battle *b) USAGI_BANKED{b->random.high=WORLD_RNG_HI;b->random.low=WORLD_RNG_LO;b->random.extra=WORLD_RNG_EXTRA;}
