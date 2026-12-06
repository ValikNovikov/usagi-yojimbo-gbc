#include <gb/gb.h>
#include "checkpoint_sram.h"
#include "area_assets.h"

#define SRAM_BYTES 8192ul
#define APP_MAX_WORLD 4095u

#pragma bank 0
static uint8_t sram_read(uint16_t offset, uint8_t *data, uint8_t size) {
    uint8_t i;
    volatile uint8_t *source;
    if (!data || (uint32_t)offset + size > SRAM_BYTES) return 0;
    ENABLE_RAM;
    SWITCH_RAM(0u);
    source = (volatile uint8_t *)(0xA000u + offset);
    for (i = 0; i < size; ++i) data[i] = source[i];
    DISABLE_RAM;
    return 1;
}

static uint8_t sram_write(uint16_t offset, const uint8_t *data, uint8_t size) {
    uint8_t i;
    volatile uint8_t *destination;
    if (!data || (uint32_t)offset + size > SRAM_BYTES) return 0;
    ENABLE_RAM;
    SWITCH_RAM(0u);
    destination = (volatile uint8_t *)(0xA000u + offset);
    for (i = 0; i < size; ++i) destination[i] = data[i];
    DISABLE_RAM;
    return 1;
}

#pragma bank 50
static const SaveStorage storage = {
    sram_read, sram_write, AREA_COUNT, APP_MAX_WORLD, APP_MAX_WORLD
};

static uint8_t valid_for_application(const SaveCheckpoint *save) {
    uint16_t width, camera_max;
    if (!save || save->area >= AREA_COUNT || save->progression > 2u ||
        save->world_camera > save->world_x) return 0;
    width = (uint16_t)(area_columns(save->area) * 8u);
    if (!width || save->world_x >= width) return 0;
    camera_max = width > 160u ? (uint16_t)(width - 160u) : 0u;
    return save->world_camera <= camera_max;
}

static uint8_t same_checkpoint(const SaveCheckpoint *a, const SaveCheckpoint *b) {
    uint8_t i;
    if (a->area != b->area || a->world_x != b->world_x || a->world_camera != b->world_camera ||
        a->world_y != b->world_y || a->facing != b->facing || a->currency != b->currency ||
        a->payment_gate != b->payment_gate || a->progression != b->progression) return 0;
    for (i = 0; i < 3u; ++i) if (a->karma[i] != b->karma[i]) return 0;
    return 1;
}

uint8_t checkpoint_load(SaveCheckpoint *out) USAGI_BANKED {
    return out && save_checkpoint_load(&storage, out) && valid_for_application(out);
}

uint8_t checkpoint_available(void) USAGI_BANKED {
    SaveCheckpoint save;
    return checkpoint_load(&save);
}

uint8_t checkpoint_store(const SaveCheckpoint *save) USAGI_BANKED {
    SaveCheckpoint verify;
    if (!valid_for_application(save) || !save_checkpoint_store(&storage, save)) return 0;
    return checkpoint_load(&verify) && same_checkpoint(save, &verify);
}
