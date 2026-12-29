#ifndef MMX3_TERRAIN_COMMON_H
#define MMX3_TERRAIN_COMMON_H

#include "helpers.h"

#define PROBE_X 0x00u
#define PROBE_Y 0x02u
#define WORK_A 0x04u
#define WORK_B 0x06u
#define BLOCK_VALUE 0x08u
#define SNAP_BASE 0x0Au
#define TILE_X_DEPTH 0x0Cu
#define TILE_Y_DEPTH 0x0Eu
#define SAVED_X 0x10u
#define SAVED_Y 0x12u
#define WALLS_ONLY 0x14u
#define FLOOR_KIND 0x18u
#define OLD_FLOOR_KIND 0x1Au
#define UNUSED_ACCEL 0x1Eu
#define TILE_INDEX 0x28u
#define OBJECT 0x2Cu
#define KIND_MASK 0x3Fu
#define FACING_LEFT 0x40u
#define SPIKE_DAMAGE 0x02u
#define DEADLY_DAMAGE 0x7Fu

static inline uint32_t field(uint16_t object, uint32_t offset) {
    return (uint16_t)(object + offset);
}

static inline uint8_t get8(const Game *g, uint16_t object, uint32_t offset) {
    return ram8(g, field(object, offset));
}

static inline uint16_t get16(const Game *g, uint16_t object, uint32_t offset) {
    return ram16(g, field(object, offset));
}

static inline void put8(Game *g, uint16_t object, uint32_t offset, uint8_t value) {
    set_ram8(g, field(object, offset), value);
}

static inline void put16(Game *g, uint16_t object, uint32_t offset, uint16_t value) {
    set_ram16(g, field(object, offset), value);
}

static inline void answer_in_a(Game *g, uint8_t value) {
    set_a8(g, value);
    g->z = value == 0u;
}

static inline void enter_water(Game *g) {
    if (ram8(g, WRAM_PLAYER_COLLISION_PASS) != 0u) {
        set_ram8(g, WRAM_PLAYER_UNDERWATER, ram8(g, WRAM_PLAYER_UNDERWATER) | 1u);
        set_ram8(g, WRAM_PLAYER_Y_ACCEL, 0x21u);
        set_ram16(g, WRAM_PLAYER_MAX_FALL_SPEED, 0xFD40u);
        set_ram16(g, WRAM_PLAYER_SAVED_Y_SPEED, 0xFF00u);
        g->y = 0xFF00u;
    }
    answer_in_a(g, 0u);
}

static inline void leave_water(Game *g) {
    if (ram8(g, WRAM_PLAYER_COLLISION_PASS) != 0u) {
        set_ram8(g, WRAM_PLAYER_UNDERWATER, ram8(g, WRAM_PLAYER_UNDERWATER) & (uint8_t)~1u);
        set_ram8(g, WRAM_PLAYER_Y_ACCEL, 0x40u);
        set_ram16(g, WRAM_PLAYER_MAX_FALL_SPEED, 0xFA80u);
        g->y = 0xFA80u;
    }
    answer_in_a(g, 0u);
}

static inline void mark_damage(Game *g, uint8_t damage) {
    if (ram8(g, WRAM_PLAYER_COLLISION_PASS) != 0u) {
        set_ram8(g, WRAM_PLAYER_DAMAGE, damage);
    }
}

static inline void hurt_on_tile(Game *g, uint16_t object) {
    if (ram8(g, WRAM_PLAYER_COLLISION_PASS) != 0u) {
        set_ram8(g, WRAM_HIT_SIDE, ram8(g, WRAM_PLAYER_ATTR) & FACING_LEFT);
        put8(g, object, PLAYER_SLOPE_PUSH, 0u);
        put8(g, object, PLAYER_SLOPE_PUSH + 1u, 0u);
        if (ram8(g, WRAM_PLAYER_HURT_OFF) == 0u) {
            damage_player_knockback(g);
        }
    }
    answer_in_a(g, 1u);
}

#endif
