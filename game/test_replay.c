#include <assert.h>
#include <stdio.h>
#include "replay_data.h"
static void check(const uint8_t (*rows)[18], unsigned n){unsigned i,j; for(i=0;i<n;i++){ for(j=0;j<3;j++){const uint8_t *p=rows[i]+6+4*j; assert(p[0]==255 || p[0]<REPLAY_FRAME_COUNT); } }}
int main(void){check(replay_damage,REPLAY_DAMAGE_COUNT);check(replay_npc,REPLAY_NPC_COUNT);assert(replay_damage[0][0]==9);assert(replay_damage[REPLAY_DAMAGE_COUNT-1][0]==5);assert(replay_npc[0][1]==3);assert(replay_npc[REPLAY_NPC_COUNT-1][1]==2);assert(replay_npc[0][2]==2);assert(replay_npc[REPLAY_NPC_COUNT-1][2]==0x12);printf("%u replay rows validated; %u graphic frames\n",REPLAY_DAMAGE_COUNT+REPLAY_NPC_COUNT,REPLAY_FRAME_COUNT);return 0;}
