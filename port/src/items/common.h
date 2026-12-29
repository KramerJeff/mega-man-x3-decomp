#ifndef MMX3_ITEMS_COMMON_H
#define MMX3_ITEMS_COMMON_H

#include "helpers.h"

static inline uint32_t slot_at(uint16_t slot, uint32_t field) {
    return 0x060000u + slot + field;
}

static inline uint8_t slot8(Game *g, uint16_t slot, uint32_t field) {
    return mem8(g, slot_at(slot, field));
}

static inline uint16_t slot16(Game *g, uint16_t slot, uint32_t field) {
    return mem16(g, slot_at(slot, field));
}

static inline void set_slot8(Game *g, uint16_t slot, uint32_t field, uint8_t value) {
    reg_write8(g, slot_at(slot, field), value);
}

static inline void set_slot16(Game *g, uint16_t slot, uint32_t field, uint16_t value) {
    reg_write16(g, slot_at(slot, field), value);
}

static inline void put_block(Game *g) {
    set_block_long(g);
    redraw_front_block_long(g);
}

static inline bool is_below(uint16_t value, uint16_t limit) {
    return (int16_t)(value - limit) < 0;
}

#endif
