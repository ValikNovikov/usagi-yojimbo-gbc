#pragma bank 53
#include "portrait_upload_impl.h"
#include "portrait_normal_data.h"
uint8_t portrait_upload_normal(uint8_t key,uint8_t base) USAGI_BANKED {
 if(key>=sizeof(portrait_present)||!portrait_present[key])return 0;
 portrait_write(portrait_tiles[key],base,0);return 1;
}

uint8_t portrait_upload_hud(uint8_t key) USAGI_BANKED {
 if(key<33u||key>36u)return 0;
 portrait_write(portrait_tiles[key],HUD_PORTRAIT_TILE_BASE,1);return 1;
}

/* Upload only to the inactive OBJ buffer; switch tile IDs on next OAM render. */
#include "hud_mood_scaled.h"
#include "hud_raster.h"
void portrait_prepare_hud(void) USAGI_BANKED {hud_portrait_base=HUD_PORTRAIT_ALT_BASE;}
uint8_t portrait_upload_hud_sprite(uint8_t key) USAGI_BANKED {
 uint8_t i,base;
 if(key<33u||key>36u)return 0;
#ifdef USAGI_GBC
 hud_frame_pending=0;
 base=hud_portrait_visible==HUD_OBJ_TILE_BASE?HUD_PORTRAIT_ALT_BASE:HUD_OBJ_TILE_BASE;
#else
 base=hud_portrait_base==HUD_OBJ_TILE_BASE?HUD_PORTRAIT_ALT_BASE:HUD_OBJ_TILE_BASE;
#endif
 VBK_REG=1;
 for(i=0;i<12u;i++){
#ifdef USAGI_GBC
  CRITICAL {set_sprite_data(base+i,1,hud_mood_scaled[key-33u]+i*16u);}
#else
  set_sprite_data(base+i,1,hud_mood_scaled[key-33u]+i*16u);
#endif
 }
 VBK_REG=0;hud_portrait_base=base;return 1;
}
uint8_t portrait_upload_avatar_normal(uint8_t key) USAGI_BANKED {
 if(key>=sizeof(portrait_present)||!portrait_present[key])return 0;
 avatar_write(portrait_tiles[key]);return 1;
}
