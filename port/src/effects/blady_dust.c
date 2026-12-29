#include "effects/common.h"

ROUTINE(update_blady_dust) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: blady_dust_place(g); break;
    case 2u: blady_dust_play(g); break;
    case 4u: blady_dust_remove(g); break;
    default: break;
    }
}

ROUTINE(blady_dust_place) {
    if ((near8(g, obj16(g, OBJ_X_SPEED) + OBJ_STATE) & 2u) == 0u) {
        blady_dust_remove(g);
        return;
    }
    if (near8(g, obj16(g, OBJ_X_SPEED) + OBJ_FLOOR_SNAP_OFF) != 0u) {
        g->y = (uint8_t)g->y;
        return;
    }
    set_obj16(g, OBJ_Y, near16(g, obj16(g, OBJ_X_SPEED) + OBJ_Y) + 0x0012u);
    uint16_t x = near16(g, obj16(g, OBJ_X_SPEED) + OBJ_X);
    set_obj16(g, OBJ_X, x);
    set_obj8(g, OBJ_STATE, 2u);
    g->a = (high_byte(x) << 8) | 5u;
    set_anim(g);
}

ROUTINE(blady_dust_play) {
    uint16_t second = g->y;
    check_far_off_screen(g);
    if (g->c) {
        blady_dust_remove(g);
        return;
    }
    if ((near8(g, obj16(g, OBJ_X_SPEED) + OBJ_STATE) & 2u) == 0u) {
        blady_dust_remove(g);
        return;
    }
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u) {
        set_obj8(g, OBJ_STATE, 0u);
        g->y = (uint8_t)second;
        return;
    }
    draw_on_screen(g);
    g->y = (uint8_t)second;
    step_anim(g);
}

ROUTINE(blady_dust_remove) {
    g->y = (uint8_t)g->y;
    remove_object(g);
}
