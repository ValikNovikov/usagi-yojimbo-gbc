#include <gb/gb.h>
#include <gb/cgb.h>
#include <stdint.h>
#include "scene_assets.h"
#include "v3_player.h"
#include "actor.h"
#include "stats.h"
#include "hud.h"
#ifdef ENABLE_REPLAY
#include "replay.h"
#endif
#include "battle.h"
#include "battle_render.h"
#include "live.h"
#include "talk_ui.h"
#include "dialogue.h"
static Stats stats;
#ifdef ENABLE_REPLAY
static uint8_t replay_mode, replay_kind, replay_paused;
#endif
static uint8_t live_mode, live_ok, battle_mode;
static Battle battle;
static uint8_t talking,talk_selector;

static ActorPosition actor = {96,80};
static uint8_t camera = 16, facing_left, walk_phase, sword, attack, tick_acc, previous;
static void draw_player(uint8_t pose) {
    uint8_t i, column;
    int16_t left;
    int16_t base = (int16_t)actor.world - camera - (facing_left ? 24 : 16);
    for(i=0;i<10;i++) {
        column = i % 5;
        if(facing_left) column = 4-column;
        left = base + column*8;
        if(left < -7 || left > 159) hide_sprite(i);
        else {
            set_sprite_tile(i, pose*20u+i*2u);
            set_sprite_prop(i, S_BANK | (facing_left ? S_FLIPX : 0));
            move_sprite(i, (uint8_t)(left+8), (uint8_t)(112-16+(i>=5 ? 16:0)));
        }
    }
}
void main(void) {
    uint8_t keys, pressed, pose=0, moving, normalized;
    int8_t delta;
    DISPLAY_OFF;
    SPRITES_8x16;
    VBK_REG=0;
    set_bkg_data(0,SCENE_TILE_COUNT,scene_tiles);
    set_bkg_tiles(0,0,32,18,scene_map);
    VBK_REG=1;
    fill_bkg_rect(0,0,32,18,0);
    set_sprite_data(0,200,usagi_tiles);
    VBK_REG=0;
    set_bkg_palette(0,1,scene_palette);
    set_sprite_palette(0,1,usagi_palette);
    stats_reset(&stats);
    hud_init();
    talk_init();
    hud_draw(&stats);
    move_bkg(camera,0);
    draw_player(0);
    SHOW_BKG; SHOW_SPRITES; DISPLAY_ON;
    while(1) {
        wait_vbl_done();
        tick_acc+=50;
        if(tick_acc<60) continue;
        tick_acc-=60;
        keys=joypad();
        pressed=keys & (uint8_t)~previous;
        previous=keys;
        /* Explicit dialogue viewer for recovered NPC text. Not the original
         * NPC trigger or payment flow; no stats are changed by this viewer. */
        if(talking){
            if(pressed & (J_B|J_START|J_SELECT)){talking=0;talk_close();hud_draw(&stats);}
            else if(pressed & J_A){talk_selector=(uint8_t)((talk_selector+1u)%42u);talk_open(talk_selector);}
            continue;
        }
        if(live_mode && (pressed & J_SELECT)){talking=1;talk_selector=0;talk_open(talk_selector);continue;}
#ifdef ENABLE_REPLAY
        if(pressed & J_SELECT) {
            if(!replay_mode){if(battle_mode){battle_render_end();battle_mode=0;}if(live_mode){live_end();live_mode=0;}replay_mode=1;replay_kind=0;replay_paused=0;replay_begin(replay_kind);hud_mode(1);}
            else {replay_end();replay_mode=0;stats_reset(&stats);hud_mode(0);hud_draw(&stats);}
        }
        if(replay_mode){
            if(pressed & J_RIGHT){replay_kind^=1;replay_begin(replay_kind);replay_paused=0;hud_mode(replay_kind+1);}
            if(pressed & J_START){replay_begin(replay_kind);replay_paused=0;}
            if(pressed & J_A)replay_paused^=1;
            if(!replay_paused && replay_tick(&stats))hud_draw(&stats);
            continue;
        }
#endif
        if(pressed & J_DOWN){
            if(live_mode){live_end();live_mode=0;}
            battle_mode^=1;
            if(battle_mode){battle_reset(&battle);battle_render_begin();actor.world=96;camera=16;facing_left=walk_phase=attack=0;sword=1;stats_reset(&stats);hud_mode(5);}
            else{battle_render_end();stats_reset(&stats);hud_mode(0);}
            hud_draw(&stats);
        }
        if((pressed & J_UP)&&!battle_mode){live_mode^=1;if(live_mode){live_begin();live_ok=1;hud_mode(3);}else{live_end();hud_mode(0);}hud_draw(&stats);}
        if(pressed & J_START) {
            actor.world=96; camera=16; facing_left=walk_phase=sword=attack=0;
            stats_reset(&stats); if(battle_mode){battle_reset(&battle);battle_render_begin();sword=1;hud_mode(5);} if(live_mode){live_begin();live_ok=1;hud_mode(3);} hud_draw(&stats);
        }
        if(battle_mode&&!stats.hp){battle_render(&battle,camera);continue;}
        if(!attack && (pressed & J_B)) sword^=1;
        if(!attack && sword && (pressed & J_A)) attack=12;
        moving=0; delta=0;
        /* GBC joypad -> original active-low CIA direction bits. Facing 0
         * preserves world direction for this adapted player controller. */
        normalized=player_normalize((uint8_t)~((keys&J_UP?1u:0u)|(keys&J_DOWN?2u:0u)|(keys&J_LEFT?4u:0u)|(keys&J_RIGHT?8u:0u)|(keys&J_A?16u:0u)),255,0);
        if(attack) {
            /* Three selected sheet poses, provisional sequence; delay values
             * 3/3/6 come from the observed actor delay table. */
            pose=attack>9 ? USAGI_ATTACK_UP : (attack>6 ? USAGI_ATTACK_HIT : USAGI_ATTACK_END);
            --attack;
        } else {
            if((normalized & 8u) && !(normalized & 4u)) {
                facing_left=0;
                if(actor.world<238) delta=2;
            } else if(normalized & 4u) {
                facing_left=1;
                if(actor.world>16) delta=-2;
            }
            if(delta) { actor_move(&actor,camera,delta,1); moving=1; }
            /* Scene bounds and camera policy are GBC adaptations, not C64 level logic. */
            if(moving && !sword) { pose=USAGI_WALK_1+((walk_phase/3u)&3u); if(++walk_phase==12) walk_phase=0; }
            else { walk_phase=0; pose=sword ? USAGI_DRAWN : USAGI_IDLE; }
        }
        camera=actor.world>80 ? (uint8_t)(actor.world-80) : 0;
        if(camera>96) camera=96;
        move_bkg(camera,0);
        draw_player(pose);
        if(battle_mode){
            uint8_t hp=stats.hp,k0=stats.karma[0],k1=stats.karma[1],k2=stats.karma[2];
            /* Strike is triggered once when the provisional player animation reaches contact. */
            battle_tick(&battle,&stats,actor.world,camera,facing_left,(uint8_t)delta,(uint8_t)(attack==8));
            battle_render(&battle,camera);
            if(battle.last_stop)hud_mode(6);else hud_mode(5);
            if(hp!=stats.hp || k0!=stats.karma[0] || k1!=stats.karma[1] || k2!=stats.karma[2] || battle.last_stop)hud_draw(&stats);
        }
        if(live_mode){uint8_t ok=live_tick(actor.world,camera,(uint8_t)delta);if(ok!=live_ok){live_ok=ok;hud_mode(ok?3:4);hud_draw(&stats);}}
    }
}
