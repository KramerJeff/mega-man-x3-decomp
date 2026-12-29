#include "helpers.h"

ROUTINE(update_cargo_flyer_part) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: cargo_flyer_part_start(g); break;
    case 2u: cargo_flyer_part_follow(g); break;
    case 4u: cargo_flyer_part_skip_state(g); break;
    case 6u: cargo_flyer_part_remove(g); break;
    default: break;
    }
}

ROUTINE(cargo_flyer_part_start) {
    set_obj8(g, OBJ_LAYER, 4u);
    start_anim(g, 0u);
    set_obj8(g, OBJ_STATE, 2u);
}

ROUTINE(cargo_flyer_part_follow) {
    set_obj16(g, OBJ_X, near16(g, obj16(g, OBJ_X_SPEED) + OBJ_X));
    set_obj16(g, OBJ_Y, near16(g, obj16(g, OBJ_X_SPEED) + OBJ_Y));
    if (near8(g, obj16(g, OBJ_X_SPEED) + OBJ_STATE) == 4u) {
        set_obj8(g, OBJ_STATE, 4u);
    }
    set_obj8(g, OBJ_ATTR, near8(g, obj16(g, OBJ_X_SPEED) + OBJ_ATTR));
    step_anim(g);
    draw_on_screen(g);
}

ROUTINE(cargo_flyer_part_skip_state) {
    add_obj8(g, OBJ_STATE, 1);
    add_obj8(g, OBJ_STATE, 1);
}

ROUTINE(cargo_flyer_part_remove) {
    remove_object(g);
}
