#include "helpers.h"

#define GROUP_MIRROR 0x4000u

static bool mirrored(const Game *g) {
    return (obj16(g, OBJ_GROUP) & GROUP_MIRROR) != 0u;
}

static bool negative16(uint32_t value) {
    return (value & 0x8000u) != 0u;
}

static void short_index(Game *g) {
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(is_facing_player) {
    short_index(g);
    g->a = obj16(g, OBJ_X);
    bool left_of = negative16((uint32_t)g->a - ram16(g, WRAM_PLAYER_X));
    g->c = mirrored(g) ? left_of : !left_of;
}

ROUTINE(spawn_debris) {
    uint16_t x = g->x;
    uint8_t kind = (uint8_t)g->y;
    uint16_t piece;
    find_effect_slot(g);
    if (g->z) {
        piece = g->x;
        add_ram8(g, piece + OBJ_ACTIVE, 1);
        set_ram8(g, piece + OBJ_TYPE, 0x2Bu);
        set_ram8(g, piece + OBJ_ATTR, obj8(g, OBJ_ATTR));
        set_ram8(g, piece + OBJ_PARAM, (uint8_t)(kind | 0x80u));
        set_ram16(g, piece + OBJ_SPAWN_FLAG, 0u);
        set_ram16(g, piece + OBJ_X, obj16(g, OBJ_X));
        set_ram16(g, piece + OBJ_Y, obj16(g, OBJ_Y));
    }
    g->x = x;
}

ROUTINE(spawn_own_debris) {
    set_ram16(g, 4u, (uint8_t)g->a & 0x80u);
    set_ram16(g, 2u, (uint8_t)g->a & 3u);
    uint16_t value_2 = (obj8(g, OBJ_TYPE) << 2) + ram16(g, 2u);
    set_ram8(g, 0u, obj8(g, OBJ_LAYER));
    random(g);
    set_ram8(g, 1u, (uint8_t)g->a & 0xC0u);
    if ((rom8(g, SPAWN_OWN_DEBRIS_DATA + value_2) & 0x80u) != 0u) {
        g->c = true;
        return;
    }
    uint8_t value = rom8(g, SPAWN_OWN_DEBRIS_DATA + value_2) | ram8(g, 4u);
    set_ram8(g, 2u, value);
    set_ram8(g, 3u, 0x2Bu);
    find_effect_slot(g);
    if (!g->z) {
        g->c = true;
        return;
    }
    set_near8(g, g->x, 1u);
    set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
    set_near8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
    set_near8(g, g->x + OBJ_LAYER, ram8(g, 0u));
    set_near8(g, g->x + OBJ_TYPE, ram8(g, 3u));
    set_near8(g, g->x + OBJ_PARAM, ram8(g, 2u));
    set_near8(g, g->x + OBJ_ATTR, (ram8(g, 1u) & 0xC0u) ^ obj8(g, OBJ_ATTR));
    set_ram16(g, 0x0Cu, 0u);
    set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X));
    uint16_t y = obj16(g, OBJ_Y);
    set_near16(g, g->x + OBJ_Y, y);
    uint8_t value_3 = ram8(g, 2u);
    set_ram16(g, 2u, g->x);
    g->a = (high_byte(y) << 8) | value_3;
    g->c = false;
}

ROUTINE(spawn_shot_debris) {
    set_ram8(g, 2u, (uint8_t)g->a);
    set_ram8(g, 3u, 0x37u);
    find_effect_slot(g);
    if (!g->z) {
        return;
    }
    add_ram8(g, WRAM_PLAYER_SHOT_TRAIL_COUNT, 1);
    set_near8(g, g->x, 1u);
    set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
    set_near8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
    set_near8(g, g->x + OBJ_LAYER, ram8(g, 0u));
    set_near8(g, g->x + OBJ_TYPE, ram8(g, 3u));
    set_near8(g, g->x + OBJ_PARAM, ram8(g, 2u));
    set_near8(g, g->x + OBJ_ATTR, (ram8(g, 1u) & 0xC0u) ^ obj8(g, OBJ_ATTR));
    set_ram16(g, 0x0Cu, 0u);
    set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X));
    uint16_t y = obj16(g, OBJ_Y);
    set_near16(g, g->x + OBJ_Y, y);
    uint8_t value = ram8(g, 2u);
    set_ram16(g, 2u, g->x);
    g->a = (high_byte(y) << 8) | value;
}

ROUTINE(spawn_debris_piece) {
    set_ram8(g, 2u, (uint8_t)g->a);
    set_ram8(g, 3u, 0x2Bu);
    find_effect_slot(g);
    if (!g->z) {
        g->c = true;
        return;
    }
    set_near8(g, g->x, 1u);
    set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
    set_near8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
    set_near8(g, g->x + OBJ_LAYER, ram8(g, 0u));
    set_near8(g, g->x + OBJ_TYPE, ram8(g, 3u));
    set_near8(g, g->x + OBJ_PARAM, ram8(g, 2u));
    set_near8(g, g->x + OBJ_ATTR, (ram8(g, 1u) & 0xC0u) ^ obj8(g, OBJ_ATTR));
    set_ram16(g, 0x0Cu, 0u);
    set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X));
    uint16_t y = obj16(g, OBJ_Y);
    set_near16(g, g->x + OBJ_Y, y);
    uint8_t value = ram8(g, 2u);
    set_ram16(g, 2u, g->x);
    g->a = (high_byte(y) << 8) | value;
    g->c = false;
}

ROUTINE(spawn_random_smoke) {
    if ((ram8(g, WRAM_FRAME_COUNTER) & ram8(g, 0u)) == 0u) {
        find_effect_slot(g);
        uint16_t slot = g->x;
        if (g->z) {
            set_near8(g, slot, near8(g, slot) + 1u);
            set_near8(g, slot + OBJ_TYPE, 0x10u);
            set_near8(g, slot + OBJ_STATE, 0u);
            set_near8(g, slot + OBJ_STEP, 0u);
            set_near8(g, slot + OBJ_SUB_STATE, 0x10u);
            set_near8(g, slot + OBJ_PARAM, 0x14u);
            set_near8(g, slot + OBJ_ATTR, 0x34u);
            random(g);
            set_near16(g, slot + OBJ_X, ((g->a & ram16(g, 2u)) - ram16(g, 6u)) + obj16(g, OBJ_X));
            random(g);
            set_ram16(g, 8u, ((g->a & ram16(g, 4u)) - ram16(g, 8u)) + obj16(g, OBJ_Y));
            set_near16(g, slot + OBJ_X_SPEED, 0u);
            set_near16(g, slot + OBJ_Y_SPEED, 0x0180u);
        }
    }
}

ROUTINE(check_player_near_x) {
    set_ram16(g, 0u, (uint8_t)g->y);
    set_ram16(g, 2u, (uint8_t)g->y << 1);
    uint16_t value = (ram16(g, WRAM_PLAYER_X) - obj16(g, OBJ_X)) + ram16(g, 0u);
    if (value >= ram16(g, 2u)) {
        g->a = value;
        g->c = true;
        return;
    }
    g->a = value;
    g->c = false;
}

ROUTINE(check_player_near_y) {
    set_ram16(g, 0u, (uint8_t)g->y);
    set_ram16(g, 2u, (uint8_t)g->y << 1);
    uint16_t value = (ram16(g, WRAM_PLAYER_Y) - obj16(g, OBJ_Y)) + ram16(g, 0u);
    if (value >= ram16(g, 2u)) {
        g->a = value;
        g->c = true;
        return;
    }
    g->a = value;
    g->c = false;
}

ROUTINE(move_brake_by_direction) {
    if ((obj8(g, OBJ_X_SPEED + 1u) & 0x80u) == 0u) {
        move_brake_y_speed_x(g);
        return;
    }
    move_brake_both(g);
}

ROUTINE(show_layer_3_at_object) {
    if ((uint16_t)(((ram16(g, WRAM_CAMERA_X) + 0x0080u) - obj16(g, OBJ_X)) + 0x00E0u) >= 0x01C0u || (uint16_t)((((ram16(g, WRAM_CAMERA_Y) + 0x0080u) + (((uint16_t)(((ram16(g, WRAM_CAMERA_X) + 0x0080u) - obj16(g, OBJ_X)) + 0x00E0u) >= 0x01C0u) ? 1u : 0u)) - obj16(g, OBJ_Y)) + 0x00E0u) >= 0x01C0u) {
        set_ram8(g, WRAM_MAIN_LAYERS, 0x13u);
        g->y = (uint8_t)g->y;
        return;
    }
    set_ram16(g, WRAM_BG3_X, (0u - (obj16(g, OBJ_X) - ram16(g, WRAM_CAMERA_X))) + 0x0030u);
    set_ram16(g, WRAM_BG3_Y, (0u - (obj16(g, OBJ_Y) - ram16(g, WRAM_CAMERA_Y))) + 0x0030u);
    set_ram8(g, WRAM_MAIN_LAYERS, 0x17u);
    g->y = (uint8_t)g->y;
}
