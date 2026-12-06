#include "sprite_render.h"
#include "hud_raster.h"
#include <assert.h>
#include <string.h>
#include <stdio.h>
volatile uint8_t shadow_OAM[160],hud_scroll_pending,hud_scroll_valid,hud_frame_pending;
uint8_t VBK_REG;
void set_sprite_data(uint8_t a,uint8_t n,const uint8_t *p){(void)a;(void)n;(void)p;}
void set_sprite_palette(uint8_t a,uint8_t n,const uint16_t *p){(void)a;(void)n;(void)p;}
int main(void){unsigned i;uint8_t before[160];
 memset((void*)shadow_OAM,0x55,160);memcpy(before,(const void*)shadow_OAM,160);
 sprite_frame_start();sprite_emit(0,1,1,1,10,20,0,0);sprite_hud_emit();
 assert(!memcmp(before,(const void*)shadow_OAM,160)&&!hud_scroll_valid&&!hud_frame_pending);
 sprite_frame_end_at(123);assert(hud_frame_pending&&hud_scroll_valid&&hud_scroll_pending==123);
 assert(shadow_OAM[0]==36&&shadow_OAM[1]==18&&shadow_OAM[2]==0&&shadow_OAM[3]==8);
 for(i=13*4;i<160;i++)assert(!shadow_OAM[i]);
 sprite_frame_start();sprite_frame_end();assert(hud_frame_pending&&!hud_scroll_valid);for(i=0;i<160;i++)assert(!shadow_OAM[i]);
 puts("GBC OAM publication mock: staged frame is invisible until complete commit; scroll queued with commit");return 0;}
