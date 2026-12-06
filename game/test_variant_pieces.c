#include "reference/tools/mos6502/mos6502.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static uint8_t original[65536],ram[65536];
static uint8_t rd(void *ctx,uint16_t a){(void)ctx;return ram[a];}
static void wr(void *ctx,uint16_t a,uint8_t v){(void)ctx;ram[a]=v;}
static MosBus bus={0,rd,wr,0};
int main(void){
 FILE *f=fopen("reference/original-ram.bin","rb"),*g;
 unsigned count=0,alt_count=0,j;int variant,id;uint8_t expected[63];
 assert(f&&fread(original,1,sizeof original,f)==sizeof original);fclose(f);
 g=fopen("reference/actor-variant-pieces.bin","rb");assert(g);
 while((variant=fgetc(g))!=EOF){
  Mos6502 m={{0},0x4715,0xfd,0};id=fgetc(g);assert((variant==0||variant==1)&&id>=0);
  assert(fread(expected,1,63,g)==63);memcpy(ram,original,sizeof ram);
  ram[0x37]=ram[0x3b]=ram[0x3d]=0;
  ram[0x3c]=(uint8_t)(0x18+variant);ram[0x3e]=(uint8_t)(0x1a+variant);
  ram[0x30]=0;ram[0x31]=3;ram[0x1fe]=ram[0x1ff]=255;
  m.cpu.a=(uint8_t)id;m.cpu.p=0x20;
  for(j=0;j<20000&&m.pc&&!m.stopped;j++)mos_fallback(&m,&bus);
  if(m.pc||m.stopped||memcmp(expected,ram+0x300,63)){
   fprintf(stderr,"Variant %d piece %02x mismatch, PC %04x\n",variant,id,m.pc);return 1;
  }
  ++count;if(variant)++alt_count;
 }
 fclose(g);assert(count==390&&alt_count);
 printf("%u compressed pieces (%u alternate) match original $4715 byte-for-byte\n",count,alt_count);
 return 0;
}
