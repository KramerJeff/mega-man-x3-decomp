#include "helpers.h"

ROUTINE(update_drill_arm_segment) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: drill_arm_segment_start(g); break;
    case 2u: drill_arm_segment_run(g); break;
    case 4u: drill_arm_segment_remove(g); break;
    default: break;
    }
}

ROUTINE(drill_arm_segment_start) {
    set_obj8(g, OBJ_STATE, 2u);
    start_anim(g, obj8(g, OBJ_STEP));
    set_obj8(g, OBJ_Y_ACCEL, obj8(g, OBJ_LAYER));
}

ROUTINE(drill_arm_segment_run) {
    uint16_t second = g->y;
    draw_on_screen(g);
    if (ram8(g, 0x1CDA0u + obj8(g, OBJ_SUB_STATE)) == 0u) {
        set_obj8(g, OBJ_LAYER, obj8(g, OBJ_Y_ACCEL));
        g->y = (uint8_t)second;
        return;
    }
    if (ram8(g, 0x1CDA0u + obj8(g, OBJ_SUB_STATE)) == 1u) {
        g->y = (uint8_t)second;
        drill_arm_segment_remove(g);
        return;
    }
    set_obj8(g, OBJ_LAYER, 0x0Cu);
    g->y = (uint8_t)second;
}

ROUTINE(drill_arm_segment_remove) {
    remove_object(g);
}
