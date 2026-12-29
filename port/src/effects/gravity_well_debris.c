#include "helpers.h"

ROUTINE(update_gravity_well_debris) {
    uint8_t index = 0u;
    if (obj8(g, OBJ_STATE) == 0u) {
        add_obj8(g, OBJ_STATE, 1);
        set_obj8(g, OBJ_STEP, 0u);
        set_obj8(g, OBJ_ACTIVE, 0x88u);
        set_obj8(g, OBJ_SUB_STATE, 0u);
        set_obj8(g, OBJ_X_ACCEL, 0u);
        set_obj8(g, OBJ_Y_ACCEL, 0u);
        gravity_well_debris_aim(g);
        index = (uint8_t)g->y;
    } else {
        index = (uint8_t)g->y;
    }
    g->y = index;
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u:
    case 2u: gravity_well_debris_run(g); break;
    default: break;
    }
}

ROUTINE(gravity_well_debris_run) {
    uint8_t index = 0u;
    if (obj8(g, OBJ_STEP) != 0u) {
        index = (uint8_t)g->y;
    } else if (ram8(g, 0x10D8u) != 0u && ram8(g, 0x1108u) == 0u && (ram8(g, 0x10E2u) == 0x15u || ram8(g, 0x10E6u) != 0u)) {
        if ((ram8(g, WRAM_FRAME_COUNTER) & obj8(g, OBJ_STEP)) != 0u) {
            index = (uint8_t)g->y;
        } else {
            gravity_well_debris_aim(g);
            index = (uint8_t)g->y;
        }
    } else {
        add_obj8(g, OBJ_STEP, 1);
        set_obj8(g, OBJ_X_SPEED, 0u);
        set_obj8(g, OBJ_X_SPEED + 1u, 0u);
        set_obj8(g, OBJ_Y_SPEED, 0u);
        set_obj8(g, OBJ_Y_SPEED + 1u, 0u);
        set_obj8(g, OBJ_Y_ACCEL, 0x20u);
        index = (uint8_t)g->y;
    }
    move_brake_both(g);
    uint16_t value = ((obj16(g, OBJ_X) - ram16(g, 0x10DDu)) + 0x0010u) + ((obj16(g, OBJ_X) >= ram16(g, 0x10DDu)) ? 1u : 0u);
    if ((value & 0x8000u) != 0u || (value != 0x0020u && value >= 0x0020u)) {
        check_far_off_screen(g);
        if (!g->c) {
            if (obj8(g, OBJ_GROUP) != 0x2Bu || (ram8(g, WRAM_FRAME_COUNTER) & 1u) == 0u) {
                draw_on_screen(g);
            }
            g->y = index;
            return;
        }
    }
    g->y = index;
    remove_object(g);
}

ROUTINE(gravity_well_debris_aim) {
    uint16_t index = 0u;
    if (obj8(g, OBJ_PARAM) != 0x15u) {
        set_ram16(g, 4u, ram16(g, 0x10DDu));
        set_ram16(g, 6u, ram16(g, 0x10E0u));
        set_ram16(g, 0u, obj16(g, OBJ_X));
        set_ram16(g, 2u, obj16(g, OBJ_Y));
        direction_between(g);
        index = ((uint8_t)g->a & 0x1Fu) << 2;
    } else {
        index = 0u;
    }
    set_obj16(g, OBJ_X_SPEED, rom16(g, DIRECTION_X_SPEEDS + index) << 1);
    set_obj16(g, OBJ_Y_SPEED, rom16(g, DIRECTION_Y_SPEEDS + index) << 1);
}
