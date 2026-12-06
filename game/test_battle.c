#include "battle.h"
#include "actor_spawn.h"
#include "battle_fixture.h"
static void sword_fixture(Battle *b, const Stats *s, uint16_t player) {
 const uint8_t operands[]={2,25,0,0x1e,0x69,0x22,0x69}; /* $6911 */
 ActorFrame frame={0};
 frame.position.world=player;
 frame.step.vertical=b->player_vertical;
 battle_player_strike(b,s,&frame,60,operands,0x6911);
}
#include <assert.h>
#include <stdio.h>
#include <string.h>

static void test_reaction_return_wait(uint8_t input,uint16_t expected_cursor,uint8_t expected_wait) {
 Battle b;
 Stats s;
 BattleUnit *u=&b.enemy[0];
 memset(&b,0,sizeof(b));
 stats_reset(&s);
 b.player_input=input;
 u->script.frame.flags=64u;
 u->script.frame.step.delay=1u;
 u->script.frame.step.cursor=0x6e0bu;
 u->saved_cursor=0x6f0bu;
 u->saved_kind=16u;
 /* The reaction installed a different wait before returning. */
 u->wait_fn=0x51f1u;
 u->wait_cursor=0x6f14u;
 u->last_input=input;
 u->saved_wait_fn=0x51fcu;
 u->saved_wait_cursor=0x6f0eu;
 u->target_world=UINT16_MAX;
 battle_tick_world(&b,&s,0,0,0,0);
 assert(!u->stopped&&!u->saved_cursor);
 assert(u->script.frame.step.cursor==expected_cursor);
 assert((u->script.frame.flags&16u)==expected_wait);
}

static void test_extended_reaction(uint8_t flags,uint8_t reaction,uint16_t expected_cursor) {
 Battle b;
 Stats s;
 BattleUnit *u=&b.enemy[0];
 memset(&b,0,sizeof(b));
 stats_reset(&s);
 u->script.frame.flags=flags|0x48u;
 u->script.frame.step.delay=1u;
 u->script.frame.step.cursor=0x6f0eu;
 u->script.kind_flags=8u;
 u->reaction=reaction;
 u->reaction_table=0x6df5u; /* The entry sixteen bytes later points to $6F0B. */
 u->target_world=UINT16_MAX;
 battle_tick_world(&b,&s,0,0,0,0);
 assert(!u->stopped);
 assert(u->script.frame.step.cursor==expected_cursor);
}

static void test_missing_graphics_map(void){
 Battle b={0};
 Stats s;
 BattleUnit *u=&b.enemy[0];
 stats_reset(&s);
 u->script.frame.flags=0x61u;
 u->script.frame.step.delay=1;
 u->script.frame.step.cursor=0x73c9u;
 u->script.frame.position.world=320;
 u->target_world=UINT16_MAX;
 u->graphics_bank=12;
 battle_tick_world(&b,&s,340,0,0,0);
 assert(!u->stopped&&u->graphics_bank==12);
 assert(u->script.frame.step.cursor>0x73ccu);
}

static void test_camera_hold_defeat(void){
 Battle b={0};
 Stats s;
 BattleUnit *guard=&b.enemy[0];
 const uint8_t heavy_strike[]={4,40,0,0x46,0x69,0x4a,0x69};
 ActorFrame player={0};
 unsigned i,hit;
 stats_reset(&s);
 b.player_flags=0xc0u;
 assert(actor_spawn(&b,11,34,0,0));
 player.flags=0xc0u;
 player.step.vertical=20;
 for(i=0;i<300u&&!b.camera_hold;++i)
  battle_tick_world(&b,&s,220,0,0,0);
 assert(b.camera_hold&&guard->health==12&&s.hp);
 for(hit=0;hit<3;++hit){
  uint16_t x=guard->script.frame.position.world;
  uint8_t guard_left=guard->script.frame.flags&1u;
  player.flags=0xc0u|!guard_left;
  player.position.world=guard_left?x-18u:x+18u;
  battle_player_strike(&b,&s,&player,53,heavy_strike,0x6939u);
  assert(b.hits_landed==hit+1);
  for(i=0;i<160u;++i){
   x=guard->script.frame.position.world;
   battle_tick_world(&b,&s,x,0,0,0);
   if(guard->health==8u-4u*hit&&(!guard->health||(guard->script.kind_flags&8u)))break;
  }
  assert(i<160u&&!guard->stopped&&s.hp);
 }
 assert(!guard->health&&!b.camera_hold);
 puts("Three heavy contacts defeat the area 5 guard and release its script's camera hold");
}

static void test_dialogue_presentation(void){
 Battle b={0};
 Stats stats;
 BattleUnit *u=&b.enemy[0];
 stats_reset(&stats);
 b.player_flags=0xc0;
 assert(actor_spawn(&b,16,18,0,0));
 u->script.frame.step.cursor=0x6e3f; /* unsolicited NPC line */
 u->script.frame.step.delay=1;
 battle_tick_actors(&b,&stats,120,0,0,0);
 assert(b.dialogue_selector==7&&b.dialogue_passive&&b.dialogue_timer==125);

 memset(&b,0,sizeof b);
 b.player_flags=0xc0;
 stats_reset(&stats);
 assert(actor_spawn(&b,36,18,0,0));
 u->script.frame.step.cursor=0x76a4; /* food purchase reaction */
 u->script.frame.step.delay=1;
 u->saved_cursor=0x7652;
 u->reaction=4;
 battle_tick_actors(&b,&stats,120,0,0,0);
 assert(b.dialogue_selector==14&&!b.dialogue_passive&&b.dialogue_timer==125);
 assert(battle_dialogue(&b,128,0)); /* player-script override */
 assert(!b.dialogue_passive&&b.dialogue_timer==125);
 puts("Passive and interactive dialogue preserve the 125-tick scenario cooldown");
}

static void test_npc_dispatch_and_signal(void){
 Battle b={0};
 Stats stats;
 BattleUnit *u=&b.enemy[0],*recipient=&b.enemy[1];
 stats_reset(&stats);
 b.player_flags=0xc0;
 assert(actor_spawn(&b,3,20,0,0));
 assert(actor_spawn(&b,3,15,0,0));
 u->script.frame.step.cursor=0x676fu; /* original $59 */
 u->script.frame.step.delay=1;
 u->dispatch_table=0x6a67u;
 battle_tick_actors(&b,&stats,100,0,0,0);
 assert(!u->stopped&&u->script.frame.step.cursor==0x6761u);
 u->script.frame.step.cursor=0x686du; /* original $64 / selector $04 */
 u->script.frame.step.delay=1;
 recipient->script.frame.step.delay=15;
 battle_tick_actors(&b,&stats,100,0,0,0);
 assert(!u->stopped&&recipient->reaction==4&&(recipient->script.frame.flags&4u));
 assert(!(u->script.frame.flags&4u));
 puts("NPC input dispatch and sender-aware $64 signal passed");
}

int main(void){Battle b;Stats s;unsigned i;
 test_camera_hold_defeat();
 test_dialogue_presentation();
 test_npc_dispatch_and_signal();
 test_missing_graphics_map();
 test_reaction_return_wait(0,0x6f11u,0);
 test_reaction_return_wait(16u,0x6f0eu,16u);
 test_extended_reaction(0,8,0x6f11u);
 test_extended_reaction(0x80u,8,0x6f0eu);
 test_extended_reaction(0x80u,0x88u,0x6f0eu);
 stats_reset(&s);battle_reset(&b);
 for(i=0;i<60;i++)battle_tick(&b,&s,96,16,0,0);
 assert(b.hits_received>=1&&s.hp<=7);
 printf("Live enemy contact: HP 9 -> %u, %u hit(s), stop $%02x\n",s.hp,b.hits_received,b.last_stop);
 stats_reset(&s);battle_reset(&b);sword_fixture(&b,&s,16+BATTLE_WORLD_BASE);battle_tick(&b,&s,16,0,0,0);assert(b.hits_landed==0);puts("Out-of-range player strike misses");
 stats_reset(&s);battle_reset(&b);
 for(i=0;i<22;i++){if(i==1)sword_fixture(&b,&s,96+BATTLE_WORLD_BASE);battle_tick(&b,&s,96,16,0,0);}
 assert(b.hits_landed==1&&b.enemy[1].health==1);puts("Player strike: enemy HP 3 -> 1 through original reaction script");
 /* Follow the enemy's retreat before attempting the second strike. */
 {uint16_t second_x=(uint16_t)(b.enemy[1].script.frame.position.world-BATTLE_WORLD_BASE-20u);
  sword_fixture(&b,&s,second_x+BATTLE_WORLD_BASE);
  for(;i<150;i++)battle_tick(&b,&s,second_x,16,0,0);
 }
 assert(b.hits_landed==2&&b.enemy[1].health==0&&!(b.enemy[1].script.frame.flags&64u)&&s.karma[0]==0x12);
 printf("Second strike: enemy HP 1 -> 0; death script completed; karma 000002 -> 000012; stop $%02x\n",b.last_stop);
 return 0;}
