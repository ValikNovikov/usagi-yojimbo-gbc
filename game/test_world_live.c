#include "world.h"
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
int main(void){World w;Battle b;Stats s;uint16_t player=96;unsigned i,j;world_reset(&w,&b);stats_reset(&s);s.hp=100; /* deliberately extended HP for route stress test */
for(i=0;i<3000;i++){if(player<WORLD_PIXEL_WIDTH-2)player+=2;world_follow(&w,&b,player);if(i%30==0)sword_fixture(&b,&s,player);battle_tick_world(&b,&s,player,w.camera,0,2);for(j=0;j<3;j++)assert(!b.enemy[j].stopped);assert(s.hp);}
assert(w.next_event==10&&w.spawned==9&&w.dropped==1);assert(s.hp==96&&b.hits_received==2&&b.hits_landed==2);printf("Live route stress (100 initial HP, scripted attacks): 10 consumed, 9 spawned, 1 full-slot skip, HP %u, hits received/landed %u/%u\n",s.hp,b.hits_received,b.hits_landed);return 0;}
