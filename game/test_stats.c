#include "stats.h"
#include <assert.h>
#include <stdio.h>
int main(void){ Stats s; stats_reset(&s); assert(s.hp==9 && s.ryo==3 && s.karma[0]==2); stats_damage(&s,2); assert(s.hp==7); stats_damage(&s,2); assert(s.hp==5); stats_damage(&s,6); assert(s.hp==0); assert(stats_pay(&s) && s.ryo==2 && s.payment_gate==0x86); stats_karma_add(&s,0x10); assert(s.karma[0]==0x12); assert(!stats_karma_sub(&s,0x10) && s.karma[0]==2); assert(stats_karma_sub(&s,2)); assert(stats_karma_sub(&s,1)); s.karma[0]=0x99; stats_karma_add(&s,1); assert(s.karma[0]==0 && s.karma[1]==1); assert(!stats_karma_sub(&s,1) && s.karma[0]==0x99 && !s.karma[1]); s.payment_gate=0; assert(!stats_pay(&s) && s.ryo==2); puts("stats tests passed"); }
