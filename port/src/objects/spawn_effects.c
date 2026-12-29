#include "helpers.h"

#define EXPLOSION_EFFECT 0x0508u
#define FRAGMENT_X 0x33u
#define FRAGMENT_Y 0x35u

static void keeping_flags(Game *g, void (*action)(Game *)) {
    bool c = g->c;
    bool z = g->z;
    bool n = g->n;
    bool v = g->v;
    action(g);
    g->c = c;
    g->z = z;
    g->n = n;
    g->v = v;
}

static void place_effect(Game *g) {
    find_effect_slot(g);
    if (g->z) {
        add_ram8(g, g->x + OBJ_ACTIVE, 1);
        set_ram8(g, g->x + OBJ_TYPE, 2u);
        set_ram8(g, g->x + OBJ_SPRITE_SET, ram8(g, 4u));
        set_ram8(g, g->x + OBJ_PARAM, ram8(g, 5u));
        set_ram8(g, g->x + OBJ_TILE_BASE, 0u);
        set_ram16(g, g->x + OBJ_X, ram16(g, 0u));
        g->a = ram16(g, 2u);
        set_ram16(g, g->x + OBJ_Y, g->a);
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(spawn_effect_at) {
    keeping_flags(g, place_effect);
}

static void explode(Game *g) {
    set_a8(g, 0x23u);
    sound_queue_at_object_long(g);
    set_ram16(g, 0u, obj16(g, OBJ_X));
    set_ram16(g, 2u, obj16(g, OBJ_Y));
    set_ram16(g, 4u, EXPLOSION_EFFECT);
    g->a = EXPLOSION_EFFECT;
    place_effect(g);
}

ROUTINE(spawn_explosion) {
    keeping_flags(g, explode);
}

static void explode_around(Game *g) {
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    set_a8(g, ram8(g, WRAM_FRAME_COUNTER));
    if (!(g->a & 0x0Fu)) {
        random(g);
        g->x = g->a & 1u;
        set_a8(g, rom8(g, SPAWN_RANDOM_EXPLOSIONS_DATA + g->x));
        sound_queue_at_object_long(g);
    }
    set_a8(g, ram8(g, WRAM_FRAME_COUNTER));
    if (g->a & ram8(g, 8u)) {
        return;
    }
    random(g);
    set_ram16(g, 4u, (uint16_t)(g->a & ram16(g, 4u)));
    set_ram16(g, 0u, (uint16_t)(obj16(g, OBJ_X) + ram16(g, 0u) + ram16(g, 4u)));
    random(g);
    set_ram16(g, 6u, (uint16_t)(g->a & ram16(g, 6u)));
    set_ram16(g, 2u, (uint16_t)(obj16(g, OBJ_Y) + ram16(g, 2u) + ram16(g, 6u)));
    set_ram16(g, 4u, EXPLOSION_EFFECT);
    g->a = EXPLOSION_EFFECT;
    spawn_effect_at(g);
}

ROUTINE(spawn_random_explosions) {
    keeping_flags(g, explode_around);
}

static void hit_spark(Game *g) {
    find_effect_slot(g);
    if (g->z) {
        add_ram8(g, g->x + OBJ_ACTIVE, 1);
        set_ram8(g, g->x + OBJ_TYPE, 9u);
        set_ram8(g, g->x + OBJ_PARAM, 1u);
        set_ram16(g, g->x + OBJ_X, obj16(g, FRAGMENT_X));
        set_ram16(g, g->x + OBJ_Y, obj16(g, FRAGMENT_Y));
        set_ram16(g, g->x + OBJ_X_SPEED, g->dp);
        g->a = g->dp;
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(spawn_hit_spark) {
    keeping_flags(g, hit_spark);
}

ROUTINE(find_hit_point) {
    uint16_t slot = g->x;
    bool overflow = g->v;
    check_overlap(g);
    set_ram16(g, 0x10u, slot);
    uint16_t value_5 = 0u;
    if (near8(g, near16(g, slot + OBJ_HITBOX) + OBJ_SUB_STATE) < ram8(g, 4u)) {
        set_ram16(g, 0u, near16(g, ram16(g, 0x10u) + OBJ_X));
        value_5 = near16(g, ram16(g, 0x10u) + OBJ_X);
    } else {
        uint8_t value_9 = ram8(g, 5u);
        set_ram8(g, 5u, value_9 >> 1);
        uint8_t value_8 = (ram8(g, 4u) >> 1) | ((((value_9 & 1u) != 0u) ? 1u : 0u) << 7);
        set_ram8(g, 4u, value_8);
        if ((ram8(g, 1u) & 0x80u) != 0u) {
            uint8_t value_3 = 0u;
            if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
                value_3 = near8(g, obj16(g, OBJ_HITBOX));
            } else {
                value_3 = 0u - near8(g, obj16(g, OBJ_HITBOX));
            }
            uint16_t value_4 = 0u;
            if ((value_3 & 0x80u) != 0u) {
                value_4 = ((high_byte(g->a) << 8) | value_3) | 0xFF00u;
            } else {
                value_4 = value_3;
            }
            set_ram16(g, 8u, near8(g, obj16(g, OBJ_HITBOX) + OBJ_SUB_STATE));
            set_ram16(g, 0u, ((value_4 + obj16(g, OBJ_X)) - ram16(g, 8u)) + ram16(g, 4u));
            value_5 = ram16(g, 0u);
        } else {
            uint8_t value = 0u;
            if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
                value = near8(g, obj16(g, OBJ_HITBOX));
            } else {
                value = 0u - near8(g, obj16(g, OBJ_HITBOX));
            }
            uint16_t value_2 = 0u;
            if ((value & 0x80u) != 0u) {
                value_2 = ((high_byte(g->a) << 8) | value) | 0xFF00u;
            } else {
                value_2 = value;
            }
            set_ram16(g, 8u, value_2 + obj16(g, OBJ_X));
            set_ram16(g, 0u, (near8(g, obj16(g, OBJ_HITBOX) + OBJ_SUB_STATE) + ram16(g, 8u)) - ram16(g, 4u));
            value_5 = ram16(g, 0u);
        }
    }
    uint16_t index = 0u;
    if (near8(g, near16(g, slot + OBJ_HITBOX) + OBJ_STEP) < ram8(g, 6u)) {
        set_ram16(g, 2u, near16(g, ram16(g, 0x10u) + OBJ_Y));
        index = ram16(g, 0x10u);
    } else {
        uint8_t value_11 = ram8(g, 7u);
        set_ram8(g, 7u, value_11 >> 1);
        uint8_t value_10 = (ram8(g, 6u) >> 1) | ((((value_11 & 1u) != 0u) ? 1u : 0u) << 7);
        set_ram8(g, 6u, value_10);
        if ((ram8(g, 3u) & 0x80u) != 0u) {
            uint16_t value_7 = 0u;
            if ((near8(g, obj16(g, OBJ_HITBOX) + OBJ_STATE) & 0x80u) != 0u) {
                value_7 = ((high_byte(value_5) << 8) | near8(g, obj16(g, OBJ_HITBOX) + OBJ_STATE)) | 0xFF00u;
            } else {
                value_7 = near8(g, obj16(g, OBJ_HITBOX) + OBJ_STATE);
            }
            set_ram16(g, 8u, near8(g, obj16(g, OBJ_HITBOX) + OBJ_STEP));
            set_ram16(g, 2u, ((value_7 + obj16(g, OBJ_Y)) - ram16(g, 8u)) + ram16(g, 6u));
            index = near16(g, slot + OBJ_HITBOX);
        } else {
            uint16_t value_6 = 0u;
            if ((near8(g, obj16(g, OBJ_HITBOX) + OBJ_STATE) & 0x80u) != 0u) {
                value_6 = ((high_byte(value_5) << 8) | near8(g, obj16(g, OBJ_HITBOX) + OBJ_STATE)) | 0xFF00u;
            } else {
                value_6 = near8(g, obj16(g, OBJ_HITBOX) + OBJ_STATE);
            }
            set_ram16(g, 8u, value_6 + obj16(g, OBJ_Y));
            set_ram16(g, 2u, (near8(g, obj16(g, OBJ_HITBOX) + OBJ_STEP) + ram16(g, 8u)) - ram16(g, 6u));
            index = near16(g, slot + OBJ_HITBOX);
        }
    }
    g->y = index;
    g->v = overflow;
}
