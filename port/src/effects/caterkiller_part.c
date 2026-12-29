#include "helpers.h"

ROUTINE(update_caterkiller_part) {
    g->y = (uint8_t)g->y;
    switch (obj8(g, OBJ_STATE)) {
    case 0u: caterkiller_part_start(g); break;
    case 2u: caterkiller_part_run(g); break;
    case 4u: caterkiller_part_remove(g); break;
    default: break;
    }
}

ROUTINE(caterkiller_part_start) {
    set_obj8(g, OBJ_LAYER, 6u);
    start_anim(g, 1u);
    set_obj8(g, OBJ_STATE, 2u);
    draw_on_screen(g);
}

ROUTINE(caterkiller_part_run) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: caterkiller_part_anim_one(g); break;
    case 2u: caterkiller_part_anim_zero(g); break;
    case 4u: caterkiller_part_stopped(g); break;
    default: break;
    }
    set_obj16(g, OBJ_Y, near16(g, obj16(g, OBJ_X_SPEED) + OBJ_Y));
    set_obj16(g, OBJ_X, near16(g, obj16(g, OBJ_X_SPEED) + OBJ_X));
    if (near8(g, obj16(g, OBJ_X_SPEED)) == 0u) {
        caterkiller_part_remove(g);
        return;
    }
    if (near8(g, obj16(g, OBJ_X_SPEED) + OBJ_STATE) == 4u) {
        set_obj8(g, OBJ_STATE, 4u);
    }
    uint8_t index = 0u;
    if (obj8(g, OBJ_SUB_STATE) == 4u) {
        index = (uint8_t)g->y;
    } else {
        g->y = (uint8_t)g->y;
        step_anim(g);
        index = (uint8_t)g->y;
    }
    g->y = index;
    draw_on_screen(g);
}

ROUTINE(caterkiller_part_anim_one) {
    if (near8(g, obj16(g, OBJ_X_SPEED) + OBJ_X_ACCEL) == 1u) {
        start_anim(g, 0u);
        set_obj8(g, OBJ_SUB_STATE, 2u);
        return;
    }
    if (near8(g, obj16(g, OBJ_X_SPEED) + OBJ_X_ACCEL) != 2u) {
        g->y = (uint8_t)g->y;
        return;
    }
    set_obj8(g, OBJ_SUB_STATE, 4u);
    g->y = (uint8_t)g->y;
}

ROUTINE(caterkiller_part_anim_zero) {
    if (near8(g, obj16(g, OBJ_X_SPEED) + OBJ_X_ACCEL) == 0u) {
        start_anim(g, 1u);
        set_obj8(g, OBJ_SUB_STATE, 0u);
        return;
    }
    if (near8(g, obj16(g, OBJ_X_SPEED) + OBJ_X_ACCEL) != 2u) {
        g->y = (uint8_t)g->y;
        return;
    }
    set_obj8(g, OBJ_SUB_STATE, 4u);
    g->y = (uint8_t)g->y;
}

ROUTINE(caterkiller_part_stopped) {
    if (near8(g, obj16(g, OBJ_X_SPEED) + OBJ_X_ACCEL) == 0u) {
        start_anim(g, 1u);
        set_obj8(g, OBJ_SUB_STATE, 0u);
        return;
    }
    if (near8(g, obj16(g, OBJ_X_SPEED) + OBJ_X_ACCEL) != 1u) {
        g->y = (uint8_t)g->y;
        return;
    }
    start_anim(g, 0u);
    set_obj8(g, OBJ_SUB_STATE, 2u);
}

ROUTINE(caterkiller_part_remove) {
    remove_object(g);
}
