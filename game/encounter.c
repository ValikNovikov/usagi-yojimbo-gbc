#include "encounter.h"
uint8_t encounter_attack_extended(EncounterActor actors[4],uint8_t attacker,const uint8_t operands[7],uint16_t *cursor,uint8_t upward){
 uint8_t target,end,branch; EncounterActor *a,*b;
 if(attacker>=4)return 0;
 a=&actors[attacker];target=(a->body.flags&0x80u)?1:0;end=target?4:1;
 for(;target<end;target++){
  b=&actors[target];
  if(!combat_hit(&a->body,&b->body,operands[1],a->reach)){
   uint8_t y=(uint8_t)(a->body.vertical+operands[1]),lo,hi;
   if(!upward||!(b->body.flags&0x40u)||!(b->body.kind_flags&8u)||b->body.vertical<=y||(uint8_t)(b->body.vertical-y)>upward)continue;
   combat_horizontal(&a->body,&b->body,&lo,&hi);
   if(!(lo<a->reach&&a->reach<=hi))continue;
  }
  b->body.flags|=8;b->reaction=operands[2];b->pending_damage=operands[0];
  branch=operands[0]>=b->health?5:3;
  *cursor=(uint16_t)(operands[branch]|((uint16_t)operands[branch+1]<<8));return 1;
 }
 *cursor=(uint16_t)(*cursor+7);return 0;
}

uint8_t encounter_attack(EncounterActor actors[4],uint8_t attacker,const uint8_t operands[7],uint16_t *cursor){return encounter_attack_extended(actors,attacker,operands,cursor,0);}
