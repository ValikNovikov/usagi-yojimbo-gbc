#include <gb/gb.h>
#include <gb/cgb.h>
#include "player_action_render.h"
#include "area_assets.h"
#include "sprite_render.h"
#pragma bank 2
#include "world_actor_graphics.h"
/* Action tiles use their own VRAM slot, so the ordinary pose cache stays valid. */
static uint8_t cached=255;
static uint32_t mask;
#ifdef USAGI_GBC
static uint8_t resident[12];
#else
static uint8_t buf[384];
#endif
static const uint16_t pal[4]={0,32767,21504,0};
static uint8_t load_pose(uint8_t key){
 if(key>=126u)return 0;
 if(cached!=key){
#ifdef USAGI_GBC
  mask=area_upload_actor(key,36,resident);
#else
  if(!area_graphic_read(key,buf))return 0;
  mask=sprite_upload(36,12,buf);
#endif
  if(cached==255u)set_sprite_palette(1,1,pal);
  cached=key;
 }
 return 1;
}
void player_action_render_at(const PlayerAction *p,uint16_t position,uint16_t camera,int16_t y_offset) USAGI_BANKED {
 uint8_t bank=p->graphics?22u:21u,key;
 if(p->frame.frame>=actor_map_length[bank])return;
 key=actor_maps[bank][p->frame.frame];if(!load_pose(key))return;
 sprite_emit(36,4,3,mask,(int16_t)(position-camera)-16,128+y_offset-48,p->frame.flags&1u,1);
}

void player_action_render(const PlayerAction *p,uint16_t camera,int16_t y_offset) USAGI_BANKED {player_action_render_at(p,p->frame.position.world,camera,y_offset);}

/* Presentation adapted from the NPC death routine $775F and its $77BA
 * frame table. Original graphics: 117 ghost, 23 skull, 110/123 particles.
 * No input, damage, or scrolling during this short terminal animation. */
void player_death_render(int16_t left,int16_t y_offset,uint8_t tick) USAGI_BANKED {
 uint8_t frame=player_death_frame(tick);
 int16_t top=80+y_offset;
 if(frame==255u)return;
 if(tick>=9u)top-=(tick-9u)/2u;
 if(load_pose(actor_maps[1][frame]))sprite_emit(36,4,3,mask,left,top,0,1);
}
