#pragma bank 54
#include "portrait_upload_impl.h"
#include "portrait_alternate_data.h"
uint8_t portrait_upload_alt(uint8_t key,uint8_t base) USAGI_BANKED {
 if(key>=sizeof(portrait_present)||!portrait_present[key])return 0;
 portrait_write(portrait_tiles[key],base,0);return 1;
}

uint8_t portrait_upload_avatar_alt(uint8_t key) USAGI_BANKED {
 if(key>=sizeof(portrait_present)||!portrait_present[key])return 0;
 avatar_write(portrait_tiles[key]);return 1;
}
