#include "battle_render.h"
#include "actor_spawn.h"
#include "area_assets.h"
#include "sprite_render.h"
#include "portrait.h"
#include "hud_mood_scaled.h"
#include "actor_extra_data.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
uint8_t VBK_REG,hud_portrait_base=206u;
static uint8_t uploaded[256][32],portrait[96],hud_portrait[96],obj_portrait[256][16];
static unsigned uploads,emits,portrait_writes,extra_emits,hud_writes;
static int16_t extra_x,last_actor_x;
void hide_sprite(uint8_t i){(void)i;}
void set_sprite_palette(uint8_t a,uint8_t n,const uint16_t *p){assert(a>=2&&a<=4&&n==1&&p);}
uint32_t sprite_upload(uint8_t base,uint8_t cells,const uint8_t *data){
 uint8_t i,j;uint32_t mask=0;assert((base==60||base==84||base==108||base==132)&&base+cells*2<=144);
 for(i=0;i<cells;i++){
  memcpy(uploaded[base+i*2],data+i*32,32);
  for(j=0;j<32;j++)if(data[i*32+j]){mask|=(uint32_t)1u<<i;break;}
 }
 ++uploads;return mask;
}
void sprite_emit(uint8_t base,uint8_t cols,uint8_t rows,uint32_t mask,int16_t left,int16_t top,uint8_t facing,uint8_t palette){
 (void)mask;(void)top;(void)facing;assert(rows==3&&palette>=2&&palette<=4);
 if(base==132){assert(cols==2);++extra_emits;extra_x=left;}
 else {assert(cols==4&&base>=60&&base<=108);last_actor_x=left;}
 ++emits;
}
void set_bkg_data(uint8_t base,uint8_t count,const uint8_t *data){
 if(base>=HUD_PORTRAIT_TILE_BASE&&base<HUD_PORTRAIT_TILE_BASE+6u){assert(VBK_REG==1&&count==1);memcpy(hud_portrait+(base-HUD_PORTRAIT_TILE_BASE)*16,data,16);++hud_writes;return;}
 assert(VBK_REG==0&&base>=PORTRAIT_TILE_BASE&&base<PORTRAIT_TILE_BASE+PORTRAIT_TILE_COUNT&&count==1);
 memcpy(portrait+(base-PORTRAIT_TILE_BASE)*16,data,16);++portrait_writes;
}
void set_sprite_data(uint8_t base,uint8_t n,const uint8_t *p){assert(VBK_REG==1&&(base>=206&&base<230)&&n==1);memcpy(obj_portrait[base],p,16);}
static void expect_sprite(uint8_t base,uint8_t key){uint8_t expected[384],i;assert(area_graphic_read(key,expected));for(i=0;i<12;i++)assert(!memcmp(expected+i*32,uploaded[base+i*2],32));}
static void expect_portrait(uint8_t bank,uint8_t frame,uint8_t key){uint8_t expected[96];
 portrait_writes=0;assert(key<126?portrait_upload_normal(key,PORTRAIT_TILE_BASE):portrait_upload_alt((uint8_t)(key-126),PORTRAIT_TILE_BASE));assert(portrait_writes==6);memcpy(expected,portrait,sizeof expected);
 portrait_writes=0;assert(battle_portrait(bank,frame,PORTRAIT_TILE_BASE)&&portrait_writes==6&&!VBK_REG);assert(!memcmp(expected,portrait,sizeof expected));
}
int main(void){
 Battle b={0};BattleUnit *u=&b.enemy[0];uint8_t raw[384],alt[384],i,k;unsigned normal_count=0,alt_count=0;
 area_select(1);
 /* First-area lizard type 39 uses alternate sprite table, map 5. */
 assert(actor_spawn(&b,39,10,0,0)==1&&u->alternate&&u->graphics_bank==5);
 battle_render_begin();battle_render_world(&b,0,0);assert(uploads==1&&emits==1);expect_sprite(60,135);
 battle_render_world(&b,0,0);assert(uploads==1); /* Cache hit. */
 {int16_t x=last_actor_x;battle_render_snapshot(&b,0);u->script.frame.position.world+=16;battle_render_smooth(&b,0,0,128,0,0);assert(last_actor_x==x+8);u->script.frame.position.world-=16;}
 u->alternate=0;battle_render_world(&b,0,0);assert(uploads==2);expect_sprite(60,9);
 u->alternate=1;battle_render_world(&b,0,0);assert(uploads==3);expect_sprite(60,135);
 expect_portrait(5,BATTLE_DIALOGUE_ALT,135);
 /* Type 32 (map 14) previously used a normal Usagi HUD portrait as its walking frame. */
 memset(&b,0,sizeof b);assert(actor_spawn(&b,32,10,0,0)==1&&u->alternate&&u->graphics_bank==14);
 battle_render_begin();battle_render_world(&b,0,0);expect_sprite(60,161);
 assert(area_graphic_read(35,raw)&&area_graphic_read(161,alt)&&memcmp(raw,alt,sizeof raw));
 expect_portrait(14,BATTLE_DIALOGUE_ALT,161);expect_portrait(255,0,33);
 /* Explicit third-column flag; nonoverlapping VRAM, mirrored extension. */
 memset(&b,0,sizeof b);assert(actor_spawn(&b,10,10,0,0)==1&&u->alternate&&u->graphics_bank==8);
 u->script.frame.flags|=2u;extra_emits=0;battle_render_begin();battle_render_world(&b,0,0);
 assert(extra_emits==1&&extra_x==96);k=actor_extra_index[156];assert(k!=255&&area_graphic_extra_read(k,raw));
 for(i=0;i<6;i++)assert(!memcmp(raw+i*32,uploaded[132+i*2],32));
 u->script.frame.flags|=1u;battle_render_world(&b,0,0);assert(extra_emits==2&&extra_x==48);
 for(k=0;k<ACTOR_GRAPHIC_COUNT;k++){
  assert(area_graphic_read(k,raw));portrait_writes=0;
  if(k<126){if(portrait_upload_normal(k,PORTRAIT_TILE_BASE)){++normal_count;assert(portrait_writes==6);}}
  else if(portrait_upload_alt((uint8_t)(k-126),PORTRAIT_TILE_BASE)){++alt_count;assert(portrait_writes==6);}
  assert(!VBK_REG);
 }
 assert(!area_graphic_read(207,raw)&&!area_graphic_extra_read(ACTOR_EXTRA_COUNT,raw));
 assert(!portrait_upload_normal(126,PORTRAIT_TILE_BASE)&&!portrait_upload_alt(81,PORTRAIT_TILE_BASE));
 assert(normal_count+alt_count==193);
 portrait_prepare_hud();
 for(k=33;k<=36;k++){
  assert(portrait_upload_normal(k,PORTRAIT_TILE_BASE));hud_writes=0;assert(portrait_upload_hud(k)&&hud_writes==6&&!memcmp(hud_portrait,portrait,96));
  assert(portrait_upload_hud_sprite(k));
  {unsigned j;for(j=0;j<12;j++)assert(!memcmp(obj_portrait[hud_portrait_base+j],hud_mood_scaled[k-33u]+j*16,16));}
  assert(portrait_upload_normal(0,PORTRAIT_TILE_BASE));assert(memcmp(hud_portrait,portrait,96));
 }
 assert(!portrait_upload_hud(32)&&!portrait_upload_hud(37));
 puts("Four original mood portraits uploaded to isolated HUD VRAM without dialogue collision");
 printf("207 graphics keys, lizard, variant-aware NPC cache and speaker portraits, %u+%u portraits, third-column VRAM reservation and mirroring passed\n",normal_count,alt_count);
 return 0;
}
