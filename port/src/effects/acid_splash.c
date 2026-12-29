#include "helpers.h"

ROUTINE(update_acid_splash) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: acid_splash_start(g); break;
    case 2u: acid_splash_run(g); break;
    case 4u: acid_splash_remove(g); break;
    default: break;
    }
}

ROUTINE(acid_splash_start) {
    set_obj8(g, OBJ_LAYER, 2u);
    start_anim(g, obj8(g, OBJ_X_ACCEL));
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, obj8(g, OBJ_PARAM) << 1);
}

ROUTINE(acid_splash_run) {
    uint16_t second = g->y;
    if (near8(g, obj16(g, OBJ_Y_SPEED)) == 0u) {
        acid_splash_remove(g);
        return;
    }
    if (near8(g, obj16(g, OBJ_Y_SPEED) + OBJ_STATE) == 4u) {
        acid_splash_remove(g);
        return;
    }
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: acid_splash_once(g); break;
    case 2u: acid_splash_on_floor(g); break;
    default: break;
    }
    g->y = (uint8_t)second;
    step_anim(g);
    draw_on_screen(g);
}

ROUTINE(acid_splash_remove) {
    remove_object(g);
}

ROUTINE(acid_splash_once) {
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u) {
        remove_object(g);
    }
}

ROUTINE(acid_splash_on_floor) {
    set_ram16(g, 0u, ram16(g, 0x1CD9Au) - 0x0138u);
    set_obj16(g, OBJ_Y, (ram16(g, WRAM_CAMERA_Y) + 0x00C8u) - ram16(g, 0u));
    if (ram8(g, 0x1CD97u) != 0u) {
        remove_object(g);
    }
}
