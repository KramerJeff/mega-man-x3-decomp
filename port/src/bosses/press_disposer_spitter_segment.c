#include "helpers.h"

ROUTINE(update_press_disposer_spitter_segment) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: press_disposer_spitter_segment_start(g); break;
    case 2u:
    case 6u:
    case 8u:
    case 0x0Au: press_disposer_spitter_segment_run(g); break;
    case 4u: press_disposer_spitter_segment_remove(g); break;
    default: break;
    }
}

ROUTINE(press_disposer_spitter_segment_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | 0x30u);
    set_obj8(g, OBJ_LAYER, 8u);
    set_obj8(g, OBJ_INVULNERABLE, 1u);
    set_obj8(g, OBJ_ACTIVE, obj8(g, OBJ_ACTIVE) | 0x40u);
    set_obj8(g, OBJ_WEAKNESS, 2u);
    start_anim(g, 0x0Cu);
}

ROUTINE(press_disposer_spitter_segment_run) {
    uint16_t second = g->y;
    switch (near8(g, obj16(g, 0x3Eu) + OBJ_STEP)) {
    case 0u:
    case 8u:
    case 0x0Au: press_disposer_spitter_segment_end(g); break;
    case 2u:
    case 4u:
    case 6u: press_disposer_spitter_segment_follow(g); break;
    default: break;
    }
    draw_on_screen(g);
    g->y = (uint8_t)second;
}

ROUTINE(press_disposer_spitter_segment_remove) {
    remove_object(g);
}

ROUTINE(press_disposer_spitter_segment_follow) {
    uint16_t second = g->y;
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    if (obj8(g, OBJ_PARAM) != 2u) {
        bool flag = false;
        if ((near16(g, obj16(g, 0x3Eu) + OBJ_X_SPEED) & 0x8000u) == 0u) {
            flag = false;
        } else {
            flag = true;
        }
        set_obj16(g, OBJ_X_SPEED, (near16(g, obj16(g, 0x3Eu) + OBJ_X_SPEED) >> 1) | ((flag ? 1u : 0u) << 15));
        bool flag_2 = false;
        if ((near16(g, obj16(g, 0x3Eu) + OBJ_Y_SPEED) & 0x8000u) == 0u) {
            flag_2 = false;
        } else {
            flag_2 = true;
        }
        set_obj16(g, OBJ_Y_SPEED, (near16(g, obj16(g, 0x3Eu) + OBJ_Y_SPEED) >> 1) | ((flag_2 ? 1u : 0u) << 15));
        if (obj8(g, OBJ_PARAM) != 0u) {
            bool flag_3 = false;
            if ((obj16(g, OBJ_X_SPEED) & 0x8000u) == 0u) {
                flag_3 = false;
            } else {
                flag_3 = true;
            }
            set_obj16(g, OBJ_X_SPEED, (obj16(g, OBJ_X_SPEED) >> 1) | ((flag_3 ? 1u : 0u) << 15));
            bool flag_4 = false;
            if ((obj16(g, OBJ_Y_SPEED) & 0x8000u) == 0u) {
                flag_4 = false;
            } else {
                flag_4 = true;
            }
            set_obj16(g, OBJ_Y_SPEED, (obj16(g, OBJ_Y_SPEED) >> 1) | ((flag_4 ? 1u : 0u) << 15));
        }
    }
    move_object(g);
    g->y = (uint8_t)second;
}

ROUTINE(press_disposer_spitter_segment_end) {
    set_obj8(g, OBJ_STATE, 4u);
}
