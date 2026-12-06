#include "game_random.h"
#include "reference/tools/mos6502/mos6502.h"
#include <assert.h>
#include <stdio.h>
static uint8_t ram[65536];
static uint8_t rd(void *c,uint16_t a){(void)c;return ram[a];}
static void wr(void *c,uint16_t a,uint8_t v){(void)c;ram[a]=v;}
static MosBus bus={0,rd,wr,0};
int main(void){uint32_t i;unsigned j;FILE *f=fopen("reference/original-ram.bin","rb");assert(f);assert(fread(ram,1,65536,f)==65536);fclose(f);
 for(i=0;i<65536;i++){GameRandom r={(uint8_t)i,(uint8_t)(i>>8),(uint8_t)(i*13u+(i>>8))};Mos6502 m={{0},0,0,0};uint8_t expected;ram[0x3a15]=r.high;ram[0x3a16]=r.low;ram[0xc1]=r.extra;ram[0x1fe]=0xff;ram[0x1ff]=0x7e;m.pc=0x3a03;m.sp=0xfd;m.cpu.p=0x20;for(j=0;j<32&&m.pc!=0x7f00&&!m.stopped;j++)mos_fallback(&m,&bus);assert(m.pc==0x7f00);expected=game_random(&r);assert(expected==m.cpu.a&&r.high==ram[0x3a15]&&r.low==ram[0x3a16]&&r.extra==ram[0xc1]);}
 puts("65536 original random generator comparisons passed");return 0;}
