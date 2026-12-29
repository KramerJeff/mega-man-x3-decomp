#include "helpers.h"

ROUTINE(update_drill_arm) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: drill_arm_start(g); break;
    case 2u: drill_arm_run(g); break;
    case 4u:
    case 6u:
    case 8u: drill_arm_go_on(g); break;
    default: break;
    }
}

ROUTINE(drill_arm_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SPRITE_SET, 0x3Du);
    set_obj8(g, OBJ_TILE_BASE, ram8(g, WRAM_RIDE_ARMOUR_FLAGS + 13u));
    set_obj8(g, OBJ_LAYER, ram8(g, WRAM_RIDE_ARMOUR_FLAGS + 7u));
    if (obj8(g, OBJ_PARAM) != 0u) {
        set_obj8(g, OBJ_SUB_STATE, 6u);
        add_obj8(g, OBJ_INVULNERABLE, 1);
        set_obj8(g, OBJ_FRAME, 9u);
        drill_arm_run(g);
        return;
    }
    start_anim(g, 1u);
    uint16_t second = g->y;
    set_obj8(g, 0x39u, 0u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    find_shot_slot(g);
    if (g->z) {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, obj8(g, OBJ_TYPE));
        set_near8(g, g->x + OBJ_PARAM, near8(g, g->x + OBJ_PARAM) + 1u);
    }
    g->y = (uint8_t)second;
    drill_arm_run(g);
}

ROUTINE(drill_arm_go_on) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, obj8(g, 0x38u));
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    drill_arm_run(g);
}

ROUTINE(drill_arm_run) {
    set_obj8(g, OBJ_ATTR, ram8(g, WRAM_RIDE_ARMOUR_FLAGS + 6u));
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: drill_arm_extend(g); break;
    case 2u: drill_arm_hold(g); break;
    case 4u: drill_arm_pull_in(g); break;
    case 6u: drill_arm_shaft_extend(g); break;
    case 8u: drill_arm_shaft_hold(g); break;
    case 0x0Au: drill_arm_shaft_pull_in(g); break;
    default: break;
    }
}

ROUTINE(drill_arm_extend) {
    if ((int8_t)(obj8(g, 0x39u) - 7u) >= 0) {
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_obj8(g, OBJ_SUB_STATE, 1);
        set_obj8(g, 0x37u, 0x1Cu);
    } else {
        add_obj8(g, 0x39u, 1);
    }
    step_anim(g);
    drill_arm_place(g);
    draw_on_screen(g);
}

ROUTINE(drill_arm_hold) {
    add_obj8(g, 0x37u, -1);
    if (obj8(g, 0x37u) == 0u) {
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_obj8(g, OBJ_SUB_STATE, 1);
    }
    step_anim(g);
    drill_arm_place(g);
    draw_on_screen(g);
}

ROUTINE(drill_arm_pull_in) {
    if (obj8(g, 0x39u) == 0u) {
        remove_enemy(g);
        return;
    }
    add_obj8(g, 0x39u, -1);
    step_anim(g);
    drill_arm_place(g);
    draw_on_screen(g);
}

ROUTINE(drill_arm_shaft_extend) {
    if (((uint8_t)((obj8(g, OBJ_FRAME) & 0x7Fu) - 0x0Fu) & 0x80u) == 0u) {
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_obj8(g, OBJ_SUB_STATE, 1);
        set_obj8(g, 0x37u, 0x1Eu);
    } else {
        add_obj8(g, OBJ_FRAME, 1);
    }
    drill_arm_shaft_place(g);
    draw_near_screen(g);
}

ROUTINE(drill_arm_shaft_hold) {
    add_obj8(g, 0x37u, -1);
    if (obj8(g, 0x37u) == 0u) {
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_obj8(g, OBJ_SUB_STATE, 1);
    }
    drill_arm_shaft_place(g);
    draw_near_screen(g);
}

ROUTINE(drill_arm_shaft_pull_in) {
    add_obj8(g, OBJ_FRAME, -1);
    if (obj8(g, OBJ_FRAME) == 9u || (int8_t)(obj8(g, OBJ_FRAME) - 9u) < 0) {
        remove_enemy(g);
        return;
    }
    drill_arm_shaft_place(g);
    draw_near_screen(g);
}

ROUTINE(drill_arm_place) {
    uint16_t value = 0u;
    if ((obj16(g, OBJ_GROUP) & 0x4000u) != 0u) {
        value = obj8(g, 0x39u) << 3;
    } else {
        value = 0u - (obj8(g, 0x39u) << 3);
    }
    set_ram16(g, 0u, value);
    uint16_t value_2 = 0u;
    if ((obj16(g, OBJ_GROUP) & 0x4000u) == 0u) {
        value_2 = 0xFFD4u;
    } else {
        value_2 = 0x002Cu;
    }
    set_obj16(g, OBJ_X, (value_2 + ram16(g, WRAM_VEHICLE_X)) + ram16(g, 0u));
    set_obj16(g, OBJ_Y, ram16(g, WRAM_VEHICLE_Y) + 5u);
    set_obj8(g, 0x38u, obj8(g, OBJ_SUB_STATE));
}

ROUTINE(drill_arm_shaft_place) {
    g->a = 0xFF94u;
    negate_if_mirrored(g);
    set_obj16(g, OBJ_X, g->a + ram16(g, WRAM_VEHICLE_X));
    set_obj16(g, OBJ_Y, ram16(g, WRAM_VEHICLE_Y) + 6u);
}
