#include "helpers.h"

ROUTINE(update_de_voux) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: de_voux_start(g); break;
    case 2u: de_voux_run(g); break;
    case 4u: de_voux_remove(g); break;
    case 6u: de_voux_caught(g); break;
    case 8u: de_voux_resume(g); break;
    case 0x0Au: de_voux_stunned(g); break;
    default: break;
    }
}

ROUTINE(de_voux_start) {
    uint16_t second = g->y;
    init_object(g);
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    object_face_player(g);
    set_obj8(g, OBJ_GROUP, obj8(g, OBJ_ATTR));
    uint8_t index = 0u;
    if ((obj8(g, OBJ_PARAM) & 0x80u) != 0u) {
        de_voux_start_falling(g);
        index = second;
    } else {
        de_voux_start_hanging(g);
        index = (uint8_t)g->y;
    }
    set_obj8(g, 0x39u, 4u);
    de_voux_spawn_shell(g);
    if (!g->z) {
        set_obj8(g, OBJ_STATE, 4u);
        set_obj8(g, OBJ_SUB_STATE, 4u);
        g->y = index;
        return;
    }
    set_obj8(g, 0x35u, 1u);
    start_anim(g, 1u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)DE_VOUX_START_DATA);
}

ROUTINE(de_voux_start_hanging) {
    g->y = 0u;
    de_voux_spawn_holding_rock(g);
    g->y = 1u;
    de_voux_spawn_holding_rock(g);
    g->y = 2u;
    de_voux_spawn_holding_rock(g);
    g->y = 3u;
    de_voux_spawn_holding_rock(g);
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0u);
}

ROUTINE(de_voux_start_falling) {
    set_obj8(g, OBJ_SUB_STATE, 4u);
    set_obj8(g, OBJ_Y_ACCEL, 0x20u);
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 1u);
    set_obj16(g, OBJ_Y_SPEED, 0xFC00u);
    set_obj8(g, OBJ_X_SPEED, 0u);
    set_obj8(g, OBJ_X_SPEED + 1u, 0u);
}

ROUTINE(de_voux_caught) {
    if ((obj8(g, 0x33u) & 0x80u) == 0u) {
        add_obj8(g, OBJ_INVULNERABLE, -1);
        if (obj8(g, OBJ_INVULNERABLE) != 0u) {
            de_voux_run(g);
            return;
        }
    }
    run_gravity_well_catch(g);
}

ROUTINE(de_voux_resume) {
    set_obj8(g, OBJ_STATE, 2u);
    de_voux_run(g);
}

ROUTINE(de_voux_stunned) {
    run_enemy_stun(g);
}

ROUTINE(de_voux_run) {
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | obj8(g, OBJ_GROUP));
    check_far_off_screen(g);
    if (g->c) {
        set_obj8(g, OBJ_STATE, 4u);
        set_obj8(g, OBJ_SUB_STATE, 4u);
        return;
    }
    if (obj8(g, OBJ_SUB_STATE) != 0x0Au) {
        draw_on_screen(g);
    }
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: de_voux_wait_for_player(g); break;
    case 2u: de_voux_shake(g); break;
    case 4u: de_voux_fall(g); break;
    case 6u: de_voux_bounce(g); break;
    case 8u: de_voux_aim_bounce(g); break;
    case 0x0Au: de_voux_burn_up(g); break;
    case 0x0Cu: de_voux_rebuild_shell(g); break;
    default: break;
    }
    uint8_t index = 0u;
    if (obj8(g, 0x35u) != 0u) {
        index = (uint8_t)g->y;
    } else {
        hurt_player_on_touch(g);
        take_shot_hits(g);
        if (g->z) {
            index = (uint8_t)g->y;
        } else {
            if (g->n) {
                set_obj8(g, OBJ_STATE, 4u);
                set_obj8(g, OBJ_SUB_STATE, 0u);
                return;
            }
            set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xF1u);
            index = (uint8_t)g->y;
        }
    }
    uint8_t index_2 = 0u;
    if (obj8(g, OBJ_SUB_STATE) == 0u) {
        index_2 = index;
    } else {
        g->y = index;
        step_anim(g);
        index_2 = (uint8_t)g->y;
    }
    g->y = index_2;
}

ROUTINE(de_voux_remove) {
    if (obj8(g, OBJ_SUB_STATE) == 0u) {
        set_ram8(g, 0u, 2u);
        set_ram8(g, 1u, 0x2Bu);
        set_a8(g, 0u);
        spawn_own_debris(g);
        set_a8(g, 0u);
        spawn_own_debris(g);
        set_a8(g, 0u);
        spawn_own_debris(g);
        set_a8(g, 0u);
        spawn_own_debris(g);
        spawn_explosion(g);
        set_a8(g, 0u);
        drop_random_item(g);
    }
    remove_and_respawn(g);
}

ROUTINE(de_voux_wait_for_player) {
    de_voux_place_shell(g);
    de_voux_check_player_near(g);
    if (!g->z) {
        set_obj8(g, 0x36u, 0x1Eu);
        set_obj8(g, 0x38u, obj8(g, OBJ_Y));
        set_obj8(g, OBJ_SUB_STATE, 2u);
    }
}

ROUTINE(de_voux_shake) {
    de_voux_place_shell(g);
    add_obj8(g, 0x36u, -1);
    if (obj8(g, 0x36u) != 0u) {
        set_obj8(g, OBJ_Y, obj8(g, OBJ_Y) ^ 2u);
        return;
    }
    set_obj8(g, OBJ_Y, obj8(g, 0x38u));
    set_obj8(g, OBJ_SUB_STATE, 4u);
    set_obj8(g, OBJ_Y_ACCEL, 0x40u);
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 1u);
    set_obj8(g, OBJ_PROBE_Y, 0x13u);
    set_obj8(g, OBJ_PROBE_X, 0u);
}

ROUTINE(de_voux_fall) {
    if (obj8(g, 0x35u) == 0u) {
        set_obj8(g, OBJ_SUB_STATE, 0x0Cu);
        set_obj8(g, 0x36u, 0x30u);
        set_obj8(g, 0x3Au, 0u);
        return;
    }
    if ((int16_t)(obj16(g, OBJ_Y_SPEED) - 0xFC00u) < 0) {
        set_obj16(g, OBJ_Y_SPEED, 0xFC00u);
        set_obj8(g, OBJ_Y_ACCEL, 0u);
    }
    move_brake_both_signed(g);
    collide_terrain(g);
    de_voux_place_shell(g);
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 4u) == 0u) {
        return;
    }
    play_sound_centred(g, 0x49u);
    set_obj8(g, OBJ_PROBE_Y, 0x13u);
    set_obj8(g, OBJ_PROBE_X, 0u);
    probe_terrain_long(g);
    if (((uint8_t)g->a & 0x7Fu) == 0x3Fu) {
        set_obj8(g, OBJ_SUB_STATE, 0x0Au);
        set_obj8(g, 0x36u, 0x78u);
        return;
    }
    de_voux_spawn_landing_debris(g);
    set_obj8(g, OBJ_Y_SPEED, 0u);
    set_obj8(g, OBJ_Y_SPEED + 1u, 0u);
    set_obj8(g, OBJ_X_SPEED, 0u);
    set_obj8(g, OBJ_X_SPEED + 1u, 0u);
    set_obj8(g, OBJ_Y_ACCEL, 0u);
    set_obj8(g, OBJ_SUB_STATE, 8u);
}

ROUTINE(de_voux_bounce) {
    if (obj8(g, 0x35u) == 0u) {
        set_obj8(g, OBJ_SUB_STATE, 0x0Cu);
        set_obj8(g, 0x36u, 0x30u);
        set_obj8(g, 0x3Au, 0u);
        return;
    }
    if ((int16_t)(obj16(g, OBJ_Y_SPEED) - 0xFC00u) < 0) {
        set_obj16(g, OBJ_Y_SPEED, 0xFC00u);
        set_obj8(g, OBJ_Y_ACCEL, 0u);
    }
    move_brake_both_signed(g);
    collide_terrain(g);
    de_voux_place_shell(g);
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 4u) == 0u) {
        if ((obj8(g, OBJ_TERRAIN_TOUCH) & 3u) == 0u) {
            return;
        }
        set_obj16(g, OBJ_X_SPEED, 0u - obj16(g, OBJ_X_SPEED));
        set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) ^ 0x40u);
        set_obj8(g, OBJ_GROUP, obj8(g, OBJ_ATTR));
        return;
    }
    set_obj8(g, OBJ_PROBE_Y, 0x13u);
    set_obj8(g, OBJ_PROBE_X, 0u);
    probe_terrain_long(g);
    if (((uint8_t)g->a & 0x7Fu) == 0x3Fu) {
        set_obj8(g, OBJ_SUB_STATE, 0x0Au);
        set_obj8(g, 0x36u, 0x78u);
        return;
    }
    play_sound_centred(g, 0x49u);
    de_voux_spawn_landing_debris(g);
    set_obj16(g, OBJ_Y_SPEED, 0x0380u);
    set_obj8(g, OBJ_Y_ACCEL, 0x20u);
}

ROUTINE(de_voux_aim_bounce) {
    direction_to_player(g);
    uint16_t value = 0u;
    if ((uint8_t)g->a >= 0x10u) {
        set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xBFu);
        set_obj8(g, OBJ_GROUP, obj8(g, OBJ_GROUP) & 0xBFu);
        value = 0xFF80u;
    } else {
        set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | 0x40u);
        set_obj8(g, OBJ_GROUP, obj8(g, OBJ_GROUP) | 0x40u);
        value = 0x0080u;
    }
    set_obj16(g, OBJ_X_SPEED, value);
    set_obj8(g, OBJ_Y_ACCEL, 0x20u);
    set_obj8(g, OBJ_SUB_STATE, 6u);
}

ROUTINE(de_voux_burn_up) {
    set_ram16(g, 0u, 0xFFFCu);
    set_ram16(g, 2u, 0xFFFCu);
    set_ram16(g, 4u, 0x0020u);
    set_ram16(g, 6u, 0x0020u);
    set_ram8(g, 8u, 0x0Fu);
    spawn_random_explosions(g);
    if (obj8(g, 0x36u) == 0u) {
        set_obj8(g, OBJ_STATE, 4u);
        set_obj8(g, OBJ_SUB_STATE, 4u);
        return;
    }
    if ((int8_t)(obj8(g, 0x36u) - 0x20u) < 0) {
        if ((int8_t)(obj8(g, 0x36u) - 0x10u) >= 0) {
            if ((obj8(g, 0x36u) & 3u) == 0u) {
                draw_on_screen(g);
            }
        } else if ((obj8(g, 0x36u) & 7u) == 0u) {
            draw_on_screen(g);
        }
        add_obj8(g, 0x36u, -1);
        return;
    }
    if ((obj8(g, 0x36u) & 1u) != 0u) {
        add_obj8(g, 0x36u, -1);
        return;
    }
    draw_on_screen(g);
    add_obj8(g, 0x36u, -1);
}

ROUTINE(de_voux_rebuild_shell) {
    add_obj8(g, 0x36u, -1);
    uint8_t index = 0u;
    if (obj8(g, 0x36u) != 0u) {
        index = (uint8_t)g->y;
    } else {
        if (obj8(g, 0x3Au) == 0u) {
            set_obj8(g, 0x35u, 0u);
            start_anim(g, 2u);
            set_obj8(g, 0x36u, 0x20u);
            add_obj8(g, 0x3Au, 1);
            return;
        }
        if (obj8(g, 0x3Au) != 1u) {
            de_voux_spawn_shell(g);
            if (!g->z) {
                set_obj8(g, OBJ_STATE, 4u);
                set_obj8(g, OBJ_SUB_STATE, 0u);
                return;
            }
            set_obj8(g, 0x35u, 1u);
            set_obj8(g, OBJ_SUB_STATE, 8u);
            start_anim(g, 1u);
            set_obj8(g, 0x3Au, 0u);
            return;
        }
        g->y = 0u;
        de_voux_spawn_shell_piece(g);
        g->y = 1u;
        de_voux_spawn_shell_piece(g);
        g->y = 2u;
        de_voux_spawn_shell_piece(g);
        g->y = 3u;
        de_voux_spawn_shell_piece(g);
        set_obj8(g, 0x36u, 0x50u);
        add_obj8(g, 0x3Au, 1);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(de_voux_spawn_shell) {
    uint16_t second = g->y;
    find_enemy_shot_slot(g);
    bool flag = false;
    uint16_t value = 0u;
    if (!g->z) {
        value = g->a;
        flag = g->z;
    } else {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x13u);
        set_near8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
        set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
        set_near8(g, g->x + OBJ_ATTR, obj8(g, OBJ_GROUP));
        set_near8(g, g->x + OBJ_STEP, 0u);
        set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X));
        set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y));
        set_near16(g, g->x + 0x3Eu, g->dp);
        set_obj16(g, 0x3Eu, g->x);
        value = 0u;
        flag = true;
    }
    g->a = value;
    g->y = (uint8_t)second;
    g->z = flag;
}

ROUTINE(de_voux_check_player_near) {
    uint16_t value = 0u;
    if (((uint16_t)(obj16(g, OBJ_X) - ram16(g, WRAM_PLAYER_X)) & 0x8000u) == 0u) {
        value = obj16(g, OBJ_X) - ram16(g, WRAM_PLAYER_X);
    } else {
        value = 0u - (obj16(g, OBJ_X) - ram16(g, WRAM_PLAYER_X));
    }
    if ((int16_t)(value - 0x0080u) >= 0) {
        g->z = true;
        return;
    }
    g->z = false;
}

ROUTINE(de_voux_place_shell) {
    set_near16(g, obj16(g, 0x3Eu) + OBJ_X, obj16(g, OBJ_X));
    set_near16(g, obj16(g, 0x3Eu) + OBJ_Y, obj16(g, OBJ_Y));
    set_near8(g, obj16(g, 0x3Eu) + OBJ_ATTR, obj8(g, OBJ_GROUP));
    set_near8(g, obj16(g, 0x3Eu) + OBJ_GROUP, obj8(g, OBJ_GROUP));
    g->y = (uint8_t)g->y;
}

ROUTINE(de_voux_spawn_shell_piece) {
    uint16_t second = g->y;
    find_enemy_shot_slot(g);
    uint16_t index = 0u;
    if (!g->z) {
        index = second;
    } else {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x13u);
        set_near8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
        set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
        set_near8(g, g->x + OBJ_ATTR, obj8(g, OBJ_GROUP));
        set_near8(g, g->x + OBJ_PARAM, rom8(g, DE_VOUX_SPAWN_SHELL_PIECE_PARAM + second));
        set_near8(g, g->x + OBJ_STEP, 2u);
        set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X) + rom16(g, DE_VOUX_SPAWN_SHELL_PIECE_DATA + (uint8_t)(second << 2)));
        set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y) + rom16(g, DE_VOUX_SPAWN_SHELL_PIECE_DATA_2 + (uint8_t)(second << 2)));
        set_near16(g, g->x + 0x3Eu, g->dp);
        index = (uint8_t)(second << 2);
    }
    g->y = (uint8_t)index;
}

ROUTINE(de_voux_spawn_holding_rock) {
    uint16_t second = g->y;
    find_effect_slot(g);
    uint16_t index = 0u;
    if (!g->z) {
        index = second;
    } else {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x15u);
        set_near8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
        set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
        set_near8(g, g->x + OBJ_ATTR, obj8(g, OBJ_GROUP));
        set_near8(g, g->x + OBJ_PARAM, obj8(g, OBJ_PARAM) & 0x7Fu);
        set_near8(g, g->x + OBJ_SUB_STATE, 0u);
        set_near8(g, g->x + OBJ_STEP, 0x1Eu);
        uint16_t value = (high_byte(g->a) << 8) | (uint8_t)second;
        set_near8(g, g->x + OBJ_ANIM_FLAGS, rom8(g, DE_VOUX_SPAWN_HOLDING_ROCK_ANIM_FLAGS + value));
        set_near8(g, g->x + OBJ_X_ACCEL, rom8(g, DE_VOUX_SPAWN_HOLDING_ROCK_X_ACCEL + value));
        set_near16(g, g->x + OBJ_X_SPEED, rom16(g, DE_VOUX_SPAWN_HOLDING_ROCK_X_SPEED + (uint16_t)((uint8_t)second << 1)));
        set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X) + rom16(g, DE_VOUX_SPAWN_HOLDING_ROCK_DATA + (uint16_t)((uint8_t)second << 2)));
        set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y) + rom16(g, DE_VOUX_SPAWN_HOLDING_ROCK_DATA_2 + (uint16_t)((uint8_t)second << 2)));
        set_ram16(g, 0x1CD90u + (uint16_t)(obj8(g, OBJ_PARAM) << 1), g->dp);
        index = (uint8_t)second << 2;
    }
    g->y = (uint8_t)index;
}

ROUTINE(de_voux_spawn_landing_debris) {
    set_obj8(g, 0x38u, obj8(g, OBJ_Y));
    add_obj8(g, OBJ_Y, 22);
    set_ram8(g, 0u, 2u);
    set_ram8(g, 1u, 0x2Bu);
    set_a8(g, 0x83u);
    spawn_own_debris(g);
    de_voux_scatter_debris(g);
    set_a8(g, 0x83u);
    spawn_own_debris(g);
    de_voux_scatter_debris(g);
    set_obj8(g, OBJ_Y, obj8(g, 0x38u));
}

ROUTINE(de_voux_scatter_debris) {
    uint16_t second = g->y;
    uint16_t value_3 = ram16(g, 2u);
    random(g);
    uint16_t value = 0u;
    if ((g->a & 0x8000u) == 0u) {
        value = g->a & 0x80F0u;
    } else {
        value = (g->a & 0x80F0u) ^ 0x7FFFu;
    }
    set_near16(g, value_3 + OBJ_X_SPEED, value);
    random(g);
    uint16_t value_2 = 0u;
    if ((g->a & 0x8000u) == 0u) {
        value_2 = g->a & 0x83F0u;
    } else {
        value_2 = (g->a & 0x83F0u) ^ 0x7FFFu;
    }
    set_near16(g, value_3 + OBJ_Y_SPEED, value_2);
    set_near8(g, value_3 + OBJ_Y_ACCEL, 0x20u);
    set_near8(g, value_3 + OBJ_X_ACCEL, 0u);
    g->a = (high_byte(value_2) << 8) | 0x20u;
    g->y = (uint8_t)second;
}
