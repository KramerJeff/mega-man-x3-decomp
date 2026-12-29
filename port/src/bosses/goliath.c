#include "helpers.h"

ROUTINE(update_goliath) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: goliath_start(g); break;
    case 2u: goliath_run(g); break;
    case 4u: goliath_defeat(g); break;
    case 6u: goliath_caught(g); break;
    case 8u: goliath_resume(g); break;
    case 0x0Au: goliath_stunned(g); break;
    default: break;
    }
}

ROUTINE(goliath_caught) {
    if ((obj8(g, 0x33u) & 0x80u) == 0u) {
        add_obj8(g, OBJ_INVULNERABLE, -1);
        if (obj8(g, OBJ_INVULNERABLE) != 0u) {
            goliath_run(g);
            return;
        }
    }
    run_gravity_well_catch(g);
}

ROUTINE(goliath_resume) {
    set_obj8(g, OBJ_STATE, 2u);
    goliath_run(g);
}

ROUTINE(goliath_stunned) {
    run_enemy_stun_undrawn(g);
    if (obj8(g, OBJ_STATE) != 4u) {
        goliath_run(g);
        return;
    }
    set_obj8(g, OBJ_STATE, 4u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
    set_obj8(g, 0x3Bu, 0u);
    set_obj8(g, 0x34u, 0u);
    set_obj8(g, OBJ_X_SPEED, 0u);
    set_obj8(g, OBJ_X_SPEED + 1u, 0u);
    set_obj8(g, OBJ_Y_SPEED, 0u);
    set_obj8(g, OBJ_Y_SPEED + 1u, 0u);
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | obj8(g, 0x38u));
    set_a8(g, 0xF6u);
    g->y = 1u;
    sound_queue_long(g);
    player_enter_door(g);
    set_ram8(g, WRAM_SCENE_VARS + 1u, obj8(g, OBJ_STATE));
    set_ram8(g, WRAM_SCENE_VARS + 2u, obj8(g, OBJ_SUB_STATE));
    set_ram8(g, WRAM_SCENE_VARS + 3u, obj8(g, OBJ_STEP));
    step_anim(g);
    load_frame_tiles(g);
}

ROUTINE(goliath_start) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: goliath_start_load(g); break;
    case 2u: goliath_start_place(g); break;
    case 4u: goliath_intro(g); break;
    default: break;
    }
}

ROUTINE(goliath_start_load) {
    init_object(g);
    set_ram8(g, WRAM_SCENE_VARS + 4u, obj8(g, OBJ_WEAKNESS));
    set_obj8(g, OBJ_SUB_STATE, 2u);
    set_ram8(g, WRAM_SCENE_VARS + 2u, 2u);
    set_obj8(g, OBJ_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
    set_obj8(g, 0x37u, 0u);
    set_obj8(g, 0x35u, 0u);
    player_enter_door(g);
}

ROUTINE(goliath_start_place) {
    if (ram8(g, WRAM_GAME_SUB_STEP + 6u) != 0u) {
        return;
    }
    set_obj8(g, OBJ_TILE_BASE, 0u);
    set_obj8(g, OBJ_HEALTH, 0u);
    set_obj8(g, OBJ_LAYER, 6u);
    set_obj8(g, 0x38u, 0x29u);
    set_obj16(g, OBJ_X, ram16(g, WRAM_CAMERA_X) + 0x00C0u);
    set_obj16(g, OBJ_Y_ACCEL, ram16(g, WRAM_CAMERA_Y) + 0x0098u);
    set_obj16(g, OBJ_Y, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0x0020u);
    set_obj16(g, OBJ_X_SPEED, 0x00F0u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)GOLIATH_START_PLACE_DATA);
    set_obj16(g, OBJ_TILE_SET, (uint16_t)GOLIATH_FRAME_TILES);
    set_ram16(g, WRAM_BOSS_OBJECT, g->dp);
    set_obj8(g, OBJ_SUB_STATE, 4u);
    set_obj8(g, 0x39u, 0x1Eu);
    goliath_spawn_overlay(g);
    set_ram8(g, WRAM_SCENE_VARS + 5u, 0u);
    start_anim(g, 0u);
    goliath_intro(g);
}

ROUTINE(goliath_intro) {
    g->x = obj8(g, OBJ_STEP);
    switch (obj8(g, OBJ_STEP)) {
    case 0u: goliath_intro_wait(g); break;
    case 2u: goliath_intro_beam_in(g); break;
    case 4u: goliath_intro_wait_for_message(g); break;
    case 6u: goliath_intro_fill_health(g); break;
    default: break;
    }
    draw_on_screen(g);
    step_anim(g);
    load_frame_tiles(g);
}

ROUTINE(goliath_intro_wait) {
    if (obj8(g, 0x39u) == 0u) {
        set_obj8(g, OBJ_STEP, 2u);
        return;
    }
    add_obj8(g, 0x39u, -1);
}

ROUTINE(goliath_intro_beam_in) {
    beam_in_as_two_images(g);
    if (g->z) {
        set_obj16(g, OBJ_Y_SPEED, 0u);
        set_obj16(g, OBJ_X_SPEED, 0u);
        set_obj16(g, OBJ_Y_ACCEL, 0u);
        set_obj8(g, OBJ_STEP, 4u);
        set_ram8(g, 8u, 0x1Cu);
        set_a8(g, 0x1Cu);
        open_message_window(g);
    }
}

ROUTINE(goliath_intro_wait_for_message) {
    if ((ram8(g, WRAM_MESSAGE_STATE) & 0x80u) == 0u) {
        set_obj8(g, OBJ_STEP, 6u);
        set_obj8(g, 0x39u, 2u);
    }
}

ROUTINE(goliath_intro_fill_health) {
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
        set_obj8(g, 0x39u, 0x1Eu);
        set_obj8(g, OBJ_STATE, 2u);
        set_obj8(g, OBJ_SUB_STATE, 8u);
        set_obj8(g, OBJ_STEP, 0u);
        player_end_scene_wait(g);
        set_a8(g, 0x22u);
        sound_play_song_long(g);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(goliath_run) {
    end_if_player_dead(g);
    blink_boss_after_hit(g);
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: goliath_lob(g); break;
    case 2u:
    case 4u: goliath_dash(g); break;
    case 6u: goliath_beam(g); break;
    case 8u: goliath_wait(g); break;
    default: break;
    }
    draw_on_screen(g);
    take_shot_hits(g);
    uint16_t second = g->y;
    uint8_t index = 0u;
    if (!g->n) {
        if (!g->z) {
            play_sound_here(g, 0x21u);
            set_obj8(g, 0x37u, 0x3Cu);
            set_obj8(g, OBJ_WEAKNESS, 1u);
            set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xF1u);
            index = second;
        } else if (obj8(g, OBJ_HEALTH) == 0u) {
            set_obj8(g, OBJ_STATE, 4u);
            set_obj8(g, OBJ_SUB_STATE, 0u);
            set_obj8(g, OBJ_STEP, 0u);
            set_obj8(g, 0x3Bu, 0u);
            set_obj8(g, 0x34u, 0u);
            set_obj8(g, OBJ_X_SPEED, 0u);
            set_obj8(g, OBJ_X_SPEED + 1u, 0u);
            set_obj8(g, OBJ_Y_SPEED, 0u);
            set_obj8(g, OBJ_Y_SPEED + 1u, 0u);
            set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | obj8(g, 0x38u));
            set_a8(g, 0xF6u);
            g->y = 1u;
            sound_queue_long(g);
            player_enter_door(g);
            index = 1u;
        } else {
            hurt_player_on_touch(g);
            index = (uint8_t)g->y;
        }
        set_ram8(g, WRAM_SCENE_VARS + 1u, obj8(g, OBJ_STATE));
        set_ram8(g, WRAM_SCENE_VARS + 2u, obj8(g, OBJ_SUB_STATE));
        set_ram8(g, WRAM_SCENE_VARS + 3u, obj8(g, OBJ_STEP));
        g->y = index;
        step_anim(g);
        load_frame_tiles(g);
        return;
    }
    set_obj8(g, OBJ_STATE, 4u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
    set_obj8(g, 0x3Bu, 0u);
    set_obj8(g, 0x34u, 0u);
    set_obj8(g, OBJ_X_SPEED, 0u);
    set_obj8(g, OBJ_X_SPEED + 1u, 0u);
    set_obj8(g, OBJ_Y_SPEED, 0u);
    set_obj8(g, OBJ_Y_SPEED + 1u, 0u);
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | obj8(g, 0x38u));
    set_a8(g, 0xF6u);
    g->y = 1u;
    sound_queue_long(g);
    player_enter_door(g);
    index = 1u;
    set_ram8(g, WRAM_SCENE_VARS + 1u, obj8(g, OBJ_STATE));
    set_ram8(g, WRAM_SCENE_VARS + 2u, obj8(g, OBJ_SUB_STATE));
    set_ram8(g, WRAM_SCENE_VARS + 3u, obj8(g, OBJ_STEP));
    g->y = index;
    step_anim(g);
    load_frame_tiles(g);
}

ROUTINE(goliath_lob) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: goliath_lob_begin(g); break;
    case 2u: goliath_lob_fire(g); break;
    case 4u: goliath_lob_next(g); break;
    case 6u: goliath_lob_end(g); break;
    default: break;
    }
}

ROUTINE(goliath_lob_begin) {
    object_face_player(g);
    set_obj8(g, 0x3Au, 3u);
    set_obj8(g, OBJ_STEP, 2u);
    set_ram8(g, WRAM_SCENE_VARS + 5u, 1u);
    start_anim(g, 1u);
}

ROUTINE(goliath_lob_fire) {
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x40u) != 0u) {
        set_obj8(g, OBJ_STEP, 4u);
        goliath_spawn_lobbed_shot(g);
        play_sound_here(g, 0x58u);
    }
}

ROUTINE(goliath_lob_next) {
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        if (obj8(g, 0x3Au) != 0u) {
            set_obj8(g, OBJ_STEP, 2u);
            return;
        }
        set_obj8(g, OBJ_STEP, 6u);
        set_ram8(g, WRAM_SCENE_VARS + 5u, 2u);
        start_anim(g, 2u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(goliath_lob_end) {
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, 0x39u, 0x78u);
        set_obj8(g, OBJ_SUB_STATE, 8u);
        set_obj8(g, OBJ_STEP, 1u);
        set_obj8(g, 0x35u, 1u);
        set_ram8(g, WRAM_SCENE_VARS + 5u, 0u);
        start_anim(g, 0u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(goliath_dash) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: goliath_dash_begin(g); break;
    case 2u: goliath_dash_speed_up(g); break;
    case 4u: goliath_dash_ram(g); break;
    case 6u: goliath_dash_hit_wall(g); break;
    case 8u: goliath_dash_end(g); break;
    default: break;
    }
}

ROUTINE(goliath_dash_begin) {
    set_obj8(g, 0x3Cu, 0u);
    uint8_t index = 0u;
    if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
        index = 0xD0u;
    } else {
        index = 0x30u;
    }
    set_obj8(g, OBJ_PROBE_X, index);
    set_obj8(g, OBJ_PROBE_Y, 0u);
    probe_terrain_long(g);
    if (((uint8_t)g->a & 3u) != 0u) {
        set_obj8(g, 0x3Cu, obj8(g, 0x3Cu) | 1u);
    }
    set_obj8(g, OBJ_STEP, 2u);
    set_obj8(g, OBJ_X_SPEED, 0u);
    set_obj8(g, OBJ_X_SPEED + 1u, 0u);
    set_ram8(g, WRAM_SCENE_VARS + 5u, 3u);
    start_anim(g, 3u);
    play_sound_centred(g, 0x31u);
    goliath_dash_speed_up(g);
}

ROUTINE(goliath_dash_speed_up) {
    goliath_dash_move(g);
    goliath_spawn_dash_smoke(g);
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u) {
        set_obj8(g, OBJ_STEP, 4u);
        goliath_spawn_dash_hitbox(g);
    }
}

ROUTINE(goliath_dash_ram) {
    goliath_dash_move(g);
    goliath_spawn_dash_smoke(g);
    probe_terrain_long(g);
    uint8_t index = 0u;
    if (((uint8_t)g->a & 3u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        set_a8(g, 0x32u);
        start_shake_x(g);
        uint16_t second = g->y;
        set_obj8(g, 0x39u, 0x32u);
        set_obj8(g, OBJ_STEP, 6u);
        play_sound_here(g, 0x49u);
        index = second;
    }
    g->y = index;
}

ROUTINE(goliath_dash_hit_wall) {
    add_obj8(g, 0x39u, -1);
    uint8_t index = 0u;
    if (obj8(g, 0x39u) == 0u) {
        set_obj8(g, OBJ_STEP, 8u);
        set_ram8(g, WRAM_SCENE_VARS + 5u, 4u);
        start_anim(g, 4u);
        uint16_t second = g->y;
        if ((obj8(g, 0x3Cu) & 2u) == 0u) {
            index = (uint8_t)g->y;
        } else {
            set_obj8(g, 0x3Cu, obj8(g, 0x3Cu) & 0xFDu);
            player_end_scene_wait(g);
            index = second;
        }
    } else if (ram8(g, WRAM_PLAYER_SUB_STATE) != 0x12u) {
        index = (uint8_t)g->y;
    } else {
        if (ram8(g, WRAM_PLAYER_BLINK_TIMER) == 0u) {
            player_enter_door(g);
            set_obj8(g, 0x3Cu, obj8(g, 0x3Cu) | 2u);
            return;
        }
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(goliath_dash_end) {
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, 0x39u, 0x30u);
        set_obj8(g, OBJ_SUB_STATE, 8u);
        set_obj8(g, OBJ_STEP, 0u);
        set_ram8(g, WRAM_SCENE_VARS + 5u, 0u);
        start_anim(g, 0u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(goliath_beam) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: goliath_beam_begin(g); break;
    case 2u: goliath_beam_charge(g); break;
    case 4u: goliath_beam_fire(g); break;
    case 6u: goliath_beam_recover(g); break;
    case 8u: goliath_beam_end(g); break;
    default: break;
    }
}

ROUTINE(goliath_beam_begin) {
    object_face_player(g);
    set_obj8(g, OBJ_STEP, 2u);
    set_obj8(g, OBJ_WEAKNESS, 1u);
    set_ram8(g, WRAM_SCENE_VARS + 4u, 1u);
    random(g);
    set_obj8(g, 0x39u, rom8(g, GOLIATH_BEAM_BEGIN_DATA + ((uint8_t)g->a & 3u)));
    set_obj8(g, 0x3Au, rom8(g, GOLIATH_BEAM_BEGIN_DATA_2 + ((uint8_t)g->a & 3u)));
    set_ram8(g, WRAM_SCENE_VARS + 5u, 5u);
    start_anim(g, 5u);
}

ROUTINE(goliath_beam_charge) {
    uint16_t second = g->y;
    goliath_flicker(g);
    add_obj8(g, 0x39u, -1);
    uint8_t index = 0u;
    if (obj8(g, 0x39u) != 0u) {
        index = second;
    } else {
        set_obj8(g, OBJ_STEP, 4u);
        set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xFDu);
        set_obj8(g, OBJ_WEAKNESS, 0x1Du);
        set_ram8(g, WRAM_SCENE_VARS + 4u, 0x1Du);
        set_ram8(g, WRAM_SCENE_VARS + 5u, 7u);
        start_anim(g, 7u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(goliath_beam_fire) {
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x40u) != 0u) {
        goliath_spawn_beam(g);
        set_obj8(g, OBJ_STEP, 6u);
        play_sound_centred(g, 4u);
    }
}

ROUTINE(goliath_beam_recover) {
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        return;
    }
    set_obj8(g, OBJ_STEP, 8u);
    set_ram8(g, WRAM_SCENE_VARS + 5u, 6u);
    start_anim(g, 6u);
}

ROUTINE(goliath_beam_end) {
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, 0x39u, 0x3Cu);
        set_obj8(g, OBJ_SUB_STATE, 8u);
        set_obj8(g, OBJ_STEP, 1u);
        set_ram8(g, WRAM_SCENE_VARS + 5u, 0u);
        start_anim(g, 0u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(goliath_wait) {
    if (obj8(g, 0x35u) == 0u) {
        object_face_player(g);
    }
    add_obj8(g, 0x39u, -1);
    if (obj8(g, 0x39u) == 0u) {
        set_obj8(g, 0x35u, 0u);
        if (obj8(g, OBJ_STEP) != 0u) {
            uint8_t value = 0u;
            if ((obj8(g, OBJ_STEP) & 1u) != 0u) {
                random(g);
                value = (((uint8_t)g->a & 1u) + 1u) << 1;
            } else {
                random(g);
                if (((uint8_t)g->a & 1u) != 0u) {
                    set_obj8(g, OBJ_SUB_STATE, 6u);
                    set_obj8(g, OBJ_STEP, 0u);
                    return;
                }
                value = (uint8_t)g->a & 1u;
            }
            set_obj8(g, OBJ_SUB_STATE, value);
            set_obj8(g, OBJ_STEP, 0u);
            return;
        }
        random(g);
        set_obj8(g, OBJ_SUB_STATE, ((uint8_t)g->a & 3u) << 1);
        set_obj8(g, OBJ_STEP, 0u);
    }
}

ROUTINE(goliath_defeat) {
    switch (obj8(g, 0x3Bu)) {
    case 0u: goliath_defeat_fall(g); break;
    case 2u: goliath_defeat_fade_to_white(g); break;
    case 4u: goliath_defeat_show_vile(g); break;
    case 6u: goliath_defeat_fade_back(g); break;
    case 8u: goliath_defeat_become_vile(g); break;
    default: break;
    }
}

ROUTINE(goliath_defeat_fall) {
    uint16_t index_3 = 0u;
    if (obj8(g, OBJ_FLOOR_SNAP_OFF) != 0u) {
        move_brake_both(g);
        collide_terrain(g);
        if ((obj8(g, OBJ_TERRAIN_TOUCH) & 4u) == 0u) {
            index_3 = g->y;
            draw_on_screen(g);
            g->y = index_3;
            step_anim(g);
            load_frame_tiles(g);
            return;
        }
        set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0u);
    }
    set_ram8(g, WRAM_SCENE_VARS + 5u, 0u);
    start_anim(g, 0u);
    set_obj8(g, 0x39u, 0x3Cu);
    set_ram8(g, WRAM_MESSAGE_FLAGS + 1u, ram8(g, WRAM_MESSAGE_FLAGS + 1u) | 0x80u);
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | obj8(g, 0x38u));
    set_obj8(g, 0x3Bu, 2u);
    save_boss_palettes(g);
    uint16_t index = 0x00DEu;
    do {
        set_ram16(g, 0x1C960u + index, 0x7FFFu);
        index = index - 2u;
    } while ((index & 0x8000u) == 0u);
    uint16_t index_2 = 0x003Eu;
    do {
        set_ram16(g, 0x1CAC0u + index_2, 0x7FFFu);
        index_2 = index_2 - 2u;
    } while ((index_2 & 0x8000u) == 0u);
    set_ram8(g, WRAM_SCENE_VARS + 4u, 0u);
    index_3 = g->y;
    draw_on_screen(g);
    g->y = index_3;
    step_anim(g);
    load_frame_tiles(g);
}

ROUTINE(goliath_defeat_fade_to_white) {
    goliath_spawn_explosions(g);
    if (obj8(g, 0x39u) == 0u) {
        if ((ram8(g, WRAM_SCENE_VARS + 4u) & 3u) == 3u) {
            set_obj8(g, 0x3Bu, 4u);
            set_ram8(g, WRAM_SECTION_DATA, 8u);
            start_load_section_sprites_long(g);
            return;
        }
        restore_boss_palettes(g);
    } else {
        add_obj8(g, 0x39u, -1);
    }
    draw_on_screen(g);
    step_anim(g);
    load_frame_tiles(g);
}

ROUTINE(goliath_defeat_show_vile) {
    uint8_t index_2 = 0u;
    if (ram8(g, WRAM_GAME_SUB_STEP + 6u) != 0u) {
        index_2 = (uint8_t)g->y;
    } else {
        uint8_t own_bank = g->db;
        copy_bytes(g, 0x7F0000u + 0xC960u, 0x7F0000u + 0xCB60u, 0x00E0u);
        g->db = 0x7Fu;
        copy_bytes(g, 0x7F0000u + 0xCAC0u, 0x000000u + 0x0480u, 0x0040u);
        g->db = 0x7Fu;
        g->db = own_bank;
        uint8_t index = 0x3Eu;
        do {
            set_ram16(g, 0x0480u + index, 0x7FFFu);
            index = index - 2u;
        } while (index != 0u);
        set_ram8(g, WRAM_PALETTE_DIRTY, 1u);
        add_obj8(g, OBJ_Y, 16);
        set_obj8(g, OBJ_SPRITE_SET, 0x77u);
        set_obj8(g, 0x3Bu, 6u);
        set_ram8(g, WRAM_SCENE_VARS + 4u, 0u);
        set_ram8(g, WRAM_SCENE_VARS + 5u, 0u);
        g->a = 0x7F00u;
        set_anim(g);
        index_2 = (uint8_t)g->y;
    }
    g->y = index_2;
}

ROUTINE(goliath_defeat_fade_back) {
    if ((ram8(g, WRAM_SCENE_VARS + 4u) & 3u) != 3u) {
        restore_boss_palettes(g);
        draw_on_screen(g);
        return;
    }
    set_obj8(g, 0x39u, 0x1Eu);
    set_obj8(g, 0x3Bu, 8u);
    draw_on_screen(g);
}

ROUTINE(goliath_defeat_become_vile) {
    add_obj8(g, 0x39u, -1);
    uint8_t index = 0u;
    if (obj8(g, 0x39u) != 0u) {
        index = (uint8_t)g->y;
    } else {
        g->x = 0x00A0u;
        g->y = 0x001Cu;
        load_palette_set_at(g);
        set_a8(g, 0x22u);
        g->x = (uint8_t)g->x;
        g->y = (uint8_t)g->y;
        sound_play_song_long(g);
        set_obj8(g, OBJ_TYPE, 0x61u);
        set_ram8(g, WRAM_MESSAGE_FLAGS + 1u, ram8(g, WRAM_MESSAGE_FLAGS + 1u) & 0x7Fu);
        set_obj8(g, OBJ_PARAM, 2u);
        set_obj8(g, OBJ_STATE, 0u);
        set_obj8(g, OBJ_SUB_STATE, 0u);
        set_obj8(g, OBJ_STEP, 0u);
        set_ram8(g, WRAM_SCENE_VARS + 1u, 0u);
        set_ram8(g, WRAM_SCENE_VARS + 2u, 0u);
        index = (uint8_t)g->y;
    }
    g->y = index;
    draw_on_screen(g);
}

ROUTINE(goliath_spawn_dash_smoke) {
    uint8_t index = 0u;
    if ((ram8(g, WRAM_TASK_FRAMES) & 3u) != 0u) {
        index = (uint8_t)g->y;
    } else {
        set_ram16(g, 0u, 0x0020u);
        set_ram16(g, 2u, 0x0028u);
        set_ram16(g, 4u, 0u);
        set_ram16(g, 6u, 0x00C0u);
        spawn_moving_smoke(g);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(goliath_spawn_explosions) {
    if ((ram8(g, WRAM_FRAME_COUNTER) & 7u) == 0u) {
        set_ram16(g, 0u, 0xFFF0u);
        set_ram16(g, 2u, 0xFFF0u);
        set_ram16(g, 4u, 0x0024u);
        set_ram16(g, 6u, 0x0024u);
        set_ram8(g, 8u, 0u);
        spawn_random_explosions(g);
    }
}

ROUTINE(goliath_flicker) {
    set_ram8(g, 0u, ram8(g, WRAM_FRAME_COUNTER) & 2u);
    set_obj8(g, OBJ_ATTR, (obj8(g, OBJ_ATTR) & 0xFDu) | ram8(g, 0u));
}

ROUTINE(goliath_dash_move) {
    if ((obj8(g, 0x3Cu) & 1u) != 0u) {
        return;
    }
    uint8_t value = 0u;
    if ((obj8(g, OBJ_X_SPEED + 1u) & 0x80u) == 0u) {
        value = obj8(g, OBJ_X_SPEED + 1u);
    } else {
        value = 0u - obj8(g, OBJ_X_SPEED + 1u);
    }
    if (value != 4u) {
        uint16_t value_2 = 0u;
        if ((obj8(g, OBJ_ATTR) & 0x40u) != 0u) {
            value_2 = obj16(g, OBJ_X_SPEED) + 0x0020u;
        } else {
            value_2 = obj16(g, OBJ_X_SPEED) - 0x0020u;
        }
        set_obj16(g, OBJ_X_SPEED, value_2);
    }
    if (obj8(g, OBJ_SUB_STATE) == 4u) {
        move_brake_both(g);
        return;
    }
    move_object_x(g);
}

ROUTINE(goliath_spawn_overlay) {
    find_effect_slot(g);
    uint8_t value = 0u;
    uint8_t value_2 = 0u;
    if (!g->z) {
        value = high_byte(g->a);
        value_2 = (uint8_t)g->a;
    } else {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x22u);
        set_near8(g, g->x + OBJ_TILE_BASE, 0u);
        set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
        set_near16(g, g->x + OBJ_Y_ACCEL, g->dp);
        value = high_byte(g->dp);
        value_2 = (uint8_t)g->dp;
    }
    g->a = (value << 8) | value_2;
}

ROUTINE(goliath_spawn_beam) {
    uint16_t second = g->y;
    find_enemy_shot_slot(g);
    uint16_t slot = g->x;
    if (g->z) {
        goliath_init_shot(g);
        set_near8(g, slot + 0x37u, obj8(g, 0x3Au));
        set_near8(g, slot + OBJ_PARAM, 4u);
    }
    g->y = (uint8_t)second;
}

ROUTINE(goliath_spawn_lobbed_shot) {
    uint16_t second = g->y;
    find_enemy_shot_slot(g);
    uint16_t slot = g->x;
    if (g->z) {
        goliath_init_shot(g);
        add_obj8(g, 0x3Au, -1);
        set_near8(g, slot + 0x37u, obj8(g, 0x3Au));
        set_near8(g, slot + OBJ_PARAM, 0u);
    }
    g->y = (uint8_t)second;
}

ROUTINE(goliath_spawn_dash_hitbox) {
    uint16_t second = g->y;
    find_enemy_shot_slot(g);
    uint16_t slot = g->x;
    if (g->z) {
        goliath_init_shot(g);
        set_near8(g, slot + OBJ_PARAM, 2u);
    }
    g->y = (uint8_t)second;
}

ROUTINE(goliath_init_shot) {
    set_near8(g, g->x, near8(g, g->x) + 1u);
    set_near8(g, g->x + OBJ_TYPE, 0x2Eu);
    set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET) + 1u);
    set_near8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
    set_near8(g, g->x + OBJ_ATTR, ((obj8(g, OBJ_ATTR) & 0xF9u) | obj8(g, 0x38u)) + 4u);
    set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X));
    set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y));
    set_near16(g, g->x + 0x38u, g->dp);
    g->a = g->dp;
}
