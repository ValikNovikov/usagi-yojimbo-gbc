#ifndef ACTOR_STEP_H
#define ACTOR_STEP_H
#include <stdint.h>
typedef struct {uint8_t delay, vertical; uint16_t cursor;} ActorStep;
/* Original $4A10-$4A4C: packed timing/vertical byte and cursor advance.
 * Cursor points to the packed byte on entry; arithmetic wraps as on 6502. */
void actor_step(ActorStep *s,uint8_t packed);
#endif
