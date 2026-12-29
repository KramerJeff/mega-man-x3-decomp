#ifndef MMX3_PLAYER_COMMON_H
#define MMX3_PLAYER_COMMON_H

#include "helpers.h"

#define PAD_SHOOT 0x40u
#define PAD_JUMP 0x80u
#define PAD_RIGHT 0x01u
#define PAD_LEFT 0x02u
#define PAD_DOWN 0x04u
#define PAD_UP 0x08u
#define SIDE_FLOOR 0x04u
#define SIDE_CEILING 0x08u
#define FACING_RIGHT 0x40u

static inline uint8_t field8(const Game *g, uint32_t slot, uint32_t field) {
    return ram8(g, (uint16_t)(slot + field));
}

static inline void set_field8(Game *g, uint32_t slot, uint32_t field, uint8_t value) {
    set_ram8(g, (uint16_t)(slot + field), value);
}

static inline void set_field16(Game *g, uint32_t slot, uint32_t field, uint16_t value) {
    set_ram16(g, (uint16_t)(slot + field), value);
}

static inline void set_bits(Game *g, uint32_t field, uint8_t bits) {
    set_obj8(g, field, (uint8_t)(obj8(g, field) | bits));
}

static inline void clear_bits(Game *g, uint32_t field, uint8_t bits) {
    set_obj8(g, field, (uint8_t)(obj8(g, field) & ~bits));
}

static inline uint8_t count_down(Game *g, uint32_t field) {
    uint8_t left = (uint8_t)(obj8(g, field) - 1u);
    set_obj8(g, field, left);
    return left;
}

static inline bool facing_right(const Game *g) {
    return (obj8(g, PLAYER_FACING) & FACING_RIGHT) != 0u;
}

static inline uint16_t toward_facing(const Game *g, uint16_t speed) {
    return facing_right(g) ? speed : (uint16_t)(0u - speed);
}

static inline bool held(const Game *g, uint8_t buttons) {
    return (obj8(g, PLAYER_PAD_HELD + 1u) & buttons) != 0u;
}

static inline bool pressed(const Game *g, uint8_t buttons) {
    return (obj8(g, PLAYER_PAD_PRESSED + 1u) & buttons) != 0u;
}

static inline bool wants_shot(const Game *g) {
    return obj8(g, PLAYER_SHOT_LEVEL) != 0u || pressed(g, PAD_SHOOT);
}

static inline bool on_floor(const Game *g) {
    return (obj8(g, PLAYER_SOLID_SIDES) & SIDE_FLOOR) != 0u;
}

static inline bool pushes_into_wall(const Game *g) {
    return (obj8(g, PLAYER_PAD_HELD + 1u) & (PAD_RIGHT | PAD_LEFT) & obj8(g, PLAYER_SOLID_SIDES)) != 0u;
}

static inline bool frame_done(const Game *g) {
    return (obj8(g, PLAYER_FRAME_FLAGS) & 0x80u) != 0u;
}

static inline void set_anim_here(Game *g, uint8_t number) {
    set_a8(g, number);
    player_set_anim(g);
}

static inline void posed_anim(Game *g, uint8_t base) {
    set_anim_here(g, (uint8_t)(base + obj8(g, PLAYER_SHOOT_POSE_OFFSET)));
}

static inline void enter_state(Game *g, uint8_t state) {
    set_a8(g, state);
    player_set_state(g);
}

static inline void shoot_in_place(Game *g, uint8_t pose) {
    set_a8(g, pose);
    shoot_standing(g);
}

static inline void shoot_on_move(Game *g, uint8_t pose) {
    set_a8(g, pose);
    shoot_while_moving(g);
}

static inline void end_shot_anim(Game *g, uint8_t number) {
    set_a8(g, number);
    step_anim_or_end_shot(g);
}

static inline void activate_slot(Game *g) {
    set_field8(g, g->x, OBJ_ACTIVE, (uint8_t)(field8(g, g->x, OBJ_ACTIVE) + 1u));
}

#endif
