#include "helpers.h"

ROUTINE(update_falling_ceiling) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: falling_ceiling_start(g); break;
    case 2u: falling_ceiling_run(g); break;
    case 4u: falling_ceiling_remove(g); break;
    case 6u: falling_ceiling_caught(g); break;
    case 8u: falling_ceiling_resume(g); break;
    case 0x0Au: falling_ceiling_stunned(g); break;
    default: break;
    }
}

ROUTINE(falling_ceiling_start) {
    init_object(g);
    set_obj8(g, OBJ_LAYER, 6u);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, 0x35u, 0u);
    set_obj8(g, 0x36u, 0u);
    set_obj8(g, OBJ_Y_ACCEL, 0u);
    set_obj16(g, 0x39u, obj16(g, OBJ_Y));
    set_obj16(g, OBJ_HITBOX, (uint16_t)FALLING_CEILING_START_DATA);
    g->a = (high_byte((uint16_t)FALLING_CEILING_START_DATA) << 8) | (uint8_t)(obj8(g, OBJ_PARAM) << 1);
    switch ((uint8_t)(obj8(g, OBJ_PARAM) << 1)) {
    case 0u: falling_ceiling_start_piece(g); break;
    case 2u: falling_ceiling_start_dust(g); break;
    default: break;
    }
}

ROUTINE(falling_ceiling_start_piece) {
    (void)g;
}

ROUTINE(falling_ceiling_start_dust) {
    start_anim(g, 0u);
    set_obj8(g, OBJ_LAYER, 0x0Cu);
    set_obj8(g, OBJ_SUB_STATE, 6u);
    set_obj8(g, 0x34u, 0x3Cu);
}

ROUTINE(falling_ceiling_caught) {
    if ((obj8(g, 0x33u) & 0x80u) == 0u) {
        add_obj8(g, OBJ_INVULNERABLE, -1);
        if (obj8(g, OBJ_INVULNERABLE) != 0u) {
            falling_ceiling_run(g);
            return;
        }
    }
    run_gravity_well_catch(g);
}

ROUTINE(falling_ceiling_resume) {
    set_obj8(g, OBJ_STATE, 2u);
    falling_ceiling_run(g);
}

ROUTINE(falling_ceiling_stunned) {
    run_enemy_stun(g);
}

ROUTINE(falling_ceiling_run) {
    uint8_t index = 0u;
    if (obj8(g, OBJ_SUB_STATE) == 0u) {
        index = (uint8_t)g->y;
    } else if (obj8(g, OBJ_PARAM) != 0u) {
        index = (uint8_t)g->y;
    } else {
        hurt_player_on_touch(g);
        index = (uint8_t)g->y;
    }
    g->y = index;
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: falling_ceiling_wait_for_player(g); break;
    case 2u: falling_ceiling_shake(g); break;
    case 4u: falling_ceiling_fall(g); break;
    case 6u: falling_ceiling_pour_dust(g); break;
    default: break;
    }
}

ROUTINE(falling_ceiling_remove) {
    if (obj8(g, OBJ_SUB_STATE) == 0u) {
        set_ram8(g, 0u, 2u);
        set_ram8(g, 1u, 0x2Bu);
        set_a8(g, 0u);
        spawn_own_debris(g);
        set_a8(g, 1u);
        spawn_own_debris(g);
        set_a8(g, 2u);
        spawn_own_debris(g);
        set_a8(g, 3u);
        spawn_own_debris(g);
        play_sound_centred(g, 0x23u);
    }
    remove_object(g);
}

ROUTINE(falling_ceiling_wait_for_player) {
    if ((int16_t)((obj16(g, OBJ_X) - ram16(g, WRAM_PLAYER_X)) - 0x0048u) >= 0) {
        return;
    }
    set_obj8(g, 0x34u, 0x10u);
    falling_ceiling_spawn_dust(g);
    add_obj8(g, 0x36u, 1);
    falling_ceiling_spawn_dust(g);
    set_obj8(g, 0x36u, 0u);
    start_anim(g, 0u);
    set_obj8(g, OBJ_SUB_STATE, 2u);
}

ROUTINE(falling_ceiling_shake) {
    add_obj8(g, 0x34u, -1);
    if (obj8(g, 0x34u) != 0u) {
        set_obj16(g, OBJ_Y, obj16(g, OBJ_Y) ^ 7u);
        draw_on_screen(g);
        play_sound_centred(g, 0x23u);
        return;
    }
    set_obj8(g, 0x34u, 0x15u);
    set_obj8(g, OBJ_Y_ACCEL, 0x40u);
    set_obj16(g, OBJ_Y, obj16(g, 0x39u));
    set_obj8(g, OBJ_SUB_STATE, 4u);
    falling_ceiling_clear_blocks(g);
    set_obj8(g, 0x36u, 0u);
}

ROUTINE(falling_ceiling_fall) {
    uint16_t second = g->y;
    draw_on_screen(g);
    uint8_t index = 0u;
    if (obj8(g, 0x34u) == 0u) {
        add_obj8(g, 0x34u, 1);
        set_obj8(g, OBJ_PROBE_Y, 0x10u);
        set_obj8(g, OBJ_PROBE_X, 0u);
        probe_terrain_long(g);
        if (((uint8_t)g->a & 0x7Fu) != 0u) {
            set_a8(g, 0x20u);
            start_shake_y(g);
            set_obj8(g, OBJ_STATE, 4u);
            set_obj8(g, OBJ_SUB_STATE, 0u);
            return;
        }
        index = (uint8_t)g->y;
    } else if ((obj8(g, 0x34u) & 6u) != 0u) {
        index = second;
    } else {
        falling_ceiling_spawn_dust(g);
        add_obj8(g, 0x36u, 1);
        falling_ceiling_spawn_dust(g);
        set_obj8(g, 0x36u, 0u);
        index = (uint8_t)g->y;
    }
    move_brake_both_signed(g);
    add_obj8(g, 0x34u, -1);
    g->y = index;
}

ROUTINE(falling_ceiling_pour_dust) {
    add_obj8(g, 0x34u, -1);
    if (obj8(g, 0x34u) == 0u) {
        set_obj8(g, OBJ_LAYER, 4u);
        set_obj8(g, OBJ_Y_ACCEL, 0x40u);
        set_obj8(g, 0x34u, 0x1Eu);
        set_obj8(g, OBJ_SUB_STATE, 2u);
        return;
    }
    uint8_t index = 0u;
    if ((ram8(g, WRAM_FRAME_COUNTER) & 1u) != 0u) {
        index = (uint8_t)g->y;
    } else {
        falling_ceiling_spawn_dust(g);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(falling_ceiling_spawn_dust) {
    uint16_t second = g->y;
    find_effect_slot(g);
    uint16_t slot = g->x;
    uint16_t index = 0u;
    if (!g->z) {
        index = second;
    } else {
        set_near8(g, slot, near8(g, slot) + 1u);
        set_near8(g, slot + OBJ_TYPE, 0x10u);
        set_near8(g, slot + OBJ_STATE, 1u);
        set_near8(g, slot + OBJ_SUB_STATE, 0x10u);
        set_near8(g, slot + OBJ_STEP, 0u);
        set_near8(g, slot + OBJ_TILE_BASE, 0u);
        set_near8(g, slot + OBJ_ATTR, 0x24u);
        set_near8(g, slot + OBJ_SPRITE_SET, 0x17u);
        set_near8(g, slot + OBJ_LAYER, 2u);
        if (obj8(g, OBJ_PARAM) == 0u) {
            falling_ceiling_place_side_dust(g);
        } else {
            falling_ceiling_place_random_dust(g);
        }
        uint16_t own_page = g->dp;
        g->dp = slot;
        g->a = (high_byte(slot) << 8) | 0u;
        set_anim(g);
        g->dp = own_page;
        index = g->y;
    }
    g->y = (uint8_t)index;
}

ROUTINE(falling_ceiling_place_side_dust) {
    set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X) + rom16(g, FALLING_CEILING_PLACE_SIDE_DUST_DATA + (uint16_t)((high_byte(g->a) << 8) | (uint8_t)(obj8(g, 0x36u) << 1))));
    set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y) + 0x000Du);
    set_near16(g, g->x + OBJ_Y_SPEED, 0x00E0u);
    set_near16(g, g->x + OBJ_X_SPEED, 0u);
}

ROUTINE(falling_ceiling_place_random_dust) {
    uint16_t slot = g->x;
    random(g);
    set_ram16(g, 0u, ram8(g, WRAM_RANDOM_SEED) & 0x3Fu);
    set_near16(g, slot + OBJ_X, (obj16(g, OBJ_X) - 0x0020u) + ram16(g, 0u));
    random(g);
    set_ram16(g, 0u, ram8(g, WRAM_RANDOM_SEED) & 0x0Fu);
    set_near16(g, slot + OBJ_Y, obj16(g, OBJ_Y) + ram16(g, 0u));
    set_near16(g, slot + OBJ_X_SPEED, 0u);
    set_near16(g, slot + OBJ_Y_SPEED, 0u);
}

ROUTINE(falling_ceiling_clear_blocks) {
    set_ram16(g, 0x002Cu, obj16(g, OBJ_X) - 0x0028u);
    set_ram16(g, 0x002Eu, obj16(g, OBJ_Y));
    set_a8(g, 0u);
    change_blocks_at(g);
}
