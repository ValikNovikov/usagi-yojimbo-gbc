#include "actor_command.h"
#include "live_data.h"
#include <assert.h>
#include <stdio.h>
static uint8_t read_script(void *c,uint16_t a,uint8_t *v){(void)c;if(a<LIVE_BASE||a>=LIVE_END)return 0;*v=live_script[a-LIVE_BASE];return 1;}
int main(void){ActorScript s=LIVE_INITIAL;unsigned i;for(i=0;i<200;i++){if(!actor_script_next(&s,320,416,6,read_script,0))break;assert(s.frame.frame<14);}assert(i>=4);printf("%u live NPC frame records completed; next cursor $%04x\n",i,s.frame.step.cursor);return 0;}
