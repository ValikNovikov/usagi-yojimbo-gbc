#include "actor_step.h"
#include "reference/tools/mos6502/mos6502.h"
#include <assert.h>
#include <stdio.h>
static uint8_t ram[65536];
static uint8_t rd(void *ctx,uint16_t a){(void)ctx;return ram[a];}
static void wr(void *ctx,uint16_t a,uint8_t v){(void)ctx;ram[a]=v;}
static MosBus bus={0,rd,wr,0};
int main(void){unsigned p,v,n=0;FILE *f=fopen("reference/actor-step.bin","rb");assert(f);assert(fread(ram+0x4a10,1,0x3d,f)==0x3d);assert(fread(ram+0x4cb8,1,4,f)==4);fclose(f);
for(p=0;p<256;p++)for(v=0;v<256;v++){
 Mos6502 m={{0},0,0,0};unsigned j;uint8_t slot=(uint8_t)(v&3);ActorStep s={0,(uint8_t)v,(uint16_t)(0x67ffu-(p&1u))};
 ram[0x5e + slot]=(uint8_t)v;ram[0x3f]=(uint8_t)s.cursor;ram[0x40]=(uint8_t)(s.cursor>>8);
 m.pc=0x4a10;m.cpu.a=(uint8_t)p;m.cpu.x=slot;m.cpu.p=(uint8_t)(0x20|(v&1));
 for(j=0;j<64 && m.pc!=0x4a4d && !m.stopped;j++)mos_fallback(&m,&bus);
 assert(m.pc==0x4a4d && !m.stopped);actor_step(&s,(uint8_t)p);
 assert(s.delay==ram[0x26c8+slot]);assert(s.vertical==ram[0x5e + slot]);assert((uint8_t)s.cursor==ram[0x26cc+slot]);assert((uint8_t)(s.cursor>>8)==ram[0x26d0+slot]);n++;
}printf("%u packed actor step comparisons passed\n",n);return 0;}
