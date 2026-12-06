#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "hud.h"
#include "actor_spawn.h"
#include "portrait.h"
#include "hud_raster.h"
uint8_t LCDC_REG,VBK_REG,LYC_REG,LY_REG,STAT_REG,WY_REG,WX_REG;
uint8_t hud_text_base=HUD_TEXT_ALT_BASE;
static unsigned uploads,attrs,writes,portraits,text_writes;
static uint8_t screen[20],text[384],mood,avatar;
void set_bkg_data(uint8_t base,uint8_t count,const uint8_t *data){assert(VBK_REG==1&&data);if(base==193&&count==1)return;assert(base==144&&count==49);uploads++;}
void fill_win_rect(uint8_t x,uint8_t y,uint8_t w,uint8_t h,uint8_t attr){
 assert(VBK_REG==1);
 if(x==2&&!y){assert(w==18&&h==1&&attr==0x89);attrs++;}
 else if(!y){assert(!x&&w==2&&h==1&&attr==0x81);}
 else {assert(y==1&&w==20&&h==2&&attr==0x81);}
}
void set_win_tiles(uint8_t x,uint8_t y,uint8_t w,uint8_t h,const uint8_t *p){
 assert(!VBK_REG&&!y&&h==1);
 if(!x){assert(w==2);memcpy(screen,p,2);return;}
 assert(x==2&&w==18);memcpy(screen+2,p,18);writes++;
}
void set_sprite_data(uint8_t base,uint8_t count,const uint8_t *p){assert(VBK_REG==1&&base>=230&&base<254&&count==1);memcpy(text+(base-230u)*16u,p,16);text_writes++;}
void portrait_prepare_hud(void){}
uint8_t portrait_upload_hud_sprite(uint8_t key){assert(key>=33&&key<=36);mood=key;portraits++;return 1;}
uint8_t battle_avatar(uint8_t bank,uint8_t frame){avatar=bank;(void)frame;return 1;}
static void expect_enemy_hidden(void){
 unsigned i;
 assert(screen[11]==144&&screen[12]==144);
 for(i=15;i<=17;i++)assert(screen[i]==144);
}
static void expect_enemy(uint8_t bank,uint8_t first_bar){
 assert(avatar==bank&&screen[11]==194&&screen[12]==195&&screen[15]==first_bar);
}
static void enemy_states(void){
 Stats stats={9,3,0,{0x32,0,0}};
 Battle battle={0};
 BattleUnit *a=&battle.enemy[0],*b=&battle.enemy[1];
 uint16_t peaceful[]={0x6b41,0x6c24,0x6e0c,0x7120,0x7652,0x76a4,0x7556};
 unsigned i;

 hud_init();
 a->script.frame.flags=64;
 a->script.kind_flags=12;
 a->script.frame.position.world=110;
 a->graphics_bank=2;
 a->health=3;
 for(i=0;i<sizeof(peaceful)/sizeof(peaceful[0]);i++){
  a->script.frame.step.cursor=peaceful[i];
  hud_draw(&stats,&battle,96,0);
  expect_enemy_hidden(); /* damageable civilian, traveler, vendor, neutral fighter */
 }

 a->script.frame.step.cursor=0x757e;
 a->script.kind_flags=8;
 hud_draw(&stats,&battle,96,0);
 expect_enemy(2,184); /* combat branch, before any hit */
 b->script.frame.flags=64;
 b->script.kind_flags=8;
 b->script.frame.step.cursor=0x6d12;
 b->script.frame.position.world=98;
 b->graphics_bank=8;
 b->health=12;
 hud_draw(&stats,&battle,96,0);
 expect_enemy(2,184); /* a closer enemy does not steal a valid lock */
 a->script.frame.step.cursor=0x759f;
 a->script.kind_flags=0;
 a->saved_kind=8;
 a->saved_cursor=0x757e;
 a->reaction=1;
 hud_draw(&stats,&battle,96,0);
 expect_enemy(2,184); /* masked off during hostile hit recovery */

 a->script.frame.step.cursor=0x7556;
 a->script.kind_flags=12;
 hud_draw(&stats,&battle,96,0);
 expect_enemy(8,185); /* peaceful transition releases the lock */
 b->health=0;
 hud_draw(&stats,&battle,96,0);
 expect_enemy_hidden();
 b->health=12;
 b->script.frame.flags=0;
 hud_draw(&stats,&battle,96,0);
 expect_enemy_hidden(); /* despawn */
 b->script.frame.flags=64;
 b->stopped=1;
 hud_draw(&stats,&battle,96,0);
 expect_enemy_hidden();
 b->stopped=0;
 b->script.frame.position.world=159;
 hud_draw(&stats,&battle,32,0);
 expect_enemy_hidden(); /* in the viewport, outside combat range */
 b->script.frame.position.world=160;
 hud_draw(&stats,&battle,96,0);
 expect_enemy_hidden(); /* offscreen */

 a->script.frame.step.cursor=0x6d12;
 a->script.kind_flags=0;
 a->saved_cursor=0;
 hud_draw(&stats,&battle,96,0);
 expect_enemy_hidden(); /* scripted disable */
 a->script.frame.step.cursor=0x779e;
 hud_draw(&stats,&battle,96,0);
 expect_enemy(2,184); /* active curse retaliation, temporarily invulnerable */
 b->script.frame.position.world=100;
 hud_clear_enemy(stats.hp);
 expect_enemy_hidden(); /* terminal scene releases a still-live target */
 hud_draw(&stats,&battle,96,0);
 expect_enemy(8,185); /* with no lock, select the nearest eligible threat */
 stats.hp=0;
 hud_draw(&stats,&battle,96,0);
 expect_enemy_hidden();
}
static void scripted_encounters(void){
 Stats stats;
 Battle battle={0},before;
 unsigned tick;
 stats_reset(&stats);
 battle.player_flags=0xc0u;
 assert(actor_spawn(&battle,36,14,0,0)); /* $7652 food vendor */
 hud_init();
 for(tick=0;tick<18;tick++){
  battle_tick_actors(&battle,&stats,96,0,0,0);
  before=battle;
  hud_draw(&stats,&battle,96,0);
  expect_enemy_hidden();
  assert(!memcmp(&battle,&before,sizeof battle));
 }
 memset(&battle,0,sizeof battle);
 stats_reset(&stats);
 battle.player_flags=0xc0u;
 assert(actor_spawn(&battle,11,34,0,0)); /* $6CF9 area 5 guard */
 hud_init();
 for(tick=0;tick<300&&!battle.camera_hold;tick++)
  battle_tick_actors(&battle,&stats,220,0,0,0);
 assert(battle.camera_hold&&battle.hits_received==0);
 before=battle;
 hud_draw(&stats,&battle,220,160);
 expect_enemy(battle.enemy[0].graphics_bank,185);
 assert(!memcmp(&battle,&before,sizeof battle));
}
int main(void){Stats s={9,3,0,{0x32,0,0}};Battle b={0};unsigned i;uint8_t old[192];
 hud_raster_start();assert(WY_REG==136&&WX_REG==7&&!(STAT_REG&64)&&(LCDC_REG&32));
 for(i=0;i<154;i++){LY_REG=i;assert(WX_REG==7&&WY_REG==136);}
 hud_init();hud_draw(&s,&b,96,0);assert(hud_text_base==HUD_TEXT_TILE_BASE&&uploads==1&&attrs==1&&writes==1&&portraits==1&&mood==33&&text_writes==12);
 for(i=1;i<192;i+=2)assert(text[i]==255);
 assert(text[2]==0xcau); /* R: 110 and Y:101 in first pair. */
 assert(screen[3]==193&&screen[5]==185&&screen[7]==191&&screen[15]==144);
 hud_draw(&s,&b,96,0);assert(writes==1&&portraits==1&&text_writes==12);
 for(i=34;i<=36;i++){b.hud_portrait=i;hud_draw_top(&s,&b,96,0);assert(mood==i&&writes==1&&text_writes==12);}
 memcpy(old,text,sizeof old);s.ryo=4;hud_draw_top(&s,&b,96,0);assert(hud_text_base==HUD_TEXT_ALT_BASE&&text_writes==24&&memcmp(old,text+192,sizeof old)&&writes==1);
 b.enemy[0].script.frame.flags=64;b.enemy[0].script.kind_flags=8;b.enemy[0].script.frame.step.cursor=0x6d12;b.enemy[0].health=12;b.enemy[0].script.frame.position.world=120;
 hud_draw(&s,&b,96,0);assert(writes==2&&screen[11]==194&&screen[12]==195&&screen[15]==185&&screen[17]==185);
 b.enemy[0].health=2;hud_draw_top(&s,&b,96,0);assert(writes==2&&screen[15]==185);
 hud_init();hud_draw(&s,&b,96,0);assert(writes==3&&screen[15]==183&&screen[16]==181);
 b.enemy[0].script.frame.position.world=155;hud_draw(&s,&b,0,0);assert(screen[11]==144&&screen[12]==144&&screen[15]==144&&screen[17]==144);
 hud_raster_bottom(96);assert(WY_REG==136);hud_raster_vbl();assert(WY_REG==96&&WX_REG==7&&(LCDC_REG&32));
 hud_raster_bottom(136);hud_raster_vbl();assert(WY_REG==136);
 hud_raster_stop();assert(!(LCDC_REG&32)&&!(STAT_REG&64));hud_raster_vbl();assert(!(LCDC_REG&32));
 hud_invalidate();hud_init();hud_draw(&s,&b,96,0);assert(uploads==2&&portraits==5&&text_writes==36&&!VBK_REG);
 enemy_states();
 scripted_encounters();
 puts("V17.4 HUD: enemy activation, sticky target and combat termination passed");
 puts("V17 HUD: top OBJ portrait/stats cache, bottom window, dialogue isolation and VBlank-only window positioning passed");return 0;}
