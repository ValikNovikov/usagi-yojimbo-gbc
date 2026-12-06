#include <gb/gb.h>
#include <string.h>
#include "hud_raster.h"
#include "portrait.h"

/* An ordinary bottom Window. Commit its tile IDs and WY together early in
 * VBlank, after GBDK OAM DMA. The background ring never touches this map. */
static volatile uint8_t enabled,window_y=HUD_HEALTH_Y,dialogue_pending,window_owner;
volatile uint8_t hud_scroll_pending,hud_scroll_valid;
volatile uint8_t hud_frame_pending;
volatile uint8_t hud_text_visible=HUD_TEXT_ALT_BASE,hud_portrait_visible=HUD_OBJ_TILE_BASE;
static uint8_t dialogue_page[HUD_DIALOGUE_PAGE_TILES];

void hud_raster_bottom(uint8_t line){
 window_y=(line>=96u&&line<=HUD_HEALTH_Y)?line:HUD_HEALTH_Y;
}
void hud_dialogue_page(const uint8_t *tiles){
#ifdef USAGI_GBC
 CRITICAL {
#endif
  memcpy(dialogue_page,tiles,sizeof dialogue_page);
  dialogue_pending=1;
#ifdef USAGI_GBC
 }
#endif
}
void hud_dialogue_close(void){
#ifdef USAGI_GBC
 CRITICAL {
#endif
  dialogue_pending=2;
#ifdef USAGI_GBC
 }
#endif
}
void hud_raster_start(void){
 window_y=HUD_HEALTH_Y;dialogue_pending=0;
 enabled=1;WY_REG=window_y;WX_REG=7u;
 STAT_REG&=(uint8_t)~0x40u;LCDC_REG|=0x20u;
#ifdef USAGI_GBC
 DISABLE_OAM_DMA;
 /* Area initialization runs with LCD off after staging the first frame. */
 hud_commit_frame();
#endif
}
void hud_raster_stop(void){
 enabled=0;window_owner=0;hud_frame_pending=hud_scroll_valid=0;dialogue_pending=0;LCDC_REG&=(uint8_t)~0x20u;STAT_REG&=(uint8_t)~0x40u;
}

uint8_t hud_raster_window_acquire(void){
 if(!enabled||dialogue_pending||window_owner)return 0;
 window_owner=1;
 return 1;
}
void hud_raster_window_release(void){window_owner=0;}

void hud_commit_frame(void){
#ifdef USAGI_GBC
 if(!hud_frame_pending)return;
 refresh_OAM();
 /* Scene frames place the three portrait sprites on each of the first
  * two rows, followed by the six RYO/KARMA sprites. */
 hud_portrait_visible=shadow_OAM[0].tile;
 hud_text_visible=shadow_OAM[6].tile;
 if(hud_scroll_valid){SCX_REG=hud_scroll_pending;hud_scroll_valid=0;}
 hud_frame_pending=0;
#endif
}

#ifdef USAGI_GBC
/* 20 tile IDs per row in the $9C00 Window map with a 32-byte stride.
 * The fixed 42-byte copy takes under 1,700 SM83 T-cycles. */
static void copy_dialogue_page(void) __naked {
 __asm
  ld hl, #_dialogue_page
  ld de, #0x9c20
  ld b, #20
 1$:
  ld a, (hl+)
  ld (de), a
  inc de
  dec b
  jr nz, 1$
  ld e, #0x40
  ld b, #20
 2$:
  ld a, (hl+)
  ld (de), a
  inc de
  dec b
  jr nz, 2$
  ld e, #0x00
  ld a, (hl+)
  ld (de), a
  inc de
  ld a, (hl)
  ld (de), a
  ret
 __endasm;
}
#endif
void hud_raster_vbl(void){
#ifdef USAGI_GBC
 uint8_t line;
#endif
 if(!enabled||window_owner)return;
#ifdef USAGI_GBC
 /* The audio ISR can delay this callback into visible scanout. Keep
  * the previous OAM/SCX pair unless the entire DMA fits in VBlank.
  * Each deadline uses one sample because LY can wrap between reads. */
 if(hud_frame_pending){
  line=LY_REG;
  if(line>=144u&&line<=150u)hud_commit_frame();
 }
 line=LY_REG;
 if(dialogue_pending&&line>=144u&&line<=146u){
  uint8_t bank=VBK_REG;
  VBK_REG=0;
  if(dialogue_pending==1u){
   copy_dialogue_page();
   window_y=HUD_DIALOGUE_Y;
  }else{
   *(volatile uint8_t *)0x9c00=HUD_DIALOGUE_BLANK;
   *(volatile uint8_t *)0x9c01=HUD_DIALOGUE_BLANK;
   window_y=HUD_HEALTH_Y;
  }
  VBK_REG=bank;
  dialogue_pending=0;
 }
#else
 if(dialogue_pending){
  window_y=dialogue_pending==1u?HUD_DIALOGUE_Y:HUD_HEALTH_Y;
  dialogue_pending=0;
 }
#endif
 WY_REG=window_y;
}
