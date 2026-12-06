#ifndef USAGI_TEST_TITLE_GB_H
#define USAGI_TEST_TITLE_GB_H
#include <stdint.h>
extern uint8_t LCDC_REG, VBK_REG;
#define DISPLAY_OFF (LCDC_REG &= (uint8_t)~0x80u)
#define DISPLAY_ON  (LCDC_REG |= 0x80u)
#define HIDE_WIN    (LCDC_REG &= (uint8_t)~0x20u)
#define HIDE_SPRITES (LCDC_REG &= (uint8_t)~0x02u)
#define SHOW_BKG    (LCDC_REG |= 0x01u)
#define J_A 0x01u
#define J_B 0x02u
#define J_START 0x04u
#define J_UP 0x08u
#define J_DOWN 0x10u
#define J_LEFT 0x20u
#define J_RIGHT 0x40u
#define CRITICAL if (1)
void set_bkg_tile_xy(uint8_t,uint8_t,uint8_t);
void set_bkg_tiles(uint8_t,uint8_t,uint8_t,uint8_t,const uint8_t *);
void set_bkg_data(uint8_t,uint8_t,const uint8_t *);
void move_bkg(uint8_t,uint8_t);
uint8_t joypad(void);
void wait_vbl_done(void);
#endif
