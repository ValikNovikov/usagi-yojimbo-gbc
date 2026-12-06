#ifndef USAGI_SMOOTH_H
#define USAGI_SMOOTH_H
#include <stdint.h>
/* CGB 4194304 / 70224 = 59.7275 Hz. 50 * 70224 / 4194304
 * is approximated by 27431 / 32768 (<0.001 Hz error). */
#define SMOOTH_STEP 27431u
#define SMOOTH_PERIOD 32768u
static inline uint8_t smooth_tick(uint16_t *phase){
 *phase+=SMOOTH_STEP;
 if(*phase<SMOOTH_PERIOD)return 0;
 *phase-=SMOOTH_PERIOD;return 1;
}
/* Use 0..255 phase with only 16-bit multiply in the render hot path. */
static inline uint8_t smooth_fraction(uint16_t phase){
 return (uint8_t)(phase>>7);
}
static inline int16_t smooth_delta(int16_t delta,uint8_t fraction){
 if(delta>32||delta< -32)return delta; /* snap teleports */
 return (int16_t)((delta*(int16_t)fraction)/256);
}
static inline uint16_t smooth_position(uint16_t previous,uint16_t current,uint8_t fraction){
 return (uint16_t)(previous+smooth_delta((int16_t)(current-previous),fraction));
}
/* Interpolate the screen-space difference once, rather than rounding two
 * independently interpolated world coordinates. Preserve teleport snaps. */
static inline int16_t smooth_relative(uint16_t old_pos,uint16_t pos,uint16_t old_cam,uint16_t cam,uint8_t f){
 int16_t dp=(int16_t)(pos-old_pos),dc=(int16_t)(cam-old_cam);
 int16_t old=(int16_t)(old_pos-old_cam),now=(int16_t)(pos-cam),delta=now-old;
 if(dp>32||dp< -32||dc>32||dc< -32)return now;
 if(delta>64||delta< -64)return now;
 {int16_t product=delta*(int16_t)f;
 return old+(product>=0?(product+128)/256:-((-product+128)/256));}
}
#endif
