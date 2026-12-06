#include <gb/gb.h>
#include <gb/cgb.h>
#include <string.h>
#include "hud.h"
#include "hud_data.h"
#include "hud_raster.h"
#include "portrait.h"
#include "battle_render.h"
static uint8_t avatar_slot=255u,avatar_bank=255u,avatar_alt,avatar_ok;
static const uint8_t heart_tile[16]={0,255,102,255,255,255,255,255,126,255,60,255,24,255,0,255};
#pragma bank 50
#define BASE 144u
#define BAR (BASE+37u)
#define HUD_ATTR 0x89u
/* Top HUD uses preloaded 8x16 OBJ graphics, not a raster window. */
static uint8_t glyphs_loaded,bottom_valid,top_valid,last_hp,last_enemy,last_ryo,last_karma[3],last_portrait=255u;
void hud_invalidate(void) USAGI_BANKED {glyphs_loaded=bottom_valid=top_valid=0;last_portrait=255u;avatar_slot=255u;avatar_ok=0;}
void hud_init(void) USAGI_BANKED {
 static const uint8_t portrait_blank[2]={HUD_DIALOGUE_BLANK,HUD_DIALOGUE_BLANK};
 LCDC_REG=(LCDC_REG|0x40u)&~0x08u;
 VBK_REG=1;
 if(!glyphs_loaded){set_bkg_data(BASE,HUD_TILE_COUNT,hud_tiles);set_bkg_data(193u,1,heart_tile);portrait_prepare_hud();glyphs_loaded=1;}
 VBK_REG=1;
 /* The death transition also initializes the Window with the LCD on.
  * Keep interrupts out of each GBDK STAT-check/store pair. */
#ifdef USAGI_GBC
 CRITICAL {fill_win_rect(2,0,18,1,HUD_ATTR);}
 CRITICAL {fill_win_rect(0,0,2,1,0x81u);}
 CRITICAL {fill_win_rect(0,1,20,2,0x81u);}
#else
 fill_win_rect(2,0,18,1,HUD_ATTR);
 fill_win_rect(0,0,2,1,0x81u);
 fill_win_rect(0,1,20,2,0x81u);
#endif
 VBK_REG=0;
#ifdef USAGI_GBC
 CRITICAL {set_win_tiles(0,0,2,1,portrait_blank);}
#else
 set_win_tiles(0,0,2,1,portrait_blank);
#endif
 bottom_valid=0;avatar_slot=255u;hud_raster_bottom(136u);
}
static void bar(uint8_t *p,uint8_t hp){uint8_t i;for(i=0;i<3u;i++){uint8_t n=hp>4u?4u:hp;*p++=(uint8_t)(BAR+n);hp-=n;}}
/* Compact 3x5 font, 4px pitch: 12 characters fit in six 8x16 objects.
 * Text is two lines, RYO above KARMA, with an opaque black backdrop. */
static const uint8_t font[16][5]={
 {7,5,5,5,7},{2,6,2,2,7},{7,1,7,4,7},{7,1,7,1,7},{5,5,7,1,1},
 {7,4,7,1,7},{7,4,7,5,7},{7,1,2,2,2},{7,5,7,5,7},{7,5,7,1,7},
 {6,5,6,5,5}, /* R */ {5,5,2,2,2}, /* Y */ {7,5,5,5,7}, /* O */
 {5,5,6,5,5}, /* K */ {2,5,7,5,5}, /* A */ {5,7,7,5,5} /* M */
};
static void compact_glyph(uint8_t *data,uint8_t x,uint8_t y,uint8_t c){
 uint8_t j,shift=(x&1u)?1u:5u;uint8_t *p=data+(uint8_t)((x>>1)*32u+y*2u);
 if(c>=16u)return;
 for(j=0;j<5u;j++)p[j*2u]|=(uint8_t)(font[c][j]<<shift);
}
static void update_top(const Stats *s,uint8_t mood){
 uint8_t i,base;static uint8_t pixels[192];
 if(mood<33u||mood>36u)mood=33u;
 if(last_portrait!=mood&&portrait_upload_hud_sprite(mood))last_portrait=mood;
 if(top_valid&&last_ryo==s->ryo&&!memcmp(last_karma,s->karma,3u))return;
#ifdef USAGI_GBC
 /* Cancel any uncommitted shadow frame before reusing its tile buffer. */
 hud_frame_pending=0;
 base=hud_text_visible==HUD_TEXT_TILE_BASE?HUD_TEXT_ALT_BASE:HUD_TEXT_TILE_BASE;
#else
 base=hud_text_base==HUD_TEXT_TILE_BASE?HUD_TEXT_ALT_BASE:HUD_TEXT_TILE_BASE;
#endif
 for(i=0;i<192u;i++)pixels[i]=(i&1u)?255u:0u;
 compact_glyph(pixels,0,1,10);compact_glyph(pixels,1,1,11);compact_glyph(pixels,2,1,12);
 compact_glyph(pixels,4,1,s->ryo/100u);compact_glyph(pixels,5,1,(s->ryo/10u)%10u);compact_glyph(pixels,6,1,s->ryo%10u);
 compact_glyph(pixels,0,9,13);compact_glyph(pixels,1,9,14);compact_glyph(pixels,2,9,10);compact_glyph(pixels,3,9,15);compact_glyph(pixels,4,9,14);
 for(i=0;i<3u;i++){compact_glyph(pixels,6u+2u*i,9,s->karma[2u-i]>>4);compact_glyph(pixels,7u+2u*i,9,s->karma[2u-i]&15u);}
 VBK_REG=1;
 for(i=0;i<12u;i++){
#ifdef USAGI_GBC
  CRITICAL {set_sprite_data(base+i,1,pixels+(uint8_t)(i*16u));}
#else
  set_sprite_data(base+i,1,pixels+(uint8_t)(i*16u));
#endif
 }
 VBK_REG=0;hud_text_base=base;last_ryo=s->ryo;memcpy(last_karma,s->karma,3u);top_valid=1;
}
/* $5D writes the C64 $6E+slot contact mask. Bit 3 allows damage to
 * this actor, including peaceful vendors, so it must be paired with the
 * current attack script. These are original cursor ranges for approach,
 * attack and recovery, rather than NPC graphic IDs or a hit counter. */
static uint8_t attack_script(uint16_t cursor){
 return (cursor>=0x6cf9u&&cursor<0x6dceu) || /* guard approach and $6D7B strike */
        (cursor>=0x6de0u&&cursor<0x6e0cu) ||
        (cursor>=0x6e1du&&cursor<0x6e2fu) ||
        (cursor>=0x6e4cu&&cursor<0x6ee1u) || /* fighter routes into $6E64 */
        (cursor>=0x6f0bu&&cursor<0x6fd2u) ||
        (cursor>=0x6fe5u&&cursor<0x700cu) ||
        (cursor>=0x715bu&&cursor<0x7165u) ||
        (cursor>=0x7186u&&cursor<0x71cfu) ||
        (cursor>=0x71ddu&&cursor<0x7281u) || /* $7212 / $724D strikes */
        (cursor>=0x7294u&&cursor<0x72b6u) ||
        (cursor>=0x72dcu&&cursor<0x72efu) ||
        (cursor>=0x73c5u&&cursor<0x7494u) || /* $742F / $7458 strikes */
        (cursor>=0x74a0u&&cursor<0x74c9u) ||
        (cursor>=0x757eu&&cursor<0x7589u) ||
        (cursor>=0x7597u&&cursor<0x75b8u);
}
static uint8_t hostile(const BattleUnit *u){
 uint16_t cursor=u->script.frame.step.cursor;
 /* The retaliation ending in $77A8 can actively attack after $5D
  * disables incoming damage. Its earlier conversational branch is peaceful. */
 if((cursor>=0x6cb1u&&cursor<0x6cc0u)||(cursor>=0x779eu&&cursor<0x77b7u))return 1;
 if(u->script.kind_flags&8u){
  if(attack_script(cursor))return 1;
  /* Shared walking/jump helpers can return to an active fight. */
  if(cursor>=0x6762u&&cursor<0x685du&&attack_script(u->script.return_cursor))return 1;
 }
 /* start_reaction temporarily clears the contact mask during hit stun.
  * Only keep a hostile damage reaction which will resume a fight. */
 return !u->script.kind_flags&&u->reaction<=1u&&(u->saved_kind&8u)&&
        attack_script(u->saved_cursor)&&attack_script(cursor);
}
static uint8_t enemy_slot(const Stats *stats,const Battle *b,uint16_t player,uint16_t camera){
 uint8_t i,slot=255u,locked=255u;uint16_t best=97u;
 if(!stats->hp)return 255u;
 for(i=0;i<BATTLE_SLOTS;i++){
  const BattleUnit *u=&b->enemy[i];uint16_t x=u->script.frame.position.world,d;
  if(!(u->script.frame.flags&64u)||!u->health||u->stopped||x<camera||(uint16_t)(x-camera)>=160u)continue;
  d=x>player?x-player:player-x;if(d>96u||!hostile(u))continue;
  if(i==avatar_slot)locked=i;
  if(d<best){best=d;slot=i;}
 }
 /* Retain the current threat while eligible so crossing enemies do not
  * cause the avatar and bar to alternate on successive frames. */
 return locked!=255u?locked:slot;
}
void hud_draw_top(const Stats *s,const Battle *b,uint16_t player,uint16_t camera) USAGI_BANKED {(void)player;(void)camera;update_top(s,b->hud_portrait);}
static void draw_bottom(uint8_t hp,const Battle *b,uint8_t slot){
 uint8_t row[18],enemy=slot==255u?0u:b->enemy[slot].health,changed=0;
 if(slot==255u){changed=avatar_slot!=255u;avatar_slot=255u;avatar_ok=0;}
 else {const BattleUnit *u=&b->enemy[slot];
  if(slot!=avatar_slot||u->graphics_bank!=avatar_bank||u->alternate!=avatar_alt){
   avatar_ok=battle_avatar(u->graphics_bank,u->script.frame.frame|(u->alternate?BATTLE_DIALOGUE_ALT:0u));
   avatar_slot=slot;avatar_bank=u->graphics_bank;avatar_alt=u->alternate;changed=1;
  }
 }
 if(!changed&&bottom_valid&&last_hp==hp&&last_enemy==enemy)return;
 memset(row,BASE,sizeof(row));row[1]=193u;bar(row+3,hp);
 row[5]=(uint8_t)(BASE+46u+(hp>=10u?2u:(hp>8u?1u:0u)));
 if(slot!=255u){if(avatar_ok){row[9]=HUD_AVATAR_BASE;row[10]=HUD_AVATAR_BASE+1u;}bar(row+13,enemy);}
 VBK_REG=0;
#ifdef USAGI_GBC
 CRITICAL {set_win_tiles(2,0,18,1,row);}
#else
 set_win_tiles(2,0,18,1,row);
#endif
 last_hp=hp;last_enemy=enemy;bottom_valid=1;
}
void hud_clear_enemy(uint8_t hp) USAGI_BANKED {draw_bottom(hp,0,255u);}
void hud_draw(const Stats *s,const Battle *b,uint16_t player,uint16_t camera) USAGI_BANKED {
 update_top(s,b->hud_portrait);
 draw_bottom(s->hp,b,enemy_slot(s,b,player,camera));
}
