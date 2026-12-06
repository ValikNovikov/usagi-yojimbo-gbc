#include <assert.h>
#include <stdio.h>
#include "battle.h"
#include "reference/tools/mos6502/mos6502.h"
static uint8_t ram[65536];
static uint8_t rd(void *ctx,uint16_t a){(void)ctx;return ram[a];}
static void wr(void *ctx,uint16_t a,uint8_t v){(void)ctx;ram[a]=v;}
int main(void){FILE *f=fopen("reference/original-ram.bin","rb");MosBus bus={0,rd,wr,0};unsigned current,previous,k,i;uint8_t keys[]={33,34,35,36,255};Battle b={0};assert(f&&fread(ram,1,65536,f)==65536);fclose(f);
 for(current=33;current<=36;current++)for(previous=33;previous<=36;previous++)for(k=0;k<5;k++){
 Mos6502 m={{0},0x4ea5,0xfd,0};m.cpu.p=0x20;m.cpu.y=0;ram[0x3f]=0;ram[0x40]=0x80;ram[0x8000]=keys[k];ram[0x4ec9]=current;ram[0x4eca]=previous;
 for(i=0;i<30&&m.pc!=0x45b0&&!m.stopped;i++)mos_fallback(&m,&bus);
 assert(m.pc==0x45b0);b.hud_portrait=current;b.hud_previous=previous;battle_portrait_command(&b,keys[k]);assert(b.hud_portrait==ram[0x4ec9]&&b.hud_previous==ram[0x4eca]);}
 for(current=33;current<=36;current++)for(previous=33;previous<=36;previous++){b.hud_portrait=current;b.hud_previous=previous;b.dialogue_timer=0;assert(battle_dialogue(&b,0,0));assert(b.hud_portrait==current&&b.hud_previous==previous);}
 puts("V17 mood: 80 original $4EA5 state transitions matched");return 0;}
