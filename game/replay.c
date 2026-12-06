#include <gb/gb.h>
#include <gb/cgb.h>
#include "replay.h"
#include "replay_data.h"
static uint8_t kind, cached[3];
static uint16_t cursor;
/* VIC actor compositions are scaled 2:1 in both dimensions to fit the
 * GBC viewport. Palette mapping and Y origin are adaptations. */
static const uint16_t palettes[]={0,32767,RGB(0,0,21),0, 0,32767,RGB(0,17,31),0, 0,32767,RGB(12,8,0),0, 0,32767,RGB(27,17,10),0};
void replay_end(void){uint8_t i;for(i=0;i<40;i++)hide_sprite(i);}
void replay_begin(uint8_t k){uint8_t i;kind=k;cursor=0;replay_end();for(i=0;i<3;i++)cached[i]=255;set_sprite_palette(1,4,palettes);move_bkg(0,0);}
uint8_t replay_tick(Stats *s){
 const uint8_t *row,*p;uint8_t i,j,frame,flags,pal,col,idx;int16_t x,y;
 uint16_t count=kind?REPLAY_NPC_COUNT:REPLAY_DAMAGE_COUNT;
 if(cursor>=count)return 0;
 row=kind?replay_npc[cursor]:replay_damage[cursor];++cursor;
 s->hp=row[0];s->ryo=row[1];s->karma[0]=row[2];s->karma[1]=row[3];s->karma[2]=row[4];s->payment_gate=row[5];
 for(i=0;i<3;i++){
  p=row+6+4*i;frame=p[0];flags=p[3];
  if(frame==255){for(j=0;j<6;j++)hide_sprite(i*6+j);continue;}
  if(cached[i]!=frame){VBK_REG=0;set_sprite_data(64+i*12,12,replay_tiles[frame]);cached[i]=frame;}
  pal=(flags>>1)==6?1:((flags>>1)==14?2:((flags>>1)==9?3:4));
  for(j=0;j<6;j++){
   idx=i*6+j;col=j%3;if(flags&1)col=2-col;
   x=(int16_t)p[1]-24-12+8*col;y=(int16_t)p[2]-32+16*(j/3);
   if(x < -7 || x>159 || y < -15 || y>135){hide_sprite(idx);continue;}
   set_sprite_tile(idx,64+i*12+j*2);set_sprite_prop(idx,pal|((flags&1)?S_FLIPX:0));move_sprite(idx,(uint8_t)(x+8),(uint8_t)(y+16));
  }
 }
 return 1;
}
