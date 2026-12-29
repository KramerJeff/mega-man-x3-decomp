#include "helpers.h"

ROUTINE(update_opening_ship) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: opening_ship_start(g); break;
    case 2u:
    case 6u:
    case 8u:
    case 0x0Au: opening_ship_run(g); break;
    case 4u: opening_ship_remove(g); break;
    default: break;
    }
}

ROUTINE(opening_ship_start) {
    init_object(g);
    set_obj8(g, OBJ_GROUP, obj8(g, OBJ_ATTR) | 0x40u);
    set_obj8(g, OBJ_LAYER, 4u);
    start_anim(g, 1u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)OPENING_SHIP_START_DATA);
    set_obj16(g, OBJ_X, ram16(g, WRAM_CAMERA_X) - 0x0080u);
    set_obj16(g, OBJ_Y, ram16(g, WRAM_CAMERA_Y) + 0x0080u);
    set_obj16(g, OBJ_X_SPEED, 0x0300u);
    set_obj16(g, OBJ_Y_ACCEL, 0x0040u);
    find_effect_slot(g);
    if (g->z) {
        set_a8(g, 0x13u);
        opening_ship_set_up_part(g);
    }
    set_obj8(g, OBJ_STATE, 2u);
}

ROUTINE(opening_ship_set_up_part) {
    set_near8(g, g->x + OBJ_TYPE, (uint8_t)g->a);
    set_near8(g, g->x, near8(g, g->x) + 1u);
    set_near8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR));
    set_near8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
    set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
    set_near8(g, g->x + OBJ_LAYER, obj8(g, OBJ_LAYER));
    set_near16(g, g->x + OBJ_SPAWN_FLAG, g->dp);
}

ROUTINE(opening_ship_run) {
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | obj8(g, OBJ_GROUP));
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: opening_ship_fly(g); break;
    case 2u: opening_ship_crash(g); break;
    default: break;
    }
}

ROUTINE(opening_ship_fly) {
    if (((uint16_t)((ram16(g, WRAM_CAMERA_X) + 0x0080u) - obj16(g, OBJ_X)) & 0x8000u) != 0u) {
        set_obj16(g, OBJ_X, ram16(g, WRAM_CAMERA_X) + 0x0080u);
        set_obj16(g, OBJ_X_SPEED, 0x0200u);
    }
    move_object_x(g);
    set_obj8(g, OBJ_HEALTH, 0x7Fu);
    take_shot_hits(g);
    if (!g->z && !g->v && !g->n) {
        set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xF1u);
    }
    if ((int16_t)(ram16(g, WRAM_CAMERA_X) - 0x0A00u) >= 0) {
        set_obj8(g, OBJ_X_SPEED, 0u);
        set_obj8(g, OBJ_X_SPEED + 1u, 0u);
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_obj8(g, OBJ_SUB_STATE, 1);
    }
    draw_near_screen(g);
}

ROUTINE(opening_ship_crash) {
    uint16_t y_speed = obj16(g, OBJ_Y_SPEED);
    if ((int16_t)(0xFA80u - y_speed) >= 0) {
        set_obj16(g, OBJ_Y_SPEED, 0xFA80u);
    }
    move_brake_both(g);
    collide_terrain(g);
    uint16_t second = g->y;
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 4u) == 0u) {
        set_ram16(g, 0u, 0xFFC1u);
        set_ram16(g, 2u, 0u);
        set_ram16(g, 4u, 0x007Fu);
        set_ram16(g, 6u, 0x002Fu);
        set_ram16(g, 8u, 3u);
        spawn_random_explosions(g);
        draw_near_screen(g);
        return;
    }
    set_obj8(g, OBJ_STATE, 4u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_ram8(g, 0u, obj8(g, OBJ_LAYER));
    set_ram8(g, 1u, 0u);
    uint8_t value = 2u;
    bool flag = 0xFA80u >= y_speed;
    for (;;) {
        set_a8(g, value);
        g->c = flag;
        spawn_debris_piece(g);
        if (g->c || (int8_t)((uint8_t)g->a - 0x10u) >= 0) {
            break;
        }
        value = (uint8_t)g->a + 1u;
        flag = (uint8_t)g->a >= 0x10u;
    }
    g->y = (uint8_t)second;
}

ROUTINE(opening_ship_remove) {
    if (obj8(g, OBJ_SUB_STATE) != 0u) {
        remove_object(g);
        return;
    }
    add_obj8(g, OBJ_SUB_STATE, 1);
}
