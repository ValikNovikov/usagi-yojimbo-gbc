#ifndef USAGI_TERRAIN_H
#define USAGI_TERRAIN_H
#include <stdint.h>
typedef struct {uint8_t height,reaction;} Terrain;
uint8_t terrain_local_column(uint16_t world,uint16_t camera,uint8_t facing);
Terrain terrain_at(uint16_t world,uint16_t camera,uint8_t facing);
uint8_t terrain_render_y(uint8_t height,uint8_t vertical);
uint8_t terrain_reaction(Terrain t,uint8_t vertical,uint8_t flags);
uint8_t terrain_near_route(uint16_t world,uint16_t camera,uint8_t facing,uint8_t vertical,uint8_t flags);
#endif
