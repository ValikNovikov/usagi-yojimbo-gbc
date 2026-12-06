#include "battle.h"
#include "actor_spawn.h"
#include "actor_map_ids.h"
#ifdef USAGI_GBC
#pragma bank 4
#endif
#include "battle_fixture.h"
#include "world_script_data.h"
#include <string.h>
static uint8_t read_script(void *ctx,uint16_t a,uint8_t *v){(void)ctx;if(a>=WORLD_SCRIPT_BASE&&a<WORLD_SCRIPT_END){*v=world_scripts[a-WORLD_SCRIPT_BASE];return 1;}return 0;}
static uint8_t read_span(uint16_t p,uint8_t *v,uint8_t n){uint8_t i;for(i=0;i<n;i++)if(!read_script(0,(uint16_t)(p+i),v+i))return 0;return 1;}
static uint16_t word(const uint8_t *p){return (uint16_t)(p[0]|((uint16_t)p[1]<<8));}
static uint8_t damage_byte(uint8_t hp,uint8_t damage){uint8_t n=(uint8_t)(hp-damage);return (n&128u)?0:n;}
/* Original $4EA5: select frame, or exchange current/previous on $FF. */
void battle_portrait_command(Battle *b,uint8_t key) USAGI_BANKED {
 uint8_t old=b->hud_portrait;
 if(key==255u)key=b->hud_previous;
 if(key<33u||key>36u)return;
 b->hud_previous=old;b->hud_portrait=key;
}
/* Original $4FCD calls $3B55 and queues player reaction $0F on zero. */
void battle_karma_sub(Battle *b,Stats *s,uint8_t amount) USAGI_BANKED {
 if(stats_karma_sub(s,amount)){b->player_reaction=15u;b->player_flags|=8u;}
}
void battle_reset(Battle *b) USAGI_BANKED {memset(b,0,sizeof(*b));b->enemy[0]=battle_initial[0];b->enemy[1]=battle_initial[1];b->player_flags=0xd0;b->player_vertical=20;b->dialogue_selector=255;b->dialogue_bank=255;b->hud_portrait=b->hud_previous=33u;b->random.high=244;b->random.low=162;b->random.extra=39;}
static void get_actors(const Battle *b,const Stats *s,uint16_t world,uint8_t facing,EncounterActor a[4]){
 uint8_t i;memset(a,0,4*sizeof(*a));a[0].body.world=world;a[0].body.vertical=b->player_vertical;a[0].body.flags=(b->player_flags&0xfeu)|(facing&1u);a[0].body.kind_flags=b->player_damage_disabled?0:8;a[0].body.width=35;a[0].health=s->hp;a[0].pending_damage=b->player_pending;a[0].reaction=b->player_reaction;a[0].reach=45;
 for(i=0;i<BATTLE_SLOTS;i++){const BattleUnit *u=&b->enemy[i];EncounterActor *e=&a[i+1];e->body.world=u->script.frame.position.world;e->body.vertical=u->script.frame.step.vertical;e->body.flags=u->script.frame.flags;e->body.kind_flags=u->script.kind_flags;e->body.width=u->width;e->health=u->health;e->pending_damage=u->pending_damage;e->reaction=u->reaction;e->reach=u->script.field_2718;}
}
/* $4F1E ($64): use each recipient's facing and skip the sender. */
static void signal_bow(Battle *b,const Stats *s,uint16_t player,uint8_t facing,uint8_t sender,uint8_t reaction){
 EncounterActor a[4];
 uint8_t i,lo,hi;
 get_actors(b,s,player,facing,a);
 for(i=1;i<4u;i++){
  if(i==sender||!(a[i].body.flags&64u)||!(a[i].body.kind_flags&4u))continue;
  combat_horizontal(&a[i].body,&a[sender].body,&lo,&hi);
  if(lo&&lo<130u){b->enemy[i-1u].reaction=reaction;b->enemy[i-1u].script.frame.flags|=4u;}
 }
}
void battle_bow(Battle *b,const Stats *s,uint16_t player,uint8_t facing,uint8_t reaction) USAGI_BANKED {
 signal_bow(b,s,player,facing,0,reaction);
}
/* $63 reaches eligible actors in the original 320-pixel logical viewport. */
void battle_notify(Battle *b,uint16_t camera,uint8_t sender,uint8_t reaction) USAGI_BANKED {
 uint8_t i;
 for(i=0;i<BATTLE_SLOTS;i++){
  BattleUnit *u=&b->enemy[i];
  if(i!=sender&&(u->script.frame.flags&64u)&&(u->script.kind_flags&4u)&&
     (uint16_t)(u->script.frame.position.world-camera)<320u){
   u->reaction=reaction;u->script.frame.flags|=4u;
  }
 }
}
uint8_t battle_dialogue(Battle *b,uint8_t base,uint8_t mask) USAGI_BANKED {
 uint8_t n=(uint8_t)(base+(game_random(&b->random)&mask));
 if(((n&128u)||!b->dialogue_timer)&&(n&127u)<42u){
  b->dialogue_selector=n&127u;b->dialogue_timer=125;b->dialogue_bank=255;b->dialogue_frame=0;b->dialogue_passive=0;return 1;
 }
 return 0;
}
static void apply_actors(Battle *b,const EncounterActor a[4]){uint8_t i;b->player_flags=a[0].body.flags;b->player_pending=a[0].pending_damage;b->player_reaction=a[0].reaction;for(i=0;i<BATTLE_SLOTS;i++){b->enemy[i].script.frame.flags=a[i+1].body.flags;b->enemy[i].pending_damage=a[i+1].pending_damage;b->enemy[i].reaction=a[i+1].reaction;}}
static void start_reaction(BattleUnit *u){uint8_t r[2],event=(uint8_t)(u->script.frame.flags&12u);uint16_t dest;
 uint16_t entry;
 u->script.frame.flags^=event;
 if(!(event&u->script.kind_flags)||(u->reaction>=8u&&!(u->script.frame.flags&0x80u)))return;
 /* The player-mode table lookup doubles the selector in an 8-bit index. */
 entry=(uint8_t)(2u*u->reaction);
 if(u->reaction_table>WORLD_SCRIPT_END-2u-entry)return;
 if(!read_span((uint16_t)(u->reaction_table+entry),r,2))return;
 dest=word(r);if(!dest)return;
 u->saved_cursor=u->script.frame.step.cursor;u->saved_return=u->script.return_cursor;u->saved_kind=(u->script.frame.flags&16u)|u->script.kind_flags;
 if(u->saved_kind&16u){
  u->saved_wait_fn=u->wait_fn;
  u->saved_wait_cursor=u->wait_cursor;
  u->saved_last_input=u->last_input;
 }
 u->script.frame.flags&=0xefu;u->script.kind_flags=0;u->script.frame.step.cursor=dest;
}
/* Original $4BC9 target crossing, then $4A9E logical C64 viewport cull.
 * Presentation and alternate-player sprite mirroring are handled separately. */
void battle_after_frame(BattleUnit *u,uint16_t camera) USAGI_BANKED {
 ActorFrame *a=&u->script.frame;uint16_t d=(uint16_t)(a->position.world-camera);
 if(!(a->flags&12u)&&a->position.world>=u->target_world){a->flags|=8u;u->reaction=2;}
 if((d&0x8000u)?d<0xff88u:d>=0x01b8u)a->flags=0;
}
static uint8_t predicate(Battle *b,Stats *s,uint8_t i,uint16_t fn,uint16_t player,uint16_t camera,uint8_t offset,uint8_t *out){
 BattleUnit *u=&b->enemy[i];uint16_t d=(uint16_t)(u->script.frame.position.world-camera);uint8_t n;
 switch(fn){
 case 0x51f1:*out=b->player_input!=u->last_input;break;
 case 0x51fc:*out=!(b->player_input&16u);break;
 case 0x53b1:*out=combat_distance_class(player,offset,u->script.frame.position.world)==0;break;
 case 0x539f:*out=u->script.frame.position.world<player;break;
 case 0x53d0:*out=u->script.frame.position.world>=player;break;
 case 0x5376:*out=(d&0x8000u)!=0;break;
 case 0x5387:*out=d>=0x140u;break;
 case 0x535f:*out=combat_distance_class(player,offset,u->script.frame.position.world)<3u && b->player_sword;break; /* original player dispatch pointer == $6AA7 */
 case 0x53d9:*out=1;for(n=0;n<BATTLE_SLOTS;n++)if(n!=i&&(b->enemy[n].script.frame.flags&64u))*out=0;break;
 case 0x5414:*out=((b->player_flags|b->enemy[0].script.frame.flags|b->enemy[1].script.frame.flags)&32u)!=0;break;
 case 0x5422:*out=b->camera_speed!=0;break;
 case 0x542a:*out=!s->ryo;if(s->ryo)s->payment_gate=1;break;
 default:return 0;
 }
 return 1;
}
static uint8_t resume_wait(Battle *b,Stats *s,uint8_t i,uint16_t player,uint16_t camera,uint8_t offset){
 BattleUnit *u=&b->enemy[i];
 ActorFrame *frame=&u->script.frame;
 uint8_t ready;
 if(!(frame->flags&16u)||!u->wait_fn)return 1;
 if(!predicate(b,s,i,u->wait_fn,player,camera,offset,&ready))return 0;
 if(ready){frame->step.cursor=u->wait_cursor;frame->flags&=0xefu;}
 return 1;
}
/* The non-player subset of $4916. Explicitly stops on commands not yet
 * recovered. Audio/colour display commands are acknowledged, not rendered. */
static void enemy_tick(Battle *b,Stats *s,uint8_t i,uint16_t player,uint16_t camera,uint8_t facing,uint8_t offset){
 BattleUnit *u=&b->enemy[i];ActorScript *a=&u->script;uint8_t rec[7],op=0xff,k,n,cond;uint16_t p,q,fn;EncounterActor ca[4];
 if(u->stopped||!(a->frame.flags&64u))return;
 /* Original DEC delay executes on transition to zero. */
 if(--a->frame.step.delay)return;
 start_reaction(u);
 if(!resume_wait(b,s,i,player,camera,offset))goto stop;
 for(k=0;k<32;k++){
  p=a->frame.step.cursor;if(!read_span(p,&op,1))goto stop;
  if((op&127u)<0x50u){n=(op&128u)?3:2;if(!read_span(p,rec,n)||!actor_frame(&a->frame,camera,rec,n))goto stop;battle_after_frame(u,camera);return;}
  q=(uint16_t)(p+1);
  switch(op){
  case 0x57: /* $4D47, deferred predicate/branch. */
   if(!read_span(q,rec,4))goto stop;
   u->wait_fn=word(rec);u->wait_cursor=word(rec+2);u->last_input=b->player_input;a->frame.flags|=16u;a->frame.step.cursor=(uint16_t)(q+4);break;
  case 0x5a:
   if(!read_span(q,rec,1))goto stop;
   if(rec[0]==0xfdu){uint8_t old=a->frame.flags;a->frame.flags=(uint8_t)((old&0xfeu)|((game_random(&b->random)&1u)?0u:1u));if(old!=a->frame.flags){uint8_t d=a->facing_adjust;if(a->frame.flags&1u)d=(uint8_t)(0u-d);actor_move(&a->frame.position,camera,(int8_t)d,(uint8_t)(a->frame.flags&0x80u));}a->frame.step.cursor=(uint16_t)(q+1);}
   else if(!actor_command(a,camera,player,offset,read_script,0))goto stop;
   break;
  case 0x5e: /* $4E90 original random dialogue selector. UI duration adapted. */
   if(!read_span(q,rec,2))goto stop;
   if(battle_dialogue(b,rec[0],rec[1])){
    b->dialogue_bank=u->graphics_bank;
    b->dialogue_frame=(uint8_t)(a->frame.frame|(u->alternate?BATTLE_DIALOGUE_ALT:0u));
    /* Preserve the full display time for player actions and conversation
     * reactions. Selector cooldown remains owned by the scenario engine. */
    b->dialogue_passive=!(b->player_input&16u)&&(!u->saved_cursor||u->reaction==2u);
   }
   a->frame.step.cursor=(uint16_t)(q+2);break;
  case 0x5c:
   if(!read_span(q,rec,7))goto stop;
   get_actors(b,s,player,facing,ca);
   if(encounter_attack(ca,(uint8_t)(i+1),rec,&q)){
    uint16_t source=ca[i+1].body.world;
    ++b->hits_received;
    /* 1 pushes right, 2 pushes left, 0 means no directional strike. */
    b->player_push=(source==player?!(ca[i+1].body.flags&1u):source<player)?1u:2u;
   }
   apply_actors(b,ca);a->frame.step.cursor=q;break;
  case 0x69: /* $4F8C: pending damage or immediate, zero branches. */
   if(!read_span(q,rec,3))goto stop;
   u->health=damage_byte(u->health,rec[0]==0x7f?u->pending_damage:rec[0]);a->frame.step.cursor=u->health?(uint16_t)(q+3):word(rec+1);break;
  case 0x56: /* Restore the interrupted script, then recheck its deferred predicate. */
   if(!u->saved_cursor)goto stop;
   a->kind_flags=u->saved_kind&12u;
   a->frame.flags=(a->frame.flags&0xefu)|(u->saved_kind&16u);
   a->return_cursor=u->saved_return;a->frame.step.cursor=u->saved_cursor;u->saved_cursor=0;
   if(u->saved_kind&16u){
    u->wait_fn=u->saved_wait_fn;
    u->wait_cursor=u->saved_wait_cursor;
    u->last_input=u->saved_last_input;
   }
   if(!resume_wait(b,s,i,player,camera,offset))goto stop;
   break;
  case 0x6b:a->frame.step.vertical=21;a->frame.step.cursor=q;break;
  case 0x66:a->frame.flags=0;return; /* original despawn calls; hide slot in this bounded scene */
  case 0x67:if(!read_span(q,rec,2))goto stop;
   /* A missing presentation map must not suspend the actor script. */
   n=actor_map_id(word(rec));if(n!=255u)u->graphics_bank=n;
   a->frame.step.cursor=(uint16_t)(q+2);break;
  case 0x6c:if(!read_span(q,rec,1))goto stop;stats_karma_add(s,rec[0]);a->frame.step.cursor=(uint16_t)(q+1);break;
  case 0x7d: /* $50F7 -> $5400: original sound request. */
   if(!read_span(q,rec,1))goto stop;
   b->sound_request=rec[0];a->frame.step.cursor=(uint16_t)(q+1);break;
  case 0x5f: /* $4EA5 original portrait selector */
   if(!read_span(q,rec,1))goto stop;
   battle_portrait_command(b,rec[0]);a->frame.step.cursor=(uint16_t)(q+1);break;
  case 0x60: /* presentation side effect intentionally omitted */
   if(!read_span(q,rec,1))goto stop;
   a->frame.step.cursor=(uint16_t)(q+1);break;
  case 0x77: /* Original $509F color selection. */
   if(!read_span(q,rec,1))goto stop;
   if(rec[0]==255){static const uint8_t colors[8]={4,7,12,3,7,4,10,13};u->color=colors[game_random(&b->random)&7u];}else u->color=rec[0];
   a->frame.step.cursor=(uint16_t)(q+1);break;
  case 0x78: /* $5130 queues a reaction for player slot zero. */
   if(!read_span(q,rec,1))goto stop;
   b->player_reaction=rec[0];b->player_flags|=8u;
   a->frame.step.cursor=(uint16_t)(q+1);break;
  case 0x79:stats_pay(s);a->frame.step.cursor=q;break;
  case 0x7c:++s->ryo;a->frame.step.cursor=q;break;
  case 0x7a:a->frame.step.cursor=q;break; /* HUD-only original. */
  case 0x73:if(!read_span(q,rec,1))goto stop;b->camera_hold=rec[0];a->frame.step.cursor=(uint16_t)(q+1);break;
  case 0x74:if(!read_span(q,rec,3))goto stop;a->frame.step.cursor=b->area_mode>=rec[0]?word(rec+1):(uint16_t)(q+3);break;
  case 0x75: /* $506F: select alternate and request immediate area change. */
   b->route_request=1;return;
  case 0x76: /* $5078 schedules the route and resumes the actor script. */
   b->route_request=2;a->frame.step.cursor=q;break;
  case 0x72: /* $5019: spawn another actor in the first free slot. */
   if(!read_span(q,rec,2))goto stop;
   n=actor_spawn(b,rec[0],rec[1],0,camera);if(n){BattleUnit *child=&b->enemy[n-1u];if(rec[1]==0x7fu)child->script.frame.position.world=a->frame.position.world;child->script.frame.flags=(uint8_t)((child->script.frame.flags&0xfeu)|(a->frame.flags&1u));}
   a->frame.step.cursor=(uint16_t)(q+2);break;
  case 0x59: /* $4D86 dispatches normalized input through the script table. */
   fn=u->dispatch_table?u->dispatch_table:(b->player_sword?0x6aa7u:0x6a67u);
   n=b->player_input&31u;
   if(fn<WORLD_SCRIPT_BASE||fn>WORLD_SCRIPT_END-2u-(uint16_t)n*2u)goto stop;
   if(!read_span((uint16_t)(fn+(uint16_t)n*2u),rec,2))goto stop;
   u->last_input=b->player_input;
   a->frame.step.cursor=word(rec);break;
  case 0x68: /* $4F7E selects the table for subsequent $59 dispatch. */
   if(!read_span(q,rec,2))goto stop;
   u->dispatch_table=word(rec);a->frame.step.cursor=(uint16_t)(q+2);break;
  case 0x7b: /* $50DE: original normalized input mask, relative branch. */
   if(!read_span(q,rec,2))goto stop;
   a->frame.step.cursor=(b->player_input&rec[0])?(uint16_t)(q+1u+(int8_t)rec[1]):(uint16_t)(q+2);break;
  case 0x64:
   if(!read_span(q,rec,1))goto stop;
   signal_bow(b,s,player,facing,(uint8_t)(i+1u),rec[0]);
   a->frame.step.cursor=(uint16_t)(q+1);break;
  case 0x63: /* $4EED: notify other actors with reaction bit 2 in the original viewport. */
   if(!read_span(q,rec,1))goto stop;
   battle_notify(b,camera,i,rec[0]);
   a->frame.step.cursor=(uint16_t)(q+1);break;
  case 0x6a:if(!read_span(q,rec,2))goto stop;fn=word(rec);
   if(fn==0x53efu){u->alternate=1;a->repeat=0;a->frame.flags&=0xfdu;}
   else if(fn==0x53bcu){s->hp=(uint8_t)(s->hp+3u+(game_random(&b->random)&3u));}
   else goto stop;
   a->frame.step.cursor=(uint16_t)(q+2);break;
  case 0x6d:if(!read_span(q,rec,1))goto stop;battle_karma_sub(b,s,rec[0]);a->frame.step.cursor=(uint16_t)(q+1);break;
  case 0x6e:case 0x6f:case 0x71:
   if(!read_span(q,rec,1))goto stop;
   if(op==0x6e)a->frame.flags|=rec[0];else if(op==0x6f)u->aux_flags|=rec[0];else u->aux_flags&=(uint8_t)~rec[0];a->frame.step.cursor=(uint16_t)(q+1);break;
  case 0x65: /* $4F5E: BEQ takes the operand jump when the mask is zero. */
   if(!read_span(q,rec,3))goto stop;
   a->frame.step.cursor=(game_random(&b->random)&rec[0])?(uint16_t)(q+3):word(rec+1);break;
  case 0x70:
   if(!read_span(q,rec,3))goto stop;
   a->frame.step.cursor=(u->aux_flags&rec[0])?word(rec+1):(uint16_t)(q+3);break;
  case 0x52: /* $5119 indexes through the table pointer following the function. */
   if(!read_span(q,rec,2))goto stop;
   fn=word(rec);
   if(fn==0x5206)cond=combat_distance_class(player,offset,a->frame.position.world);
   else if(fn==0x539c)cond=b->area_mode;
   else goto stop;
   if(!read_span((uint16_t)(q+2),rec,2))goto stop;
   p=word(rec);
   if(!read_span((uint16_t)(p+2u*cond),rec,2))goto stop;
   a->frame.step.cursor=word(rec);break;
  case 0x53: /* conditional jump: only recovered predicates */
   if(!read_span(q,rec,4))goto stop;
   fn=word(rec);
   if(!predicate(b,s,i,fn,player,camera,offset,&cond))goto stop;
   a->frame.step.cursor=cond?word(rec+2):(uint16_t)(q+4);break;
  default:if(!actor_command(a,camera,player,offset,read_script,0))goto stop;break;
  }
 }
 stop:u->stopped=1;b->last_stop=op;
}
uint16_t battle_player_strike(Battle *b,const Stats *s,const ActorFrame *frame,uint8_t reach,
                              const uint8_t *operands,uint16_t cursor) USAGI_BANKED {
 EncounterActor actors[4];
 get_actors(b,s,frame->position.world,frame->flags&1u,actors);
 actors[0].body.vertical=frame->step.vertical;
 actors[0].reach=reach;
 if(encounter_attack_extended(actors,0,operands,&cursor,b->player_sword?24u:0u))++b->hits_landed;
 apply_actors(b,actors);
 return cursor;
}

void battle_tick_actors(Battle *b,Stats *s,uint16_t player,uint16_t camera,uint8_t facing,uint8_t player_offset) USAGI_BANKED {
 uint8_t i;
 if(b->dialogue_timer)--b->dialogue_timer;
 if(!s->hp)return;
 for(i=0;i<BATTLE_SLOTS;i++)enemy_tick(b,s,i,player,camera,facing,player_offset);
}

/* Compatibility for callers which do not run the player script. */
void battle_tick_world(Battle *b,Stats *s,uint16_t player,uint16_t camera,uint8_t facing,uint8_t player_offset) USAGI_BANKED {
 if(b->player_flags&8u){stats_damage(s,b->player_pending);b->player_flags&=0xf7u;b->player_pending=0;}
 battle_tick_actors(b,s,player,camera,facing,player_offset);
}

void battle_tick(Battle *b,Stats *s,uint16_t player,uint8_t camera,uint8_t facing,uint8_t player_offset) USAGI_BANKED {
 battle_tick_world(b,s,(uint16_t)(player+BATTLE_WORLD_BASE),(uint16_t)(camera+BATTLE_WORLD_BASE),facing,player_offset);
}
