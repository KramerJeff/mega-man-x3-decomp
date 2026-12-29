#include "helpers.h"

ROUTINE(update_kaiser_sigma_mouth) {
    if (obj8(g, OBJ_STATE) == 0u) {
        add_obj8(g, OBJ_STATE, 1);
        set_obj8(g, OBJ_ATTR, 0x3Bu);
        add_obj8(g, OBJ_Y, -1);
        add_obj8(g, OBJ_X, 1);
        set_obj8(g, OBJ_LAYER, 4u);
        set_ram8(g, WRAM_SCENE_VARS + 3u, 6u);
        set_obj8(g, OBJ_Y_ACCEL, 0x3Cu);
        start_anim(g, 0x10u);
        return;
    }
    uint8_t index = 0u;
    if (ram8(g, WRAM_KAISER_INTRO_STEP) == 6u) {
        add_obj8(g, OBJ_Y_ACCEL, -1);
        if (obj8(g, OBJ_Y_ACCEL) == 0u) {
            remove_object(g);
            return;
        }
        index = (uint8_t)g->y;
    } else {
        if (ram8(g, WRAM_SCENE_VARS + 2u) != 0x0Au) {
            return;
        }
        switch (ram8(g, WRAM_KAISER_INTRO_STEP)) {
        case 0u: kaiser_sigma_mouth_still(g); break;
        case 2u: kaiser_sigma_mouth_talk(g); break;
        case 4u:
        case 6u: kaiser_sigma_mouth_close(g); break;
        default: break;
        }
        index = (uint8_t)g->y;
    }
    draw_on_screen(g);
    g->y = index;
    step_anim(g);
}

ROUTINE(kaiser_sigma_mouth_still) {
    (void)g;
}

ROUTINE(kaiser_sigma_mouth_talk) {
    set_ram8(g, 0u, 0x1Bu);
    set_ram8(g, 1u, 0x1Cu);
    set_ram8(g, 2u, 0u);
    set_talking_anim(g);
}

ROUTINE(kaiser_sigma_mouth_close) {
    uint8_t index = 0u;
    if (obj8(g, OBJ_STEP) != 0u) {
        index = (uint8_t)g->y;
    } else {
        add_obj8(g, OBJ_STEP, 1);
        start_anim(g, 0x1Bu);
        index = (uint8_t)g->y;
    }
    g->y = index;
}
