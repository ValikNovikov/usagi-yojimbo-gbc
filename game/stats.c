#include "stats.h"
/* Gameplay-visible state from the captured walk-right/NPC initial RAM. */
void stats_reset(Stats *s) { s->hp=9; s->ryo=3; s->payment_gate=0x87; s->karma[0]=2; s->karma[1]=s->karma[2]=0; }
/* $4F97: signed negative result is clamped to zero. */
void stats_damage(Stats *s, uint8_t damage) { uint8_t r=(uint8_t)(s->hp-damage); s->hp=(r&128u)?0:r; }
/* $50CA: gate, not the displayed balance, controls payment. */
uint8_t stats_pay(Stats *s) { if(!s->payment_gate) return 0; --s->ryo; --s->payment_gate; return 1; }
static uint8_t dec(uint8_t a) { return (uint8_t)((a>>4)*10u+(a&15u)); }
static uint8_t bcd(uint8_t a) { return (uint8_t)(((a/10u)<<4)|(a%10u)); }
/* Valid packed BCD gameplay operands only; not a general CPU emulator. */
void stats_karma_add(Stats *s, uint8_t amount) { uint8_t i, n=dec(amount); for(i=0;i<3;i++){ n=(uint8_t)(n+dec(s->karma[i])); s->karma[i]=bcd(n%100u); n=n>=100u; } }
uint8_t stats_karma_sub(Stats *s, uint8_t amount) { uint8_t i; int16_t n; uint8_t borrow=dec(amount); for(i=0;i<3;i++){ n=(int16_t)dec(s->karma[i])-borrow; borrow=n<0; if(borrow)n+=100; s->karma[i]=bcd((uint8_t)n); } /* Original checks the high byte, not carry. */ if(s->karma[2]==0x99) s->karma[0]=s->karma[1]=s->karma[2]=0; return !(s->karma[0]|s->karma[1]|s->karma[2]); }
