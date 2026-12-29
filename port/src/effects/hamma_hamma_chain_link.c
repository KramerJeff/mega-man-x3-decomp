#include "helpers.h"

ROUTINE(update_hamma_hamma_chain_link) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: hamma_hamma_chain_link_start(g); break;
    case 2u: hamma_hamma_chain_link_run(g); break;
    case 4u: hamma_hamma_chain_link_remove(g); break;
    default: break;
    }
}

ROUTINE(hamma_hamma_chain_link_start) {
    uint16_t second = g->y;
    if (near8(g, obj16(g, OBJ_Y_ACCEL) + OBJ_SUB_STATE) == 6u) {
        remove_object(g);
        g->y = (uint8_t)second;
        return;
    }
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_LAYER, 4u);
    uint8_t index = 0u;
    if ((obj8(g, OBJ_PARAM) & 0x80u) == 0u) {
        index = 0x18u;
    } else {
        index = 0x0Eu;
    }
    set_obj8(g, OBJ_ANIM_FLAGS, index);
    if ((obj8(g, OBJ_PARAM) & 1u) == 0u) {
        start_anim(g, 0x0Du);
        return;
    }
    add_obj8(g, OBJ_LAYER, 1);
    add_obj8(g, OBJ_LAYER, 1);
    start_anim(g, 0x0Eu);
}

ROUTINE(hamma_hamma_chain_link_run) {
    uint16_t second = g->y;
    if (near8(g, obj16(g, OBJ_Y_ACCEL) + OBJ_SUB_STATE) != 8u) {
        if (near8(g, obj16(g, OBJ_Y_ACCEL)) == 0u) {
            hamma_hamma_chain_link_remove(g);
            return;
        }
        if (near8(g, obj16(g, OBJ_Y_ACCEL) + OBJ_STATE) == 4u) {
            hamma_hamma_chain_link_remove(g);
            return;
        }
    } else {
        set_obj8(g, OBJ_Y_ACCEL, 0x40u);
        set_obj8(g, OBJ_SUB_STATE, 6u);
    }
    draw_on_screen(g);
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: hamma_hamma_chain_link_fly_out(g); break;
    case 2u: hamma_hamma_chain_link_wait_return(g); break;
    case 4u: hamma_hamma_chain_link_return(g); break;
    case 6u: hamma_hamma_chain_link_fall(g); break;
    default: break;
    }
    g->y = (uint8_t)second;
}

ROUTINE(hamma_hamma_chain_link_remove) {
    uint16_t second = g->y;
    remove_object(g);
    g->y = (uint8_t)second;
}

ROUTINE(hamma_hamma_chain_link_fly_out) {
    move_object(g);
    add_obj8(g, OBJ_ANIM_FLAGS, -1);
    if (obj8(g, OBJ_ANIM_FLAGS) == 0u) {
        set_obj8(g, OBJ_SUB_STATE, 2u);
    }
}

ROUTINE(hamma_hamma_chain_link_wait_return) {
    if (near8(g, obj16(g, OBJ_Y_ACCEL) + OBJ_SUB_STATE) == 4u) {
        set_obj8(g, OBJ_SUB_STATE, 4u);
        bool flag = false;
        if (((uint16_t)(0u - obj16(g, OBJ_X_SPEED)) & 0x8000u) == 0u) {
            flag = false;
        } else {
            flag = true;
        }
        set_obj16(g, OBJ_X_SPEED, ((uint16_t)(0u - obj16(g, OBJ_X_SPEED)) >> 1) | ((flag ? 1u : 0u) << 15));
        bool flag_2 = false;
        if (((uint16_t)(0u - obj16(g, OBJ_Y_SPEED)) & 0x8000u) == 0u) {
            flag_2 = false;
        } else {
            flag_2 = true;
        }
        set_obj16(g, OBJ_Y_SPEED, ((uint16_t)(0u - obj16(g, OBJ_Y_SPEED)) >> 1) | ((flag_2 ? 1u : 0u) << 15));
    }
    g->y = (uint8_t)g->y;
}

ROUTINE(hamma_hamma_chain_link_return) {
    move_object(g);
}

ROUTINE(hamma_hamma_chain_link_fall) {
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        set_obj8(g, OBJ_STATE, 4u);
        return;
    }
    move_brake_both_signed(g);
}
