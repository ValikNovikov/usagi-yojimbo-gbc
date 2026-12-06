#ifndef ENCOUNTER_H
#define ENCOUNTER_H
#include "combat.h"
#include <stdint.h>
typedef struct { CombatActor body; uint8_t health, pending_damage, reaction, reach; } EncounterActor;
/* $4E2E ($5C): route contact and schedule original hit reaction. */
uint8_t encounter_attack_extended(EncounterActor actors[4],uint8_t attacker,const uint8_t operands[7],uint16_t *cursor,uint8_t upward);
uint8_t encounter_attack(EncounterActor actors[4],uint8_t attacker,const uint8_t operands[7],uint16_t *cursor);
#endif
