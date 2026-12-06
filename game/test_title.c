#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <gb/gb.h>
#include <gb/cgb.h>
#include "title.h"
#include "title_data.h"
uint8_t LCDC_REG=0xffu,VBK_REG=0;
static unsigned ticks,service_calls,draws,palette_count,tiles_count,attrs_count;
static uint8_t mode,tile_count,have_save;
static unsigned option_draws;
void move_bkg(uint8_t x,uint8_t y){assert(!x&&!y);}
void set_bkg_data(uint8_t first,uint8_t count,const uint8_t *data){
 assert(!(LCDC_REG&0x80u)&&!VBK_REG&&data);
 if(first){assert(first==202u&&count==1u);return;}
 tile_count=count;++draws;
}
void set_bkg_tiles(uint8_t x,uint8_t y,uint8_t w,uint8_t h,const uint8_t *tiles){
 unsigned i,limit;
 assert(!x&&w==20&&!(LCDC_REG&0x80u));
 if(!y&&h==18){
  limit=VBK_REG?8u:tile_count;
  if(VBK_REG)++attrs_count;else ++tiles_count;
 }else{
  assert((y==10u&&h==5u)||((y==10u||y==12u||y==15u)&&h==1u));
  limit=VBK_REG?3u:202u;
  ++option_draws;
 }
 for(i=0;i<w*h;++i)assert(tiles[i]<limit);
}
void set_bkg_tile_xy(uint8_t x,uint8_t y,uint8_t tile){
 assert(x==5u&&(y==10u||y==12u)&&!VBK_REG&&(tile==160u||tile==202u));
}
void set_bkg_palette(uint8_t first,uint8_t count,const uint16_t *data){
 unsigned i;
 assert(!VBK_REG&&!(LCDC_REG&0x80u));
 assert((!first&&count==8u)||(first==1u&&count==2u));
 for(i=0;i<4u*count;++i)assert(data[i]<32768u);
 if(!first)++palette_count;
}
void audio_service(void){++service_calls;}
void wait_vbl_done(void){assert(++ticks<1000u);}
void talk_init(void){assert(!(LCDC_REG&0x80u));}
void talk_invalidate(void){}
uint8_t checkpoint_available(void){return have_save;}
uint8_t joypad(void){
 if(mode==0)return ticks==184u?J_A:0;
 if(mode==1){
  if(ticks>=2u&&ticks<=4u)return J_START;
  if(ticks==6u)return J_DOWN;
  if(ticks==8u)return J_A;
 }
 if(mode==2){
  if(ticks==2u||ticks==189u)return J_A;
  if(ticks==4u)return J_B;
  if(ticks==187u)return J_UP;
 }
 if(mode==3){
  if(ticks<5u)return J_START|J_A;
  if(ticks==6u)return J_A;
 }
 return 0;
}
static void check_data(void){
 assert(sizeof(title_splash_tiles)==TITLE_SPLASH_COUNT*16u);
 assert(sizeof(title_menu_tiles)==TITLE_MENU_COUNT*16u);
 assert(sizeof(title_splash_map)==360u&&sizeof(title_splash_attrs)==360u);
 assert(sizeof(title_menu_map)==360u&&sizeof(title_menu_attrs)==360u);
 assert(sizeof(title_splash_palette)==64u&&sizeof(title_menu_palette)==64u);
}
int main(void){
 unsigned m;static const unsigned end_tick[]={184,8,189,6},screen_count[]={2,2,4,1};
 check_data();
 for(m=0;m<4;++m){
  mode=(uint8_t)m;have_save=(uint8_t)(m!=2u);option_draws=0;ticks=service_calls=draws=palette_count=tiles_count=attrs_count=0;LCDC_REG=0xff;VBK_REG=0;
  title_run(m==3u?TITLE_ENTRY_GAME_OVER:TITLE_ENTRY_BOOT);assert(title_phase==TITLE_PLAYING);assert(ticks==end_tick[m]);assert(service_calls==ticks);assert(draws==screen_count[m]&&draws==palette_count&&draws==tiles_count&&draws==attrs_count);assert(option_draws>0);assert(title_choice==(m==0||m==3?TITLE_CHOICE_CONTINUE:TITLE_CHOICE_NEW_GAME));assert(!VBK_REG&&(LCDC_REG&0x80u)&&!(LCDC_REG&0x22u));
 }
 puts("Title: tile/palette/map bounds, CONTINUE/NEW GAME selection, disabled Continue, button debounce and splash return passed");
 return 0;
}
