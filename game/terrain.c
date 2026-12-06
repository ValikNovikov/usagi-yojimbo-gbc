#include "terrain.h"
#include "area_assets.h"
/* Original $4BEA, including high-byte clamp and facing-dependent foot offset. */
uint8_t terrain_local_column(uint16_t world,uint16_t camera,uint8_t facing){
 uint16_t d=(uint16_t)(world-camera);int16_t col;
 if(d>=406u)d=406u;
 col=(int16_t)(d/8u)-(facing&1u?1:2);
 if(col<0)return 0;
 return col>40?40:(uint8_t)col;
}
Terrain terrain_at(uint16_t world,uint16_t camera,uint8_t facing){
 uint16_t c=(uint16_t)(camera/8u+terrain_local_column(world,camera,facing));Terrain t;
 {uint8_t raw[2];area_read_terrain(area_current(),c,raw);t.height=raw[0];t.reaction=raw[1];return t;}
}
/* $4ADA-$4AEB, unsigned 6502 subtraction with fresh carry for each byte. */
uint8_t terrain_render_y(uint8_t height,uint8_t vertical){uint8_t y=(uint8_t)(183u-vertical-height);return y<127u?127u:y;}
uint8_t terrain_reaction(Terrain t,uint8_t vertical,uint8_t flags){return (flags&128u)&&vertical<22u?t.reaction:0;}

/* Input assistance: preserve the exact original selector first, then search
 * one adjacent column on either side, only when the player asks to go up. */
uint8_t terrain_near_route(uint16_t world,uint16_t camera,uint8_t facing,uint8_t vertical,uint8_t flags){
 uint16_t c=camera/8u+terrain_local_column(world,camera,facing);
 uint8_t raw[2],id=area_current(),r;
 if(!(flags&128u)||vertical>=22u)return 0;
 area_read_terrain(id,c,raw);r=raw[1];if(r==11u||r==13u)return r;
 if(c){area_read_terrain(id,c-1u,raw);r=raw[1];if(r==11u||r==13u)return r;}
 if(c+1u<area_columns(id)){area_read_terrain(id,c+1u,raw);r=raw[1];if(r==11u||r==13u)return r;}
 return 0;
}
