#include "actor_command.h"
#include "reference/tools/mos6502/mos6502.h"
#include <assert.h>
#include <stdio.h>
static uint8_t ram[65536];
static uint8_t rd(void *c,uint16_t a){(void)c;return ram[a];}
static void wr(void *c,uint16_t a,uint8_t v){(void)c;ram[a]=v;}
static uint8_t sr(void *c,uint16_t a,uint8_t *v){*v=rd(c,a);return 1;}
static MosBus bus={0,rd,wr,0};
static void w16(uint16_t a,uint16_t b,uint16_t v){ram[a]=v;ram[b]=v>>8;}
static uint16_t r16(uint16_t a,uint16_t b){return ram[a]|((uint16_t)ram[b]<<8);}
int main(void){unsigned k,i,j,n=0;uint8_t cmds[]={0x50,0x51,0x54,0x55,0x58,0x5a,0x5b,0x5d,0x61,0x62};FILE *f=fopen("reference/actor-command.bin","rb");assert(f);assert(fread(ram+0x4c2e,1,0xa2b,f)==0xa2b);fclose(f);
for(k=0;k<sizeof(cmds);k++)for(i=0;i<1024;i++){
 uint8_t op=cmds[k],slot=1,a=(uint8_t)i,b=(uint8_t)(i*13),c=(uint8_t)(i>>2),flags=(uint8_t)(0x40|(i&1));uint16_t p=0x67ff,world=(uint16_t)(i*91),player=(uint16_t)(i*53);ActorScript s={{{world,0},{0,20,p},0,0,flags},0x7234,(uint8_t)(i>>5),0x21,8,(uint8_t)(i*7)};Mos6502 m={{0},0,0,0};
 if(op==0x5a){static const uint8_t v[]={0,1,0xfc,0xfe,0xff,0x80};a=v[i%6];if(a==0x80)continue;}
 if(op==0x62)a=i&3;
 ram[p]=op;ram[(uint16_t)(p+1)]=a;ram[(uint16_t)(p+2)]=b;ram[(uint16_t)(p+3)]=c;
 w16(0x3f,0x40,p+1);w16(0x26f4+slot,0x26f8+slot,s.return_cursor);ram[0x26e0+slot]=s.repeat;ram[0x2718+slot]=s.field_2718;ram[0x6e +slot]=s.kind_flags;ram[0x62+slot]=flags;ram[0x2720+slot]=s.facing_adjust;ram[0x43]=slot;w16(0x56+slot,0x5a+slot,world);w16(0x56,0x5a,player);ram[0x26c4]=(uint8_t)i;ram[0xd012]=0xff;w16(0xa4,0xa5,0);ram[0x1fe]=0xff;ram[0x1ff]=0x7e;
 m.pc=r16(0x5139+op-0x50,0x5167+op-0x50);m.cpu.x=slot;m.cpu.y=0;m.cpu.p=0x20;m.sp=0xfd;
 for(j=0;j<300&&m.pc!=0x7f00&&!m.stopped;j++)mos_fallback(&m,&bus);
 assert(m.pc==0x7f00);assert(actor_command(&s,0,player,(uint8_t)i,sr,0));
 assert(s.frame.step.cursor==r16(0x3f,0x40));assert(s.return_cursor==r16(0x26f4+slot,0x26f8+slot));assert(s.repeat==ram[0x26e0+slot]);assert(s.field_2718==ram[0x2718+slot]);assert(s.kind_flags==ram[0x6e +slot]);assert(s.frame.flags==ram[0x62+slot]);assert(s.frame.position.world==r16(0x56+slot,0x5a+slot));n++;
}printf("%u original command comparisons passed\n",n);return 0;}
