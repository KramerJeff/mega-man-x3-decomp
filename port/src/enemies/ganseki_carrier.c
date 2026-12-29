#include "helpers.h"

ROUTINE(update_ganseki_carrier) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: ganseki_carrier_start(g); break;
    case 2u: ganseki_carrier_run(g); break;
    case 4u: ganseki_carrier_remove(g); break;
    case 6u: ganseki_carrier_caught(g); break;
    case 8u: ganseki_carrier_resume(g); break;
    case 0x0Au: ganseki_carrier_stunned(g); break;
    default: break;
    }
}

ROUTINE(ganseki_carrier_start) {
    init_object(g);
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_STEP, 0u);
    object_face_player(g);
    set_obj8(g, OBJ_GROUP, obj8(g, OBJ_ATTR));
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 1u);
    set_obj8(g, 0x37u, 0x80u);
    switch ((uint8_t)(obj8(g, OBJ_PARAM) << 1)) {
    case 0u: ganseki_carrier_start_with_spiked_ball(g); break;
    case 2u: ganseki_carrier_start_with_boulder(g); break;
    case 4u: ganseki_carrier_start_on_ground(g); break;
    case 6u: ganseki_carrier_start_empty(g); break;
    case 8u: ganseki_carrier_start_supply_dive(g); break;
    default: break;
    }
    if (obj8(g, OBJ_PARAM) != 4u) {
        set_obj8(g, OBJ_X_ACCEL, 0u);
        set_obj8(g, OBJ_Y_ACCEL, 0u);
        set_obj16(g, 0x35u, obj16(g, OBJ_X));
    }
    set_obj16(g, OBJ_HITBOX, (uint16_t)GANSEKI_CARRIER_START_DATA);
}

ROUTINE(ganseki_carrier_start_with_spiked_ball) {
    g->y = 0x0082u;
    ganseki_carrier_spawn_spiked_ball(g);
    if (!g->z) {
        ganseki_carrier_start_empty(g);
        return;
    }
    ganseki_carrier_spawn_rotor(g);
    g->y = 8u;
    ganseki_carrier_spawn_claw(g);
    ganseki_carrier_set_patrol_speed(g);
    start_anim(g, 0u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
}

ROUTINE(ganseki_carrier_start_with_boulder) {
    ganseki_carrier_spawn_boulder(g);
    if (!g->z) {
        ganseki_carrier_start_empty(g);
        return;
    }
    ganseki_carrier_spawn_rotor(g);
    g->y = 9u;
    ganseki_carrier_spawn_claw(g);
    ganseki_carrier_set_patrol_speed(g);
    start_anim(g, 1u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
}

ROUTINE(ganseki_carrier_start_on_ground) {
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0u);
    g->y = 0x000Cu;
    ganseki_carrier_spawn_claw(g);
    start_anim(g, 4u);
    set_obj8(g, 0x34u, 1u);
    set_obj8(g, OBJ_SUB_STATE, 4u);
}

ROUTINE(ganseki_carrier_start_empty) {
    ganseki_carrier_set_patrol_speed(g);
    ganseki_carrier_spawn_rotor(g);
    start_anim(g, 4u);
    set_obj8(g, OBJ_SUB_STATE, 2u);
}

ROUTINE(ganseki_carrier_start_supply_dive) {
    uint16_t value = 0u;
    if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
        set_obj16(g, OBJ_Y_ACCEL, obj16(g, OBJ_X));
        add_obj16(g, OBJ_X, 50);
        value = 0xFF00u;
    } else {
        set_obj16(g, OBJ_Y_ACCEL, obj16(g, OBJ_X));
        add_obj16(g, OBJ_X, -50);
        value = 0x0100u;
    }
    set_obj16(g, OBJ_X_SPEED, value);
    set_obj16(g, OBJ_Y_SPEED, 0xFD00u);
    set_obj16(g, 0x35u, obj16(g, OBJ_Y));
    add_obj16(g, OBJ_Y, -144);
    set_obj16(g, 0x3Eu, 0u);
    ganseki_carrier_set_dive_x_speed(g);
    start_anim(g, 0u);
    set_obj8(g, OBJ_SUB_STATE, 0x0Eu);
}

ROUTINE(ganseki_carrier_caught) {
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | obj8(g, OBJ_GROUP));
    if ((obj8(g, 0x33u) & 0x80u) == 0u) {
        add_obj8(g, OBJ_INVULNERABLE, -1);
        if (obj8(g, OBJ_INVULNERABLE) != 0u) {
            ganseki_carrier_run(g);
            return;
        }
    }
    check_far_off_screen(g);
    if (!g->c) {
        set_obj8(g, OBJ_VISIBLE, 1u);
    }
    run_gravity_well_catch(g);
    ganseki_carrier_move_claw(g);
}

ROUTINE(ganseki_carrier_resume) {
    set_obj8(g, OBJ_STATE, 2u);
    ganseki_carrier_run(g);
}

ROUTINE(ganseki_carrier_stunned) {
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | obj8(g, OBJ_GROUP));
    ganseki_carrier_move_claw(g);
    run_enemy_stun(g);
}

ROUTINE(ganseki_carrier_run) {
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | obj8(g, OBJ_GROUP));
    draw_on_screen(g);
    if (obj8(g, OBJ_SUB_STATE) != 0x0Eu && obj8(g, OBJ_VISIBLE) == 0u) {
        set_obj8(g, OBJ_STATE, 4u);
        set_obj8(g, OBJ_SUB_STATE, 4u);
        return;
    }
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: ganseki_carrier_patrol_with_cargo(g); break;
    case 2u: ganseki_carrier_patrol_empty(g); break;
    case 4u: ganseki_carrier_stand(g); break;
    case 6u: ganseki_carrier_let_go_of_rotor(g); break;
    case 8u: ganseki_carrier_wait_to_fall(g); break;
    case 0x0Au: ganseki_carrier_fall(g); break;
    case 0x0Cu: ganseki_carrier_fire_in_flight(g); break;
    case 0x0Eu: ganseki_carrier_supply(g); break;
    default: break;
    }
    uint8_t index = 0u;
    if (obj8(g, OBJ_STATE) == 4u) {
        index = (uint8_t)g->y;
    } else {
        take_shot_hits(g);
        if (g->n) {
            set_obj8(g, OBJ_STATE, 4u);
            set_obj8(g, OBJ_SUB_STATE, 0u);
            return;
        }
        if (!g->z) {
            set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xF1u);
        }
        ganseki_carrier_move_claw(g);
        hurt_player_on_touch(g);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(ganseki_carrier_remove) {
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | obj8(g, OBJ_GROUP));
    set_obj8(g, 0x3Eu, 0u);
    set_obj8(g, 0x3Fu, 0u);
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
        spawn_explosion(g);
        uint8_t value = 0u;
        if (rom8(g, DROP_GROUP_OVERRIDES + ram8(g, WRAM_HIT_SHOT_TYPE)) == 0u) {
            value = 4u;
        } else if ((uint8_t)(rom8(g, DROP_GROUP_OVERRIDES + ram8(g, WRAM_HIT_SHOT_TYPE)) - 1u) == 0u) {
            value = 7u;
        } else {
            value = 8u;
        }
        set_a8(g, value);
        drop_random_item(g);
    }
    if (obj8(g, OBJ_PARAM) == 4u) {
        remove_object(g);
        return;
    }
    remove_and_respawn(g);
}

ROUTINE(ganseki_carrier_patrol_with_cargo) {
    move_object(g);
    ganseki_carrier_move_cargo(g);
    ganseki_carrier_check_cargo_gone(g);
    if (g->z) {
        ganseki_carrier_check_wall_ahead(g);
        if (g->z) {
            ganseki_carrier_check_patrol_end(g);
            if (g->z) {
                if (obj8(g, OBJ_PARAM) != 0u) {
                    ganseki_carrier_check_player_below(g);
                    if (!g->z) {
                        set_near8(g, obj16(g, 0x39u) + 0x3Bu, 1u);
                        set_near8(g, obj16(g, 0x3Cu) + 0x35u, 1u);
                        ganseki_carrier_set_open_claw_anim(g);
                        set_obj8(g, OBJ_SUB_STATE, 6u);
                        return;
                    }
                }
                ganseki_carrier_check_player_in_front(g);
                if (g->z) {
                    return;
                }
                set_obj8(g, OBJ_STEP, obj8(g, OBJ_SUB_STATE));
                set_obj8(g, OBJ_SUB_STATE, 0x0Cu);
                ganseki_carrier_spawn_missile(g);
                ganseki_carrier_set_fire_anim(g);
                return;
            }
        }
        ganseki_carrier_turn_round(g);
        return;
    }
    set_near8(g, obj16(g, 0x3Cu) + 0x35u, 1u);
    ganseki_carrier_set_open_claw_anim(g);
    set_obj8(g, OBJ_SUB_STATE, 6u);
}

ROUTINE(ganseki_carrier_patrol_empty) {
    move_object(g);
    ganseki_carrier_check_wall_ahead(g);
    if (g->z) {
        ganseki_carrier_check_patrol_end(g);
        if (g->z) {
            ganseki_carrier_check_player_in_front(g);
            if (g->z) {
                add_obj8(g, 0x34u, -1);
                if (obj8(g, 0x34u) == 0u) {
                    set_obj8(g, OBJ_SUB_STATE, 6u);
                }
                return;
            }
            set_obj8(g, OBJ_STEP, obj8(g, OBJ_SUB_STATE));
            set_obj8(g, OBJ_SUB_STATE, 0x0Cu);
            ganseki_carrier_spawn_missile(g);
            ganseki_carrier_set_fire_anim(g);
            return;
        }
    }
    ganseki_carrier_turn_round(g);
}

ROUTINE(ganseki_carrier_stand) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: ganseki_carrier_stand_wait(g); break;
    case 2u: ganseki_carrier_stand_after_shot(g); break;
    default: break;
    }
    step_anim(g);
}

ROUTINE(ganseki_carrier_stand_wait) {
    add_obj8(g, 0x34u, -1);
    uint8_t index = 0u;
    if (obj8(g, 0x34u) != 0u) {
        index = (uint8_t)g->y;
    } else {
        start_anim(g, 7u);
        uint16_t second = g->y;
        ganseki_carrier_spawn_missile(g);
        set_obj8(g, 0x37u, (obj8(g, 0x37u) ^ 0x80u) & 0x80u);
        set_obj8(g, OBJ_STEP, 2u);
        index = second;
    }
    g->y = index;
}

ROUTINE(ganseki_carrier_stand_after_shot) {
    uint8_t index_2 = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        index_2 = (uint8_t)g->y;
    } else {
        if ((obj8(g, 0x37u) & 0x7Fu) != 0u) {
            uint8_t index = 0u;
            if ((obj8(g, 0x37u) & 0x80u) != 0u) {
                index = 0x50u;
            } else {
                index = 0x1Eu;
            }
            set_obj8(g, 0x34u, index);
            set_obj8(g, OBJ_STEP, 0u);
            return;
        }
        start_anim(g, 4u);
        add_obj8(g, 0x37u, 1);
        index_2 = (uint8_t)g->y;
    }
    g->y = index_2;
}

ROUTINE(ganseki_carrier_let_go_of_rotor) {
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        start_anim(g, 4u);
        set_obj8(g, OBJ_Y_ACCEL, 0x40u);
        set_obj16(g, 0x3Eu, 1u);
        set_obj16(g, OBJ_X_SPEED, 0u);
        set_obj8(g, 0x34u, 0x30u);
        set_obj8(g, OBJ_SUB_STATE, 8u);
        index = (uint8_t)g->y;
    }
    g->y = index;
    step_anim(g);
}

ROUTINE(ganseki_carrier_wait_to_fall) {
    add_obj8(g, 0x34u, -1);
    if (obj8(g, 0x34u) == 0u) {
        set_obj16(g, 0x3Eu, 1u);
        set_obj8(g, OBJ_SUB_STATE, 0x0Au);
    }
}

ROUTINE(ganseki_carrier_fall) {
    collide_terrain(g);
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 4u) == 0u) {
        move_brake_both_signed(g);
        if ((int16_t)(obj16(g, OBJ_Y_SPEED) - 0xFC00u) < 0) {
            set_obj16(g, OBJ_Y_SPEED, 0xFC00u);
            set_obj8(g, OBJ_Y_ACCEL, 0u);
        }
        return;
    }
    set_obj8(g, OBJ_Y_ACCEL, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj8(g, 0x34u, 1u);
    set_obj8(g, OBJ_WEAKNESS, 3u);
    set_obj8(g, OBJ_SUB_STATE, 4u);
}

ROUTINE(ganseki_carrier_fire_in_flight) {
    step_anim(g);
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        if (obj8(g, 0x37u) != 0u) {
            set_obj8(g, OBJ_SUB_STATE, obj8(g, OBJ_STEP));
            set_obj8(g, 0x37u, 0u);
            return;
        }
        ganseki_carrier_set_flight_anim(g);
        add_obj8(g, 0x37u, 1);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(ganseki_carrier_supply) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: ganseki_carrier_supply_dive(g); break;
    case 2u: ganseki_carrier_supply_drop_cargo(g); break;
    case 4u: ganseki_carrier_supply_wait_for_claw(g); break;
    case 6u: ganseki_carrier_supply_fly_away(g); break;
    case 8u: ganseki_carrier_supply_send_next(g); break;
    default: break;
    }
}

ROUTINE(ganseki_carrier_supply_dive) {
    uint16_t second = g->y;
    uint8_t index_2 = 0u;
    if (obj8(g, 0x3Eu) == 0u) {
        uint8_t index = 0u;
        if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
            index = 0x80u;
        } else {
            index = 0x81u;
        }
        g->y = index;
        ganseki_carrier_spawn_spiked_ball(g);
        uint8_t index_3 = 0u;
        if (!g->z) {
            index_3 = index;
        } else {
            g->y = 8u;
            ganseki_carrier_spawn_claw(g);
            if (!g->z) {
                index_3 = 8u;
            } else {
                ganseki_carrier_spawn_rotor(g);
                if (g->z) {
                    index_2 = 8u;
                    g->y = index_2;
                    return;
                }
                index_3 = 8u;
            }
        }
        set_obj8(g, 0x3Eu, 0u);
        set_obj8(g, OBJ_STATE, 4u);
        set_obj8(g, OBJ_SUB_STATE, 4u);
        g->y = index_3;
        return;
    }
    move_object(g);
    ganseki_carrier_move_cargo(g);
    if (((uint16_t)(obj16(g, OBJ_Y) - obj16(g, 0x35u)) & 0x8000u) != 0u) {
        index_2 = second;
    } else {
        set_obj8(g, OBJ_STEP, 2u);
        index_2 = second;
    }
    g->y = index_2;
}

ROUTINE(ganseki_carrier_supply_drop_cargo) {
    set_near8(g, obj16(g, 0x39u) + 0x3Bu, 1u);
    set_near8(g, obj16(g, 0x3Cu) + 0x35u, 1u);
    ganseki_carrier_set_open_claw_anim(g);
    set_obj16(g, OBJ_Y_SPEED, obj16(g, OBJ_Y_SPEED) ^ 0xFFFFu);
    set_obj8(g, OBJ_STEP, 4u);
}

ROUTINE(ganseki_carrier_supply_wait_for_claw) {
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        start_anim(g, 4u);
        set_obj8(g, OBJ_STEP, 6u);
        index = (uint8_t)g->y;
    }
    g->y = index;
    step_anim(g);
}

ROUTINE(ganseki_carrier_supply_fly_away) {
    move_object(g);
    if ((int16_t)((obj16(g, 0x35u) - obj16(g, OBJ_Y)) - 0x0100u) >= 0) {
        set_obj8(g, OBJ_STEP, 8u);
    }
}

ROUTINE(ganseki_carrier_supply_send_next) {
    ganseki_carrier_spawn_next(g);
    set_obj8(g, OBJ_STATE, 4u);
    set_obj8(g, OBJ_SUB_STATE, 4u);
    set_obj8(g, 0x3Eu, 0u);
}

ROUTINE(ganseki_carrier_spawn_boulder) {
    find_enemy_slot(g);
    bool flag = false;
    if (!g->z) {
        flag = g->z;
    } else {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x33u);
        set_near8(g, g->x + OBJ_PARAM, 0x82u);
        set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X));
        set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y) + 0x0010u);
        set_near16(g, g->x + 0x3Eu, g->dp);
        set_obj16(g, 0x39u, g->x);
        flag = true;
    }
    g->z = flag;
}

ROUTINE(ganseki_carrier_spawn_next) {
    uint16_t second = g->y;
    find_enemy_slot(g);
    uint8_t index = 0u;
    if (!g->z) {
        index = second;
    } else {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x35u);
        set_near8(g, g->x + OBJ_PARAM, 4u);
        set_near16(g, g->x + OBJ_X, obj16(g, OBJ_Y_ACCEL));
        set_near16(g, g->x + OBJ_Y, obj16(g, 0x35u));
        index = second;
    }
    g->y = index;
}

ROUTINE(ganseki_carrier_spawn_spiked_ball) {
    uint16_t second = g->y;
    find_enemy_slot(g);
    bool flag = false;
    uint8_t index = 0u;
    if (!g->z) {
        index = second;
        flag = g->z;
    } else {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x1Bu);
        set_near8(g, g->x + OBJ_PARAM, second);
        set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X));
        set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y) + 0x0010u);
        set_near16(g, g->x + 0x3Eu, g->dp);
        set_obj16(g, 0x39u, g->x);
        index = near8(g, g->x + OBJ_PARAM);
        flag = true;
    }
    g->y = index;
    g->z = flag;
}

ROUTINE(ganseki_carrier_spawn_missile) {
    uint16_t second = g->y;
    find_enemy_shot_slot(g);
    uint16_t index = 0u;
    uint8_t value = 0u;
    uint8_t value_2 = 0u;
    if (!g->z) {
        value = high_byte(g->a);
        value_2 = (uint8_t)g->a;
        index = second;
    } else {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x18u);
        set_near8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
        set_near8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR));
        set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
        set_near8(g, g->x + OBJ_PARAM, 0u);
        set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X));
        set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y) - 0x0011u);
        play_sound_centred(g, 0x13u);
        value = 0u;
        value_2 = (uint8_t)g->a;
        index = (uint8_t)second;
    }
    g->a = (value << 8) | value_2;
    g->y = (uint8_t)index;
}

ROUTINE(ganseki_carrier_spawn_claw) {
    uint16_t second = g->y;
    find_enemy_shot_slot(g);
    bool flag = false;
    uint8_t index = 0u;
    uint8_t value = 0u;
    uint8_t value_2 = 0u;
    if (!g->z) {
        value = high_byte(g->a);
        value_2 = (uint8_t)g->a;
        index = second;
        flag = g->z;
    } else {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x18u);
        set_near8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
        set_near8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR));
        set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
        set_near8(g, g->x + OBJ_PARAM, 1u);
        set_near8(g, g->x + 0x34u, second);
        set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X));
        set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y));
        set_near16(g, g->x + 0x3Eu, g->dp);
        set_obj16(g, 0x3Cu, g->x);
        value = high_byte(g->dp);
        value_2 = 0u;
        index = near8(g, g->x + 0x34u);
        flag = true;
    }
    g->a = (value << 8) | value_2;
    g->y = index;
    g->z = flag;
}

ROUTINE(ganseki_carrier_spawn_rotor) {
    uint16_t second = g->y;
    find_effect_slot(g);
    bool flag = false;
    uint8_t index = 0u;
    uint8_t value = 0u;
    uint8_t value_2 = 0u;
    if (!g->z) {
        value = high_byte(g->a);
        value_2 = (uint8_t)g->a;
        index = second;
        flag = g->z;
    } else {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x1Eu);
        set_near8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
        set_near8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR));
        set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
        set_near8(g, g->x + OBJ_LAYER, 6u);
        set_near8(g, g->x + OBJ_Y_ACCEL, 0x0Du);
        set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X));
        set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y));
        set_near16(g, g->x + OBJ_X_SPEED + 1u, g->dp);
        set_obj16(g, 0x3Eu, g->x);
        value = high_byte(g->dp);
        value_2 = 0u;
        index = second;
        flag = true;
    }
    g->a = (value << 8) | value_2;
    g->y = index;
    g->z = flag;
}

ROUTINE(ganseki_carrier_check_wall_ahead) {
    set_obj8(g, OBJ_PROBE_Y, 0u);
    set_obj8(g, OBJ_PROBE_X, 0xEDu);
    if ((obj16(g, OBJ_X_SPEED) & 0x8000u) == 0u) {
        set_obj8(g, OBJ_PROBE_X, 0x13u);
    }
    probe_terrain_long(g);
    g->z = ((uint8_t)g->a & 0x7Fu) == 0u;
}

ROUTINE(ganseki_carrier_set_patrol_speed) {
    uint16_t value = 0u;
    if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
        value = 0xFF80u;
    } else {
        value = 0x0080u;
    }
    set_obj16(g, OBJ_X_SPEED, value);
    g->a = value;
}

ROUTINE(ganseki_carrier_set_dive_x_speed) {
    uint16_t value = 0u;
    if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
        value = 0xFF80u;
    } else {
        value = 0x0080u;
    }
    set_obj16(g, OBJ_X_SPEED, value);
    g->a = value;
}

ROUTINE(ganseki_carrier_turn_round) {
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) ^ 0x40u);
    set_obj8(g, OBJ_GROUP, obj8(g, OBJ_ATTR));
    set_obj16(g, OBJ_X_SPEED, 0u - obj16(g, OBJ_X_SPEED));
}

ROUTINE(ganseki_carrier_check_patrol_end) {
    uint16_t value = 0u;
    if (((uint16_t)(obj16(g, OBJ_X) - obj16(g, 0x35u)) & 0x8000u) == 0u) {
        value = obj16(g, OBJ_X) - obj16(g, 0x35u);
    } else {
        value = 0u - (obj16(g, OBJ_X) - obj16(g, 0x35u));
    }
    if ((int16_t)(value - 0x0080u) >= 0) {
        g->z = false;
        return;
    }
    g->z = true;
}

ROUTINE(ganseki_carrier_check_player_below) {
    uint16_t value = 0u;
    if (((uint16_t)(obj16(g, OBJ_X) - ram16(g, WRAM_PLAYER_X)) & 0x8000u) == 0u) {
        value = obj16(g, OBJ_X) - ram16(g, WRAM_PLAYER_X);
    } else {
        value = 0u - (obj16(g, OBJ_X) - ram16(g, WRAM_PLAYER_X));
    }
    if ((int16_t)(value - 0x0048u) >= 0) {
        g->a = (high_byte(value) << 8) | 0u;
        g->z = true;
        return;
    }
    g->a = (high_byte(value) << 8) | 1u;
    g->z = false;
}

ROUTINE(ganseki_carrier_set_fire_anim) {
    uint8_t value = 0u;
    if (obj8(g, OBJ_PARAM) == 0u) {
        value = 5u;
    } else if (obj8(g, OBJ_PARAM) == 1u) {
        value = 6u;
    } else {
        value = 7u;
    }
    start_anim(g, value);
}

ROUTINE(ganseki_carrier_check_player_in_front) {
    uint16_t value = 0u;
    if (((uint16_t)(obj16(g, OBJ_Y) - ram16(g, WRAM_PLAYER_Y)) & 0x8000u) == 0u) {
        value = obj16(g, OBJ_Y) - ram16(g, WRAM_PLAYER_Y);
    } else {
        value = 0u - (obj16(g, OBJ_Y) - ram16(g, WRAM_PLAYER_Y));
    }
    uint8_t index = 0u;
    if ((int16_t)(value - 0x0010u) >= 0) {
        index = (uint8_t)g->y;
    } else {
        direction_to_player(g);
        if ((((((uint8_t)g->a & 0x10u) << 2) ^ obj8(g, OBJ_ATTR)) & 0x40u) != 0u) {
            g->z = false;
            return;
        }
        index = (uint8_t)g->y;
    }
    g->y = index;
    g->z = true;
}

ROUTINE(ganseki_carrier_set_open_claw_anim) {
    uint8_t value = 0u;
    if (obj8(g, OBJ_PARAM) != 0u && obj8(g, OBJ_PARAM) != 4u) {
        value = 3u;
    } else {
        value = 2u;
    }
    start_anim(g, value);
}

ROUTINE(ganseki_carrier_set_flight_anim) {
    if (obj8(g, OBJ_PARAM) == 0u) {
        start_anim(g, 0u);
        return;
    }
    uint8_t value = 0u;
    if (obj8(g, OBJ_PARAM) == 1u) {
        value = 1u;
    } else {
        value = 4u;
    }
    start_anim(g, value);
}

ROUTINE(ganseki_carrier_move_claw) {
    set_near16(g, obj16(g, 0x3Cu) + OBJ_X, obj16(g, OBJ_X));
    set_near16(g, obj16(g, 0x3Cu) + OBJ_Y, obj16(g, OBJ_Y));
    set_near8(g, obj16(g, 0x3Cu) + OBJ_ATTR, obj8(g, OBJ_ATTR));
    g->y = (uint8_t)g->y;
}

ROUTINE(ganseki_carrier_move_cargo) {
    set_near16(g, obj16(g, 0x39u) + OBJ_X, obj16(g, OBJ_X));
    set_near16(g, obj16(g, 0x39u) + OBJ_Y, obj16(g, OBJ_Y) + 0x0010u);
    set_obj8(g, 0x38u, 0u);
    set_obj8(g, 0x38u, obj8(g, 0x38u) | (near8(g, obj16(g, 0x39u) + OBJ_ATTR) & 0x3Fu));
    set_obj8(g, 0x38u, obj8(g, 0x38u) | (obj8(g, OBJ_ATTR) & 0x80u));
    set_near8(g, obj16(g, 0x39u) + OBJ_ATTR, obj8(g, 0x38u));
    g->a = (high_byte(near16(g, obj16(g, 0x39u) + OBJ_Y)) << 8) | obj8(g, 0x38u);
    g->y = (uint8_t)g->y;
}

ROUTINE(ganseki_carrier_check_cargo_gone) {
    if (near8(g, obj16(g, 0x39u) + OBJ_STATE) != 4u) {
        g->z = true;
        return;
    }
    g->z = false;
}
