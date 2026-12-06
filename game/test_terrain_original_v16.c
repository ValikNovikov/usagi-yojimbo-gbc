#include "terrain.h"
#include "area_assets.h"
#include "reference/tools/mos6502/mos6502.h"
#include <assert.h>
#include <stdio.h>
static uint8_t ram[65536];
static uint8_t rd(void *c,uint16_t a){(void)c;return ram[a];}
static void wr(void *c,uint16_t a,uint8_t v){(void)c;ram[a]=v;}
static MosBus bus={0,rd,wr,0};
static void run(Mos6502 *m,uint16_t start,uint16_t end){unsigned j;m->pc=start;m->sp=0xfd;ram[0x1fe]=255;ram[0x1ff]=0x7e;for(j=0;j<1000&&m->pc!=end&&!m->stopped;j++)mos_fallback(m,&bus);assert(m->pc==end&&!m->stopped);}
int main(void){unsigned d,f,h,y,n=0;FILE *fp=fopen("reference/vice-initial.ram","rb");assert(fp&&fread(ram,1,65536,fp)==65536);fclose(fp);
 for(d=0;d<65536u;d++)for(f=0;f<2;f++){
  Mos6502 m={{0},0,0,0};uint16_t cam=0x1234,world=(uint16_t)(cam+d);ram[0xa4]=(uint8_t)cam;ram[0xa5]=cam>>8;ram[0x56]=(uint8_t)world;ram[0x5a]=world>>8;ram[0x62]=f;m.cpu.x=0;m.cpu.p=0x20;run(&m,0x4bea,0x7f00);assert(m.cpu.a==terrain_local_column(world,cam,f));n++;
 }
 printf("%u original terrain column comparisons passed\n",n);n=0;
 for(h=0;h<256;h++)for(y=0;y<256;y++){
  Mos6502 m={{0},0,0,0};ram[0x5e]=y;ram[0x5913]=h;m.cpu.x=0;m.cpu.p=0x20;ram[6]=0;run(&m,0x4ada,0x4aed);assert(ram[0x48]==terrain_render_y(h,y));n++;
 }
 printf("%u original terrain render-height comparisons passed\n",n);
 fp=fopen("reference/generated-world-v16/1.bin","rb");assert(fp);for(d=0;d<453;d++){assert(!fseek(fp,(long)d*44+42,SEEK_SET));int height=fgetc(fp),reaction=fgetc(fp);Terrain t=terrain_at(d*8u,d*8u,0);assert(height==t.height&&reaction==t.reaction);assert(terrain_reaction(t,20,0xc0)==t.reaction);assert(!terrain_reaction(t,22,0xc0));assert(!terrain_reaction(t,20,0x40));}fclose(fp);puts("453 replay-generated original terrain records matched");
 {unsigned c,checks=0;uint8_t raw[2],neighbor[2];
 for(c=1;c<452;c++){
  area_read_terrain(area_current(),c,raw);
  if(raw[1]==11u||raw[1]==13u)continue;
  area_read_terrain(area_current(),c-1u,neighbor);
  if(neighbor[1]!=11u&&neighbor[1]!=13u)area_read_terrain(area_current(),c+1u,neighbor);
  if(neighbor[1]==11u||neighbor[1]==13u){
   assert(terrain_near_route(c*8u,c*8u,0,20,0xc0)==neighbor[1]);
   assert(!terrain_near_route(c*8u,c*8u,0,22,0xc0));
   assert(!terrain_near_route(c*8u,c*8u,0,20,0x40));checks++;
  }
 }
 assert(checks);printf("%u route assistance positions checked\n",checks);}
 return 0;}
