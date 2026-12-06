#include <assert.h>
#include <stdio.h>
#include <gb/gb.h>
#include "audio.h"
#include "audio_queue.h"
#include "audio_stream.h"
#include "audio_timer.h"

uint8_t TAC_REG,TIMA_REG,TMA_REG,IF_REG;
uint8_t NR10_REG,NR11_REG,NR12_REG,NR13_REG,NR14_REG;
uint8_t NR21_REG,NR22_REG,NR23_REG,NR24_REG;
uint8_t NR30_REG,NR32_REG,NR33_REG,NR34_REG;
uint8_t NR42_REG,NR43_REG,NR44_REG,NR50_REG,NR51_REG,NR52_REG;
uint8_t AUD3WAVE[16];
void audio_timer_isr(void);

void set_interrupts(uint8_t flags){
    assert(flags==(VBL_IFLAG|TIM_IFLAG));
    IF_REG=0;
}

static unsigned period;
static uint8_t interrupt_on_publish;
static unsigned tick(uint8_t latency,uint8_t overrun){
    unsigned elapsed=period;
    period=256u-TMA_REG;
    TIMA_REG=TMA_REG+latency;
    IF_REG=overrun?TIM_IFLAG:0;
    audio_timer_isr();
    return elapsed;
}

void audio_mock_before_critical(void){
    if(interrupt_on_publish){
        interrupt_on_publish=0;
        tick(0,0);
    }
}

static void check_frame(const volatile AudioQueue *queue,const AudioStream *stream){
    uint8_t i;
    assert(queue->head!=queue->tail);
    for(i=0;i<3u;++i)assert(queue->frames[queue->tail].voice[i]==stream->voice[i]);
}

static void test_synthetic_gain(void){
    /* Three frames: start two pulses and wave, change their waveforms at
       constant pitch, then release. No track assets or retrigger flags. */
    audio_music_queue.tail=audio_fx_queue.tail=0;
    audio_music_queue.head=audio_fx_queue.head=3;
    audio_music_queue.frames[0]=(AudioFrame){{0x2a34,0x2a34,0x0a34}};
    audio_music_queue.frames[1]=(AudioFrame){{0x4a34,0x4a34,0x2a34}};
    audio_music_queue.frames[2]=(AudioFrame){{0,0,0}};
    audio_fx_queue.frames[0]=audio_fx_queue.frames[1]=audio_fx_queue.frames[2]=(AudioFrame){{0,0,0}};
    audio_reset_mixer=1;
    tick(0,0);
    assert(NR11_REG==0x40u&&NR21_REG==0x40u&&NR32_REG==0x40u);
    assert(NR12_REG==0x90u&&NR22_REG==0x80u);
    tick(0,0);
    assert(NR11_REG==0x80u&&NR21_REG==0x80u&&NR32_REG==0x20u);
    assert(NR12_REG==0x90u&&NR22_REG==0x80u);
    assert(!(NR14_REG&0x80u)&&!(NR24_REG&0x80u));
    tick(0,0);
    assert(!(NR12_REG|NR22_REG|NR32_REG|NR42_REG));
    puts("Synthetic waveform changes preserve pulse gain and avoid pulse retriggers");
}

int main(void){
    unsigned i,elapsed=0,cursor;
    AudioStream music,fx;
    audio_stream_start(&music,1);
    audio_stream_start(&fx,0);
    audio_reset();
    audio_service();
    audio_timer_start();
    assert(TAC_REG==TACF_START && AUD3WAVE[1]==0x23);
    period=256u-TIMA_REG;

    /* Irregular foreground service, including gaps near the queue capacity. */
    cursor=14;
    for(i=1;i<=15000u;++i){
        if(i==20u){audio_request(10);audio_stream_start(&fx,10);}
        if(i==22u)audio_request(1);
        if(i==37u){audio_request(4);audio_stream_start(&music,4);}
        if(i==44u){audio_request(7);audio_stream_start(&fx,7);}
        if(i==20u||i==37u||i==44u||i==cursor){
            audio_service();
            cursor=i+1u+i%13u;
        }
        audio_stream_tick(&music);
        audio_stream_tick(&fx);
        check_frame(&audio_music_queue,&music);
        check_frame(&audio_fx_queue,&fx);
        elapsed+=tick(i%4u,0);
        assert(period==163u||period==164u);
        if(i%50u==0)assert(elapsed==8192u*(i/50u));
    }
    assert(audio_timer_diagnostics.ticks==15000u);
    assert(!audio_timer_diagnostics.queue_underruns && !audio_timer_diagnostics.missed_ticks);
    assert(audio_timer_diagnostics.latency_max==3u);

    audio_service();
    for(i=0;i<20u;++i){audio_stream_tick(&music);audio_stream_tick(&fx);tick(0,0);}
    assert(audio_timer_diagnostics.queue_underruns==5u);
    assert(audio_music_queue.debt==5u && audio_fx_queue.debt==5u);
    assert(!(NR12_REG|NR22_REG|NR32_REG|NR42_REG));
    audio_service();
    audio_stream_tick(&music);
    audio_stream_tick(&fx);
    check_frame(&audio_music_queue,&music);
    check_frame(&audio_fx_queue,&fx);
    tick(8,1);
    assert(audio_timer_diagnostics.latency_last==8u && audio_timer_diagnostics.latency_max==8u);
    assert(audio_timer_diagnostics.missed_ticks==1u);

    audio_service();
    for(i=0;i<15u;++i){audio_stream_tick(&music);audio_stream_tick(&fx);tick(0,0);}
    assert(audio_music_queue.head==audio_music_queue.tail);
    /* Interrupt after foreground writes the payload, before it publishes head. */
    interrupt_on_publish=1;
    audio_service();
    assert(!interrupt_on_publish && audio_timer_diagnostics.queue_underruns==6u);
    audio_stream_tick(&music);
    audio_stream_tick(&fx);
    audio_stream_tick(&music);
    audio_stream_tick(&fx);
    check_frame(&audio_music_queue,&music);
    check_frame(&audio_fx_queue,&fx);

    audio_request(5);
    audio_stream_start(&music,0);
    check_frame(&audio_music_queue,&music);
    check_frame(&audio_fx_queue,&music);
    tick(0,0);
    assert(!(NR12_REG|NR22_REG|NR32_REG|NR42_REG));
    audio_reset();
    audio_stream_start(&music,1);
    audio_stream_tick(&music);
    check_frame(&audio_music_queue,&music);
    puts("50 Hz timer, queue timing, command replacement, underrun recovery and diagnostics passed");
    /* A sword request must replace all three main voices, not overlay one. */
    {
        unsigned combat_ticks=0,main_ticks=0;
        uint16_t underruns=audio_timer_diagnostics.queue_underruns, missed=audio_timer_diagnostics.missed_ticks;
        audio_reset();audio_service();audio_timer_start();period=256u-TIMA_REG;
        audio_stream_start(&music,1);audio_stream_start(&fx,0);
        for(i=0;i<9800u;++i){
            if(i==300u||i==3000u){audio_request(6);audio_stream_start(&music,6);}
            if(i==350u||i==3050u)audio_request(6);
            if(i==360u||i==3060u){audio_request(10);audio_stream_start(&fx,10);}
            if(i==1700u||i==4400u){audio_request(1);audio_stream_start(&music,1);}
            audio_service();audio_stream_tick(&music);audio_stream_tick(&fx);
            check_frame(&audio_music_queue,&music);check_frame(&audio_fx_queue,&fx);
            if(music.id==6)++combat_ticks;else ++main_ticks;
            tick(0,0);
        }
        assert(combat_ticks==2800u&&main_ticks==7000u);
        assert(audio_timer_diagnostics.queue_underruns==underruns&&audio_timer_diagnostics.missed_ticks==missed);
        puts("9800 ticks: exclusive battle/main tracks, repeated requests, SFX and loop wrap passed");
    }
    test_synthetic_gain();
}
