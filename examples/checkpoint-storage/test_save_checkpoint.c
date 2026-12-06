#include "save_checkpoint.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static uint8_t sram[SAVE_SLOT_COUNT * SAVE_RECORD_SIZE];
static int fail_after = -1;
static int write_calls;
static uint8_t reads, writes;

static uint8_t read_sram(uint16_t offset, uint8_t *data, uint8_t size) {
    ++reads;
    if ((uint16_t)(offset + size) > sizeof(sram)) return 0;
    memcpy(data, sram + offset, size);
    return 1;
}

static uint8_t write_sram(uint16_t offset, const uint8_t *data, uint8_t size) {
    if ((uint16_t)(offset + size) > sizeof(sram)) return 0;
    if (fail_after >= 0 && write_calls++ >= fail_after) return 0;
    ++writes;
    memcpy(sram + offset, data, size);
    return 1;
}

static uint8_t record_checksum(const uint8_t *record) {
    uint8_t value = 0x6Du, i;
    for (i = 0; i < 24u; ++i) value = (uint8_t)((value << 1) | (value >> 7)) ^ record[i];
    return value;
}

static void set_sequence(uint8_t slot, uint8_t sequence) {
    uint8_t *record = sram + (uint16_t)slot * SAVE_RECORD_SIZE;
    record[3] = sequence;
    record[24] = record_checksum(record);
}

static void expect_load(const SaveStorage *storage, const SaveCheckpoint *expected) {
    SaveCheckpoint out;
    assert(save_checkpoint_load(storage, &out));
    assert(out.area == expected->area && out.world_x == expected->world_x);
    assert(out.world_camera == expected->world_camera && out.world_y == expected->world_y);
    assert(out.facing == expected->facing && out.currency == expected->currency);
    assert(out.payment_gate == expected->payment_gate);
    assert(!memcmp(out.karma, expected->karma, sizeof(out.karma)));
    assert(out.progression == expected->progression);
    assert(!memcmp(out.random, expected->random, sizeof(out.random)));
}

int main(void) {
    SaveStorage storage = {read_sram, write_sram, 18, 4095, 4095};
    SaveCheckpoint a = {4, 1234, 900, 23, 1, 8, 0x86, {0x12, 0x34, 0x56}, 0x8123, {0x29, 0x31, 0x47}};
    SaveCheckpoint b = {7, 2600, 2100, 17, 0, 2, 0x01, {0x99, 0, 0}, 0x0102, {0x88, 0x12, 0x06}};
    SaveCheckpoint out;
    uint8_t old_writes;

    memset(sram, 0xFF, sizeof(sram));
    assert(!save_checkpoint_load(&storage, &out));
    assert(!save_checkpoint_load(NULL, &out));
    assert(save_checkpoint_store(&(SaveStorage){read_sram, NULL, 18, 4095, 4095}, &a) == 0);

    assert(save_checkpoint_store(&storage, &a));
    expect_load(&storage, &a);
    assert(save_checkpoint_store(&storage, &b));
    expect_load(&storage, &b);

    /* Invalid newest marker falls back to the previous complete record. */
    sram[SAVE_RECORD_SIZE + 27u] = 0;
    expect_load(&storage, &a);
    assert(save_checkpoint_store(&storage, &b));
    expect_load(&storage, &b);

    /* A corrupt older record does not mask the newest valid record. */
    sram[0] ^= 1u;
    expect_load(&storage, &b);
    assert(save_checkpoint_store(&storage, &a));
    expect_load(&storage, &a);

    /* Checksum and bounds corruption each invalidate only that record. */
    sram[SAVE_RECORD_SIZE + 24u] ^= 1u;
    expect_load(&storage, &a);
    assert(save_checkpoint_store(&storage, &b));
    sram[SAVE_RECORD_SIZE + 4u] = 18;
    expect_load(&storage, &a);

    /* Each failed write phase leaves the previous committed copy loadable. */
    assert(save_checkpoint_store(&storage, &b));
    expect_load(&storage, &b);
    {
        int phase;
        for (phase = 0; phase < 3; ++phase) {
            fail_after = phase;
            write_calls = 0;
            assert(!save_checkpoint_store(&storage, &a));
            expect_load(&storage, &b);
        }
    }
    fail_after = -1;

    /* Sequence comparison wraps from FF to 00 and selects 00 as newest. */
    assert(save_checkpoint_store(&storage, &a));
    set_sequence(0, 0xFFu);
    set_sequence(1, 0xFEu);
    expect_load(&storage, &a);
    assert(save_checkpoint_store(&storage, &b));
    expect_load(&storage, &b);
    assert(sram[3] == 0xFFu || sram[SAVE_RECORD_SIZE + 3u] == 0xFFu);

    old_writes = writes;
    assert(!save_checkpoint_store(&storage, &(SaveCheckpoint){18, 0, 0, 0, 0, 0, 0, {0,0,0}, 0, {0,0,0}}));
    assert(writes == old_writes);
    assert(reads > 0);
    puts("empty, corruption, bounds, repeated saves, sequence rollover and interrupted writes passed");
    return 0;
}
