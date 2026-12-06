#include <gb/gb.h>
#include <stdint.h>
#include <stdio.h>
#include "save_checkpoint.h"

#define SRAM_BYTES 8192u

static uint8_t sram_read(uint16_t offset, uint8_t *data, uint8_t size) {
    uint8_t i;
    volatile uint8_t *source;
    if ((uint32_t)offset + size > SRAM_BYTES) return 0;
    ENABLE_RAM;
    source = (volatile uint8_t *)(0xA000u + offset);
    for (i = 0; i < size; ++i) data[i] = source[i];
    DISABLE_RAM;
    return 1;
}

static uint8_t sram_write(uint16_t offset, const uint8_t *data, uint8_t size) {
    uint8_t i;
    volatile uint8_t *destination;
    if ((uint32_t)offset + size > SRAM_BYTES) return 0;
    ENABLE_RAM;
    destination = (volatile uint8_t *)(0xA000u + offset);
    for (i = 0; i < size; ++i) destination[i] = data[i];
    DISABLE_RAM;
    return 1;
}

static const SaveStorage storage = {sram_read, sram_write, 18u, 4095u, 4095u};
static const SaveCheckpoint sample = {6u, 0x0345u, 0x0200u, 23u, 1u, 7u, 0x80u,
                                      {0x12u, 0x34u, 0x56u}, 0x2345u, {0x29u, 0x31u, 0x47u}};

void main(void) {
    uint8_t old = 0, keys, pressed, valid;
    SaveCheckpoint loaded;
    DISPLAY_ON;
    puts("SRAM CHECKPOINT TEST");
    puts("A: SAVE SYNTHETIC DATA");
    puts("B: LOAD CHECKPOINT");
    puts("COLD RESET TO TEST PERSISTENCE");
    valid = save_checkpoint_load(&storage, &loaded);
    printf("STARTUP SAVE: %s\n", valid ? "VALID" : "EMPTY / INVALID");
    while (1) {
        wait_vbl_done();
        keys = joypad();
        pressed = keys & (uint8_t)~old;
        old = keys;
        if (pressed & J_A) {
            valid = save_checkpoint_store(&storage, &sample);
            printf("SAVE: %s\n", valid ? "OK" : "FAILED");
        }
        if (pressed & J_B) {
            valid = save_checkpoint_load(&storage, &loaded);
            if (valid) {
                printf("LOAD: VALID\nAREA %u X %u CAM %u Y %u FACE %u\nRYO %u KARMA %02X%02X%02X\nFLAGS %u\n",
                       loaded.area, loaded.world_x, loaded.world_camera, loaded.world_y, loaded.facing, loaded.currency,
                       loaded.karma[2], loaded.karma[1], loaded.karma[0], loaded.progression);
            } else {
                puts("LOAD: EMPTY / CORRUPT");
            }
        }
    }
}
