#include "helpers.h"

ROUTINE(update_rising_fire) {
    if (obj8(g, OBJ_PARAM) == 0u) {
        g->y = (uint8_t)g->y;
        switch (obj8(g, OBJ_STATE)) {
        case 0u: rising_fire_start(g); break;
        case 2u:
        case 6u:
        case 8u:
        case 0x0Au: rising_fire_run(g); break;
        case 4u: rising_fire_remove(g); break;
        default: break;
        }
        return;
    }
    g->y = (uint8_t)g->y;
    switch (obj8(g, OBJ_STATE)) {
    case 0u: rising_fire_floor_start(g); break;
    case 2u:
    case 6u:
    case 8u:
    case 0x0Au: rising_fire_floor_run(g); break;
    case 4u: rising_fire_floor_remove(g); break;
    default: break;
    }
}

ROUTINE(rising_fire_start) {
    init_object(g);
    set_obj8(g, OBJ_DAMAGE, 1u);
    set_obj8(g, OBJ_LAYER, 0x0Cu);
    set_obj8(g, OBJ_HEALTH, 1u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | 0x30u);
    rising_fire_spawn_floor(g);
    set_obj16(g, OBJ_X, ram16(g, WRAM_CAMERA_MIN_X) + 0x0080u);
    set_obj16(g, OBJ_Y, ram16(g, WRAM_CAMERA_MIN_Y) + 0x01BCu);
    set_obj16(g, OBJ_HITBOX, (uint16_t)RISING_FIRE_START_DATA);
    set_obj16(g, 0x34u, 0x00F8u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
}

ROUTINE(rising_fire_run) {
    set_obj16(g, OBJ_X, ram16(g, WRAM_CAMERA_MIN_X) + 0x0080u);
    if (obj16(g, 0x34u) == 0u) {
        set_obj16(g, OBJ_Y, ram16(g, WRAM_CAMERA_MIN_Y) + 0x00C4u);
    } else {
        add_obj16(g, 0x34u, -1);
        add_obj16(g, OBJ_Y, -1);
    }
    set_obj16(g, OBJ_HITBOX, (uint16_t)RISING_FIRE_START_DATA);
    if (ram16(g, WRAM_PLAYER_X) >= 0x0900u) {
        set_obj8(g, OBJ_STATE, 4u);
        return;
    }
    hurt_player_on_touch(g);
    draw_on_screen(g);
}

ROUTINE(rising_fire_remove) {
    remove_and_respawn(g);
}

ROUTINE(rising_fire_floor_start) {
    init_object(g);
    set_obj8(g, OBJ_LAYER, 0x0Cu);
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | 0x30u);
    rising_fire_floor_push_player(g);
    rising_fire_floor_place(g);
    rising_fire_floor_carry_player(g);
}

ROUTINE(rising_fire_floor_run) {
    rising_fire_floor_push_player(g);
    rising_fire_floor_place(g);
    rising_fire_floor_carry_player(g);
    if (ram16(g, WRAM_PLAYER_X) >= 0x0900u) {
        set_obj8(g, OBJ_STATE, 4u);
        return;
    }
    draw_on_screen(g);
    set_obj8(g, OBJ_VISIBLE, 0u);
}

ROUTINE(rising_fire_floor_remove) {
    remove_and_respawn(g);
}

ROUTINE(rising_fire_floor_place) {
    set_obj16(g, OBJ_HITBOX, (uint16_t)RISING_FIRE_START_DATA);
    set_obj16(g, OBJ_X, ram16(g, WRAM_CAMERA_MIN_X) + 0x0080u);
    set_obj16(g, OBJ_Y, ram16(g, WRAM_CAMERA_MIN_Y) + 0x00F0u);
}

ROUTINE(rising_fire_floor_push_player) {
    set_obj8(g, OBJ_CONTACT, 0x80u);
    set_a8(g, 0x80u);
    push_player_out(g);
}

ROUTINE(rising_fire_floor_carry_player) {
    uint16_t second = g->y;
    if ((obj8(g, OBJ_CONTACT) & 0x7Fu) != 0u) {
        carry_player(g);
    }
    g->y = (uint8_t)second;
}

ROUTINE(rising_fire_spawn_floor) {
    find_enemy_slot(g);
    if (g->z) {
        set_near16(g, g->x + OBJ_X, ram16(g, WRAM_CAMERA_MIN_X) + 0x0080u);
        set_near16(g, g->x + OBJ_Y, ram16(g, WRAM_CAMERA_MIN_Y) + 0x00F0u);
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR));
        set_near8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
        set_near8(g, g->x + OBJ_TYPE, obj8(g, OBJ_TYPE));
        set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
        set_near8(g, g->x + OBJ_PARAM, 1u);
        set_near8(g, g->x + OBJ_STATE, 0u);
        set_near8(g, g->x + OBJ_SUB_STATE, 0u);
        set_near8(g, g->x + OBJ_STEP, 0u);
    }
}
