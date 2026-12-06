#include <gb/gb.h>
#include <gb/cgb.h>
#include <stdint.h>
#include <string.h>
#include "sprite_render.h"
#define USAGI_IDLE 0
#include "actor.h"
#include "audio.h"
#include "audio_timer.h"
#include "stats.h"
#include "hud.h"
#include "hud_raster.h"
#include "smooth.h"
#include "battle.h"
#include "battle_render.h"
#include "world.h"
#include "world_render.h"
#include "dialogue.h"
#include "talk_ui.h"
#include "pause_overlay.h"
#include "checkpoint_sram.h"
#include "terrain.h"
#include "player_action.h"
#include "player_action_render.h"
#ifndef USAGI_DIRECT_BOOT
#include "title.h"
#endif
#pragma bank 56
void stack_watermark_init(void);
Stats stats;
static Battle battle;
World world;
static ActorPosition actor;
PlayerAction action;
static uint16_t camera;
static uint8_t facing_left,talking,move_chord;
uint8_t sword;
uint16_t tick_acc;
static uint16_t previous_player,previous_camera;
static int16_t previous_y,current_y;
static void render_scene(void){
 uint8_t fraction=smooth_fraction(tick_acc);
 uint16_t view=smooth_position(previous_camera,camera,fraction);
 uint16_t pos=(uint16_t)(view+smooth_relative(previous_player,actor.world,previous_camera,camera,fraction));
 int16_t y=previous_y+smooth_delta(current_y-previous_y,fraction);
 uint8_t blanked=world_render_tick(view);sprite_frame_start();sprite_hud_emit();
 player_action_render_at(&action,pos,view,y);
 battle_render_smooth(&battle,view,world.camera,fraction,previous_camera,camera);sprite_frame_end_at((uint8_t)view);
 if(blanked){hud_commit_frame();DISPLAY_ON;}
}
#define DIRECTION_KEYS (J_UP|J_DOWN|J_LEFT|J_RIGHT)
#define ACTION_KEYS (J_A|DIRECTION_KEYS)
static volatile uint8_t sampled_keys,pending_pressed,pending_chord,pending_direction;
uint8_t death_tick;
volatile uint8_t game_paused;
static uint8_t pause_requested,pause_overlay_active,pause_keys_ready;
static uint8_t pause_confirming_load;
volatile uint8_t pause_selection;

static void sample_input(void) NONBANKED {
 uint8_t keys,pressed;
 hud_raster_vbl();
 keys=joypad();pressed=keys&(uint8_t)~sampled_keys;
 if((pressed&J_A)&&!(pending_pressed&J_A))pending_chord=keys;
 if((pressed&DIRECTION_KEYS)&&!(pending_pressed&DIRECTION_KEYS))pending_direction=keys;
 pending_pressed|=pressed;
 sampled_keys=keys;
}
static void initialize_area_view(uint8_t choose_camera){
 audio_service();
 hud_raster_stop();DISPLAY_OFF;
 actor.relative=(uint8_t)(actor.world-camera);
 player_action_begin(&action,actor,facing_left,battle.player_vertical,0,0);
 previous_player=actor.world;previous_camera=camera;
 previous_y=current_y=(int16_t)terrain_render_y(terrain_at(actor.world,world.camera,facing_left).height,battle.player_vertical)-163;
 if(choose_camera){camera=world_view_camera_for(&world,actor.world);previous_camera=camera;}
 world_render_init(camera);battle_render_begin();hud_init();talk_init();hud_draw(&stats,&battle,actor.world,camera);sprite_frame_start();sprite_hud_emit();sprite_player_pose(USAGI_IDLE,actor.world,camera,0,128+current_y);sprite_frame_end();
 hud_raster_start();SHOW_BKG;SHOW_SPRITES;DISPLAY_ON;
}
static void show_area(void){
 actor.world=96;actor.relative=96;facing_left=sword=tick_acc=0;
 talking=move_chord=death_tick=pause_requested=0;pause_confirming_load=0;
 battle.player_vertical=20;battle.player_sword=0;
 camera=0;
 initialize_area_view(1);
}
static void reset_game(void){world_reset(&world,&battle);stats_reset(&stats);audio_reset();show_area();}

static uint8_t save_rejection(void){
 uint8_t i;
 if(!stats.hp||death_tick||world.finished)return PAUSE_MESSAGE_UNAVAILABLE;
 if(talking||battle.dialogue_selector!=255u)return PAUSE_MESSAGE_DIALOGUE;
 if(battle.route_request)return PAUSE_MESSAGE_TRANSITION;
 if(battle.camera_hold)return PAUSE_MESSAGE_CAMERA;
 for(i=0;i<BATTLE_SLOTS;i++)if(battle.enemy[i].script.frame.flags&64u)return PAUSE_MESSAGE_COMBAT;
 return PAUSE_MESSAGE_NONE;
}

static void capture_checkpoint(SaveCheckpoint *save){
 save->area=world.area;save->world_x=actor.world;save->world_camera=world.camera;
 save->world_y=battle.player_vertical;save->facing=facing_left;save->currency=stats.ryo;
 save->payment_gate=stats.payment_gate;memcpy(save->karma,stats.karma,sizeof(save->karma));
 save->progression=world.route;save->random[0]=battle.random.high;save->random[1]=battle.random.low;save->random[2]=battle.random.extra;
}

static void restore_checkpoint(const SaveCheckpoint *save){
 const AreaMeta *meta;
 const WorldEvent *event;
 uint16_t frontier;
 uint8_t i;
 /* Callers obtain records through checkpoint_load(), which validates bounds. */
 meta=area_meta(save->area);
 world_reset(&world,&battle);
 world_enter(&world,&battle,save->area);
 memset(battle.enemy,0,sizeof(battle.enemy));
 world.camera=save->world_camera;world.route=(uint8_t)save->progression;
 frontier=(uint16_t)(meta->start+40u+(save->world_camera+7u)/8u);
 if(frontier>meta->end)frontier=meta->end;
 world.column=frontier;world.next_event=0;world.spawned=world.dropped=0;world.finished=0;
 for(i=0;i<meta->event_count;i++){
  event=area_event(save->area,i);
  if(!event||event->column>=frontier)break;
  world.next_event=(uint8_t)(i+1u);
 }
 stats.hp=SAVE_HEALTH_MAX;stats.ryo=save->currency;stats.payment_gate=save->payment_gate;
 memcpy(stats.karma,save->karma,sizeof(stats.karma));
 actor.world=save->world_x;actor.relative=(uint8_t)(save->world_x-save->world_camera);
 facing_left=save->facing;sword=0;tick_acc=0;talking=move_chord=death_tick=pause_requested=0;
 battle.player_vertical=save->world_y;battle.player_flags=0xc0u;
 battle.player_sword=0;battle.player_damage_disabled=0;battle.player_pending=0;
 battle.player_reaction=0;battle.route_request=0;battle.dialogue_selector=255u;
 battle.random.high=save->random[0];battle.random.low=save->random[1];battle.random.extra=save->random[2];
 camera=save->world_camera;
 if(world.route==2u)area_ramp_terrain((uint16_t)(world.camera/8u),terrain_local_column(actor.world,world.camera,facing_left));
 initialize_area_view(0);
}
#ifndef USAGI_DIRECT_BOOT
static void menu_and_reset(uint8_t entry){
 SaveCheckpoint saved;
 hud_raster_stop();audio_reset();
 title_run(entry);
 /* Title graphics overwrite BG bank 0; invalidate its two persistent glyph caches. */
 hud_invalidate();talk_invalidate();
 if(title_choice==TITLE_CHOICE_CONTINUE&&checkpoint_load(&saved))restore_checkpoint(&saved);
 else reset_game();
 /* Discard menu input edges, including a Start press held into gameplay. */
 CRITICAL {sampled_keys=joypad();pending_pressed=0;pending_chord=0;pending_direction=0;}
}
#endif
static void run_game(void) BANKED {
 uint8_t keys,pressed,relative_input,transition,action_sound,was_armed;int16_t y_offset;Terrain ground;
 DISPLAY_OFF;cpu_fast();SPRITES_8x16;
 disable_interrupts();
 stack_watermark_init();
 add_VBL(sample_input);
 enable_interrupts();
 /* Player uses VRAM bank 1; all streamed background tiles are bank 0. */
 sprite_player_init();
#ifdef USAGI_DIRECT_BOOT
 reset_game();
 audio_timer_start();
#else
 audio_reset();
 audio_service();
 audio_timer_start();
 menu_and_reset(TITLE_ENTRY_BOOT);
#endif
 while(1){
  audio_service();wait_vbl_done();
  if(game_paused){
   if(!pause_overlay_active&&!talking&&stats.hp&&!death_tick&&!world.finished&&pause_overlay_acquire()){
    pause_overlay_active=1;pause_selection=0;pause_keys_ready=0;pause_overlay_draw(pause_selection);
    if(!checkpoint_available())pause_overlay_message(PAUSE_MESSAGE_NO_SAVE);
   }
   CRITICAL {pressed=pending_pressed;pending_pressed=0;keys=sampled_keys;}
   if(!pause_overlay_active)continue;
   if(!pause_keys_ready){
    if(!keys)pause_keys_ready=1;
    continue;
   }
   if(pause_confirming_load){
    if(pressed&J_B){pause_confirming_load=0;pause_overlay_message(PAUSE_MESSAGE_NONE);continue;}
    if(pressed&J_A){
     SaveCheckpoint saved;
     if(checkpoint_load(&saved)){
      pause_overlay_release();pause_overlay_active=0;pause_confirming_load=0;game_paused=0;
      restore_checkpoint(&saved);
      CRITICAL {sampled_keys=joypad();pending_pressed=0;pending_chord=0;pending_direction=0;}
      continue;
     }
     pause_confirming_load=0;pause_overlay_message(PAUSE_MESSAGE_LOAD_FAILED);continue;
    }
    if(pressed&J_START){
     pause_overlay_release();pause_overlay_active=0;pause_confirming_load=0;game_paused=0;
     CRITICAL {sampled_keys=joypad();pending_pressed=0;pending_chord=0;pending_direction=0;}
    }
    continue;
   }
   if(pressed&(J_START|J_B)){
    pause_overlay_release();pause_overlay_active=0;game_paused=0;
    CRITICAL {sampled_keys=joypad();pending_pressed=0;pending_chord=0;pending_direction=0;}
    continue;
   }
   if(pressed&J_UP){pause_selection=pause_selection?pause_selection-1u:2u;pause_overlay_draw(pause_selection);}
   if(pressed&J_DOWN){pause_selection=(pause_selection+1u)%3u;pause_overlay_draw(pause_selection);}
   if(pressed&J_A){
    if(pause_selection==0u){
     pause_overlay_release();pause_overlay_active=0;game_paused=0;
     CRITICAL {sampled_keys=joypad();pending_pressed=0;pending_chord=0;pending_direction=0;}
    }else if(pause_selection==1u){
     SaveCheckpoint saved;
     uint8_t message=save_rejection();
     if(message==PAUSE_MESSAGE_NONE){
      capture_checkpoint(&saved);
      message=checkpoint_store(&saved)?PAUSE_MESSAGE_SAVED:PAUSE_MESSAGE_SAVE_FAILED;
     }
     pause_overlay_message(message);
    }else if(checkpoint_available()){
     pause_confirming_load=1;pause_keys_ready=0;pause_overlay_message(PAUSE_MESSAGE_CONFIRM_LOAD);
    }else pause_overlay_message(PAUSE_MESSAGE_NO_SAVE);
   }
   continue;
  }
  if(pause_requested&&!talking){
   pause_requested=0;
   if(stats.hp&&!death_tick&&!world.finished){game_paused=1;continue;}
  }
  if(!smooth_tick(&tick_acc)){
   if(stats.hp&&!world.finished)render_scene();
   continue;
  }
  CRITICAL {
   keys=sampled_keys;
   pressed=pending_pressed;
   /* Preserve the sample that raised A even when rendering spans a VBlank. */
   if(pressed&J_A)keys=(keys&(uint8_t)~ACTION_KEYS)|(pending_chord&ACTION_KEYS);
   else if(action.kind==PLAYER_ACTION_NONE&&(pressed&DIRECTION_KEYS))
    keys=(keys&(uint8_t)~DIRECTION_KEYS)|(pending_direction&DIRECTION_KEYS);
   pending_pressed=0;
  }
  if((pressed&J_START)&&death_tick>PLAYER_DEATH_TICKS){
#ifdef USAGI_DIRECT_BOOT
   reset_game();
#else
   menu_and_reset(TITLE_ENTRY_GAME_OVER);
#endif
   continue;
  }
  if(pressed&J_START){
   if(stats.hp&&!death_tick&&!world.finished){
    if(talking)pause_requested=1;
    else game_paused=1;
   }
   continue;
  }
  if((pressed&J_SELECT)&&(stats.hp||death_tick>PLAYER_DEATH_TICKS)){
#ifdef USAGI_DIRECT_BOOT
   reset_game();
#else
   menu_and_reset(TITLE_ENTRY_RESTART);
#endif
   continue;
  }
  if(world.finished)continue;
  battle_render_snapshot(&battle,world.camera);
  previous_player=actor.world;previous_camera=camera;previous_y=current_y;
  if(!stats.hp){
   if(death_tick<PLAYER_DEATH_TICKS){
    uint8_t blanked=0;
    ground=terrain_at(actor.world,world.camera,facing_left);
    y_offset=(int16_t)terrain_render_y(ground.height,action.frame.step.vertical)-163;
    if(!death_tick)blanked=world_render_tick(camera);
    sprite_frame_start();sprite_hud_emit();
    player_death_render((int16_t)(actor.world-camera)-16,y_offset,death_tick);
    ++death_tick;
    battle_render_world(&battle,camera,world.camera);sprite_frame_end_at((uint8_t)camera);
    if(blanked){hud_commit_frame();DISPLAY_ON;}
    }
   else if(death_tick==PLAYER_DEATH_TICKS){++death_tick;sprite_frame_start();sprite_hud_emit();battle_render_world(&battle,camera,world.camera);sprite_frame_end();talk_game_over();}
   continue;
  }
  if(action.kind==PLAYER_ACTION_NONE||action.kind==PLAYER_ACTION_MOVE){
   if((pressed&J_A)&&!(move_chord&J_A))move_chord=keys&ACTION_KEYS;
   else if(action.kind==PLAYER_ACTION_NONE&&(pressed&DIRECTION_KEYS)&&!move_chord)
    move_chord=keys&DIRECTION_KEYS;
   if(pressed&J_B)player_action_toggle(&action);
  }
  if(move_chord)keys=(keys&(uint8_t)~ACTION_KEYS)|move_chord;
  relative_input=player_normalize((uint8_t)~((keys&J_UP?1u:0u)|(keys&J_DOWN?2u:0u)|(keys&J_LEFT?4u:0u)|(keys&J_RIGHT?8u:0u)|(keys&J_A?16u:0u)),255,facing_left);
  player_action_tick(&action,world.camera,relative_input,battle.camera_speed,&battle,&stats,0);
  if(action.dispatched)move_chord=0;
  was_armed=sword;
  facing_left=action.frame.flags&1u;sword=action.armed;action_sound=action.sound;action.sound=0;
  if(action.frame.position.world>=world_pixel_width())action.frame.position.world=world_pixel_width()-1u;
  actor=action.frame.position;
  battle.player_input=relative_input;battle.player_vertical=action.frame.step.vertical;battle.player_sword=sword;
  battle.player_damage_disabled=!action.damage_enabled;
  world_apply_route(&world,&battle,actor.world,facing_left);
  ground=terrain_at(actor.world,world.camera,facing_left);
  if(action.framed){
   uint8_t reaction=terrain_reaction(ground,battle.player_vertical,action.frame.flags);
   if(!reaction&&(keys&J_UP)&&!world.route)reaction=terrain_near_route(actor.world,world.camera,facing_left,battle.player_vertical,action.frame.flags);
   /* These terrain selectors lead to the recovered $76/$75 player scripts. */
   if(reaction==11u||reaction==13u){
    battle.player_reaction=reaction;battle.player_flags|=8u;
   }
  }
  world_follow(&world,&battle,actor.world);
  camera=world_view_camera_for(&world,actor.world);
  battle_tick_actors(&battle,&stats,actor.world,world.camera,facing_left,action.frame.delta);
  if(battle.sound_request&&battle.sound_request!=1u&&battle.sound_request!=6u)
   audio_request(battle.sound_request);
  battle.sound_request=0;
  if(action_sound&&action_sound!=1u&&action_sound!=6u)audio_request(action_sound);
  /* Equipment state is authoritative even if a recovered script omits music. */
  if(stats.hp&&was_armed!=sword)audio_request(sword?6u:1u);
  if(!stats.hp){
   if(action.defeated&&(action.frame.step.cursor==0x69dbu||action.frame.step.cursor==0x6a10u))death_tick=PLAYER_DEATH_TICKS;
   if(action_sound!=4)audio_request(4);
   talking=0;talk_close();hud_init();hud_draw(&stats,&battle,actor.world,camera);
   continue;
  }
  world_apply_route(&world,&battle,actor.world,facing_left);
  transition=world_transition(&world,&battle,actor.world);
  if(transition==WORLD_ENTERED){if(sword)audio_request(1);show_area();continue;}
  if(transition==WORLD_FINISHED){hud_draw_top(&stats,&battle,actor.world,camera);hud_clear_enemy(stats.hp);audio_request(4);battle_render_end();sprite_frame_start();sprite_hud_emit();sprite_frame_end();talk_ending();continue;}
  current_y=(int16_t)terrain_render_y(ground.height,battle.player_vertical)-163;
  if(battle.dialogue_selector!=255){talk_open(battle.dialogue_selector,battle.dialogue_passive?TALK_PASSIVE_TICKS:battle.dialogue_timer);battle.dialogue_selector=255;talking=1;}
  else if(talking)talking=talk_tick();
  hud_draw(&stats,&battle,actor.world,camera);
  render_scene();
 }
}

void main(void) NONBANKED { run_game(); }
