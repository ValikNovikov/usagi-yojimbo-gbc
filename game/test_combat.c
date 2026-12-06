#include "combat.h"
#include "reference/tools/mos6502/mos6502.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static uint8_t ram[65536];
static uint8_t rd(void *ctx,uint16_t a){(void)ctx;return ram[a];}
static void wr(void *ctx,uint16_t a,uint8_t v){(void)ctx;ram[a]=v;}
static MosBus bus={0,rd,wr,0};
static Mos6502 run(uint16_t pc,uint8_t a,uint8_t x,uint8_t y){Mos6502 m={{0},0,0,0};unsigned i;m.pc=pc;m.cpu.a=a;m.cpu.x=x;m.cpu.y=y;m.cpu.p=0x20;m.sp=0xfd;ram[0x1fe]=0xff;ram[0x1ff]=0x7f;for(i=0;i<256 && m.pc!=0x8000 && !m.stopped;i++)mos_fallback(&m,&bus);assert(m.pc==0x8000 && !m.stopped);return m;}
static void actor(unsigned slot,CombatActor a){ram[0x56 + slot]=(uint8_t)a.world;ram[0x5a + slot]=(uint8_t)(a.world>>8);ram[0x5e + slot]=a.vertical;ram[0x62 + slot]=a.flags;ram[0x6e + slot]=a.kind_flags;ram[0x271c + slot]=a.width;}
static uint32_t seed=17; static uint32_t rnd(void){seed=seed*1664525u+1013904223u;return seed;}
int main(void){FILE *f=fopen("reference/combat-5206.bin","rb");unsigned i;assert(f);assert(fread(ram+0x5206,1,0x159,f)==0x159);fclose(f);
for(i=0;i<100000;i++){CombatActor a,b;uint8_t offset,reach,lo,hi;Mos6502 m;a.world=(uint16_t)rnd();b.world=(uint16_t)(a.world+(int16_t)((rnd()>>16)%1024)-512);a.vertical=(uint8_t)(rnd()>>24);b.vertical=(uint8_t)(rnd()>>24);a.flags=(uint8_t)(rnd()>>24);b.flags=(uint8_t)(rnd()>>24);b.kind_flags=(uint8_t)(rnd()>>24);a.kind_flags=0;a.width=0;b.width=(uint8_t)(rnd()>>24);offset=(uint8_t)(rnd()>>24);reach=(uint8_t)(rnd()>>24);actor(0,a);actor(1,b);ram[0x26c4]=offset;ram[0x50]=offset;
m=run(0x5206,0,1,0);assert(m.cpu.a==combat_distance_class(a.world,offset,b.world));
m=run(0x5259,0,0,1);combat_horizontal(&a,&b,&lo,&hi);assert(m.cpu.x==lo && m.cpu.y==hi);
m=run(0x5323,reach,0,1);assert((m.cpu.p&1u)==combat_hit(&a,&b,offset,reach));}
/* Reconstructed from pre/post registers of damage-contact/history.tsv.gz.
 * Attacker slot 2, player slot 0, reach $2D, vertical offset $1E. */
{ CombatActor a={0x339,0x16,0x61,0,0}, b={0x32c,0x14,0xc0,8,0x23};
assert(combat_hit(&a,&b,0x1e,0x2d));
a.world=0x31b; a.flags=0x60; b.world=0x324;b.vertical=0x15;
assert(!combat_hit(&a,&b,0x1e,0x2d));
a.world=0x339;a.flags=0x61;
assert(combat_hit(&a,&b,0x1e,0x2d)); }
puts("300000 routine comparisons and 3 recorded contact cases passed");return 0;}
