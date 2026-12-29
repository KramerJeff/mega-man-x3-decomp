#include "helpers.h"

ROUTINE(update_passing_carrier) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: passing_carrier_start(g); break;
    case 2u:
    case 6u:
    case 8u:
    case 0x0Au: passing_carrier_run(g); break;
    case 4u: passing_carrier_remove(g); break;
    default: break;
    }
}

ROUTINE(passing_carrier_start) {
    init_object(g);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_GROUP, obj8(g, OBJ_ATTR) | 0x40u);
    set_obj8(g, 0x34u, obj8(g, OBJ_GROUP));
    set_obj8(g, OBJ_SPRITE_SET, 0x26u);
    set_obj8(g, 0x35u, rom8(g, PASSING_CARRIER_START_DATA_2 + (uint8_t)(obj8(g, OBJ_PARAM) << 3)));
    set_obj16(g, 0x36u, rom16(g, PASSING_CARRIER_START_DATA_3 + (uint8_t)(obj8(g, OBJ_PARAM) << 3)));
    set_obj16(g, OBJ_X_SPEED, rom16(g, PASSING_CARRIER_START_DATA_4 + (uint8_t)(obj8(g, OBJ_PARAM) << 3)));
    set_obj16(g, OBJ_Y_ACCEL, 0x0020u);
    set_obj8(g, 0x38u, obj8(g, OBJ_PARAM) << 3);
    set_obj8(g, OBJ_LAYER, rom8(g, PASSING_CARRIER_START_DATA_5 + rom8(g, PASSING_CARRIER_START_DATA + obj8(g, 0x38u))));
    g->a = rom8(g, PASSING_CARRIER_START_DATA + obj8(g, 0x38u));
    set_anim(g);
}

ROUTINE(passing_carrier_run) {
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | obj8(g, OBJ_GROUP));
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: passing_carrier_wait(g); break;
    case 2u: passing_carrier_fly(g); break;
    case 4u: passing_carrier_fall(g); break;
    default: break;
    }
}

ROUTINE(passing_carrier_wait) {
    add_obj16(g, 0x36u, -1);
    if (obj16(g, 0x36u) == 0u) {
        set_obj16(g, OBJ_X, (rom8(g, PASSING_CARRIER_WAIT_DATA + obj8(g, 0x38u)) - 0x0028u) + ram16(g, WRAM_CAMERA_X));
        set_obj16(g, OBJ_Y, rom8(g, PASSING_CARRIER_WAIT_DATA_2 + obj8(g, 0x38u)) + ram16(g, WRAM_CAMERA_Y));
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_obj8(g, OBJ_SUB_STATE, 1);
        set_obj8(g, OBJ_VISIBLE, 0u);
    }
}

ROUTINE(passing_carrier_fly) {
    add_obj8(g, 0x35u, -1);
    if (obj8(g, 0x35u) != 0u) {
        if (obj8(g, OBJ_VISIBLE) == 0u) {
            move_object_x(g);
            step_anim(g);
            draw_near_screen(g);
            return;
        }
    } else {
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_obj8(g, OBJ_SUB_STATE, 1);
    }
    set_obj8(g, 0x34u, 0u);
    move_object_x(g);
    step_anim(g);
    draw_near_screen(g);
}

ROUTINE(passing_carrier_fall) {
    if ((obj8(g, OBJ_VISIBLE) | obj8(g, 0x34u)) == 0u) {
        set_obj8(g, OBJ_STATE, 4u);
        set_obj8(g, OBJ_SUB_STATE, 0u);
        return;
    }
    if (((uint16_t)(0xFA80u - obj16(g, OBJ_Y_SPEED)) & 0x8000u) == 0u) {
        set_obj16(g, OBJ_Y_SPEED, 0xFA80u);
    }
    move_brake_both(g);
    passing_carrier_spawn_explosions(g);
    step_anim(g);
    draw_near_screen(g);
}

ROUTINE(passing_carrier_spawn_explosions) {
    set_ram16(g, 0u, rom16(g, PASSING_CARRIER_SPAWN_EXPLOSIONS_DATA + (uint8_t)(rom8(g, PASSING_CARRIER_START_DATA + obj8(g, 0x38u)) << 3)));
    set_ram16(g, 2u, rom16(g, PASSING_CARRIER_SPAWN_EXPLOSIONS_DATA_2 + (uint8_t)(rom8(g, PASSING_CARRIER_START_DATA + obj8(g, 0x38u)) << 3)));
    set_ram16(g, 4u, rom16(g, PASSING_CARRIER_SPAWN_EXPLOSIONS_DATA_3 + (uint8_t)(rom8(g, PASSING_CARRIER_START_DATA + obj8(g, 0x38u)) << 3)));
    set_ram16(g, 6u, rom16(g, PASSING_CARRIER_SPAWN_EXPLOSIONS_DATA_4 + (uint8_t)(rom8(g, PASSING_CARRIER_START_DATA + obj8(g, 0x38u)) << 3)));
    set_ram16(g, 8u, 3u);
    spawn_random_explosions(g);
}

ROUTINE(passing_carrier_remove) {
    if (obj8(g, OBJ_SUB_STATE) != 0u) {
        remove_object(g);
        return;
    }
    add_obj8(g, OBJ_SUB_STATE, 1);
}
