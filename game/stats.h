#ifndef STATS_H
#define STATS_H
#include <stdint.h>
typedef struct { uint8_t hp, ryo, payment_gate, karma[3]; } Stats;
void stats_reset(Stats *s);
void stats_damage(Stats *s, uint8_t damage);
uint8_t stats_pay(Stats *s);
void stats_karma_add(Stats *s, uint8_t bcd);
uint8_t stats_karma_sub(Stats *s, uint8_t bcd);
#endif
