#include "world_render.h"
#include "area_assets.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
uint8_t LCDC_REG,VBK_REG,SCX_REG;
static uint8_t map[2][32][17],tiles[256][16];
static uint16_t palette[32],hud_palette[4];
static unsigned writes,guard_visible;
void set_bkg_tiles(uint8_t x,uint8_t y,uint8_t w,uint8_t h,const uint8_t *p){unsigned i,j;assert(x<32&&x+w<=32&&y+h<=17&&VBK_REG<=1);
 if(guard_visible)assert(((x-(SCX_REG>>3))&31u)>=20u+!!(SCX_REG&7u));for(j=0;j<h;j++)for(i=0;i<w;i++)map[VBK_REG][x+i][y+j]=p[j*w+i];++writes;}
void set_bkg_data(uint8_t base,uint8_t count,const uint8_t *p){assert(!VBK_REG&&count&&base+count<=256&&(base+count<=128||base>=144));memcpy(tiles[base],p,count*16u);}
void set_bkg_palette(uint8_t first,uint8_t n,const uint16_t *p){assert(!first&&n==8);memcpy(palette,p,sizeof palette);}
void set_sprite_palette(uint8_t first,uint8_t n,const uint16_t *p){assert(first==5&&n==1);memcpy(hud_palette,p,sizeof hud_palette);}
void move_bkg(uint8_t x,uint8_t y){assert(!y);SCX_REG=x;}
static void check(uint8_t id,uint16_t camera){unsigned i;uint16_t col=camera/8u;uint8_t out[34];col=col>5u?col-5u:0u;assert(SCX_REG==(uint8_t)camera&&!VBK_REG);for(i=0;i<32;i++){area_read_column(id,col+i,out);assert(!memcmp(map[0][(col+i)&31],out,17));assert(!memcmp(map[1][(col+i)&31],out+17,17));}}
int main(void){unsigned id,i,n=0;for(id=0;id<AREA_COUNT;id++){
 const AreaMeta *a=area_meta(id);uint16_t end=(uint16_t)(area_columns(id)*8u-160u),x;uint8_t expected[64];
 memset(tiles,0xa5,sizeof tiles);area_select(id);writes=0;world_render_init(0);assert(writes==64);check(id,0);
 assert(area_read(id,a->palette_offset,expected,64));
 for(i=0;i<32;i++)assert(palette[i]==(uint16_t)(expected[2*i]|((uint16_t)expected[2*i+1]<<8)));
 assert(hud_palette[0]==0&&hud_palette[1]==0x50e6u&&hud_palette[2]==0&&hud_palette[3]==0x7fffu);
 for(i=0;i<a->tile_count;i++){assert(area_read(id,i*16u,expected,16));assert(!memcmp(tiles[i<128?i:i+16],expected,16));}
 for(i=128;i<144;i++){unsigned j;for(j=0;j<16;j++)assert(tiles[i][j]==0xa5);}
 guard_visible=1;
 for(x=1;x<=end;x++){writes=0;world_render_tick(x);assert(writes==(x<48u||x%8u?0u:2u));check(id,x);++n;}
 for(x=end;x>0;x--){writes=0;world_render_tick(x-1);assert(writes==(x<48u||x%8u?0u:2u));check(id,x-1);++n;}
 guard_visible=0;
 writes=0;world_render_tick(end);assert(writes<=64);check(id,end);writes=0;world_render_tick(0);assert(writes<=64);check(id,0);
 }printf("18 renderer initializations, %u pixel-scroll steps, ring wraps, bidirectional seeks, palette/tile uploads and HUD tile reservation passed\n",n);return 0;}
