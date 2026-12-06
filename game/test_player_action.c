#include "player_action.h"
#include "actor_spawn.h"
#include "reference/tools/mos6502/mos6502.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static uint8_t original[65536],ram[65536];
static uint8_t rd(void *c,uint16_t a){(void)c;return ram[a];}
static void wr(void *c,uint16_t a,uint8_t v){(void)c;ram[a]=v;}
static MosBus bus={0,rd,wr,0};
static void run(uint16_t pc){Mos6502 m={{0},pc,0xfd,0};unsigned j;m.cpu.p=0x20;ram[0x1fe]=255;ram[0x1ff]=0x7e;for(j=0;j<2000&&m.pc!=0x7f00&&!m.stopped;j++)mos_fallback(&m,&bus);assert(m.pc==0x7f00&&!m.stopped);}
static uint16_t word(uint16_t a,uint16_t b){return (uint16_t)(ram[a]|((uint16_t)ram[b]<<8));}
static unsigned strikes;
static uint16_t miss(const ActorFrame *frame,uint8_t reach,const uint8_t *args,uint16_t cursor){
 (void)frame;
 assert(reach==ram[0x2718]);
 assert(!memcmp(args,original+cursor,7));
 ++strikes;
 return (uint16_t)(cursor+7);
}
static void compare_action(uint8_t armed,uint8_t start,uint8_t follow,uint8_t change,uint8_t scrolling,uint8_t facing,
                          unsigned expected_strikes){
 PlayerAction p;
 ActorPosition pos={200,200};
 uint16_t entry=player_action_entry(start,armed);
 unsigned tick;
 memcpy(ram,original,sizeof(ram));
 ram[0x5195]=ram[0x4a4d]=0x60;
 ram[0x62]=0xc0u|facing;ram[0x63]=ram[0x64]=ram[0x65]=0;
 ram[0x56]=200;ram[0x5a]=0;ram[0xa4]=ram[0xa5]=0;ram[0x5e]=20;
 ram[0x26c4]=0;ram[0x26c8]=1;ram[0x26cc]=(uint8_t)entry;ram[0x26d0]=entry>>8;
 ram[0x2710]=start;ram[0xb4]=scrolling;ram[0x4d]=armed?0xa7:0x67;ram[0x4e]=0x6a;
 assert(player_action_begin(&p,pos,facing,20,start,armed));
 strikes=0;
 for(tick=0;tick<150;tick++){
  uint8_t input=tick<change?start:(tick<change+12u?follow:0);
  ram[0x44]=input;
  run(0x4916);
  assert(player_action_tick(&p,0,input,scrolling,0,0,miss));
  assert(p.frame.position.world==word(0x56,0x5a));
  assert(p.frame.step.vertical==ram[0x5e]);
  assert(p.frame.step.delay==ram[0x26c8]);
  assert(p.frame.step.cursor==word(0x26cc,0x26d0));
  assert(p.frame.frame==ram[0x26c0]);
  assert((p.frame.flags&1u)==(ram[0x62]&1u));
  if(!p.kind)break;
 }
 assert(tick<150&&!p.fault&&!p.kind&&strikes==expected_strikes);
}
static void interaction_and_reactions(void){
 PlayerAction p;
 Battle b={0};
 Stats stats;
 ActorPosition pos={200,200};
 unsigned i;
 stats_reset(&stats);
 b.dialogue_selector=255;
 assert(actor_spawn(&b,3,31,0,0));
 b.enemy[0].script.frame.flags|=1u;
 assert(player_action_begin(&p,pos,0,20,24,0));
 for(i=0;i<60&&!(b.enemy[0].script.frame.flags&4u);i++)
  assert(player_action_tick(&p,0,0,0,&b,&stats,0));
 assert(i<60&&b.enemy[0].reaction==4&&stats.payment_gate==1);
 for(i=0;i<120&&stats.ryo==3;i++)battle_tick_actors(&b,&stats,200,0,0,0);
 assert(stats.ryo==2&&stats.payment_gate==0);

 stats.ryo=0;b.enemy[0].script.frame.flags&=0xfbu;b.dialogue_timer=0;b.dialogue_selector=255;
 assert(player_action_begin(&p,pos,0,20,24,0));
 for(i=0;i<90&&b.dialogue_selector!=20;i++)
  assert(player_action_tick(&p,0,0,0,&b,&stats,0));
 assert(i<90&&!(b.enemy[0].script.frame.flags&4u));

 assert(player_action_begin(&p,pos,0,20,17,0));
 for(i=0;i<90&&!p.armed;i++)assert(player_action_tick(&p,0,0,0,&b,&stats,0));
 assert(p.armed&&p.graphics&&i<90);
 player_action_toggle(&p);
 for(i=0;i<90&&p.armed;i++)assert(player_action_tick(&p,0,0,0,&b,&stats,0));
 assert(!p.armed&&!p.graphics&&i<90);

 player_action_begin(&p,pos,0,20,0,0);
 b.player_flags=0xc8;b.player_reaction=1;b.player_pending=2;
 assert(player_action_tick(&p,0,0,0,&b,&stats,0));
 assert(p.kind==PLAYER_ACTION_REACTION&&p.frame.frame==8&&p.frame.position.world==192);
 assert(stats.hp==9&&!p.damage_enabled);
 for(i=0;i<90&&p.kind;i++)assert(player_action_tick(&p,0,0,0,&b,&stats,0));
 assert(i<90&&stats.hp==7&&p.damage_enabled);

 /* Reaction-local wait data must not replace the interrupted movement wait. */
 stats_reset(&stats);
 player_action_begin(&p,pos,0,20,0,0);
 p.frame.step.cursor=0x6767u; /* A frame record, before the next wait command. */
 p.wait_predicate=0x51f1u;
 p.wait_cursor=0x6762u;
 p.last_input=8u;
 b.player_flags=0xc8;b.player_reaction=1;b.player_pending=2;
 assert(player_action_tick(&p,0,8,0,&b,&stats,0));
 p.wait_cursor=0;
 p.last_input=0;
 p.frame.step.cursor=0x69edu; /* Reaction return opcode. */
 p.frame.step.delay=1;
 assert(player_action_tick(&p,0,8,0,&b,&stats,0));
 assert(!p.fault&&p.wait_predicate==0x51f1u);
 assert(p.wait_cursor==0x6762u&&p.last_input==8u);

 /* A rear hit pushes away from the attacker while preserving facing. */
 stats_reset(&stats);
 player_action_begin(&p,pos,0,20,0,0);
 b.player_flags=0xc8;b.player_reaction=1;b.player_pending=2;b.player_push=1;
 assert(player_action_tick(&p,0,8,0,&b,&stats,0));
 assert(p.kind==PLAYER_ACTION_REACTION&&p.frame.position.world==208);
 assert(!(p.frame.flags&1u)&&!b.player_push);

 /* The heavy strike knocks the player back before applying pending damage. */
 stats_reset(&stats);
 player_action_begin(&p,pos,0,20,0,1);
 p.repeat=2; /* Interrupted script loop must not shorten heavy recoil. */
 b.player_flags=0xc8;b.player_reaction=14;b.player_pending=4;
 assert(player_action_tick(&p,0,0,0,&b,&stats,0));
 assert(p.kind==PLAYER_ACTION_REACTION&&p.frame.frame==8u&&!p.repeat);
 assert(p.frame.position.world<pos.world&&stats.hp==9&&!p.damage_enabled);
 for(i=0;i<180&&p.kind==PLAYER_ACTION_REACTION;i++){
  assert(stats.hp==9&&!p.damage_enabled);
  assert(player_action_tick(&p,0,0,0,&b,&stats,0));
 }
 assert(i<180&&stats.hp==5&&p.damage_enabled&&!p.fault);

 for(i=11;i<=13;i+=2){
  unsigned tick;
  player_action_begin(&p,pos,0,20,0,0);
  b.player_flags=0xc8;b.player_reaction=(uint8_t)i;b.route_request=0;
  for(tick=0;tick<60&&!b.route_request;tick++)
   assert(player_action_tick(&p,0,1,0,&b,&stats,0));
  assert(tick<60&&b.route_request==(i==11?2:1));
 }
 puts("Offer, NPC payment, equipment, damage and route reactions passed");
}
static void food_recovery(void){
 unsigned seed;
 for(seed=0;seed<16;seed++){
  PlayerAction p;
  Battle b={0};
  Stats stats;
  ActorPosition pos={200,200};
  unsigned tick;
  stats_reset(&stats);
  stats.hp=4;
  b.random=(GameRandom){(uint8_t)(seed*17u),0x62,0x31};
  memcpy(ram,original,sizeof ram);
  ram[0x2714]=stats.hp;
  ram[0x3a15]=b.random.high;
  ram[0x3a16]=b.random.low;
  ram[0xc1]=b.random.extra;
  ram[0x5fe4]=0x60; /* Skip the original VIC-II HUD update. */
  run(0x53bc);
  assert(ram[0x2714]>=7&&ram[0x2714]<=10);

  /* $76C8 queues reaction $0C after the vendor's payment script. */
  player_action_begin(&p,pos,0,20,0,0);
  b.player_flags=0xc8;
  b.player_reaction=12;
  for(tick=0;tick<1024&&stats.hp==4;tick++)
   assert(player_action_tick(&p,0,0,0,&b,&stats,0));
  assert(tick<1024&&stats.hp==ram[0x2714]);
  assert(b.random.high==ram[0x3a15]&&b.random.low==ram[0x3a16]&&b.random.extra==ram[0xc1]);
 }
 puts("16 food recovery reactions match original $53BC HP and RNG");
}
static void recovered_reactions(void){
 PlayerAction p;
 ActorPosition pos={200,200};
 Battle b={0};
 Stats stats;
 unsigned ticks;
 stats_reset(&stats);
 stats.karma[0]=0x12;
 player_action_begin(&p,pos,0,20,0,0);
 b.player_flags=0xc8;b.player_reaction=8;
 for(ticks=0;ticks<240;ticks++){
  assert(player_action_tick(&p,0,0,0,&b,&stats,0));
  if((p.aux&64u)&&p.kind!=PLAYER_ACTION_REACTION)break;
 }
 assert(ticks<240&&stats.karma[0]==7);
 b.player_flags|=8u;b.player_reaction=9;
 for(ticks=0;ticks<240;ticks++){
  assert(player_action_tick(&p,0,0,0,&b,&stats,0));
  if(!(p.aux&64u)&&p.kind!=PLAYER_ACTION_REACTION)break;
 }
 assert(ticks<240&&stats.karma[0]==7);
 b.player_flags|=8u;b.player_reaction=10;
 for(ticks=0;ticks<240&&!p.defeated;ticks++)
  player_action_tick(&p,0,0,0,&b,&stats,0);
 assert(ticks<240&&p.defeated&&!p.fault&&!stats.hp);
 memset(&b,0,sizeof b);
 stats_reset(&stats);
 player_action_begin(&p,pos,0,20,0,0);
 b.player_flags=0xc8;b.player_reaction=16;
 for(ticks=0;ticks<240;ticks++)assert(player_action_tick(&p,0,0,0,&b,&stats,0));
 assert(p.kind==PLAYER_ACTION_REACTION&&!p.fault&&b.hud_portrait==36);
 puts("Recovered player reactions $08, $09, $0A and $10 passed");
}
int main(int argc,char **argv){FILE *fp=fopen(argc>1?argv[1]:"reference/world-initial.ram","rb");unsigned armed,facing,input,k,n=0,cases=0;assert(fp&&fread(original,1,65536,fp)==65536);fclose(fp);
 for(armed=0;armed<2;armed++)for(input=0;input<32;input++){unsigned a=(armed?0x6aa7:0x6a67)+input*2;assert(player_action_entry(input,armed)==(original[a]|(original[a+1]<<8)));}
 for(armed=0;armed<2;armed++)for(facing=0;facing<2;facing++)for(input=0;input<32;input++){
  PlayerAction p;ActorPosition pos={200,200};uint16_t entry=player_action_entry(input,armed);uint8_t peak=20;
  if(!player_action_begin(&p,pos,facing,20,input,armed))continue;
  if(p.kind!=PLAYER_ACTION_BOW&&p.kind!=PLAYER_ACTION_JUMP)continue;
  memcpy(ram,original,65536);ram[0x5195]=0x60;ram[0x4a4d]=0x60; /* skip hardware rendering and input refresh */
  ram[0x62]=0xc0|facing;ram[0x63]=ram[0x64]=ram[0x65]=0;ram[0x56]=200;ram[0x5a]=0;ram[0xa4]=ram[0xa5]=0;ram[0x5e]=20;ram[0x26c4]=0;ram[0x26c8]=1;ram[0x26cc]=(uint8_t)entry;ram[0x26d0]=entry>>8;ram[0x44]=input;
  for(k=0;k<200;k++){
   assert(player_action_tick(&p,0,0,0,0,0,0));
   ram[0x44]=0;run(0x4916);
   assert(p.frame.position.world==word(0x56,0x5a));assert(p.frame.step.vertical==ram[0x5e]);assert(p.frame.step.delay==ram[0x26c8]);assert(p.frame.step.cursor==word(0x26cc,0x26d0));assert(p.frame.frame==ram[0x26c0]);assert(p.frame.delta==ram[0x26c4]);if(p.frame.step.vertical>peak)peak=p.frame.step.vertical;n++;
   if(!p.kind)break;
  }
  assert(k<200&&!p.fault&&!p.kind);if(entry!=0x688b)assert(peak>20&&p.frame.step.vertical==20);else assert(p.bow_signal==3);cases++;
 }
 compare_action(1,16,0,1,0,0,1);   /* Neutral tap, first strike branch. */
 compare_action(1,16,0,8,0,0,1);   /* Release during the second charge stage. */
 compare_action(1,16,0,14,0,0,1);  /* Release during the third charge stage. */
 compare_action(1,16,0,30,0,0,1);  /* Held A enters the reversal loop. */
 compare_action(1,16,20,18,0,0,1); /* Held neutral attack followed by back+A. */
 compare_action(1,16,24,18,0,1,1); /* Held neutral attack followed by forward+A. */
 compare_action(1,24,0,1,0,0,0);   /* Forward wind-up and release. */
 compare_action(1,24,0,12,1,1,1);  /* Scrolling path, mirrored. */
 compare_action(1,21,0,1,0,0,0);   /* Armed back+up+A retreat. */
 compare_action(1,4,0,1,0,0,0);    /* Armed back turns first. */
 compare_action(0,8,0,28,0,0,0); /* Stationary-camera walk cycle. */
 compare_action(0,8,0,28,1,1,0); /* Scrolling-camera mirrored walk. */
 compare_action(0,4,0,1,0,0,0);  /* Turn, then redispatch to idle. */
 interaction_and_reactions();
 food_recovery();
 recovered_reactions();
 assert(player_death_frame(0)==0&&player_death_frame(8)==0);
 assert(player_death_frame(9)==1&&player_death_frame(23)==1);
 assert(player_death_frame(24)==2&&player_death_frame(29)==2);
 assert(player_death_frame(30)==3&&player_death_frame(35)==3);
 assert(player_death_frame(36)==255&&player_death_frame(255)==255);
 puts("Death presentation sequence: original ghost, skull and particle frames verified");
 puts("Sword and movement traces matched original $4916");
 printf("64 dispatch entries, %u action sequences, %u active ticks matched original $4916\n",cases,n);return 0;}
