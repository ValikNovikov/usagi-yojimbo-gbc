#include "world.h"
#include <assert.h>
#include <stdio.h>
int main(void){World w;Battle b;unsigned id,n=0;for(id=0;id<AREA_COUNT;id++){
 const AreaMeta *a=area_meta(id);uint16_t p,frontier;
 world_reset(&w,&b);world_enter(&w,&b,id);frontier=(uint16_t)((w.column-a->start)*8u);
 for(p=0;p<world_pixel_width();p++){uint16_t v=world_view_camera_for(&w,p);assert(v+160u<=frontier);++n;}
 for(p=0;p<world_pixel_width();p+=2){uint16_t v;world_follow(&w,&b,p);frontier=(uint16_t)((w.column-a->start)*8u);v=world_view_camera_for(&w,p);assert(v+160u<=frontier);assert(v<=world_view_camera(p));++n;}
 w.column=a->start+40u;w.route=2;w.camera=0;for(p=160;p<=321;p++){uint16_t v=world_view_camera_for(&w,p);assert(v<=160u);++n;}
 w.column=a->end;assert(world_view_camera_for(&w,world_pixel_width())==world_pixel_width()-160u);
 }puts("All 18 areas: camera crop bounded by generated frontier; route $76 freezes scenery extent; end clamp correct");printf("%u camera checks\n",n);return 0;}
