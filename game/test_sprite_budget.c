#include "sprite_render.h"
#include "portrait.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
uint8_t VBK_REG;
static uint8_t actual[40][4],expected[40][4],count[144],used;
void hide_sprite(uint8_t i){actual[i][1]=0;}
void set_sprite_tile(uint8_t i,uint8_t t){actual[i][2]=t;}
void set_sprite_prop(uint8_t i,uint8_t p){actual[i][3]=p;}
void move_sprite(uint8_t i,uint8_t x,uint8_t y){actual[i][0]=x;actual[i][1]=y;}
void set_sprite_data(uint8_t a,uint8_t n,const uint8_t *p){(void)a;(void)n;(void)p;}
void set_sprite_palette(uint8_t a,uint8_t n,const uint16_t *p){(void)a;(void)n;(void)p;}
static void reference(uint8_t base,uint8_t cols,uint8_t rows,uint32_t mask,int16_t left,int16_t top,uint8_t facing,uint8_t palette){
 unsigned j,l;int x,y,first,end;
 for(j=0;j<(unsigned)cols*rows&&used<40&&mask;j++,mask>>=1){
  if(!(mask&1))continue;
  x=left+(int)(facing?cols-1-j%cols:j%cols)*8;y=top+(int)(j/cols)*16;
  if(x< -7||x>159||y< -15||y>135)continue;
  first=y<0?0:y;end=y+16>144?144:y+16;
  for(l=(unsigned)first;l<(unsigned)end&&count[l]<10;l++){}
  if(l!=(unsigned)end)continue;
  for(l=(unsigned)first;l<(unsigned)end;l++)count[l]++;
  expected[used][0]=x+8;expected[used][1]=y+16;expected[used][2]=base+j*2;expected[used++][3]=8|palette|(facing?32:0);
 }
}
int main(void){unsigned f,i,j;srand(1);for(f=0;f<10000;f++){
 memset(count,0,sizeof count);used=0;sprite_frame_start();
 if(f&1u){reference(HUD_OBJ_TILE_BASE,3,2,63,0,0,0,5);reference(HUD_TEXT_ALT_BASE,6,1,63,24,0,0,5);sprite_hud_emit();}
 for(i=0;i<4;i++){uint8_t cols=i?4:6,base=i?60+(i-1)*24:0,face=rand()%2;uint32_t mask=(uint32_t)rand()&0x3ffffu;int16_t x=rand()%210-40,y=rand()%180-35;
 reference(base,cols,3,mask,x,y,face,i);sprite_emit(base,cols,3,mask,x,y,face,i);}

 sprite_frame_end();for(j=0;j<used;j++)assert(!memcmp(actual[j],expected[j],4));for(;j<40;j++)assert(!actual[j][1]);}
 puts("10000 randomized sprite frames match original scanline/OAM allocation");return 0;}
