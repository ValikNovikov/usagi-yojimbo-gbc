#ifndef USAGI_COMBAT_H
#define USAGI_COMBAT_H
#include <stdint.h>
typedef struct { uint16_t world; uint8_t vertical, flags, kind_flags, width; } CombatActor;
uint8_t combat_distance_class(uint16_t player, uint8_t offset, uint16_t target);
void combat_horizontal(const CombatActor *a,const CombatActor *b,uint8_t *lo,uint8_t *hi);
uint8_t combat_hit(const CombatActor *a,const CombatActor *b,uint8_t vertical_offset,uint8_t reach);
#endif
