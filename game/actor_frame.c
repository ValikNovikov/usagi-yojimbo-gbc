#include "actor_frame.h"
uint8_t actor_frame(ActorFrame *a,uint16_t camera,const uint8_t *record,uint8_t size){
 uint8_t frame,delta,n=0; int16_t signed_delta;
 if(!size)return 0;
 frame=record[n++];delta=a->delta;
 if(frame&0x80u){frame&=0x7fu;if(size<3)return 0;delta=record[n++];if(a->flags&1u)delta=(uint8_t)(0u-delta);}
 if(frame>=0x50u || n>=size)return 0;
 a->frame=frame;a->delta=delta;
 signed_delta=delta<128u?delta:(int16_t)delta-256;
 actor_move(&a->position,camera,(int8_t)signed_delta,(uint8_t)(a->flags&0x80u));
 a->step.cursor=(uint16_t)(a->step.cursor+n);
 actor_step(&a->step,record[n]);return 1;
}
