#ifndef SAVE_CHECKPOINT_H
#define SAVE_CHECKPOINT_H

#include <stdint.h>
#include "banking.h"

#define SAVE_SLOT_COUNT 2u
#define SAVE_RECORD_SIZE 28u
#define SAVE_HEALTH_MAX 9u

typedef struct {
    uint8_t area;
    uint16_t world_x;
    uint16_t world_camera;
    uint8_t world_y;
    uint8_t facing;
    uint8_t currency;
    uint8_t payment_gate;
    uint8_t karma[3];
    uint16_t progression;
    uint8_t random[3];
} SaveCheckpoint;

typedef uint8_t (*SaveRead)(uint16_t offset, uint8_t *data, uint8_t size);
typedef uint8_t (*SaveWrite)(uint16_t offset, const uint8_t *data, uint8_t size);

typedef struct {
    SaveRead read;
    SaveWrite write;
    uint8_t area_count;
    uint16_t max_world_x;
    uint16_t max_world_camera;
} SaveStorage;

/* Returns 1 only when a valid record was recovered or written. */
uint8_t save_checkpoint_load(const SaveStorage *storage, SaveCheckpoint *out) USAGI_BANKED;
uint8_t save_checkpoint_store(const SaveStorage *storage, const SaveCheckpoint *save) USAGI_BANKED;

#endif
