#ifndef USAGI_AUDIO_TIMER_H
#define USAGI_AUDIO_TIMER_H
#include <stdint.h>

typedef struct {
    uint16_t ticks;
    uint16_t missed_ticks;
    uint16_t queue_underruns;
    uint8_t latency_last,latency_max;
} AudioTimerDiagnostics;

/* Read with the CPU stopped, or copy with interrupts disabled. Counters wrap.
 * Latency is in 8192 Hz timer increments. Missed ticks count observed overruns. */
extern volatile AudioTimerDiagnostics audio_timer_diagnostics;
void audio_timer_start(void);

#endif
