#include "helpers.h"

ROUTINE(update_swivel_gun_part) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: swivel_gun_part_start(g); break;
    case 2u: swivel_gun_part_run(g); break;
    case 4u: swivel_gun_part_remove(g); break;
    default: break;
    }
}

ROUTINE(swivel_gun_part_start) {
    set_obj8(g, OBJ_STATE, 2u);
    switch (obj8(g, OBJ_STEP)) {
    case 0u: swivel_gun_part_start_sight(g); break;
    case 2u: swivel_gun_part_start_beam_piece(g); break;
    case 4u: swivel_gun_part_start_beam_end(g); break;
    default: break;
    }
}

ROUTINE(swivel_gun_part_start_sight) {
    set_obj8(g, OBJ_LAYER, 4u);
    uint8_t value = 0u;
    if ((obj8(g, OBJ_PARAM) & 0x7Fu) == 0u) {
        value = 0x0Du;
    } else if ((obj8(g, OBJ_PARAM) & 0x7Fu) == 1u) {
        value = 0x0Eu;
    } else {
        value = 0x0Fu;
    }
    start_anim(g, value);
    set_obj8(g, OBJ_Y_SPEED + 1u, 0u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
}

ROUTINE(swivel_gun_part_start_beam_piece) {
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj8(g, OBJ_X_SPEED, 0x20u);
    start_anim(g, 2u);
    set_obj8(g, OBJ_SUB_STATE, 2u);
    set_ram8(g, 0u, obj8(g, OBJ_Y_SPEED) << 1);
    set_obj16(g, OBJ_X, obj16(g, OBJ_X) + rom16(g, SWIVEL_GUN_PART_START_BEAM_PIECE_DATA + (uint8_t)(((obj8(g, OBJ_X_SPEED + 1u) - 0x0Eu) << 4) + ram8(g, 0u))));
    uint8_t index = 0u;
    if ((obj8(g, OBJ_PARAM) & 0x80u) == 0u) {
        index = obj8(g, OBJ_Y_SPEED) << 1;
    } else {
        index = (obj8(g, OBJ_Y_SPEED) << 1) + 0x10u;
    }
    set_obj16(g, OBJ_Y, obj16(g, OBJ_Y) + rom16(g, SWIVEL_GUN_PART_START_BEAM_PIECE_DATA_2 + index));
    g->y = index;
}

ROUTINE(swivel_gun_part_start_beam_end) {
    set_obj8(g, OBJ_LAYER, 2u);
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xCFu);
    set_obj8(g, OBJ_X_SPEED, 0x30u);
    start_anim(g, 3u);
    set_obj8(g, OBJ_SUB_STATE, 4u);
    set_ram8(g, 0u, rom8(g, SWIVEL_GUN_PART_START_BEAM_END_DATA + (obj8(g, OBJ_PARAM) & 0x7Fu)) << 1);
    set_obj16(g, OBJ_X, obj16(g, OBJ_X) + rom16(g, SWIVEL_GUN_PART_START_BEAM_PIECE_DATA + (uint8_t)(((obj8(g, OBJ_X_SPEED + 1u) - 0x0Eu) << 4) + ram8(g, 0u))));
    uint8_t value = 0u;
    if ((obj8(g, OBJ_PARAM) & 0x80u) == 0u) {
        value = obj8(g, OBJ_PARAM);
    } else {
        value = (obj8(g, OBJ_PARAM) & 0x7Fu) + 3u;
    }
    set_obj16(g, OBJ_Y, obj16(g, OBJ_Y) + rom16(g, SWIVEL_GUN_PART_START_BEAM_END_DATA_2 + (uint8_t)(value << 1)));
    g->y = (uint8_t)(value << 1);
}

ROUTINE(swivel_gun_part_run) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: swivel_gun_part_run_sight(g); break;
    case 2u: swivel_gun_part_run_beam_piece(g); break;
    case 4u: swivel_gun_part_run_beam_end(g); break;
    default: break;
    }
}

ROUTINE(swivel_gun_part_remove) {
    remove_object(g);
}

ROUTINE(swivel_gun_part_run_sight) {
    uint16_t index_2 = 0u;
    if (near8(g, obj16(g, OBJ_Y_ACCEL)) == 0u) {
        index_2 = g->y;
    } else {
        if (near8(g, obj16(g, OBJ_Y_ACCEL) + OBJ_STATE) != 4u) {
            g->y = (uint8_t)g->y;
            swivel_gun_part_pick_sight_frame(g);
            uint16_t second = g->y;
            if ((ram8(g, WRAM_FRAME_COUNTER) & 1u) != 0u) {
                draw_on_screen(g);
            }
            uint8_t index = 0u;
            if (near8(g, obj16(g, OBJ_Y_ACCEL) + OBJ_SUB_STATE) == 0x0Eu) {
                index = second;
            } else {
                g->y = (uint8_t)second;
                step_anim(g);
                index = (uint8_t)g->y;
            }
            g->y = index;
            return;
        }
        index_2 = (uint8_t)g->y;
    }
    set_obj8(g, OBJ_STATE, 4u);
    set_obj8(g, OBJ_SUB_STATE, 4u);
    g->y = (uint8_t)index_2;
}

ROUTINE(swivel_gun_part_run_beam_piece) {
    draw_on_screen(g);
    step_anim(g);
    add_obj8(g, OBJ_X_SPEED, -1);
    if (obj8(g, OBJ_X_SPEED) == 0u) {
        set_obj8(g, OBJ_STATE, 4u);
        set_obj8(g, OBJ_SUB_STATE, 4u);
    }
}

ROUTINE(swivel_gun_part_run_beam_end) {
    draw_on_screen(g);
    add_obj8(g, OBJ_X_SPEED, -1);
    if (obj8(g, OBJ_X_SPEED) == 0u) {
        set_obj8(g, OBJ_STATE, 4u);
        set_obj8(g, OBJ_SUB_STATE, 4u);
    }
}

ROUTINE(swivel_gun_part_pick_sight_frame) {
    uint8_t index_2 = 0u;
    if (near8(g, obj16(g, OBJ_Y_ACCEL) + OBJ_SUB_STATE) == obj8(g, OBJ_Y_SPEED + 1u)) {
        index_2 = (uint8_t)g->y;
    } else {
        set_obj8(g, OBJ_Y_SPEED + 1u, near8(g, obj16(g, OBJ_Y_ACCEL) + OBJ_SUB_STATE));
        uint8_t value = 0u;
        if ((int8_t)(near8(g, obj16(g, OBJ_Y_ACCEL) + OBJ_SUB_STATE) - 0x0Fu) < 0) {
            if (near8(g, obj16(g, OBJ_Y_ACCEL) + OBJ_SUB_STATE) == 8u || near8(g, obj16(g, OBJ_Y_ACCEL) + OBJ_SUB_STATE) == 0x0Eu) {
                set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) ^ 0x40u);
                set_obj8(g, OBJ_GROUP, obj8(g, OBJ_ATTR));
            }
            uint8_t value_2 = near8(g, obj16(g, OBJ_Y_ACCEL) + OBJ_SUB_STATE) >> 1;
            uint8_t index = 0u;
            if ((obj8(g, OBJ_PARAM) & 0x7Fu) == 0u) {
                index = value_2;
            } else if ((obj8(g, OBJ_PARAM) & 0x7Fu) == 1u) {
                index = value_2 + 8u;
            } else {
                index = value_2 + 0x10u;
            }
            value = rom8(g, SWIVEL_GUN_PART_PICK_SIGHT_FRAME_DATA + index);
        } else {
            if ((int8_t)(near8(g, obj16(g, OBJ_Y_ACCEL) + OBJ_SUB_STATE) - 0x11u) >= 0) {
                set_obj8(g, OBJ_LAYER, 0x0Cu);
                set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xBFu);
                set_obj8(g, OBJ_GROUP, obj8(g, OBJ_GROUP) & 0xBFu);
                g->y = (uint8_t)g->y;
                return;
            }
            set_ram8(g, 0u, (obj8(g, OBJ_PARAM) & 0x7Fu) << 3);
            value = rom8(g, SWIVEL_GUN_PART_PICK_SIGHT_FRAME_DATA_2 + (uint8_t)((near8(g, obj16(g, OBJ_Y_ACCEL) + 0x35u) - 0x0Eu) + ram8(g, 0u)));
        }
        start_anim(g, value);
        set_obj8(g, OBJ_LAYER, 4u);
        index_2 = (uint8_t)g->y;
    }
    g->y = index_2;
}
