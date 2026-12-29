#include "helpers.h"

ROUTINE(update_snow_rider) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: snow_rider_start(g); break;
    case 2u: snow_rider_run(g); break;
    case 4u: snow_rider_remove(g); break;
    case 6u: snow_rider_caught(g); break;
    case 8u: snow_rider_resume(g); break;
    case 0x0Au: snow_rider_stunned(g); break;
    default: break;
    }
}

ROUTINE(snow_rider_start) {
    init_object(g);
    set_obj8(g, OBJ_LAYER, 6u);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0u);
    set_obj8(g, 0x3Eu, 0x30u);
    object_face_player(g);
    set_obj8(g, OBJ_GROUP, obj8(g, OBJ_ATTR));
    set_obj8(g, 0x3Au, 0u);
    if (obj8(g, OBJ_PARAM) == 0x80u) {
        set_obj8(g, 0x3Au, obj8(g, OBJ_PARAM));
        set_obj8(g, OBJ_PARAM, 2u);
    }
    switch (obj8(g, OBJ_PARAM)) {
    case 0u: snow_rider_start_riding(g); break;
    case 2u: snow_rider_start_on_foot(g); break;
    default: break;
    }
    set_anim(g);
}

ROUTINE(snow_rider_start_riding) {
    set_obj8(g, 0x3Bu, 0u);
    set_obj8(g, 0x36u, 0x10u);
    uint16_t value = 0u;
    if ((obj8(g, OBJ_GROUP) & 0x40u) == 0u) {
        set_obj16(g, 0x38u, 0xFFF0u);
        value = 0xFD80u;
    } else {
        set_obj16(g, 0x38u, 0x0010u);
        value = 0x0280u;
    }
    set_obj16(g, OBJ_X_SPEED, value);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)SNOW_RIDER_START_RIDING_DATA);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    g->a = (high_byte((uint16_t)SNOW_RIDER_START_RIDING_DATA) << 8) | 0u;
}

ROUTINE(snow_rider_start_on_foot) {
    set_obj8(g, OBJ_Y_ACCEL, 0x40u);
    set_obj8(g, OBJ_X_ACCEL, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0x0560u);
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)SNOW_RIDER_START_ON_FOOT_DATA);
    if (obj8(g, 0x3Au) == 0u) {
        set_obj8(g, OBJ_SUB_STATE, 0x0Au);
        g->a = (high_byte((uint16_t)SNOW_RIDER_START_ON_FOOT_DATA) << 8) | 0x0Au;
        return;
    }
    set_obj8(g, OBJ_SUB_STATE, 6u);
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 1u);
    g->a = (high_byte((uint16_t)SNOW_RIDER_START_ON_FOOT_DATA) << 8) | 8u;
}

ROUTINE(snow_rider_caught) {
    if ((obj8(g, 0x33u) & 0x80u) == 0u) {
        add_obj8(g, OBJ_INVULNERABLE, -1);
        if (obj8(g, OBJ_INVULNERABLE) != 0u) {
            snow_rider_run(g);
            return;
        }
    }
    run_gravity_well_catch(g);
}

ROUTINE(snow_rider_resume) {
    set_obj8(g, OBJ_STATE, 2u);
    snow_rider_run(g);
}

ROUTINE(snow_rider_stunned) {
    run_enemy_stun(g);
}

ROUTINE(snow_rider_run) {
    uint16_t second = g->y;
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | obj8(g, OBJ_GROUP));
    draw_on_screen(g);
    check_far_off_screen(g);
    uint8_t index = 0u;
    uint8_t index_2 = 0u;
    if (g->c) {
        if (obj8(g, OBJ_PARAM) == 0u) {
            snow_rider_check_player_near(g);
            if (!g->z) {
                switch (obj8(g, OBJ_SUB_STATE)) {
                case 0u: snow_rider_ride(g); break;
                case 2u: snow_rider_turn_wait(g); break;
                case 4u: snow_rider_turn_speed_up(g); break;
                case 6u: snow_rider_leap_rise(g); break;
                case 8u: snow_rider_leap_fall(g); break;
                case 0x0Au: snow_rider_land(g); break;
                case 0x0Cu: snow_rider_aim(g); break;
                case 0x0Eu: snow_rider_throw(g); break;
                default: break;
                }
                if (obj8(g, OBJ_SUB_STATE) == 6u) {
                    index = (uint8_t)g->y;
                } else {
                    take_shot_hits(g);
                    if (g->z) {
                        index = (uint8_t)g->y;
                    } else {
                        if (g->n) {
                            set_obj8(g, OBJ_SUB_STATE, 0u);
                            index_2 = (uint8_t)g->y;
                            set_obj8(g, OBJ_STATE, 4u);
                            g->y = index_2;
                            return;
                        }
                        set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xF1u);
                        index = (uint8_t)g->y;
                    }
                }
                g->y = index;
                step_anim(g);
                hurt_player_on_touch(g);
                return;
            }
        }
        set_obj8(g, OBJ_SUB_STATE, 2u);
        index_2 = second;
        set_obj8(g, OBJ_STATE, 4u);
        g->y = index_2;
        return;
    }
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: snow_rider_ride(g); break;
    case 2u: snow_rider_turn_wait(g); break;
    case 4u: snow_rider_turn_speed_up(g); break;
    case 6u: snow_rider_leap_rise(g); break;
    case 8u: snow_rider_leap_fall(g); break;
    case 0x0Au: snow_rider_land(g); break;
    case 0x0Cu: snow_rider_aim(g); break;
    case 0x0Eu: snow_rider_throw(g); break;
    default: break;
    }
    if (obj8(g, OBJ_SUB_STATE) == 6u) {
        index = (uint8_t)g->y;
    } else {
        take_shot_hits(g);
        if (g->z) {
            index = (uint8_t)g->y;
        } else {
            if (g->n) {
                set_obj8(g, OBJ_SUB_STATE, 0u);
                index_2 = (uint8_t)g->y;
                set_obj8(g, OBJ_STATE, 4u);
                g->y = index_2;
                return;
            }
            set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xF1u);
            index = (uint8_t)g->y;
        }
    }
    g->y = index;
    step_anim(g);
    hurt_player_on_touch(g);
}

ROUTINE(snow_rider_remove) {
    if (obj8(g, OBJ_SUB_STATE) == 0u) {
        snow_rider_pick_debris(g);
        set_ram8(g, 0u, 2u);
        set_ram8(g, 1u, 0x2Bu);
        set_a8(g, obj8(g, 0x35u));
        spawn_debris_piece(g);
        set_a8(g, obj8(g, 0x36u));
        spawn_debris_piece(g);
        set_a8(g, obj8(g, 0x37u));
        spawn_debris_piece(g);
        set_a8(g, obj8(g, 0x3Eu));
        spawn_debris_piece(g);
        spawn_explosion(g);
        set_a8(g, 0u);
        drop_random_item(g);
        if (obj8(g, OBJ_PARAM) == 0u) {
            set_obj8(g, OBJ_PARAM, 0x80u);
            set_obj8(g, OBJ_STATE, 0u);
            return;
        }
    }
    remove_and_respawn(g);
}

ROUTINE(snow_rider_ride) {
    move_object_x(g);
    snow_rider_lob_ice_on_timer(g);
    snow_rider_smoke_on_timer(g);
    set_a8(g, 0x0Au);
    snow_rider_probe_ahead(g);
    uint8_t index = 0u;
    uint8_t index_2 = 0u;
    if (!g->z) {
        index = (uint8_t)g->y;
    } else {
        set_a8(g, 0x12u);
        snow_rider_probe_ahead(g);
        if (!g->z) {
            index_2 = (uint8_t)g->y;
            g->y = index_2;
            return;
        }
        index = (uint8_t)g->y;
    }
    set_obj8(g, OBJ_SUB_STATE, 2u);
    set_obj8(g, 0x35u, 0x80u);
    index_2 = index;
    g->y = index_2;
}

ROUTINE(snow_rider_turn_wait) {
    snow_rider_lob_ice_on_timer(g);
    add_obj8(g, 0x35u, -1);
    if ((obj8(g, 0x35u) & 0x80u) != 0u) {
        set_obj16(g, 0x38u, 0u - obj16(g, 0x38u));
        set_obj16(g, OBJ_X_SPEED, 0u);
        set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) ^ 0x40u);
        set_obj8(g, OBJ_GROUP, obj8(g, OBJ_ATTR));
        set_obj8(g, OBJ_SUB_STATE, 4u);
    }
}

ROUTINE(snow_rider_turn_speed_up) {
    move_object_x(g);
    snow_rider_lob_ice_on_timer(g);
    snow_rider_smoke_on_timer(g);
    uint16_t value = 0u;
    if ((obj16(g, OBJ_X_SPEED) & 0x8000u) == 0u) {
        value = obj16(g, OBJ_X_SPEED);
    } else {
        value = 0u - obj16(g, OBJ_X_SPEED);
    }
    if ((int16_t)(value - 0x0280u) < 0) {
        set_obj16(g, OBJ_X_SPEED, obj16(g, OBJ_X_SPEED) + obj16(g, 0x38u));
        return;
    }
    set_obj8(g, OBJ_SUB_STATE, 0u);
}

ROUTINE(snow_rider_leap_rise) {
    move_brake_both_signed(g);
    if ((obj16(g, OBJ_Y_SPEED) & 0x8000u) != 0u) {
        set_obj8(g, OBJ_SUB_STATE, 8u);
    }
}

ROUTINE(snow_rider_leap_fall) {
    move_brake_both_signed(g);
    collide_terrain(g);
    uint8_t index = 0u;
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 4u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0u);
        start_anim(g, 9u);
        set_obj8(g, OBJ_SUB_STATE, 0x0Au);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(snow_rider_land) {
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        start_anim(g, 0x0Au);
        set_obj8(g, 0x35u, 0x3Cu);
        set_obj8(g, OBJ_SUB_STATE, 0x0Cu);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(snow_rider_aim) {
    uint16_t second = g->y;
    object_face_player(g);
    set_obj8(g, OBJ_GROUP, obj8(g, OBJ_ATTR));
    add_obj8(g, 0x35u, -1);
    uint8_t index = 0u;
    if ((obj8(g, 0x35u) & 0x80u) == 0u) {
        index = second;
    } else {
        start_anim(g, 0x0Bu);
        set_obj8(g, OBJ_SUB_STATE, 0x0Eu);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(snow_rider_throw) {
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        if (obj8(g, OBJ_FRAME_FLAGS) == 1u) {
            snow_rider_spawn_snow_blast(g);
        }
        return;
    }
    set_obj8(g, 0x35u, 0x3Cu);
    start_anim(g, 0x0Au);
    set_obj8(g, OBJ_SUB_STATE, 0x0Cu);
}

ROUTINE(snow_rider_pick_debris) {
    if (obj8(g, OBJ_PARAM) != 0u) {
        set_obj8(g, 0x35u, 0x0Du);
        set_obj8(g, 0x36u, 0x0Eu);
        set_obj8(g, 0x37u, 0x0Fu);
        set_obj8(g, 0x3Eu, 0x10u);
        return;
    }
    set_obj8(g, 0x35u, 4u);
    set_obj8(g, 0x36u, 5u);
    set_obj8(g, 0x37u, 6u);
    set_obj8(g, 0x3Eu, 7u);
}

ROUTINE(snow_rider_check_player_near) {
    uint16_t value = 0u;
    if (((uint16_t)(ram16(g, WRAM_PLAYER_X) - obj16(g, OBJ_X)) & 0x8000u) == 0u) {
        value = ram16(g, WRAM_PLAYER_X) - obj16(g, OBJ_X);
    } else {
        value = 0u - (ram16(g, WRAM_PLAYER_X) - obj16(g, OBJ_X));
    }
    uint16_t value_3 = 0u;
    if ((int16_t)(value - 0x0150u) >= 0) {
        value_3 = value;
    } else {
        uint16_t value_2 = 0u;
        if (((uint16_t)(ram16(g, WRAM_PLAYER_Y) - obj16(g, OBJ_Y)) & 0x8000u) == 0u) {
            value_2 = ram16(g, WRAM_PLAYER_Y) - obj16(g, OBJ_Y);
        } else {
            value_2 = 0u - (ram16(g, WRAM_PLAYER_Y) - obj16(g, OBJ_Y));
        }
        if ((int16_t)(value_2 - 0x0150u) < 0) {
            g->a = (high_byte(value_2) << 8) | 1u;
            g->z = false;
            return;
        }
        value_3 = value_2;
    }
    g->a = (high_byte(value_3) << 8) | 0u;
    g->z = true;
}

ROUTINE(snow_rider_lob_ice_on_timer) {
    uint16_t second = g->y;
    add_obj8(g, 0x3Eu, -1);
    uint8_t index = 0u;
    if (obj8(g, 0x3Eu) != 0u) {
        index = (uint8_t)g->y;
    } else {
        find_enemy_shot_slot(g);
        if (g->z) {
            set_near8(g, g->x + OBJ_PARAM, 0u);
            snow_rider_set_up_shot(g);
        }
        set_obj8(g, 0x3Eu, 0x30u);
        index = second;
    }
    g->y = index;
}

ROUTINE(snow_rider_spawn_snow_blast) {
    uint16_t second = g->y;
    find_enemy_shot_slot(g);
    if (g->z) {
        set_near8(g, g->x + OBJ_PARAM, 2u);
        snow_rider_set_up_shot(g);
    }
    g->y = (uint8_t)second;
}

ROUTINE(snow_rider_set_up_shot) {
    set_near8(g, g->x + OBJ_TYPE, 1u);
    set_near8(g, g->x, near8(g, g->x) + 1u);
    set_near8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
    set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
    set_near8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR));
    set_near8(g, g->x + OBJ_STATE, 0u);
    set_near8(g, g->x + OBJ_SUB_STATE, 0u);
    set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X));
    set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y));
    set_near16(g, g->x + 0x3Cu, g->dp);
    g->y = (uint8_t)g->y;
}

ROUTINE(snow_rider_smoke_on_timer) {
    add_obj8(g, 0x36u, -1);
    uint8_t index = 0u;
    if (obj8(g, 0x36u) != 0u) {
        index = (uint8_t)g->y;
    } else {
        snow_rider_spawn_smoke(g);
        set_obj8(g, 0x36u, 0x10u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(snow_rider_spawn_smoke) {
    set_ram16(g, 0u, 0x001Cu);
    set_ram16(g, 2u, 0x0010u);
    set_ram16(g, 4u, 0u);
    set_ram16(g, 6u, 0x00C0u);
    spawn_moving_smoke(g);
}

ROUTINE(snow_rider_probe_ahead) {
    set_obj8(g, OBJ_PROBE_Y, (uint8_t)g->a);
    set_obj8(g, OBJ_PROBE_X, 0xE0u);
    if ((obj8(g, OBJ_ATTR) & 0x40u) != 0u) {
        set_obj8(g, OBJ_PROBE_X, 0x10u);
    }
    probe_terrain_long(g);
    g->z = ((uint8_t)g->a & 3u) == 0u;
}
