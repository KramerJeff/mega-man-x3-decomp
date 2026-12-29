#include "helpers.h"

ROUTINE(update_detachable_part) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: detachable_part_start(g); break;
    case 2u: detachable_part_run(g); break;
    case 4u: detachable_part_remove(g); break;
    default: break;
    }
}

ROUTINE(detachable_part_start) {
    uint16_t index = 0u;
    if (near8(g, obj16(g, OBJ_X_SPEED + 1u)) == 0u) {
        index = g->y;
    } else {
        if (near8(g, obj16(g, OBJ_X_SPEED + 1u) + 0x3Eu) != 0u) {
            set_obj8(g, OBJ_STATE, 2u);
            set_obj8(g, OBJ_SUB_STATE, 0u);
            start_anim(g, obj8(g, OBJ_Y_ACCEL));
            set_obj16(g, OBJ_Y_ACCEL, obj16(g, OBJ_X_SPEED + 1u));
            return;
        }
        index = (uint8_t)g->y;
    }
    set_obj8(g, OBJ_STATE, 4u);
    g->y = (uint8_t)index;
}

ROUTINE(detachable_part_run) {
    uint16_t second = g->y;
    uint16_t index = 0u;
    if (near8(g, obj16(g, OBJ_Y_ACCEL)) == 0u) {
        index = second;
    } else {
        if (near8(g, obj16(g, OBJ_Y_ACCEL) + 0x3Eu) != 0u) {
            draw_on_screen(g);
            g->y = (uint8_t)second;
            step_anim(g);
            switch (obj8(g, OBJ_SUB_STATE)) {
            case 0u: detachable_part_follow(g); break;
            case 2u: detachable_part_fly_off(g); break;
            default: break;
            }
            return;
        }
        index = (uint8_t)g->y;
    }
    set_obj8(g, OBJ_STATE, 4u);
    g->y = (uint8_t)index;
}

ROUTINE(detachable_part_follow) {
    if (near8(g, obj16(g, OBJ_Y_ACCEL) + 0x3Eu) == 1u) {
        set_obj16(g, OBJ_Y_SPEED, 0x0300u);
        set_obj16(g, OBJ_X_SPEED, 0u);
        set_obj8(g, OBJ_SUB_STATE, 2u);
        g->y = (uint8_t)g->y;
        return;
    }
    set_obj16(g, OBJ_X, near16(g, obj16(g, OBJ_Y_ACCEL) + OBJ_X));
    set_obj16(g, OBJ_Y, near16(g, obj16(g, OBJ_Y_ACCEL) + OBJ_Y));
    set_obj8(g, OBJ_ATTR, near8(g, obj16(g, OBJ_Y_ACCEL) + OBJ_ATTR));
    g->y = (uint8_t)g->y;
}

ROUTINE(detachable_part_fly_off) {
    move_object(g);
}

ROUTINE(detachable_part_remove) {
    remove_object(g);
}
