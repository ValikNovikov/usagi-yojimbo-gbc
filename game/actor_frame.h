#ifndef ACTOR_FRAME_H
#define ACTOR_FRAME_H
#include "actor.h"
#include "actor_step.h"
typedef struct { ActorPosition position; ActorStep step; uint8_t frame, delta, flags; } ActorFrame;
/* Decode one ordinary animation record. Return 0 without mutation for
 * control commands or truncated input. flags bit 0 mirrors movement. */
uint8_t actor_frame(ActorFrame *a, uint16_t camera, const uint8_t *record, uint8_t size);
#endif
