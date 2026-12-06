#include <stdint.h>
#define S_BANK 8u
#define S_FLIPX 32u
extern uint8_t VBK_REG;
void hide_sprite(uint8_t i);
void set_sprite_tile(uint8_t i,uint8_t t);
void set_sprite_prop(uint8_t i,uint8_t p);
void move_sprite(uint8_t i,uint8_t x,uint8_t y);
void set_sprite_data(uint8_t a,uint8_t n,const uint8_t *p);
void set_sprite_palette(uint8_t a,uint8_t n,const uint16_t *p);

void set_bkg_data(uint8_t a,uint8_t n,const uint8_t *p);

#ifdef USAGI_GBC
#define BANKED
#define CRITICAL if(1)
extern volatile uint8_t shadow_OAM[160];
#endif
