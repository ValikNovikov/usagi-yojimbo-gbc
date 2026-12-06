#include "battle.h"
#include "reference/tools/mos6502/mos6502.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static uint8_t original[65536],ram[65536];
static uint8_t rd(void *c,uint16_t a){(void)c;return ram[a];}
static void wr(void *c,uint16_t a,uint8_t v){(void)c;ram[a]=v;}
static MosBus bus={0,rd,wr,0};
int main(int argc,char **argv){FILE *fp=fopen(argc>1?argv[1]:"reference/world-initial.ram","rb");unsigned f,g,k,d,n=0,i,j;assert(fp&&fread(original,1,65536,fp)==65536);fclose(fp);
 for(f=0;f<2;f++)for(g=0;g<2;g++)for(k=0;k<4;k++)for(d=0;d<512;d++){
  Battle b;Stats s;Mos6502 m={{0},0x4f1e,0xfd,0};uint16_t pos=600;memset(&b,0,sizeof(b));stats_reset(&s);b.player_flags=0xc0;
  memcpy(ram,original,65536);ram[0x43]=0;ram[0x62]=0xc0|f;ram[0x56]=(uint8_t)pos;ram[0x5a]=pos>>8;ram[0x271c]=35;ram[0x3f]=0;ram[0x40]=2;ram[0x200]=3;ram[0x1fe]=255;ram[0x1ff]=0x7e;m.cpu.p=0x20;
  for(i=0;i<3;i++){BattleUnit *u=&b.enemy[i];uint16_t x=(uint16_t)(pos+d-256u+i*13u);uint8_t slot=(uint8_t)(i+1u);u->script.frame.position.world=x;u->script.frame.flags=(k&1?64u:0u)|g;u->script.kind_flags=k&2?4u:8u;u->width=30;u->reaction=1;ram[0x56+slot]=(uint8_t)x;ram[0x5a+slot]=x>>8;ram[0x62+slot]=u->script.frame.flags;ram[0x6e + slot]=u->script.kind_flags;ram[0x271c+slot]=30;ram[0x6a+slot]=1;}
  for(j=0;j<2000&&m.pc!=0x7f00&&!m.stopped;j++)mos_fallback(&m,&bus);
  assert(m.pc==0x7f00&&!m.stopped);
  battle_bow(&b,&s,pos,f,3);
  for(i=0;i<3;i++){assert(b.enemy[i].reaction==ram[0x6b+i]);assert(b.enemy[i].script.frame.flags==ram[0x63+i]);}n++;
 }
 printf("%u original $4F1E bow reaction cases passed\n",n);return 0;}
