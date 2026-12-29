#include "helpers.h"

ROUTINE(update_spiked_ball) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: spiked_ball_start(g); break;
    case 2u: spiked_ball_run(g); break;
    case 4u: spiked_ball_remove(g); break;
    case 6u: spiked_ball_caught(g); break;
    case 8u: spiked_ball_resume(g); break;
    case 0x0Au: spiked_ball_stunned(g); break;
    default: break;
    }
}

ROUTINE(spiked_ball_start) {
    init_object(g);
    set_ram8(g, 0x1CD90u, 0u);
    set_obj8(g, OBJ_LAYER, 6u);
    set_obj8(g, 0x35u, obj8(g, OBJ_PARAM) & 0x7Fu);
    set_obj8(g, OBJ_GROUP, obj8(g, OBJ_ATTR));
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, 0x3Bu, 0u);
    set_obj8(g, OBJ_Y_ACCEL, 0u);
    set_obj8(g, OBJ_X_ACCEL, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)SPIKED_BALL_START_DATA);
    if ((obj8(g, OBJ_PARAM) & 0x80u) == 0u) {
        switch ((uint8_t)(obj8(g, OBJ_PARAM) << 1)) {
        case 0u: spiked_ball_start_left(g); break;
        case 2u: spiked_ball_start_right(g); break;
        case 4u: spiked_ball_start_falling(g); break;
        default: break;
        }
        return;
    }
    set_obj8(g, OBJ_SUB_STATE, 8u);
    g->a = (high_byte((uint16_t)SPIKED_BALL_START_DATA) << 8) | 0u;
    set_anim(g);
}

ROUTINE(spiked_ball_start_left) {
    set_obj8(g, OBJ_Y_ACCEL, 0x40u);
    set_obj16(g, OBJ_X_SPEED, 0xFD80u);
    set_obj16(g, OBJ_Y_SPEED, 0x0080u);
    g->a = 1u;
    set_anim(g);
}

ROUTINE(spiked_ball_start_right) {
    set_obj8(g, OBJ_Y_ACCEL, 0x40u);
    set_obj16(g, OBJ_X_SPEED, 0x0280u);
    set_obj16(g, OBJ_Y_SPEED, 0x0080u);
    g->a = 2u;
    set_anim(g);
}

ROUTINE(spiked_ball_start_falling) {
    set_obj8(g, OBJ_Y_ACCEL, 0u);
    set_obj16(g, 0x37u, obj16(g, OBJ_X));
    set_obj16(g, 0x39u, obj16(g, OBJ_Y));
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0xFC00u);
    set_obj8(g, OBJ_SUB_STATE, 4u);
    g->a = 0xFC00u;
    set_anim(g);
}

ROUTINE(spiked_ball_caught) {
    if ((obj8(g, 0x33u) & 0x80u) == 0u) {
        add_obj8(g, OBJ_INVULNERABLE, -1);
        if (obj8(g, OBJ_INVULNERABLE) != 0u) {
            spiked_ball_run(g);
            return;
        }
    }
    run_gravity_well_catch(g);
}

ROUTINE(spiked_ball_resume) {
    set_obj8(g, OBJ_STATE, 2u);
    spiked_ball_run(g);
}

ROUTINE(spiked_ball_stunned) {
    run_enemy_stun(g);
}

ROUTINE(spiked_ball_run) {
    uint16_t second = g->y;
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | obj8(g, OBJ_GROUP));
    uint8_t index_2 = 0u;
    uint8_t index_3 = 0u;
    if (obj8(g, OBJ_SUB_STATE) != 0x0Cu) {
        if (obj8(g, OBJ_SUB_STATE) != 8u) {
            check_far_off_screen(g);
            if (g->c) {
                if (obj8(g, OBJ_PARAM) == 2u) {
                    index_3 = second;
                } else {
                    set_obj8(g, OBJ_SUB_STATE, 2u);
                    index_2 = second;
                    if (obj8(g, OBJ_PARAM) != 2u) {
                        set_obj8(g, OBJ_STATE, 4u);
                        g->y = index_2;
                        return;
                    }
                    spiked_ball_explode(g);
                    index_3 = index_2;
                }
                set_obj8(g, 0x36u, 0x78u);
                set_obj8(g, OBJ_SUB_STATE, 0x0Cu);
                g->y = index_3;
                return;
            }
        }
        draw_on_screen(g);
    }
    move_brake_both_signed(g);
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: spiked_ball_bounce(g); break;
    case 2u: spiked_ball_roll(g); break;
    case 4u: spiked_ball_drop(g); break;
    case 6u: spiked_ball_roll_from_rest(g); break;
    case 8u: spiked_ball_held(g); break;
    case 0x0Au: spiked_ball_nothing(g); break;
    case 0x0Cu: spiked_ball_wait_to_return(g); break;
    default: break;
    }
    uint8_t index = 0u;
    if (obj8(g, OBJ_SUB_STATE) == 0x0Cu) {
        index = (uint8_t)g->y;
    } else {
        take_shot_hits(g);
        if (!g->z) {
            if (g->n) {
                set_obj8(g, OBJ_SUB_STATE, 0u);
                index_2 = (uint8_t)g->y;
                if (obj8(g, OBJ_PARAM) != 2u) {
                    set_obj8(g, OBJ_STATE, 4u);
                    g->y = index_2;
                    return;
                }
                spiked_ball_explode(g);
                index_3 = index_2;
                set_obj8(g, 0x36u, 0x78u);
                set_obj8(g, OBJ_SUB_STATE, 0x0Cu);
                g->y = index_3;
                return;
            }
            set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xF1u);
        }
        step_anim(g);
        hurt_player_on_touch(g);
        add_obj8(g, 0x36u, -1);
        if (obj8(g, 0x36u) != 0u) {
            index = (uint8_t)g->y;
        } else {
            set_ram8(g, 0x1CD90u, 0u);
            index = (uint8_t)g->y;
        }
    }
    g->y = index;
}

ROUTINE(spiked_ball_remove) {
    if (obj8(g, OBJ_SUB_STATE) == 0u) {
        spiked_ball_explode(g);
        set_a8(g, 6u);
        drop_random_item(g);
    }
    remove_object(g);
}

ROUTINE(spiked_ball_bounce) {
    collide_terrain(g);
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 3u) != 0u) {
        set_a8(g, 0x20u);
        start_shake_x(g);
        set_ram8(g, 0x1CD90u, 1u);
        set_obj8(g, 0x36u, 2u);
        if (obj8(g, OBJ_X_ACCEL) != 0u) {
            set_obj8(g, OBJ_X_ACCEL, obj8(g, OBJ_X_ACCEL) ^ 0xFFu);
        }
        set_obj16(g, OBJ_X_SPEED, obj16(g, OBJ_X_SPEED) ^ 0xFFFFu);
        spiked_ball_spawn_wall_dust(g);
        set_obj8(g, 0x35u, obj8(g, 0x35u) ^ 1u);
        start_anim(g, obj8(g, 0x35u) + 1u);
        return;
    }
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 4u) == 0u) {
        if ((int16_t)(obj16(g, OBJ_Y_SPEED) - 0xFC00u) < 0) {
            set_obj16(g, OBJ_Y_SPEED, 0xFC00u);
        }
        uint16_t value = 0u;
        if ((int16_t)(obj16(g, OBJ_X_SPEED) - 0x0280u) < 0) {
            value = obj16(g, OBJ_X_SPEED) - 0x0280u;
        } else {
            set_obj16(g, OBJ_X_SPEED, 0x0280u);
            value = 0x0280u;
        }
        g->a = value;
        return;
    }
    set_a8(g, 0x20u);
    start_shake_y(g);
    uint16_t value_2 = 0u;
    if ((obj16(g, OBJ_Y_SPEED) & 0x8000u) == 0u) {
        value_2 = obj16(g, OBJ_Y_SPEED);
    } else {
        value_2 = (obj16(g, OBJ_Y_SPEED) - 1u) ^ 0xFFFFu;
    }
    if (value_2 < 0x0080u) {
        set_obj8(g, OBJ_Y_ACCEL, 0u);
        set_obj8(g, OBJ_Y_SPEED, 0u);
        set_obj8(g, OBJ_Y_SPEED + 1u, 0u);
        set_obj8(g, OBJ_SUB_STATE, 2u);
        g->a = (high_byte(value_2) << 8) | 2u;
        return;
    }
    bool flag = false;
    if (((obj16(g, OBJ_Y_SPEED) ^ 0xFFFFu) & 0x8000u) == 0u) {
        flag = false;
    } else {
        flag = true;
    }
    set_obj16(g, OBJ_Y_SPEED, ((obj16(g, OBJ_Y_SPEED) ^ 0xFFFFu) >> 1) | ((flag ? 1u : 0u) << 15));
    spiked_ball_spawn_floor_rubble(g);
}

ROUTINE(spiked_ball_roll) {
    collide_terrain(g);
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 3u) != 0u) {
        set_a8(g, 0x20u);
        start_shake_x(g);
        set_ram8(g, 0x1CD90u, 1u);
        set_obj8(g, 0x36u, 2u);
        if (obj8(g, OBJ_X_ACCEL) != 0u) {
            set_obj8(g, OBJ_X_ACCEL, obj8(g, OBJ_X_ACCEL) ^ 0xFFu);
        }
        set_obj16(g, OBJ_X_SPEED, obj16(g, OBJ_X_SPEED) ^ 0xFFFFu);
        spiked_ball_spawn_wall_dust(g);
        set_obj8(g, 0x35u, obj8(g, 0x35u) ^ 1u);
        start_anim(g, obj8(g, 0x35u) + 1u);
        return;
    }
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 4u) == 0u) {
        set_obj8(g, OBJ_Y_ACCEL, 0x40u);
        set_obj8(g, OBJ_X_ACCEL, 0u);
        set_obj16(g, OBJ_Y_SPEED, 0xFF80u);
        set_obj8(g, OBJ_SUB_STATE, 0u);
        g->a = 0xFF80u;
        return;
    }
    uint8_t value = 0u;
    uint8_t value_2 = 0u;
    if ((obj16(g, OBJ_X_SPEED) & 0x8000u) != 0u) {
        if (((uint16_t)(obj16(g, OBJ_X_SPEED) + 0x0280u) & 0x8000u) == 0u) {
            value = high_byte((uint16_t)(obj16(g, OBJ_X_SPEED) + 0x0280u));
            value_2 = obj16(g, OBJ_X_SPEED) + 0x0280u;
        } else {
            set_obj16(g, OBJ_X_SPEED, 0xFD80u);
            set_obj8(g, OBJ_X_ACCEL, 0u);
            value = 0xFDu;
            value_2 = 0x80u;
        }
    } else if ((int16_t)(obj16(g, OBJ_X_SPEED) - 0x0280u) < 0) {
        value = high_byte((uint16_t)(obj16(g, OBJ_X_SPEED) - 0x0280u));
        value_2 = obj16(g, OBJ_X_SPEED) - 0x0280u;
    } else {
        set_obj16(g, OBJ_X_SPEED, 0x0280u);
        set_obj8(g, OBJ_X_ACCEL, 0u);
        value = 2u;
        value_2 = 0x80u;
    }
    g->a = (value << 8) | value_2;
}

ROUTINE(spiked_ball_drop) {
    collide_terrain(g);
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 4u) == 0u) {
        return;
    }
    if (obj8(g, OBJ_Y_ACCEL) == 0u) {
        set_a8(g, 0x20u);
        start_shake_y(g);
        set_obj16(g, OBJ_Y_SPEED, (obj16(g, OBJ_Y_SPEED) ^ 0xFFFFu) >> 1);
        set_obj8(g, OBJ_Y_ACCEL, 0x40u);
        spiked_ball_spawn_floor_rubble(g);
        return;
    }
    set_obj8(g, OBJ_Y_ACCEL, 0u);
    set_obj8(g, OBJ_Y_SPEED, 0u);
    set_obj8(g, OBJ_Y_SPEED + 1u, 0u);
    spiked_ball_read_slope(g);
    if (!g->z) {
        set_obj8(g, OBJ_SUB_STATE, 2u);
        return;
    }
    if ((obj8(g, OBJ_PARAM) & 0x80u) == 0u) {
        set_obj8(g, OBJ_SUB_STATE, 6u);
        return;
    }
    set_obj8(g, OBJ_SUB_STATE, 0x0Au);
}

ROUTINE(spiked_ball_roll_from_rest) {
    set_obj8(g, 0x35u, 0u);
    set_obj8(g, OBJ_X_ACCEL, 0x40u);
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj8(g, OBJ_SUB_STATE, 2u);
    start_anim(g, obj8(g, 0x35u) + 1u);
}

ROUTINE(spiked_ball_held) {
    if (near8(g, obj16(g, 0x3Eu)) == 0u || near8(g, obj16(g, 0x3Eu) + 0x3Eu) == 0u) {
        set_obj8(g, OBJ_STATE, 4u);
        set_obj8(g, OBJ_SUB_STATE, 4u);
        g->y = (uint8_t)g->y;
        return;
    }
    if (near8(g, obj16(g, 0x3Eu) + OBJ_STATE) == 4u || obj8(g, 0x3Bu) != 0u) {
        uint16_t index = 0u;
        if ((obj8(g, OBJ_PARAM) & 0x7Fu) == 0u) {
            spiked_ball_start_left(g);
            index = g->y;
        } else {
            if ((obj8(g, OBJ_PARAM) & 0x7Fu) != 1u) {
                set_obj8(g, OBJ_Y_ACCEL, 0x40u);
                set_obj8(g, OBJ_SUB_STATE, 4u);
                g->y = (uint8_t)g->y;
                return;
            }
            set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) ^ 0x40u);
            spiked_ball_start_right(g);
            index = g->y;
        }
        set_obj8(g, OBJ_SUB_STATE, 0u);
        g->y = (uint8_t)index;
        return;
    }
    g->y = (uint8_t)g->y;
}

ROUTINE(spiked_ball_nothing) {
    (void)g;
}

ROUTINE(spiked_ball_wait_to_return) {
    add_obj8(g, 0x36u, -1);
    if (obj8(g, 0x36u) == 0u) {
        spiked_ball_spawn_next(g);
        set_obj8(g, OBJ_STATE, 4u);
        set_obj8(g, OBJ_SUB_STATE, 4u);
    }
}

ROUTINE(spiked_ball_spawn_wall_dust) {
    find_effect_slot(g);
    uint16_t value = 0u;
    if (!g->z) {
        value = g->a;
    } else {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x21u);
        set_near8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
        set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
        set_near8(g, g->x + OBJ_Y_ACCEL, 3u);
        set_near8(g, g->x + OBJ_ATTR, obj8(g, OBJ_GROUP));
        uint16_t index = 0u;
        if (obj8(g, 0x35u) != 0u) {
            index = 0u;
        } else {
            index = 2u;
        }
        set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X) + rom16(g, SPIKED_BALL_SPAWN_WALL_DUST_DATA + (index & 3u)));
        set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y));
        set_near16(g, g->x + OBJ_Y_SPEED, 0x0080u);
        value = 0x0080u;
    }
    g->a = value;
}

ROUTINE(spiked_ball_spawn_floor_rubble) {
    set_ram8(g, 0u, 6u);
    set_ram8(g, 1u, 0x2Bu);
    set_a8(g, 4u);
    spawn_debris_piece(g);
    set_a8(g, 5u);
    spawn_debris_piece(g);
    set_a8(g, 6u);
    spawn_debris_piece(g);
}

ROUTINE(spiked_ball_read_slope) {
    set_obj8(g, OBJ_PROBE_Y, 0x12u);
    set_obj8(g, OBJ_PROBE_X, 0xF5u);
    probe_terrain_long(g);
    bool flag = false;
    uint8_t index = 0u;
    uint8_t value = 0u;
    if ((uint8_t)g->a != 1u && (uint8_t)g->a != 2u) {
        set_obj8(g, OBJ_PROBE_X, 0x11u);
        probe_terrain_long(g);
        if ((uint8_t)g->a != 3u && (uint8_t)g->a != 4u) {
            value = 0u;
            index = (uint8_t)g->y;
            flag = true;
        } else {
            start_anim(g, 2u);
            set_obj8(g, 0x35u, 1u);
            value = 0xC0u;
            index = (uint8_t)g->y;
            flag = false;
        }
    } else {
        start_anim(g, 1u);
        set_obj8(g, 0x35u, 0u);
        value = 0x40u;
        index = (uint8_t)g->y;
        flag = false;
    }
    set_obj8(g, OBJ_X_ACCEL, value);
    g->y = index;
    g->z = flag;
}

ROUTINE(spiked_ball_spawn_next) {
    uint16_t second = g->y;
    find_enemy_slot(g);
    uint16_t value = 0u;
    if (!g->z) {
        value = g->a;
    } else {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x1Bu);
        set_near8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
        set_ram8(g, 0x16u, obj8(g, OBJ_SPRITE_SET));
        set_near8(g, g->x + OBJ_PARAM, obj8(g, OBJ_PARAM));
        set_near8(g, g->x + OBJ_ATTR, obj8(g, OBJ_GROUP));
        set_near16(g, g->x + OBJ_X, obj16(g, 0x37u));
        set_near16(g, g->x + OBJ_Y, obj16(g, 0x39u));
        value = obj16(g, 0x39u);
    }
    g->a = value;
    g->y = (uint8_t)second;
}

ROUTINE(spiked_ball_explode) {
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
    spawn_explosion(g);
}
