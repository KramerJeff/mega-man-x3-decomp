#include "helpers.h"

ROUTINE(update_helit_propeller) {
    g->y = (uint8_t)g->y;
    switch (obj8(g, OBJ_STATE)) {
    case 0u: helit_propeller_start(g); break;
    case 2u: helit_propeller_follow(g); break;
    case 4u: helit_propeller_remove(g); break;
    default: break;
    }
}

ROUTINE(helit_propeller_start) {
    set_obj8(g, OBJ_LAYER, 2u);
    start_anim(g, 1u);
    set_obj8(g, OBJ_STATE, 2u);
    draw_on_screen(g);
}

ROUTINE(helit_propeller_follow) {
    set_obj16(g, OBJ_Y, near16(g, obj16(g, OBJ_X_SPEED) + OBJ_Y));
    set_obj16(g, OBJ_X, near16(g, obj16(g, OBJ_X_SPEED) + OBJ_X));
    if (near8(g, obj16(g, OBJ_X_SPEED)) == 0u) {
        helit_propeller_remove(g);
        return;
    }
    if (near8(g, obj16(g, OBJ_X_SPEED) + OBJ_STATE) == 4u) {
        set_obj8(g, OBJ_STATE, 4u);
    }
    g->y = (uint8_t)g->y;
    step_anim(g);
    draw_on_screen(g);
}

ROUTINE(helit_propeller_remove) {
    remove_object(g);
}
