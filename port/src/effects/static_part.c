#include "helpers.h"

ROUTINE(update_static_part) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: static_part_start(g); break;
    case 2u: static_part_run(g); break;
    case 4u: static_part_remove(g); break;
    default: break;
    }
}

ROUTINE(static_part_start) {
    set_obj8(g, OBJ_LAYER, 0u);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xCFu);
    start_anim(g, obj8(g, OBJ_PARAM));
}

ROUTINE(static_part_run) {
    uint16_t second = g->y;
    draw_on_screen(g);
    if (near8(g, obj16(g, OBJ_Y_ACCEL) + 0x3Bu) != 2u) {
        g->y = (uint8_t)second;
        return;
    }
    g->y = (uint8_t)second;
    static_part_remove(g);
}

ROUTINE(static_part_remove) {
    remove_object(g);
}
