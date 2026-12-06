#include <gb/gb.h>

/* Bank 1 WRAM is reserved for the descending stack in the linker map.
 * Call once with interrupts disabled. Stop below this call's return address. */
void stack_watermark_init(void) __naked {
    __asm
        ld hl, #0
        add hl, sp
        ld d, h
        ld e, l
        ld hl, #0xd000
    1$:
        ld a, h
        cp a, d
        jr nz, 2$
        ld a, l
        cp a, e
        ret z
    2$:
        ld a, l
        xor a, #0xa5
        ld (hl+), a
        jr 1$
    __endasm;
}
