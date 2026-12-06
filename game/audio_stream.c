#include "audio_stream.h"
#include "audio_data.h"
#ifdef USAGI_GBC
#include <gb/gb.h>
#endif
#include <string.h>
/* Fixed bank: copy a seven-byte record, restoring the caller's bank before returning. */
static void read_record(const AudioTrack *t,uint16_t index,uint8_t *out){
 const AudioPart *p=&audio_parts[t->part+index/AUDIO_CHUNK_RECORDS];
 const uint8_t *src=p->data+(index%AUDIO_CHUNK_RECORDS)*7u;
#ifdef USAGI_GBC
 uint8_t previous=CURRENT_BANK;SWITCH_ROM(p->bank);memcpy(out,src,7);SWITCH_ROM(previous);
#else
 memcpy(out,src,7);
#endif
}
void audio_stream_start(AudioStream *s,uint8_t id){memset(s,0,sizeof(*s));if(id<=15)s->id=id;}
void audio_stream_tick(AudioStream *s){uint8_t raw[7],i;const AudioTrack *t;
 if(!s->id)return;
 for(i=0;i<3;i++)s->voice[i]&=0xefffu;
 if(s->left){--s->left;return;}
 t=&audio_tracks[s->id];
 if(s->next>=t->count){if(t->loop==65535u){audio_stream_start(s,0);return;}s->next=t->loop;}
 read_record(t,s->next++,raw);s->left=raw[0]-1u;
 for(i=0;i<3;i++)s->voice[i]=(uint16_t)(raw[1+2*i]|((uint16_t)raw[2+2*i]<<8));
}
