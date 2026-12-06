#include "world.h"
#include "actor_spawn.h"
#include "terrain.h"
#include <string.h>

#ifdef USAGI_GBC
#pragma bank 7
#endif
uint8_t world_event_count(void) USAGI_BANKED {return area_meta(area_current())->event_count;}
const WorldEvent *world_event(uint8_t i) USAGI_BANKED {return area_event(area_current(),i);}
uint16_t world_pixel_width(void) USAGI_BANKED {return (uint16_t)(area_columns(area_current())*8u);}
uint16_t world_camera_limit(const World *w) USAGI_BANKED {uint16_t n=area_columns(w->area);return w->route==2u?w->camera:(n>40u?(uint16_t)((n-40u)*8u):0u);}
void world_spawn_column(World *w,Battle *b,uint16_t column,uint16_t camera) USAGI_BANKED {const WorldEvent *e;const AreaMeta *a=area_meta(w->area);
 if(!a)return;
 while(w->next_event<a->event_count){e=area_event(w->area,w->next_event);if(!e||(column>>8)!=(e->column>>8)||(uint8_t)column<(uint8_t)e->column)return;
  ++w->next_event;if(!actor_spawn(b,e->type,e->spawn_x,e->target_offset,camera)){++w->dropped;return;}++w->spawned;
 }
}
void world_enter(World *w,Battle *b,uint8_t area) USAGI_BANKED {const AreaMeta *a=area_meta(area);uint16_t c;GameRandom rng=b->random;uint16_t received=b->hits_received,landed=b->hits_landed;uint8_t mood=b->hud_portrait,previous=b->hud_previous;if(!a)return;
 memset(w,0,sizeof(*w));memset(b,0,sizeof(*b));w->area=area;area_select(area);w->column=a->start;b->player_flags=0xc0;b->player_vertical=20;b->dialogue_selector=255;b->hud_portrait=(mood>=33u&&mood<=36u)?mood:33u;b->hud_previous=(previous>=33u&&previous<=36u)?previous:33u;b->area_mode=a->mode;b->random=rng;b->hits_received=received;b->hits_landed=landed;
 /* $5B05 invokes the generator and $5AC0 during the first forty columns. */
 for(c=a->start;c<a->start+40u;c++){world_spawn_column(w,b,c,0);++w->column;}
}
void world_reset(World *w,Battle *b) USAGI_BANKED {memset(b,0,sizeof(*b));actor_seed_random(b);world_enter(w,b,AREA_FIRST_PLAYABLE);}
void world_follow(World *w,Battle *b,uint16_t player) USAGI_BANKED {const AreaMeta *a=area_meta(w->area);uint16_t desired=player>160u?(uint16_t)(player-160u):0u,limit,max;
 if(!a||w->finished)return;
 max=world_camera_limit(w);
 if(b->camera_hold)desired=w->camera;
 if(desired>max)desired=max;
 if(desired<w->camera)desired=w->camera;
 if(desired>w->camera+2u)desired=(uint16_t)(w->camera+2u);
 b->camera_speed=(uint8_t)(desired-w->camera);w->camera=desired;limit=(uint16_t)(a->start+40u+(w->camera+7u)/8u);if(limit>a->end)limit=a->end;
 if(w->route==2u)limit=w->column;
 while(w->column<limit){world_spawn_column(w,b,w->column,w->camera);++w->column;}
}
static uint16_t view_within(uint16_t player,uint16_t width){
 uint16_t c=player>80u?(uint16_t)(player-80u):0u;
 uint16_t limit=width>160u?(uint16_t)(width-160u):0u;
 return c>limit?limit:c;
}
uint16_t world_view_camera(uint16_t player) USAGI_BANKED {return view_within(player,world_pixel_width());}
/* The 160px GBC viewport is a presentation crop of the original 320px
   generated window. Never reveal precomputed scenery that C64 has not
   generated yet, especially after the $76 route stops the generator. */
uint16_t world_view_camera_for(const World *w,uint16_t player) USAGI_BANKED {
 const AreaMeta *a=area_meta(w->area);uint16_t columns;
 if(!a||w->column<=a->start)return 0;
 columns=(uint16_t)(w->column-a->start);
 if(columns>area_columns(w->area))columns=area_columns(w->area);
 return view_within(player,(uint16_t)(columns*8u));
}
void world_apply_route(World *w,Battle *b,uint16_t player,uint8_t facing) USAGI_BANKED {
 uint8_t request=b->route_request;
 if(!request)return;
 b->route_request=0;
 w->route=request;
 if(request==2u)
  area_ramp_terrain(w->camera/8u,terrain_local_column(player,w->camera,facing));
}
uint8_t world_transition(World *w,Battle *b,uint16_t player) USAGI_BANKED {const AreaMeta *a=area_meta(w->area);uint8_t next,flags;if(!a||w->finished)return WORLD_STAY;
 world_apply_route(w,b,player,b->player_flags&1u);
 /* Original $59BB checks $AE first. Otherwise it waits for generated end,
    sprite 0 X high nonzero, low >= $28, and no $20 blocking actor flag.
    GBC uses the logical C64-relative X, not the narrower display viewport. */
 flags=(uint8_t)(b->player_flags|b->enemy[0].script.frame.flags|b->enemy[1].script.frame.flags);
 if(w->route!=1u){uint16_t rel=(uint16_t)(player-w->camera);if(w->route!=2u&&w->column<a->end)return WORLD_STAY;if(flags&32u||rel<296u||rel>=512u)return WORLD_STAY;}
 next=w->route?a->alternate:a->next;
 if(next==AREA_NONE){w->finished=1;return WORLD_FINISHED;}
 world_enter(w,b,next);return WORLD_ENTERED;
}
