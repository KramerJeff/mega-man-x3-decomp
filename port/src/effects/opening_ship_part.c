#include "helpers.h"

ROUTINE(update_opening_ship_part) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: opening_ship_part_start(g); break;
    case 2u: opening_ship_part_run(g); break;
    case 4u: opening_ship_part_skip_state(g); break;
    case 6u: opening_ship_part_remove(g); break;
    default: break;
    }
}

ROUTINE(opening_ship_part_start) {
    set_obj8(g, OBJ_LAYER, 4u);
    start_anim(g, 0u);
    set_obj8(g, OBJ_STATE, 2u);
}

ROUTINE(opening_ship_part_run) {
    if (obj8(g, OBJ_SUB_STATE) != 0u) {
        set_obj8(g, OBJ_ATTR, near8(g, obj16(g, OBJ_SPAWN_FLAG) + OBJ_ATTR));
        move_object_y(g);
        step_anim(g);
        if (obj8(g, OBJ_VISIBLE) == 0u) {
            set_obj8(g, OBJ_STATE, 4u);
            return;
        }
        draw_on_screen(g);
        return;
    }
    set_obj16(g, OBJ_X, near16(g, obj16(g, OBJ_SPAWN_FLAG) + OBJ_X));
    set_obj16(g, OBJ_Y, near16(g, obj16(g, OBJ_SPAWN_FLAG) + OBJ_Y));
    if (near8(g, obj16(g, OBJ_SPAWN_FLAG) + OBJ_SUB_STATE) == 2u) {
        add_obj8(g, OBJ_SUB_STATE, 1);
        set_obj16(g, OBJ_Y_SPEED, 0x0400u);
    }
    set_obj8(g, OBJ_ATTR, near8(g, obj16(g, OBJ_SPAWN_FLAG) + OBJ_ATTR));
    step_anim(g);
    draw_on_screen(g);
}

ROUTINE(opening_ship_part_skip_state) {
    add_obj8(g, OBJ_STATE, 1);
    add_obj8(g, OBJ_STATE, 1);
}

ROUTINE(opening_ship_part_remove) {
    remove_object(g);
}
