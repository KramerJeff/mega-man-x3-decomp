#include "helpers.h"

ROUTINE(update_launched_ring) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: launched_ring_start(g); break;
    case 2u: launched_ring_rise(g); break;
    case 4u: launched_ring_remove(g); break;
    default: break;
    }
}

ROUTINE(launched_ring_start) {
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj8(g, OBJ_STATE, 2u);
    start_anim(g, 1u);
    set_obj16(g, OBJ_Y_SPEED, 0x1000u);
    set_obj16(g, OBJ_X_SPEED, 0u);
}

ROUTINE(launched_ring_rise) {
    draw_on_screen(g);
    step_anim(g);
    uint16_t second = g->y;
    move_object(g);
    if ((int16_t)(obj16(g, OBJ_Y) - 0x01F8u) < 0) {
        g->y = (uint8_t)second;
        launched_ring_remove(g);
        return;
    }
    if (near8(g, obj16(g, OBJ_Y_ACCEL)) != 0u && near8(g, obj16(g, OBJ_Y_ACCEL) + OBJ_STATE) != 4u) {
        g->y = (uint8_t)second;
        return;
    }
    set_obj8(g, OBJ_STATE, 4u);
    g->y = (uint8_t)second;
}

ROUTINE(launched_ring_remove) {
    remove_object(g);
}
