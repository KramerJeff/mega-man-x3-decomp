#include "helpers.h"

ROUTINE(update_powered_lift) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: powered_lift_start(g); break;
    case 2u: powered_lift_run(g); break;
    case 4u: powered_lift_remove(g); break;
    case 6u: powered_lift_ignore_catch(g); break;
    case 8u: powered_lift_resume(g); break;
    case 0x0Au: powered_lift_stunned(g); break;
    default: break;
    }
}

ROUTINE(powered_lift_start) {
    init_object(g);
    set_obj8(g, OBJ_LAYER, 6u);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj16(g, OBJ_X, rom16(g, POWERED_LIFT_START_DATA_2 + (uint8_t)(obj8(g, OBJ_PARAM) << 1)));
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)POWERED_LIFT_START_DATA);
    set_obj16(g, 0x35u, obj16(g, OBJ_Y));
    set_obj8(g, OBJ_X_ACCEL, 0u);
    set_obj8(g, OBJ_Y_ACCEL, 0u);
    set_obj8(g, 0x37u, 0u);
    powered_lift_spawn_debris_maker(g);
    if ((ram8(g, WRAM_WEAPON_ENERGY + 4u) & 0x40u) != 0u) {
        start_anim(g, 1u);
        return;
    }
    start_anim(g, 0u);
    set_obj8(g, OBJ_SUB_STATE, 6u);
}

ROUTINE(powered_lift_ignore_catch) {
    set_obj8(g, OBJ_STATE, 2u);
    powered_lift_run(g);
}

ROUTINE(powered_lift_resume) {
    set_obj8(g, OBJ_STATE, 2u);
    powered_lift_run(g);
}

ROUTINE(powered_lift_stunned) {
    run_enemy_stun(g);
}

ROUTINE(powered_lift_run) {
    draw_on_screen(g);
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: powered_lift_wait_for_player(g); break;
    case 2u: powered_lift_count_down(g); break;
    case 4u: powered_lift_rise(g); break;
    case 6u: powered_lift_stand_still(g); break;
    default: break;
    }
    step_anim(g);
}

ROUTINE(powered_lift_remove_unused) {
    set_obj8(g, OBJ_STATE, 4u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
}

ROUTINE(powered_lift_remove) {
    set_obj8(g, 0x3Eu, 0u);
    remove_and_respawn(g);
}

ROUTINE(powered_lift_wait_for_player) {
    powered_lift_push_player(g);
    uint8_t index = 0u;
    if (!g->z) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, OBJ_SUB_STATE, 2u);
        start_anim(g, 2u);
        uint16_t second = g->y;
        set_obj8(g, 0x34u, 0x60u);
        carry_player(g);
        index = second;
    }
    g->y = index;
}

ROUTINE(powered_lift_count_down) {
    add_obj8(g, 0x34u, -1);
    if (obj8(g, 0x34u) == 0u) {
        set_obj16(g, OBJ_Y_SPEED, 0x0180u);
        set_obj8(g, OBJ_SUB_STATE, 4u);
        powered_lift_push_player(g);
        if (!g->z) {
            move_object(g);
            return;
        }
        carry_player(g);
        return;
    }
    carry_player(g);
    set_obj8(g, OBJ_CONTACT, 0x80u);
    set_a8(g, 0x80u);
    push_player_out(g);
    if ((obj8(g, OBJ_CONTACT) & 1u) != 0u) {
        return;
    }
    set_obj8(g, OBJ_SUB_STATE, 0u);
    start_anim(g, 1u);
}

ROUTINE(powered_lift_rise) {
    uint16_t value = (obj16(g, 0x35u) - obj16(g, OBJ_Y)) - 0x033Au;
    uint8_t index = 0u;
    if ((value & 0x8000u) == 0u) {
        g->a = (high_byte(value) << 8) | 0u;
        set_anim(g);
        set_obj8(g, OBJ_SUB_STATE, 6u);
        powered_lift_push_player(g);
        if (g->z) {
            carry_player(g);
            return;
        }
        index = (uint8_t)g->y;
    } else {
        powered_lift_push_player(g);
        uint16_t second = g->y;
        if (!g->z) {
            index = (uint8_t)g->y;
        } else {
            carry_player(g);
            index = second;
        }
    }
    move_object(g);
    g->y = index;
}

ROUTINE(powered_lift_stand_still) {
    powered_lift_push_player(g);
    if (g->z) {
        carry_player(g);
    }
}

ROUTINE(powered_lift_spawn_debris_maker) {
    find_enemy_shot_slot(g);
    uint16_t value = 0u;
    if (!g->z) {
        value = g->a;
    } else {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x16u);
        set_near8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
        set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
        set_near8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR));
        set_near8(g, g->x + OBJ_PARAM, 0u);
        set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X));
        set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y));
        set_near16(g, g->x + 0x3Eu, g->dp);
        value = g->dp;
    }
    g->a = value;
}

ROUTINE(powered_lift_swap_hitbox) {
    uint16_t value = 0u;
    if (obj8(g, 0x37u) == 0u) {
        value = (uint16_t)POWERED_LIFT_SWAP_HITBOX_DATA;
    } else {
        value = (uint16_t)POWERED_LIFT_START_DATA;
    }
    set_obj16(g, OBJ_HITBOX, value);
    set_obj8(g, 0x37u, obj8(g, 0x37u) ^ 1u);
    g->a = (high_byte(value) << 8) | obj8(g, 0x37u);
}

ROUTINE(powered_lift_push_player) {
    set_obj8(g, OBJ_CONTACT, 0x80u);
    set_a8(g, 0x80u);
    push_player_out(g);
    uint8_t index = 0u;
    if ((obj8(g, OBJ_CONTACT) & 1u) == 0u) {
        powered_lift_swap_hitbox(g);
        set_obj8(g, OBJ_CONTACT, 0x80u);
        set_a8(g, 0x80u);
        push_player_out(g);
        if ((obj8(g, OBJ_CONTACT) & 1u) == 0u) {
            g->z = false;
            return;
        }
        index = (uint8_t)g->y;
    } else {
        index = (uint8_t)g->y;
    }
    g->y = index;
    g->z = true;
}
