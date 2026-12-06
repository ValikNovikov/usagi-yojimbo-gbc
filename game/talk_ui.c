#include <gb/gb.h>
#include <gb/cgb.h>
#include <string.h>
#include "talk_ui.h"
#include "dialogue.h"
#include "dialogue_font.h"
#include "hud_raster.h"
#pragma bank 3

#define FONT_BASE HUD_DIALOGUE_BLANK
#define TEXT_COLS 18u
#define TEXT_ROWS 2u
#define MAX_PAGES 6u

static uint8_t text[TEXT_COLS*TEXT_ROWS*MAX_PAGES];
static uint8_t font_loaded,page,pages,remaining,page_ticks,next_page;

static uint8_t tile(char c){
 if(c>='A'&&c<='Z')return FONT_BASE+1+c-'A';
 if(c>='0'&&c<='9')return FONT_BASE+27+c-'0';
 switch(c){
 case '?':return FONT_BASE+37;
 case '<':case '.':return FONT_BASE+38;
 case '=':case ',':return FONT_BASE+39;
 case ';':case '!':return FONT_BASE+40;
 case '[':case '\'':return FONT_BASE+41;
 default:return FONT_BASE;
 }
}

void talk_invalidate(void) USAGI_BANKED {font_loaded=0;}
void talk_init(void) USAGI_BANKED {
 if(font_loaded)return;
 VBK_REG=0;
 {uint8_t i,j,buf[16];for(i=0;i<42u;i++){for(j=0;j<16u;j+=2u){buf[j]=talk_font[i*16u+j];buf[j+1u]=255u;}set_bkg_data(FONT_BASE+i,1,buf);}}
 font_loaded=1;
}

static void publish_page(void){
 uint8_t tiles[HUD_DIALOGUE_PAGE_TILES];
 const uint8_t *src=text+page*(TEXT_COLS*TEXT_ROWS);
 memcpy(tiles+2u,src,TEXT_COLS);
 memcpy(tiles+HUD_DIALOGUE_WIDTH+2u,src+TEXT_COLS,TEXT_COLS);
 tiles[0]=tiles[1]=tiles[20]=tiles[21]=tiles[40]=tiles[41]=FONT_BASE;
 hud_dialogue_page(tiles);
}

void talk_open(uint8_t selector,uint8_t duration) USAGI_BANKED {
 Dialogue d={0,0};
 uint8_t i,n,x=0,y=0;
 char word[16];
 memset(text,FONT_BASE,sizeof text);
 if(dialogue_begin(&d,selector)){
  while((n=dialogue_next(&d,0,word))!=0){
   uint8_t punctuation=n==1&&(word[0]=='?'||word[0]=='<'||word[0]=='='||word[0]==';');
   uint8_t gap=x&&!punctuation;
   if(x+gap+n>TEXT_COLS){
    if(++y>=TEXT_ROWS*MAX_PAGES){--y;break;}
    x=gap=0;
   }
   x+=gap;
   for(i=0;i<n;++i)text[y*TEXT_COLS+x++]=tile(word[i]);
  }
 }
 pages=y/TEXT_ROWS+1u;
 page=0;
 remaining=duration;
 page_ticks=next_page=duration/pages;
 publish_page();
}

uint8_t talk_tick(void) USAGI_BANKED {
 if(remaining&&--remaining){
  if(page+1u<pages&&!--next_page){++page;next_page=page_ticks;publish_page();}
  return 1;
 }
 hud_dialogue_close();
 return 0;
}

void talk_close(void) USAGI_BANKED {remaining=0;hud_dialogue_close();}

static void talk_result(const char *heading){
 static const char prompt[]="PRESS START";
 uint8_t tiles[HUD_DIALOGUE_PAGE_TILES],i;
 /* The two text rows use the bank-0 font attributes set by hud_init.
    The health row selects bank 1 and cannot display these tile IDs. */
 memset(tiles,FONT_BASE,sizeof tiles);
 for(i=0;heading[i];i++)tiles[2u+i]=tile(heading[i]);
 for(i=0;i<sizeof prompt-1u;i++)tiles[HUD_DIALOGUE_WIDTH+2u+i]=tile(prompt[i]);
 remaining=0;
 hud_dialogue_page(tiles);
}

void talk_game_over(void) USAGI_BANKED {talk_result("GAME OVER");}
void talk_ending(void) USAGI_BANKED {talk_result("JOURNEY END");}
