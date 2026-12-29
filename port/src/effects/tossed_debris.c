#include "helpers.h"

ROUTINE(update_tossed_debris) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: tossed_debris_start(g); break;
    case 2u: tossed_debris_fly(g); break;
    case 4u: tossed_debris_remove(g); break;
    default: break;
    }
}

ROUTINE(tossed_debris_start) {
    set_obj8(g, OBJ_Y_ACCEL, 0x30u);
    set_obj8(g, OBJ_X_ACCEL, 0u);
    set_obj8(g, OBJ_LAYER, 4u);
    random(g);
    set_obj16(g, OBJ_Y_SPEED, g->a & 0x03FFu);
    set_obj8(g, OBJ_STATE, 2u);
    g->a = (high_byte(obj16(g, OBJ_Y_SPEED)) << 8) | obj8(g, OBJ_ANIM_FLAGS);
    set_anim(g);
}

ROUTINE(tossed_debris_fly) {
    move_brake_both_signed(g);
    if ((ram8(g, WRAM_TASK_FRAMES) & 1u) == 0u) {
        draw_on_screen(g);
        if (obj8(g, OBJ_VISIBLE) == 0u) {
            set_obj8(g, OBJ_STATE, 4u);
        }
    }
}

ROUTINE(tossed_debris_remove) {
    remove_object(g);
}
