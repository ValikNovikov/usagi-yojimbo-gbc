#include "dialogue.h"
#include "reference/tools/mos6502/mos6502.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static uint8_t ram[65536];
static uint8_t rd(void*c,uint16_t a){(void)c;return ram[a];}
static void wr(void*c,uint16_t a,uint8_t v){(void)c;ram[a]=v;}
static MosBus bus={0,rd,wr,0};
static Mos6502 run(uint16_t pc,uint8_t a){Mos6502 m={{0},0,0,0};unsigned k;m.pc=pc;m.cpu.a=a;m.cpu.p=0x20;m.sp=0xfd;ram[0x1fe]=0xff;ram[0x1ff]=0x7e;for(k=0;k<10000&&m.pc!=0x7f00&&!m.stopped;k++)mos_fallback(&m,&bus);assert(m.pc==0x7f00);return m;}
int main(void){unsigned s,alt,count=0,a,b,f;FILE *fp=fopen("reference/original-ram.bin","rb");assert(fp&&fread(ram,1,65536,fp)==65536);fclose(fp);
for(alt=0;alt<2;alt++){ram[0x3a03]=0xa9;ram[0x3a04]=alt;ram[0x3a05]=0x60;for(s=0;s<42;s++){Dialogue d={0,0};char word[16];unsigned n,p;assert(dialogue_begin(&d,s));run(0x6118,s);do{Mos6502 m=run(0x6124,0);n=dialogue_next(&d,alt,word);p=ram[0xe5]|((unsigned)ram[0xe6]<<8);assert(n==m.cpu.a);if(n){assert(!memcmp(word,ram+p,n));count++;}}while(n);}}
for(a=0;a<32;a++)for(b=0;b<32;b++)for(f=0;f<2;f++){ram[0xc2]=1;ram[0xdc01]=(uint8_t)~a;ram[0xdc00]=(uint8_t)~b;ram[0x62]=f;ram[0xdc]=0;run(0x5195,0);assert(ram[0x44]==player_normalize((uint8_t)~a,(uint8_t)~b,f));}
printf("%u dialogue words and 2048 input cases matched original routines\n",count);return 0;}
