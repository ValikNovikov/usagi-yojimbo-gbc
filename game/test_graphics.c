#include "reference/tools/mos6502/mos6502.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static uint8_t original[65536],ram[65536];
static uint8_t rd(void *ctx,uint16_t a){(void)ctx;return ram[a];}
static void wr(void *ctx,uint16_t a,uint8_t v){(void)ctx;ram[a]=v;}
static MosBus bus={0,rd,wr,0};
int main(int argc,char **argv){FILE *f,*g;int id;unsigned n=0,j;uint8_t expected[63];assert(argc==2);f=fopen(argv[1],"rb");assert(f);assert(fread(original,1,65536,f)==65536);fclose(f);g=fopen("reference/graphics-pieces.bin","rb");assert(g);while((id=fgetc(g))!=EOF){Mos6502 m={{0},0x4715,0xfd,0};assert(fread(expected,1,63,g)==63);memcpy(ram,original,65536);ram[0x37]=0;ram[0x3b]=0;ram[0x3c]=0x18;ram[0x3d]=0;ram[0x3e]=0x1a;ram[0x30]=0;ram[0x31]=3;ram[0x1fe]=0xff;ram[0x1ff]=0xff;m.cpu.a=(uint8_t)id;m.cpu.p=0x20;for(j=0;j<20000&&m.pc&&!m.stopped;j++)mos_fallback(&m,&bus);if(m.pc||m.stopped||memcmp(expected,ram+0x300,63)){fprintf(stderr,"piece %02x failed pc=%04x stopped=%u\n",id,m.pc,m.stopped);return 1;}n++;}fclose(g);printf("%u compressed sprite pieces matched original $4715 byte-for-byte\n",n);return 0;}
