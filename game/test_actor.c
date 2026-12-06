#include "actor.h"
#include <assert.h>
#include <stdio.h>
int main(void) {
 ActorPosition p={0x60,0}; actor_move(&p,0,2,1); assert(p.world==0x62 && p.relative==0x62);
 p.world=0x100; actor_move(&p,0,-2,1); assert(p.world==0xfe);
 p.world=0xff; actor_move(&p,0,2,1); assert(p.world==0x101);
 p.world=100; actor_move(&p,100,-2,1); assert(p.world==100 && p.relative==254);
 p.world=0x140; actor_move(&p,0,2,1); assert(p.world==0x141 && p.relative==0x42);
 p.world=0x1ff; actor_move(&p,0,2,1); assert(p.world==0x141);
 p.world=100; actor_move(&p,100,-2,0); assert(p.world==98);
 puts("actor coordinate tests passed"); return 0;
}
