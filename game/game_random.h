#ifndef GAME_RANDOM_H
#define GAME_RANDOM_H
#include <stdint.h>
typedef struct {uint8_t high,low,extra;} GameRandom;
uint8_t game_random(GameRandom *r);
#endif
