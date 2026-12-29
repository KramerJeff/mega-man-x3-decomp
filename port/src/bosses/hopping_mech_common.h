#ifndef MMX3_BOSSES_HOPPING_MECH_COMMON_H
#define MMX3_BOSSES_HOPPING_MECH_COMMON_H

#include "helpers.h"

#define MECH_PARENT 0x33u
#define MECH_POSE 0x37u
#define MECH_LAST_POSE 0x38u
#define MECH_FLAGS 0x39u
#define MECH_HISTORY_HEAD WRAM_BOSS_VARS + 64u
#define MECH_HISTORY_X WRAM_BOSS_VARS + 65u
#define MECH_HISTORY_Y WRAM_BOSS_VARS + 67u

static inline uint16_t parent_at(const Game *g, uint32_t field) {
    return (uint16_t)(obj16(g, MECH_PARENT) + field);
}

static inline uint8_t parent8(Game *g, uint32_t field) {
    return mem8(g, ((uint32_t)g->db << 16) + obj16(g, MECH_PARENT) + field);
}

static inline uint16_t parent16(Game *g, uint32_t field) {
    return mem16(g, ((uint32_t)g->db << 16) + obj16(g, MECH_PARENT) + field);
}

static inline void copy_parent_place(Game *g) {
    set_obj16(g, OBJ_X, parent16(g, OBJ_X));
    set_obj16(g, OBJ_Y, parent16(g, OBJ_Y));
}

static inline void go_sub_state(Game *g, uint8_t sub_state) {
    set_obj8(g, OBJ_SUB_STATE, sub_state);
    set_obj8(g, OBJ_STEP, 0u);
}

static inline bool timer_ran_out(Game *g, uint32_t field) {
    add_obj8(g, field, -1);
    return obj8(g, field) == 0u;
}

#endif
