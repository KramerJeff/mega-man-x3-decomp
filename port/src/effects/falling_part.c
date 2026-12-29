#include "helpers.h"

ROUTINE(update_falling_part) {
    g->y = (uint8_t)g->y;
    switch (obj8(g, OBJ_STATE)) {
    case 0u: falling_part_start(g); break;
    case 2u: falling_part_run(g); break;
    case 4u: falling_part_remove(g); break;
    default: break;
    }
}

ROUTINE(falling_part_start) {
    uint8_t value = 0u;
    if (obj8(g, OBJ_PARAM) >= 4u) {
        set_obj8(g, OBJ_LAYER, 4u);
        value = 1u;
    } else {
        set_obj8(g, OBJ_LAYER, 6u);
        value = 9u;
    }
    start_anim(g, value);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj8(g, OBJ_STATE, 2u);
    draw_on_screen(g);
}

ROUTINE(falling_part_run) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: falling_part_follow(g); break;
    case 2u: falling_part_fall(g); break;
    default: break;
    }
}

ROUTINE(falling_part_follow) {
    uint16_t second = g->y;
    set_obj16(g, OBJ_Y, near16(g, obj16(g, OBJ_Y_ACCEL) + OBJ_Y));
    set_obj16(g, OBJ_X, near16(g, obj16(g, OBJ_Y_ACCEL) + OBJ_X));
    if (near8(g, obj16(g, OBJ_Y_ACCEL) + OBJ_STATE) == 4u) {
        falling_part_launch(g);
        set_obj8(g, OBJ_SUB_STATE, 2u);
    }
    g->y = (uint8_t)second;
    step_anim(g);
    draw_on_screen(g);
}

ROUTINE(falling_part_fall) {
    uint8_t x_accel = obj8(g, OBJ_X_ACCEL);
    uint8_t y_accel = obj8(g, OBJ_Y_ACCEL);
    set_obj8(g, OBJ_Y_ACCEL, 0x40u);
    set_obj8(g, OBJ_X_ACCEL, 0u);
    move_brake_both(g);
    set_obj8(g, OBJ_X_ACCEL, x_accel);
    set_obj8(g, OBJ_Y_ACCEL, y_accel);
    step_anim(g);
    if ((ram8(g, WRAM_FRAME_COUNTER) & 1u) == 0u) {
        draw_on_screen(g);
        if (obj8(g, OBJ_VISIBLE) == 0u) {
            set_obj8(g, OBJ_STATE, 4u);
        }
    }
}

ROUTINE(falling_part_remove) {
    remove_object(g);
}

ROUTINE(falling_part_launch) {
    set_obj16(g, OBJ_X_SPEED, rom16(g, CIRCLE_X_SPEEDS + 0x0074u) - 0x0100u);
    set_obj16(g, OBJ_Y_SPEED, rom16(g, CIRCLE_Y_SPEEDS + 0x0074u) + 0x0280u);
    if ((obj8(g, OBJ_PARAM) & 4u) != 0u) {
        set_obj16(g, OBJ_Y_SPEED, obj16(g, OBJ_Y_SPEED) + 0x0180u);
    }
    g->y = (uint8_t)g->y;
}
