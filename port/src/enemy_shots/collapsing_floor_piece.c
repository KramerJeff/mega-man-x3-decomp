#include "helpers.h"

ROUTINE(update_collapsing_floor_piece) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: collapsing_floor_piece_start(g); break;
    case 2u: collapsing_floor_piece_run(g); break;
    case 4u: collapsing_floor_piece_remove(g); break;
    case 6u: collapsing_floor_piece_caught(g); break;
    case 8u: collapsing_floor_piece_resume(g); break;
    case 0x0Au: collapsing_floor_piece_stunned(g); break;
    default: break;
    }
}

ROUTINE(collapsing_floor_piece_start) {
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj8(g, OBJ_INVULNERABLE, 1u);
    set_obj8(g, OBJ_ACTIVE, obj8(g, OBJ_ACTIVE) | 0x40u);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, 0x34u, 0x30u);
    set_obj8(g, 0x39u, 0u);
    set_obj16(g, 0x37u, obj16(g, OBJ_Y));
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)COLLAPSING_FLOOR_PIECE_START_DATA);
    set_obj8(g, OBJ_X_ACCEL, 0u);
    set_obj8(g, OBJ_Y_ACCEL, 0u);
    if (obj8(g, 0x36u) != obj8(g, OBJ_PARAM)) {
        set_obj8(g, OBJ_SUB_STATE, 2u);
    }
    g->a = (high_byte((uint16_t)COLLAPSING_FLOOR_PIECE_START_DATA) << 8) | 0u;
    set_anim(g);
}

ROUTINE(collapsing_floor_piece_caught) {
    if ((obj8(g, 0x33u) & 0x80u) == 0u) {
        add_obj8(g, OBJ_INVULNERABLE, -1);
        if (obj8(g, OBJ_INVULNERABLE) != 0u) {
            collapsing_floor_piece_run(g);
            return;
        }
    }
    run_gravity_well_catch(g);
}

ROUTINE(collapsing_floor_piece_resume) {
    set_obj8(g, OBJ_STATE, 2u);
    collapsing_floor_piece_run(g);
}

ROUTINE(collapsing_floor_piece_stunned) {
    run_enemy_stun(g);
}

ROUTINE(collapsing_floor_piece_run) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: collapsing_floor_piece_wait_for_player(g); break;
    case 2u: collapsing_floor_piece_count_down(g); break;
    case 4u: collapsing_floor_piece_fall(g); break;
    default: break;
    }
    set_obj8(g, OBJ_CONTACT, 0x80u);
    set_a8(g, 0x80u);
    push_player_out(g);
    set_obj8(g, 0x35u, obj8(g, OBJ_CONTACT));
    set_obj8(g, OBJ_CONTACT, 0x80u);
    push_vehicle_out(g);
    move_brake_both_signed(g);
    if ((obj8(g, OBJ_CONTACT) & 1u) != 0u || (obj8(g, 0x35u) & 1u) != 0u) {
        carry_player(g);
        carry_vehicle(g);
    }
}

ROUTINE(collapsing_floor_piece_remove) {
    remove_enemy(g);
}

ROUTINE(collapsing_floor_piece_wait_for_player) {
    if (((uint16_t)(obj16(g, OBJ_X) - ram16(g, WRAM_PLAYER_X)) & 0x8000u) == 0u) {
        return;
    }
    set_near8(g, obj16(g, 0x3Eu) + OBJ_SUB_STATE, 2u);
    set_obj8(g, OBJ_Y_ACCEL, 0x40u);
    set_obj8(g, OBJ_SUB_STATE, 4u);
    g->y = (uint8_t)g->y;
}

ROUTINE(collapsing_floor_piece_count_down) {
    add_obj8(g, 0x34u, -1);
    uint8_t index = 0u;
    if (obj8(g, 0x34u) != 0u) {
        index = (uint8_t)g->y;
    } else {
        set_near8(g, obj16(g, 0x3Eu) + OBJ_SUB_STATE, 2u);
        set_obj8(g, OBJ_Y_ACCEL, 0x40u);
        set_obj8(g, OBJ_SUB_STATE, 4u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(collapsing_floor_piece_fall) {
    uint16_t second = g->y;
    draw_on_screen(g);
    uint8_t index = 0u;
    if (obj8(g, 0x39u) != 0u) {
        index = second;
    } else {
        add_obj8(g, 0x39u, 1);
        collapsing_floor_piece_clear_blocks(g);
        index = (uint8_t)g->y;
    }
    collapsing_floor_piece_check_fallen(g);
    if (g->z) {
        g->y = index;
        return;
    }
    set_obj8(g, OBJ_STATE, 4u);
    set_obj8(g, OBJ_SUB_STATE, 4u);
    g->y = index;
}

ROUTINE(collapsing_floor_piece_check_fallen) {
    if ((int16_t)((0u - (obj16(g, 0x37u) - obj16(g, OBJ_Y))) - 0x0050u) >= 0) {
        g->z = false;
        return;
    }
    g->z = true;
}

ROUTINE(collapsing_floor_piece_clear_blocks) {
    set_ram16(g, 0x002Cu, obj16(g, OBJ_X) - 8u);
    set_ram16(g, 0x002Eu, obj16(g, OBJ_Y) - 0x0018u);
    uint8_t value = 0u;
    if (obj8(g, 0x36u) == obj8(g, OBJ_PARAM)) {
        value = 0u;
    } else if (obj8(g, 0x36u) == 1u) {
        value = 2u;
    } else {
        value = 1u;
    }
    set_a8(g, value);
    change_blocks_at(g);
}
