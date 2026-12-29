#include "helpers.h"

ROUTINE(update_tunnel_rhino) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: tunnel_rhino_start(g); break;
    case 2u: tunnel_rhino_run(g); break;
    case 4u: tunnel_rhino_defeat(g); break;
    case 6u: tunnel_rhino_caught(g); break;
    case 8u: tunnel_rhino_resume(g); break;
    case 0x0Au: tunnel_rhino_stunned(g); break;
    default: break;
    }
}

ROUTINE(tunnel_rhino_caught) {
    if ((obj8(g, 0x33u) & 0x80u) == 0u) {
        add_obj8(g, OBJ_INVULNERABLE, -1);
        if (obj8(g, OBJ_INVULNERABLE) != 0u) {
            tunnel_rhino_run(g);
            return;
        }
    }
    run_gravity_well_catch(g);
}

ROUTINE(tunnel_rhino_resume) {
    set_obj8(g, OBJ_STATE, 2u);
    tunnel_rhino_run(g);
}

ROUTINE(tunnel_rhino_stunned) {
    run_enemy_stun_undrawn(g);
    if (obj8(g, OBJ_STATE) != 4u) {
        tunnel_rhino_run(g);
        return;
    }
    set_obj8(g, OBJ_STATE, 4u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
    set_obj8(g, 0x3Au, 0u);
    start_anim(g, 0x0Au);
    set_ram8(g, WRAM_SCENE_VARS + 1u, obj8(g, OBJ_STATE));
    set_ram8(g, WRAM_SCENE_VARS + 2u, obj8(g, OBJ_SUB_STATE));
    set_ram8(g, WRAM_SCENE_VARS + 3u, obj8(g, OBJ_STEP));
    draw_on_screen(g);
    step_anim(g);
}

ROUTINE(tunnel_rhino_start) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: tunnel_rhino_start_check_beaten(g); break;
    case 2u: tunnel_rhino_start_set_up(g); break;
    case 4u: tunnel_rhino_intro(g); break;
    default: break;
    }
}

ROUTINE(tunnel_rhino_start_check_beaten) {
    uint8_t index_2 = 0u;
    if (ram8(g, WRAM_STAGE) == 0x0Cu) {
        if (ram8(g, WRAM_STAGE_KEPT_FLAGS) != 0x0Au) {
            remove_object(g);
            return;
        }
        if (ram8(g, WRAM_PLAYER_SUB_STATE) != 0u) {
            index_2 = (uint8_t)g->y;
            g->y = index_2;
            return;
        }
    } else if ((ram8(g, WRAM_WEAPON_ENERGY + 14u) & 0x40u) != 0u) {
        tunnel_rhino_defeat_end(g);
        return;
    }
    player_enter_door(g);
    set_ram8(g, WRAM_SCENE_VARS + 1u, 0u);
    set_ram8(g, WRAM_SCENE_VARS + 2u, 0u);
    set_ram8(g, WRAM_SCENE_VARS + 3u, 0u);
    set_obj8(g, OBJ_SUB_STATE, 2u);
    set_a8(g, 0x5Du);
    sound_upload_long(g);
    uint8_t index = 0u;
    if (ram8(g, WRAM_BOSS_MUSIC_ON) == 0u) {
        index = (uint8_t)g->y;
    } else {
        set_a8(g, 0x27u);
        sound_play_song_long(g);
        index = (uint8_t)g->y;
    }
    if (ram8(g, WRAM_STAGE) != 0x0Cu) {
        index_2 = index;
    } else {
        set_ram8(g, WRAM_SECTION_DATA, 0x0Au);
        start_load_section_sprites_long(g);
        index_2 = index;
    }
    g->y = index_2;
}

ROUTINE(tunnel_rhino_start_set_up) {
    uint16_t second = g->y;
    if (ram8(g, WRAM_GAME_SUB_STEP + 6u) != 0u || (ram8(g, WRAM_PLAYER_TERRAIN_TOUCH) & 4u) == 0u) {
        return;
    }
    uint8_t index = 0x1Eu;
    do {
        set_ram16(g, 0x04A0u + index, ram16(g, 0x0480u + index));
        index = index - 2u;
    } while ((index & 0x80u) == 0u);
    set_ram8(g, WRAM_PALETTE_DIRTY, 1u);
    init_object(g);
    set_ram8(g, WRAM_SCENE_VARS + 4u, obj8(g, OBJ_WEAKNESS));
    set_obj8(g, OBJ_HEALTH, 0u);
    set_obj8(g, 0x3Bu, 0u);
    set_obj8(g, 0x37u, 0u);
    set_obj8(g, 0x35u, 0u);
    set_obj8(g, OBJ_DAMAGE, 3u);
    set_obj8(g, OBJ_LAYER, 6u);
    set_obj8(g, OBJ_ATTR, 0x29u);
    set_obj8(g, 0x38u, 0x29u);
    object_face_player(g);
    set_obj16(g, OBJ_X, ram16(g, WRAM_CAMERA_X) + 0x00D0u);
    set_obj16(g, OBJ_Y, ram16(g, WRAM_CAMERA_Y) - 0x0020u);
    set_obj16(g, OBJ_Y_SPEED, 0xFD00u);
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)TUNNEL_RHINO_START_SET_UP_DATA);
    set_ram16(g, WRAM_BOSS_OBJECT, g->dp);
    set_obj8(g, OBJ_SUB_STATE, 4u);
    set_obj8(g, OBJ_STEP, 0u);
    set_obj8(g, OBJ_STATE, 0u);
    g->a = (high_byte(g->dp) << 8) | 4u;
    g->y = second;
    tunnel_rhino_intro(g);
}

ROUTINE(tunnel_rhino_intro) {
    g->x = obj8(g, OBJ_STEP);
    switch (obj8(g, OBJ_STEP)) {
    case 0u: tunnel_rhino_intro_begin(g); break;
    case 2u: tunnel_rhino_intro_drop(g); break;
    case 4u: tunnel_rhino_intro_land(g); break;
    case 6u: tunnel_rhino_intro_pose(g); break;
    case 8u: tunnel_rhino_intro_fill_health(g); break;
    default: break;
    }
    draw_on_screen(g);
    step_anim(g);
}

ROUTINE(tunnel_rhino_intro_begin) {
    start_anim(g, 8u);
    set_obj8(g, OBJ_STEP, 2u);
    uint8_t index = 0x1Fu;
    do {
        set_ram8(g, 0x1CAC0u + index, ram8(g, 0x0480u + index));
        index = index - 1u;
    } while ((index & 0x80u) == 0u);
}

ROUTINE(tunnel_rhino_intro_drop) {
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

ROUTINE(tunnel_rhino_intro_land) {
    if (obj8(g, 0x39u) != 0u) {
        add_obj8(g, 0x39u, -1);
        return;
    }
    start_anim(g, 0x0Bu);
    set_obj8(g, OBJ_STEP, 6u);
}

ROUTINE(tunnel_rhino_intro_pose) {
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u) {
        set_obj8(g, OBJ_STEP, 8u);
        set_obj8(g, 0x39u, 2u);
    }
}

ROUTINE(tunnel_rhino_intro_fill_health) {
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
        set_obj8(g, OBJ_SUB_STATE, 0u);
        set_obj8(g, OBJ_STEP, 0u);
        set_obj8(g, 0x36u, 0u);
        set_obj8(g, 0x39u, 0x1Eu);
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

ROUTINE(tunnel_rhino_run) {
    end_if_player_dead(g);
    blink_boss_after_hit(g);
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: tunnel_rhino_charge(g); break;
    case 2u: tunnel_rhino_glow_charge(g); break;
    case 4u: tunnel_rhino_big_drills(g); break;
    case 6u: tunnel_rhino_small_drills(g); break;
    case 8u: tunnel_rhino_flinch(g); break;
    case 0x0Au: tunnel_rhino_flinch_from_glow(g); break;
    case 0x0Cu: tunnel_rhino_rest(g); break;
    default: break;
    }
    if (obj8(g, 0x36u) == 0u) {
        tunnel_rhino_free_player(g);
    }
    take_shot_hits(g);
    uint8_t index_2 = 0u;
    if (!g->n) {
        uint8_t index = 0u;
        if (g->z) {
            index = (uint8_t)g->y;
        } else {
            tunnel_rhino_take_hit(g);
            index = (uint8_t)g->y;
        }
        if (obj8(g, OBJ_HEALTH) != 0u) {
            if (ram8(g, WRAM_PLAYER_SUB_STATE) == 0x74u) {
                index_2 = index;
            } else if (ram8(g, WRAM_PLAYER_BLINK_TIMER) != 0u) {
                index_2 = index;
            } else {
                g->y = index;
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
    }
    set_obj8(g, OBJ_STATE, 4u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
    set_obj8(g, 0x3Au, 0u);
    start_anim(g, 0x0Au);
    index_2 = (uint8_t)g->y;
    set_ram8(g, WRAM_SCENE_VARS + 1u, obj8(g, OBJ_STATE));
    set_ram8(g, WRAM_SCENE_VARS + 2u, obj8(g, OBJ_SUB_STATE));
    set_ram8(g, WRAM_SCENE_VARS + 3u, obj8(g, OBJ_STEP));
    draw_on_screen(g);
    g->y = index_2;
    step_anim(g);
}

ROUTINE(tunnel_rhino_take_hit) {
    uint16_t second = g->y;
    uint8_t index = 0u;
    if (!g->v && (uint8_t)g->a != 0u) {
        tunnel_rhino_check_acid_burst_hit(g);
        if (!g->c) {
            index = second;
            play_sound_here(g, 0x21u);
            set_obj8(g, 0x37u, 0x3Cu);
            set_obj8(g, OBJ_WEAKNESS, 1u);
            set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xF1u);
            g->y = index;
            return;
        }
    } else {
        tunnel_rhino_check_acid_burst_hit(g);
        if (!g->c) {
            return;
        }
    }
    set_obj8(g, 0x39u, 0x1Eu);
    if (obj8(g, OBJ_SUB_STATE) == 2u) {
        set_obj8(g, OBJ_SUB_STATE, 0x0Au);
        start_anim(g, 0x0Au);
        return;
    }
    set_obj8(g, OBJ_SUB_STATE, 8u);
    start_anim(g, 0x0Au);
    index = (uint8_t)g->y;
    play_sound_here(g, 0x21u);
    set_obj8(g, 0x37u, 0x3Cu);
    set_obj8(g, OBJ_WEAKNESS, 1u);
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xF1u);
    g->y = index;
}

ROUTINE(tunnel_rhino_check_acid_burst_hit) {
    if (ram8(g, WRAM_HIT_SHOT_TYPE) != 7u && ram8(g, WRAM_HIT_SHOT_TYPE) != 0x10u && ram8(g, WRAM_HIT_SHOT_TYPE) != 0x18u && ram8(g, WRAM_HIT_SHOT_TYPE) != 0x21u) {
        g->c = false;
        return;
    }
    g->c = true;
}

ROUTINE(tunnel_rhino_charge) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: tunnel_rhino_charge_begin(g); break;
    case 2u: tunnel_rhino_charge_wind_up(g); break;
    case 4u: tunnel_rhino_charge_run(g); break;
    case 6u: tunnel_rhino_charge_brake(g); break;
    case 8u: tunnel_rhino_charge_hit_wall(g); break;
    default: break;
    }
}

ROUTINE(tunnel_rhino_charge_begin) {
    tunnel_rhino_aim_charge(g);
    set_obj8(g, OBJ_STEP, 2u);
    start_anim(g, 1u);
}

ROUTINE(tunnel_rhino_charge_wind_up) {
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, OBJ_STEP, 4u);
        start_anim(g, 2u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(tunnel_rhino_charge_run) {
    move_object_x(g);
    tunnel_rhino_spawn_dust(g);
    uint8_t index = 0u;
    if (obj8(g, 0x35u) == 0u && obj8(g, 0x3Bu) != 0u) {
        if ((obj8(g, OBJ_X_SPEED + 1u) & 0x80u) == 0u) {
            if ((obj8(g, OBJ_X) & 0x80u) == 0u) {
                index = (uint8_t)g->y;
                g->y = index;
                return;
            }
        } else if ((obj8(g, OBJ_X) & 0x80u) != 0u) {
            index = (uint8_t)g->y;
            g->y = index;
            return;
        }
        start_anim(g, 5u);
        uint16_t second = g->y;
        play_sound_here(g, 0x72u);
        set_obj8(g, OBJ_STEP, 6u);
        index = second;
    } else {
        collide_terrain(g);
        if ((obj8(g, OBJ_TERRAIN_TOUCH) & 3u) != 0u) {
            set_obj8(g, 0x39u, 0x3Cu);
            set_a8(g, 0x32u);
            g->x = 2u;
            g->y = 1u;
            start_shake_x_with(g);
            play_sound_centred(g, 0x49u);
            set_obj8(g, 0x35u, 0u);
            set_obj8(g, OBJ_STEP, 8u);
            return;
        }
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(tunnel_rhino_charge_brake) {
    move_object_x(g);
    tunnel_rhino_spawn_dust(g);
    if (obj16(g, OBJ_X_SPEED) != 0u) {
        uint16_t value = 0u;
        if ((obj16(g, OBJ_X_SPEED) & 0x8000u) != 0u) {
            add_obj16(g, OBJ_X_SPEED, 64);
            value = obj16(g, OBJ_X_SPEED);
        } else {
            add_obj16(g, OBJ_X_SPEED, -64);
            value = obj16(g, OBJ_X_SPEED);
        }
        g->a = value;
        return;
    }
    if (obj8(g, 0x3Du) == 0u) {
        set_obj8(g, OBJ_SUB_STATE, 6u);
        set_obj8(g, OBJ_STEP, 0u);
        set_obj8(g, OBJ_TERRAIN_TOUCH, 0u);
        g->a = (obj8(g, OBJ_X_SPEED + 1u) << 8) | 6u;
        return;
    }
    set_obj8(g, 0x39u, 0u);
    set_obj8(g, OBJ_SUB_STATE, 0x0Cu);
    set_obj8(g, OBJ_STEP, 0u);
    g->a = (obj8(g, OBJ_X_SPEED + 1u) << 8) | 0u;
    set_anim(g);
}

ROUTINE(tunnel_rhino_charge_hit_wall) {
    add_obj8(g, 0x39u, -1);
    if (obj8(g, 0x39u) != 0u) {
        if (obj8(g, 0x36u) == 0u) {
            if (ram8(g, WRAM_PLAYER_SUB_STATE) == 0x12u) {
                set_obj8(g, 0x36u, 1u);
                player_enter_door(g);
            }
        } else if ((ram8(g, WRAM_PLAYER_TERRAIN_TOUCH) & 4u) != 0u) {
            set_obj8(g, 0x36u, 0u);
            player_end_scene_wait(g);
            return;
        }
        return;
    }
    if (obj8(g, 0x36u) != 0u) {
        set_obj8(g, 0x36u, 0u);
        player_end_scene_wait(g);
    }
    set_obj8(g, 0x36u, 0u);
    set_obj8(g, OBJ_SUB_STATE, 0x0Cu);
    set_obj8(g, OBJ_STEP, 0u);
    start_anim(g, 0u);
}

ROUTINE(tunnel_rhino_glow_charge) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: tunnel_rhino_glow_charge_begin(g); break;
    case 2u: tunnel_rhino_glow_charge_wind_up(g); break;
    case 4u: tunnel_rhino_glow_charge_run(g); break;
    case 6u: tunnel_rhino_glow_charge_hit_wall(g); break;
    case 8u: tunnel_rhino_glow_charge_cool_down(g); break;
    default: break;
    }
}

ROUTINE(tunnel_rhino_glow_charge_begin) {
    boss_glow_rotate_colours_long(g);
    object_face_player(g);
    uint8_t value = 0u;
    if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
        value = 0xFBu;
    } else {
        value = 5u;
    }
    set_obj8(g, OBJ_X_SPEED + 1u, value);
    set_obj8(g, OBJ_X_SPEED, 0u);
    set_obj8(g, 0x39u, 0x1Eu);
    set_obj8(g, OBJ_STEP, 2u);
    set_obj8(g, 0x3Bu, 2u);
    set_obj8(g, OBJ_DAMAGE, 5u);
    set_obj8(g, OBJ_WEAKNESS, 0x0Du);
    set_ram8(g, WRAM_SCENE_VARS + 4u, 0x0Du);
    start_anim(g, 1u);
}

ROUTINE(tunnel_rhino_glow_charge_wind_up) {
    uint16_t second = g->y;
    boss_glow_rotate_colours_long(g);
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        index = second;
    } else {
        set_obj8(g, OBJ_STEP, 4u);
        start_anim(g, 3u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(tunnel_rhino_glow_charge_run) {
    boss_glow_rotate_colours_long(g);
    move_object_x(g);
    tunnel_rhino_spawn_dust(g);
    uint16_t second = g->y;
    g->x = 0x09D8u;
    check_overlap(g);
    if (g->c) {
        tunnel_rhino_spawn_player_toss(g);
    }
    g->y = (uint8_t)second;
    collide_terrain(g);
    uint8_t index = 0u;
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 3u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, 0x39u, 0x3Cu);
        set_a8(g, 0x3Cu);
        g->x = 3u;
        g->y = 1u;
        start_shake_x_with(g);
        play_sound_centred(g, 0x49u);
        set_obj8(g, OBJ_STEP, 6u);
        index = 1u;
    }
    g->y = index;
}

ROUTINE(tunnel_rhino_glow_charge_hit_wall) {
    boss_glow_rotate_colours_long(g);
    add_obj8(g, 0x39u, -1);
    if (obj8(g, 0x39u) == 0u) {
        if (obj8(g, 0x36u) != 0u) {
            set_obj8(g, 0x36u, 0u);
            player_end_scene_wait(g);
        }
        set_obj8(g, 0x36u, 0u);
        set_obj8(g, OBJ_STEP, 8u);
        start_anim(g, 4u);
        return;
    }
    if (obj8(g, 0x36u) == 0u) {
        if (ram8(g, WRAM_PLAYER_SUB_STATE) == 0x12u) {
            set_obj8(g, 0x36u, 1u);
            player_enter_door(g);
        }
    } else if ((ram8(g, WRAM_PLAYER_TERRAIN_TOUCH) & 4u) != 0u) {
        set_obj8(g, 0x36u, 0u);
        player_end_scene_wait(g);
    }
}

ROUTINE(tunnel_rhino_glow_charge_cool_down) {
    boss_glow_restore_colours_long(g);
    if (!g->c && (obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u) {
        set_obj8(g, OBJ_DAMAGE, 3u);
        set_obj8(g, OBJ_WEAKNESS, 0x18u);
        set_ram8(g, WRAM_SCENE_VARS + 4u, 0x18u);
        set_obj8(g, OBJ_SUB_STATE, 0x0Cu);
        set_obj8(g, OBJ_STEP, 0u);
        start_anim(g, 0u);
        return;
    }
    if (obj8(g, 0x36u) == 0u) {
        if (ram8(g, WRAM_PLAYER_SUB_STATE) == 0x12u) {
            set_obj8(g, 0x36u, 1u);
            player_enter_door(g);
        }
    } else if ((ram8(g, WRAM_PLAYER_TERRAIN_TOUCH) & 4u) != 0u) {
        set_obj8(g, 0x36u, 0u);
        player_end_scene_wait(g);
    }
}

ROUTINE(tunnel_rhino_big_drills) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: tunnel_rhino_big_drills_begin(g); break;
    case 2u: tunnel_rhino_big_drills_raise_arm(g); break;
    case 4u: tunnel_rhino_big_drills_fire_first(g); break;
    case 6u: tunnel_rhino_big_drills_between(g); break;
    case 8u: tunnel_rhino_big_drills_fire_pair(g); break;
    case 0x0Au: tunnel_rhino_big_drills_end(g); break;
    default: break;
    }
}

ROUTINE(tunnel_rhino_big_drills_begin) {
    object_face_player(g);
    set_obj8(g, 0x3Au, 3u);
    set_obj8(g, 0x3Du, 3u);
    set_obj8(g, OBJ_STEP, 2u);
    start_anim(g, 6u);
}

ROUTINE(tunnel_rhino_big_drills_raise_arm) {
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, OBJ_STEP, 4u);
        start_anim(g, 7u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(tunnel_rhino_big_drills_fire_first) {
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x40u) != 0u) {
        tunnel_rhino_spawn_big_drill(g);
        add_obj8(g, 0x3Au, -1);
        set_obj8(g, OBJ_STEP, 6u);
    }
}

ROUTINE(tunnel_rhino_big_drills_between) {
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u) {
        set_obj8(g, OBJ_STEP, 8u);
    }
}

ROUTINE(tunnel_rhino_big_drills_fire_pair) {
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x40u) != 0u) {
        tunnel_rhino_spawn_big_drill(g);
        add_obj8(g, 0x3Au, -1);
        tunnel_rhino_spawn_big_drill(g);
        set_obj8(g, OBJ_STEP, 0x0Au);
    }
}

ROUTINE(tunnel_rhino_big_drills_end) {
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        return;
    }
    add_obj8(g, 0x35u, 1);
    set_obj8(g, 0x3Bu, 0u);
    set_obj8(g, OBJ_STEP, 0u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
}

ROUTINE(tunnel_rhino_small_drills) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: tunnel_rhino_small_drills_begin(g); break;
    case 2u: tunnel_rhino_small_drills_fire(g); break;
    case 4u: tunnel_rhino_small_drills_end(g); break;
    default: break;
    }
}

ROUTINE(tunnel_rhino_small_drills_begin) {
    object_face_player(g);
    set_obj8(g, 0x3Au, 3u);
    set_obj8(g, OBJ_STEP, 2u);
}

ROUTINE(tunnel_rhino_small_drills_fire) {
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x40u) != 0u) {
        tunnel_rhino_spawn_small_drills(g);
        set_obj8(g, 0x3Du, 3u);
        play_sound_centred(g, 0x70u);
        set_obj8(g, OBJ_STEP, 4u);
    }
}

ROUTINE(tunnel_rhino_small_drills_end) {
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        return;
    }
    set_obj8(g, OBJ_SUB_STATE, 0x0Cu);
    set_obj8(g, OBJ_STEP, 0u);
    start_anim(g, 0u);
}

ROUTINE(tunnel_rhino_flinch) {
    add_obj8(g, 0x39u, -1);
    if (obj8(g, 0x39u) != 0u) {
        return;
    }
    set_obj8(g, 0x39u, 0x1Eu);
    set_obj8(g, 0x37u, 0x5Au);
    if ((int8_t)((obj8(g, OBJ_HEALTH) & 0x7Fu) - 0x0Cu) < 0) {
        if (obj8(g, 0x3Bu) == 0u) {
            set_obj8(g, OBJ_SUB_STATE, 2u);
            set_obj8(g, OBJ_STEP, 0u);
            return;
        }
    } else {
        random(g);
        if (((uint8_t)g->a & 3u) != 0u) {
            random(g);
            if (((uint8_t)g->a & 1u) == 0u) {
                set_obj8(g, 0x3Bu, 0u);
                set_obj8(g, OBJ_SUB_STATE, 0u);
                set_obj8(g, OBJ_STEP, 0u);
                return;
            }
            set_obj8(g, 0x3Bu, 1u);
            set_obj8(g, OBJ_SUB_STATE, 0u);
            set_obj8(g, OBJ_STEP, 0u);
            return;
        }
    }
    if (obj8(g, 0x3Du) != 0u) {
        set_obj8(g, 0x3Bu, 0u);
        set_obj8(g, OBJ_SUB_STATE, 0u);
        set_obj8(g, OBJ_STEP, 0u);
        return;
    }
    set_obj8(g, 0x3Bu, 0u);
    set_obj8(g, OBJ_STEP, 0u);
    set_obj8(g, OBJ_SUB_STATE, 4u);
}

ROUTINE(tunnel_rhino_flinch_from_glow) {
    boss_glow_restore_colours_long(g);
    if (g->c) {
        return;
    }
    set_obj8(g, OBJ_DAMAGE, 3u);
    set_obj8(g, OBJ_WEAKNESS, 0x18u);
    set_ram8(g, WRAM_SCENE_VARS + 4u, 0x18u);
    if ((int8_t)((obj8(g, OBJ_HEALTH) & 0x7Fu) - 0x0Cu) < 0) {
        if (obj8(g, 0x3Bu) == 0u) {
            set_obj8(g, OBJ_SUB_STATE, 2u);
            set_obj8(g, OBJ_STEP, 0u);
            return;
        }
    } else {
        random(g);
        if (((uint8_t)g->a & 3u) != 0u) {
            random(g);
            if (((uint8_t)g->a & 1u) == 0u) {
                set_obj8(g, 0x3Bu, 0u);
                set_obj8(g, OBJ_SUB_STATE, 0u);
                set_obj8(g, OBJ_STEP, 0u);
                return;
            }
            set_obj8(g, 0x3Bu, 1u);
            set_obj8(g, OBJ_SUB_STATE, 0u);
            set_obj8(g, OBJ_STEP, 0u);
            return;
        }
    }
    if (obj8(g, 0x3Du) != 0u) {
        set_obj8(g, 0x3Bu, 0u);
        set_obj8(g, OBJ_SUB_STATE, 0u);
        set_obj8(g, OBJ_STEP, 0u);
        return;
    }
    set_obj8(g, 0x3Bu, 0u);
    set_obj8(g, OBJ_STEP, 0u);
    set_obj8(g, OBJ_SUB_STATE, 4u);
}

ROUTINE(tunnel_rhino_rest) {
    if (obj8(g, OBJ_STEP) != 0u) {
        add_obj8(g, 0x39u, -1);
        if (obj8(g, 0x39u) == 0u) {
            set_obj8(g, 0x36u, 0u);
            set_obj8(g, OBJ_DAMAGE, 3u);
            if ((int8_t)((obj8(g, OBJ_HEALTH) & 0x7Fu) - 0x0Cu) < 0) {
                if (obj8(g, 0x3Bu) == 0u) {
                    set_obj8(g, OBJ_SUB_STATE, 2u);
                    set_obj8(g, OBJ_STEP, 0u);
                    return;
                }
            } else {
                random(g);
                if (((uint8_t)g->a & 3u) != 0u) {
                    random(g);
                    if (((uint8_t)g->a & 1u) == 0u) {
                        set_obj8(g, 0x3Bu, 0u);
                        set_obj8(g, OBJ_SUB_STATE, 0u);
                        set_obj8(g, OBJ_STEP, 0u);
                        return;
                    }
                    set_obj8(g, 0x3Bu, 1u);
                    set_obj8(g, OBJ_SUB_STATE, 0u);
                    set_obj8(g, OBJ_STEP, 0u);
                    return;
                }
            }
            if (obj8(g, 0x3Du) != 0u) {
                set_obj8(g, 0x3Bu, 0u);
                set_obj8(g, OBJ_SUB_STATE, 0u);
                set_obj8(g, OBJ_STEP, 0u);
                return;
            }
            set_obj8(g, 0x3Bu, 0u);
            set_obj8(g, OBJ_STEP, 0u);
            set_obj8(g, OBJ_SUB_STATE, 4u);
        }
    } else if (ram8(g, WRAM_PLAYER_SUB_STATE) != 0x74u && ram8(g, WRAM_PLAYER_BLINK_TIMER) == 0u) {
        add_obj8(g, OBJ_STEP, 1);
        set_obj8(g, 0x39u, 0x1Eu);
    }
}

ROUTINE(tunnel_rhino_defeat) {
    g->x = obj8(g, 0x3Au);
    switch (obj8(g, 0x3Au)) {
    case 0u: tunnel_rhino_defeat_begin(g); break;
    case 2u: tunnel_rhino_defeat_explode(g); break;
    case 4u: tunnel_rhino_defeat_end(g); break;
    default: break;
    }
}

ROUTINE(tunnel_rhino_defeat_begin) {
    uint8_t index = 0x1Fu;
    do {
        set_ram8(g, 0x0480u + index, ram8(g, 0x1CAC0u + index));
        index = index - 1u;
    } while ((index & 0x80u) == 0u);
    set_ram8(g, WRAM_PALETTE_DIRTY, 1u);
    set_obj8(g, OBJ_PARAM, 0u);
    boss_death_begin(g);
}

ROUTINE(tunnel_rhino_defeat_explode) {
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

ROUTINE(tunnel_rhino_defeat_end) {
    uint16_t second = g->y;
    check_stage_12(g);
    uint8_t index = 0u;
    if (g->z) {
        end_rematch(g);
        set_ram8(g, WRAM_REMATCHES_WON, ram8(g, WRAM_REMATCHES_WON) | 0x40u);
        index = (uint8_t)g->y;
    } else {
        set_ram8(g, WRAM_WEAPON_ENERGY + 14u, 0xFFu);
        add_ram8(g, WRAM_STAGE_END, 1);
        index = second;
    }
    g->y = index;
    remove_object(g);
}

ROUTINE(tunnel_rhino_aim_charge) {
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 3u) == 0u) {
        object_face_player(g);
    } else if ((((obj8(g, OBJ_ATTR) << 1) ^ obj8(g, OBJ_X)) & 0x80u) == 0u) {
        set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) ^ 0x40u);
    }
    set_obj8(g, OBJ_X_SPEED, 0u);
    uint8_t value = 0u;
    if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
        value = 0xFCu;
    } else {
        value = 4u;
    }
    set_obj8(g, OBJ_X_SPEED + 1u, value);
    if (((value ^ obj8(g, OBJ_X)) & 0x80u) != 0u || obj8(g, 0x3Bu) != 0u) {
        set_obj8(g, 0x3Bu, 0u);
        return;
    }
    random(g);
    set_obj8(g, 0x3Bu, (uint8_t)g->a & 1u);
}

ROUTINE(tunnel_rhino_free_player) {
    if (ram8(g, WRAM_PLAYER_SUB_STATE) == 0x1Eu) {
        player_end_scene_wait(g);
    }
}

ROUTINE(tunnel_rhino_spawn_player_toss) {
    uint16_t second = g->y;
    find_enemy_shot_slot(g);
    uint16_t slot = g->x;
    if (g->z) {
        tunnel_rhino_init_shot(g);
        set_near8(g, slot + 0x3Cu, 2u);
        set_near16(g, slot + OBJ_X, ram16(g, WRAM_PLAYER_X));
        set_near16(g, slot + OBJ_Y, ram16(g, WRAM_PLAYER_Y));
    }
    g->y = (uint8_t)second;
}

ROUTINE(tunnel_rhino_spawn_big_drill) {
    uint16_t second = g->y;
    find_enemy_shot_slot(g);
    uint16_t slot = g->x;
    if (g->z) {
        tunnel_rhino_init_shot(g);
        set_near8(g, slot + 0x3Cu, 0u);
        set_near8(g, slot + OBJ_PARAM, obj8(g, 0x3Au));
    }
    g->y = (uint8_t)second;
}

ROUTINE(tunnel_rhino_unused_return) {
    (void)g;
}

ROUTINE(tunnel_rhino_spawn_small_drills) {
    uint8_t index_2 = (uint8_t)g->y;
    uint16_t index = 0u;
    uint16_t index_3 = 0u;
    uint8_t value = 0u;
    for (;;) {
        find_enemy_shot_slot(g);
        uint16_t slot = g->x;
        if (!g->z) {
            index = index_2;
            break;
        }
        tunnel_rhino_init_shot(g);
        if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
            value = 0xFCu;
            index_3 = index_2;
        } else {
            value = 4u;
            index_3 = index_2;
        }
        set_near8(g, slot + OBJ_X, value + near8(g, slot + OBJ_X));
        set_near8(g, slot + 0x3Cu, 4u);
        set_near8(g, slot + OBJ_PARAM, obj8(g, 0x3Au));
        add_obj8(g, 0x3Au, -1);
        if (obj8(g, 0x3Au) != 0u) {
            index_2 = index_3;
            continue;
        }
        index = index_3;
        break;
    }
    g->y = (uint8_t)index;
}

ROUTINE(tunnel_rhino_init_shot) {
    set_near8(g, g->x, 0x41u);
    set_near8(g, g->x + OBJ_TYPE, 0x26u);
    set_near8(g, g->x + OBJ_STATE, 0u);
    set_near8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
    set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
    set_near8(g, g->x + OBJ_ATTR, (obj8(g, OBJ_ATTR) | obj8(g, 0x38u)) + 2u);
    set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X));
    set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y));
    set_near16(g, g->x + 0x38u, g->dp);
    g->a = g->dp;
}

ROUTINE(tunnel_rhino_spawn_dust) {
    uint8_t index = 0u;
    if ((ram8(g, WRAM_TASK_FRAMES) & 3u) != 0u) {
        index = (uint8_t)g->y;
    } else {
        set_ram16(g, 0u, 0x001Cu);
        set_ram16(g, 2u, 0x0014u);
        set_ram16(g, 4u, 0u);
        set_ram16(g, 6u, 0x00C0u);
        spawn_moving_smoke(g);
        index = (uint8_t)g->y;
    }
    g->y = index;
}
