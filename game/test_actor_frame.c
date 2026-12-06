#include "actor_frame.h"
#include "reference/tools/mos6502/mos6502.h"
#include <assert.h>
#include <stdio.h>
static uint8_t ram[65536];
static uint8_t rd(void *c,uint16_t a){(void)c;return ram[a];}
static void wr(void *c,uint16_t a,uint8_t v){(void)c;ram[a]=v;}
static MosBus bus={0,rd,wr,0};
int main(void){unsigned f,d,k,j,n=0;FILE *file=fopen("reference/actor-frame.bin","rb");assert(file);assert(fread(ram+0x49d3,1,0x7a,file)==0x7a);assert(fread(ram+0x4c2e,1,0x5b,file)==0x5b);assert(fread(ram+0x4cb8,1,4,file)==4);fclose(file);
for(f=0;f<80;f++)for(d=0;d<256;d++)for(k=0;k<4;k++){
 uint8_t flags=(uint8_t)((k&1)|((k&2)?0x80:0)),slot=(uint8_t)(f&3),len=(d&1)?3:2;
 uint16_t cursor=0x67ff,world=(uint16_t)(0x180+d),camera=0x100;
 uint8_t record[3]={(uint8_t)(f|((len==3)?0x80:0)),(uint8_t)d,(uint8_t)(f+d)};
 ActorFrame a={{world,0},{0,(uint8_t)(f+d),cursor},0,(uint8_t)(d^0x55),flags};Mos6502 m={{0},0,0,0};
 ram[0x3f]=(uint8_t)cursor;ram[0x40]=(uint8_t)(cursor>>8);ram[0xa4]=(uint8_t)camera;ram[0xa5]=(uint8_t)(camera>>8);ram[0x56+slot]=(uint8_t)world;ram[0x5a+slot]=(uint8_t)(world>>8);ram[0x5e + slot]=a.step.vertical;ram[0x62+slot]=flags;ram[0x26c4+slot]=a.delta;
 for(j=0;j<len;j++)ram[cursor+j]=record[j];
 m.pc=0x49d3;m.cpu.x=slot;m.cpu.p=0x20;m.sp=0xff;
 for(j=0;j<150 && m.pc!=0x4a4d && !m.stopped;j++)mos_fallback(&m,&bus);
 assert(m.pc==0x4a4d&&!m.stopped);assert(actor_frame(&a,camera,record,len));assert(a.frame==ram[0x26c0+slot]);assert(a.delta==ram[0x26c4+slot]);assert(a.position.world==(uint16_t)(ram[0x56+slot]|(ram[0x5a+slot]<<8)));assert(a.step.vertical==ram[0x5e + slot]);assert(a.step.delay==ram[0x26c8+slot]);assert(a.step.cursor==(uint16_t)(ram[0x26cc+slot]|(ram[0x26d0+slot]<<8)));n++;
} {ActorFrame a={{0,0},{0,0,0},0,0,0};uint8_t r[]={0x51,0};assert(!actor_frame(&a,0,r,2));assert(!actor_frame(&a,0,r,1));}printf("%u ordinary actor frame comparisons passed\n",n);return 0;}
