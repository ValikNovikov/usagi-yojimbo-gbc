#include <gb/gb.h>
#include <gb/cgb.h>
#include <string.h>
#include "battle_render.h"
#include "terrain.h"
#include "area_assets.h"
#include "sprite_render.h"
#include "portrait.h"
#include "smooth.h"
#pragma bank 2
#include "world_actor_graphics.h"
#include "actor_extra_data.h"
/* Normal actors occupy tiles 60..131. A single original third-column
 * extension can use 132..143 without touching HUD tiles 144..192 or
 * dialogue portrait tiles 200..205. */
#define EXTRA_TILE_BASE 132u
static uint8_t cached[BATTLE_SLOTS],cached_color[BATTLE_SLOTS],tile_buffer[384];
static uint8_t extra_cached;
#ifdef USAGI_GBC
static uint8_t actor_resident[BATTLE_SLOTS][12];
#endif
static uint16_t prev_world[BATTLE_SLOTS];
static int16_t prev_foot[BATTLE_SLOTS];
static uint8_t prev_active[BATTLE_SLOTS],prev_type[BATTLE_SLOTS];
static int16_t unit_foot(const BattleUnit *u,uint16_t cam){return 128+(int16_t)terrain_render_y(terrain_at(u->script.frame.position.world,cam,u->script.frame.flags).height,u->script.frame.step.vertical)-163;}
void battle_render_snapshot(const Battle *b,uint16_t cam) USAGI_BANKED {
 uint8_t i;for(i=0;i<BATTLE_SLOTS;i++){const BattleUnit *u=&b->enemy[i];prev_active[i]=u->script.frame.flags&64u;prev_type[i]=u->type;prev_world[i]=u->script.frame.position.world;if(prev_active[i])prev_foot[i]=unit_foot(u,cam);}
}
static uint32_t masks[BATTLE_SLOTS],extra_mask;
void battle_render_end(void) USAGI_BANKED {uint8_t j;for(j=0;j<40u;j++)hide_sprite(j);}
void battle_render_begin(void) USAGI_BANKED {
 uint8_t i;for(i=0;i<BATTLE_SLOTS;i++){cached[i]=cached_color[i]=255u;prev_active[i]=0;}extra_cached=255u;
#ifdef USAGI_GBC
 memset(actor_resident,0,sizeof(actor_resident));
#endif
}
/* Original $4C89 allows explicit extended actors, or an active actor when
 * the extension slot is available. GBC has a separate reserved tile range
 * and its existing OAM/scanline allocator still enforces hardware limits. */
static uint8_t extension_allowed(const Battle *b,uint8_t i){
 uint8_t j;
 if(b->enemy[i].script.frame.flags&2u)return 1;
 if(!(b->enemy[i].script.frame.flags&128u))return 0;
 if(b->player_flags&2u)return 0;
 for(j=0;j<BATTLE_SLOTS;j++)if(b->enemy[j].script.frame.flags&2u)return 0;
 return !(b->enemy[BATTLE_SLOTS-1u].script.frame.flags&64u);
}
void battle_render_smooth(const Battle *b,uint16_t camera,uint16_t logic_camera,uint8_t fraction,uint16_t previous_view,uint16_t target_view) USAGI_BANKED {
 uint8_t i,key,color,extra,extra_used=0,facing,interpolate,extra_key=255u,extra_facing=0,extra_palette=0;int16_t base,foot,extra_x=0,extra_y=0;uint16_t palette[4];const BattleUnit *u;
 for(i=0;i<BATTLE_SLOTS;i++){
  u=&b->enemy[i];
  if(!(u->script.frame.flags&64u))continue;
  key=actor_graphic_key(u->graphics_bank,u->script.frame.frame,u->alternate);
  if(key==ACTOR_GRAPHIC_NONE)continue;
  base=(int16_t)(u->script.frame.position.world-camera)-16;
  interpolate=prev_active[i]&&prev_type[i]==u->type&&fraction!=255u;
  if(interpolate)base=smooth_relative(prev_world[i],u->script.frame.position.world,previous_view,target_view,fraction)-16;
  facing=u->script.frame.flags&1u;
  extra=actor_extra_index[key];
  if(extra_used||extra==255u||!extension_allowed(b,i))extra=255u;
  if(extra==255u){if(base>159||base<-32)continue;}
  else if(base>(facing?175:159)||base<(facing?-32:-48))continue;
  foot=unit_foot(u,logic_camera);
  if(interpolate)foot=prev_foot[i]+smooth_delta(foot-prev_foot[i],fraction);
  color=u->color&15u;
  if(cached_color[i]!=color){palette[0]=0;palette[1]=32767;palette[2]=actor_colors[color];palette[3]=0;set_sprite_palette(2+i,1,palette);cached_color[i]=color;}
  if(cached[i]!=key){
#ifdef USAGI_GBC
   masks[i]=area_upload_actor(key,60+i*24u,actor_resident[i]);
#else
   if(!area_graphic_read(key,tile_buffer))continue;
   masks[i]=sprite_upload(60+i*24u,12,tile_buffer);
#endif
   cached[i]=key;
  }
  sprite_emit(60+i*24u,4,3,masks[i],base,foot-48,facing,2+i);
  if(extra!=255u){extra_key=extra;extra_x=base+(facing?-16:32);extra_y=foot-48;extra_facing=facing;extra_palette=2+i;extra_used=1;}
 }
 /* Core sprites for every NPC precede optional third-column art. */
 if(extra_key!=255u){
  if(extra_cached!=extra_key){if(!area_graphic_extra_read(extra_key,tile_buffer))return;extra_mask=sprite_upload(EXTRA_TILE_BASE,6,tile_buffer);extra_cached=extra_key;}
  sprite_emit(EXTRA_TILE_BASE,2,3,extra_mask,extra_x,extra_y,extra_facing,extra_palette);
 }
}
void battle_render_world(const Battle *b,uint16_t camera,uint16_t logic_camera) USAGI_BANKED {battle_render_smooth(b,camera,logic_camera,255u,camera,camera);}
static uint8_t upload_portrait(uint8_t key,uint8_t base){
 if(key<ACTOR_GRAPHIC_NORMAL_COUNT)return portrait_upload_normal(key,base);
 if(key<ACTOR_GRAPHIC_COUNT)return portrait_upload_alt((uint8_t)(key-ACTOR_GRAPHIC_NORMAL_COUNT),base);
 return 0;
}
uint8_t battle_portrait(uint8_t bank,uint8_t frame,uint8_t base) USAGI_BANKED {
 uint8_t alt=frame&BATTLE_DIALOGUE_ALT,key,i;
 if(bank==255u)return portrait_upload_normal(33u,base); /* actual neutral Usagi portrait */
 if(bank>=sizeof(actor_map_length))return 0;
 key=actor_graphic_key(bank,frame&0x7fu,alt);
 if(upload_portrait(key,base))return 1;
 /* A speaker can be between poses. Use a nonempty frame from its own
  * map and variant, never a portrait or actor from the opposite set. */
 for(i=0;i<actor_map_length[bank];i++){
  key=actor_graphic_key(bank,i,alt);
  if(upload_portrait(key,base))return 1;
 }
 return 0;
}

uint8_t battle_avatar(uint8_t bank,uint8_t frame) USAGI_BANKED {
 uint8_t alt=frame&BATTLE_DIALOGUE_ALT,key,i;
 if(bank>=sizeof(actor_map_length))return 0;
 for(i=0;i<=actor_map_length[bank];i++){
  key=actor_graphic_key(bank,i?i-1u:frame&0x7fu,alt);
  if(key<ACTOR_GRAPHIC_NORMAL_COUNT){if(portrait_upload_avatar_normal(key))return 1;}
  else if(key<ACTOR_GRAPHIC_COUNT){if(portrait_upload_avatar_alt(key-ACTOR_GRAPHIC_NORMAL_COUNT))return 1;}
 }return 0;
}
