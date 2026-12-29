#include "helpers.h"

ROUTINE(update_mosquitus_rotor) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: mosquitus_rotor_start(g); break;
    case 2u: mosquitus_rotor_follow(g); break;
    case 4u: mosquitus_rotor_boss_dying(g); break;
    default: break;
    }
}

ROUTINE(mosquitus_rotor_start) {
    set_obj8(g, OBJ_STATE, 2u);
    start_anim(g, 7u);
}

ROUTINE(mosquitus_rotor_follow) {
    uint16_t second = g->y;
    if (near8(g, obj16(g, OBJ_X_SPEED) + OBJ_STATE) == 4u) {
        set_obj8(g, OBJ_STATE, near8(g, obj16(g, OBJ_X_SPEED) + OBJ_STATE));
    }
    set_obj8(g, OBJ_ATTR, near8(g, obj16(g, OBJ_X_SPEED) + OBJ_ATTR));
    set_obj16(g, OBJ_X, near16(g, obj16(g, OBJ_X_SPEED) + OBJ_X));
    set_obj16(g, OBJ_Y, near16(g, obj16(g, OBJ_X_SPEED) + OBJ_Y));
    draw_on_screen(g);
    g->y = (uint8_t)second;
    step_anim(g);
}

ROUTINE(mosquitus_rotor_boss_dying) {
    set_obj16(g, OBJ_X, near16(g, obj16(g, OBJ_X_SPEED) + OBJ_X));
    set_obj16(g, OBJ_Y, near16(g, obj16(g, OBJ_X_SPEED) + OBJ_Y));
    set_obj8(g, OBJ_ATTR, near8(g, obj16(g, OBJ_X_SPEED) + OBJ_ATTR));
    set_ram8(g, 0u, near8(g, obj16(g, OBJ_X_SPEED) + 0x3Bu));
    if ((near8(g, obj16(g, OBJ_X_SPEED) + 0x34u) & 0x80u) != 0u) {
        g->y = (uint8_t)g->y;
        remove_object(g);
        return;
    }
    if (near8(g, obj16(g, OBJ_X_SPEED) + 0x34u) != 0u) {
        g->y = (uint8_t)g->y;
        return;
    }
    uint8_t index = 0u;
    if ((int8_t)(ram8(g, 0u) - 8u) < 0) {
        index = (uint8_t)g->y;
    } else {
        g->y = (uint8_t)g->y;
        step_anim(g);
        index = (uint8_t)g->y;
    }
    g->y = index;
    draw_on_screen(g);
}
