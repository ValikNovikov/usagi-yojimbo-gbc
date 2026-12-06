/* V16 replay-derived fixtures, not the missing historical world-initial fixtures. */
#include "world.h"
#include "actor_spawn.h"
#include "actor_map_ids.h"
#include "world_actor_graphics.h"
#include "reference/tools/mos6502/mos6502.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static uint8_t original[65536],ram[65536];
static uint8_t rd(void*c,uint16_t a){(void)c;return ram[a];}
static void wr(void*c,uint16_t a,uint8_t v){(void)c;ram[a]=v;}
static MosBus bus={0,rd,wr,0};
static uint16_t word(const uint8_t*p){return (uint16_t)(p[0]|((uint16_t)p[1]<<8));}
static void w16(uint16_t a,uint16_t v){ram[a]=(uint8_t)v;ram[a+1]=(uint8_t)(v>>8);}
static void call(Mos6502*m,uint16_t addr){unsigned j;m->pc=addr;m->sp=0xfd;m->cpu.p=0x20;m->stopped=0;ram[0x1fe]=255;ram[0x1ff]=0x7e;for(j=0;j<10000&&m->pc!=0x7f00&&!m->stopped;j++)mos_fallback(m,&bus);assert(m->pc==0x7f00&&!m->stopped);}
static uint16_t actor_word(uint16_t lo,uint16_t hi){return (uint16_t)(ram[lo]|((uint16_t)ram[hi]<<8));}
static void compare_unit(const BattleUnit*u,uint8_t i){const ActorScript*a=&u->script;assert(a->frame.flags==ram[0x62 + i]);assert(a->frame.position.world==actor_word(0x56 + i,0x5a + i));assert(a->frame.step.vertical==ram[0x5e + i]);assert(a->frame.step.delay==ram[0x26c8 + i]);assert(a->frame.step.cursor==actor_word(0x26cc + i,0x26d0 + i));assert(a->kind_flags==ram[0x6e + i]);assert(a->field_2718==ram[0x2718 + i]);assert(a->facing_adjust==ram[0x2720 + i]);assert(u->health==ram[0x2714 + i]);assert(u->width==ram[0x271c + i]);assert(u->reaction_table==actor_word(0x26d4 + i,0x26d8 + i));assert(u->color==ram[0x272c + i]);assert(u->alternate==ram[0x2738 + i]);assert(u->target_world==actor_word(0x2730 + i,0x2734 + i));}
static void test_route_ramp(Mos6502 *cpu){
 static const uint16_t relative_positions[]={0,123,190,295,336};
 unsigned i,f,col;
 for(i=0;i<sizeof(relative_positions)/sizeof(*relative_positions);++i)for(f=0;f<2;f++){
  World w;
  Battle b;
  uint8_t before[41][2],actual[2];
  uint16_t player;
  world_reset(&w,&b);
  w.camera=2967;w.column=411;player=(uint16_t)(w.camera+relative_positions[i]);
  memcpy(ram,original,sizeof(ram));
  w16(0xa4,w.camera);w16(0xa8,w.column);w16(0xaa,area_meta(w.area)->end);
  w16(0x56,player);ram[0x5a]=(uint8_t)(player>>8);ram[0x62]=(uint8_t)(0xc0u|f);ram[0xad]=2;
  for(col=0;col<41;col++){
   area_read_terrain(w.area,(uint16_t)(w.camera/8u+col),before[col]);
   ram[0x5913u+col]=before[col][0];ram[0x593cu+col]=before[col][1];
  }
  cpu->cpu.x=0;call(cpu,0x5078);
  b.route_request=2;
  world_apply_route(&w,&b,player,(uint8_t)f);
  assert(w.route==ram[0xac]&&word(ram+0xaa)==w.column&&!b.route_request);
  world_follow(&w,&b,3500);
  assert(w.camera==2967&&w.column==411&&!b.camera_speed);
  for(col=0;col<41;col++){
   area_read_terrain(w.area,(uint16_t)(w.camera/8u+col),actual);
   assert(actual[0]==ram[0x5913u+col]&&actual[1]==before[col][1]);
  }
  world_enter(&w,&b,1);
  for(col=0;col<41;col++){
   area_read_terrain(w.area,(uint16_t)(2967u/8u+col),actual);
   assert(!memcmp(actual,before[col],2));
  }
 }
}

static void test_contact_exit_guard(Mos6502 *cpu){
 World w;
 Battle b;
 Stats stats;
 BattleUnit *guard=&b.enemy[0];
 unsigned i;
 world_reset(&w,&b);memset(b.enemy,0,sizeof(b.enemy));stats_reset(&stats);
 assert(actor_spawn(&b,12,0,0,0));
 guard->script.frame.position.world=218;guard->script.frame.flags=0x60;
 guard->script.frame.step.cursor=0x6e64;guard->script.frame.step.vertical=21;
 guard->script.frame.step.delay=1;
 memcpy(ram,original,sizeof(ram));
 ram[0x5195]=ram[0x4a4d]=0x60;
 ram[0x62]=0xc0;ram[0x63]=0x60;
 ram[0x56]=180;ram[0x57]=218;ram[0x5a]=ram[0x5b]=0;
 ram[0xa4]=ram[0xa5]=0;ram[0x5f]=21;
 ram[0x26c4]=ram[0x26c5]=0;ram[0x26c9]=1;ram[0x26cd]=0x64;ram[0x26d1]=0x6e;
 ram[0x2721]=guard->script.facing_adjust;
 for(i=0;i<2;i++){
  if(i){guard->script.frame.step.delay=1;ram[0x26c9]=1;}
  cpu->cpu.x=1;call(cpu,0x4916);
  battle_tick_actors(&b,&stats,180,0,0,0);
  assert(guard->script.frame.flags==ram[0x63]);
  assert(guard->script.frame.position.world==actor_word(0x57,0x5b));
  assert(guard->script.frame.step.cursor==actor_word(0x26cd,0x26d1));
 }
 assert((guard->script.frame.flags&0xa0u)==32u);
 for(i=0;i<2;i++){
  w.column=area_meta(w.area)->end;b.route_request=i?2u:0u;
  assert(world_transition(&w,&b,296)==WORLD_STAY);
 }
}

static void test_actor_route_resume(Mos6502 *cpu){
 World w;
 Battle b;
 Stats stats;
 ActorFrame *frame=&b.enemy[0].script.frame;
 world_reset(&w,&b);stats_reset(&stats);
 memset(b.enemy,0,sizeof(b.enemy));
 frame->position.world=96;
 frame->flags=64;
 frame->step.vertical=21;
 frame->step.delay=1;
 frame->step.cursor=0x6a28u;
 b.enemy[0].target_world=UINT16_MAX;
 memcpy(ram,original,sizeof(ram));
 ram[0x5195]=ram[0x4a4d]=0x60;
 ram[0x62]=0xc0;ram[0x63]=64;
 w16(0x56,96);ram[0x57]=96;ram[0x5b]=0;ram[0x5f]=21;
 ram[0x26c5]=0;ram[0x26c9]=1;ram[0x26cd]=0x28;ram[0x26d1]=0x6a;
 w16(0xa4,0);w16(0xa8,w.column);
 cpu->cpu.x=1;call(cpu,0x4916);
 battle_tick_actors(&b,&stats,96,0,0,0);
 assert(b.route_request==2);
 assert(frame->step.cursor==actor_word(0x26cd,0x26d1));
 assert(frame->step.delay==ram[0x26c9]);
}

static void test_shared_random_branch(Mos6502 *cpu){
 unsigned high,seen=0;
 /* Type 20 calls the shared $71CF map-selection routine from $7065. */
 for(high=0;high<=64;high+=64){
  Battle b={0};
  Stats stats;
  BattleUnit *u=&b.enemy[0];
  stats_reset(&stats);
  assert(actor_spawn(&b,20,20,0,0)==1);
  u->script.frame.step.delay=1;
  u->script.frame.step.cursor=0x71cfu;
  u->script.return_cursor=0x7068u;
  b.random.high=(uint8_t)high;
  memcpy(ram,original,sizeof ram);
  ram[0x45a9]=0x60;
  w16(0xa4,0);
  ram[0x56]=80;ram[0x5a]=0;ram[0x62]=0xc0;
  ram[0x57]=160;ram[0x5b]=0;ram[0x5f]=21;ram[0x63]=64;
  ram[0x67]=0;ram[0x6f]=12;
  ram[0x26c5]=0;ram[0x26c9]=1;ram[0x26cd]=0xcf;ram[0x26d1]=0x71;
  ram[0x26f5]=0x68;ram[0x26f9]=0x70;
  ram[0x2721]=u->script.facing_adjust;
  ram[0x2731]=ram[0x2735]=0xff;
  ram[0x3a15]=(uint8_t)high;ram[0x3a16]=ram[0xc1]=0;
  cpu->cpu.x=1;call(cpu,0x4916);
  battle_tick_actors(&b,&stats,80,0,0,0);
  assert(u->graphics_bank==actor_map_id(actor_word(0x2725,0x2729)));
  assert(u->graphics_bank==10||u->graphics_bank==11);
  seen|=1u<<(u->graphics_bank-10u);
 }
 assert(seen==3);
}

static void test_bounty_hunter(Mos6502 *cpu){
 static const uint8_t seeds[]={0x80,0x82,0x84};
 unsigned seed,variants=0;
 for(seed=0;seed<sizeof(seeds);++seed){
  Battle b={0};
  Stats stats;
  World w={.column=248,.camera=1666,.next_event=3,.area=2};
  BattleUnit *u=&b.enemy[0];
  uint16_t player=1832;
  unsigned tick,lines=0;
  area_select(w.area);
  stats_reset(&stats);
  b.player_flags=0xc0;b.player_vertical=20;b.dialogue_selector=255;
  b.random=(GameRandom){seeds[seed],0x80,0xcf};
  memcpy(ram,original,sizeof ram);
  w16(0xa4,w.camera);w16(0xa8,w.column);w16(0x95,0x7ebc);
  ram[0x9f]=0;ram[0x62]=0xc0;ram[0x63]=ram[0x64]=ram[0x65]=0;
  call(cpu,0x5ac0);
  world_spawn_column(&w,&b,w.column,w.camera);
  assert(w.spawned==1&&u->type==23&&u->script.frame.position.world==2042);
  compare_unit(u,1);
  /* Observe the original dialogue and graphics arguments at their output
     routines without running the VIC or dialogue drawing code. */
  ram[0x605a]=ram[0x45a9]=0x60;
  ram[0x3a15]=b.random.high;ram[0x3a16]=b.random.low;ram[0xc1]=b.random.extra;
  ram[0x5e]=20;ram[0x26c4]=0;
  for(tick=0;tick<100;++tick){
   unsigned instructions=0;
   uint8_t selector=255,key=255;
   uint16_t map;
   /* Move the logical camera beyond the actor to exercise $4A9E's cull. */
   if(tick==75){w.camera=2400;player=2560;}
   w16(0xa4,w.camera);
   ram[0x56]=(uint8_t)player;ram[0x5a]=(uint8_t)(player>>8);
   cpu->pc=0x4916;cpu->sp=0xfd;cpu->cpu.p=0x20;cpu->cpu.x=1;cpu->stopped=0;
   ram[0x1fe]=255;ram[0x1ff]=0x7e;
   while(cpu->pc!=0x7f00&&!cpu->stopped&&instructions++<10000){
    if(cpu->pc==0x605a)selector=cpu->cpu.a;
    if(cpu->pc==0x45a9)key=cpu->cpu.a;
    mos_fallback(cpu,&bus);
   }
   assert(cpu->pc==0x7f00&&!cpu->stopped);
   battle_tick_actors(&b,&stats,player,w.camera,0,0);
   compare_unit(u,1);
   if(selector!=255){assert(selector==31&&b.dialogue_selector==selector);++lines;}
   map=actor_word(0x2725,0x2729);
   assert(u->graphics_bank==actor_map_id(map));
   if(map==0x735a)variants|=1u;
   if(map==0x7379)variants|=2u;
   if(key!=255&&(u->script.frame.flags&64u))
    assert(actor_graphic_key(u->graphics_bank,u->script.frame.frame,u->alternate)==key);
   if(tick<3)w.camera+=2;
  }
  assert(lines==1&&!u->script.frame.flags&&!u->stopped);
 }
 assert(variants==3);
 puts("C64 bounty hunter spawn, three approach branches, sprite keys and viewport cull matched");
}

/* Exercise each spawn through the native interpreter with different
 * distances, equipment and signals. This complements the $5AC0 state
 * comparisons below; it does not enumerate every branch of each actor. */
static void exercise_spawn_scripts(void){
 unsigned area,index,mode,records=0;
 for(area=0;area<AREA_COUNT;area++){
  const AreaMeta *meta=area_meta((uint8_t)area);
  for(index=0;index<meta->event_count;index++){
   const WorldEvent *e=area_event((uint8_t)area,(uint8_t)index);
   ++records;
   for(mode=0;mode<6;mode++){
    Battle b={0};
    Stats stats;
    unsigned tick,slot;
    stats_reset(&stats);
    stats.karma[0]=0x99;
    b.player_flags=0xc0;
    b.area_mode=meta->mode;
    b.player_vertical=20;
    b.player_sword=(uint8_t)(mode&1u);
    actor_seed_random(&b);
    assert(actor_spawn(&b,e->type,e->spawn_x,e->target_offset,0));
    for(tick=0;tick<384&&stats.hp&&!b.route_request;tick++){
     uint16_t player=mode<3?(uint16_t)(e->spawn_x*8u+tick%50u):(uint16_t)(160u+tick/2u);
     b.player_input=mode==1?24u:mode==2?18u:(tick&1u?8u:0u);
     if(tick==40&&mode==2)battle_bow(&b,&stats,player,0,4);
     battle_tick_actors(&b,&stats,player,(uint16_t)(tick/4u),0,0);
     for(slot=0;slot<BATTLE_SLOTS;slot++)if(b.enemy[slot].stopped){
      fprintf(stderr,"area %u event %u type %u script $%04X stopped at opcode $%02X\n",
              area,index,b.enemy[slot].type,b.enemy[slot].script.frame.step.cursor,b.last_stop);
      assert(!b.enemy[slot].stopped);
     }
    }
   }
  }
 }
 assert(records==117u);
 printf("%u spawn records ran six bounded behavioral fixtures each\n",records);
}

int main(void){unsigned id,i,j,k,n,events=0,columns=0,spawn_tests=0,gate_tests=0,bank_max=0;FILE *f=fopen("reference/vice-initial.ram","rb");assert(f&&fread(original,1,65536,f)==65536);fclose(f);
 for(id=0;id<AREA_COUNT;id++){
  const AreaMeta*m=area_meta((uint8_t)id);uint16_t config=(uint16_t)(original[0x78e5 + id]|((uint16_t)original[0x78f7 + id]<<8)),p=word(original+config+16);unsigned cols=area_columns((uint8_t)id),size=cols*44+2048;char path[80];uint8_t *raw=malloc(size),used[256]={0},ids[256],tile[16],expected[16],out[34],t[2];assert(raw);sprintf(path,"reference/generated-world-v16/%u.bin",id);f=fopen(path,"rb");assert(f&&fread(raw,1,size,f)==size&&fgetc(f)==EOF);fclose(f);
  assert((m->next==AREA_NONE||area_meta(m->next))&&(m->alternate==AREA_NONE||area_meta(m->alternate)));
  assert(m->start<m->end);
  assert(m->start==word(original+config+20)&&m->end==word(original+config+22)&&m->next==original[config+26]&&m->alternate==original[config+27]&&m->mode==original[config+19]);assert(m->size<16384&&m->tile_count<=144);if(m->size>bank_max)bank_max=m->size;
  for(i=0;i<cols;i++)for(j=4;j<21;j++)used[raw[i*44+j]]=1;
  for(i=0,n=0;i<256;i++)if(used[i]){ids[i]=(uint8_t)(n<128?n:n+16);assert(area_read((uint8_t)id,(uint16_t)(n*16),tile,16));for(j=0;j<8;j++){uint8_t v=raw[cols*44+2048-2048+i*8+j],lo=0,hi=0;for(k=0;k<8;k++){uint8_t q=(uint8_t)((v>>(6-2*(k/2)))&3u);lo=(uint8_t)((lo<<1)|(q&1));hi=(uint8_t)((hi<<1)|(q>>1));}expected[j*2]=lo;expected[j*2+1]=hi;}assert(!memcmp(tile,expected,16));++n;}
  assert(n==m->tile_count);
  for(i=0;i<cols;i++){area_read_column((uint8_t)id,(uint16_t)i,out);area_read_terrain((uint8_t)id,(uint16_t)i,t);for(j=0;j<17;j++){assert(out[j]==ids[raw[i*44+4+j]]);assert(out[17+j]==(raw[i*44+25+j]&7));}assert(!memcmp(t,raw+i*44+42,2));++columns;}
  free(raw);assert(!area_read((uint8_t)id,m->size,out,1));
  for(i=0;i<m->event_count;i++){
   const WorldEvent*e=area_event((uint8_t)id,(uint8_t)i);assert(e&&e->column==((unsigned)original[p+i*5]<<8|original[p+i*5+1])&&e->spawn_x==original[p+i*5+2]&&e->target_offset==original[p+i*5+3]&&e->type==original[p+i*5+4]);
   assert(e->column>=m->start&&e->column<m->end);
   if(i)assert(area_event((uint8_t)id,(uint8_t)(i-1u))->column<=e->column);
   ++events;
   for(j=0;j<8;j++)for(k=0;k<3;k++){
    World w;Battle b;Mos6502 cpu={{0},0,0,0};uint16_t cam=(uint16_t)(k*487u+i*53u),col=(uint16_t)(e->column+(int)k-1);unsigned slot;
    memcpy(ram,original,65536);world_reset(&w,&b);world_enter(&w,&b,(uint8_t)id);memset(b.enemy,0,sizeof(b.enemy));w.next_event=(uint8_t)i;
    ram[0x62]=0xc0;for(slot=1;slot<=3;slot++){uint8_t flags=(j&(1u<<(slot-1)))?0x40:0;ram[0x62+slot]=flags;b.enemy[slot-1].script.frame.flags=flags;}
    w16(0x95,p);ram[0x9f]=(uint8_t)(i*5);w16(0xa8,col);w16(0xa4,cam);call(&cpu,0x5ac0);world_spawn_column(&w,&b,col,cam);assert(ram[0x9f]==5u*w.next_event);
    for(slot=1;slot<=3;slot++){assert(b.enemy[slot-1].script.frame.flags==ram[0x62+slot]);if(!(j&(1u<<(slot-1)))&&(ram[0x62+slot]&64u))compare_unit(&b.enemy[slot-1],(uint8_t)slot);}++spawn_tests;
   }
  }assert(original[p+5*m->event_count]==255);
  /* Original $59BB on valid logical screen X. Boundary and actor flag cases.
     Also exercise immediate and delayed alternate transitions, including terminal records. */
  for(i=0;i<3;i++)for(j=0;j<2;j++)for(k=0;k<3;k++){
   World w;Battle b;Mos6502 cpu={{0},0,0,0};uint16_t rel=(uint16_t)(295+i),col=(uint16_t)(m->end-(k==0));uint8_t actual,expected_result,next;
   world_reset(&w,&b);world_enter(&w,&b,(uint8_t)id);memset(b.enemy,0,sizeof(b.enemy));b.player_flags=(uint8_t)(0xc0|(j?32:0));w.column=col;w.camera=0;w.route=k==2?1:0;
   memcpy(ram,original,65536);w16(0xa8,col);w16(0xaa,m->end);ram[0xae]=k==2;ram[0x1c]=(uint8_t)rel;ram[0x20]=(uint8_t)(rel>>8);ram[0x62]=b.player_flags;ram[0x63]=ram[0x64]=0;call(&cpu,0x59bb);next=k==2?m->alternate:m->next;expected_result=(cpu.cpu.p&1)?(next==255?WORLD_FINISHED:WORLD_ENTERED):WORLD_STAY;actual=world_transition(&w,&b,rel);assert(actual==expected_result);if(actual==WORLD_ENTERED)assert(w.area==next);++gate_tests;
  }
  for(i=0;i<2;i++){World w;Battle b;world_reset(&w,&b);world_enter(&w,&b,(uint8_t)id);memset(b.enemy,0,sizeof(b.enemy));b.player_flags=0xc0;b.route_request=2;assert(world_transition(&w,&b,295)==WORLD_STAY);assert(w.route==2);assert(world_transition(&w,&b,296)==(m->alternate==255?WORLD_FINISHED:WORLD_ENTERED));if(m->alternate!=255)assert(w.area==m->alternate);}
 }
 exercise_spawn_scripts();
 printf("18 area configurations, %u tile/attribute/terrain columns, %u spawn records, largest data bank %u/16384 bytes verified\n",columns,events,bank_max);
 {Mos6502 cpu={{0},0,0,0};test_route_ramp(&cpu);test_contact_exit_guard(&cpu);test_actor_route_resume(&cpu);test_shared_random_branch(&cpu);test_bounty_hunter(&cpu);}
 puts("Original $76 terrain writes, actor resume and the contact-script exit guard matched");
 printf("%u original $5AC0 actor state differential comparisons; %u original $59BB transition gate comparisons\n",spawn_tests,gate_tests);
 /* Traverse the default route; use the original alternate edge in area 16.
    This verifies graph/state transitions, NOT a completed combat playthrough. */
 {World w;Battle b;Stats s;static const uint8_t route[]={1,5,6,15,10,14,11,16,17};world_reset(&w,&b);stats_reset(&s);s.hp=7;s.ryo=2;s.karma[0]=0x12;b.random.high=99;for(i=0;i<sizeof(route);i++){assert(w.area==route[i]);assert(b.random.high==99&&s.hp==7&&s.ryo==2&&s.karma[0]==0x12);w.column=area_meta(w.area)->end;w.camera=world_camera_limit(&w);memset(b.enemy,0,sizeof(b.enemy));b.player_flags=0xc0;if(w.area==16)b.route_request=1;assert(world_transition(&w,&b,(uint16_t)(w.camera+296))==(i==sizeof(route)-1?WORLD_FINISHED:WORLD_ENTERED));}assert(w.finished);puts("Linked default route + alternate edge to area 17; stats and RNG persist across entries");}
 /* Original terminal actor at $785B issues $75 after its countdown. */
 {World w;Battle b;Stats s;uint8_t status=0;world_reset(&w,&b);world_enter(&w,&b,17);stats_reset(&s);assert(w.spawned==2);for(i=0;i<2000&&!w.finished;i++){battle_tick_world(&b,&s,96,0,0,0);status=world_transition(&w,&b,96);}printf("Terminal actor: %u ticks, status %u, last unsupported opcode $%02X\n",i,status,b.last_stop);assert(status==WORLD_FINISHED&&w.finished&&i<2000);}
 /* Start each later area independently and exercise its live spawn/combat path. */
 for(id=6;id<AREA_TERMINAL;++id){
  World w;
  Battle b;
  Stats s;
  uint16_t player=96;
  const AreaMeta *area=area_meta((uint8_t)id);
  world_reset(&w,&b);
  world_enter(&w,&b,(uint8_t)id);
  stats_reset(&s);
  for(i=0;i<512&&s.hp;++i){
   uint8_t moving=player+1u<world_pixel_width();
   player+=moving;
   b.player_input=moving?8u:0u;
   world_follow(&w,&b,player);
   battle_tick_world(&b,&s,player,w.camera,0,moving);
   assert(area_current()==id&&w.column>=area->start&&w.column<=area->end);
   assert(w.next_event<=area->event_count&&w.camera<=world_camera_limit(&w));
  }
 }
 puts("11 isolated later-area spawn and battle scenarios passed");
 return 0;
}
