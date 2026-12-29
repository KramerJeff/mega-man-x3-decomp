#include "helpers.h"

ROUTINE(update_toxic_seahorse) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: toxic_seahorse_start(g); break;
    case 2u: toxic_seahorse_run(g); break;
    case 4u: toxic_seahorse_defeat(g); break;
    case 6u: toxic_seahorse_caught(g); break;
    case 8u: toxic_seahorse_resume(g); break;
    case 0x0Au: toxic_seahorse_stunned(g); break;
    default: break;
    }
}

ROUTINE(toxic_seahorse_caught) {
    if ((obj8(g, 0x33u) & 0x80u) == 0u) {
        add_obj8(g, OBJ_INVULNERABLE, -1);
        if (obj8(g, OBJ_INVULNERABLE) != 0u) {
            toxic_seahorse_run(g);
            return;
        }
    }
    run_gravity_well_catch(g);
}

ROUTINE(toxic_seahorse_resume) {
    set_obj8(g, OBJ_STATE, 2u);
    toxic_seahorse_run(g);
}

ROUTINE(toxic_seahorse_stunned) {
    run_enemy_stun_undrawn(g);
    if (obj8(g, OBJ_STATE) != 4u) {
        toxic_seahorse_run(g);
        return;
    }
    set_obj8(g, OBJ_STATE, 4u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
    set_obj8(g, 0x3Au, 0u);
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | obj8(g, 0x38u));
    start_anim(g, 2u);
    set_ram8(g, WRAM_SCENE_VARS + 1u, obj8(g, OBJ_STATE));
    set_ram8(g, WRAM_SCENE_VARS + 2u, obj8(g, OBJ_SUB_STATE));
    set_ram8(g, WRAM_SCENE_VARS + 3u, obj8(g, OBJ_STEP));
    draw_on_screen(g);
    step_anim(g);
    load_frame_tiles(g);
}

ROUTINE(toxic_seahorse_start) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: toxic_seahorse_start_check_beaten(g); break;
    case 2u: toxic_seahorse_start_set_up(g); break;
    case 4u: toxic_seahorse_intro(g); break;
    default: break;
    }
}

ROUTINE(toxic_seahorse_start_check_beaten) {
    uint16_t second = g->y;
    check_stage_12(g);
    uint8_t index_2 = 0u;
    if (g->z) {
        if (ram8(g, WRAM_STAGE_KEPT_FLAGS) != 7u) {
            remove_object(g);
            return;
        }
        if (ram8(g, WRAM_PLAYER_SUB_STATE) != 0u) {
            index_2 = second;
            g->y = index_2;
            return;
        }
    } else if ((ram8(g, WRAM_WEAPON_ENERGY) & 0x40u) != 0u) {
        toxic_seahorse_defeat_end(g);
        return;
    }
    player_enter_door(g);
    set_ram8(g, WRAM_SCENE_VARS + 1u, 0u);
    set_ram8(g, WRAM_SCENE_VARS + 2u, 0u);
    set_ram8(g, WRAM_SCENE_VARS + 3u, 0u);
    set_obj8(g, OBJ_SUB_STATE, 2u);
    set_a8(g, 0x5Eu);
    sound_upload_long(g);
    uint8_t index = 0u;
    if (ram8(g, WRAM_BOSS_MUSIC_ON) == 0u) {
        index = (uint8_t)g->y;
    } else {
        set_a8(g, 0x27u);
        sound_play_song_long(g);
        index = (uint8_t)g->y;
    }
    check_stage_12(g);
    if (!g->z) {
        index_2 = index;
    } else {
        set_ram8(g, WRAM_SECTION_DATA, 7u);
        start_load_section_sprites_long(g);
        index_2 = index;
    }
    g->y = index_2;
}

ROUTINE(toxic_seahorse_start_set_up) {
    uint16_t second = g->y;
    if (ram8(g, WRAM_GAME_SUB_STEP + 6u) != 0u || (ram8(g, WRAM_PLAYER_TERRAIN_TOUCH) & 4u) == 0u) {
        return;
    }
    init_object(g);
    set_ram8(g, WRAM_SCENE_VARS + 4u, obj8(g, OBJ_WEAKNESS));
    set_obj8(g, OBJ_HEALTH, 0u);
    set_obj8(g, 0x3Bu, 0u);
    set_obj8(g, 0x3Cu, 0u);
    set_obj8(g, 0x37u, 0u);
    set_obj8(g, OBJ_DAMAGE, 2u);
    set_obj8(g, OBJ_LAYER, 6u);
    set_obj8(g, OBJ_ATTR, 0x29u);
    set_obj8(g, 0x38u, 0x29u);
    object_face_player(g);
    set_obj16(g, OBJ_X, ram16(g, WRAM_CAMERA_X) + 0x00C8u);
    set_obj16(g, OBJ_Y, ram16(g, WRAM_CAMERA_Y) - 0x0020u);
    set_obj16(g, OBJ_Y_SPEED, 0xFD00u);
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_TILE_SET, (uint16_t)TOXIC_SEAHORSE_FRAME_TILES);
    set_obj16(g, OBJ_HITBOX, (uint16_t)TOXIC_SEAHORSE_START_SET_UP_DATA);
    set_ram16(g, WRAM_BOSS_OBJECT, g->dp);
    uint8_t index = 0u;
    uint16_t value = 0u;
    for (;;) {
        value = ram16(g, 0x0480u + index);
        set_ram16(g, 0x1CDC0u + index, value);
        if ((uint8_t)(index + 2u) == 0x20u) {
            break;
        }
        index = index + 2u;
    }
    set_obj8(g, OBJ_SUB_STATE, 4u);
    set_ram8(g, WRAM_SCENE_VARS + 2u, 4u);
    set_obj8(g, OBJ_STEP, 0u);
    set_obj8(g, OBJ_STATE, 0u);
    g->a = (high_byte(value) << 8) | 4u;
    g->y = second;
    toxic_seahorse_intro(g);
}

ROUTINE(toxic_seahorse_intro) {
    g->x = obj8(g, OBJ_STEP);
    switch (obj8(g, OBJ_STEP)) {
    case 0u: toxic_seahorse_intro_begin(g); break;
    case 2u: toxic_seahorse_intro_drop(g); break;
    case 4u: toxic_seahorse_intro_land(g); break;
    case 6u: toxic_seahorse_intro_pose(g); break;
    case 8u: toxic_seahorse_intro_fill_health(g); break;
    default: break;
    }
    draw_on_screen(g);
    step_anim(g);
    load_frame_tiles(g);
}

ROUTINE(toxic_seahorse_intro_begin) {
    start_anim(g, 4u);
    set_obj8(g, OBJ_STEP, 2u);
}

ROUTINE(toxic_seahorse_intro_drop) {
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
            start_anim(g, 0x12u);
            index = (uint8_t)g->y;
        }
    }
    g->y = index;
}

ROUTINE(toxic_seahorse_intro_land) {
    if (obj8(g, 0x39u) != 0u) {
        add_obj8(g, 0x39u, -1);
        return;
    }
    start_anim(g, 0x16u);
    set_obj8(g, OBJ_STEP, 6u);
}

ROUTINE(toxic_seahorse_intro_pose) {
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u) {
        set_obj8(g, OBJ_STEP, 8u);
        set_obj8(g, 0x39u, 2u);
    }
}

ROUTINE(toxic_seahorse_intro_fill_health) {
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
        toxic_seahorse_begin_hops(g);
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

ROUTINE(toxic_seahorse_run) {
    end_if_player_dead(g);
    blink_boss_after_hit(g);
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: toxic_seahorse_hop(g); break;
    case 2u: toxic_seahorse_melt(g); break;
    case 4u: toxic_seahorse_spit(g); break;
    case 6u: toxic_seahorse_rest(g); break;
    case 8u: toxic_seahorse_double_spit(g); break;
    case 0x0Au: toxic_seahorse_flinch(g); break;
    default: break;
    }
    take_shot_hits(g);
    uint8_t index_2 = 0u;
    if (!g->n) {
        if (!g->z) {
            if (obj8(g, OBJ_SUB_STATE) == 0x0Au) {
                index_2 = (uint8_t)g->y;
            } else {
                uint8_t index = 0u;
                if (ram8(g, WRAM_HIT_SHOT_TYPE) != 0x0Du && ram8(g, WRAM_HIT_SHOT_TYPE) != 0x21u && ram8(g, WRAM_HIT_SHOT_TYPE) != 0x16u) {
                    index = (uint8_t)g->y;
                } else {
                    set_obj8(g, 0x39u, 0x3Cu);
                    set_obj8(g, OBJ_SUB_STATE, 0x0Au);
                    set_obj8(g, OBJ_STEP, 0u);
                    start_anim(g, 2u);
                    index = (uint8_t)g->y;
                }
                set_obj8(g, 0x37u, 0x3Cu);
                set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xF1u);
                play_sound_here(g, 0x21u);
                set_obj8(g, OBJ_WEAKNESS, 1u);
                index_2 = index;
            }
        } else if (obj8(g, OBJ_HEALTH) == 0u) {
            set_obj8(g, OBJ_STATE, 4u);
            set_obj8(g, OBJ_SUB_STATE, 0u);
            set_obj8(g, OBJ_STEP, 0u);
            set_obj8(g, 0x3Au, 0u);
            set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | obj8(g, 0x38u));
            start_anim(g, 2u);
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
        load_frame_tiles(g);
        return;
    }
    set_obj8(g, OBJ_STATE, 4u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
    set_obj8(g, 0x3Au, 0u);
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | obj8(g, 0x38u));
    start_anim(g, 2u);
    index_2 = (uint8_t)g->y;
    set_ram8(g, WRAM_SCENE_VARS + 1u, obj8(g, OBJ_STATE));
    set_ram8(g, WRAM_SCENE_VARS + 2u, obj8(g, OBJ_SUB_STATE));
    set_ram8(g, WRAM_SCENE_VARS + 3u, obj8(g, OBJ_STEP));
    draw_on_screen(g);
    g->y = index_2;
    step_anim(g);
    load_frame_tiles(g);
}

ROUTINE(toxic_seahorse_hop) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: toxic_seahorse_hop_begin(g); break;
    case 2u: toxic_seahorse_hop_crouch(g); break;
    case 4u: toxic_seahorse_hop_fly(g); break;
    case 6u: toxic_seahorse_hop_land(g); break;
    default: break;
    }
}

ROUTINE(toxic_seahorse_hop_begin) {
    object_face_player(g);
    set_obj16(g, OBJ_Y_SPEED, 0x0700u);
    set_obj16(g, OBJ_X_SPEED, (ram16(g, WRAM_PLAYER_X) - obj16(g, OBJ_X)) << 2);
    set_obj8(g, OBJ_Y_ACCEL, 0x40u);
    set_obj8(g, OBJ_STEP, 2u);
    g->a = (high_byte(obj16(g, OBJ_X_SPEED)) << 8) | 3u;
    set_anim(g);
}

ROUTINE(toxic_seahorse_hop_crouch) {
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u) {
        set_obj8(g, OBJ_FLOOR_SNAP_OFF, 1u);
        set_obj8(g, OBJ_STEP, 4u);
    }
}

ROUTINE(toxic_seahorse_hop_fly) {
    move_brake_both(g);
    collide_terrain(g);
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 4u) != 0u) {
        set_obj8(g, OBJ_STEP, 6u);
        set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0u);
        play_sound_centred(g, 0x42u);
        start_anim(g, 0x12u);
        return;
    }
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 3u) != 0u) {
        set_obj8(g, OBJ_X_SPEED + 1u, 0u);
        set_obj8(g, OBJ_X_SPEED, 0u);
    }
    uint8_t index = 0u;
    if ((obj8(g, OBJ_Y_SPEED + 1u) & 0x80u) == 0u) {
        index = (uint8_t)g->y;
    } else if ((obj8(g, OBJ_FLOOR_SNAP_OFF) & 2u) != 0u) {
        index = (uint8_t)g->y;
    } else {
        add_obj8(g, OBJ_FLOOR_SNAP_OFF, 1);
        start_anim(g, 5u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(toxic_seahorse_hop_land) {
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u) {
        set_obj8(g, OBJ_STEP, 0u);
        object_face_player(g);
        add_obj8(g, 0x3Au, -1);
        if (obj8(g, 0x3Au) == 0u) {
            random(g);
            if (((uint8_t)g->a & 7u) != 0u) {
                uint8_t value = 0u;
                if ((int8_t)(obj8(g, OBJ_HEALTH) - 0x10u) >= 0) {
                    value = 4u;
                } else {
                    value = 8u;
                }
                set_obj8(g, OBJ_SUB_STATE, value);
                set_obj8(g, OBJ_STEP, 0u);
                set_obj8(g, 0x39u, 0x0Au);
                start_anim(g, 0u);
                return;
            }
            set_obj8(g, 0x3Au, ((uint8_t)g->a & 1u) + 1u);
        }
    }
}

ROUTINE(toxic_seahorse_melt) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: toxic_seahorse_melt_begin(g); break;
    case 2u: toxic_seahorse_melt_change_colour(g); break;
    case 4u: toxic_seahorse_melt_collapse(g); break;
    case 6u: toxic_seahorse_melt_sink(g); break;
    case 8u: toxic_seahorse_melt_hidden(g); break;
    case 0x0Au: toxic_seahorse_melt_rise(g); break;
    case 0x0Cu: toxic_seahorse_melt_take_shape(g); break;
    case 0x0Eu: toxic_seahorse_melt_restore_colour(g); break;
    default: break;
    }
}

ROUTINE(toxic_seahorse_melt_begin) {
    uint8_t index = 0u;
    uint16_t value = 0u;
    for (;;) {
        value = ram16(g, 0x04A0u + index);
        set_ram16(g, 0x1CAC0u + index, value);
        if ((uint8_t)(index + 2u) == 0x20u) {
            break;
        }
        index = index + 2u;
    }
    set_obj8(g, 0x39u, 4u);
    set_obj8(g, OBJ_WEAKNESS, 0x0Du);
    set_ram8(g, WRAM_SCENE_VARS + 4u, 0x0Du);
    set_obj8(g, OBJ_DAMAGE, 4u);
    set_obj8(g, OBJ_STEP, 2u);
    g->a = (high_byte(value) << 8) | 2u;
}

ROUTINE(toxic_seahorse_melt_change_colour) {
    add_obj8(g, 0x39u, -1);
    uint8_t index = 0u;
    if (obj8(g, 0x39u) != 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, 0x39u, 4u);
        set_ram16(g, 8u, 0x0010u);
        g->x = 0x0180u;
        step_palette_to_target(g);
        if (g->c) {
            index = (uint8_t)g->y;
        } else {
            set_obj8(g, OBJ_STEP, 4u);
            play_sound_here(g, 0x70u);
            start_anim(g, 0x13u);
            index = (uint8_t)g->y;
        }
    }
    g->y = index;
}

ROUTINE(toxic_seahorse_melt_collapse) {
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, OBJ_STEP, 6u);
        add_obj8(g, OBJ_ATTR, 2);
        start_anim(g, 0x15u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(toxic_seahorse_melt_sink) {
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u) {
        set_obj8(g, OBJ_STEP, 8u);
        add_obj8(g, OBJ_Y + 1u, 1);
        set_obj8(g, 0x39u, 0x78u);
    }
}

ROUTINE(toxic_seahorse_melt_hidden) {
    add_obj8(g, 0x39u, -1);
    uint8_t index = 0u;
    if (obj8(g, 0x39u) != 0u) {
        index = (uint8_t)g->y;
    } else {
        random(g);
        set_obj8(g, OBJ_X, rom8(g, TOXIC_SEAHORSE_MELT_HIDDEN_DATA + ((uint8_t)g->a & 7u)));
        set_obj8(g, OBJ_STEP, 0x0Au);
        play_sound_here(g, 0x71u);
        add_obj8(g, OBJ_Y + 1u, -1);
        start_anim(g, 0x11u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(toxic_seahorse_melt_rise) {
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, OBJ_STEP, 0x0Cu);
        add_obj8(g, OBJ_ATTR, -2);
        start_anim(g, 0x14u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(toxic_seahorse_melt_take_shape) {
    uint8_t index_2 = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        index_2 = (uint8_t)g->y;
    } else {
        uint8_t index = 0u;
        uint16_t value = 0u;
        for (;;) {
            value = ram16(g, 0x1CDC0u + index);
            set_ram16(g, 0x1CAC0u + index, value);
            if ((uint8_t)(index + 2u) == 0x20u) {
                break;
            }
            index = index + 2u;
        }
        set_obj8(g, 0x39u, 4u);
        set_obj8(g, OBJ_STEP, 0x0Eu);
        g->a = (high_byte(value) << 8) | 0u;
        set_anim(g);
        index_2 = (uint8_t)g->y;
    }
    g->y = index_2;
}

ROUTINE(toxic_seahorse_melt_restore_colour) {
    add_obj8(g, 0x39u, -1);
    uint8_t index = 0u;
    if (obj8(g, 0x39u) != 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, 0x39u, 4u);
        set_ram16(g, 8u, 0x0010u);
        g->x = 0x0180u;
        step_palette_to_target(g);
        if (!g->c) {
            set_obj8(g, OBJ_WEAKNESS, 0x15u);
            set_ram8(g, WRAM_SCENE_VARS + 4u, 0x15u);
            set_obj8(g, OBJ_DAMAGE, 2u);
            g->y = (uint8_t)g->y;
            toxic_seahorse_begin_hops(g);
            return;
        }
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(toxic_seahorse_spit) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: toxic_seahorse_spit_fire(g); break;
    case 2u: toxic_seahorse_spit_hold(g); break;
    case 4u: toxic_seahorse_spit_recover(g); break;
    case 6u: toxic_seahorse_attack_end(g); break;
    default: break;
    }
}

ROUTINE(toxic_seahorse_spit_fire) {
    add_obj8(g, 0x39u, -1);
    uint8_t index = 0u;
    if (obj8(g, 0x39u) != 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, OBJ_STEP, 2u);
        set_obj8(g, 0x39u, 0x1Eu);
        toxic_seahorse_spawn_acid_ball(g);
        start_anim(g, 6u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(toxic_seahorse_spit_hold) {
    add_obj8(g, 0x39u, -1);
    if (obj8(g, 0x39u) != 0u) {
        return;
    }
    set_obj8(g, OBJ_STEP, 4u);
    start_anim(g, 8u);
}

ROUTINE(toxic_seahorse_spit_recover) {
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, 0x39u, 0x1Eu);
        start_anim(g, 7u);
        set_obj8(g, OBJ_STEP, 6u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(toxic_seahorse_attack_end) {
    add_obj8(g, 0x39u, -1);
    uint8_t index = 0u;
    if (obj8(g, 0x39u) != 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, 0x39u, 0x78u);
        set_obj8(g, OBJ_SUB_STATE, 6u);
        set_obj8(g, OBJ_STEP, 0u);
        start_anim(g, 1u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(toxic_seahorse_rest) {
    add_obj8(g, 0x39u, -1);
    if (obj8(g, 0x39u) != 0u) {
        return;
    }
    if ((obj8(g, OBJ_HEALTH) & 0x10u) != 0u) {
        toxic_seahorse_begin_hops(g);
        return;
    }
    random(g);
    if (((uint8_t)g->a & 1u) == 0u) {
        toxic_seahorse_begin_hops(g);
        return;
    }
    set_obj8(g, OBJ_SUB_STATE, 2u);
    set_obj8(g, OBJ_STEP, 0u);
    start_anim(g, 0u);
}

ROUTINE(toxic_seahorse_begin_hops) {
    random(g);
    set_obj8(g, 0x3Au, ((uint8_t)g->a & 1u) + 1u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
}

ROUTINE(toxic_seahorse_double_spit) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: toxic_seahorse_double_spit_begin(g); break;
    case 2u: toxic_seahorse_double_spit_fire(g); break;
    case 4u: toxic_seahorse_attack_end(g); break;
    default: break;
    }
}

ROUTINE(toxic_seahorse_double_spit_begin) {
    add_obj8(g, 0x39u, -1);
    uint8_t index = 0u;
    if (obj8(g, 0x39u) != 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, OBJ_STEP, 2u);
        start_anim(g, 0x0Du);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(toxic_seahorse_double_spit_fire) {
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x40u) != 0u) {
        toxic_seahorse_spawn_acid_pair(g);
        play_sound_centred(g, 0x74u);
        set_obj8(g, 0x39u, 8u);
        set_obj8(g, OBJ_STEP, 4u);
    }
}

ROUTINE(toxic_seahorse_flinch) {
    if (obj8(g, OBJ_STEP) == 0u) {
        set_obj8(g, 0x39u, 0x32u);
        if (obj8(g, OBJ_FLOOR_SNAP_OFF) != 0u) {
            set_obj8(g, OBJ_X_SPEED, 0u);
            set_obj8(g, OBJ_X_SPEED + 1u, 0u);
            set_obj8(g, OBJ_Y_SPEED, 0u);
            set_obj8(g, OBJ_Y_SPEED + 1u, 0u);
        }
        set_obj8(g, OBJ_STEP, 2u);
        return;
    }
    if (obj8(g, OBJ_FLOOR_SNAP_OFF) != 0u) {
        move_brake_both(g);
        collide_terrain(g);
        return;
    }
    add_obj8(g, 0x39u, -1);
    if (obj8(g, 0x39u) == 0u) {
        set_obj8(g, 0x37u, 0x3Cu);
        set_obj8(g, 0x3Au, 1u);
        set_obj8(g, OBJ_SUB_STATE, 0u);
        set_obj8(g, OBJ_STEP, 0u);
    }
}

ROUTINE(toxic_seahorse_defeat) {
    g->x = obj8(g, 0x3Au);
    switch (obj8(g, 0x3Au)) {
    case 0u: toxic_seahorse_defeat_begin(g); break;
    case 2u: toxic_seahorse_defeat_explode(g); break;
    case 4u: toxic_seahorse_defeat_end(g); break;
    default: break;
    }
}

ROUTINE(toxic_seahorse_defeat_begin) {
    uint8_t index = 0x1Fu;
    do {
        set_ram8(g, 0x0480u + index, ram8(g, 0x1CDC0u + index));
        index = index - 1u;
    } while ((index & 0x80u) == 0u);
    set_ram8(g, WRAM_PALETTE_DIRTY, 1u);
    set_obj8(g, OBJ_ATTR, (obj8(g, OBJ_ATTR) & 0xC0u) | 0x29u);
    set_obj8(g, OBJ_PARAM, 0u);
    boss_death_begin(g);
}

ROUTINE(toxic_seahorse_defeat_explode) {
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

ROUTINE(toxic_seahorse_defeat_end) {
    uint16_t second = g->y;
    check_stage_12(g);
    uint8_t index = 0u;
    if (g->z) {
        end_rematch(g);
        set_ram8(g, WRAM_REMATCHES_WON, ram8(g, WRAM_REMATCHES_WON) | 4u);
        index = (uint8_t)g->y;
    } else {
        set_ram8(g, WRAM_WEAPON_ENERGY, 0xFFu);
        add_ram8(g, WRAM_STAGE_END, 1);
        index = second;
    }
    g->y = index;
    remove_object(g);
}

ROUTINE(toxic_seahorse_spawn_acid_pair) {
    uint16_t second = g->y;
    find_enemy_shot_slot(g);
    uint16_t slot = g->x;
    if (g->z) {
        toxic_seahorse_init_shot(g);
        set_near8(g, slot + OBJ_PARAM, 4u);
        set_near8(g, slot + 0x36u, 0u);
        find_enemy_shot_slot(g);
        uint16_t slot_2 = g->x;
        if (g->z) {
            toxic_seahorse_init_shot(g);
            set_near8(g, slot_2 + OBJ_PARAM, 4u);
            set_near8(g, slot_2 + 0x36u, 1u);
        }
    }
    g->y = (uint8_t)second;
}

ROUTINE(toxic_seahorse_spawn_acid_ball) {
    find_enemy_shot_slot(g);
    uint16_t slot = g->x;
    uint8_t value = 0u;
    uint8_t value_2 = 0u;
    if (!g->z) {
        value = high_byte(g->a);
        value_2 = (uint8_t)g->a;
    } else {
        toxic_seahorse_init_shot(g);
        set_near8(g, slot + OBJ_PARAM, 0u);
        set_near16(g, slot + OBJ_X, obj16(g, OBJ_X));
        uint16_t y = obj16(g, OBJ_Y);
        set_near16(g, slot + OBJ_Y, y);
        value = high_byte(y);
        value_2 = y;
    }
    g->a = (value << 8) | value_2;
}

ROUTINE(toxic_seahorse_init_shot) {
    set_near8(g, g->x, near8(g, g->x) + 1u);
    set_near8(g, g->x + OBJ_TYPE, 0x23u);
    set_near8(g, g->x + OBJ_ATTR, (obj8(g, OBJ_ATTR) | obj8(g, 0x38u)) + 2u);
    set_near8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
    set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET) + 1u);
    uint16_t value = 0u;
    if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
        value = 0xFFE0u;
    } else {
        value = 0x0020u;
    }
    set_near16(g, g->x + OBJ_X, value + obj16(g, OBJ_X));
    set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y) - 0x0026u);
    set_near16(g, g->x + 0x38u, g->dp);
    g->a = g->dp;
}
