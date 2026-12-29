#ifndef MMX3_ENEMY_SHOTS_COMMON_H
#define MMX3_ENEMY_SHOTS_COMMON_H

#include "helpers.h"

static inline bool facing_right(const Game *g) {
    return (obj8(g, OBJ_ATTR) & 0x40u) != 0u;
}

static inline void set_power(Game *g, uint8_t power) {
    set_obj8(g, OBJ_DAMAGE, power);
    set_obj8(g, OBJ_HEALTH, power);
}

static inline bool far_off_screen(Game *g) {
    check_far_off_screen(g);
    return g->c;
}

static inline uint16_t negate16(uint16_t value) {
    return (uint16_t)(0u - value);
}

static inline uint16_t sign8(uint8_t value) {
    return (uint16_t)(int16_t)(int8_t)value;
}

static inline uint8_t peek8(Game *g, uint32_t at) {
    return mem8(g, 0x060000u + at);
}

static inline uint16_t peek16(Game *g, uint32_t at) {
    return mem16(g, 0x060000u + at);
}

#endif
