#include "audio_stream.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int main(void){
 static const unsigned starts[16]={0,300,100,1000,100,0,100,0,0,0,0,0,0,0,0,0};
 static const unsigned periods[16]={0,5760,3840,1536,5760,0,768,0,0,0,0,0,0,0,0,0};
 static const unsigned lengths[16]={0,6060,3940,2536,5860,5,868,15,9,62,16,11,14,14,8,62};
 unsigned id,i,frames=0;AudioStream s;uint16_t *expected;
 for(id=1;id<=15;id++){
  audio_stream_start(&s,(uint8_t)id);assert(s.id==id);
  expected=calloc(lengths[id]*3,sizeof(uint16_t));assert(expected);
  for(i=0;i<lengths[id];i++){
   uint16_t w;uint8_t kind;
   audio_stream_tick(&s);assert(s.id==id);memcpy(expected+i*3,s.voice,sizeof(s.voice));frames++;
   w=s.voice[2];kind=(uint8_t)((w>>13)&3u);
   if((w&0x0800u)&&kind!=3u){
    if(id==6||(id==1&&i%5760u>=1921u))assert(kind==1u);
    else assert(kind!=1u);
   }
   if(id==6)assert(!s.voice[0]&&!s.voice[1]);
  }
  if(periods[id]){for(i=0;i<periods[id]*2;i++){audio_stream_tick(&s);assert(s.id==id);assert(!memcmp(s.voice,expected+(starts[id]+i%periods[id])*3,sizeof(s.voice)));frames++;}}
  else{audio_stream_tick(&s);assert(!s.id&&!s.voice[0]&&!s.voice[1]&&!s.voice[2]);}
  free(expected);
 }
 audio_stream_start(&s,255);audio_stream_tick(&s);assert(!s.id);
 printf("15 original SID request streams, %u PAL playback ticks, five repeat cycles and ten finite streams verified\n",frames);
 return 0;
}
