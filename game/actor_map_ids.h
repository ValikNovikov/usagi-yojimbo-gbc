#ifndef ACTOR_MAP_IDS_H
#define ACTOR_MAP_IDS_H
#include <stdint.h>
static uint8_t actor_map_id(uint16_t addr){switch(addr){
case 0x7034u:return 0;
case 0x77bau:return 1;
case 0x6c80u:return 2;
case 0x6b3fu:return 3;
case 0x74f1u:return 4;
case 0x784fu:return 5;
case 0x7546u:return 6;
case 0x6cedu:return 7;
case 0x6dd2u:return 8;
case 0x7063u:return 9;
case 0x7338u:return 10;
case 0x7349u:return 11;
case 0x7398u:return 12;
case 0x73b7u:return 13;
case 0x761du:return 14;
case 0x7703u:return 15;
case 0x7750u:return 16;
case 0x786fu:return 17;
case 0x7899u:return 18;
case 0x78cdu:return 19;
case 0x78e3u:return 20;
case 0x6ae7u:return 21;
case 0x6b03u:return 22;
case 0x735au:return 23;
case 0x7379u:return 24;
default:return 255;}}
#endif
