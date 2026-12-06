#include <gb/gb.h>
#include <gb/cgb.h>
#include "actor_command.h"
#include "live_data.h"
#include "live.h"
static const ActorScript initial=LIVE_INITIAL;
static ActorScript npc;
static uint8_t cached,stopped;
static const uint16_t palette[]={0,32767,RGB(12,8,0),0};
static uint8_t read_script(void *ctx,uint16_t addr,uint8_t *out){(void)ctx;if(addr<LIVE_BASE||addr>=LIVE_END)return 0;*out=live_script[addr-LIVE_BASE];return 1;}
void live_end(void){uint8_t j;for(j=10;j<16;j++)hide_sprite(j);}
void live_begin(void){npc=initial;cached=255;stopped=0;set_sprite_palette(2,1,palette);live_end();}
uint8_t live_tick(uint16_t player,uint8_t camera,uint8_t player_offset){
 uint8_t j,col,frame;int16_t x,y;
 if(!stopped){if(npc.frame.step.delay)--npc.frame.step.delay;else if(!actor_script_next(&npc,(uint16_t)(LIVE_WORLD_BASE+camera),(uint16_t)(LIVE_WORLD_BASE+player),player_offset,read_script,0))stopped=1;}
 frame=npc.frame.frame;if(frame>=14){stopped=1;live_end();return 0;}
 if(cached!=frame){VBK_REG=0;set_sprite_data(64,12,live_tiles[frame]);cached=frame;}
 for(j=0;j<6;j++){col=j%3;if(npc.frame.flags&1)col=2-col;
 x=(int16_t)(npc.frame.position.world-LIVE_WORLD_BASE)-camera-12+col*8;
 y=96-(int16_t)(npc.frame.step.vertical-20)/2+16*(j/3);
 if(x < -7 || x>159 || y < -15 || y>135){hide_sprite(10+j);continue;}
 set_sprite_tile(10+j,64+j*2);set_sprite_prop(10+j,2|((npc.frame.flags&1)?S_FLIPX:0));move_sprite(10+j,(uint8_t)(x+8),(uint8_t)(y+16));}
 return !stopped;
}
