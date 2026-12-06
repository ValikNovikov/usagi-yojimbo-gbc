#include "save_checkpoint.h"
#include <string.h>
#ifdef USAGI_GBC
#pragma bank 50
#endif

#define MAGIC0 0x55u
#define MAGIC1 0x53u
#define FORMAT_VERSION 2u
#define CHECKSUM_OFFSET 24u
#define COMMIT_OFFSET 27u
#define COMMIT_MARKER 0xA7u

static uint8_t checksum(const uint8_t *data, uint8_t size) {
    uint8_t value = 0x6Du;
    uint8_t i;
    for (i = 0; i < size; ++i) value = (uint8_t)((value << 1) | (value >> 7)) ^ data[i];
    return value;
}

static uint8_t valid_bcd(uint8_t value) {
    return (value & 15u) <= 9u && (value >> 4) <= 9u;
}

static uint8_t decode(const SaveStorage *storage, uint8_t slot, SaveCheckpoint *out,
                      uint8_t *sequence) {
    uint8_t record[SAVE_RECORD_SIZE];
    uint16_t offset = (uint16_t)slot * SAVE_RECORD_SIZE;
    if (!storage->read || !storage->read(offset, record, sizeof(record))) return 0;
    if (record[0] != MAGIC0 || record[1] != MAGIC1 || record[2] != FORMAT_VERSION ||
        record[COMMIT_OFFSET] != COMMIT_MARKER || checksum(record, CHECKSUM_OFFSET) != record[CHECKSUM_OFFSET] ||
        record[25] || record[26]) return 0;
    if (record[4] >= storage->area_count ||
        (uint16_t)(record[5] | ((uint16_t)record[6] << 8)) > storage->max_world_x ||
        (uint16_t)(record[7] | ((uint16_t)record[8] << 8)) > storage->max_world_camera ||
        record[10] > 1u || !valid_bcd(record[13]) || !valid_bcd(record[14]) || !valid_bcd(record[15])) return 0;
    out->area = record[4];
    out->world_x = (uint16_t)(record[5] | ((uint16_t)record[6] << 8));
    out->world_camera = (uint16_t)(record[7] | ((uint16_t)record[8] << 8));
    out->world_y = record[9];
    out->facing = record[10];
    out->currency = record[11];
    out->payment_gate = record[12];
    memcpy(out->karma, record + 13, 3u);
    out->progression = (uint16_t)(record[16] | ((uint16_t)record[17] << 8));
    memcpy(out->random, record + 18, 3u);
    *sequence = record[3];
    return 1;
}

uint8_t save_checkpoint_load(const SaveStorage *storage, SaveCheckpoint *out) USAGI_BANKED {
    SaveCheckpoint first, second;
    uint8_t a, b, sa = 0, sb = 0;
    if (!storage || !storage->read || !out || !storage->area_count) return 0;
    a = decode(storage, 0, &first, &sa);
    b = decode(storage, 1, &second, &sb);
    if (!a && !b) return 0;
    if (!a) *out = second;
    else if (!b) *out = first;
    else *out = (uint8_t)(sb - sa) < 128u ? second : first;
    return 1;
}

uint8_t save_checkpoint_store(const SaveStorage *storage, const SaveCheckpoint *save) USAGI_BANKED {
    SaveCheckpoint current;
    uint8_t record[SAVE_RECORD_SIZE], sequence = 0, slot = 0;
    uint8_t a, b, sa = 0, sb = 0;
    if (!storage || !storage->read || !storage->write || !save || !storage->area_count ||
        save->area >= storage->area_count || save->facing > 1u ||
        save->world_x > storage->max_world_x || save->world_camera > storage->max_world_camera || !valid_bcd(save->karma[0]) ||
        !valid_bcd(save->karma[1]) || !valid_bcd(save->karma[2])) return 0;
    a = decode(storage, 0, &current, &sa);
    b = decode(storage, 1, &current, &sb);
    if (a && b) { slot = (uint8_t)((uint8_t)(sb - sa) < 128u ? 0u : 1u); sequence = (uint8_t)((a && (uint8_t)(sa - sb) < 128u ? sa : sb) + 1u); }
    else if (a) { slot = 1; sequence = (uint8_t)(sa + 1u); }
    else if (b) { slot = 0; sequence = (uint8_t)(sb + 1u); }
    memset(record, 0, sizeof(record));
    record[0] = MAGIC0; record[1] = MAGIC1; record[2] = FORMAT_VERSION; record[3] = sequence;
    record[4] = save->area; record[5] = (uint8_t)save->world_x; record[6] = (uint8_t)(save->world_x >> 8);
    record[7] = (uint8_t)save->world_camera; record[8] = (uint8_t)(save->world_camera >> 8);
    record[9] = save->world_y; record[10] = save->facing; record[11] = save->currency;
    record[12] = save->payment_gate; memcpy(record + 13, save->karma, 3u);
    record[16] = (uint8_t)save->progression; record[17] = (uint8_t)(save->progression >> 8);
    memcpy(record + 18, save->random, 3u);
    record[CHECKSUM_OFFSET] = checksum(record, CHECKSUM_OFFSET);
    /* Invalidate target first, write body, then publish marker last. */
    if (!storage->write((uint16_t)slot * SAVE_RECORD_SIZE + COMMIT_OFFSET, record + COMMIT_OFFSET, 1u)) return 0;
    if (!storage->write((uint16_t)slot * SAVE_RECORD_SIZE, record, COMMIT_OFFSET)) return 0;
    record[COMMIT_OFFSET] = COMMIT_MARKER;
    return storage->write((uint16_t)slot * SAVE_RECORD_SIZE + COMMIT_OFFSET, record + COMMIT_OFFSET, 1u);
}
