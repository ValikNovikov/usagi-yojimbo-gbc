#ifndef MOCK_WORLD_GB_H
#define MOCK_WORLD_GB_H
#include <stdint.h>
extern uint8_t LCDC_REG,VBK_REG,SCX_REG;
void set_bkg_tiles(uint8_t,uint8_t,uint8_t,uint8_t,const uint8_t *);
void set_bkg_data(uint8_t,uint8_t,const uint8_t *);
void move_bkg(uint8_t,uint8_t);
#endif
