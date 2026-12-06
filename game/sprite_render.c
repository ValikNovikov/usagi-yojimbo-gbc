#include <gb/gb.h>
#include <gb/cgb.h>
#include "sprite_render.h"
#include "portrait.h"
#include "hud_raster.h"
#pragma bank 2
#include "player_large_graphics.h"
#include <string.h>
#define SPRITE_CELLS_MAX 32u
#define OAM_COUNT 40u
#define SCANLINE_LIMIT 10u
uint8_t hud_portrait_base=HUD_OBJ_TILE_BASE;
uint8_t hud_text_base=HUD_TEXT_ALT_BASE;
static uint8_t used,player_cache;
static uint8_t frame_oam[160];
static uint8_t scanline_count[144];
static uint32_t player_mask;
static const uint16_t player_palette[]={0,0,32767,22827};

void sprite_frame_start(void) USAGI_BANKED {
    used=0;
    memset(scanline_count,0,sizeof(scanline_count));
}

#if defined(USAGI_GBC) && defined(__SDCC)
/* Copy 160 bytes while interrupts are masked. Only the frame publisher
 * calls this. Unrolling reduces the time the audio and VBlank IRQs wait. */
static void copy_shadow_oam(void) __naked {
    __asm
        ld hl, #_frame_oam
        ld de, #_shadow_OAM
        ld b, #20
    1$:
        ld a, (hl+)
        ld (de), a
        inc de
        ld a, (hl+)
        ld (de), a
        inc de
        ld a, (hl+)
        ld (de), a
        inc de
        ld a, (hl+)
        ld (de), a
        inc de
        ld a, (hl+)
        ld (de), a
        inc de
        ld a, (hl+)
        ld (de), a
        inc de
        ld a, (hl+)
        ld (de), a
        inc de
        ld a, (hl+)
        ld (de), a
        inc de
        dec b
        jr nz, 1$
        ret
    __endasm;
}
#endif

/* Publish a complete OAM frame, never let VBlank DMA see half a frame. */
static void publish_frame(uint8_t with_scroll,uint8_t scroll) {
#ifdef USAGI_GBC
    uint8_t bytes=used*4u;
    if(bytes<sizeof(frame_oam))memset(frame_oam+bytes,0,sizeof(frame_oam)-bytes);
    CRITICAL {
#ifdef __SDCC
        copy_shadow_oam();
#else
        memcpy((void *)shadow_OAM,frame_oam,sizeof(frame_oam));
#endif
        if(with_scroll)hud_scroll_pending=scroll;
        hud_scroll_valid=with_scroll;
        hud_frame_pending=1;
    }
#else
    uint8_t i;(void)with_scroll;(void)scroll;for(i=0;i<OAM_COUNT;i++){
        if(i>=used){hide_sprite(i);continue;}
        set_sprite_tile(i,frame_oam[i*4u+2u]);
        set_sprite_prop(i,frame_oam[i*4u+3u]);
        move_sprite(i,frame_oam[i*4u+1u],frame_oam[i*4u]);
    }
#endif
}

void sprite_frame_end(void) USAGI_BANKED {publish_frame(0,0);}
void sprite_frame_end_at(uint8_t scroll) USAGI_BANKED {publish_frame(1,scroll);}

/* These bounded loops run for each visible 8x16 row or cache cell.
 * SDCC SM83 call(1) passes the pointer in DE and the second byte in A. */
#ifdef __SDCC
static uint8_t cell_nonzero(const uint8_t *cell) __sdcccall(1) __naked {
    (void)cell;
    __asm
        ld h, d
        ld l, e
        ld b, #8
    1$:
        ld a, (hl+)
        or a, (hl)
        inc hl
        or a, (hl)
        inc hl
        or a, (hl)
        inc hl
        ret nz
        dec b
        jr nz, 1$
        ret
    __endasm;
}

static uint8_t row_capacity(const uint8_t *first,uint8_t count) __sdcccall(1) __naked {
    (void)first;
    (void)count;
    __asm
        ld b, a
        ld h, d
        ld l, e
        ld c, #0
    1$:
        ld a, (hl+)
        cp a, c
        jr c, 2$
        ld c, a
    2$:
        dec b
        jr nz, 1$
        ld a, #10
        sub a, c
        ret
    __endasm;
}

static void add_row(uint8_t *first,uint8_t count,uint8_t accepted) __sdcccall(1) __naked {
    (void)first;
    (void)count;
    (void)accepted;
    __asm
        ld b, a
        ldhl sp, #2
        ld c, (hl)
        ld h, d
        ld l, e
    1$:
        ld a, (hl)
        add a, c
        ld (hl+), a
        dec b
        jr nz, 1$
        pop hl
        inc sp
        jp (hl)
    __endasm;
}
#else
static uint8_t cell_nonzero(const uint8_t *cell) {
    uint8_t i;
    for(i=0;i<32u;++i)if(cell[i])return 1;
    return 0;
}

static uint8_t row_capacity(const uint8_t *first,uint8_t count) {
    uint8_t max=0;
    do {if(*first>max)max=*first;++first;}while(--count);
    return SCANLINE_LIMIT-max;
}

static void add_row(uint8_t *first,uint8_t count,uint8_t accepted) {
    do {*first+++=accepted;}while(--count);
}
#endif

uint32_t sprite_upload(uint8_t base,uint8_t cells,const uint8_t *data){
    uint8_t j,run=0;
    uint32_t mask=0,bit=1u;
    if(!data||cells>SPRITE_CELLS_MAX||(base&1u)||base+cells*2u>256u)return 0;
    VBK_REG=1;
    for(j=0;j<cells;++j,bit<<=1){
        const uint8_t *cell=data+(uint16_t)j*32u;
        if(cell_nonzero(cell)){
            mask|=bit;
            ++run;
        }else if(run){
            set_sprite_data(base+(j-run)*2u,run*2u,cell-(uint16_t)run*32u);
            run=0;
        }
    }
    if(run)set_sprite_data(base+(cells-run)*2u,run*2u,data+(uint16_t)(cells-run)*32u);
    VBK_REG=0;
    return mask;
}

void sprite_emit(uint8_t base,uint8_t cols,uint8_t rows,uint32_t mask,int16_t left,int16_t top,uint8_t facing,uint8_t palette){
    uint16_t cells=(uint16_t)cols*rows;
    uint8_t row,attr,*entry;
    int16_t y,first_x,step;
    if(!cols||cells>SPRITE_CELLS_MAX||(base&1u)||base+cells*2u>256u)return;
    if(left< -255||left>159||top< -511||top>135)return;
    first_x=facing?left+(cols-1u)*8:left;
    step=facing?-8:8;
    attr=S_BANK|palette|(facing?S_FLIPX:0);
    entry=frame_oam+used*4u;
    for(row=0,y=top;row<rows&&used<OAM_COUNT&&mask;++row,y+=16){
        uint8_t c,start,lines,capacity,accepted=0;
        uint8_t *first;
        int16_t x=first_x;
        if(y< -15||y>135){
            base+=cols*2u;
            if(cols==32u)mask=0;else mask>>=cols;
            continue;
        }
        start=y<0?0:(uint8_t)y;
        first=scanline_count+start;
        lines=(uint8_t)(y+16>144?144:y+16)-start;
        capacity=row_capacity(first,lines);
        if(capacity>OAM_COUNT-used)capacity=OAM_COUNT-used;
        for(c=0;c<cols&&accepted<capacity;++c,base+=2u,mask>>=1,x+=step){
            if(!(mask&1u)||(uint16_t)(x+7)>166u)continue;
            *entry++=(uint8_t)(y+16);
            *entry++=(uint8_t)(x+8);
            *entry++=base;
            *entry++=attr;
            ++accepted;
        }
        if(c<cols){
            uint8_t remaining=cols-c;
            base+=remaining*2u;
            if(remaining==32u)mask=0;else mask>>=remaining;
        }
        if(accepted){
            used+=accepted;
            add_row(first,lines,accepted);
        }
    }
}
void sprite_player_init(void) USAGI_BANKED {player_cache=255;set_sprite_palette(0,1,player_palette);}
void sprite_player_pose(uint8_t pose,uint16_t world,uint16_t camera,uint8_t facing,int16_t foot) USAGI_BANKED {if(pose>=10u)pose=0;if(player_cache!=pose){player_mask=sprite_upload(0,18,player_large[pose]);player_cache=pose;}sprite_emit(0,6,3,player_mask,(int16_t)(world-camera)-24,foot-48,facing,0);}

/* HUD rows are fully on-screen and every tile is present. Share the exact
 * scanline budget with actors while avoiding clipping and mask decoding. */
static void emit_hud_row(uint8_t base,uint8_t x,uint8_t y,uint8_t count){
    uint8_t *first=scanline_count+y;
    uint8_t *entry=frame_oam+used*4u;
    uint8_t capacity=row_capacity(first,16u),i;
    if(count>capacity)count=capacity;
    if(count>OAM_COUNT-used)count=OAM_COUNT-used;
    if(!count)return;
    add_row(first,16u,count);
    used+=count;
    for(i=0;i<count;++i){
        *entry++=y+16u;
        *entry++=x+8u;
        *entry++=base;
        *entry++=S_BANK|HUD_OBJ_PALETTE;
        x+=8u;
        base+=2u;
    }
}

/* Scene code reserves these top scanlines and OAM entries before actors. */
void sprite_hud_emit(void) USAGI_BANKED {
    emit_hud_row(hud_portrait_base,0,0,3);
    emit_hud_row(hud_portrait_base+6u,0,16,3);
    emit_hud_row(hud_text_base,24,0,6);
}
