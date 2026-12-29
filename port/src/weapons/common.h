#ifndef MMX3_WEAPONS_COMMON_H
#define MMX3_WEAPONS_COMMON_H

#include "helpers.h"

#define OBJ_HIT_X 0x33u
#define OBJ_HIT_Y 0x35u
#define FACING_RIGHT 0x40u

static inline bool faces_right(const Game *g) {
    return (obj8(g, OBJ_ATTR) & FACING_RIGHT) != 0u;
}

static inline void set_hitbox(Game *g, uint32_t box) {
    set_obj16(g, OBJ_HITBOX, (uint16_t)box);
}

static inline void set_speed_by_facing(Game *g, uint16_t speed) {
    set_obj16(g, OBJ_X_SPEED, faces_right(g) ? speed : (uint16_t)(0u - speed));
}

static inline void negate_obj16(Game *g, uint32_t field) {
    set_obj16(g, field, (uint16_t)(0u - obj16(g, field)));
}

static inline void move_to_hit_point(Game *g) {
    set_obj16(g, OBJ_X, obj16(g, OBJ_HIT_X));
    set_obj16(g, OBJ_Y, obj16(g, OBJ_HIT_Y));
}

static inline void drop_shot(Game *g) {
    add_ram8(g, WRAM_PLAYER_SHOT_COUNT, -1);
    remove_enemy(g);
}

#endif
