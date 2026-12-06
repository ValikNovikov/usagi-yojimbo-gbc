#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "talk_ui.h"
#include "dialogue.h"
#include "hud_raster.h"
uint8_t VBK_REG,LCDC_REG;
static uint8_t shown[216];
static unsigned shown_count,pages,closed;
void set_bkg_data(uint8_t b,uint8_t n,const uint8_t *p){assert(b>=160u&&b<202u&&n==1u&&p&&!VBK_REG);}
void set_win_tiles(uint8_t x,uint8_t y,uint8_t w,uint8_t h,const uint8_t *p){assert(!VBK_REG&&x==2&&!y&&w==18&&h==1&&p);}
void hud_dialogue_page(const uint8_t *tiles){
 unsigned i;
 assert(tiles[0]==HUD_DIALOGUE_BLANK&&tiles[1]==HUD_DIALOGUE_BLANK);
 assert(tiles[20]==HUD_DIALOGUE_BLANK&&tiles[21]==HUD_DIALOGUE_BLANK);
 assert(tiles[40]==HUD_DIALOGUE_BLANK&&tiles[41]==HUD_DIALOGUE_BLANK);
 for(i=0;i<40;++i)if(i%20u>=2u&&tiles[i]!=HUD_DIALOGUE_BLANK){
  assert(shown_count<sizeof shown);
  shown[shown_count++]=tiles[i];
 }
 ++pages;
}
void hud_dialogue_close(void){++closed;}

static uint8_t expected_tile(char c){
 const char *letters="ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789?<=;[";
 const char *found=strchr(letters,c);
 return found&&c?161u+(uint8_t)(found-letters):HUD_DIALOGUE_BLANK;
}

int main(void){
 unsigned s,max_pages=0;
 talk_init();
 for(s=0;s<42;s++){
  Dialogue d={0,0};
  char word[16];
  unsigned i=0,n,j,ticks=1;
  uint8_t duration=(s&1u)?TALK_PASSIVE_TICKS:125u;
  shown_count=pages=closed=0;
  talk_open(s,duration);
  while(talk_tick())++ticks;
  assert(ticks==duration&&closed==1);
  assert(dialogue_begin(&d,s));
  while((n=dialogue_next(&d,0,word))!=0)for(j=0;j<n;++j){
   uint8_t glyph=expected_tile(word[j]);
   if(glyph!=HUD_DIALOGUE_BLANK){assert(i<shown_count&&shown[i]==glyph);++i;}
  }
  assert(i==shown_count&&i);
  if(pages>max_pages)max_pages=pages;
 }
 printf("42 complete dialogue selectors in 2-row Window pages, max %u pages; 88/125 tick durations passed\n",max_pages);
 return 0;
}
