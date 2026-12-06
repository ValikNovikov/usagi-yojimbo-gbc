#ifndef USAGI_AUDIO_QUEUE_H
#define USAGI_AUDIO_QUEUE_H
#include <stdint.h>

#define AUDIO_QUEUE_SIZE 16u
#define AUDIO_QUEUE_MASK (AUDIO_QUEUE_SIZE - 1u)

typedef struct {
    uint16_t voice[3];
} AudioFrame;

/* Foreground publishes head last. The ISR releases a slot by advancing tail. */
typedef struct {
    AudioFrame frames[AUDIO_QUEUE_SIZE];
    uint8_t head,tail;
    uint16_t debt;
} AudioQueue;

extern volatile AudioQueue audio_music_queue,audio_fx_queue;
extern volatile uint8_t audio_reset_mixer;

#endif
