/* Focused original-CPU comparisons for V17. Never change original fixtures. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "battle.h"
#include "player_action.h"
#include "world.h"
#include "reference/tools/mos6502/mos6502.h"
static uint8_t original[65536],ram[65536];
static uint8_t rd(void *ctx,uint16_t a){(void)ctx;return ram[a];}
static void wr(void *ctx,uint16_t a,uint8_t v){(void)ctx;ram[a]=v;}
static MosBus bus={0,rd,wr,0};
static Mos6502 call(uint16_t pc,uint8_t a,uint8_t x){
 Mos6502 m={{0},pc,0xfd,0};unsigned i;
 m.cpu.a=a;m.cpu.x=x;m.cpu.p=0x20;ram[0x1fe]=0xff;ram[0x1ff]=0x7e;
 for(i=0;i<10000u&&m.pc!=0x7f00&&!m.stopped;i++)mos_fallback(&m,&bus);
 assert(m.pc==0x7f00&&!m.stopped);return m;
}
static uint8_t bcd(unsigned n){return (uint8_t)((n/10u)*16u+n%10u);}
static void karma(void){
 unsigned n,k,i,count=0;Battle b;Stats s;
 memcpy(ram,original,sizeof ram);
 /* $3B87 is the original presentation-only score effect after the subtraction.
    Stub only that effect, so $4FCD and its $3B55/$5130 logic actually run. */
 ram[0x3b87]=0x60;
 for(n=0;n<300u;n++)for(k=0;k<100u;k++){
  unsigned amount=n<100u?n:(n<200u?n-100u+99900u:n-200u+100000u);
  memset(&b,0,sizeof b);stats_reset(&s);b.player_flags=0xc0;b.player_reaction=7;
  for(i=0;i<3;i++){s.karma[i]=bcd(amount%100u);amount/=100u;ram[0xc9u+i]=s.karma[i];}
  ram[0x62]=b.player_flags;ram[0x6a]=b.player_reaction;ram[0x43]=1;
  ram[0x3f]=0;ram[0x40]=0x80;ram[0x8000]=bcd(k);
  call(0x4fcd,0,1);
  battle_karma_sub(&b,&s,bcd(k));
  assert(!memcmp(s.karma,ram+0xc9,3)&&b.player_flags==ram[0x62]&&b.player_reaction==ram[0x6a]);
  ++count;
 }
 printf("%u original $4FCD karma subtraction and player reaction comparisons passed\n",count);
}
static void karma_terminal(void){
 PlayerAction p;ActorPosition pos={100,100};Battle b={0};Stats s;unsigned i;uint8_t finished=0;
 stats_reset(&s);b.player_flags=0xc0;b.dialogue_selector=255;b.hud_portrait=b.hud_previous=33;
 player_action_begin(&p,pos,0,20,0,1);battle_karma_sub(&b,&s,2);
 assert(!s.karma[0]&&b.player_reaction==15&&(b.player_flags&8));
 for(i=0;i<1000u&&!p.defeated;i++){
  uint8_t ok=player_action_tick(&p,0,0,0,&b,&s,0);
  assert(!p.fault&&(ok||p.defeated));
  if(!s.hp){assert(p.defeated);finished=1;}
 }
 assert(finished&&p.defeated&&p.frame.step.cursor==0x69dbu);
 printf("Zero-karma reaction $0F: recovered sequence reaches $69DA despawn after %u logic ticks; GBC terminal handoff passed\n",i);
}
static uint32_t seed=71;
static uint32_t rnd(void){seed=seed*1664525u+1013904223u;return seed;}
static void notify(void){
 unsigned n,i;Battle b;memcpy(ram,original,sizeof ram);
 for(n=0;n<10000u;n++){
  uint16_t camera=(uint16_t)(rnd()>>16);uint8_t sender=(uint8_t)((rnd()>>16)&3u),reaction=(uint8_t)(rnd()>>24);
  memset(&b,0,sizeof b);ram[0xa4]=(uint8_t)camera;ram[0xa5]=(uint8_t)(camera>>8);
  ram[0x62]=0xc0;ram[0x6e]=8;ram[0x6a]=0; /* player does not accept bit 2 */
  for(i=0;i<BATTLE_SLOTS;i++){
   BattleUnit *u=&b.enemy[i];uint16_t x=(uint16_t)(camera+(int16_t)((rnd()>>16)%768u)-224);
   u->script.frame.position.world=x;u->script.frame.flags=(uint8_t)(rnd()>>24);u->script.kind_flags=(uint8_t)(rnd()>>24);u->reaction=(uint8_t)(rnd()>>24);
   ram[0x57+i]=(uint8_t)x;ram[0x5b+i]=(uint8_t)(x>>8);ram[0x63+i]=u->script.frame.flags;ram[0x6f+i]=u->script.kind_flags;ram[0x6b+i]=u->reaction;
  }
  ram[0x43]=sender;ram[0x3f]=0;ram[0x40]=0x80;ram[0x8000]=reaction;
  call(0x4eed,0,sender);
  battle_notify(&b,camera,sender?sender-1u:BATTLE_SLOTS,reaction);
  for(i=0;i<BATTLE_SLOTS;i++)assert(b.enemy[i].script.frame.flags==ram[0x63+i]&&b.enemy[i].reaction==ram[0x6b+i]);
 }
 puts("10000 original $4EED actor notification comparisons passed (30000 target states)");
}
static void mood_persistence(void){World w;Battle b;unsigned a,k;
 world_reset(&w,&b);assert(b.hud_portrait==33&&b.hud_previous==33);
 for(a=1;a<AREA_COUNT;a++)for(k=33;k<=36;k++){
  battle_portrait_command(&b,k);battle_portrait_command(&b,k==36?33:k+1);world_enter(&w,&b,a);
  assert(b.hud_portrait==(k==36?33:k+1)&&b.hud_previous==k);
  b.dialogue_timer=0;assert(battle_dialogue(&b,0,0));battle_portrait_command(&b,255);
  assert(b.hud_portrait==k&&b.hud_previous==(k==36?33:k+1));
 }
 world_reset(&w,&b);assert(b.hud_portrait==33&&b.hud_previous==33);
 puts("68 area-entry/dialogue/restore mood cases and new-game reset passed");
}
int main(void){FILE *f=fopen("reference/original-ram.bin","rb");assert(f&&fread(original,1,65536,f)==65536);fclose(f);karma();karma_terminal();notify();mood_persistence();return 0;}
