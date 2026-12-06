#ifndef AREA_ASSETS_H
#define AREA_ASSETS_H
#include <stdint.h>
#define AREA_COUNT 18u
#define AREA_FIRST_PLAYABLE 1u
#define AREA_TERMINAL 17u
#define AREA_NONE 255u
#define ACTOR_GRAPHIC_NORMAL_COUNT 126u
#define ACTOR_GRAPHIC_ALT_COUNT 81u
#define ACTOR_GRAPHIC_COUNT 207u
#define ACTOR_GRAPHIC_NONE 255u
typedef struct {uint16_t column;uint8_t spawn_x,target_offset,type;} WorldEvent;
typedef struct {
 uint16_t start,end;
 uint8_t tile_count;
 uint16_t palette_offset,order_offset,column_offset,terrain_offset,event_offset;
 uint8_t event_count,next,alternate,mode;
 uint16_t size;
 const uint8_t *blob;
} AreaMeta;
/* Metadata and these accessors are in fixed bank 0. They restore the caller's ROM bank. */
const AreaMeta *area_meta(uint8_t id);
void area_select(uint8_t id);
uint8_t area_current(void);
uint16_t area_columns(uint8_t id);
const WorldEvent *area_event(uint8_t id,uint8_t i);
uint8_t area_read(uint8_t id,uint16_t offset,uint8_t *out,uint16_t size);
void area_read_column(uint8_t id,uint16_t col,uint8_t out[34]);
void area_ramp_terrain(uint16_t window_column,uint8_t first);
void area_read_terrain(uint8_t id,uint16_t col,uint8_t out[2]);
uint8_t area_graphic_read(uint8_t key,uint8_t out[384]);
uint16_t area_upload_actor(uint8_t key,uint8_t base,uint8_t resident[12]);
uint8_t area_graphic_extra_read(uint8_t index,uint8_t out[192]);
#endif
