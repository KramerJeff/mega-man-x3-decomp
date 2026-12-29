#include "helpers.h"

ROUTINE(update_blizzard_buffalo) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: buffalo_start(g); break;
    case 2u: buffalo_run(g); break;
    case 4u: buffalo_defeat(g); break;
    case 6u: buffalo_caught(g); break;
    case 8u: buffalo_resume(g); break;
    case 0x0Au: buffalo_stunned(g); break;
    default: break;
    }
}

ROUTINE(buffalo_caught) {
    uint8_t index = 0u;
    if ((obj8(g, 0x33u) & 0x80u) == 0u) {
        add_obj8(g, OBJ_INVULNERABLE, -1);
        if (obj8(g, OBJ_INVULNERABLE) != 0u) {
            index = (uint8_t)g->y;
            g->y = index;
            buffalo_run(g);
            return;
        }
    }
    run_gravity_well_catch(g);
    if (obj8(g, OBJ_STATE) != 4u) {
        index = (uint8_t)g->y;
        g->y = index;
        buffalo_run(g);
        return;
    }
    set_obj8(g, OBJ_STATE, 4u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
    set_obj8(g, 0x3Au, 0u);
    start_anim(g, 0x0Du);
    set_ram8(g, WRAM_SCENE_VARS + 1u, obj8(g, OBJ_STATE));
    set_ram8(g, WRAM_SCENE_VARS + 2u, obj8(g, OBJ_SUB_STATE));
    set_ram8(g, WRAM_SCENE_VARS + 3u, obj8(g, OBJ_STEP));
    draw_on_screen(g);
    step_anim(g);
    load_frame_tiles(g);
}

ROUTINE(buffalo_resume) {
    set_obj8(g, OBJ_STATE, 2u);
    buffalo_run(g);
}

ROUTINE(buffalo_stunned) {
    run_enemy_stun_undrawn(g);
    if (obj8(g, OBJ_STATE) != 4u) {
        buffalo_run(g);
        return;
    }
    set_obj8(g, OBJ_STATE, 4u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
    set_obj8(g, 0x3Au, 0u);
    start_anim(g, 0x0Du);
    set_ram8(g, WRAM_SCENE_VARS + 1u, obj8(g, OBJ_STATE));
    set_ram8(g, WRAM_SCENE_VARS + 2u, obj8(g, OBJ_SUB_STATE));
    set_ram8(g, WRAM_SCENE_VARS + 3u, obj8(g, OBJ_STEP));
    draw_on_screen(g);
    step_anim(g);
    load_frame_tiles(g);
}

ROUTINE(buffalo_start) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: buffalo_start_load(g); break;
    case 2u: buffalo_start_place(g); break;
    case 4u: buffalo_intro(g); break;
    default: break;
    }
}

ROUTINE(buffalo_start_load) {
    uint16_t second_2 = g->y;
    check_stage_12(g);
    uint8_t index = 0u;
    if (g->z) {
        if (ram8(g, WRAM_PLAYER_SUB_STATE) != 0u) {
            index = second_2;
            g->y = index;
            return;
        }
    } else if ((ram8(g, WRAM_WEAPON_ENERGY + 12u) & 0x40u) != 0u) {
        buffalo_defeat_end(g);
        return;
    }
    player_enter_door(g);
    set_ram8(g, WRAM_SCENE_VARS + 1u, 0u);
    set_ram8(g, WRAM_SCENE_VARS + 2u, 0u);
    set_ram8(g, WRAM_SCENE_VARS + 3u, 0u);
    set_obj8(g, OBJ_SUB_STATE, 2u);
    set_ram8(g, 0x1CD90u, 0u);
    set_a8(g, 0x5Fu);
    sound_upload_long(g);
    if (ram8(g, WRAM_BOSS_MUSIC_ON) != 0u) {
        set_a8(g, 0x27u);
        sound_play_song_long(g);
    }
    buffalo_set_up_beam_window(g);
    uint16_t second = g->y;
    check_stage_12(g);
    if (!g->z) {
        index = second;
    } else {
        set_ram8(g, WRAM_SECTION_DATA, 5u);
        start_load_section_sprites_long(g);
        index = second;
    }
    g->y = index;
}

ROUTINE(buffalo_start_place) {
    if (ram8(g, WRAM_GAME_SUB_STEP + 6u) != 0u) {
        return;
    }
    init_object(g);
    set_ram8(g, WRAM_SCENE_VARS + 4u, obj8(g, OBJ_WEAKNESS));
    set_obj8(g, OBJ_HEALTH, 0u);
    set_obj8(g, 0x3Bu, 0u);
    set_obj8(g, 0x3Du, 0u);
    set_obj8(g, 0x35u, 0u);
    set_obj8(g, 0x37u, 0u);
    set_obj8(g, OBJ_LAYER, 6u);
    set_obj8(g, 0x38u, obj8(g, OBJ_ATTR));
    object_face_player(g);
    if (ram8(g, WRAM_STAGE) == 0x0Cu) {
        set_obj8(g, OBJ_Y, 0x9Fu);
    } else {
        set_obj8(g, OBJ_Y, 0x8Fu);
    }
    set_obj8(g, OBJ_Y + 1u, ram8(g, WRAM_CAMERA_Y + 1u));
    set_obj16(g, OBJ_X, ram16(g, WRAM_CAMERA_X) + 0x0140u);
    set_obj16(g, OBJ_X_SPEED, 0xFE00u);
    set_obj16(g, OBJ_TILE_SET, (uint16_t)BUFFALO_START_PLACE_DATA);
    set_obj16(g, OBJ_HITBOX, (uint16_t)BUFFALO_START_PLACE_DATA_2);
    set_ram16(g, WRAM_BOSS_OBJECT, g->dp);
    set_obj8(g, OBJ_SUB_STATE, 4u);
    set_ram8(g, WRAM_SCENE_VARS + 2u, 4u);
    set_obj8(g, OBJ_STEP, 0u);
    set_obj8(g, OBJ_STATE, 0u);
    g->a = (high_byte(g->dp) << 8) | 5u;
    set_anim(g);
}

ROUTINE(buffalo_intro) {
    g->x = obj8(g, OBJ_STEP);
    switch (obj8(g, OBJ_STEP)) {
    case 0u: buffalo_intro_begin(g); break;
    case 2u: buffalo_intro_slide_in(g); break;
    case 4u: buffalo_intro_stop(g); break;
    case 6u: buffalo_intro_pose(g); break;
    case 8u: buffalo_intro_fill_health(g); break;
    default: break;
    }
    draw_on_screen(g);
    step_anim(g);
    load_frame_tiles(g);
}

ROUTINE(buffalo_intro_begin) {
    uint16_t second = g->y;
    set_obj8(g, 0x3Du, obj8(g, 0x3Du) | 2u);
    set_obj8(g, OBJ_STEP, 2u);
    find_effect_slot(g);
    if (g->z) {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x1Cu);
        set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET) + 1u);
        set_near8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
        set_near8(g, g->x + OBJ_LAYER, 4u);
        set_near8(g, g->x + OBJ_PARAM, 0u);
        set_near16(g, g->x + OBJ_Y_SPEED, 0u);
        set_near16(g, g->x + OBJ_X_SPEED, g->dp);
    }
    g->y = (uint8_t)second;
}

ROUTINE(buffalo_intro_slide_in) {
    move_object(g);
    buffalo_spawn_dash_smoke(g);
    uint8_t index = 0u;
    if (((uint16_t)((ram16(g, WRAM_CAMERA_X) + 0x00C0u) - obj16(g, OBJ_X)) & 0x8000u) != 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, 0x3Du, 0u);
        set_obj8(g, OBJ_STEP, 4u);
        g->a = (high_byte((uint16_t)(ram16(g, WRAM_CAMERA_X) + 0x00C0u)) << 8) | 6u;
        set_anim(g);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(buffalo_intro_stop) {
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        start_anim(g, 0x0Eu);
        set_obj8(g, OBJ_STEP, 6u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(buffalo_intro_pose) {
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u) {
        set_obj8(g, OBJ_STEP, 8u);
        set_obj8(g, 0x39u, 2u);
    }
}

ROUTINE(buffalo_intro_fill_health) {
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
        set_obj8(g, OBJ_SUB_STATE, 2u);
        set_obj8(g, OBJ_STEP, 0u);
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

ROUTINE(buffalo_run) {
    end_if_player_dead(g);
    blink_boss_after_hit(g);
    reg_write8(g, WH0, 0xFFu);
    reg_write8(g, WH1, 0u);
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: buffalo_choose(g); break;
    case 2u: buffalo_rest(g); break;
    case 4u:
    case 6u: buffalo_dash(g); break;
    case 8u: buffalo_ice_shots(g); break;
    case 0x0Au: buffalo_charge(g); break;
    case 0x0Cu: buffalo_ice_beam(g); break;
    case 0x0Eu: buffalo_stagger(g); break;
    default: break;
    }
    take_shot_hits(g);
    uint8_t index = 0u;
    if (!g->n) {
        if (g->z) {
            if (obj8(g, OBJ_HEALTH) == 0u) {
                set_obj8(g, OBJ_STATE, 4u);
                set_obj8(g, OBJ_SUB_STATE, 0u);
                set_obj8(g, OBJ_STEP, 0u);
                set_obj8(g, 0x3Au, 0u);
                start_anim(g, 0x0Du);
                index = (uint8_t)g->y;
            } else if ((obj8(g, 0x3Bu) & 0x80u) != 0u) {
                index = (uint8_t)g->y;
            } else if (ram8(g, WRAM_PLAYER_SUB_STATE) == 0x74u) {
                index = (uint8_t)g->y;
            } else if (ram8(g, WRAM_PLAYER_BLINK_TIMER) != 0u) {
                index = (uint8_t)g->y;
            } else {
                hurt_player_on_touch(g);
                index = (uint8_t)g->y;
            }
        } else {
            buffalo_react_to_hit(g);
            index = (uint8_t)g->y;
        }
        set_ram8(g, WRAM_SCENE_VARS + 1u, obj8(g, OBJ_STATE));
        set_ram8(g, WRAM_SCENE_VARS + 2u, obj8(g, OBJ_SUB_STATE));
        set_ram8(g, WRAM_SCENE_VARS + 3u, obj8(g, OBJ_STEP));
        draw_on_screen(g);
        g->y = index;
        step_anim(g);
        load_frame_tiles(g);
        return;
    }
    set_obj8(g, OBJ_STATE, 4u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
    set_obj8(g, 0x3Au, 0u);
    start_anim(g, 0x0Du);
    index = (uint8_t)g->y;
    set_ram8(g, WRAM_SCENE_VARS + 1u, obj8(g, OBJ_STATE));
    set_ram8(g, WRAM_SCENE_VARS + 2u, obj8(g, OBJ_SUB_STATE));
    set_ram8(g, WRAM_SCENE_VARS + 3u, obj8(g, OBJ_STEP));
    draw_on_screen(g);
    g->y = index;
    step_anim(g);
    load_frame_tiles(g);
}

ROUTINE(buffalo_react_to_hit) {
    uint16_t second = g->y;
    play_sound_here(g, 0x21u);
    uint8_t index = 0u;
    if (ram8(g, WRAM_HIT_SHOT_TYPE) != 8u && ram8(g, WRAM_HIT_SHOT_TYPE) != 0x11u && ram8(g, WRAM_HIT_SHOT_TYPE) != 0x1Eu) {
        index = second;
    } else {
        set_obj8(g, 0x3Du, obj8(g, 0x3Du) & 0xFCu);
        set_obj8(g, 0x39u, 0x1Eu);
        set_obj8(g, OBJ_SUB_STATE, 0x0Eu);
        player_release_grab(g);
        start_anim(g, 0x0Du);
        index = (uint8_t)g->y;
    }
    set_obj8(g, 0x37u, 0x3Cu);
    set_obj8(g, OBJ_WEAKNESS, 1u);
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xF1u);
    g->y = index;
}

ROUTINE(buffalo_choose) {
    uint8_t index = 0u;
    uint8_t index_2 = 0u;
    if ((obj8(g, 0x3Bu) & 4u) != 0u) {
        if (obj8(g, OBJ_VISIBLE) != 0u) {
            if ((obj8(g, 0x3Bu) & 3u) != 0u) {
                index = 2u;
                index_2 = (uint8_t)g->y;
            } else if ((ram8(g, WRAM_PLAYER_Y) & 0x80u) != 0u) {
                random(g);
                index = rom8(g, BUFFALO_CHOOSE_DATA_2 + ((uint8_t)g->a & 3u));
                index_2 = (uint8_t)g->a & 3u;
            } else if ((obj8(g, OBJ_TERRAIN_TOUCH) & 3u) != 0u) {
                index = 0x0Au;
                index_2 = (uint8_t)g->y;
            } else {
                index = 6u;
                index_2 = (uint8_t)g->y;
            }
        } else {
            random(g);
            index = rom8(g, BUFFALO_CHOOSE_DATA + ((uint8_t)g->a & 1u));
            index_2 = (uint8_t)g->a & 1u;
        }
    } else {
        index = 0u;
        index_2 = (uint8_t)g->y;
    }
    g->y = index_2;
    switch (index) {
    case 0u: buffalo_choose_dash(g); break;
    case 2u: buffalo_choose_ram(g); break;
    case 4u: buffalo_choose_charge(g); break;
    case 6u: buffalo_choose_ice_shots(g); break;
    case 8u: buffalo_choose_ice_beam(g); break;
    case 0x0Au: buffalo_choose_dash_away(g); break;
    default: break;
    }
}

ROUTINE(buffalo_rest) {
    uint8_t index = 0u;
    if (ram8(g, WRAM_PLAYER_SUB_STATE) != 0x74u) {
        add_obj8(g, 0x39u, -1);
        if (obj8(g, 0x39u) != 0u) {
            index = (uint8_t)g->y;
        } else {
            set_obj8(g, OBJ_DAMAGE, 3u);
            set_obj8(g, OBJ_SUB_STATE, 0u);
            set_obj8(g, OBJ_STEP, 0u);
            index = (uint8_t)g->y;
        }
    } else if (obj8(g, OBJ_STEP) == 0u) {
        add_obj8(g, OBJ_STEP, 1);
        set_obj8(g, OBJ_DAMAGE, 0u);
        start_anim(g, 0x0Eu);
        index = (uint8_t)g->y;
    } else if ((uint8_t)(obj8(g, OBJ_STEP) - 1u) != 0u) {
        index = (uint8_t)g->y;
    } else {
        add_obj8(g, OBJ_STEP, 1);
        start_anim(g, 0u);
        index = (uint8_t)g->y;
    }
    object_face_player(g);
    g->y = index;
}

ROUTINE(buffalo_dash) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: buffalo_dash_crouch(g); break;
    case 2u: buffalo_dash_run(g); break;
    case 4u: buffalo_dash_pause(g); break;
    case 6u: buffalo_dash_end(g); break;
    default: break;
    }
}

ROUTINE(buffalo_dash_crouch) {
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, OBJ_STEP, 2u);
        set_obj8(g, 0x3Du, obj8(g, 0x3Du) | 2u);
        set_obj8(g, OBJ_DAMAGE, 5u);
        start_anim(g, 5u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(buffalo_dash_run) {
    move_object(g);
    buffalo_spawn_dash_smoke(g);
    collide_terrain(g);
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 3u) == 0u) {
        if (obj8(g, OBJ_SUB_STATE) == 4u) {
            add_obj8(g, 0x39u, -1);
            if (obj8(g, 0x39u) == 0u) {
                set_obj8(g, 0x39u, 2u);
                set_obj8(g, OBJ_STEP, 4u);
            }
        }
        return;
    }
    set_obj8(g, OBJ_STEP, 4u);
    set_obj8(g, 0x39u, 0x3Cu);
    set_a8(g, 0x28u);
    g->x = 2u;
    g->y = 1u;
    start_shake_x_with(g);
    play_sound_here(g, 0x49u);
}

ROUTINE(buffalo_dash_pause) {
    add_obj8(g, 0x39u, -1);
    uint8_t index = 0u;
    if (obj8(g, 0x39u) != 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, OBJ_STEP, 6u);
        set_obj8(g, 0x3Du, obj8(g, 0x3Du) & 0xFCu);
        start_anim(g, 6u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(buffalo_dash_end) {
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        return;
    }
    set_obj8(g, 0x39u, 0x1Eu);
    start_anim(g, 0u);
    set_obj8(g, OBJ_DAMAGE, 3u);
    set_obj8(g, OBJ_SUB_STATE, 2u);
    set_obj8(g, OBJ_STEP, 0u);
}

ROUTINE(buffalo_ice_shots) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: buffalo_ice_shots_begin(g); break;
    case 2u: buffalo_ice_shots_fire(g); break;
    case 4u: buffalo_ice_shots_recover(g); break;
    case 6u: buffalo_ice_shots_next(g); break;
    default: break;
    }
}

ROUTINE(buffalo_ice_shots_begin) {
    object_face_player(g);
    set_obj8(g, 0x3Au, 3u);
    set_obj8(g, 0x39u, 3u);
    set_obj8(g, OBJ_STEP, 2u);
    start_anim(g, 0x0Au);
}

ROUTINE(buffalo_ice_shots_fire) {
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x40u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        buffalo_spawn_ice_shot(g);
        uint16_t second = g->y;
        add_obj8(g, 0x3Au, -1);
        set_obj8(g, OBJ_STEP, 4u);
        play_sound_centred(g, 0x70u);
        index = second;
    }
    g->y = index;
}

ROUTINE(buffalo_ice_shots_recover) {
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, OBJ_STEP, 6u);
        start_anim(g, 0x0Cu);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(buffalo_ice_shots_next) {
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        object_face_player(g);
        if (obj8(g, 0x3Au) == 0u) {
            set_obj8(g, 0x39u, 0x1Eu);
            start_anim(g, 0u);
            set_obj8(g, OBJ_DAMAGE, 3u);
            set_obj8(g, OBJ_SUB_STATE, 2u);
            set_obj8(g, OBJ_STEP, 0u);
            return;
        }
        set_obj8(g, OBJ_STEP, 2u);
        start_anim(g, 0x0Au);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(buffalo_charge) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: buffalo_charge_crouch(g); break;
    case 2u: buffalo_charge_run(g); break;
    case 4u: buffalo_charge_carry(g); break;
    case 6u: buffalo_charge_without_player(g); break;
    case 8u: buffalo_charge_hit_wall(g); break;
    case 0x0Au: buffalo_charge_end(g); break;
    default: break;
    }
}

ROUTINE(buffalo_charge_crouch) {
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, OBJ_STEP, 2u);
        set_obj8(g, 0x3Du, obj8(g, 0x3Du) | 2u);
        start_anim(g, 8u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(buffalo_charge_run) {
    move_object(g);
    buffalo_spawn_dash_smoke(g);
    uint16_t second = g->y;
    uint8_t index = 0u;
    if (ram8(g, WRAM_PLAYER_HEALTH) == 0u) {
        index = (uint8_t)g->y;
    } else {
        g->x = 0x09D8u;
        check_overlap(g);
        if (g->c) {
            set_obj8(g, 0x3Bu, obj8(g, 0x3Bu) | 0x80u);
            player_held_by_boss(g);
            uint8_t index_3 = 0u;
            if (ram8(g, WRAM_STAGE) != 0x0Cu) {
                index_3 = 0u;
            } else {
                index_3 = 2u;
            }
            if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
                if (((uint16_t)(obj16(g, OBJ_X) - rom16(g, BUFFALO_CHOOSE_ICE_SHOTS_DATA + index_3)) & 0x8000u) == 0u) {
                    buffalo_hold_player_on_horns(g);
                    set_obj8(g, OBJ_STEP, 4u);
                    return;
                }
            } else if (((uint16_t)(obj16(g, OBJ_X) - rom16(g, BUFFALO_CHOOSE_ICE_SHOTS_DATA + index_3)) & 0x8000u) != 0u) {
                buffalo_hold_player_on_horns(g);
                set_obj8(g, OBJ_STEP, 4u);
                return;
            }
            set_obj16(g, OBJ_X_SPEED, 0u - obj16(g, OBJ_X_SPEED));
            set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) ^ 0x40u);
            set_ram8(g, WRAM_PLAYER_ATTR, ram8(g, WRAM_PLAYER_ATTR) ^ 0x40u);
            set_obj8(g, 0x39u, 0u);
            buffalo_hold_player_on_horns(g);
            set_obj8(g, OBJ_STEP, 4u);
            return;
        }
        index = second;
    }
    g->y = index;
    collide_terrain(g);
    uint8_t index_2 = 0u;
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 3u) == 0u) {
        index_2 = (uint8_t)g->y;
    } else {
        set_obj8(g, OBJ_STEP, 0x0Au);
        set_obj8(g, 0x3Du, obj8(g, 0x3Du) & 0xFCu);
        start_anim(g, 9u);
        index_2 = (uint8_t)g->y;
    }
    g->y = index_2;
}

ROUTINE(buffalo_charge_nothing) {
    (void)g;
}

ROUTINE(buffalo_charge_carry) {
    move_object(g);
    buffalo_spawn_dash_smoke(g);
    buffalo_hold_player_on_horns(g);
    buffalo_check_player_struggle(g);
    collide_terrain(g);
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 3u) != 0u) {
        player_release_grab(g);
        set_obj8(g, 0x3Bu, obj8(g, 0x3Bu) & 0x7Fu);
        set_obj8(g, OBJ_DAMAGE, 5u);
        set_obj8(g, 0x39u, 4u);
        set_obj8(g, OBJ_STEP, 8u);
    }
}

ROUTINE(buffalo_charge_without_player) {
    move_object(g);
    buffalo_spawn_dash_smoke(g);
    collide_terrain(g);
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 3u) == 0u) {
        return;
    }
    set_obj8(g, 0x3Bu, obj8(g, 0x3Bu) & 0x7Fu);
    set_obj8(g, OBJ_DAMAGE, 3u);
    set_obj8(g, OBJ_STEP, 0x0Au);
    set_obj8(g, 0x3Du, obj8(g, 0x3Du) & 0xFCu);
    start_anim(g, 9u);
}

ROUTINE(buffalo_charge_hit_wall) {
    add_obj8(g, 0x39u, -1);
    if (obj8(g, 0x39u) != 0u) {
        return;
    }
    set_obj8(g, OBJ_STEP, 0x0Au);
    set_obj8(g, 0x3Du, obj8(g, 0x3Du) & 0xFCu);
    start_anim(g, 9u);
}

ROUTINE(buffalo_charge_end) {
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        start_anim(g, 0u);
        set_obj8(g, 0x39u, 0x1Eu);
        set_obj8(g, OBJ_SUB_STATE, 2u);
        set_obj8(g, OBJ_STEP, 0u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(buffalo_ice_beam) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: buffalo_ice_beam_begin(g); break;
    case 2u: buffalo_ice_beam_hold(g); break;
    case 4u: buffalo_ice_beam_end(g); break;
    default: break;
    }
}

ROUTINE(buffalo_ice_beam_begin) {
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, 0x39u, 0xB4u);
        set_obj8(g, OBJ_STEP, 2u);
        buffalo_spawn_ice_beam(g);
        set_obj8(g, OBJ_WEAKNESS, 0x0Du);
        set_ram8(g, WRAM_SCENE_VARS + 4u, 0x0Du);
        start_anim(g, 2u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(buffalo_ice_beam_hold) {
    add_obj8(g, 0x39u, -1);
    if (obj8(g, 0x39u) != 0u) {
        return;
    }
    set_obj8(g, OBJ_STEP, 4u);
    start_anim(g, 3u);
}

ROUTINE(buffalo_ice_beam_end) {
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        return;
    }
    set_obj8(g, 0x39u, 0x3Cu);
    set_obj8(g, 0x3Bu, 0u);
    set_obj8(g, OBJ_WEAKNESS, 0x13u);
    set_ram8(g, WRAM_SCENE_VARS + 4u, 0x13u);
    set_obj8(g, 0x39u, 0x1Eu);
    start_anim(g, 0u);
    set_obj8(g, OBJ_DAMAGE, 3u);
    set_obj8(g, OBJ_SUB_STATE, 2u);
    set_obj8(g, OBJ_STEP, 0u);
}

ROUTINE(buffalo_stagger) {
    add_obj8(g, 0x39u, -1);
    if (obj8(g, 0x39u) == 0u) {
        set_obj8(g, 0x39u, 0x1Eu);
        set_obj8(g, 0x37u, 0x5Au);
        set_obj8(g, OBJ_SUB_STATE, 2u);
        set_obj8(g, OBJ_STEP, 0u);
        start_anim(g, 0u);
        return;
    }
    uint8_t index = 0u;
    if ((obj8(g, 0x39u) & 7u) != 0u) {
        index = (uint8_t)g->y;
    } else {
        if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
            add_obj16(g, OBJ_X, 4);
        } else {
            add_obj16(g, OBJ_X, -4);
        }
        collide_terrain(g);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(buffalo_defeat) {
    g->x = obj8(g, 0x3Au);
    switch (obj8(g, 0x3Au)) {
    case 0u: buffalo_defeat_begin(g); break;
    case 2u: buffalo_defeat_explode(g); break;
    case 4u: buffalo_defeat_end(g); break;
    default: break;
    }
}

ROUTINE(buffalo_defeat_begin) {
    set_obj8(g, OBJ_PARAM, 0u);
    boss_death_begin(g);
    buffalo_defeat_explode(g);
}

ROUTINE(buffalo_defeat_explode) {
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

ROUTINE(buffalo_defeat_end) {
    uint16_t second = g->y;
    set_ram8(g, WRAM_MESSAGE_STATE, ram8(g, WRAM_MESSAGE_STATE) & 0x7Fu);
    check_stage_12(g);
    uint8_t index = 0u;
    if (g->z) {
        end_rematch(g);
        set_ram8(g, WRAM_REMATCHES_WON, ram8(g, WRAM_REMATCHES_WON) | 2u);
        index = (uint8_t)g->y;
    } else {
        set_ram8(g, WRAM_WEAPON_ENERGY + 12u, 0xFFu);
        add_ram8(g, WRAM_STAGE_END, 1);
        index = second;
    }
    g->y = index;
    remove_object(g);
}

ROUTINE(buffalo_spawn_dash_smoke) {
    add_obj8(g, 0x35u, 1);
    uint8_t index = 0u;
    if (obj8(g, 0x35u) != 5u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, 0x35u, 0u);
        set_ram16(g, 0u, 0x0028u);
        set_ram16(g, 2u, 0x0020u);
        set_ram16(g, 4u, 0u);
        set_ram16(g, 6u, 0x00C0u);
        spawn_moving_smoke(g);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(buffalo_spawn_ice_beam) {
    find_enemy_shot_slot(g);
    uint16_t slot = g->x;
    uint8_t value = 0u;
    uint8_t value_2 = 0u;
    if (!g->z) {
        value = high_byte(g->a);
        value_2 = (uint8_t)g->a;
    } else {
        buffalo_set_up_shot(g);
        set_near8(g, slot + 0x36u, 2u);
        uint16_t index = 0u;
        if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
            index = 0xFFE6u;
        } else {
            index = 0x001Au;
        }
        set_near16(g, slot + OBJ_X, index + obj16(g, OBJ_X));
        value = high_byte(near16(g, slot + OBJ_X));
        value_2 = near16(g, slot + OBJ_X);
    }
    g->a = (value << 8) | value_2;
}

ROUTINE(buffalo_spawn_ice_shot) {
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
        buffalo_set_up_shot(g);
        set_near8(g, slot + 0x36u, 0u);
        add_obj8(g, 0x3Bu, 1);
        uint16_t index = 0u;
        if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
            index = 0xFFE0u;
        } else {
            index = 0x0020u;
        }
        set_near16(g, slot + OBJ_X, index + obj16(g, OBJ_X));
        set_near16(g, slot + OBJ_Y, obj16(g, OBJ_Y) - 0x0014u);
        uint16_t value_4 = ((obj16(g, 0x3Au) - 1u) & 3u) << 1;
        uint16_t value_3 = rom16(g, BUFFALO_SPAWN_ICE_SHOT_DATA + value_4);
        set_near16(g, slot + OBJ_X_SPEED, value_3);
        value = high_byte(value_3);
        value_2 = rom8(g, BUFFALO_SPAWN_ICE_SHOT_DATA + value_4);
        index_2 = value_4;
    }
    g->a = (value << 8) | value_2;
    g->y = (uint8_t)index_2;
}

ROUTINE(buffalo_set_up_shot) {
    set_near8(g, g->x, near8(g, g->x) + 1u);
    set_near8(g, g->x + OBJ_TYPE, 0x20u);
    set_near8(g, g->x + OBJ_STATE, 0u);
    set_near8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
    set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET) + 1u);
    set_near8(g, g->x + OBJ_ATTR, (obj8(g, OBJ_ATTR) | obj8(g, 0x38u)) + 2u);
    set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X));
    set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y));
    set_near16(g, g->x + 0x38u, g->dp);
}

ROUTINE(buffalo_choose_ram) {
    uint16_t index = 0u;
    if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
        index = 0xFD00u;
    } else {
        index = 0x0300u;
    }
    set_obj16(g, OBJ_X_SPEED, index);
    start_anim(g, 4u);
    set_obj8(g, OBJ_SUB_STATE, 6u);
    set_obj8(g, OBJ_STEP, 0u);
}

ROUTINE(buffalo_choose_charge) {
    uint16_t index = 0u;
    if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
        index = 0xFD00u;
    } else {
        index = 0x0300u;
    }
    set_obj16(g, OBJ_X_SPEED, index);
    start_anim(g, 7u);
    set_obj8(g, OBJ_SUB_STATE, 0x0Au);
    set_obj8(g, OBJ_STEP, 0u);
}

ROUTINE(buffalo_choose_dash_away) {
    set_obj8(g, 0x39u, 0x1Eu);
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) ^ 0x40u);
    uint16_t index = 0u;
    if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
        index = 0xFD00u;
    } else {
        index = 0x0300u;
    }
    set_obj16(g, OBJ_X_SPEED, index);
    set_obj8(g, 0x3Bu, obj8(g, 0x3Bu) | 4u);
    set_obj8(g, OBJ_SUB_STATE, 4u);
    set_obj8(g, OBJ_STEP, 0u);
    start_anim(g, 4u);
}

ROUTINE(buffalo_choose_dash) {
    random(g);
    set_obj8(g, 0x3Au, ((uint8_t)g->a & 1u) + 1u);
    set_obj8(g, 0x39u, 0x78u);
    uint16_t index = 0u;
    if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
        index = 0xFD00u;
    } else {
        index = 0x0300u;
    }
    set_obj16(g, OBJ_X_SPEED, index);
    set_obj8(g, 0x3Bu, obj8(g, 0x3Bu) | 4u);
    set_obj8(g, OBJ_SUB_STATE, 4u);
    set_obj8(g, OBJ_STEP, 0u);
    start_anim(g, 4u);
}

ROUTINE(buffalo_choose_ice_beam) {
    if ((int8_t)((obj8(g, OBJ_HEALTH) & 0x7Fu) - 0x11u) >= 0) {
        buffalo_choose_dash(g);
        return;
    }
    if ((obj8(g, 0x3Bu) & 3u) != 0u) {
        buffalo_choose_dash(g);
        return;
    }
    play_sound_here(g, 0x71u);
    set_obj8(g, OBJ_SUB_STATE, 0x0Cu);
    set_obj8(g, OBJ_STEP, 0u);
    set_obj8(g, OBJ_WEAKNESS, 0x0Du);
    set_ram8(g, WRAM_SCENE_VARS + 4u, 0x0Du);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    start_anim(g, 1u);
}

ROUTINE(buffalo_choose_ice_shots) {
    set_obj8(g, OBJ_SUB_STATE, 8u);
    set_obj8(g, OBJ_STEP, 0u);
}

ROUTINE(buffalo_hold_player_on_horns) {
    uint8_t index = 0u;
    if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
        index = 0u;
    } else {
        index = 2u;
    }
    set_ram16(g, WRAM_PLAYER_X, obj16(g, OBJ_X) + rom16(g, BUFFALO_HOLD_PLAYER_ON_HORNS_DATA + index));
    set_ram16(g, WRAM_PLAYER_Y, obj16(g, OBJ_Y) - 6u);
    g->a = ram16(g, WRAM_PLAYER_Y);
    g->y = index;
}

ROUTINE(buffalo_check_player_struggle) {
    if ((ram8(g, WRAM_PLAYER_PAD_PRESSED + 1u) & 0x80u) != 0u) {
        add_obj8(g, 0x3Au, 1);
    }
    add_obj8(g, 0x39u, 1);
    if ((int8_t)(obj8(g, 0x39u) - 0x1Eu) >= 0) {
        if ((int8_t)(obj8(g, 0x3Au) - 5u) < 0) {
            set_obj8(g, 0x39u, 0u);
            set_obj8(g, 0x3Au, 0u);
            return;
        }
        add_obj8(g, OBJ_STEP, 1);
        add_obj8(g, OBJ_STEP, 1);
        player_release_grab(g);
    }
}

ROUTINE(buffalo_set_up_beam_window) {
    reg_write8(g, WH0, 0xFFu);
    reg_write8(g, WH2, 0xFFu);
    reg_write8(g, WH1, 0u);
    reg_write8(g, WH3, 0u);
    set_ram8(g, WRAM_MESSAGE_STATE, ram8(g, WRAM_MESSAGE_STATE) | 0x80u);
    set_ram8(g, WRAM_WINDOW_BG12, 0x22u);
    set_ram8(g, WRAM_WINDOW_BG34, 0u);
    set_ram8(g, WRAM_WINDOW_OBJ, 0u);
    reg_write8(g, TMW, 3u);
    set_ram8(g, WRAM_WINDOW_MAIN, 3u);
    uint8_t own_bank = g->db;
    copy_bytes(g, 0x000000u + 0x08EDu, 0x060000u + (uint16_t)BUFFALO_SET_UP_BEAM_WINDOW_DATA, 0x000Eu);
    g->db = 0u;
    copy_bytes(g, 0x7F0000u + 0xE000u, 0x060000u + (uint16_t)BUFFALO_SET_UP_BEAM_WINDOW_DATA_2, 0x000Eu);
    g->db = 0x7Fu;
    g->db = own_bank;
    uint16_t index = 0x00F0u;
    do {
        set_ram16(g, 0x1E100u + index, 0xFFFFu);
        set_ram16(g, 0x1E200u + index, 0u);
        index = index - 2u;
    } while ((index & 0x8000u) == 0u);
    set_ram16(g, WRAM_PALETTE, 0x7FF7u);
    set_ram8(g, 0x08EDu, 0u);
    set_ram8(g, 0x08F4u, 0u);
    g->y = 0x000Eu;
}
