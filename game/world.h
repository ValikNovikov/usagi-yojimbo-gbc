#ifndef USAGI_WORLD_H
#define USAGI_WORLD_H
#include <stdint.h>
#include "battle.h"
#include "area_assets.h"
#include "banking.h"
/* V8 constants retained for first-area reference tests only. Runtime uses current area's dimensions. */
#define WORLD_FIRST_COLUMN 40u
#define WORLD_END_COLUMN 453u
#define WORLD_CAMERA_LIMIT ((WORLD_END_COLUMN-WORLD_FIRST_COLUMN)*8u)
#define WORLD_PIXEL_WIDTH (WORLD_END_COLUMN*8u)
#define WORLD_STAY 0u
#define WORLD_ENTERED 1u
#define WORLD_FINISHED 2u
typedef struct {uint16_t column,camera;uint8_t next_event,spawned,dropped,area,route,finished;} World;
void world_reset(World *w,Battle *b) USAGI_BANKED;
void world_enter(World *w,Battle *b,uint8_t area) USAGI_BANKED;
void world_spawn_column(World *w,Battle *b,uint16_t column,uint16_t camera) USAGI_BANKED;
void world_follow(World *w,Battle *b,uint16_t player) USAGI_BANKED;
uint16_t world_view_camera(uint16_t player) USAGI_BANKED; /* historical full-area helper */
uint16_t world_view_camera_for(const World *w,uint16_t player) USAGI_BANKED;
uint16_t world_pixel_width(void) USAGI_BANKED;
uint16_t world_camera_limit(const World *w) USAGI_BANKED;
uint8_t world_event_count(void) USAGI_BANKED;
const WorldEvent *world_event(uint8_t i) USAGI_BANKED;
/* $59BB natural end, $75/$76 alternate route requests. Relative X is adapted from the GBC actor. */
void world_apply_route(World *w,Battle *b,uint16_t player,uint8_t facing) USAGI_BANKED;
uint8_t world_transition(World *w,Battle *b,uint16_t player) USAGI_BANKED;
#endif
