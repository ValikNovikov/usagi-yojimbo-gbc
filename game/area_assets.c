#include "area_assets.h"
#include <string.h>
#ifdef USAGI_GBC
#include <gb/gb.h>
#endif
#include "area_metadata.h"
extern const uint8_t graphics_blob_0[],graphics_blob_1[],graphics_blob_2[],graphics_blob_3[],graphics_blob_4[],graphics_extra_blob[];
#define ACTOR_EXTRA_COUNT_ONLY
#include "actor_extra_data.h"
#undef ACTOR_EXTRA_COUNT_ONLY
static uint8_t active_area=AREA_FIRST_PLAYABLE;
static uint16_t ramp_base;
static uint8_t ramp_heights[40];
typedef struct {uint16_t tag;uint8_t height,reaction;} TerrainCacheEntry;
/* Tag zero is invalid. Cache immutable ROM pairs, then apply the live ramp. */
static TerrainCacheEntry terrain_cache[8];
const AreaMeta *area_meta(uint8_t id){return id<AREA_COUNT?&areas[id]:0;}
void area_select(uint8_t id){
 if(id>=AREA_COUNT)return;
 active_area=id;
 memset(ramp_heights,0,sizeof(ramp_heights));
}
void area_ramp_terrain(uint16_t window_column,uint8_t first){
 uint8_t height=8;
 if(first>=sizeof(ramp_heights))return;
 if(window_column!=ramp_base){
  memset(ramp_heights,0,sizeof(ramp_heights));
  ramp_base=window_column;
 }
 /* $5078 writes $5913 through window column 39, leaving reactions intact. */
 for(;first<sizeof(ramp_heights);++first){
  ramp_heights[first]=height;
  if(height<24u)height+=4u;
 }
}
uint8_t area_current(void){return active_area;}
uint16_t area_columns(uint8_t id){const AreaMeta *a=area_meta(id);return a?(uint16_t)(a->end-a->start):0;}
const WorldEvent *area_event(uint8_t id,uint8_t i){
 const AreaMeta *a=area_meta(id);
 uint32_t index;
 if(!a||i>=a->event_count)return 0;
 index=(uint32_t)a->event_offset+i;
 return index<sizeof(all_events)/sizeof(all_events[0])?&all_events[(uint16_t)index]:0;
}
static void copy_bank(uint8_t bank,const uint8_t *src,uint8_t *dst,uint16_t n){
#ifdef USAGI_GBC
 uint8_t previous_bank=CURRENT_BANK;
 SWITCH_ROM(bank);memcpy(dst,src,n);SWITCH_ROM(previous_bank);
#else
 (void)bank;memcpy(dst,src,n);
#endif
}
uint8_t area_read(uint8_t id,uint16_t offset,uint8_t *out,uint16_t size){const AreaMeta *a=area_meta(id);if(!a||offset>a->size||size>a->size-offset)return 0;copy_bank((uint8_t)(8u+id),a->blob+offset,out,size);return 1;}
void area_read_column(uint8_t id,uint16_t col,uint8_t out[34]){
 const AreaMeta *a=area_meta(id);
 uint16_t n=area_columns(id),i,offset;
 if(!n){memset(out,0,34);return;}
 if(col>=n)col=n-1u;
 if(a->order_offset>a->size||col>=(a->size-a->order_offset)/2u){memset(out,0,34);return;}
 offset=a->order_offset+col*2u;
#ifdef USAGI_GBC
 {uint8_t previous=CURRENT_BANK;
 SWITCH_ROM((uint8_t)(8u+id));
#endif
 i=(uint16_t)(a->blob[offset]|((uint16_t)a->blob[offset+1u]<<8));
 if(a->column_offset<=a->size&&i<(a->size-a->column_offset)/34u)
  memcpy(out,a->blob+a->column_offset+i*34u,34);
 else memset(out,0,34);
#ifdef USAGI_GBC
 SWITCH_ROM(previous);}
#endif
}
void area_read_terrain(uint8_t id,uint16_t col,uint8_t out[2]){
 const AreaMeta *a=area_meta(id);
 uint16_t n,tag;
 TerrainCacheEntry *entry;
 if(!a){out[0]=out[1]=0;return;}
 n=a->end-a->start;
 if(!n){out[0]=out[1]=0;return;}
 if(col>=n)col=n-1u;
 tag=(uint16_t)(((uint16_t)id<<11)|col);
 ++tag;
 entry=&terrain_cache[col&7u];
 if(entry->tag!=tag){
  if(a->terrain_offset<=a->size&&col<(a->size-a->terrain_offset)/2u)
   copy_bank((uint8_t)(8u+id),a->blob+a->terrain_offset+col*2u,out,2);
  else out[0]=out[1]=0;
  entry->height=out[0];entry->reaction=out[1];entry->tag=tag;
 }else{
  out[0]=entry->height;out[1]=entry->reaction;
 }
 if(id==active_area&&col>=ramp_base&&(uint16_t)(col-ramp_base)<(uint16_t)sizeof(ramp_heights)){
  uint8_t height=ramp_heights[col-ramp_base];
  if(height)out[0]=height;
 }
}
static const uint8_t *graphic_source(uint8_t key,uint8_t *bank){
 static const uint8_t banks[]={26,27,28,51,52};
 static const uint8_t *const blobs[]={graphics_blob_0,graphics_blob_1,graphics_blob_2,graphics_blob_3,graphics_blob_4};
 uint8_t group=0;
 while(key>=42u){key-=42u;++group;}
 *bank=banks[group];
 return blobs[group]+(uint16_t)key*384u;
}
uint8_t area_graphic_read(uint8_t key,uint8_t out[384]){
 uint8_t bank;
 const uint8_t *src;
 if(key>=ACTOR_GRAPHIC_COUNT)return 0;
 src=graphic_source(key,&bank);
 copy_bank(bank,src,out,384);return 1;
}
#ifdef USAGI_GBC
extern const uint8_t sprite_cell_tags[][12];
uint16_t area_upload_actor(uint8_t key,uint8_t base,uint8_t resident[12]){
 uint8_t ids[12],i,bank,previous=CURRENT_BANK,vram=VBK_REG;
 uint16_t mask=0,bit=1,dirty=0;
 const uint8_t *src;
 if(key>=ACTOR_GRAPHIC_COUNT)return 0;
 copy_bank(55,sprite_cell_tags[key],ids,sizeof(ids));
 for(i=0;i<12u;++i,bit<<=1){
  if(!ids[i])continue;
  mask|=bit;
  if(ids[i]==resident[i])continue;
  dirty|=bit;
  resident[i]=ids[i];
 }
 if(!dirty)return mask;
 src=graphic_source(key,&bank);
 SWITCH_ROM(bank);
 VBK_REG=1;
 /* This routine and GBDK's LCD-gated uploader both execute in fixed ROM.
    The VBlank callback and audio ISR can run with the asset bank mapped. */
 /* A timer IRQ between GBDK's STAT check and the store can leave
    a partially written tile. Mask interrupts for one dirty cell at a time. */
 for(i=0;dirty;dirty>>=1,++i)
  if(dirty&1u){
   CRITICAL {set_sprite_data(base+i*2u,2u,src+(uint16_t)i*32u);}
  }
 VBK_REG=vram;
 SWITCH_ROM(previous);
 return mask;
}
#endif
uint8_t area_graphic_extra_read(uint8_t index,uint8_t out[192]){
 if(index>=ACTOR_EXTRA_COUNT)return 0;
 copy_bank(55,graphics_extra_blob+(uint16_t)index*192u,out,192);return 1;
}
