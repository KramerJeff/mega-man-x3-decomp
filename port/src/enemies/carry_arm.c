#include "helpers.h"

ROUTINE(update_carry_arm) {
    g->y = (uint8_t)g->y;
    switch (obj8(g, OBJ_STATE)) {
    case 0u: carry_arm_start(g); break;
    case 2u:
    case 6u:
    case 8u:
    case 0x0Au: carry_arm_run(g); break;
    case 4u: carry_arm_remove(g); break;
    default: break;
    }
}

ROUTINE(carry_arm_start) {
    init_object(g);
    add_obj16(g, OBJ_X, 48);
    set_obj16(g, OBJ_HITBOX, (uint16_t)CARRY_ARM_START_DATA);
    set_obj16(g, 0x36u, obj16(g, OBJ_Y));
    set_obj16(g, OBJ_Y_SPEED, 0x0080u);
    set_obj8(g, OBJ_LAYER, 0x0Au);
    set_obj8(g, 0x35u, (obj8(g, OBJ_PARAM) >> 3) & 0x0Eu);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
    set_obj8(g, 0x38u, 0u);
    set_obj8(g, OBJ_CONTACT, 0x80u);
    g->a = 0u;
    set_anim(g);
}

ROUTINE(carry_arm_run) {
    uint8_t index = 0u;
    if (obj8(g, 0x38u) != 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, OBJ_CONTACT, 0x80u);
        set_a8(g, 0x80u);
        push_player_out(g);
        touch_player(g);
        index = (uint8_t)g->y;
    }
    g->x = obj8(g, OBJ_SUB_STATE);
    g->y = index;
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: carry_arm_wait_for_player(g); break;
    case 2u: carry_arm_rise(g); break;
    case 4u: carry_arm_wait_off_screen(g); break;
    case 6u: carry_arm_shake(g); break;
    case 8u: carry_arm_wait_at_top(g); break;
    case 0x0Au: carry_arm_return(g); break;
    default: break;
    }
    if (obj8(g, OBJ_SUB_STATE) != 4u) {
        carry_arm_draw(g);
    }
}

ROUTINE(carry_arm_wait_for_player) {
    if ((obj8(g, OBJ_CONTACT) & 1u) != 0u) {
        set_obj8(g, OBJ_SUB_STATE, 2u);
    }
}

ROUTINE(carry_arm_rise) {
    if (((uint16_t)((obj16(g, OBJ_Y) + 0x0030u) - ram16(g, WRAM_CAMERA_Y)) & 0x8000u) != 0u) {
        set_obj8(g, 0x34u, 0x60u);
        set_obj8(g, OBJ_SUB_STATE, 4u);
    } else if (((uint16_t)(obj16(g, OBJ_Y) - rom16(g, CARRY_ARM_RISE_DATA + obj8(g, 0x35u))) & 0x8000u) != 0u) {
        set_obj8(g, OBJ_STEP, 0u);
        set_obj8(g, OBJ_SUB_STATE, 6u);
        set_obj8(g, 0x34u, 0x28u);
    } else {
        move_object_y(g);
    }
    step_anim(g);
}

ROUTINE(carry_arm_wait_off_screen) {
    add_obj8(g, 0x34u, -1);
    if (obj8(g, 0x34u) == 0u) {
        set_obj16(g, OBJ_Y, ram16(g, WRAM_CAMERA_Y) + 0x0100u);
        if (((uint16_t)(obj16(g, OBJ_Y) - obj16(g, 0x36u)) & 0x8000u) == 0u) {
            set_obj8(g, OBJ_SUB_STATE, 0x0Au);
        } else {
            set_obj8(g, OBJ_SUB_STATE, 2u);
        }
    }
    step_anim(g);
}

ROUTINE(carry_arm_shake) {
    add_obj8(g, 0x34u, -1);
    if (obj8(g, 0x34u) == 0u) {
        if (obj8(g, OBJ_STEP) != 0u) {
            set_obj8(g, OBJ_SUB_STATE, 0u);
            return;
        }
        set_obj8(g, OBJ_SUB_STATE, 8u);
    } else {
        if ((obj8(g, 0x34u) & 1u) == 0u) {
            add_obj8(g, OBJ_Y, 1);
            add_obj8(g, OBJ_Y, 1);
        } else {
            add_obj8(g, OBJ_Y, -1);
            add_obj8(g, OBJ_Y, -1);
        }
        if ((obj8(g, OBJ_CONTACT) & 1u) != 0u) {
            carry_player(g);
        }
    }
}

ROUTINE(carry_arm_wait_at_top) {
    if (rom8(g, CARRY_ARM_WAIT_AT_TOP_DATA + (obj8(g, OBJ_PARAM) & 0x0Fu)) == ram8(g, WRAM_SECTION_DATA)) {
        set_obj8(g, OBJ_STATE, 4u);
    } else {
        if (((uint16_t)(ram16(g, WRAM_PLAYER_Y + g->x) - obj16(g, OBJ_Y)) & 0x8000u) != 0u) {
            if (obj8(g, OBJ_PARAM) == 0x11u && obj8(g, 0x38u) == 0u) {
                g->y = obj8(g, OBJ_PARAM) & 0x0Fu;
                return;
            }
            g->y = obj8(g, OBJ_PARAM) & 0x0Fu;
            return;
        }
        if (obj8(g, OBJ_VISIBLE) == 0u) {
            set_obj8(g, 0x34u, 0x60u);
            set_obj8(g, OBJ_SUB_STATE, 4u);
            g->y = obj8(g, OBJ_PARAM) & 0x0Fu;
            step_anim(g);
            return;
        }
    }
    g->y = obj8(g, OBJ_PARAM) & 0x0Fu;
}

ROUTINE(carry_arm_return) {
    if (obj16(g, OBJ_Y) == obj16(g, 0x36u)) {
        set_obj8(g, 0x34u, 0x28u);
        set_obj8(g, OBJ_SUB_STATE, 6u);
        set_obj8(g, OBJ_STEP, 6u);
    } else {
        move_object_y(g);
    }
    step_anim(g);
}

ROUTINE(carry_arm_remove) {
    remove_and_respawn(g);
}

ROUTINE(carry_arm_draw) {
    if ((uint16_t)((obj16(g, OBJ_X) - ram16(g, WRAM_CAMERA_X)) + 0x0037u) < 0x0170u && (uint16_t)((obj16(g, OBJ_Y) - ram16(g, WRAM_CAMERA_Y)) + 0x0020u) < 0x0120u) {
        add_to_draw_list(g);
        return;
    }
    set_obj8(g, OBJ_VISIBLE, 0u);
}
