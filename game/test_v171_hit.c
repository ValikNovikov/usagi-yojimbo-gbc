#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "encounter.h"
int main(void){EncounterActor a[4];uint16_t cur;uint8_t op[7]={2,0,3,0x34,0x12,0x78,0x56};unsigned d;
 for(d=1;d<=40;d++){memset(a,0,sizeof a);a[0].body.flags=0x80;a[0].body.world=100;a[0].body.vertical=20;a[0].reach=45;a[1].body.flags=0x40;a[1].body.kind_flags=8;a[1].body.world=140;a[1].body.width=20;a[1].body.vertical=20+d;a[1].health=5;cur=0;assert(!encounter_attack(a,0,op,&cur));cur=0;assert(encounter_attack_extended(a,0,op,&cur,24)==(d<=24));if(d<=24){assert(a[1].pending_damage==2&&cur==0x1234);} }
 puts("Player sword vertical extension: 40 boundary cases; original unchanged");return 0;}
