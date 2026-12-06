#include "encounter.h"
#include "reference/tools/mos6502/mos6502.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static uint8_t ram[65536];
static uint8_t rd(void *c,uint16_t a){(void)c;return ram[a];}
static void wr(void *c,uint16_t a,uint8_t v){(void)c;ram[a]=v;}
static MosBus bus={0,rd,wr,0};
static uint32_t rng=351;static uint8_t randbyte(void){rng=rng*1664525u+1013904223u;return rng>>24;}
int main(void){unsigned i,j,k,hits=0;FILE *f=fopen("reference/original-ram.bin","rb");assert(f);assert(fread(ram,1,65536,f)==65536);fclose(f);
 for(i=0;i<20000;i++){
 EncounterActor a[4];uint8_t operands[7]={randbyte(),randbyte(),randbyte(),0x12,0x67,0x34,0x68};uint8_t slot=i%4;uint16_t p=0x7afd;Mos6502 m={{0},0,0,0};
 for(j=0;j<4;j++){a[j].body.world=800+randbyte();a[j].body.vertical=randbyte()%64;a[j].body.flags=(randbyte()&0x81)|0x40;a[j].body.kind_flags=(randbyte()&8)|4;a[j].body.width=randbyte()%64;a[j].health=randbyte()%16;a[j].pending_damage=randbyte();a[j].reaction=randbyte();a[j].reach=randbyte()%96;
 ram[0x56 + j]=a[j].body.world;ram[0x5a + j]=a[j].body.world>>8;ram[0x5e + j]=a[j].body.vertical;ram[0x62 + j]=a[j].body.flags;ram[0x6e + j]=a[j].body.kind_flags;ram[0x271c + j]=a[j].body.width;ram[0x2714 + j]=a[j].health;ram[0x26dc + j]=a[j].pending_damage;ram[0x6a + j]=a[j].reaction;ram[0x2718 + j]=a[j].reach;}
 memcpy(ram+p,operands,7);ram[0x3f]=p;ram[0x40]=p>>8;ram[0x1fe]=0xff;ram[0x1ff]=0x7e;m.pc=0x4e2e;m.cpu.x=slot;m.cpu.y=0;m.cpu.p=0x20;m.sp=0xfd;
 for(k=0;k<1000&&m.pc!=0x7f00&&!m.stopped;k++)mos_fallback(&m,&bus);
 assert(m.pc==0x7f00);hits+=encounter_attack(a,slot,operands,&p);assert(p==(ram[0x3f]|((uint16_t)ram[0x40]<<8)));
 for(j=0;j<4;j++){assert(a[j].body.flags==ram[0x62 + j]);assert(a[j].reaction==ram[0x6a + j]);assert(a[j].pending_damage==ram[0x26dc + j]);assert(a[j].health==ram[0x2714 + j]);}
 }assert(hits);printf("20000 attack routing comparisons passed (%u contacts)\n",hits);return 0;}
