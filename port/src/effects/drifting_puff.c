#include "helpers.h"

ROUTINE(update_drifting_puff) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: drifting_puff_start(g); break;
    case 2u: drifting_puff_run(g); break;
    case 4u: drifting_puff_remove(g); break;
    default: break;
    }
}

ROUTINE(drifting_puff_start) {
    set_obj8(g, OBJ_LAYER, 2u);
    set_obj8(g, OBJ_STATE, 2u);
    start_anim(g, obj8(g, OBJ_Y_ACCEL));
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj8(g, OBJ_X_ACCEL, 0u);
    set_obj8(g, OBJ_Y_ACCEL, 0u);
}

ROUTINE(drifting_puff_run) {
    uint16_t second = g->y;
    move_brake_both_signed(g);
    draw_on_screen(g);
    uint8_t index = 0u;
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        index = second;
    } else {
        step_anim(g);
        if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
            return;
        }
        index = (uint8_t)g->y;
    }
    set_obj8(g, OBJ_STATE, 4u);
    g->y = index;
}

ROUTINE(drifting_puff_remove) {
    remove_object(g);
}
