#include "helpers.h"

ROUTINE(update_snow_rider_shot) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: snow_rider_shot_start(g); break;
    case 2u: snow_rider_shot_run(g); break;
    case 4u: snow_rider_shot_remove(g); break;
    case 6u: snow_rider_shot_caught(g); break;
    case 8u: snow_rider_shot_resume(g); break;
    case 0x0Au: snow_rider_shot_stunned(g); break;
    default: break;
    }
}

ROUTINE(snow_rider_shot_start) {
    if ((obj8(g, OBJ_ATTR) & 0x40u) != 0u) {
        g->y = (uint8_t)(obj8(g, OBJ_PARAM) << 2);
        snow_rider_shot_place_left(g);
    } else {
        g->y = (uint8_t)(obj8(g, OBJ_PARAM) << 2);
        snow_rider_shot_place_right(g);
    }
    set_obj8(g, OBJ_HEALTH, 4u);
    set_obj8(g, OBJ_WEAKNESS, 2u);
    set_obj8(g, OBJ_HEALTH, 0x10u);
    set_obj8(g, OBJ_TILE_BASE, 0u);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    switch (obj8(g, OBJ_PARAM)) {
    case 0u: snow_rider_shot_start_ice_ball(g); break;
    case 2u: snow_rider_shot_start_snow_blast(g); break;
    default: break;
    }
    set_anim(g);
}

ROUTINE(snow_rider_shot_start_ice_ball) {
    set_obj16(g, OBJ_HITBOX, (uint16_t)SNOW_RIDER_SHOT_START_ICE_BALL_DATA);
    snow_rider_ice_ball_set_lob(g);
    set_obj8(g, 0x3Bu, 0u);
    set_obj8(g, OBJ_DAMAGE, 0u);
    set_obj8(g, OBJ_LAYER, 2u);
    set_a8(g, 1u);
}

ROUTINE(snow_rider_shot_start_snow_blast) {
    set_obj16(g, OBJ_HITBOX, (uint16_t)SNOW_RIDER_SHOT_START_SNOW_BLAST_DATA);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj8(g, OBJ_X_ACCEL, 0u);
    set_obj8(g, OBJ_Y_ACCEL, 0u);
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj8(g, OBJ_DAMAGE, 2u);
    set_obj8(g, 0x39u, 0x42u);
    g->a = (high_byte((uint16_t)SNOW_RIDER_SHOT_START_SNOW_BLAST_DATA) << 8) | 0x0Cu;
}

ROUTINE(snow_rider_shot_caught) {
    if ((obj8(g, 0x33u) & 0x80u) == 0u) {
        add_obj8(g, OBJ_INVULNERABLE, -1);
        if (obj8(g, OBJ_INVULNERABLE) != 0u) {
            snow_rider_shot_run(g);
            return;
        }
    }
    run_gravity_well_catch(g);
}

ROUTINE(snow_rider_shot_resume) {
    set_obj8(g, OBJ_STATE, 2u);
    snow_rider_shot_run(g);
}

ROUTINE(snow_rider_shot_stunned) {
    run_enemy_stun(g);
}

ROUTINE(snow_rider_shot_run) {
    draw_on_screen(g);
    switch (obj8(g, OBJ_PARAM)) {
    case 0u: snow_rider_ice_ball_run(g); break;
    case 2u: snow_rider_snow_blast_slide(g); break;
    default: break;
    }
}

ROUTINE(snow_rider_shot_remove) {
    remove_enemy(g);
}

ROUTINE(snow_rider_ice_ball_run) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: snow_rider_ice_ball_fly(g); break;
    case 2u: snow_rider_ice_ball_hold_player(g); break;
    case 4u: snow_rider_ice_ball_shatter(g); break;
    default: break;
    }
}

ROUTINE(snow_rider_ice_ball_fly) {
    uint8_t index = 0u;
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        index = (uint8_t)g->y;
    } else {
        collide_terrain(g);
        if ((obj8(g, OBJ_TERRAIN_TOUCH) & 0x0Fu) == 0u) {
            step_anim(g);
            uint16_t second = g->y;
            move_brake_both(g);
            set_obj8(g, 0x3Bu, near8(g, obj16(g, 0x3Cu) + 0x3Bu));
            uint8_t index_2 = 0u;
            if (ram8(g, WRAM_PLAYER_HEALTH) == 0u) {
                index_2 = second;
            } else if ((ram8(g, WRAM_PLAYER_HEALTH) & 0x80u) != 0u) {
                index_2 = second;
            } else if (ram8(g, WRAM_PLAYER_INVULNERABLE) != 0u) {
                index_2 = second;
            } else {
                g->y = (uint8_t)second;
                hurt_player_on_touch(g);
                if (g->z) {
                    index_2 = (uint8_t)g->y;
                } else if (obj8(g, 0x3Bu) != 0u) {
                    index_2 = (uint8_t)g->y;
                } else {
                    snow_rider_ice_ball_toggle_lock(g);
                    player_enter_door(g);
                    set_obj8(g, 0x3Au, 0x1Eu);
                    set_obj8(g, 0x38u, 0u);
                    set_obj8(g, 0x34u, 0u);
                    set_obj8(g, OBJ_SUB_STATE, 2u);
                    start_anim(g, 2u);
                    index_2 = (uint8_t)g->y;
                }
            }
            g->y = index_2;
            return;
        }
        index = (uint8_t)g->y;
    }
    set_obj8(g, OBJ_STATE, 4u);
    g->y = index;
}

ROUTINE(snow_rider_ice_ball_hold_player) {
    uint8_t index_2 = 0u;
    uint8_t index_3 = 0u;
    if (ram8(g, WRAM_PLAYER_SUB_STATE) != 0x1Eu) {
        index_2 = (uint8_t)g->y;
    } else {
        uint8_t index = 0u;
        if ((ram8(g, WRAM_PLAYER_JUMP_FROM_AIR) & 1u) != 0u) {
            index = (uint8_t)g->y;
        } else {
            if (ram8(g, WRAM_PLAYER_CHARACTER) != 0u) {
                set_obj16(g, 0x35u, 8u);
            } else {
                set_obj16(g, 0x35u, 0u);
            }
            set_obj16(g, OBJ_X, ram16(g, WRAM_PLAYER_X));
            set_obj16(g, OBJ_Y, (ram16(g, WRAM_PLAYER_Y) - 1u) + obj16(g, 0x35u));
            snow_rider_ice_ball_freeze_over(g);
            uint16_t second = g->y;
            snow_rider_ice_ball_check_struggle(g);
            if (!g->c) {
                index_3 = second;
                g->y = index_3;
                return;
            }
            index = second;
        }
        player_end_scene_wait(g);
        index_2 = index;
    }
    snow_rider_ice_ball_toggle_lock(g);
    set_obj8(g, OBJ_SUB_STATE, 4u);
    index_3 = index_2;
    g->y = index_3;
}

ROUTINE(snow_rider_ice_ball_shatter) {
    set_ram8(g, 0u, 2u);
    set_ram8(g, 1u, 0x2Bu);
    set_a8(g, 3u);
    spawn_debris_piece(g);
    set_a8(g, 3u);
    spawn_debris_piece(g);
    set_a8(g, 3u);
    spawn_debris_piece(g);
    set_obj8(g, OBJ_STATE, 4u);
}

ROUTINE(snow_rider_snow_blast_slide) {
    add_obj8(g, 0x39u, -1);
    if (obj8(g, 0x39u) == 0u) {
        set_obj8(g, OBJ_STATE, 4u);
        return;
    }
    move_object_x(g);
    hurt_player_on_touch(g);
    step_anim(g);
}

ROUTINE(snow_rider_ice_ball_freeze_over) {
    uint8_t index = 0u;
    if (obj8(g, 0x34u) != 0u) {
        index = (uint8_t)g->y;
    } else {
        step_anim(g);
        if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
            index = (uint8_t)g->y;
        } else {
            add_obj8(g, 0x34u, 1);
            index = (uint8_t)g->y;
        }
    }
    g->y = index;
}

ROUTINE(snow_rider_ice_ball_toggle_lock) {
    set_near8(g, obj16(g, 0x3Cu) + 0x3Bu, near8(g, obj16(g, 0x3Cu) + 0x3Bu) ^ 1u);
    g->y = (uint8_t)g->y;
}

ROUTINE(snow_rider_shot_place_right) {
    set_obj16(g, OBJ_X, rom16(g, SNOW_RIDER_SHOT_PLACE_RIGHT_DATA + g->y) + obj16(g, OBJ_X));
    set_obj16(g, OBJ_Y, rom16(g, SNOW_RIDER_SHOT_PLACE_RIGHT_DATA_2 + g->y) + obj16(g, OBJ_Y));
    set_obj16(g, OBJ_X_SPEED, rom16(g, SNOW_RIDER_SHOT_PLACE_RIGHT_DATA_3 + g->y));
}

ROUTINE(snow_rider_shot_place_left) {
    set_obj16(g, OBJ_X, rom16(g, SNOW_RIDER_SHOT_PLACE_LEFT_DATA + g->y) + obj16(g, OBJ_X));
    set_obj16(g, OBJ_Y, rom16(g, SNOW_RIDER_SHOT_PLACE_RIGHT_DATA_2 + g->y) + obj16(g, OBJ_Y));
    set_obj16(g, OBJ_X_SPEED, rom16(g, SNOW_RIDER_SHOT_PLACE_LEFT_DATA_2 + g->y));
}

ROUTINE(snow_rider_ice_ball_set_lob) {
    set_obj16(g, OBJ_Y_SPEED, 0x0400u);
    set_obj8(g, OBJ_Y_ACCEL, 0x40u);
    set_obj8(g, OBJ_X_ACCEL, 0u);
    g->a = 0x0440u;
}

ROUTINE(snow_rider_ice_ball_check_struggle) {
    if ((ram8(g, WRAM_PAD1_PRESSED) | ram8(g, WRAM_PAD1_PRESSED + 1u)) != 0u) {
        add_obj8(g, 0x38u, 1);
    }
    add_obj8(g, 0x3Au, -1);
    if (obj8(g, 0x3Au) == 0u) {
        if ((int8_t)(obj8(g, 0x38u) - 8u) >= 0) {
            g->c = true;
            return;
        }
        set_obj8(g, 0x3Au, 0x1Eu);
        set_obj8(g, 0x38u, 0u);
    }
    g->c = false;
}
