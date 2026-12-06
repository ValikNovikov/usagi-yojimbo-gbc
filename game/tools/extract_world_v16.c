/* Replay original C64 area generator from supplied VICE RAM. Host tool only. */
#include "../reference/tools/mos6502/mos6502.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
static uint8_t original[65536],ram[65536];
static uint8_t rd(void*c,uint16_t a){(void)c;return ram[a];}
static void wr(void*c,uint16_t a,uint8_t v){(void)c;ram[a]=v;}
static MosBus bus={0,rd,wr,0};
static unsigned word(unsigned a){return ram[a]|ram[a+1]<<8;}
static void record(FILE *f){
 /* $584F has just written the column; $5AC0 has not run yet. The
    original 21 visible source rows begin at scratch offset 2. */
 assert(fwrite(ram+0x58e3,1,21,f)==21);
 assert(fwrite(ram+0x58fc,1,21,f)==21);
 assert(fputc(ram[0xa6],f)!=EOF);assert(fputc(ram[0xa7],f)!=EOF);
}
static unsigned call(Mos6502 *m,uint16_t addr,FILE *f){
 unsigned j,n=0;m->pc=addr;m->sp=0xfd;m->stopped=0;
 ram[0x1fe]=255;ram[0x1ff]=0x7e;
 for(j=0;j<3000000u&&m->pc!=0x7f00&&!m->stopped;j++){
  if(m->pc==0x5987){record(f);++n;}
  mos_fallback(m,&bus);
 }
 assert(m->pc==0x7f00&&!m->stopped);return n;
}
int main(int argc,char **argv){
 unsigned id,total=0;char path[1024];FILE *f;
 if(argc!=3){fprintf(stderr,"usage: %s VICE-RAM output-dir\n",argv[0]);return 1;}
 f=fopen(argv[1],"rb");assert(f&&fread(original,1,65536,f)==65536&&fgetc(f)==EOF);fclose(f);
 for(id=0;id<18;id++){
  Mos6502 m={{0},0,0,0};unsigned n,config,start,end;
  memcpy(ram,original,65536);config=ram[0x78e5+id]|ram[0x78f7+id]<<8;start=word(config+20);end=word(config+22);
  assert(snprintf(path,sizeof(path),"%s/%u.bin",argv[2],id)>0);f=fopen(path,"wb");assert(f);
  m.cpu.a=(uint8_t)id;m.cpu.p=0x20;n=call(&m,0x5b05,f);assert(n==40&&word(0xa8)==start+40&&word(0xaa)==end);
  while(word(0xa8)<end){unsigned before=word(0xa8);n+=call(&m,0x5976,f);assert(word(0xa8)==before+1);}
  assert(n==end-start);assert(fwrite(ram+0x3000,1,2048,f)==2048);assert(!fclose(f));total+=n;
  printf("Area %02u: %u generated columns; charset $3000 captured\n",id,n);
 }
 printf("%u total columns from original $5B05/$5976\n",total);return 0;
}
