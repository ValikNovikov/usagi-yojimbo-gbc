#ifndef USAGI_AUDIO_STREAM_H
#define USAGI_AUDIO_STREAM_H
#include <stdint.h>
typedef struct {uint8_t bank;const uint8_t *data;} AudioPart;
typedef struct {uint8_t part;uint16_t count,loop;} AudioTrack;
typedef struct {uint16_t next,voice[3];uint8_t id,left;} AudioStream;
void audio_stream_start(AudioStream *s,uint8_t id);
void audio_stream_tick(AudioStream *s);
#endif
