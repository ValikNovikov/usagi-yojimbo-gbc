#include "world.h"
#include "reference/tools/mos6502/mos6502.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static uint8_t original[65536],ram[65536];
static uint8_t rd(void *c,uint16_t a){(void)c;return ram[a];}
static void wr(void *c,uint16_t a,uint8_t v){(void)c;ram[a]=v;}
static MosBus bus={0,rd,wr,0};
static uint16_t word(uint16_t lo,uint16_t hi){return (uint16_t)(ram[lo]|((uint16_t)ram[hi]<<8));}
static void w16(uint16_t a,uint16_t v){ram[a]=(uint8_t)v;ram[a+1]=(uint8_t)(v>>8);}
static void compare_unit(const BattleUnit *u,uint8_t slot){
 const ActorScript *a=&u->script;
 assert(a->frame.flags==ram[0x62 + slot]);
 assert(a->frame.position.world==word(0x56 + slot,0x5a + slot));
 assert(a->frame.step.vertical==ram[0x5e + slot]);
 assert(a->frame.step.delay==ram[0x26c8 + slot]);
 assert(a->frame.step.cursor==word(0x26cc + slot,0x26d0 + slot));
 assert(a->kind_flags==ram[0x6e + slot]);assert(a->field_2718==ram[0x2718 + slot]);
 assert(a->facing_adjust==ram[0x2720 + slot]);assert(u->health==ram[0x2714 + slot]);
 assert(u->width==ram[0x271c + slot]);assert(u->reaction_table==word(0x26d4 + slot,0x26d8 + slot));
 assert(u->color==ram[0x272c + slot]);assert(u->alternate==ram[0x2738 + slot]);
 assert(u->target_world==word(0x2730 + slot,0x2734 + slot));
}
int main(void){unsigned ev,mask,k,m,n=0,slot;int d;FILE *f=fopen("reference/world-initial.ram","rb");assert(f&&fread(original,1,65536,f)==65536);fclose(f);
 /* Verify original event gate, consumption even when full, free slot order,
  * world coords, target position and all table-based actor fields. */
 for(ev=0;ev<world_event_count();ev++)for(mask=0;mask<8;mask++)for(d=-1;d<=1;d++)for(k=0;k<8;k++){
  World w;Battle b;uint16_t col=(uint16_t)(world_event((uint8_t)ev)->column+d),cam=(uint16_t)(k*487u+ev*53u);Mos6502 cpu={{0},0x5ac0,0xfd,0};
  memcpy(ram,original,65536);world_reset(&w,&b);w.next_event=(uint8_t)ev;
  ram[0x62]=0xc0;for(slot=1;slot<=3;slot++){
   uint8_t flags=(mask&(1u<<(slot-1)))?0x40:0;
   ram[0x62 + slot]=flags;b.enemy[slot-1].script.frame.flags=flags;
  }
  ram[0x9f]=(uint8_t)(ev*5);w16(0xa8,col);w16(0xa4,cam);ram[0x1fe]=255;ram[0x1ff]=0x7e;cpu.cpu.p=0x20;
  for(m=0;m<3000&&cpu.pc!=0x7f00&&!cpu.stopped;m++)mos_fallback(&cpu,&bus);
  assert(cpu.pc==0x7f00&&!cpu.stopped);
  world_spawn_column(&w,&b,col,cam);assert(ram[0x9f]==5u*w.next_event);
  for(slot=1;slot<=3;slot++){assert(b.enemy[slot-1].script.frame.flags==ram[0x62 + slot]);if(!(mask&(1u<<(slot-1)))&&(ram[0x62 + slot]&64u))compare_unit(&b.enemy[slot-1],(uint8_t)slot);}
  n++;
 }
 printf("%u original $5AC0 spawn/slot/camera differential cases passed\n",n);
 /* Walk the entire generated route in the continuous model. Clear slots
  * between contacts here to exercise every table record, not to simulate AI. */
 {World w;Battle b;Stats s;uint16_t player;uint8_t previous=0;
 world_reset(&w,&b);stats_reset(&s);s.hp=7;s.ryo=2;s.karma[0]=0x12;
 for(player=96;player<WORLD_PIXEL_WIDTH;player+=2){
  world_follow(&w,&b,player);if(w.next_event!=previous){assert(w.next_event==previous+1);previous=w.next_event;memset(b.enemy,0,sizeof(b.enemy));}
  assert(w.camera<=WORLD_CAMERA_LIMIT);assert(world_view_camera(player)<=WORLD_PIXEL_WIDTH-160u);
 }
 assert(w.next_event==10&&w.spawned==10&&w.dropped==0&&w.column==WORLD_END_COLUMN);
 assert(s.hp==7&&s.ryo==2&&s.karma[0]==0x12);world_follow(&w,&b,96);assert(w.camera==WORLD_CAMERA_LIMIT&&w.next_event==10);
 puts("Full scroll: all 10 original records consumed once; 16-bit camera bounds and persistent stats passed");}
 {
  World w={0};
  Battle b={0};
  uint8_t selected=area_current();
  w.area=AREA_NONE;
  w.column=17;
  b.camera_speed=3;
  world_spawn_column(&w,&b,17,0);
  world_follow(&w,&b,200);
  assert(world_transition(&w,&b,320)==WORLD_STAY);
  assert(w.column==17&&w.next_event==0&&b.camera_speed==3);
  assert(area_current()==selected);
 }
 return 0;}
