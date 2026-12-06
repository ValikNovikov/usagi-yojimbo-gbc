#include "game_random.h"
/* Original $3A03. Carry after EOR is preserved, then rotates are chained. */
uint8_t game_random(GameRandom *r){uint8_t a,c,n,i;
 c=r->high>>7;a=(uint8_t)((r->high<<1)^r->low);
 for(i=0;i<2;i++){n=a>>7;a=(uint8_t)((a<<1)|c);c=n;}
 n=r->extra&1u;r->extra=(uint8_t)((r->extra>>1)|(c<<7));c=n;
 n=r->high&1u;r->high=(uint8_t)((r->high>>1)|(c<<7));c=n;
 r->low=(uint8_t)((r->low>>1)|(c<<7));return a;
}
