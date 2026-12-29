#include "helpers.h"

ROUTINE(update_helit) {
    g->y = (uint8_t)g->y;
    switch (obj8(g, OBJ_STATE)) {
    case 0u: helit_start(g); break;
    case 2u: helit_run(g); break;
    case 4u: helit_remove(g); break;
    case 6u: helit_caught(g); break;
    case 8u: helit_resume(g); break;
    case 0x0Au: helit_stunned(g); break;
    default: break;
    }
}

ROUTINE(helit_start) {
    init_object(g);
    set_obj8(g, OBJ_LAYER, 6u);
    set_obj8(g, 0x38u, 0x40u);
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 1u);
    set_obj8(g, 0x35u, 0u);
    set_obj8(g, 0x36u, 0u);
    set_obj8(g, 0x37u, 0u);
    set_obj8(g, 0x39u, 0u);
    set_obj8(g, 0x3Au, 0u);
    set_obj8(g, 0x3Bu, 0u);
    object_face_player(g);
    set_obj8(g, OBJ_GROUP, obj8(g, OBJ_ATTR));
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    start_anim(g, 6u);
    set_obj16(g, OBJ_Y_SPEED, 0xFED0u);
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_Y_ACCEL, 0u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)HELIT_START_DATA);
    helit_spawn_propeller(g);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
    if ((obj8(g, OBJ_PARAM) & 0x80u) != 0u) {
        set_obj8(g, OBJ_SUB_STATE, 2u);
    }
}

ROUTINE(helit_caught) {
    if ((obj8(g, 0x33u) & 0x80u) == 0u) {
        add_obj8(g, OBJ_INVULNERABLE, -1);
        if (obj8(g, OBJ_INVULNERABLE) != 0u) {
            helit_run(g);
            return;
        }
    }
    run_gravity_well_catch(g);
}

ROUTINE(helit_resume) {
    set_obj8(g, OBJ_STATE, 2u);
    helit_run(g);
}

ROUTINE(helit_stunned) {
    run_enemy_stun(g);
}

ROUTINE(helit_run) {
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | obj8(g, OBJ_GROUP));
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 1u);
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: helit_hover(g); break;
    case 2u: helit_approach(g); break;
    case 4u: helit_fire(g); break;
    case 6u: helit_leave(g); break;
    default: break;
    }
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

ROUTINE(helit_hover) {
    move_object(g);
    helit_bounce_off_floor(g);
    uint16_t second_2 = g->y;
    object_face_player(g);
    set_obj8(g, OBJ_GROUP, obj8(g, OBJ_ATTR));
    if (obj8(g, 0x38u) == 0u) {
        set_obj8(g, 0x38u, 0x40u);
        set_obj16(g, OBJ_Y_SPEED, 0xFED0u);
        if ((uint16_t)(obj16(g, OBJ_Y) + 0x000Cu) >= ram16(g, WRAM_PLAYER_Y)) {
            set_obj16(g, OBJ_Y_SPEED, 0u - obj16(g, OBJ_Y_SPEED));
        }
    } else {
        add_obj8(g, 0x38u, -1);
    }
    helit_check_level_with_player(g);
    uint8_t index = 0u;
    if (obj8(g, 0x36u) == obj8(g, 0x37u)) {
        index = second_2;
    } else {
        set_obj8(g, 0x3Bu, 2u);
        helit_spawn_missile(g);
        helit_spawn_smoke(g);
        uint16_t second = g->y;
        play_sound_here(g, 0x13u);
        set_obj8(g, OBJ_STEP, obj8(g, OBJ_SUB_STATE));
        set_obj8(g, OBJ_SUB_STATE, 4u);
        index = second;
    }
    g->y = index;
}

ROUTINE(helit_approach) {
    uint8_t index = 0u;
    uint8_t index_2 = 0u;
    uint16_t second = 0u;
    if (obj8(g, 0x36u) == 0u) {
        move_object(g);
        helit_bounce_off_floor(g);
        uint16_t second_2 = g->y;
        if (obj8(g, 0x38u) == 0u) {
            helit_check_player_near(g);
            if (obj8(g, 0x36u) == 0u) {
                index_2 = (uint8_t)g->y;
            } else {
                set_obj8(g, 0x38u, 0x20u);
                index = (uint8_t)g->y;
                set_obj8(g, 0x3Bu, 2u);
                helit_spawn_missile(g);
                g->y = index;
                helit_spawn_smoke(g);
                second = g->y;
                play_sound_here(g, 0x13u);
                set_obj8(g, OBJ_STEP, obj8(g, OBJ_SUB_STATE));
                set_obj8(g, OBJ_SUB_STATE, 4u);
                index_2 = second;
            }
        } else {
            object_face_player(g);
            set_obj8(g, OBJ_GROUP, obj8(g, OBJ_ATTR));
            add_obj8(g, 0x38u, -1);
            if (obj8(g, 0x38u) != 0u) {
                index_2 = second_2;
            } else {
                set_obj16(g, OBJ_X_SPEED, 0xFEA0u);
                set_obj16(g, OBJ_Y_SPEED, 0u);
                if (obj16(g, OBJ_X) >= ram16(g, WRAM_PLAYER_X)) {
                    index_2 = second_2;
                } else {
                    set_obj16(g, OBJ_X_SPEED, 0u - obj16(g, OBJ_X_SPEED));
                    index_2 = second_2;
                }
            }
        }
        g->y = index_2;
        return;
    }
    if (obj8(g, 0x38u) != 0u) {
        add_obj8(g, 0x38u, -1);
        index_2 = (uint8_t)g->y;
        g->y = index_2;
        return;
    }
    add_obj8(g, 0x35u, 1);
    add_obj8(g, 0x36u, 1);
    index = (uint8_t)g->y;
    set_obj8(g, 0x3Bu, 2u);
    helit_spawn_missile(g);
    g->y = index;
    helit_spawn_smoke(g);
    second = g->y;
    play_sound_here(g, 0x13u);
    set_obj8(g, OBJ_STEP, obj8(g, OBJ_SUB_STATE));
    set_obj8(g, OBJ_SUB_STATE, 4u);
    index_2 = second;
    g->y = index_2;
}

ROUTINE(helit_fire) {
    uint8_t index = 0u;
    if (obj8(g, 0x3Bu) == 0u) {
        if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
            index = (uint8_t)g->y;
        } else {
            start_anim(g, 6u);
            uint16_t second = g->y;
            if (obj8(g, 0x36u) == 2u) {
                set_obj8(g, OBJ_Y_SPEED, 0u);
                set_obj8(g, OBJ_X_SPEED, 0u);
                set_obj8(g, OBJ_Y_SPEED + 1u, 0u);
                set_obj8(g, OBJ_X_SPEED + 1u, 0u);
                set_obj8(g, OBJ_Y_ACCEL, 0x10u);
                if ((obj8(g, OBJ_PARAM) & 0x80u) != 0u) {
                    object_face_player(g);
                    set_obj8(g, OBJ_GROUP, obj8(g, OBJ_ATTR));
                    if ((obj8(g, OBJ_ATTR) & 0x40u) != 0u) {
                        add_obj8(g, 0x39u, 1);
                    }
                    set_obj8(g, OBJ_X_ACCEL, 0x30u);
                    set_obj8(g, OBJ_Y_ACCEL, 0u);
                }
                set_obj8(g, 0x38u, 0x28u);
                set_obj8(g, OBJ_SUB_STATE, 6u);
                index = second;
            } else {
                set_obj8(g, OBJ_SUB_STATE, obj8(g, OBJ_STEP));
                index = (uint8_t)g->y;
            }
        }
    } else {
        add_obj8(g, 0x3Bu, -1);
        if (obj8(g, 0x3Bu) != 0u) {
            index = (uint8_t)g->y;
        } else {
            start_anim(g, 0u);
            index = (uint8_t)g->y;
        }
    }
    g->y = index;
}

ROUTINE(helit_leave) {
    if (obj8(g, 0x38u) != 0u) {
        add_obj8(g, 0x38u, -1);
    } else {
        if ((obj8(g, OBJ_PARAM) & 0x80u) != 0u && obj8(g, 0x3Au) == 0u) {
            helit_move_turning(g);
            add_obj8(g, OBJ_X_ACCEL, -1);
            if (obj8(g, OBJ_X_ACCEL) == 0u) {
                set_obj8(g, OBJ_X_ACCEL, 8u);
                add_obj8(g, 0x3Au, 1);
            }
        } else {
            helit_move_away(g);
        }
        add_obj8(g, OBJ_Y_ACCEL, 1);
        helit_limit_speed(g);
    }
}

ROUTINE(helit_remove) {
    if (obj8(g, OBJ_SUB_STATE) != 0u) {
        remove_and_respawn(g);
    } else {
        add_obj8(g, OBJ_SUB_STATE, 1);
        set_ram8(g, 0u, 2u);
        set_ram8(g, 1u, 0x2Bu);
        set_a8(g, 3u);
        spawn_debris_piece(g);
        set_a8(g, 4u);
        spawn_debris_piece(g);
        set_a8(g, 5u);
        spawn_debris_piece(g);
        spawn_explosion(g);
    }
}

ROUTINE(helit_check_level_with_player) {
    set_obj8(g, 0x37u, obj8(g, 0x36u));
    uint16_t value = (obj16(g, OBJ_Y) - ram16(g, WRAM_PLAYER_Y)) + 0x000Cu;
    if ((value & 0x8000u) == 0u) {
        if (value >= 1u) {
            return;
        }
    } else if (value < 0xFFFFu) {
        return;
    }
    add_obj8(g, 0x36u, 1);
}

ROUTINE(helit_check_player_near) {
    g->y = 0x0060u;
    check_player_near_x(g);
    if (!g->c) {
        add_obj8(g, 0x36u, 1);
    }
}

ROUTINE(helit_limit_speed) {
    if (obj16(g, OBJ_Y_SPEED) >= 0x0200u) {
        set_obj16(g, OBJ_Y_SPEED, 0x0200u);
    }
    if (obj8(g, 0x39u) == 0u) {
        if ((obj16(g, OBJ_X_SPEED) & 0x8000u) != 0u) {
            if (obj16(g, OBJ_X_SPEED) < 0xFE00u) {
                set_obj16(g, OBJ_X_SPEED, 0xFE00u);
            }
            return;
        }
    } else if ((obj16(g, OBJ_X_SPEED) & 0x8000u) == 0u) {
        if (obj16(g, OBJ_X_SPEED) >= 0x0200u) {
            set_obj16(g, OBJ_X_SPEED, 0x0200u);
        }
        return;
    }
    set_obj16(g, OBJ_X_SPEED, 0u);
}

ROUTINE(helit_move_turning) {
    if (obj8(g, 0x39u) != 0u) {
        move_speed_both(g);
    } else {
        move_speed_y_brake_x(g);
    }
}

ROUTINE(helit_move_away) {
    if (obj8(g, 0x39u) != 0u) {
        move_speed_y_brake_x(g);
    } else {
        move_speed_both(g);
    }
}

ROUTINE(helit_bounce_off_floor) {
    set_obj16(g, OBJ_HITBOX, (uint16_t)HELIT_BOUNCE_OFF_FLOOR_DATA);
    collide_terrain(g);
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 4u) != 0u) {
        set_obj16(g, OBJ_Y_SPEED, 0u - obj16(g, OBJ_Y_SPEED));
    }
    set_obj16(g, OBJ_HITBOX, (uint16_t)HELIT_START_DATA);
}

ROUTINE(helit_spawn_missile) {
    find_enemy_shot_slot(g);
    if (g->z) {
        set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y) + 0x000Au);
        set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X));
        set_near16(g, g->x + 0x3Eu, g->dp);
        set_near8(g, g->x + OBJ_TYPE, 8u);
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_PARAM, obj8(g, OBJ_PARAM));
        set_near8(g, g->x + 0x35u, obj8(g, 0x35u));
        set_near8(g, g->x + OBJ_STATE, 0u);
        set_near8(g, g->x + OBJ_SUB_STATE, 0u);
        set_near8(g, g->x + OBJ_STEP, 0u);
        set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
        set_near8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR));
        set_near8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
    }
}

ROUTINE(helit_spawn_propeller) {
    find_effect_slot(g);
    if (g->z) {
        set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y));
        set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X));
        set_near16(g, g->x + OBJ_X_SPEED, g->dp);
        set_near8(g, g->x + OBJ_TYPE, 5u);
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_PARAM, obj8(g, OBJ_PARAM));
        set_near8(g, g->x + OBJ_STATE, 0u);
        set_near8(g, g->x + OBJ_SUB_STATE, 0u);
        set_near8(g, g->x + OBJ_STEP, 0u);
        set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
        set_near8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR));
        set_near8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
    }
}

ROUTINE(helit_spawn_smoke) {
    find_effect_slot(g);
    if (g->z) {
        set_near8(g, g->x + OBJ_TYPE, 0x10u);
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TILE_BASE, 0u);
        set_near8(g, g->x + OBJ_STATE, 1u);
        set_near8(g, g->x + OBJ_SUB_STATE, 0u);
        set_near8(g, g->x + OBJ_STEP, 0u);
        set_near8(g, g->x + OBJ_ATTR, 0x34u);
        set_near8(g, g->x + OBJ_SPRITE_SET, 0x17u);
        set_near8(g, g->x + OBJ_LAYER, 2u);
        set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y) + 0x000Au);
        set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X));
        uint16_t own_page = g->dp;
        g->dp = g->x;
        g->a = (high_byte(g->x) << 8) | 0u;
        set_anim(g);
        g->dp = own_page;
    }
}
