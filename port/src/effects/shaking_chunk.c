#include "helpers.h"

ROUTINE(update_shaking_chunk) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: shaking_chunk_start(g); break;
    case 2u: shaking_chunk_run(g); break;
    case 4u: shaking_chunk_remove(g); break;
    default: break;
    }
}

ROUTINE(shaking_chunk_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_LAYER, 2u);
    start_anim(g, obj8(g, OBJ_ANIM_FLAGS));
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj8(g, OBJ_Y_ACCEL, 0x40u);
}

ROUTINE(shaking_chunk_run) {
    uint16_t second = g->y;
    if (near8(g, ram16(g, 0x1CD90u + (uint16_t)(obj8(g, OBJ_PARAM) << 1))) != 0u) {
        switch (obj8(g, OBJ_SUB_STATE)) {
        case 0u: shaking_chunk_shake(g); break;
        case 2u: shaking_chunk_fall(g); break;
        default: break;
        }
        check_far_off_screen(g);
        if (!g->c) {
            g->y = (uint8_t)second;
            return;
        }
    }
    set_obj8(g, OBJ_STATE, 4u);
    g->y = (uint8_t)second;
}

ROUTINE(shaking_chunk_shake) {
    uint16_t second = g->y;
    draw_on_screen(g);
    if (near8(g, ram16(g, 0x1CD90u + (uint16_t)(obj8(g, OBJ_PARAM) << 1)) + OBJ_SUB_STATE) != 0u) {
        if (near8(g, ram16(g, 0x1CD90u + (uint16_t)(obj8(g, OBJ_PARAM) << 1)) + OBJ_SUB_STATE) == 2u) {
            set_obj8(g, OBJ_Y, obj8(g, OBJ_Y) ^ 2u);
            g->y = (uint8_t)second;
            return;
        }
        set_obj8(g, OBJ_SUB_STATE, 2u);
    }
    g->y = (uint8_t)second;
}

ROUTINE(shaking_chunk_fall) {
    add_obj8(g, OBJ_STEP, -1);
    if (obj8(g, OBJ_STEP) == 0u) {
        set_obj8(g, OBJ_STATE, 4u);
        return;
    }
    if ((obj8(g, OBJ_STEP) & 1u) == 0u) {
        draw_on_screen(g);
    }
    move_brake_both_signed(g);
}

ROUTINE(shaking_chunk_remove) {
    remove_object(g);
}
