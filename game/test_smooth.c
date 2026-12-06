#include <assert.h>
#include <stdio.h>
#include "smooth.h"
int main(void){uint16_t phase=0;uint32_t i,ticks=0;uint8_t f;uint16_t prev=100,cur=104;
 for(i=0;i<32768u;i++){ticks+=smooth_tick(&phase);assert(phase<SMOOTH_PERIOD);f=smooth_fraction(phase);assert(smooth_position(prev,cur,f)>=prev&&smooth_position(prev,cur,f)<=cur);}
 assert(ticks==27431u&&phase==0);assert(smooth_position(100,104,128)==102);assert(smooth_position(104,100,128)==102);assert(smooth_position(100,500,128)==500);assert(smooth_position(500,100,128)==100);assert(smooth_delta(-4,128)==-2);
 for(i=0;i<256;i++){
  assert(smooth_relative(100,105,40,45,(uint8_t)i)==60);
  assert(smooth_relative(100,105,40,44,(uint8_t)i)==(i<128?60:61));
  assert(smooth_relative(105,100,44,40,(uint8_t)i)==(i<128?61:60));
 }
 assert(smooth_relative(100,500,40,440,128)==60);
 printf("V15 scheduler: %lu logic ticks per 32768 display frames; interpolation and teleport guards passed\n",(unsigned long)ticks);return 0;}
