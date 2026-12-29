#include "helpers.h"

#define BOULDER_LET_GO 0x3Bu
#define BOULDER_HOLDER 0x3Eu

ROUTINE(update_rolling_boulder) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: rolling_boulder_start(g); break;
    case 2u: rolling_boulder_run(g); break;
    case 4u: rolling_boulder_remove(g); break;
    case 6u: rolling_boulder_caught(g); break;
    case 8u: rolling_boulder_resume(g); break;
    case 0x0Au: rolling_boulder_stunned(g); break;
    default: break;
    }
}

ROUTINE(rolling_boulder_start) {
    init_object(g);
    set_obj8(g, OBJ_LAYER, 0x0Cu);
    set_obj8(g, OBJ_WEAKNESS, 0x0Du);
    set_obj8(g, OBJ_GROUP, obj8(g, OBJ_ATTR));
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 6u);
    set_obj8(g, 0x3Bu, 0u);
    if ((obj8(g, OBJ_PARAM) & 0x80u) != 0u) {
        set_obj8(g, OBJ_LAYER, 6u);
        set_obj8(g, OBJ_WEAKNESS, 2u);
        set_obj8(g, OBJ_SUB_STATE, 0x0Cu);
    }
    set_obj8(g, OBJ_Y_ACCEL, 0u);
    set_obj8(g, OBJ_X_ACCEL, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, 0x37u, obj16(g, OBJ_Y));
    set_obj16(g, 0x39u, obj16(g, OBJ_X));
    set_obj16(g, OBJ_HITBOX, (uint16_t)ROLLING_BOULDER_START_DATA);
    g->a = (high_byte((uint16_t)ROLLING_BOULDER_START_DATA) << 8) | 1u;
    set_anim(g);
}

ROUTINE(rolling_boulder_caught) {
    if ((obj8(g, 0x33u) & 0x80u) == 0u) {
        add_obj8(g, OBJ_INVULNERABLE, -1);
        if (obj8(g, OBJ_INVULNERABLE) != 0u) {
            rolling_boulder_run(g);
            return;
        }
    }
    check_far_off_screen(g);
    if (!g->c) {
        set_obj8(g, OBJ_VISIBLE, 1u);
    }
    run_gravity_well_catch(g);
}

ROUTINE(rolling_boulder_resume) {
    set_obj8(g, OBJ_STATE, 2u);
    rolling_boulder_run(g);
}

ROUTINE(rolling_boulder_stunned) {
    run_enemy_stun(g);
    if (obj8(g, OBJ_VISIBLE) != 0u) {
        return;
    }
    set_obj8(g, OBJ_SUB_STATE, 2u);
    set_obj8(g, OBJ_STATE, 4u);
}

ROUTINE(rolling_boulder_run) {
    uint16_t second = g->y;
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | obj8(g, OBJ_GROUP));
    uint8_t index_2 = 0u;
    if (obj8(g, OBJ_SUB_STATE) != 0x0Au) {
        draw_on_screen(g);
        rolling_boulder_check_far_from_start(g);
        if (!g->z) {
            set_obj8(g, OBJ_SUB_STATE, 2u);
            index_2 = second;
            set_obj8(g, OBJ_STATE, 4u);
            g->y = index_2;
            return;
        }
    }
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: rolling_boulder_fall(g); break;
    case 2u: rolling_boulder_roll(g); break;
    case 4u: rolling_boulder_drop(g); break;
    case 6u: rolling_boulder_wait_for_player(g); break;
    case 8u: rolling_boulder_shake_loose(g); break;
    case 0x0Au: rolling_boulder_crumble(g); break;
    case 0x0Cu: rolling_boulder_held(g); break;
    default: break;
    }
    uint8_t index = 0u;
    if (obj8(g, OBJ_SUB_STATE) == 0x0Au) {
        index = (uint8_t)g->y;
    } else {
        take_shot_hits(g);
        if (!g->z) {
            if (g->n) {
                set_obj8(g, OBJ_SUB_STATE, 0u);
                index_2 = (uint8_t)g->y;
                set_obj8(g, OBJ_STATE, 4u);
                g->y = index_2;
                return;
            }
            set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xF1u);
        }
        step_anim(g);
        hurt_player_on_touch(g);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(rolling_boulder_remove) {
    if (obj8(g, OBJ_SUB_STATE) == 0u) {
        rolling_boulder_spawn_debris(g);
    }
    remove_object(g);
}

ROUTINE(rolling_boulder_fall) {
    move_brake_both_signed(g);
    collide_terrain(g);
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 4u) != 0u) {
        play_sound_centred(g, 0x49u);
        set_obj8(g, OBJ_PROBE_Y, 0x1Au);
        set_obj8(g, OBJ_PROBE_X, 0u);
        probe_terrain_long(g);
        if (((uint8_t)g->a & 0x7Fu) != 0x3Fu) {
            set_a8(g, 0x20u);
            start_shake_y(g);
            set_obj16(g, OBJ_Y_SPEED, 0u);
            rolling_boulder_spawn_debris(g);
            set_obj8(g, OBJ_SUB_STATE, 2u);
            return;
        }
        set_obj16(g, OBJ_Y_SPEED, 0u);
        set_obj8(g, OBJ_Y_ACCEL, 0u);
        set_obj8(g, 0x36u, 0x40u);
        set_obj8(g, OBJ_INVULNERABLE, 1u);
        set_obj8(g, OBJ_SUB_STATE, 0x0Au);
        return;
    }
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 3u) == 0u) {
        if ((int16_t)(obj16(g, OBJ_Y_SPEED) - 0xFC00u) < 0) {
            set_obj16(g, OBJ_Y_SPEED, 0xFC00u);
        }
        if ((int16_t)(obj16(g, OBJ_X_SPEED) - 0x0280u) >= 0) {
            set_obj16(g, OBJ_X_SPEED, 0x0280u);
        }
        return;
    }
    play_sound_centred(g, 0x49u);
    set_a8(g, 0x20u);
    start_shake_x(g);
    if (obj8(g, OBJ_X_ACCEL) != 0u) {
        set_obj8(g, OBJ_X_ACCEL, obj8(g, OBJ_X_ACCEL) ^ 0xFFu);
    }
    set_obj16(g, OBJ_X_SPEED, obj16(g, OBJ_X_SPEED) ^ 0xFFFFu);
    uint8_t index = 0u;
    if ((obj16(g, OBJ_X_SPEED) & 0x8000u) != 0u) {
        index = 0u;
    } else {
        index = 1u;
    }
    g->y = index;
    rolling_boulder_spawn_dust(g);
    set_obj8(g, 0x35u, obj8(g, 0x35u) ^ 1u);
    rolling_boulder_set_roll_anim(g);
}

ROUTINE(rolling_boulder_roll) {
    move_brake_both_signed(g);
    collide_terrain(g);
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 3u) != 0u) {
        play_sound_centred(g, 0x49u);
        set_a8(g, 0x20u);
        start_shake_x(g);
        if (obj8(g, OBJ_X_ACCEL) != 0u) {
            set_obj8(g, OBJ_X_ACCEL, obj8(g, OBJ_X_ACCEL) ^ 0xFFu);
        }
        set_obj16(g, OBJ_X_SPEED, obj16(g, OBJ_X_SPEED) ^ 0xFFFFu);
        uint8_t index = 0u;
        if ((obj16(g, OBJ_X_SPEED) & 0x8000u) != 0u) {
            index = 0u;
        } else {
            index = 1u;
        }
        g->y = index;
        rolling_boulder_spawn_dust(g);
        set_obj8(g, 0x35u, obj8(g, 0x35u) ^ 1u);
        rolling_boulder_set_roll_anim(g);
        return;
    }
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 4u) == 0u) {
        set_obj8(g, OBJ_Y_ACCEL, 0x20u);
        set_obj8(g, OBJ_X_ACCEL, 0u);
        set_obj16(g, OBJ_Y_SPEED, 0xFF80u);
        set_obj16(g, OBJ_X_SPEED, 0u);
        set_obj8(g, OBJ_SUB_STATE, 0u);
        return;
    }
    play_sound_centred(g, 0x49u);
    set_obj8(g, OBJ_PROBE_Y, 0x1Au);
    set_obj8(g, OBJ_PROBE_X, 0u);
    probe_terrain_long(g);
    if (((uint8_t)g->a & 0x7Fu) == 0x3Fu) {
        set_obj16(g, OBJ_Y_SPEED, 0u);
        set_obj8(g, OBJ_Y_ACCEL, 0u);
        set_obj8(g, 0x36u, 0x40u);
        set_obj8(g, OBJ_INVULNERABLE, 1u);
        set_obj8(g, OBJ_SUB_STATE, 0x0Au);
        return;
    }
    if ((obj16(g, OBJ_X_SPEED) & 0x8000u) != 0u) {
        if (((uint16_t)(obj16(g, OBJ_X_SPEED) + 0x0280u) & 0x8000u) != 0u) {
            set_obj16(g, OBJ_X_SPEED, 0xFD80u);
            set_obj8(g, OBJ_X_ACCEL, 0u);
        }
    } else if ((int16_t)(obj16(g, OBJ_X_SPEED) - 0x0280u) >= 0) {
        set_obj16(g, OBJ_X_SPEED, 0x0280u);
        set_obj8(g, OBJ_X_ACCEL, 0u);
    }
}

ROUTINE(rolling_boulder_drop) {
    move_brake_both_signed(g);
    collide_terrain(g);
    uint16_t second = g->y;
    uint8_t index_2 = 0u;
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 4u) == 0u) {
        index_2 = (uint8_t)g->y;
    } else {
        play_sound_centred(g, 0x49u);
        uint8_t index = 0u;
        if ((obj8(g, OBJ_PARAM) & 0x80u) != 0u) {
            index = second;
        } else {
            set_obj8(g, OBJ_PROBE_Y, 0x1Au);
            set_obj8(g, OBJ_PROBE_X, 0u);
            probe_terrain_long(g);
            if (((uint8_t)g->a & 0x7Fu) != 0x3Fu) {
                set_a8(g, 0x20u);
                start_shake_y(g);
                set_obj16(g, OBJ_Y_SPEED, 0u);
                set_obj8(g, OBJ_Y_ACCEL, 0u);
                rolling_boulder_pick_roll_side(g);
                rolling_boulder_spawn_debris(g);
                set_obj8(g, OBJ_SUB_STATE, 2u);
                return;
            }
            index = (uint8_t)g->y;
        }
        set_obj16(g, OBJ_Y_SPEED, 0u);
        set_obj8(g, OBJ_Y_ACCEL, 0u);
        set_obj8(g, 0x36u, 0x40u);
        set_obj8(g, OBJ_SUB_STATE, 0x0Au);
        index_2 = index;
    }
    g->y = index_2;
}

ROUTINE(rolling_boulder_wait_for_player) {
    rolling_boulder_check_player_near(g);
    if (!g->z) {
        set_obj8(g, 0x36u, 0x18u);
        set_obj8(g, OBJ_SUB_STATE, 8u);
    }
}

ROUTINE(rolling_boulder_shake_loose) {
    uint8_t index = 0u;
    if ((obj8(g, 0x36u) & 3u) != 0u) {
        index = (uint8_t)g->y;
    } else {
        random(g);
        g->y = ram8(g, WRAM_RANDOM_SEED + 1u) & 0x0Fu;
        rolling_boulder_spawn_dust(g);
        random(g);
        g->y = ram8(g, WRAM_RANDOM_SEED + 1u) & 0x0Fu;
        rolling_boulder_spawn_blinking_debris(g);
        index = (uint8_t)g->y;
    }
    add_obj8(g, 0x36u, -1);
    uint8_t index_2 = 0u;
    if (obj8(g, 0x36u) != 0u) {
        index_2 = index;
    } else {
        rolling_boulder_clear_blocks(g);
        set_obj8(g, OBJ_WEAKNESS, 2u);
        rolling_boulder_set_roll_speed(g);
        rolling_boulder_let_go(g);
        index_2 = (uint8_t)g->y;
    }
    g->y = index_2;
}

ROUTINE(rolling_boulder_crumble) {
    if (obj8(g, 0x36u) == 0u) {
        set_obj8(g, OBJ_STATE, 4u);
        set_obj8(g, OBJ_SUB_STATE, 4u);
        return;
    }
    if ((obj8(g, 0x36u) & 0x1Fu) == 0u) {
        rolling_boulder_spawn_debris(g);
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

ROUTINE(rolling_boulder_held) {
    uint16_t holder = obj16(g, BOULDER_HOLDER);
    if (near8(g, holder + OBJ_STATE) == 4u) {
        if (near8(g, holder + OBJ_SUB_STATE) != 0u) {
            set_obj8(g, OBJ_STATE, 4u);
            set_obj8(g, OBJ_SUB_STATE, 4u);
            return;
        }
    } else if (obj8(g, BOULDER_LET_GO) == 0u) {
        return;
    }
    rolling_boulder_set_roll_speed(g);
    set_obj8(g, OBJ_SUB_STATE, 4u);
}

ROUTINE(rolling_boulder_spawn_dust) {
    uint16_t second = g->y;
    find_effect_slot(g);
    if (g->z) {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x10u);
        set_near8(g, g->x + OBJ_STATE, 1u);
        set_near8(g, g->x + OBJ_SUB_STATE, 0x10u);
        set_near8(g, g->x + OBJ_STEP, 0u);
        set_near8(g, g->x + OBJ_TILE_BASE, 0u);
        set_near8(g, g->x + OBJ_SPRITE_SET, 0x17u);
        set_near8(g, g->x + OBJ_ATTR, 0x24u);
        set_near8(g, g->x + OBJ_Y_ACCEL, 0u);
        set_near8(g, g->x + OBJ_X_ACCEL, 0u);
        uint8_t value_2 = second << 2;
        uint16_t value = obj16(g, OBJ_X) + rom16(g, ROLLING_BOULDER_SPAWN_DUST_DATA + value_2);
        set_near16(g, g->x + OBJ_X, value);
        set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y) + rom16(g, ROLLING_BOULDER_SPAWN_DUST_DATA_2 + value_2));
        set_near16(g, g->x + OBJ_Y_SPEED, 0u);
        set_near16(g, g->x + OBJ_X_SPEED, 0u);
        uint16_t own_page = g->dp;
        g->dp = g->x;
        g->a = (high_byte(g->x) << 8) | 0u;
        set_anim(g);
        g->dp = own_page;
    }
}

ROUTINE(rolling_boulder_pick_roll_side) {
    set_obj8(g, OBJ_PROBE_Y, 0x1Au);
    set_obj8(g, OBJ_PROBE_X, 0xF5u);
    probe_terrain_long(g);
    uint8_t value = 0u;
    if (((uint8_t)g->a & 0x7Fu) != 5u && ((uint8_t)g->a & 0x7Fu) != 6u && ((uint8_t)g->a & 0x7Fu) != 7u && ((uint8_t)g->a & 0x7Fu) != 8u) {
        set_obj8(g, OBJ_PROBE_X, 0x11u);
        probe_terrain_long(g);
        if (((uint8_t)g->a & 0x7Fu) != 9u && ((uint8_t)g->a & 0x7Fu) != 0x0Au && ((uint8_t)g->a & 0x7Fu) != 0x0Bu && ((uint8_t)g->a & 0x7Fu) != 0x0Cu) {
            direction_to_player(g);
            if ((uint8_t)g->a >= 0x10u) {
                set_obj8(g, 0x35u, 0u);
                value = 5u;
                set_obj8(g, OBJ_X_ACCEL, value);
                rolling_boulder_set_roll_anim(g);
                return;
            }
        }
        set_obj8(g, 0x35u, 1u);
        value = 0xFBu;
        set_obj8(g, OBJ_X_ACCEL, value);
        rolling_boulder_set_roll_anim(g);
        return;
    }
    set_obj8(g, 0x35u, 0u);
    value = 5u;
    set_obj8(g, OBJ_X_ACCEL, value);
    rolling_boulder_set_roll_anim(g);
}

ROUTINE(rolling_boulder_check_player_near) {
    g->y = 0x0070u;
    check_player_near_x(g);
    if (g->c) {
        check_player_near_y(g);
        if (g->c) {
            g->z = true;
            return;
        }
    }
    g->z = false;
}

ROUTINE(rolling_boulder_clear_blocks) {
    set_ram16(g, 0x002Cu, obj16(g, OBJ_X) - 0x0010u);
    set_ram16(g, 0x002Eu, obj16(g, OBJ_Y) - 0x0010u);
    set_a8(g, 0u);
    change_blocks_at(g);
    set_obj8(g, OBJ_LAYER, 6u);
}

ROUTINE(rolling_boulder_set_roll_speed) {
    uint8_t value = 0u;
    uint8_t value_2 = 0u;
    if ((obj8(g, OBJ_PARAM) & 0x7Fu) != 2u) {
        set_obj8(g, OBJ_X_ACCEL, 5u);
        set_obj16(g, OBJ_X_SPEED, 0xFFF0u);
        if ((obj8(g, OBJ_PARAM) & 0x7Fu) == 0u) {
            value = 0xFFu;
            value_2 = obj8(g, OBJ_PARAM) & 0x7Fu;
        } else {
            set_obj8(g, OBJ_X_ACCEL, 0u - obj8(g, OBJ_X_ACCEL));
            set_obj16(g, OBJ_X_SPEED, 0u - obj16(g, OBJ_X_SPEED));
            value = high_byte(obj16(g, OBJ_X_SPEED));
            value_2 = obj16(g, OBJ_X_SPEED);
        }
    } else {
        set_obj8(g, OBJ_Y_ACCEL, 0x20u);
        value = high_byte(g->a);
        value_2 = 0x20u;
    }
    g->a = (value << 8) | value_2;
}

ROUTINE(rolling_boulder_let_go) {
    if ((obj8(g, OBJ_PARAM) & 0x7Fu) == 2u) {
        set_obj8(g, OBJ_SUB_STATE, 4u);
        start_anim(g, 1u);
        return;
    }
    uint8_t value = 0u;
    if ((obj8(g, OBJ_PARAM) & 0x7Fu) == 1u) {
        value = 2u;
    } else {
        value = 5u;
    }
    start_anim(g, value);
    set_obj8(g, OBJ_SUB_STATE, 2u);
}

ROUTINE(rolling_boulder_set_roll_anim) {
    uint8_t value = 0u;
    if (obj8(g, 0x35u) == 0u) {
        value = 5u;
    } else {
        value = 2u;
    }
    start_anim(g, value);
}

ROUTINE(rolling_boulder_check_far_from_start) {
    uint16_t value = 0u;
    if (((uint16_t)(obj16(g, OBJ_X) - obj16(g, 0x39u)) & 0x8000u) == 0u) {
        value = obj16(g, OBJ_X) - obj16(g, 0x39u);
    } else {
        value = 0u - (obj16(g, OBJ_X) - obj16(g, 0x39u));
    }
    uint16_t value_3 = 0u;
    if ((int16_t)(value - 0x0250u) >= 0) {
        value_3 = value;
    } else {
        uint16_t value_2 = 0u;
        if (((uint16_t)(obj16(g, OBJ_Y) - obj16(g, 0x37u)) & 0x8000u) == 0u) {
            value_2 = obj16(g, OBJ_Y) - obj16(g, 0x37u);
        } else {
            value_2 = 0u - (obj16(g, OBJ_Y) - obj16(g, 0x37u));
        }
        if ((int16_t)(value_2 - 0x0250u) < 0) {
            g->a = (high_byte(value_2) << 8) | 0u;
            g->z = true;
            return;
        }
        value_3 = value_2;
    }
    g->a = (high_byte(value_3) << 8) | 1u;
    g->z = false;
}

ROUTINE(rolling_boulder_spawn_debris) {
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
    set_a8(g, 0u);
    spawn_own_debris(g);
    set_a8(g, 1u);
    spawn_own_debris(g);
    set_a8(g, 2u);
    spawn_own_debris(g);
    set_a8(g, 3u);
    spawn_own_debris(g);
}

ROUTINE(rolling_boulder_spawn_blinking_debris) {
    uint16_t second = g->y;
    find_effect_slot(g);
    uint16_t index = 0u;
    if (!g->z) {
        index = second;
    } else {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x14u);
        set_near8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
        set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
        set_near8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR));
        set_near8(g, g->x + OBJ_PARAM, rom8(g, ROLLING_BOULDER_SPAWN_BLINKING_DEBRIS_PARAM + second));
        uint16_t value_2 = (high_byte(g->a) << 8) | (uint8_t)(second << 2);
        set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X) + rom16(g, ROLLING_BOULDER_SPAWN_DUST_DATA + value_2));
        uint16_t value = obj16(g, OBJ_Y) + rom16(g, ROLLING_BOULDER_SPAWN_DUST_DATA_2 + value_2);
        set_near16(g, g->x + OBJ_Y, value);
        index = value_2;
    }
    g->y = (uint8_t)index;
}
