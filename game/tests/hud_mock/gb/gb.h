#ifndef MOCK_GB_H
#define MOCK_GB_H
#include <stdint.h>
extern uint8_t LCDC_REG,VBK_REG,LYC_REG,LY_REG,STAT_REG,WY_REG,WX_REG;
void set_bkg_data(uint8_t,uint8_t,const uint8_t *);
void fill_win_rect(uint8_t,uint8_t,uint8_t,uint8_t,uint8_t);
void set_win_tiles(uint8_t,uint8_t,uint8_t,uint8_t,const uint8_t *);
void set_sprite_data(uint8_t,uint8_t,const uint8_t *);
void set_sprite_palette(uint8_t,uint8_t,const uint16_t *);
#endif
