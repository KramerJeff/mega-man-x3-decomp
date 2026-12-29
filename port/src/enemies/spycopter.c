#include "helpers.h"

ROUTINE(update_spycopter) {
    g->y = (uint8_t)g->y;
    switch (obj8(g, OBJ_STATE)) {
    case 0u: spycopter_start(g); break;
    case 2u: spycopter_run(g); break;
    case 4u: spycopter_remove(g); break;
    case 6u: spycopter_caught(g); break;
    case 8u: spycopter_resume(g); break;
    case 0x0Au: spycopter_stunned(g); break;
    default: break;
    }
}

ROUTINE(spycopter_start) {
    init_object(g);
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj8(g, 0x35u, 0u);
    set_obj8(g, 0x37u, 0u);
    set_obj8(g, 0x38u, 0u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 1u);
    set_obj8(g, 0x39u, 8u);
    object_face_player(g);
    set_obj8(g, OBJ_GROUP, obj8(g, OBJ_ATTR));
    start_anim(g, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0x00D0u);
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, 0x3Au, obj16(g, OBJ_Y));
    set_obj16(g, OBJ_HITBOX, (uint16_t)SPYCOPTER_START_DATA);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
    spycopter_spawn_ring(g);
}

ROUTINE(spycopter_caught) {
    if ((obj8(g, 0x33u) & 0x80u) == 0u) {
        add_obj8(g, OBJ_INVULNERABLE, -1);
        if (obj8(g, OBJ_INVULNERABLE) != 0u) {
            spycopter_run(g);
            return;
        }
    }
    run_gravity_well_catch(g);
}

ROUTINE(spycopter_resume) {
    set_obj8(g, OBJ_STATE, 2u);
    spycopter_run(g);
}

ROUTINE(spycopter_stunned) {
    spycopter_place_ring(g);
    run_enemy_stun(g);
}

ROUTINE(spycopter_run) {
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | obj8(g, OBJ_GROUP));
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: spycopter_hover(g); break;
    case 2u: spycopter_swoop(g); break;
    case 4u: spycopter_fall(g); break;
    case 6u: spycopter_chase(g); break;
    default: break;
    }
    spycopter_fire_jets(g);
    step_anim(g);
    take_shot_hits(g);
    if (!g->z) {
        if (g->n) {
            set_obj8(g, OBJ_STATE, 4u);
            set_obj8(g, OBJ_SUB_STATE, 0u);
            return;
        }
        set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xF1u);
    }
    hurt_player_on_touch(g);
    draw_on_screen(g);
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        set_obj8(g, OBJ_STATE, 4u);
        set_obj8(g, OBJ_SUB_STATE, 4u);
    }
}

ROUTINE(spycopter_hover) {
    uint16_t second = g->y;
    move_object(g);
    spycopter_check_hover_range(g);
    uint8_t index_2 = 0u;
    if (!g->c) {
        index_2 = second;
    } else {
        uint8_t index = 0u;
        if ((obj16(g, OBJ_Y_SPEED) & 0x8000u) != 0u) {
            index = second;
        } else {
            g->y = 0x0040u;
            check_player_near_x(g);
            if (g->c) {
                index = 0x40u;
            } else {
                uint8_t value = 0u;
                if (((uint16_t)(obj16(g, OBJ_X) - ram16(g, WRAM_PLAYER_X)) & 0x8000u) == 0u) {
                    add_obj8(g, OBJ_STEP, 1);
                    value = 0x18u;
                } else {
                    value = 8u;
                }
                set_obj8(g, 0x36u, value);
                set_obj8(g, 0x37u, 6u);
                set_obj8(g, OBJ_SUB_STATE, 2u);
                index = 0x40u;
            }
        }
        set_obj16(g, OBJ_Y_SPEED, 0u - obj16(g, OBJ_Y_SPEED));
        index_2 = index;
    }
    spycopter_place_ring(g);
    g->y = index_2;
    spycopter_check_ring_lost(g);
}

ROUTINE(spycopter_swoop) {
    if (obj8(g, 0x35u) != 0u) {
        if (obj8(g, 0x35u) == 3u) {
            spycopter_move_slowing(g);
            if ((int16_t)(obj16(g, OBJ_Y_SPEED) - 0x01D0u) >= 0) {
                set_obj8(g, 0x36u, 0u);
                set_obj8(g, 0x37u, 6u);
                set_obj8(g, 0x35u, 0u);
            }
        } else if (obj8(g, 0x35u) == 2u) {
            if (obj8(g, 0x38u) != 0u) {
                add_obj8(g, 0x38u, -1);
            } else {
                add_obj8(g, 0x35u, 1);
            }
        } else {
            spycopter_move_slowing(g);
            if ((obj8(g, OBJ_Y_SPEED + 1u) & 0x80u) == 0u) {
                add_obj8(g, 0x35u, 1);
            }
        }
    } else {
        move_object(g);
        set_obj16(g, OBJ_X_SPEED, rom16(g, CIRCLE_X_SPEEDS + (uint8_t)(obj8(g, 0x36u) << 2)));
        set_obj16(g, OBJ_Y_SPEED, rom16(g, CIRCLE_Y_SPEEDS + (uint8_t)(obj8(g, 0x36u) << 2)));
        if (obj8(g, 0x37u) != 0u) {
            add_obj8(g, 0x37u, -1);
        } else {
            if (obj8(g, OBJ_STEP) != 0u) {
                uint8_t value = obj8(g, 0x36u);
                if (value == 0u) {
                    set_obj8(g, 0x36u, 0x1Fu);
                } else {
                    add_obj8(g, 0x36u, -1);
                    if (value == 0x10u) {
                        add_obj8(g, OBJ_STEP, -1);
                        set_obj8(g, 0x38u, 0x28u);
                        add_obj8(g, 0x35u, 1);
                    }
                }
                set_obj8(g, 0x37u, 6u);
                spycopter_place_ring(g);
                spycopter_check_ring_lost(g);
                return;
            }
            uint8_t value_2 = obj8(g, 0x36u);
            add_obj8(g, 0x36u, 1);
            if (value_2 != 0x10u) {
                set_obj8(g, 0x37u, 6u);
                spycopter_place_ring(g);
                spycopter_check_ring_lost(g);
                return;
            }
            add_obj8(g, OBJ_STEP, 1);
            set_obj8(g, 0x38u, 0x28u);
            add_obj8(g, 0x35u, 1);
            set_obj8(g, 0x37u, 6u);
        }
    }
    spycopter_place_ring(g);
    spycopter_check_ring_lost(g);
}

ROUTINE(spycopter_fall) {
    spycopter_move_falling(g);
    collide_terrain(g);
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 4u) != 0u) {
        set_obj16(g, OBJ_X_SPEED, 0x0020u);
        if (((uint16_t)(obj16(g, OBJ_X) - ram16(g, WRAM_PLAYER_X)) & 0x8000u) == 0u) {
            set_obj16(g, OBJ_X_SPEED, 0xFFE0u);
        }
        set_obj8(g, OBJ_Y_SPEED, 0u);
        set_obj8(g, OBJ_Y_SPEED + 1u, 0u);
        set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0u);
        set_obj8(g, OBJ_SUB_STATE, 6u);
    } else {
        if (obj8(g, 0x36u) != 0u) {
            set_obj8(g, OBJ_STATE, 4u);
            set_obj8(g, OBJ_SUB_STATE, 2u);
            return;
        }
        set_obj8(g, OBJ_FLOOR_SNAP_OFF, 1u);
    }
}

ROUTINE(spycopter_chase) {
    uint16_t second_2 = g->y;
    uint8_t index = 0u;
    if ((obj8(g, 0x35u) & 0x80u) == 0u) {
        if (obj8(g, 0x35u) != 0u) {
            add_obj8(g, 0x35u, -1);
        }
        spycopter_check_time_out(g);
        if (!g->c) {
            spycopter_check_strayed(g);
            if (!g->c) {
                spycopter_gain_speed(g);
                spycopter_move_falling(g);
                collide_terrain(g);
                uint16_t second = g->y;
                if ((obj8(g, OBJ_TERRAIN_TOUCH) & 4u) != 0u) {
                    spycopter_turn_at_wall(g);
                    set_obj8(g, OBJ_Y_SPEED, 0u);
                    set_obj8(g, OBJ_Y_SPEED + 1u, 0u);
                    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0u);
                    index = second;
                } else {
                    spycopter_turn_at_wall(g);
                    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 1u);
                    index = second;
                }
                g->y = index;
                return;
            }
        }
    }
    set_obj8(g, OBJ_STATE, 4u);
    set_obj8(g, OBJ_SUB_STATE, 2u);
    index = second_2;
    g->y = index;
}

ROUTINE(spycopter_remove) {
    if (obj8(g, OBJ_SUB_STATE) == 4u) {
        remove_and_respawn(g);
    } else {
        if (obj8(g, OBJ_SUB_STATE) != 2u) {
            set_ram8(g, 0u, 2u);
            set_ram8(g, 1u, 0x2Bu);
            set_a8(g, 8u);
            spawn_debris_piece(g);
            set_a8(g, 8u);
            spawn_debris_piece(g);
            set_a8(g, 9u);
            spawn_debris_piece(g);
            set_a8(g, 9u);
            spawn_debris_piece(g);
        }
        set_obj8(g, OBJ_SUB_STATE, 4u);
        spawn_explosion(g);
    }
}

ROUTINE(spycopter_move_slowing) {
    set_obj8(g, OBJ_Y_ACCEL, 0x10u);
    set_obj8(g, OBJ_X_ACCEL, 0u);
    move_speed_y_brake_x(g);
}

ROUTINE(spycopter_move_falling) {
    set_obj8(g, OBJ_Y_ACCEL, 0u);
    set_obj8(g, OBJ_X_ACCEL, 0u);
    set_obj8(g, 0x36u, 1u);
    collide_terrain(g);
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 4u) == 0u) {
        set_obj8(g, OBJ_Y_ACCEL, 0x40u);
        set_obj8(g, 0x36u, 0u);
    }
    move_brake_both(g);
}

ROUTINE(spycopter_fire_jets) {
    if (obj8(g, 0x39u) != 0u) {
        add_obj8(g, 0x39u, -1);
    } else {
        spycopter_spawn_short_jets(g);
        play_sound_here(g, 0x13u);
        set_obj8(g, 0x39u, 0x17u);
    }
}

ROUTINE(spycopter_place_ring) {
    set_near16(g, obj16(g, 0x3Cu) + OBJ_Y, obj16(g, OBJ_Y));
    set_near16(g, obj16(g, 0x3Cu) + OBJ_X, obj16(g, OBJ_X));
}

ROUTINE(spycopter_gain_speed) {
    uint16_t value = 0u;
    if ((obj16(g, OBJ_X_SPEED) & 0x8000u) != 0u) {
        if ((uint16_t)(obj16(g, OBJ_X_SPEED) - 0x0020u) >= 0xFE00u) {
            value = obj16(g, OBJ_X_SPEED) - 0x0020u;
        } else {
            value = 0xFE00u;
        }
    } else if ((uint16_t)(obj16(g, OBJ_X_SPEED) + 0x0020u) < 0x0200u) {
        value = obj16(g, OBJ_X_SPEED) + 0x0020u;
    } else {
        value = 0x0200u;
    }
    set_obj16(g, OBJ_X_SPEED, value);
}

ROUTINE(spycopter_turn_at_wall) {
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 3u) != 0u) {
        if (obj8(g, 0x35u) == 0u) {
            set_obj8(g, 0x35u, 4u);
            set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) ^ 0x40u);
            set_obj8(g, OBJ_GROUP, obj8(g, OBJ_ATTR));
            set_obj16(g, OBJ_X_SPEED, 0u - obj16(g, OBJ_X_SPEED));
        } else {
            set_obj8(g, 0x35u, obj8(g, 0x35u) | 0x80u);
        }
    }
}

ROUTINE(spycopter_check_ring_lost) {
    if (near8(g, obj16(g, 0x3Cu) + OBJ_STATE) == 4u) {
        set_obj8(g, OBJ_SUB_STATE, near8(g, obj16(g, 0x3Cu) + OBJ_STATE));
        add_obj8(g, OBJ_DAMAGE, 1);
        object_face_player(g);
        set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) ^ 0x40u);
        set_obj8(g, OBJ_GROUP, obj8(g, OBJ_ATTR));
        set_obj8(g, OBJ_X_SPEED, 0u);
        set_obj8(g, 0x35u, 0u);
        set_obj8(g, 0x36u, 0u);
        spycopter_spawn_lasting_jets(g);
        set_obj8(g, 0x38u, 0x50u);
        play_sound_here(g, 0x13u);
        start_anim(g, 2u);
    }
}

ROUTINE(spycopter_check_time_out) {
    add_obj8(g, 0x38u, -1);
    if (obj8(g, 0x38u) == 0u) {
        g->c = true;
        return;
    }
    g->c = false;
}

ROUTINE(spycopter_check_strayed) {
    if ((uint16_t)((obj16(g, 0x3Au) - obj16(g, OBJ_Y)) + 0x0080u) >= 0x0100u) {
        g->c = true;
        return;
    }
    g->c = false;
}

ROUTINE(spycopter_check_hover_range) {
    if ((uint16_t)((obj16(g, 0x3Au) - obj16(g, OBJ_Y)) + 0x0030u) >= 0x0060u) {
        g->c = true;
        return;
    }
    g->c = false;
}

ROUTINE(spycopter_spawn_ring) {
    find_enemy_shot_slot(g);
    if (g->z) {
        set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y));
        set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X));
        set_near16(g, g->x + 0x3Eu, g->dp);
        set_obj16(g, 0x3Cu, g->x);
        set_near8(g, g->x + OBJ_TYPE, 3u);
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_STATE, 0u);
        set_near8(g, g->x + OBJ_SUB_STATE, 0u);
        set_near8(g, g->x + OBJ_STEP, 0u);
        set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
        set_near8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR));
        set_near8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
    }
}

ROUTINE(spycopter_spawn_short_jets) {
    set_ram8(g, 0u, 0u);
    spycopter_spawn_jet(g);
    set_ram8(g, 0u, 1u);
    spycopter_spawn_jet(g);
}

ROUTINE(spycopter_spawn_lasting_jets) {
    set_ram8(g, 0u, 0x80u);
    spycopter_spawn_jet(g);
    set_ram8(g, 0u, 0x81u);
    spycopter_spawn_jet(g);
}

ROUTINE(spycopter_spawn_jet) {
    find_enemy_shot_slot(g);
    uint8_t value = 0u;
    uint8_t value_2 = 0u;
    if (!g->z) {
        value = high_byte(g->a);
        value_2 = (uint8_t)g->a;
    } else {
        set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y));
        set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X));
        set_near16(g, g->x + 0x3Eu, g->dp);
        set_near8(g, g->x + OBJ_TYPE, 4u);
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_PARAM, ram8(g, 0u));
        set_near8(g, g->x + OBJ_STATE, 0u);
        set_near8(g, g->x + OBJ_SUB_STATE, 0u);
        set_near8(g, g->x + OBJ_STEP, 0u);
        set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
        set_near8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
        set_near8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR));
        if ((ram8(g, 0u) & 1u) != 0u) {
            value = high_byte(g->dp);
            value_2 = ram8(g, 0u);
        } else {
            set_near8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR) ^ 0x40u);
            value = high_byte(g->dp);
            value_2 = near8(g, g->x + OBJ_ATTR);
        }
    }
    g->a = (value << 8) | value_2;
}
