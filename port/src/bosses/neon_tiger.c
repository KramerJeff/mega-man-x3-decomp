#include "helpers.h"

ROUTINE(update_neon_tiger) {
    g->y = (uint8_t)g->y;
    switch (obj8(g, OBJ_STATE)) {
    case 0u: neon_tiger_start(g); break;
    case 2u: neon_tiger_run(g); break;
    case 4u: neon_tiger_defeat(g); break;
    case 6u: neon_tiger_caught(g); break;
    case 8u: neon_tiger_resume(g); break;
    case 0x0Au: neon_tiger_stunned(g); break;
    default: break;
    }
}

ROUTINE(neon_tiger_caught) {
    if ((obj8(g, 0x33u) & 0x80u) == 0u) {
        add_obj8(g, OBJ_INVULNERABLE, -1);
        if (obj8(g, OBJ_INVULNERABLE) != 0u) {
            neon_tiger_run(g);
            return;
        }
    }
    run_gravity_well_catch(g);
}

ROUTINE(neon_tiger_resume) {
    set_obj8(g, OBJ_STATE, 2u);
    neon_tiger_run(g);
}

ROUTINE(neon_tiger_stunned) {
    run_enemy_stun_undrawn(g);
    if (obj8(g, OBJ_STATE) != 4u) {
        neon_tiger_run(g);
        return;
    }
    set_obj8(g, OBJ_STATE, 4u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
    set_obj8(g, 0x3Au, 0u);
    start_anim(g, 0x12u);
    set_ram8(g, WRAM_SCENE_VARS + 1u, obj8(g, OBJ_STATE));
    set_ram8(g, WRAM_SCENE_VARS + 2u, obj8(g, OBJ_SUB_STATE));
    set_ram8(g, WRAM_SCENE_VARS + 3u, obj8(g, OBJ_STEP));
    draw_on_screen(g);
    step_anim(g);
    load_frame_tiles(g);
}

ROUTINE(neon_tiger_start) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: neon_tiger_start_check_beaten(g); break;
    case 2u: neon_tiger_start_set_up(g); break;
    case 4u: neon_tiger_intro(g); break;
    default: break;
    }
}

ROUTINE(neon_tiger_start_check_beaten) {
    uint16_t second = g->y;
    check_stage_12(g);
    uint8_t index_2 = 0u;
    if (g->z) {
        if (ram8(g, WRAM_STAGE_KEPT_FLAGS) != 0x0Bu) {
            remove_object(g);
            return;
        }
        if (ram8(g, WRAM_PLAYER_SUB_STATE) != 0u) {
            index_2 = second;
            g->y = index_2;
            return;
        }
    } else if ((ram8(g, WRAM_WEAPON_ENERGY + 8u) & 0x40u) != 0u) {
        neon_tiger_defeat_end(g);
        return;
    }
    player_enter_door(g);
    set_ram8(g, WRAM_SCENE_VARS + 1u, 0u);
    set_ram8(g, WRAM_SCENE_VARS + 2u, 0u);
    set_ram8(g, WRAM_SCENE_VARS + 3u, 0u);
    set_obj8(g, OBJ_SUB_STATE, 2u);
    set_a8(g, 0x59u);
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
        set_ram8(g, WRAM_SECTION_DATA, 0x0Bu);
        start_load_section_sprites_long(g);
        index_2 = index;
    }
    g->y = index_2;
}

ROUTINE(neon_tiger_start_set_up) {
    if (ram8(g, WRAM_GAME_SUB_STEP + 6u) != 0u || (ram8(g, WRAM_PLAYER_TERRAIN_TOUCH) & 4u) == 0u) {
        return;
    }
    init_object(g);
    set_ram8(g, WRAM_SCENE_VARS + 4u, obj8(g, OBJ_WEAKNESS));
    set_obj8(g, OBJ_HEALTH, 0u);
    set_obj8(g, 0x3Bu, 0u);
    set_obj8(g, 0x37u, 0u);
    set_obj8(g, 0x36u, 0u);
    set_obj8(g, OBJ_DAMAGE, 3u);
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj8(g, OBJ_ATTR, 0x29u);
    set_obj8(g, 0x38u, 0x29u);
    object_face_player(g);
    set_obj16(g, OBJ_X, ram16(g, WRAM_CAMERA_X) + 0x00D0u);
    set_obj16(g, OBJ_Y, ram16(g, WRAM_CAMERA_Y) - 0x0020u);
    set_obj16(g, OBJ_Y_SPEED, 0xFD00u);
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_TILE_SET, (uint16_t)NEON_TIGER_FRAME_TILES);
    set_obj16(g, OBJ_HITBOX, (uint16_t)NEON_TIGER_START_SET_UP_DATA);
    set_ram16(g, WRAM_BOSS_OBJECT, g->dp);
    set_obj8(g, OBJ_SUB_STATE, 4u);
    set_obj8(g, OBJ_STEP, 0u);
    set_obj8(g, OBJ_STATE, 0u);
}

ROUTINE(neon_tiger_intro) {
    g->x = obj8(g, OBJ_STEP);
    switch (obj8(g, OBJ_STEP)) {
    case 0u: neon_tiger_intro_begin(g); break;
    case 2u: neon_tiger_intro_drop(g); break;
    case 4u: neon_tiger_intro_land(g); break;
    case 6u: neon_tiger_intro_pose(g); break;
    case 8u: neon_tiger_intro_fill_health(g); break;
    default: break;
    }
    draw_on_screen(g);
    step_anim(g);
    load_frame_tiles(g);
}

ROUTINE(neon_tiger_intro_begin) {
    start_anim(g, 0x0Bu);
    set_obj8(g, OBJ_STEP, 2u);
}

ROUTINE(neon_tiger_intro_drop) {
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
            set_obj8(g, 0x39u, 0x0Au);
            set_obj8(g, 0x3Au, 4u);
            start_anim(g, 0x0Cu);
            index = (uint8_t)g->y;
        }
    }
    g->y = index;
}

ROUTINE(neon_tiger_intro_land) {
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        start_anim(g, 2u);
        set_obj8(g, OBJ_STEP, 6u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(neon_tiger_intro_pose) {
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u) {
        set_obj8(g, OBJ_STEP, 8u);
        set_obj8(g, 0x39u, 2u);
    }
}

ROUTINE(neon_tiger_intro_fill_health) {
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
        set_ram8(g, WRAM_SCENE_VARS + 1u, 2u);
        set_obj8(g, OBJ_SUB_STATE, 0u);
        set_obj8(g, OBJ_STEP, 0u);
        set_obj8(g, 0x3Bu, 0u);
        set_obj8(g, 0x3Du, 0u);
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

ROUTINE(neon_tiger_run) {
    end_if_player_dead(g);
    blink_boss_after_hit(g);
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: neon_tiger_stand(g); break;
    case 2u: neon_tiger_circle_room(g); break;
    case 4u: neon_tiger_leap_to_wall(g); break;
    case 6u: neon_tiger_cling_to_wall(g); break;
    case 8u: neon_tiger_pounce(g); break;
    case 0x0Au: neon_tiger_shoot(g); break;
    case 0x0Cu: neon_tiger_dash(g); break;
    case 0x0Eu: neon_tiger_knocked_back(g); break;
    default: break;
    }
    take_shot_hits(g);
    uint8_t index_2 = 0u;
    if (!g->n) {
        if (!g->z) {
            uint8_t index = 0u;
            if (ram8(g, WRAM_HIT_SHOT_TYPE) != 0x0Au && ram8(g, WRAM_HIT_SHOT_TYPE) != 0x13u) {
                index = (uint8_t)g->y;
            } else {
                set_obj8(g, 0x39u, 0x1Eu);
                set_obj8(g, OBJ_SUB_STATE, 0x0Eu);
                set_obj8(g, OBJ_STEP, 0u);
                start_anim(g, 0x12u);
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
            start_anim(g, 0x12u);
            index_2 = (uint8_t)g->y;
        } else if (ram8(g, WRAM_PLAYER_SUB_STATE) == 0x74u) {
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
    start_anim(g, 0x12u);
    index_2 = (uint8_t)g->y;
    set_ram8(g, WRAM_SCENE_VARS + 1u, obj8(g, OBJ_STATE));
    set_ram8(g, WRAM_SCENE_VARS + 2u, obj8(g, OBJ_SUB_STATE));
    set_ram8(g, WRAM_SCENE_VARS + 3u, obj8(g, OBJ_STEP));
    draw_on_screen(g);
    g->y = index_2;
    step_anim(g);
    load_frame_tiles(g);
}

ROUTINE(neon_tiger_stand) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: neon_tiger_stand_begin(g); break;
    case 2u: neon_tiger_stand_wait(g); break;
    case 4u: neon_tiger_stand_guard(g); break;
    default: break;
    }
}

ROUTINE(neon_tiger_stand_begin) {
    set_obj8(g, OBJ_STEP, 2u);
    set_obj8(g, 0x39u, 0x3Cu);
    start_anim(g, 0u);
}

ROUTINE(neon_tiger_stand_wait) {
    uint16_t second = g->y;
    object_face_player(g);
    add_obj8(g, 0x39u, -1);
    if (obj8(g, 0x39u) != 0u) {
        uint8_t index = 0u;
        if (ram8(g, WRAM_PLAYER_WEAPON) != 0u) {
            index = second;
        } else if (ram8(g, WRAM_PLAYER_BIG_SHOT_COUNT) == 0u) {
            index = second;
        } else {
            set_obj8(g, 0x39u, 0x3Cu);
            set_obj8(g, OBJ_WEAKNESS, 0x0Du);
            set_ram8(g, WRAM_SCENE_VARS + 4u, 0x0Du);
            set_obj8(g, OBJ_STEP, 4u);
            start_anim(g, 0x11u);
            index = (uint8_t)g->y;
        }
        g->y = index;
        return;
    }
    if (ram8(g, WRAM_PLAYER_SUB_STATE) == 0x74u) {
        set_obj8(g, OBJ_SUB_STATE, 0u);
        set_obj8(g, OBJ_STEP, 0u);
        return;
    }
    set_obj8(g, 0x3Du, 0u);
    random(g);
    uint8_t value = 0u;
    if ((int8_t)((obj8(g, OBJ_HEALTH) & 0x7Fu) - 0x0Au) >= 0) {
        value = rom8(g, NEON_TIGER_STAND_WAIT_DATA_2 + ((uint8_t)g->a & 3u));
    } else {
        value = rom8(g, NEON_TIGER_STAND_WAIT_DATA + ((uint8_t)g->a & 3u));
    }
    set_obj8(g, OBJ_SUB_STATE, value);
    set_obj8(g, OBJ_STEP, 0u);
    set_obj8(g, 0x3Bu, 0u);
    set_obj8(g, OBJ_WEAKNESS, 0x19u);
    set_ram8(g, WRAM_SCENE_VARS + 4u, 0x19u);
}

ROUTINE(neon_tiger_stand_guard) {
    add_obj8(g, 0x39u, -1);
    if (obj8(g, 0x39u) != 0u) {
        return;
    }
    if (ram8(g, WRAM_PLAYER_SUB_STATE) == 0x74u) {
        set_obj8(g, OBJ_SUB_STATE, 0u);
        set_obj8(g, OBJ_STEP, 0u);
        return;
    }
    set_obj8(g, 0x3Du, 0u);
    random(g);
    uint8_t value = 0u;
    if ((int8_t)((obj8(g, OBJ_HEALTH) & 0x7Fu) - 0x0Au) >= 0) {
        value = rom8(g, NEON_TIGER_STAND_WAIT_DATA_2 + ((uint8_t)g->a & 3u));
    } else {
        value = rom8(g, NEON_TIGER_STAND_WAIT_DATA + ((uint8_t)g->a & 3u));
    }
    set_obj8(g, OBJ_SUB_STATE, value);
    set_obj8(g, OBJ_STEP, 0u);
    set_obj8(g, 0x3Bu, 0u);
    set_obj8(g, OBJ_WEAKNESS, 0x19u);
    set_ram8(g, WRAM_SCENE_VARS + 4u, 0x19u);
}

ROUTINE(neon_tiger_circle_room) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: neon_tiger_circle_room_begin(g); break;
    case 2u: neon_tiger_circle_room_leap(g); break;
    case 4u: neon_tiger_circle_room_next(g); break;
    default: break;
    }
}

ROUTINE(neon_tiger_circle_room_begin) {
    set_obj8(g, 0x3Bu, 0u);
    set_obj8(g, 0x3Au, 0u);
    set_obj8(g, OBJ_STEP, 2u);
    neon_tiger_run_leap(g);
}

ROUTINE(neon_tiger_circle_room_leap) {
    neon_tiger_run_leap(g);
    if (g->c) {
        set_obj8(g, OBJ_STEP, 4u);
    }
}

ROUTINE(neon_tiger_circle_room_next) {
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        return;
    }
    add_obj8(g, 0x3Bu, 1);
    if ((int8_t)(obj8(g, 0x3Bu) - 4u) < 0) {
        set_obj8(g, 0x3Au, 0u);
        set_obj8(g, OBJ_STEP, 2u);
        neon_tiger_run_leap(g);
        return;
    }
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
    set_obj8(g, 0x3Bu, 0u);
    set_obj8(g, 0x3Au, 0u);
    start_anim(g, 0u);
}

ROUTINE(neon_tiger_leap_to_wall) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: neon_tiger_leap_to_wall_begin(g); break;
    case 2u: neon_tiger_leap_to_wall_fly(g); break;
    case 4u: neon_tiger_leap_to_wall_end(g); break;
    default: break;
    }
}

ROUTINE(neon_tiger_leap_to_wall_begin) {
    set_obj8(g, 0x3Bu, 0u);
    set_obj8(g, 0x3Au, 0u);
    set_obj8(g, OBJ_STEP, 2u);
    neon_tiger_run_leap(g);
}

ROUTINE(neon_tiger_leap_to_wall_fly) {
    neon_tiger_run_leap(g);
    if (g->c) {
        set_obj8(g, OBJ_STEP, 4u);
    }
}

ROUTINE(neon_tiger_leap_to_wall_end) {
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        return;
    }
    set_obj8(g, OBJ_SUB_STATE, 6u);
    set_obj8(g, OBJ_STEP, 0u);
    set_obj8(g, 0x3Du, 1u);
    set_obj8(g, 0x39u, 0x1Eu);
}

ROUTINE(neon_tiger_cling_to_wall) {
    add_obj8(g, 0x39u, -1);
    if (obj8(g, 0x39u) == 0u) {
        set_obj8(g, OBJ_STEP, 0u);
        random(g);
        set_obj8(g, OBJ_SUB_STATE, rom8(g, NEON_TIGER_CLING_TO_WALL_DATA + ((uint8_t)g->a & 3u)));
        if (rom8(g, NEON_TIGER_CLING_TO_WALL_DATA + ((uint8_t)g->a & 3u)) == 2u) {
            set_obj8(g, 0x3Bu, 1u);
            set_obj8(g, 0x3Au, 0u);
            set_obj8(g, OBJ_STEP, 2u);
            neon_tiger_run_leap(g);
            return;
        }
        set_obj8(g, 0x3Bu, 1u);
    }
}

ROUTINE(neon_tiger_pounce) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: neon_tiger_pounce_begin(g); break;
    case 2u: neon_tiger_pounce_fall(g); break;
    case 4u: neon_tiger_pounce_land(g); break;
    default: break;
    }
}

ROUTINE(neon_tiger_pounce_begin) {
    set_obj16(g, OBJ_X_SPEED, (ram16(g, WRAM_PLAYER_X) - obj16(g, OBJ_X)) << 3);
    set_obj16(g, OBJ_Y_SPEED, 0xFE00u);
    set_obj8(g, OBJ_Y_ACCEL, 0x40u);
    set_obj8(g, OBJ_STEP, 2u);
    g->a = 0xFE0Bu;
    set_anim(g);
}

ROUTINE(neon_tiger_pounce_fall) {
    move_brake_both(g);
    collide_terrain(g);
    uint8_t index = 0u;
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 4u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        play_sound_centred(g, 0x73u);
        set_obj8(g, 0x3Bu, 0u);
        neon_tiger_spawn_claw_slash(g);
        set_obj8(g, OBJ_STEP, 4u);
        start_anim(g, 0x0Fu);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(neon_tiger_pounce_land) {
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, OBJ_SUB_STATE, 0u);
        set_obj8(g, OBJ_STEP, 0u);
        start_anim(g, 0u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(neon_tiger_shoot) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: neon_tiger_shoot_begin(g); break;
    case 2u: neon_tiger_shoot_fire(g); break;
    case 4u: neon_tiger_shoot_next(g); break;
    default: break;
    }
}

ROUTINE(neon_tiger_shoot_begin) {
    direction_to_player(g);
    set_obj8(g, 0x39u, (uint8_t)g->a);
    set_obj8(g, 0x3Au, 4u);
    set_obj8(g, OBJ_STEP, 2u);
    start_anim(g, (obj8(g, 0x3Du) & 1u) + 0x0Du);
}

ROUTINE(neon_tiger_shoot_fire) {
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x40u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, 0x3Cu, (rom8(g, NEON_TIGER_SHOOT_FIRE_DATA + obj8(g, 0x3Au)) + obj8(g, 0x39u)) & 0x1Fu);
        neon_tiger_spawn_ray(g);
        uint16_t second = g->y;
        play_sound_centred(g, 0x72u);
        set_obj8(g, OBJ_STEP, 4u);
        index = second;
    }
    g->y = index;
}

ROUTINE(neon_tiger_shoot_next) {
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        return;
    }
    add_obj8(g, 0x3Au, -1);
    if ((obj8(g, 0x3Au) & 0x80u) == 0u) {
        set_obj8(g, OBJ_STEP, 2u);
        return;
    }
    if (obj8(g, 0x3Du) == 0u) {
        set_obj8(g, OBJ_SUB_STATE, 0u);
        set_obj8(g, OBJ_STEP, 0u);
        set_obj8(g, 0x39u, 0x3Cu);
        return;
    }
    set_obj8(g, OBJ_SUB_STATE, 6u);
    set_obj8(g, OBJ_STEP, 0u);
    set_obj8(g, 0x39u, 0x1Eu);
    start_anim(g, 8u);
}

ROUTINE(neon_tiger_dash) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: neon_tiger_dash_begin(g); break;
    case 2u: neon_tiger_dash_glow(g); break;
    case 4u: neon_tiger_dash_crouch(g); break;
    case 6u: neon_tiger_dash_run(g); break;
    case 8u: neon_tiger_dash_slash(g); break;
    case 0x0Au: neon_tiger_dash_slash_end(g); break;
    case 0x0Cu: neon_tiger_dash_jump(g); break;
    case 0x0Eu: neon_tiger_dash_rise(g); break;
    case 0x10u: neon_tiger_dash_air_slash(g); break;
    case 0x12u: neon_tiger_dash_air_slash_end(g); break;
    case 0x14u: neon_tiger_dash_fall(g); break;
    case 0x16u: neon_tiger_dash_land(g); break;
    case 0x18u: neon_tiger_dash_glow_end(g); break;
    default: break;
    }
}

ROUTINE(neon_tiger_dash_begin) {
    object_face_player(g);
    set_obj8(g, 0x39u, 0x0Au);
    set_obj8(g, 0x36u, 0u);
    set_obj8(g, OBJ_STEP, 2u);
    set_obj8(g, OBJ_WEAKNESS, 1u);
    set_ram8(g, WRAM_SCENE_VARS + 4u, 1u);
    start_anim(g, 0x13u);
}

ROUTINE(neon_tiger_dash_glow) {
    add_obj8(g, 0x39u, -1);
    uint8_t index = 0u;
    if (obj8(g, 0x39u) != 0u) {
        index = (uint8_t)g->y;
    } else {
        add_obj8(g, 0x36u, 1);
        if (obj8(g, 0x36u) == 4u) {
            set_obj8(g, OBJ_ATTR, (obj8(g, OBJ_ATTR) & 0xF1u) | 8u);
            object_face_player(g);
            uint8_t value = 0u;
            if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
                value = 0xFCu;
            } else {
                value = 4u;
            }
            set_obj8(g, OBJ_X_SPEED + 1u, value);
            set_obj8(g, OBJ_X_SPEED, 0u);
            set_ram8(g, 0x1CDB0u, ram8(g, WRAM_PLAYER_X));
            set_obj8(g, OBJ_STEP, 4u);
            start_anim(g, 3u);
            return;
        }
        set_obj8(g, 0x39u, 0x0Au);
        neon_tiger_load_glow_palette(g);
        index = (uint8_t)g->y;
    }
    if ((ram8(g, WRAM_TASK_FRAMES) & 2u) == 0u) {
        set_obj8(g, OBJ_ATTR, (obj8(g, OBJ_ATTR) & 0xF1u) | 8u);
        g->y = index;
        return;
    }
    set_obj8(g, OBJ_ATTR, (obj8(g, OBJ_ATTR) & 0xF1u) | 0x0Cu);
    g->y = index;
}

ROUTINE(neon_tiger_start_dash) {
    (void)g;
}

ROUTINE(neon_tiger_dash_crouch) {
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, OBJ_STEP, 6u);
        start_anim(g, 4u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(neon_tiger_dash_run) {
    g->y = 0x0030u;
    check_player_near_x(g);
    uint8_t index = 0u;
    if (g->c) {
        index = 0x30u;
    } else {
        g->y = 0x0018u;
        check_player_near_y(g);
        if (!g->c) {
            set_obj8(g, OBJ_STEP, 8u);
            play_sound_centred(g, 0x73u);
            set_obj8(g, 0x3Bu, 0u);
            neon_tiger_spawn_claw_slash(g);
            start_anim(g, 0x0Fu);
            return;
        }
        index = 0x18u;
    }
    move_object_x(g);
    g->y = index;
    collide_terrain(g);
    uint8_t index_2 = 0u;
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 3u) == 0u) {
        if ((obj8(g, OBJ_X_SPEED + 1u) & 0x80u) != 0u) {
            if (obj8(g, OBJ_X) >= ram8(g, 0x1CDB0u)) {
                index_2 = (uint8_t)g->y;
            } else {
                set_obj8(g, OBJ_STEP, 0x0Cu);
                start_anim(g, 3u);
                index_2 = (uint8_t)g->y;
            }
        } else if (obj8(g, OBJ_X) >= ram8(g, 0x1CDB0u)) {
            set_obj8(g, OBJ_STEP, 0x0Cu);
            start_anim(g, 3u);
            index_2 = (uint8_t)g->y;
        } else {
            index_2 = (uint8_t)g->y;
        }
        g->y = index_2;
        return;
    }
    set_obj8(g, OBJ_STEP, 0x0Cu);
    start_anim(g, 3u);
    index_2 = (uint8_t)g->y;
    g->y = index_2;
}

ROUTINE(neon_tiger_dash_slash) {
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x40u) != 0u) {
        set_obj8(g, OBJ_STEP, 0x0Au);
    }
}

ROUTINE(neon_tiger_dash_slash_end) {
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, OBJ_STEP, 0x0Cu);
        start_anim(g, 3u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(neon_tiger_dash_jump) {
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        return;
    }
    set_obj8(g, OBJ_STEP, 0x0Eu);
    set_obj8(g, OBJ_Y_SPEED + 1u, 8u);
    set_obj8(g, OBJ_Y_SPEED, 0u);
    set_obj8(g, OBJ_X_SPEED, 0u);
    set_obj8(g, OBJ_X_SPEED + 1u, 0u);
    set_obj8(g, OBJ_Y_ACCEL, 0x40u);
    start_anim(g, 5u);
}

ROUTINE(neon_tiger_dash_rise) {
    move_brake_both(g);
    g->y = 0x0030u;
    check_player_near_x(g);
    uint8_t index = 0u;
    if (g->c) {
        index = 0x30u;
    } else {
        g->y = 0x0018u;
        check_player_near_y(g);
        if (!g->c) {
            set_obj8(g, OBJ_STEP, 0x10u);
            play_sound_centred(g, 0x73u);
            set_obj8(g, 0x3Bu, 1u);
            neon_tiger_spawn_claw_slash(g);
            start_anim(g, 0x10u);
            return;
        }
        index = 0x18u;
    }
    uint8_t index_2 = 0u;
    if ((obj8(g, OBJ_Y_SPEED + 1u) & 0x80u) == 0u) {
        index_2 = index;
    } else {
        set_obj8(g, OBJ_STEP, 0x14u);
        start_anim(g, 0x0Bu);
        index_2 = (uint8_t)g->y;
    }
    g->y = index_2;
}

ROUTINE(neon_tiger_dash_air_slash) {
    move_brake_both(g);
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x40u) != 0u) {
        set_obj8(g, OBJ_STEP, 0x12u);
    }
}

ROUTINE(neon_tiger_dash_air_slash_end) {
    move_brake_both(g);
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u) {
        set_obj8(g, OBJ_STEP, 0x14u);
    }
}

ROUTINE(neon_tiger_dash_fall) {
    move_brake_both(g);
    collide_terrain(g);
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 4u) == 0u) {
        return;
    }
    set_obj8(g, OBJ_STEP, 0x16u);
    play_sound_centred(g, 0x70u);
    start_anim(g, 0x0Cu);
    neon_tiger_dash_land(g);
}

ROUTINE(neon_tiger_dash_land) {
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, OBJ_STEP, 0x18u);
        set_obj8(g, 0x39u, 0x0Au);
        start_anim(g, 0u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(neon_tiger_dash_glow_end) {
    add_obj8(g, 0x39u, -1);
    uint8_t index = 0u;
    if (obj8(g, 0x39u) != 0u) {
        index = (uint8_t)g->y;
    } else {
        add_obj8(g, 0x36u, -1);
        if (obj8(g, 0x36u) == 0u) {
            neon_tiger_load_glow_palette(g);
            start_anim(g, 0u);
            set_obj8(g, OBJ_SUB_STATE, 0u);
            set_obj8(g, OBJ_STEP, 0u);
            set_obj8(g, OBJ_WEAKNESS, 0x19u);
            set_ram8(g, WRAM_SCENE_VARS + 4u, 0x19u);
            index = (uint8_t)g->y;
        } else {
            set_obj8(g, 0x39u, 0x0Au);
            neon_tiger_load_glow_palette(g);
            index = (uint8_t)g->y;
        }
    }
    g->y = index;
}

ROUTINE(neon_tiger_run_leap) {
    switch (obj8(g, 0x3Au)) {
    case 0u: neon_tiger_run_leap_begin(g); break;
    case 2u: neon_tiger_run_leap_crouch(g); break;
    case 4u: neon_tiger_run_leap_fly(g); break;
    case 6u: neon_tiger_run_leap_turn(g); break;
    default: break;
    }
}

ROUTINE(neon_tiger_run_leap_begin) {
    set_obj16(g, OBJ_X_SPEED, rom16(g, NEON_TIGER_RUN_LEAP_BEGIN_DATA + (uint8_t)(obj8(g, 0x3Bu) << 2)));
    set_obj16(g, OBJ_Y_SPEED, rom16(g, NEON_TIGER_RUN_LEAP_BEGIN_DATA_2 + (uint8_t)(obj8(g, 0x3Bu) << 2)));
    uint16_t value = 0u;
    if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
        value = obj16(g, OBJ_ATTR);
    } else {
        set_obj16(g, OBJ_X_SPEED, 0u - obj16(g, OBJ_X_SPEED));
        value = obj16(g, OBJ_X_SPEED);
    }
    uint8_t index = 0u;
    uint8_t value_2 = 0u;
    if (rom8(g, NEON_TIGER_RUN_LEAP_BEGIN_DATA_3 + obj8(g, 0x3Bu)) == 0u) {
        value_2 = high_byte(value);
        index = (uint8_t)g->y;
    } else {
        g->a = (high_byte(value) << 8) | rom8(g, NEON_TIGER_RUN_LEAP_BEGIN_DATA_3 + obj8(g, 0x3Bu));
        set_anim(g);
        value_2 = high_byte(g->a);
        index = (uint8_t)g->y;
    }
    set_obj8(g, 0x3Au, 2u);
    g->a = (value_2 << 8) | 2u;
    g->y = index;
    g->c = false;
}

ROUTINE(neon_tiger_run_leap_crouch) {
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, 0x3Au, 4u);
        set_obj8(g, OBJ_FLOOR_SNAP_OFF, 1u);
        start_anim(g, rom8(g, NEON_TIGER_RUN_LEAP_CROUCH_DATA + obj8(g, 0x3Bu)));
        index = (uint8_t)g->y;
    }
    g->y = index;
    g->c = false;
}

ROUTINE(neon_tiger_run_leap_fly) {
    move_object(g);
    collide_terrain(g);
    uint8_t index = 0u;
    if ((obj8(g, 0x3Bu) & 1u) == 0u) {
        if ((obj8(g, OBJ_TERRAIN_TOUCH) & 3u) == 0u) {
            index = (uint8_t)g->y;
        } else {
            neon_tiger_run_leap_land(g);
            set_obj8(g, 0x3Au, 6u);
            index = (uint8_t)g->y;
        }
    } else {
        if ((obj8(g, OBJ_TERRAIN_TOUCH) & 0x0Cu) != 0u) {
            neon_tiger_run_leap_land(g);
            return;
        }
        index = (uint8_t)g->y;
    }
    g->y = index;
    g->c = false;
}

ROUTINE(neon_tiger_run_leap_land) {
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0u);
    uint8_t value = obj8(g, 0x3Bu);
    if (value == 3u) {
        play_sound_centred(g, 0x70u);
    }
    start_anim(g, rom8(g, NEON_TIGER_RUN_LEAP_LAND_DATA + value));
    g->c = true;
}

ROUTINE(neon_tiger_run_leap_turn) {
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        g->c = false;
        return;
    }
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) ^ 0x40u);
    start_anim(g, 8u);
    g->c = true;
}

ROUTINE(neon_tiger_knocked_back) {
    if (obj8(g, OBJ_STEP) == 0u) {
        set_obj8(g, 0x37u, 0xF0u);
        if (obj8(g, 0x36u) != 0u) {
            set_obj8(g, 0x39u, 0x0Au);
        }
        uint8_t value = 0u;
        if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
            value = 1u;
        } else {
            value = 0xFFu;
        }
        set_obj8(g, OBJ_X_SPEED + 1u, value);
        set_obj8(g, OBJ_X_SPEED, 0u);
        set_obj8(g, OBJ_Y_SPEED, 0u);
        set_obj8(g, OBJ_Y_SPEED + 1u, 2u);
        set_obj8(g, OBJ_Y_ACCEL, 0x40u);
        set_obj8(g, OBJ_X_ACCEL, 0u);
        set_obj8(g, OBJ_STEP, 4u);
        return;
    }
    uint8_t index = 0u;
    if (obj8(g, 0x36u) != 0u) {
        add_obj8(g, 0x39u, -1);
        if (obj8(g, 0x39u) != 0u) {
            index = (uint8_t)g->y;
            move_brake_both(g);
            g->y = index;
            collide_terrain(g);
            if ((obj8(g, OBJ_TERRAIN_TOUCH) & 3u) != 0u) {
                set_obj8(g, OBJ_X_SPEED, 0u);
                set_obj8(g, OBJ_X_SPEED + 1u, 0u);
            }
            if ((obj8(g, OBJ_TERRAIN_TOUCH) & 4u) != 0u) {
                set_obj8(g, 0x37u, 0x5Au);
                set_obj8(g, OBJ_SUB_STATE, 4u);
                set_obj8(g, OBJ_STEP, 0u);
            }
            return;
        }
        set_obj8(g, 0x39u, 0x0Au);
        add_obj8(g, 0x36u, -1);
    }
    neon_tiger_load_glow_palette(g);
    index = (uint8_t)g->y;
    move_brake_both(g);
    g->y = index;
    collide_terrain(g);
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 3u) != 0u) {
        set_obj8(g, OBJ_X_SPEED, 0u);
        set_obj8(g, OBJ_X_SPEED + 1u, 0u);
    }
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 4u) != 0u) {
        set_obj8(g, 0x37u, 0x5Au);
        set_obj8(g, OBJ_SUB_STATE, 4u);
        set_obj8(g, OBJ_STEP, 0u);
    }
}

ROUTINE(neon_tiger_defeat) {
    g->x = obj8(g, 0x3Au);
    switch (obj8(g, 0x3Au)) {
    case 0u: neon_tiger_defeat_begin(g); break;
    case 2u: neon_tiger_defeat_explode(g); break;
    case 4u: neon_tiger_defeat_end(g); break;
    default: break;
    }
}

ROUTINE(neon_tiger_defeat_begin) {
    set_obj8(g, OBJ_PARAM, 0u);
    boss_death_begin(g);
}

ROUTINE(neon_tiger_defeat_explode) {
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

ROUTINE(neon_tiger_defeat_end) {
    uint16_t second = g->y;
    check_stage_12(g);
    uint8_t index = 0u;
    if (g->z) {
        end_rematch(g);
        set_ram8(g, WRAM_REMATCHES_WON, ram8(g, WRAM_REMATCHES_WON) | 8u);
        index = (uint8_t)g->y;
    } else {
        set_ram8(g, WRAM_WEAPON_ENERGY + 8u, 0xFFu);
        add_ram8(g, WRAM_STAGE_END, 1);
        index = second;
    }
    g->y = index;
    remove_object(g);
}

ROUTINE(neon_tiger_load_glow_palette) {
    g->x = 0x00C0u;
    g->y = rom16(g, NEON_TIGER_LOAD_GLOW_PALETTE_DATA + (uint16_t)((obj8(g, 0x36u) & 3u) << 1));
    load_palette_set_at(g);
    g->a = rom16(g, NEON_TIGER_LOAD_GLOW_PALETTE_DATA_2 + (uint16_t)((obj8(g, 0x36u) & 3u) << 1));
    g->x = 0x00E0u;
    g->y = rom16(g, NEON_TIGER_LOAD_GLOW_PALETTE_DATA_2 + (uint16_t)((obj8(g, 0x36u) & 3u) << 1));
    load_palette_set_at(g);
    g->y = (uint8_t)g->y;
}

ROUTINE(neon_tiger_spawn_claw_slash) {
    find_enemy_shot_slot(g);
    uint16_t slot = g->x;
    if (g->z) {
        neon_tiger_init_shot(g);
        set_near8(g, slot + OBJ_PARAM, obj8(g, 0x3Bu));
        set_near8(g, slot + 0x3Cu, 2u);
    }
}

ROUTINE(neon_tiger_spawn_ray) {
    uint16_t second = g->y;
    find_enemy_shot_slot(g);
    uint16_t slot = g->x;
    uint16_t index_2 = 0u;
    uint8_t value_2 = 0u;
    uint8_t value_3 = 0u;
    if (!g->z) {
        value_2 = high_byte(g->a);
        value_3 = (uint8_t)g->a;
        index_2 = second;
    } else {
        neon_tiger_init_shot(g);
        set_near8(g, slot + OBJ_PARAM, (obj8(g, 0x3Cu) << 1) | obj8(g, 0x3Du));
        set_near8(g, slot + 0x3Cu, 0u);
        uint16_t index = 0u;
        if ((obj8(g, 0x3Du) & 1u) == 0u) {
            index = 0u;
        } else {
            index = 4u;
        }
        set_near16(g, slot + OBJ_Y, rom16(g, NEON_TIGER_SPAWN_RAY_DATA_2 + index) + obj16(g, OBJ_Y));
        uint16_t value = 0u;
        if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
            value = rom16(g, NEON_TIGER_SPAWN_RAY_DATA + index);
        } else {
            value = 0u - rom16(g, NEON_TIGER_SPAWN_RAY_DATA + index);
        }
        set_near16(g, slot + OBJ_X, value + obj16(g, OBJ_X));
        value_2 = high_byte(near16(g, slot + OBJ_X));
        value_3 = near16(g, slot + OBJ_X);
        index_2 = index;
    }
    g->a = (value_2 << 8) | value_3;
    g->y = (uint8_t)index_2;
}

ROUTINE(neon_tiger_init_shot) {
    set_near8(g, g->x, near8(g, g->x) + 1u);
    set_near8(g, g->x + OBJ_TYPE, 0x25u);
    set_near8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
    set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET) + 1u);
    set_near8(g, g->x + OBJ_ATTR, (obj8(g, OBJ_ATTR) | obj8(g, 0x38u)) + 2u);
    set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X));
    set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y));
    set_near16(g, g->x + 0x38u, g->dp);
    g->a = g->dp;
}
