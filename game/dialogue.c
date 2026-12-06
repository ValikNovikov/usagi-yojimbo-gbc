#include "dialogue.h"
#ifdef USAGI_GBC
#pragma bank 3
#endif
#include "dialogue_data.h"
#define BASE 0x6172u
#define END 0x6678u
static uint8_t rd(uint16_t a){return dialogue_data[a-BASE];}
uint8_t dialogue_begin(Dialogue *d,uint8_t selector) USAGI_BANKED {uint8_t i=selector&127u;if(i>=42||(!(selector&128u)&&d->cooldown))return 0;d->cursor=(uint16_t)(rd(0x6624u+i)|((uint16_t)rd(0x664eu+i)<<8));return 1;}
uint8_t dialogue_next(Dialogue *d,uint8_t alt,char out[16]) USAGI_BANKED {uint16_t p=BASE;uint8_t n,k,i;out[0]=0;if(d->cursor<0x64a6u||d->cursor>=0x6624u)return 0;n=rd(d->cursor);if(!n)return 0;while(n){if(p>=0x64a6u)return 0;k=rd(p);p+=(uint16_t)((k&127u)+1u);if(!(k&128u))--n;}if(p>=0x64a6u)return 0;/* Original $6124 counts dictionary groups, including leading empty entry. */
/* p now points at selected group, optional words have bit 7 set. */
while(alt&&(rd(p)&128u)){p+=(uint16_t)((rd(p)&127u)+1u);if(p>=0x64a6u)return 0;}
k=rd(p)&127u;if(!k||k>15||p+k>=0x64a6u)return 0;for(i=0;i<k;i++)out[i]=(char)rd(p+1u+i);out[k]=0;++d->cursor;return k;}
uint8_t player_normalize(uint8_t p1,uint8_t p2,uint8_t facing) USAGI_BANKED {uint8_t n=(uint8_t)(~(p1&p2)&31u);if(facing&1u)n=(uint8_t)((n&19u)|((n&4u)<<1)|((n&8u)>>1));return n;}
