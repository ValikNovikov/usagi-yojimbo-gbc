#include "combat.h"
/* $5206: sign extension before ASL, discarding ASL carry. */
uint8_t combat_distance_class(uint16_t player,uint8_t offset,uint16_t target){
 uint16_t p=(uint16_t)(player+(uint8_t)(offset<<1)-(offset&128u?256u:0u));
 uint16_t d=(uint16_t)(p-target); if(d&0x8000u)d=(uint16_t)(0u-d);
 if(d>=25u && d<45u)return 0;
 if(d<52u)return 1;
 if(d<122u)return 2;
 return 3;
}
static uint8_t clamp_byte(uint16_t n){return (n&0x8000u)?0u:(n>255u?255u:(uint8_t)n);}
/* $5259: same-facing and opposite-facing branches, signed saturation. */
void combat_horizontal(const CombatActor *a,const CombatActor *b,uint8_t *lo,uint8_t *hi){
 uint16_t d=(a->flags&1u)?(uint16_t)(a->world-b->world):(uint16_t)(b->world-a->world);
 uint16_t l,h;
 if((a->flags^b->flags)&1u){h=(uint16_t)(d+48u);l=(uint16_t)(h-b->width);}else{l=d;h=(uint16_t)(d+b->width);}
 *lo=clamp_byte(l); *hi=clamp_byte(h);
}
/* $5323: returns carry, not damage; caller determines damage and reaction. */
uint8_t combat_hit(const CombatActor *a,const CombatActor *b,uint8_t vertical_offset,uint8_t reach){
 uint8_t y=(uint8_t)(a->vertical+vertical_offset),lo,hi;
 if(!(b->flags&0x40u)||!(b->kind_flags&8u)||y<b->vertical||(uint8_t)(y-b->vertical)>=63u)return 0;
 combat_horizontal(a,b,&lo,&hi);return lo<reach && reach<=hi;
}
