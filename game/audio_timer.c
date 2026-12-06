#include <gb/gb.h>
#include <gb/isr.h>
#include "audio_queue.h"
#include "audio_timer.h"

volatile AudioTimerDiagnostics audio_timer_diagnostics;
static uint8_t phase,source_mask,wave_lead;
static uint16_t previous[4];
static const AudioFrame silence={{0,0,0}};
static const uint8_t wave[16]={0x01,0x23,0x45,0x67,0x89,0xab,0xcd,0xef,0xfe,0xdc,0xba,0x98,0x76,0x54,0x32,0x10};

/* Full-level pulse with a nine-step amplitude, matching NR12=0x90 on
 * the first pulse channel. The original half-level triangle stays intact
 * for the first part of the main theme and all ordinary bass/SFX. */
static void wave_profile(uint8_t lead){
    uint8_t i;
    NR30_REG=0;
    for(i=0;i<16u;++i)AUD3WAVE[i]=lead?(i<8u?0x33u:0xccu):wave[i];
    NR30_REG=0x80;
    wave_lead=lead;
}

/* 8192 / 50 = 163 + 42/50. TMA is set one overflow ahead. */
static uint8_t next_reload(void){
    phase+=42u;
    if(phase<50u)return 93u;
    phase-=50u;
    return 92u;
}

static void render(uint8_t ch,uint16_t w,uint8_t force){
 uint16_t last=previous[ch],f=w&2047u;uint8_t on=(w&0x0800u)!=0,was=(last&0x0800u)!=0;
 uint8_t trig=force||!was||(w&0x1000u),hi=(uint8_t)(f>>8),kind=(uint8_t)((w>>13)&3u),duty=kind==2?0x80:kind==1?0x40:0;
 if(!on){if(was||force){switch(ch){case 0:NR12_REG=0;break;case 1:NR22_REG=0;break;case 2:NR32_REG=0;break;default:NR42_REG=0;break;}}previous[ch]=w;return;}
 if(w==last&&!trig)return;
 switch(ch){
 case 0:if(trig||((w^last)&0x6000u))NR11_REG=duty;if(trig)NR12_REG=0x90;NR13_REG=(uint8_t)f;NR14_REG=hi|(trig?0x80u:0);break;
 case 1:if(trig||((w^last)&0x6000u))NR21_REG=duty;if(trig)NR22_REG=0x80;NR23_REG=(uint8_t)f;NR24_REG=hi|(trig?0x80u:0);break;
 case 2:
  if(wave_lead!=(kind==1u)){wave_profile(kind==1u);trig=1;}
  if(trig)NR32_REG=wave_lead?0x20u:0x40u;
  NR33_REG=(uint8_t)f;NR34_REG=hi|(trig?0x80u:0);break;
 default:if(trig)NR42_REG=0x72;NR43_REG=(uint8_t)f;if(trig)NR44_REG=0x80;break;
 }
 previous[ch]=w;
}
static void mix(const volatile AudioFrame *music,const volatile AudioFrame *fx){
 uint8_t i,mask=0,noise_src=0;
 uint16_t w,noise=0;
 for(i=0;i<3;i++){
  w=music->voice[i];if(fx->voice[i]&0x8000u){w=fx->voice[i];mask|=1u<<i;}
  if(((w>>13)&3u)==3u){if((w&0x800u)&&(!noise||(mask&(1u<<i)))){noise=w;noise_src=(uint8_t)(i+1u+((mask&(1u<<i))?4u:0u));}w=0;}
  render(i,w,(uint8_t)((mask^source_mask)&(1u<<i)));
 }
 render(3,noise,(uint8_t)(noise_src!=(source_mask>>4)));source_mask=(uint8_t)(mask|(noise_src<<4));
}

static void mute(void){
    NR12_REG=0; NR22_REG=0; NR32_REG=0; NR42_REG=0;
    previous[0]=previous[1]=previous[2]=previous[3]=0;
    source_mask=0;
}

static const volatile AudioFrame *take(volatile AudioQueue *queue){
    uint8_t tail=queue->tail;
    if(tail==queue->head){
        if(queue->debt!=UINT16_MAX)++queue->debt;
        return &silence;
    }
    queue->tail=(tail+1u)&AUDIO_QUEUE_MASK;
    /* Foreground cannot reuse this slot until the handler returns. */
    return &queue->frames[tail];
}

void audio_timer_isr(void) __critical __interrupt {
    uint8_t latency=(uint8_t)(TIMA_REG-TMA_REG);
    const volatile AudioFrame *music,*fx;
    TMA_REG=next_reload();
    audio_timer_diagnostics.latency_last=latency;
    if(latency>audio_timer_diagnostics.latency_max)audio_timer_diagnostics.latency_max=latency;
    ++audio_timer_diagnostics.ticks;
    if(audio_reset_mixer){mute();audio_reset_mixer=0;}
    music=take(&audio_music_queue);
    fx=take(&audio_fx_queue);
    if(music==&silence||fx==&silence)++audio_timer_diagnostics.queue_underruns;
    mix(music,fx);
    /* A pending overflow means this handler ran past another deadline.
     * Hardware coalesces requests, so this is a lower bound. */
    if(IF_REG&TIM_IFLAG)++audio_timer_diagnostics.missed_ticks;
}
ISR_VECTOR(VECTOR_TIMER,audio_timer_isr)

void audio_timer_start(void){
    TAC_REG=TACF_STOP;
    NR52_REG=0; NR52_REG=0x80;
    NR50_REG=0x55; NR51_REG=0xff; NR10_REG=0; NR30_REG=0;
    wave_profile(0);
    mute();
    phase=0;
    TIMA_REG=next_reload();
    TMA_REG=next_reload();
    set_interrupts(VBL_IFLAG|TIM_IFLAG);
    TAC_REG=TACF_START|TACF_4KHZ;
}
