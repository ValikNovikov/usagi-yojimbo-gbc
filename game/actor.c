#include "actor.h"
void actor_move(ActorPosition *p, uint16_t camera, int8_t delta, uint8_t player) {
    uint16_t difference;
    uint8_t high;
    p->world = (uint16_t)(p->world + delta);
    if (!player) return;
    difference = (uint16_t)(p->world - camera);
    p->relative = (uint8_t)difference;
    high = (uint8_t)(difference >> 8);
    if (high & 0x80u) p->world = camera;
    else if (high >= 2u || (high == 1u && p->relative >= 0x41u))
        p->world = (uint16_t)(camera + 0x141u);
}
