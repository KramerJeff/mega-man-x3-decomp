#include "helpers.h"

ROUTINE(update_gravity_beetle) {
    g->y = (uint8_t)g->y;
    switch (obj8(g, OBJ_STATE)) {
    case 0u: gravity_beetle_start(g); break;
    case 2u: gravity_beetle_run(g); break;
    case 4u: gravity_beetle_defeat(g); break;
    case 6u: gravity_beetle_caught(g); break;
    case 8u: gravity_beetle_resume(g); break;
    case 0x0Au: gravity_beetle_stunned(g); break;
    default: break;
    }
}

ROUTINE(gravity_beetle_caught) {
    if ((obj8(g, 0x33u) & 0x80u) == 0u) {
        add_obj8(g, OBJ_INVULNERABLE, -1);
        if (obj8(g, OBJ_INVULNERABLE) != 0u) {
            gravity_beetle_run(g);
            return;
        }
    }
    run_gravity_well_catch(g);
}

ROUTINE(gravity_beetle_resume) {
    set_obj8(g, OBJ_STATE, 2u);
    gravity_beetle_run(g);
}

ROUTINE(gravity_beetle_stunned) {
    run_enemy_stun_undrawn(g);
    if (obj8(g, OBJ_STATE) != 4u) {
        gravity_beetle_run(g);
        return;
    }
    set_obj8(g, OBJ_STATE, 4u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
    set_obj8(g, 0x3Au, 0u);
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | obj8(g, 0x38u));
    start_anim(g, 0x0Cu);
    set_ram8(g, WRAM_SCENE_VARS + 1u, obj8(g, OBJ_STATE));
    set_ram8(g, WRAM_SCENE_VARS + 2u, obj8(g, OBJ_SUB_STATE));
    set_ram8(g, WRAM_SCENE_VARS + 3u, obj8(g, OBJ_STEP));
    draw_on_screen(g);
    step_anim(g);
}

ROUTINE(gravity_beetle_start) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: gravity_beetle_start_check_beaten(g); break;
    case 2u: gravity_beetle_start_set_up(g); break;
    case 4u: gravity_beetle_intro(g); break;
    default: break;
    }
}

ROUTINE(gravity_beetle_start_check_beaten) {
    uint16_t second_2 = g->y;
    check_stage_12(g);
    uint8_t index = 0u;
    if (g->z) {
        if (ram8(g, WRAM_STAGE_KEPT_FLAGS) != 6u) {
            remove_object(g);
            return;
        }
        if (ram8(g, WRAM_PLAYER_SUB_STATE) != 0u) {
            index = second_2;
            g->y = index;
            return;
        }
    } else if ((ram8(g, WRAM_WEAPON_ENERGY + 10u) & 0x40u) != 0u) {
        gravity_beetle_defeat_end(g);
        return;
    }
    player_enter_door(g);
    set_ram8(g, WRAM_SCENE_VARS + 1u, 0u);
    set_ram8(g, WRAM_SCENE_VARS + 2u, 0u);
    set_ram8(g, WRAM_SCENE_VARS + 3u, 0u);
    set_obj8(g, 0x37u, 0u);
    set_obj8(g, OBJ_SUB_STATE, 2u);
    set_ram8(g, 0x1CD90u, 0u);
    set_a8(g, 0x5Au);
    sound_upload_long(g);
    if (ram8(g, WRAM_BOSS_MUSIC_ON) != 0u) {
        set_a8(g, 0x27u);
        sound_play_song_long(g);
    }
    gravity_beetle_set_up_hole_window(g);
    uint16_t second = g->y;
    check_stage_12(g);
    if (!g->z) {
        index = second;
    } else {
        set_ram8(g, WRAM_SECTION_DATA, 6u);
        start_load_section_sprites_long(g);
        index = second;
    }
    g->y = index;
}

ROUTINE(gravity_beetle_start_set_up) {
    if (ram8(g, WRAM_GAME_SUB_STEP + 6u) != 0u || (ram8(g, WRAM_PLAYER_TERRAIN_TOUCH) & 4u) == 0u) {
        return;
    }
    init_object(g);
    set_ram8(g, WRAM_SCENE_VARS + 4u, obj8(g, OBJ_WEAKNESS));
    set_obj8(g, OBJ_HEALTH, 0u);
    set_obj8(g, 0x3Bu, 0u);
    set_obj8(g, OBJ_ATTR, 0x29u);
    set_obj8(g, OBJ_DAMAGE, 3u);
    set_obj8(g, OBJ_LAYER, 6u);
    object_face_player(g);
    set_obj8(g, 0x38u, obj8(g, OBJ_ATTR));
    set_obj16(g, OBJ_X, ram16(g, WRAM_CAMERA_X) + 0x00D0u);
    set_obj16(g, OBJ_Y, ram16(g, WRAM_CAMERA_Y) - 0x0020u);
    set_obj16(g, OBJ_Y_SPEED, 0xFD00u);
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)GRAVITY_BEETLE_START_SET_UP_DATA);
    set_ram16(g, WRAM_BOSS_OBJECT, g->dp);
    set_obj8(g, OBJ_LAYER, 6u);
    set_obj8(g, 0x39u, 8u);
    set_obj8(g, OBJ_SUB_STATE, 4u);
    set_ram8(g, WRAM_SCENE_VARS + 1u, 4u);
    set_obj8(g, OBJ_STEP, 0u);
    set_obj8(g, OBJ_STATE, 0u);
    set_ram8(g, WRAM_SCENE_VARS + 2u, 0u);
    set_ram8(g, WRAM_SCENE_VARS + 3u, 0u);
    g->a = (high_byte(g->dp) << 8) | 4u;
    set_anim(g);
}

ROUTINE(gravity_beetle_intro) {
    g->x = obj8(g, OBJ_STEP);
    switch (obj8(g, OBJ_STEP)) {
    case 0u: gravity_beetle_intro_begin(g); break;
    case 2u: gravity_beetle_intro_drop(g); break;
    case 4u: gravity_beetle_intro_land(g); break;
    case 6u: gravity_beetle_intro_pose(g); break;
    case 8u: gravity_beetle_intro_fill_health(g); break;
    default: break;
    }
    draw_on_screen(g);
    step_anim(g);
}

ROUTINE(gravity_beetle_intro_begin) {
    add_obj8(g, 0x39u, -1);
    if (obj8(g, 0x39u) == 0u) {
        uint8_t index = 0x1Fu;
        do {
            set_ram8(g, 0x1CAC0u + index, ram8(g, 0x0480u + index));
            index = index - 1u;
        } while ((index & 0x80u) == 0u);
        set_obj8(g, OBJ_STEP, 2u);
    }
}

ROUTINE(gravity_beetle_intro_drop) {
    uint16_t second = g->y;
    move_object(g);
    uint8_t index = 0u;
    if (((uint16_t)((ram16(g, WRAM_CAMERA_Y) + 0x0098u) - obj16(g, OBJ_Y)) & 0x8000u) == 0u) {
        index = second;
    } else {
        collide_terrain(g);
        if ((obj8(g, OBJ_TERRAIN_TOUCH) & 4u) == 0u) {
            index = (uint8_t)g->y;
        } else {
            set_obj8(g, OBJ_STEP, 4u);
            set_obj8(g, 0x39u, 0x14u);
            index = (uint8_t)g->y;
        }
    }
    g->y = index;
}

ROUTINE(gravity_beetle_intro_land) {
    if (obj8(g, 0x39u) != 0u) {
        add_obj8(g, 0x39u, -1);
        return;
    }
    start_anim(g, 0x0Du);
    set_obj8(g, OBJ_STEP, 6u);
}

ROUTINE(gravity_beetle_intro_pose) {
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u) {
        set_obj8(g, OBJ_STEP, 8u);
        set_obj8(g, 0x39u, 2u);
    }
}

ROUTINE(gravity_beetle_intro_fill_health) {
    uint16_t second = g->y;
    add_obj8(g, 0x39u, -1);
    uint8_t index = 0u;
    if (obj8(g, 0x39u) != 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, 0x39u, 2u);
        if ((obj8(g, OBJ_HEALTH) & 0x7Fu) != 0x20u) {
            set_obj8(g, OBJ_HEALTH, ((obj8(g, OBJ_HEALTH) & 0x7Fu) + 1u) | 0x80u);
            play_sound_centred(g, 0x15u);
            return;
        }
        set_obj8(g, OBJ_STATE, 2u);
        gravity_beetle_begin_hops(g);
        player_end_scene_wait(g);
        if (ram8(g, WRAM_BOSS_MUSIC_ON) == 0u) {
            index = second;
        } else {
            set_a8(g, 0x1Au);
            sound_play_song_long(g);
            index = (uint8_t)g->y;
        }
    }
    g->y = index;
}

ROUTINE(gravity_beetle_run) {
    end_if_player_dead(g);
    blink_boss_after_hit(g);
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: gravity_beetle_hop(g); break;
    case 2u: gravity_beetle_dash(g); break;
    case 4u: gravity_beetle_fire_one(g); break;
    case 6u: gravity_beetle_fire_two(g); break;
    case 8u: gravity_beetle_black_hole(g); break;
    case 0x0Au: gravity_beetle_flinch(g); break;
    case 0x0Cu: gravity_beetle_flinch_from_dash(g); break;
    default: break;
    }
    take_shot_hits(g);
    uint16_t second = g->y;
    uint8_t index_2 = 0u;
    if (!g->n) {
        if (g->v) {
            gravity_beetle_check_ray_splasher_hit(g);
            if (!g->c) {
                index_2 = second;
            } else if (obj8(g, OBJ_HEALTH) == 0u) {
                set_obj8(g, OBJ_STATE, 4u);
                set_obj8(g, OBJ_SUB_STATE, 0u);
                set_obj8(g, OBJ_STEP, 0u);
                set_obj8(g, 0x3Au, 0u);
                set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | obj8(g, 0x38u));
                start_anim(g, 0x0Cu);
                index_2 = (uint8_t)g->y;
            } else {
                set_obj8(g, OBJ_SUB_STATE, 0x0Cu);
                start_anim(g, 0x0Cu);
                index_2 = (uint8_t)g->y;
            }
        } else if (!g->z) {
            gravity_beetle_check_ray_splasher_hit(g);
            uint8_t index = 0u;
            if (!g->c) {
                index = second;
            } else {
                set_obj8(g, 0x39u, 0x1Eu);
                if (obj8(g, OBJ_FLOOR_SNAP_OFF) != 0u) {
                    set_obj8(g, OBJ_X_SPEED, 0u);
                    set_obj8(g, OBJ_X_SPEED + 1u, 0u);
                    set_obj8(g, OBJ_Y_SPEED, 0u);
                    set_obj8(g, OBJ_Y_SPEED + 1u, 0u);
                }
                set_obj8(g, OBJ_SUB_STATE, 0x0Au);
                start_anim(g, 0x0Cu);
                index = (uint8_t)g->y;
            }
            play_sound_here(g, 0x21u);
            set_obj8(g, 0x37u, 0x3Cu);
            set_obj8(g, OBJ_WEAKNESS, 1u);
            set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xF1u);
            index_2 = index;
        } else if (obj8(g, OBJ_HEALTH) == 0u) {
            set_obj8(g, OBJ_STATE, 4u);
            set_obj8(g, OBJ_SUB_STATE, 0u);
            set_obj8(g, OBJ_STEP, 0u);
            set_obj8(g, 0x3Au, 0u);
            set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | obj8(g, 0x38u));
            start_anim(g, 0x0Cu);
            index_2 = (uint8_t)g->y;
        } else {
            hurt_player_on_touch(g);
            index_2 = (uint8_t)g->y;
        }
        set_ram8(g, WRAM_SCENE_VARS + 1u, obj8(g, OBJ_STATE));
        set_ram8(g, WRAM_SCENE_VARS + 2u, obj8(g, OBJ_SUB_STATE));
        set_ram8(g, WRAM_SCENE_VARS + 3u, obj8(g, OBJ_STEP));
        draw_on_screen(g);
        g->y = index_2;
        step_anim(g);
        return;
    }
    set_obj8(g, OBJ_STATE, 4u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
    set_obj8(g, 0x3Au, 0u);
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | obj8(g, 0x38u));
    start_anim(g, 0x0Cu);
    index_2 = (uint8_t)g->y;
    set_ram8(g, WRAM_SCENE_VARS + 1u, obj8(g, OBJ_STATE));
    set_ram8(g, WRAM_SCENE_VARS + 2u, obj8(g, OBJ_SUB_STATE));
    set_ram8(g, WRAM_SCENE_VARS + 3u, obj8(g, OBJ_STEP));
    draw_on_screen(g);
    g->y = index_2;
    step_anim(g);
}

ROUTINE(gravity_beetle_check_ray_splasher_hit) {
    if (ram8(g, WRAM_HIT_SHOT_TYPE) != 0x0Bu && ram8(g, WRAM_HIT_SHOT_TYPE) != 0x14u && ram8(g, WRAM_HIT_SHOT_TYPE) != 0x1Cu) {
        g->c = false;
        return;
    }
    g->c = true;
}

ROUTINE(gravity_beetle_hop) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: gravity_beetle_hop_begin(g); break;
    case 2u: gravity_beetle_hop_crouch(g); break;
    case 4u: gravity_beetle_hop_fly(g); break;
    case 6u: gravity_beetle_hop_land(g); break;
    case 8u: gravity_beetle_hop_wait_for_player(g); break;
    default: break;
    }
}

ROUTINE(gravity_beetle_hop_begin) {
    if (ram8(g, WRAM_PLAYER_SUB_STATE) == 0x74u) {
        set_obj8(g, OBJ_STEP, 8u);
        set_obj8(g, 0x39u, 0x1Eu);
        start_anim(g, 0x0Du);
        return;
    }
    set_obj16(g, OBJ_X_SPEED, 0x0100u);
    set_obj16(g, OBJ_Y_SPEED, 0x0400u);
    set_obj8(g, OBJ_STEP, 2u);
    if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
        set_obj8(g, OBJ_X_SPEED + 1u, 0xFFu);
    }
    if (ram8(g, 0x1CD90u) != 0u) {
        set_obj8(g, OBJ_Y_SPEED + 1u, 6u);
    }
    set_obj8(g, OBJ_Y_ACCEL, 0x40u);
    g->a = 0x0402u;
    set_anim(g);
}

ROUTINE(gravity_beetle_hop_crouch) {
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, OBJ_FLOOR_SNAP_OFF, 1u);
        move_brake_both(g);
        set_obj8(g, OBJ_STEP, 4u);
        set_obj8(g, 0x39u, 0u);
        start_anim(g, 3u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(gravity_beetle_hop_fly) {
    uint16_t second = g->y;
    move_brake_both(g);
    uint8_t index = 0u;
    if (obj8(g, 0x39u) != 0u) {
        index = second;
    } else if ((obj8(g, OBJ_Y_SPEED + 1u) & 0x80u) == 0u) {
        index = second;
    } else {
        add_obj8(g, 0x39u, 1);
        set_obj8(g, OBJ_Y_ACCEL, 0x20u);
        start_anim(g, 4u);
        index = (uint8_t)g->y;
    }
    g->y = index;
    collide_terrain(g);
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 4u) == 0u) {
        if ((obj8(g, OBJ_TERRAIN_TOUCH) & 3u) != 0u) {
            set_obj8(g, OBJ_X_SPEED + 1u, 0u);
        }
        return;
    }
    set_obj8(g, OBJ_STEP, 6u);
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0u);
    set_a8(g, 0x14u);
    g->x = 2u;
    g->y = 1u;
    start_shake_y_with(g);
    set_obj8(g, 0x39u, 0x0Au);
    play_sound_centred(g, 0x48u);
    start_anim(g, 5u);
    set_ram16(g, 0u, 0x0018u);
    set_ram16(g, 2u, 0x0018u);
    set_ram16(g, 4u, 0u);
    set_ram16(g, 6u, 0x00C0u);
    spawn_moving_smoke(g);
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) ^ 0x40u);
    spawn_moving_smoke(g);
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) ^ 0x40u);
}

ROUTINE(gravity_beetle_hop_land) {
    uint16_t second = g->y;
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        add_obj8(g, 0x3Au, -1);
        if (obj8(g, 0x3Au) != 0u) {
            object_face_player(g);
            start_anim(g, 0u);
            index = (uint8_t)g->y;
        } else {
            set_obj8(g, OBJ_STEP, 0u);
            object_face_player(g);
            random(g);
            if (((uint8_t)g->a & 3u) != 0u && ram8(g, 0x1CD90u) == 0u) {
                if ((int8_t)(obj8(g, OBJ_HEALTH) - 0x10u) < 0 && obj8(g, OBJ_X) >= 0x50u && obj8(g, OBJ_X) < 0xB0u) {
                    set_obj8(g, OBJ_SUB_STATE, 8u);
                    set_obj8(g, OBJ_STEP, 0u);
                    index = second;
                } else {
                    random(g);
                    set_obj8(g, OBJ_SUB_STATE, (((uint8_t)g->a & 1u) << 1) + 4u);
                    index = second;
                }
            } else {
                set_obj8(g, OBJ_SUB_STATE, 2u);
                set_obj8(g, OBJ_WEAKNESS, 0x0Du);
                set_ram8(g, WRAM_SCENE_VARS + 4u, 0x0Du);
                start_anim(g, 8u);
                index = (uint8_t)g->y;
            }
        }
    }
    g->y = index;
}

ROUTINE(gravity_beetle_hop_wait_for_player) {
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u) {
        add_obj8(g, 0x39u, -1);
        if (obj8(g, 0x39u) == 0u) {
            set_obj8(g, OBJ_STEP, 0u);
        }
    }
}

ROUTINE(gravity_beetle_dash) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: gravity_beetle_dash_wind_up(g); break;
    case 2u: gravity_beetle_dash_run(g); break;
    case 4u: gravity_beetle_dash_toss(g); break;
    case 6u: gravity_beetle_dash_cool_down(g); break;
    default: break;
    }
}

ROUTINE(gravity_beetle_dash_wind_up) {
    uint16_t second = g->y;
    boss_glow_rotate_colours(g);
    uint8_t index = 0u;
    uint8_t value = 0u;
    uint8_t value_2 = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        value = high_byte(g->a);
        value_2 = obj8(g, OBJ_FRAME_FLAGS);
        index = second;
    } else {
        set_obj8(g, OBJ_STEP, 2u);
        set_obj8(g, OBJ_DAMAGE, 6u);
        start_anim(g, 9u);
        set_obj16(g, OBJ_HITBOX, (uint16_t)GRAVITY_BEETLE_DASH_WIND_UP_DATA);
        set_obj16(g, OBJ_X_SPEED, 0x0400u);
        set_obj16(g, OBJ_Y_SPEED, 0u);
        if ((obj8(g, OBJ_ATTR) & 0x40u) != 0u) {
            value = 4u;
            value_2 = obj8(g, OBJ_ATTR);
            index = (uint8_t)g->y;
        } else {
            set_obj8(g, OBJ_X_SPEED + 1u, 0xFCu);
            value = 4u;
            value_2 = 0xFCu;
            index = (uint8_t)g->y;
        }
    }
    g->a = (value << 8) | value_2;
    g->y = index;
}

ROUTINE(gravity_beetle_dash_run) {
    boss_glow_rotate_colours(g);
    move_object(g);
    gravity_beetle_spawn_dash_dust(g);
    if ((ram8(g, WRAM_FRAME_COUNTER) & 7u) == 0u) {
        play_sound_here(g, 0x73u);
    }
    if (ram8(g, 0x1CD90u) != 0u) {
        gravity_beetle_spawn_dust_for_hole(g);
    } else {
        gravity_beetle_spawn_debris(g);
    }
    collide_terrain(g);
    uint16_t second = g->y;
    uint16_t index = 0u;
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 3u) != 0u) {
        set_obj8(g, OBJ_STEP, 4u);
        start_anim(g, 0x0Au);
        index = g->y;
    } else {
        set_obj16(g, OBJ_HITBOX, (uint16_t)GRAVITY_BEETLE_DASH_RUN_DATA);
        g->x = 0x09D8u;
        check_overlap(g);
        set_obj16(g, OBJ_HITBOX, (uint16_t)GRAVITY_BEETLE_DASH_WIND_UP_DATA);
        if (!g->c) {
            index = (uint8_t)second;
        } else {
            gravity_beetle_spawn_player_toss(g);
            set_obj8(g, OBJ_STEP, 4u);
            start_anim(g, 0x0Au);
            index = g->y;
        }
    }
    g->y = index;
}

ROUTINE(gravity_beetle_dash_toss) {
    uint16_t second = g->y;
    boss_glow_rotate_colours(g);
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        index = second;
    } else {
        set_obj8(g, OBJ_STEP, 6u);
        start_anim(g, 0u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(gravity_beetle_dash_cool_down) {
    boss_glow_restore_colours(g);
    if (!g->c) {
        gravity_beetle_begin_hops(g);
        set_obj8(g, OBJ_WEAKNESS, 0x14u);
        set_ram8(g, WRAM_SCENE_VARS + 4u, 0x14u);
        set_obj8(g, OBJ_HITBOX, 6u);
        set_obj8(g, OBJ_HITBOX + 1u, 0xEDu);
    }
}

ROUTINE(gravity_beetle_fire_one) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: gravity_beetle_fire_one_begin(g); break;
    case 2u: gravity_beetle_fire_one_shoot(g); break;
    case 4u: gravity_beetle_fire_one_end(g); break;
    default: break;
    }
}

ROUTINE(gravity_beetle_fire_one_begin) {
    start_anim(g, 6u);
    set_obj8(g, OBJ_STEP, 2u);
}

ROUTINE(gravity_beetle_fire_one_shoot) {
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x40u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        gravity_beetle_spawn_ball_ahead(g);
        set_obj8(g, OBJ_STEP, 4u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(gravity_beetle_fire_one_end) {
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        return;
    }
    start_anim(g, 0u);
    gravity_beetle_begin_hops(g);
}

ROUTINE(gravity_beetle_fire_two) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: gravity_beetle_fire_two_begin(g); break;
    case 2u: gravity_beetle_fire_two_shoot_ahead(g); break;
    case 4u: gravity_beetle_fire_two_shoot_up(g); break;
    case 6u: gravity_beetle_fire_two_end(g); break;
    default: break;
    }
}

ROUTINE(gravity_beetle_fire_two_begin) {
    start_anim(g, 7u);
    set_obj8(g, OBJ_STEP, 2u);
}

ROUTINE(gravity_beetle_fire_two_shoot_ahead) {
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x40u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, 0x39u, obj8(g, OBJ_FRAME_FLAGS));
        gravity_beetle_spawn_ball_ahead(g);
        set_obj8(g, OBJ_STEP, 4u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(gravity_beetle_fire_two_shoot_up) {
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x40u) == 0u) {
        set_obj8(g, 0x39u, 0u);
        return;
    }
    if (obj8(g, 0x39u) != 0u) {
        return;
    }
    gravity_beetle_spawn_ball_up(g);
    set_obj8(g, OBJ_STEP, 6u);
}

ROUTINE(gravity_beetle_fire_two_end) {
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        return;
    }
    start_anim(g, 0u);
    gravity_beetle_begin_hops(g);
}

ROUTINE(gravity_beetle_black_hole) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: gravity_beetle_black_hole_begin(g); break;
    case 2u: gravity_beetle_black_hole_throw(g); break;
    case 4u: gravity_beetle_black_hole_end(g); break;
    default: break;
    }
}

ROUTINE(gravity_beetle_black_hole_begin) {
    set_obj8(g, OBJ_STEP, 2u);
    start_anim(g, 0x0Bu);
}

ROUTINE(gravity_beetle_black_hole_throw) {
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x40u) != 0u) {
        gravity_beetle_spawn_black_hole(g);
        set_obj8(g, OBJ_STEP, 4u);
        set_ram8(g, 0x1CD90u, 4u);
    }
}

ROUTINE(gravity_beetle_black_hole_end) {
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        return;
    }
    start_anim(g, 0u);
    gravity_beetle_begin_hops(g);
}

ROUTINE(gravity_beetle_flinch) {
    if (obj8(g, OBJ_FLOOR_SNAP_OFF) != 0u) {
        move_brake_both(g);
        collide_terrain(g);
        return;
    }
    add_obj8(g, 0x39u, -1);
    if (obj8(g, 0x39u) != 0u) {
        return;
    }
    set_obj8(g, 0x37u, 0x5Au);
    gravity_beetle_begin_hops(g);
}

ROUTINE(gravity_beetle_flinch_from_dash) {
    uint8_t index = 0x1Eu;
    do {
        set_ram16(g, 0x0480u + index, ram16(g, 0x1CAC0u + index));
        index = index - 2u;
    } while ((index & 0x80u) == 0u);
    set_ram8(g, WRAM_PALETTE_DIRTY, 1u);
    set_obj8(g, OBJ_DAMAGE, 3u);
    set_obj8(g, OBJ_WEAKNESS, 0x14u);
    set_ram8(g, WRAM_SCENE_VARS + 4u, 0x14u);
    set_obj8(g, OBJ_HITBOX, 6u);
    set_obj8(g, OBJ_HITBOX + 1u, 0xEDu);
    gravity_beetle_begin_hops(g);
}

ROUTINE(gravity_beetle_unused_return) {
    (void)g;
}

ROUTINE(gravity_beetle_defeat) {
    g->x = obj8(g, 0x3Au);
    switch (obj8(g, 0x3Au)) {
    case 0u: gravity_beetle_defeat_begin(g); break;
    case 2u: gravity_beetle_defeat_explode(g); break;
    case 4u: gravity_beetle_defeat_end(g); break;
    default: break;
    }
}

ROUTINE(gravity_beetle_defeat_begin) {
    uint16_t second = g->y;
    uint8_t index = 0x1Fu;
    do {
        set_ram8(g, 0x0480u + index, ram8(g, 0x1CAC0u + index));
        index = index - 1u;
    } while ((index & 0x80u) == 0u);
    set_ram8(g, WRAM_PALETTE_DIRTY, 1u);
    set_obj8(g, OBJ_PARAM, 0u);
    boss_death_begin(g);
    set_obj8(g, 0x39u, 0x46u);
    g->y = second;
    gravity_beetle_defeat_explode(g);
}

ROUTINE(gravity_beetle_defeat_explode) {
    if (obj8(g, 0x39u) != 0u) {
        add_obj8(g, 0x39u, -1);
        draw_on_screen(g);
        return;
    }
    boss_explode(g);
    if ((obj8(g, 0x34u) & 0x80u) != 0u) {
        add_obj8(g, 0x3Au, 1);
        add_obj8(g, 0x3Au, 1);
    }
}

ROUTINE(gravity_beetle_defeat_end) {
    uint16_t second = g->y;
    set_ram8(g, WRAM_MESSAGE_STATE, ram8(g, WRAM_MESSAGE_STATE) & 0x7Fu);
    check_stage_12(g);
    uint8_t index = 0u;
    if (g->z) {
        end_rematch(g);
        set_ram8(g, WRAM_REMATCHES_WON, ram8(g, WRAM_REMATCHES_WON) | 0x20u);
        index = (uint8_t)g->y;
    } else {
        set_ram8(g, WRAM_WEAPON_ENERGY + 10u, 0xFFu);
        add_ram8(g, WRAM_STAGE_END, 1);
        index = second;
    }
    g->y = index;
    remove_object(g);
}

ROUTINE(boss_glow_rotate_colours_long) {
    boss_glow_rotate_colours(g);
}

ROUTINE(boss_glow_rotate_colours) {
    set_ram16(g, 0u, ram16(g, 0x049Eu));
    uint8_t index = 0x1Au;
    do {
        set_ram16(g, 0x0484u + index, ram16(g, 0x0482u + index));
        index = index - 2u;
    } while ((index & 0x80u) == 0u);
    set_ram16(g, 0x0482u, ram16(g, 0u));
    set_ram8(g, WRAM_PALETTE_DIRTY, 1u);
    g->a = (ram8(g, 1u) << 8) | 1u;
}

ROUTINE(boss_glow_restore_colours_long) {
    boss_glow_restore_colours(g);
}

ROUTINE(boss_glow_restore_colours) {
    set_ram16(g, 8u, 0x0010u);
    g->x = 0x0180u;
    step_palette_to_target(g);
    g->y = (uint8_t)g->y;
}

ROUTINE(gravity_beetle_spawn_dash_dust) {
    add_obj8(g, 0x35u, 1);
    uint8_t index = 0u;
    if (obj8(g, 0x35u) != 4u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, 0x35u, 0u);
        set_ram16(g, 0u, 0x001Cu);
        set_ram16(g, 2u, 0x0018u);
        set_ram16(g, 4u, 0u);
        set_ram16(g, 6u, 0x00C0u);
        spawn_moving_smoke(g);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(gravity_beetle_begin_hops) {
    object_face_player(g);
    random(g);
    uint8_t value = 0u;
    if (((uint8_t)g->a & 3u) != 0u) {
        value = (uint8_t)g->a & 3u;
    } else {
        value = ((uint8_t)g->a & 3u) + 1u;
    }
    set_obj8(g, 0x3Au, value);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
}

ROUTINE(gravity_beetle_spawn_player_toss) {
    find_enemy_shot_slot(g);
    uint16_t value = 0u;
    if (!g->z) {
        value = g->a;
    } else {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x22u);
        set_near8(g, g->x + OBJ_WEAKNESS, 2u);
        set_near8(g, g->x + OBJ_PARAM, 0u);
        set_near16(g, g->x + OBJ_X, ram16(g, WRAM_PLAYER_X));
        set_near16(g, g->x + OBJ_Y, ram16(g, WRAM_PLAYER_Y));
        set_near16(g, g->x + 0x38u, g->dp);
        value = g->dp;
    }
    g->a = value;
}

ROUTINE(gravity_beetle_spawn_ball_ahead) {
    uint16_t second = g->y;
    find_enemy_shot_slot(g);
    uint16_t slot = g->x;
    uint16_t index_2 = 0u;
    uint8_t value = 0u;
    uint8_t value_2 = 0u;
    if (!g->z) {
        value = high_byte(g->a);
        value_2 = (uint8_t)g->a;
        index_2 = second;
    } else {
        gravity_beetle_init_shot(g);
        set_near8(g, slot + OBJ_PARAM, 2u);
        uint16_t index = 0u;
        if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
            index = 0u;
        } else {
            index = 2u;
        }
        set_near16(g, slot + OBJ_Y_SPEED, 0u);
        set_near16(g, slot + OBJ_X_SPEED, rom16(g, GRAVITY_BEETLE_SPAWN_BALL_AHEAD_DATA_2 + index));
        set_near16(g, slot + OBJ_X, obj16(g, OBJ_X) + rom16(g, GRAVITY_BEETLE_SPAWN_BALL_AHEAD_DATA + index));
        set_near16(g, slot + OBJ_Y, obj16(g, OBJ_Y) - 0x000Bu);
        value = high_byte(near16(g, slot + OBJ_Y));
        value_2 = near16(g, slot + OBJ_Y);
        index_2 = index;
    }
    g->a = (value << 8) | value_2;
    g->y = (uint8_t)index_2;
}

ROUTINE(gravity_beetle_spawn_ball_up) {
    uint16_t second = g->y;
    find_enemy_shot_slot(g);
    uint16_t slot = g->x;
    uint16_t index = 0u;
    uint8_t value = 0u;
    uint8_t value_2 = 0u;
    if (!g->z) {
        value = high_byte(g->a);
        value_2 = (uint8_t)g->a;
        index = second;
    } else {
        gravity_beetle_init_shot(g);
        set_near8(g, slot + OBJ_PARAM, 2u);
        uint16_t index_2 = 0u;
        if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
            index_2 = 0u;
        } else {
            index_2 = 2u;
        }
        set_near16(g, slot + OBJ_X_SPEED, 0u);
        set_near16(g, slot + OBJ_Y_SPEED, 0x0300u);
        set_near16(g, slot + OBJ_X, obj16(g, OBJ_X) + rom16(g, GRAVITY_BEETLE_SPAWN_BALL_UP_DATA + index_2));
        set_near16(g, slot + OBJ_Y, obj16(g, OBJ_Y) - 0x0013u);
        value = high_byte(near16(g, slot + OBJ_Y));
        value_2 = near16(g, slot + OBJ_Y);
        index = index_2;
    }
    g->a = (value << 8) | value_2;
    g->y = (uint8_t)index;
}

ROUTINE(gravity_beetle_spawn_black_hole) {
    uint16_t second = g->y;
    find_enemy_shot_slot(g);
    uint16_t slot = g->x;
    uint8_t value = 0u;
    uint8_t value_2 = 0u;
    if (!g->z) {
        value = high_byte(g->a);
        value_2 = (uint8_t)g->a;
    } else {
        gravity_beetle_init_shot(g);
        set_near8(g, slot + OBJ_PARAM, 4u);
        set_near16(g, slot + OBJ_X, obj16(g, OBJ_X));
        set_near16(g, slot + OBJ_Y, obj16(g, OBJ_Y) - 0x0020u);
        set_near16(g, slot + OBJ_Y_SPEED, 0x0200u);
        value = 2u;
        value_2 = 0u;
    }
    g->a = (value << 8) | value_2;
    g->y = (uint8_t)second;
}

ROUTINE(gravity_beetle_init_shot) {
    set_near8(g, g->x, near8(g, g->x) + 1u);
    set_near8(g, g->x + OBJ_TYPE, 0x22u);
    set_near8(g, g->x + OBJ_STATE, 0u);
    set_near8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
    set_near8(g, g->x + OBJ_WEAKNESS, 2u);
    set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET) + 1u);
    set_near8(g, g->x + OBJ_ATTR, (obj8(g, OBJ_ATTR) | obj8(g, 0x38u)) + 2u);
    set_near16(g, g->x + 0x38u, g->dp);
}

ROUTINE(gravity_beetle_spawn_debris) {
    uint8_t index = 0u;
    if ((ram8(g, WRAM_FRAME_COUNTER) & 3u) != 0u) {
        index = (uint8_t)g->y;
    } else {
        random(g);
        uint8_t value = (uint8_t)g->a & 3u;
        set_ram8(g, 0u, rom8(g, GRAVITY_BEETLE_SPAWN_DEBRIS_DATA + value));
        find_effect_slot(g);
        uint16_t slot = g->x;
        if (!g->z) {
            index = value;
        } else {
            gravity_beetle_init_effect(g);
            set_near8(g, slot + OBJ_TYPE, 0x2Bu);
            index = (uint8_t)g->y;
        }
    }
    g->y = index;
}

ROUTINE(gravity_beetle_spawn_dust_for_hole) {
    uint8_t index = 0u;
    if ((ram8(g, WRAM_FRAME_COUNTER) & 3u) != 0u) {
        index = (uint8_t)g->y;
    } else {
        random(g);
        uint8_t value = (uint8_t)g->a & 3u;
        set_ram8(g, 0u, rom8(g, GRAVITY_BEETLE_SPAWN_DEBRIS_DATA + value));
        find_effect_slot(g);
        uint16_t slot = g->x;
        if (g->z) {
            gravity_beetle_init_effect(g);
            set_near8(g, slot + OBJ_TYPE, 0x23u);
            set_near8(g, slot + OBJ_PARAM, 2u);
            return;
        }
        index = value;
    }
    g->y = index;
}

ROUTINE(gravity_beetle_init_effect) {
    set_near8(g, g->x, 1u);
    set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET) + 1u);
    set_near8(g, g->x + OBJ_LAYER, 2u);
    set_near8(g, g->x + OBJ_PARAM, ram8(g, 0u));
    set_near8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
    set_near8(g, g->x + OBJ_ATTR, (obj8(g, OBJ_ATTR) | obj8(g, 0x38u)) + 2u);
    uint16_t index = 0u;
    if ((near8(g, g->x + OBJ_ATTR) & 0x40u) == 0u) {
        index = 0xFFE0u;
    } else {
        index = 0x0020u;
    }
    set_ram16(g, 0x0Cu, 0u);
    set_near16(g, g->x + OBJ_X, index + obj16(g, OBJ_X));
    set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y) + 0x0018u);
    g->y = index;
}

ROUTINE(gravity_beetle_set_up_hole_window) {
    reg_write8(g, WH0, 0xFFu);
    reg_write8(g, WH1, 0u);
    set_ram8(g, WRAM_MESSAGE_STATE, ram8(g, WRAM_MESSAGE_STATE) | 0x80u);
    set_ram8(g, WRAM_WINDOW_BG12, 0x22u);
    set_ram8(g, WRAM_WINDOW_BG34, 0u);
    set_ram8(g, WRAM_WINDOW_OBJ, 0u);
    reg_write8(g, TMW, 3u);
    set_ram8(g, WRAM_WINDOW_MAIN, 3u);
    uint8_t own_bank = g->db;
    copy_bytes(g, 0x000000u + 0x08EDu, 0x060000u + (uint16_t)GRAVITY_BEETLE_SET_UP_HOLE_WINDOW_DATA, 0x000Eu);
    g->db = 0u;
    copy_bytes(g, 0x7F0000u + 0xE000u, 0x060000u + (uint16_t)GRAVITY_BEETLE_SET_UP_HOLE_WINDOW_DATA_2, 8u);
    g->db = 0x7Fu;
    g->db = own_bank;
    uint16_t index = 0x0072u;
    do {
        set_ram16(g, 0x1E100u + index, 0xFFFFu);
        set_ram16(g, 0x1E200u + index, 0u);
        index = index - 2u;
    } while ((index & 0x8000u) == 0u);
    set_ram16(g, WRAM_PALETTE, 0u);
    set_ram8(g, 0x08EDu, 0u);
    set_ram8(g, 0x08F4u, 0u);
    g->y = 8u;
}
