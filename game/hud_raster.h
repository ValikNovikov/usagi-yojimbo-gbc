#ifndef HUD_RASTER_H
#define HUD_RASTER_H
#include <stdint.h>
#define HUD_HEALTH_Y 136u
#define HUD_DIALOGUE_Y 120u
#define HUD_DIALOGUE_WIDTH 20u
#define HUD_DIALOGUE_PAGE_TILES 42u
#define HUD_DIALOGUE_BLANK 160u
extern volatile uint8_t hud_scroll_pending,hud_scroll_valid;
extern volatile uint8_t hud_frame_pending,hud_text_visible,hud_portrait_visible;
void hud_commit_frame(void);
void hud_raster_start(void);
void hud_raster_stop(void);
void hud_raster_bottom(uint8_t line);
void hud_raster_vbl(void);
uint8_t hud_raster_window_acquire(void);
void hud_raster_window_release(void);
void hud_dialogue_page(const uint8_t *tiles);
void hud_dialogue_close(void);
#endif
