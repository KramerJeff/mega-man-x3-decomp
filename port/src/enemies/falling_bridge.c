#include "helpers.h"

ROUTINE(update_falling_bridge) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: falling_bridge_start(g); break;
    case 2u: falling_bridge_run(g); break;
    case 4u: falling_bridge_remove(g); break;
    case 6u: falling_bridge_caught(g); break;
    case 8u: falling_bridge_resume(g); break;
    case 0x0Au: falling_bridge_stunned(g); break;
    default: break;
    }
}

ROUTINE(falling_bridge_start) {
    init_object(g);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_INVULNERABLE, 1u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_LAYER, 0x0Cu);
    set_obj8(g, 0x35u, rom8(g, FALLING_BRIDGE_START_DATA_2 + obj8(g, OBJ_PARAM)));
    add_obj16(g, OBJ_Y, -1);
    set_obj16(g, OBJ_HITBOX, (uint16_t)FALLING_BRIDGE_START_DATA);
    g->a = (high_byte((uint16_t)FALLING_BRIDGE_START_DATA) << 8) | 0u;
    set_anim(g);
    falling_bridge_copy_palette(g);
}

ROUTINE(falling_bridge_caught) {
    set_obj8(g, OBJ_STATE, 2u);
    falling_bridge_run(g);
}

ROUTINE(falling_bridge_caught_unused) {
    if ((obj8(g, 0x33u) & 0x80u) == 0u) {
        add_obj8(g, OBJ_INVULNERABLE, -1);
        if (obj8(g, OBJ_INVULNERABLE) != 0u) {
            falling_bridge_run(g);
            return;
        }
    }
    run_gravity_well_catch(g);
}

ROUTINE(falling_bridge_resume) {
    set_obj8(g, OBJ_STATE, 2u);
    falling_bridge_run(g);
}

ROUTINE(falling_bridge_stunned) {
    run_enemy_stun(g);
}

ROUTINE(falling_bridge_run) {
    draw_on_screen(g);
    falling_bridge_copy_palette(g);
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: falling_bridge_wait_for_player(g); break;
    case 2u: falling_bridge_break_off(g); break;
    case 4u: falling_bridge_fall(g); break;
    default: break;
    }
}

ROUTINE(falling_bridge_remove) {
    spawn_explosion(g);
    remove_object(g);
}

ROUTINE(falling_bridge_wait_for_player) {
    g->y = rom8(g, FALLING_BRIDGE_WAIT_FOR_PLAYER_DATA + obj8(g, OBJ_PARAM));
    check_player_near_x(g);
    if (g->c) {
        return;
    }
    set_obj8(g, OBJ_SUB_STATE, 2u);
    set_obj8(g, 0x34u, 1u);
    set_obj8(g, OBJ_LAYER, 4u);
}

ROUTINE(falling_bridge_break_off) {
    add_obj8(g, 0x34u, -1);
    uint8_t index_2 = 0u;
    if (obj8(g, 0x34u) != 0u) {
        index_2 = (uint8_t)g->y;
    } else {
        falling_bridge_change_piece_blocks(g);
        add_obj8(g, 0x35u, -1);
        uint8_t index = 0u;
        if (obj8(g, 0x35u) == 0u) {
            index = (uint8_t)g->y;
        } else {
            falling_bridge_spawn_next_piece(g);
            index = (uint8_t)g->y;
        }
        set_obj8(g, OBJ_Y_ACCEL, 0x40u);
        set_obj8(g, OBJ_SUB_STATE, 4u);
        index_2 = index;
    }
    g->y = index_2;
}

ROUTINE(falling_bridge_fall) {
    set_obj8(g, OBJ_CONTACT, 0x80u);
    set_a8(g, 0x80u);
    push_player_out(g);
    move_brake_both_signed(g);
    if ((obj8(g, OBJ_CONTACT) & 1u) != 0u) {
        carry_player(g);
    }
    collide_terrain(g);
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 4u) == 0u) {
        falling_bridge_limit_fall_speed(g);
        return;
    }
    set_obj8(g, OBJ_STATE, 4u);
}

ROUTINE(falling_bridge_spawn_next_piece) {
    uint16_t second = g->y;
    find_enemy_slot(g);
    uint16_t index = 0u;
    if (!g->z) {
        index = second;
    } else {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x39u);
        set_near8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
        set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
        set_near8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR));
        set_near8(g, g->x + OBJ_STATE, 2u);
        set_near8(g, g->x + OBJ_SUB_STATE, 2u);
        set_near8(g, g->x + OBJ_PARAM, obj8(g, OBJ_PARAM));
        set_near8(g, g->x + 0x35u, obj8(g, 0x35u));
        set_near8(g, g->x + 0x34u, 8u);
        set_near8(g, g->x + OBJ_Y_ACCEL, 0x40u);
        set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X) + 0x0010u);
        set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y));
        set_near16(g, g->x + OBJ_HITBOX, obj16(g, OBJ_HITBOX));
        set_near16(g, g->x + OBJ_Y_SPEED, 0u);
        set_near16(g, g->x + OBJ_X_SPEED, 0u);
        uint16_t own_page = g->dp;
        g->dp = g->x;
        g->a = (high_byte(g->x) << 8) | 0u;
        set_anim(g);
        g->dp = own_page;
        index = g->y;
    }
    g->y = (uint8_t)index;
}

ROUTINE(falling_bridge_change_piece_blocks) {
    set_ram16(g, 0x002Cu, obj16(g, OBJ_X));
    set_ram16(g, 0x002Eu, obj16(g, OBJ_Y));
    set_ram16(g, 0u, (uint8_t)(rom8(g, FALLING_BRIDGE_START_DATA_2 + obj8(g, OBJ_PARAM)) - obj8(g, 0x35u)));
    set_a8(g, near8(g, (uint16_t)(rom16(g, FALLING_BRIDGE_CHANGE_PIECE_BLOCKS_DATA + (uint16_t)(obj8(g, OBJ_PARAM) << 1)) + ram16(g, 0u))));
    change_blocks_at(g);
}

ROUTINE(falling_bridge_limit_fall_speed) {
    if ((int16_t)(obj16(g, OBJ_Y_SPEED) - 0xFC00u) >= 0) {
        set_obj16(g, OBJ_Y_SPEED, 0xFC00u);
        set_obj8(g, OBJ_Y_ACCEL, 0u);
    }
}

ROUTINE(falling_bridge_copy_palette) {
    uint8_t own_bank = g->db;
    copy_bytes(g, 0x000000u + 0x04C0u, 0x000000u + 0x0320u, 0x0020u);
    g->db = 0u;
    g->db = own_bank;
    set_ram8(g, WRAM_PALETTE_DIRTY, 1u);
    g->y = 0x00E0u;
}
