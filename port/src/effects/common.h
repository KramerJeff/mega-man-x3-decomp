#ifndef MMX3_EFFECTS_COMMON_H
#define MMX3_EFFECTS_COMMON_H

#include "../items/common.h"

static inline void narrow_index(Game *g) {
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

static inline void count_slot(Game *g, uint16_t slot, uint8_t type) {
    set_slot8(g, slot, OBJ_ACTIVE, (uint8_t)(slot8(g, slot, OBJ_ACTIVE) + 1u));
    set_slot8(g, slot, OBJ_TYPE, type);
}

static inline void set_obj_bits(Game *g, uint32_t field, uint8_t bits) {
    set_obj8(g, field, (uint8_t)(obj8(g, field) | bits));
}

static inline void clear_obj_bits(Game *g, uint32_t field, uint8_t bits) {
    set_obj8(g, field, (uint8_t)(obj8(g, field) & ~bits));
}

static inline uint8_t table8(Game *g, uint32_t table, uint16_t at) {
    return mem8(g, 0x060000u | ((table + at) & 0xFFFFu));
}

static inline uint16_t table16(Game *g, uint32_t table, uint16_t at) {
    return mem16(g, 0x060000u | ((table + at) & 0xFFFFu));
}

static inline void step_and_draw(Game *g) {
    step_anim(g);
    draw_on_screen(g);
}

#endif
