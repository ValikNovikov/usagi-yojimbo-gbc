/* Included once in each portrait data bank. No ROM bank switches within an
 * upload: the pointer always refers to the currently mapped portrait bank. */
#include <gb/gb.h>
#include <gb/cgb.h>
#include "portrait.h"
static void portrait_write(const uint8_t *data,uint8_t base,uint8_t bank){
 uint8_t i;
 VBK_REG=bank;
 for(i=0;i<PORTRAIT_TILE_COUNT;++i){
#ifdef USAGI_GBC
  CRITICAL {set_bkg_data(base+i,1,data+(uint8_t)(i*16u));}
#else
  set_bkg_data(base+i,1,data+(uint8_t)(i*16u));
#endif
 }
 VBK_REG=0;
}

static void avatar_write(const uint8_t *data){
 uint8_t buf[32],x,y,sy,src,dst;
 for(x=0;x<2u;x++)for(y=0;y<8u;y++){
  sy=y*3u+1u;src=(uint8_t)(((sy>>3)*2u+x)*16u+(sy&7u)*2u);dst=x*16u+y*2u;
  buf[dst]=data[src];buf[dst+1u]=data[src+1u];
 }
 VBK_REG=1;
#ifdef USAGI_GBC
 CRITICAL {set_bkg_data(HUD_AVATAR_BASE,2u,buf);}
#else
 set_bkg_data(HUD_AVATAR_BASE,2u,buf);
#endif
 VBK_REG=0;
}
