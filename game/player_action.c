#include "player_action.h"
#include <string.h>
#ifdef USAGI_GBC
#pragma bank 6
#endif
#include "player_action_data.h"

#define SCRIPT_BASE 0x675cu
#define SCRIPT_END (SCRIPT_BASE+sizeof(player_script))

uint16_t player_action_entry(uint8_t input,uint8_t armed) USAGI_BANKED {
 return action_table[!!armed][input&31u];
}

static void dispatch(PlayerAction *p,uint8_t input){
 uint16_t entry=player_action_entry(input,p->armed);
 p->reverse_recoil=0;
 p->last_input=input;p->frame.step.cursor=entry;p->dispatched=1;
 switch(entry){
 case 0x67dc:case 0x67e4:case 0x67ec:case 0x67ff:case 0x6807:case 0x680f:
  p->kind=PLAYER_ACTION_JUMP;break;
 case 0x688b:p->kind=PLAYER_ACTION_BOW;break;
 case 0x689d:case 0x68c7:p->kind=PLAYER_ACTION_SWORD;break;
 case 0x675c:case 0x6762:case 0x6796:case 0x67b0:case 0x67b2:
  p->kind=PLAYER_ACTION_MOVE;break;
 case 0x685d:p->kind=PLAYER_ACTION_INTERACT;break;
 case 0x6824:case 0x683e:p->kind=PLAYER_ACTION_EQUIP;break;
 default:p->kind=PLAYER_ACTION_NONE;break;
 }
}

uint8_t player_action_begin(PlayerAction *p,ActorPosition pos,uint8_t facing,uint8_t vertical,uint8_t input,uint8_t armed) USAGI_BANKED {
 memset(p,0,sizeof(*p));
 p->armed=p->graphics=!!armed;p->reach=45;p->damage_enabled=8;
 p->frame.position=pos;p->frame.flags=(uint8_t)(0xc0u|(facing&1u));
 p->frame.step.vertical=vertical;p->frame.step.delay=1;
 dispatch(p,input);
 return p->kind!=PLAYER_ACTION_NONE;
}

void player_action_toggle(PlayerAction *p) USAGI_BANKED {
 p->kind=PLAYER_ACTION_EQUIP;
 p->wait_predicate=0;
 p->frame.step.cursor=p->armed?0x683e:0x6824;
 p->frame.step.delay=1;
}

static uint16_t word(const uint8_t *bytes){
 return (uint16_t)(bytes[0]|((uint16_t)bytes[1]<<8));
}

static uint8_t predicate(const PlayerAction *p,uint16_t fn,uint8_t input,uint8_t scrolling,
                         const Battle *battle,Stats *stats){
 switch(fn){
 case 0x51f1:return input!=p->last_input;
 case 0x51fc:return !(input&16u);
 case 0x535f:return p->armed&&combat_distance_class(p->frame.position.world,p->frame.delta,p->frame.position.world)<3u;
 case 0x5414:return battle&&((battle->player_flags|battle->enemy[0].script.frame.flags|battle->enemy[1].script.frame.flags)&32u);
 case 0x5422:return scrolling!=0;
 case 0x542a:
  if(!stats||!stats->ryo)return 1;
  stats->payment_gate=1;
  return 0;
 default:return 0;
 }
}

static void start_reaction(PlayerAction *p,Battle *battle,Stats *stats){
 uint8_t selector=battle->player_reaction;
 uint8_t damage=battle->player_pending,push=battle->player_push;
 battle->player_flags&=0xf7u;battle->player_pending=0;battle->player_push=0;
 if(!p->damage_enabled)return;
 switch(selector){
 case 0:case 1:case 8:case 9:case 10:case 11:case 12:case 13:
 case 14:case 15:case 16:case 17:break;
 default:
  if(damage&&stats)stats_damage(stats,damage);
  return;
 }
 p->reverse_recoil=0;
 if(selector<=1u||selector==14u){
  p->reverse_recoil=push&&((push==1u)!=!!(p->frame.flags&1u));
  /* These hit scripts redispatch instead of resuming an interrupted loop. */
  p->repeat=0;
 }
 p->saved_cursor=p->frame.step.cursor;p->saved_return=p->return_cursor;
 p->saved_wait=p->wait_predicate;p->saved_kind=p->kind;
 if(p->saved_wait){
  p->saved_wait_cursor=p->wait_cursor;
  p->saved_last_input=p->last_input;
 }
 p->wait_predicate=0;p->damage_enabled=0;p->damage=damage;
 p->kind=PLAYER_ACTION_REACTION;p->frame.step.cursor=player_reactions[selector];
}

uint8_t player_action_tick(PlayerAction *p,uint16_t camera,uint8_t input,uint8_t scrolling,Battle *battle,Stats *stats,PlayerStrike strike) USAGI_BANKED {
 ActorFrame *frame=&p->frame;
 uint8_t i;
 p->dispatched=p->framed=0;
 if(p->defeated||p->fault)return 0;
 if(frame->step.delay&&--frame->step.delay)return 1;
 if(battle&&(battle->player_flags&8u))start_reaction(p,battle,stats);
 if(p->wait_predicate&&predicate(p,p->wait_predicate,input,scrolling,battle,stats)){
  frame->step.cursor=p->wait_cursor;
  p->wait_predicate=0;
 }
 for(i=0;i<16;i++){
  uint16_t a=frame->step.cursor,next=(uint16_t)(a+1);
  const uint8_t *args;
  uint8_t op,n;
  if(a<SCRIPT_BASE||a>=SCRIPT_END)break;
  args=player_script+(next-SCRIPT_BASE);
  op=args[-1];
  if((op&127u)<0x50u){
   n=(op&128u)?3:2;
   if(a+n<=SCRIPT_END){
    uint8_t mirror=p->reverse_recoil;
    uint8_t ok;
    frame->flags^=mirror;
    ok=actor_frame(frame,camera,args-1,n);
    frame->flags^=mirror;
    if(ok){p->framed=1;return 1;}
   }
   break;
  }
  switch(op){
  case 0x5a:case 0x5b:case 0x5d:case 0x5f:case 0x63:case 0x64:
  case 0x6d:case 0x6f:case 0x51:case 0x71:case 0x7d:n=1;break;
  case 0x50:case 0x54:case 0x58:case 0x5e:case 0x67:case 0x68:case 0x6a:case 0x7b:n=2;break;
  case 0x69:case 0x70:n=3;break;
  case 0x53:case 0x57:n=4;break;
  case 0x5c:n=7;break;
  case 0x55:case 0x56:case 0x59:case 0x66:case 0x6b:case 0x75:case 0x76:case 0x7c:n=0;break;
  default:goto fault;
  }
  if(next+n>SCRIPT_END)break;
  frame->step.cursor=(uint16_t)(next+n);
  switch(op){
  case 0x51:frame->step.cursor=(uint16_t)(next+(int8_t)args[0]);break;
  case 0x53:
   if(predicate(p,word(args),input,scrolling,battle,stats))frame->step.cursor=word(args+2);
   break;
  case 0x54:p->return_cursor=frame->step.cursor;frame->step.cursor=word(args);break;
  case 0x55:frame->step.cursor=p->return_cursor;break;
  case 0x57:p->wait_predicate=word(args);p->wait_cursor=word(args+2);p->last_input=input;break;
  case 0x58:
   if(!p->repeat)p->repeat=args[0];
   if(--p->repeat)frame->step.cursor=(uint16_t)(next+1u+(int8_t)args[1]);
   break;
  case 0x50:
   /* Heavy knockback rejoins the common damage and recovery tail. */
   if(word(args)==0x697bu){frame->step.cursor=0x697bu;break;}
   /* $6986 hands off to the original terminal presentation. */
   if(word(args)!=0x775fu)goto fault;
   p->defeated=1;return 0;
  case 0x56:
   p->reverse_recoil=0;
   p->kind=p->saved_kind;p->damage_enabled=8;p->return_cursor=p->saved_return;
   frame->step.cursor=p->saved_cursor;p->wait_predicate=p->saved_wait;
   if(p->wait_predicate){
    p->wait_cursor=p->saved_wait_cursor;
    p->last_input=p->saved_last_input;
    if(predicate(p,p->wait_predicate,input,scrolling,battle,stats)){
     frame->step.cursor=p->wait_cursor;p->wait_predicate=0;
    }
   }
   break;
  case 0x59:dispatch(p,input);break;
  case 0x66: /* $4A5B despawns slot zero at the end of either script. */
   if(a!=0x69dau&&a!=0x6a0fu)goto fault;
   p->defeated=1;if(stats)stats->hp=0;return 0;
  case 0x5a:
   if(args[0]==0xfcu)frame->flags^=1u;
   else if(args[0]<2u){
    if((frame->flags&1u)==args[0])break;
    frame->flags^=1u;
   }else goto fault;
   /* Player slot's facing adjustment at $2720. */
   actor_move(&frame->position,camera,frame->flags&1u?-5:5,1);
   break;
  case 0x5b:p->reach=args[0];break;
  case 0x5c:
   if(strike||(battle&&stats)){
    uint8_t operands[7];
    /* The battle resolver switches ROM banks. Keep its operands in RAM. */
    memcpy(operands,args,sizeof(operands));
    frame->step.cursor=strike?strike(frame,p->reach,operands,next):
        battle_player_strike(battle,stats,frame,p->reach,operands,next);
   }
   break;
  case 0x5d:p->damage_enabled=args[0]&8u;break;
  case 0x5e:if(battle)battle_dialogue(battle,args[0],args[1]);break;
  case 0x5f:if(battle)battle_portrait_command(battle,args[0]);break;
  case 0x63:if(battle)battle_notify(battle,camera,BATTLE_SLOTS,args[0]);break;
  case 0x64:
   p->bow_signal=args[0];
   if(battle&&stats)battle_bow(battle,stats,frame->position.world,frame->flags&1u,args[0]);
   break;
  case 0x67:
   if(word(args)==0x6b03u)p->graphics=1;
   else if(word(args)==0x6ae7u)p->graphics=0;
   else goto fault;
   break;
  case 0x68:
   if(word(args)==0x6aa7u)p->armed=1;
   else if(word(args)==0x6a67u)p->armed=0;
   else goto fault;
   break;
  case 0x69:
   if(stats){
    stats_damage(stats,args[0]==0x7fu?p->damage:args[0]);
    if(!stats->hp)frame->step.cursor=word(args+1);
   }
   break;
  case 0x6a:
   if(word(args)!=0x53bcu)goto fault;
   if(battle&&stats)stats->hp=(uint8_t)(stats->hp+3u+(game_random(&battle->random)&3u));
   break;
  case 0x6b:frame->step.vertical=21;break;
  case 0x6d:if(stats){if(battle)battle_karma_sub(battle,stats,args[0]);else (void)stats_karma_sub(stats,args[0]);}break;
  case 0x6f:p->aux|=args[0];break;
  case 0x71:p->aux&=(uint8_t)~args[0];break;
  case 0x70:
   if(p->aux&args[0])frame->step.cursor=word(args+1);
   break;
  case 0x75:case 0x76:if(battle)battle->route_request=(op==0x75)?1u:2u;break;
  case 0x7c:if(stats)++stats->ryo;break;
  case 0x7b:
   if(input&args[0])frame->step.cursor=(uint16_t)(next+1u+(int8_t)args[1]);
   break;
  case 0x7d:p->sound=args[0];break;
  }
 }
 fault:
 p->fault=1;p->kind=PLAYER_ACTION_NONE;
 return 0;
}

/* GBC terminal presentation timing; indices into the recovered $77BA map. */
uint8_t player_death_frame(uint8_t tick) USAGI_BANKED {
 if(tick<9u)return 0u;
 if(tick<24u)return 1u;
 if(tick<30u)return 2u;
 if(tick<PLAYER_DEATH_TICKS)return 3u;
 return 255u;
}
