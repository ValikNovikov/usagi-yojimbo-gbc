#ifndef ACTOR_H
#define ACTOR_H
#include <stdint.h>
/* Gameplay-visible coordinate result of original $4C2E, binary mode.
 * The relative byte is computed before clamping, just as at $4C5D. */
typedef struct { uint16_t world; uint8_t relative; } ActorPosition;
void actor_move(ActorPosition *p, uint16_t camera, int8_t delta, uint8_t player);
#endif
