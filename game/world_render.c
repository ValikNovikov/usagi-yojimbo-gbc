#include <gb/gb.h>
#include <gb/cgb.h>
#include "world_render.h"
#include "area_assets.h"
#include "portrait.h"
#include "hud_raster.h"
#pragma bank 1
#define LEFT_GUARD_COLUMNS 5u
static uint16_t first_column;

static uint16_t ring_start(uint16_t camera){
 uint16_t column=camera/8u;
 return column>LEFT_GUARD_COLUMNS?column-LEFT_GUARD_COLUMNS:0u;
}

static void write_column(uint16_t column){
 uint8_t data[34],slot=(uint8_t)(column&31u);
 area_read_column(area_current(),column,data);
 VBK_REG=0;
#ifdef USAGI_GBC
 CRITICAL {set_bkg_tiles(slot,0,1,17,data);}
#else
 set_bkg_tiles(slot,0,1,17,data);
#endif
 VBK_REG=1;
#ifdef USAGI_GBC
 CRITICAL {set_bkg_tiles(slot,0,1,17,data+17);}
#else
 set_bkg_tiles(slot,0,1,17,data+17);
#endif
 VBK_REG=0;
}

static void stream_column(uint16_t column,uint8_t *blanked){
#ifdef USAGI_GBC
 /* Normal scrolling only replaces guard slots. A discontinuous camera
  * change may need a slot still visible at the committed SCX. Park the
  * LCD for that refill and let the scene publish OAM and SCX before ON. */
 if((LCDC_REG&0x80u)&&
    (((uint8_t)column-(SCX_REG>>3))&31u)<(20u+!!(SCX_REG&7u))){
  DISPLAY_OFF;
  *blanked=1;
 }
#else
 (void)blanked;
#endif
 write_column(column);
}
void world_render_init(uint16_t camera) USAGI_BANKED {uint8_t i,id=area_current();union {uint8_t tiles[64];uint16_t palette[32];} data;const AreaMeta *a=area_meta(id);
 LCDC_REG&=(uint8_t)~0x18u;VBK_REG=0;
 /* Groups of four cannot cross the reserved HUD tile range at ID 128. */
 for(i=0;i<a->tile_count;i+=4u){
  uint8_t count=a->tile_count-i;
  if(count>4u)count=4u;
  if(area_read(id,(uint16_t)i*16u,data.tiles,count*16u))set_bkg_data(i<128u?i:(uint8_t)(i+16u),count,data.tiles);
 }
 area_read(id,a->palette_offset,(uint8_t*)data.palette,64);
#ifdef USAGI_MUTED_PALETTE
 {uint8_t j;for(j=0;j<32u;j++){uint16_t c=data.palette[j];uint8_t r=c&31u,g=(c>>5)&31u,b=(c>>10)&31u;/* Reduce saturation on OLED; preserve relative colors. */if(g>r+8u&&g>b+8u){g=(uint8_t)(g*3u/4u);r=(uint8_t)((r+g)/2u);b=(uint8_t)((b+g)/3u);}if(b>r+8u&&b>g+8u){r=(uint8_t)((r+b)/3u);g=(uint8_t)((g+b)/3u);}data.palette[j]=(uint16_t)(r|((uint16_t)g<<5)|((uint16_t)b<<10));}}
#endif
 set_bkg_palette(0,8,data.palette);
 /* OBJ indices are transparent, dark blue, black and white. */
 {static const uint16_t palette[]={0,(20u << 10) | (7u << 5) | 6u,0,0x7fffu};
  set_sprite_palette(HUD_OBJ_PALETTE,1,palette);
 }
 first_column=ring_start(camera);for(i=0;i<32;i++)write_column(first_column+i);move_bkg((uint8_t)camera,0);
}
uint8_t world_render_tick(uint16_t camera) USAGI_BANKED {
 uint16_t col=ring_start(camera);
 uint8_t blanked=0;
#ifdef USAGI_GBC
 if(col!=first_column)hud_frame_pending=0;
#endif
 /* A discontinuity (e.g. debugger/replay seek) needs at most one complete
    ring refill, not a write for every skipped column. Normal scrolling
    still uploads only newly exposed columns. */
 if((col>=first_column&&(uint16_t)(col-first_column)>=32u)||(col<first_column&&(uint16_t)(first_column-col)>=32u)){
  uint8_t i;first_column=col;for(i=0;i<32u;++i)stream_column(first_column+i,&blanked);
 }else{
  while(first_column<col){++first_column;stream_column(first_column+31u,&blanked);}
  while(first_column>col){--first_column;stream_column(first_column,&blanked);}
 }
#ifndef USAGI_GBC
 if(SCX_REG!=(uint8_t)camera)SCX_REG=(uint8_t)camera;
#endif
 return blanked;
}
