#include <gb/gb.h>
#include "audio.h"
#include "audio_queue.h"
#include "audio_stream.h"
#pragma bank 5

volatile AudioQueue audio_music_queue,audio_fx_queue;
volatile uint8_t audio_reset_mixer;
static AudioStream music,fx;

static void write_frame(volatile AudioQueue *queue,uint8_t head,const AudioStream *stream){
    uint8_t i;
    for(i=0;i<3u;++i)queue->frames[head].voice[i]=stream->voice[i];
}

static void fill(volatile AudioQueue *queue,AudioStream *stream){
    uint8_t head,next,budget=AUDIO_QUEUE_SIZE;
    while(budget--){
        head=queue->head;
        next=(head+1u)&AUDIO_QUEUE_MASK;
        if(next==queue->tail)break;
        audio_stream_tick(stream);
        write_frame(queue,head,stream);
        /* An underrun during decode also consumes this frame's time slot. */
        CRITICAL {
            if(queue->debt)--queue->debt;
            else queue->head=next;
        }
    }
}

void audio_service(void) USAGI_BANKED {
    fill(&audio_music_queue,&music);
    fill(&audio_fx_queue,&fx);
}

static void replace(volatile AudioQueue *queue,const AudioStream *stream){
    /* Caller holds interrupts off. Discard only the affected stream. */
    write_frame(queue,0,stream);
    queue->tail=0;
    queue->debt=0;
    queue->head=1;
}

static void restart(uint8_t id){
    audio_stream_start(&music,id);
    audio_stream_tick(&music);
    audio_stream_start(&fx,0);
    CRITICAL {
        replace(&audio_music_queue,&music);
        replace(&audio_fx_queue,&fx);
        audio_reset_mixer=1;
    }
}

void audio_reset(void) USAGI_BANKED {
    restart(1);
    audio_service();
}

void audio_request(uint8_t id) USAGI_BANKED {
    if(id==5){
        restart(0);
        fill(&audio_music_queue,&music);
        fill(&audio_fx_queue,&fx);
    }else if((id>=1&&id<=4)||id==6){
        if(music.id==id)return;
        audio_stream_start(&music,id);
        audio_stream_tick(&music);
        CRITICAL {replace(&audio_music_queue,&music);audio_reset_mixer=1;}
        fill(&audio_music_queue,&music);
    }else if(id>=7&&id<=15){
        audio_stream_start(&fx,id);
        audio_stream_tick(&fx);
        CRITICAL {replace(&audio_fx_queue,&fx);}
        fill(&audio_fx_queue,&fx);
    }
}
