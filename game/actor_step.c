#include "actor_step.h"
void actor_step(ActorStep *s,uint8_t packed){
 static const uint8_t delays[4]={9,3,6,7};
 uint8_t magnitude=packed&31u;
 s->delay=delays[packed>>6];
 s->vertical=(packed&32u)?(s->vertical<magnitude?0u:(uint8_t)(s->vertical-magnitude)):(uint8_t)(s->vertical+magnitude);
 s->cursor=(uint16_t)(s->cursor+1u);
}
