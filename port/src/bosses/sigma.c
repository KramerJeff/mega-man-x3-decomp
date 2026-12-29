#include "helpers.h"

ROUTINE(update_sigma) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: sigma_start(g); break;
    case 2u: sigma_run(g); break;
    case 4u: sigma_defeat(g); break;
    case 6u: sigma_caught(g); break;
    case 8u: sigma_resume(g); break;
    case 0x0Au: sigma_stunned(g); break;
    default: break;
    }
}

ROUTINE(sigma_caught) {
    if ((obj8(g, 0x33u) & 0x80u) == 0u) {
        add_obj8(g, OBJ_INVULNERABLE, -1);
        if (obj8(g, OBJ_INVULNERABLE) != 0u) {
            sigma_run(g);
            return;
        }
    }
    run_gravity_well_catch(g);
}

ROUTINE(sigma_resume) {
    set_obj8(g, OBJ_STATE, 2u);
    sigma_run(g);
}

ROUTINE(sigma_stunned) {
    run_enemy_stun_undrawn(g);
    if (obj8(g, OBJ_STATE) != 4u) {
        sigma_run(g);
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
    start_anim(g, 0u);
    set_ram8(g, WRAM_SCENE_VARS + 1u, obj8(g, OBJ_STATE));
    set_ram8(g, WRAM_SCENE_VARS + 2u, obj8(g, OBJ_SUB_STATE));
    set_ram8(g, WRAM_SCENE_VARS + 3u, obj8(g, OBJ_STEP));
    step_anim(g);
}

ROUTINE(sigma_start) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: sigma_start_load(g); break;
    case 2u: sigma_start_place(g); break;
    case 4u: sigma_intro(g); break;
    default: break;
    }
}

ROUTINE(sigma_start_load) {
    set_a8(g, 0xF6u);
    g->y = 1u;
    sound_queue_long(g);
    init_object(g);
    set_ram8(g, WRAM_SCENE_VARS + 4u, obj8(g, OBJ_WEAKNESS));
    set_obj8(g, OBJ_SUB_STATE, 2u);
    set_obj8(g, OBJ_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
    set_obj8(g, 0x37u, 0u);
    g->y = 0x0060u;
    queue_uploads_long(g);
    set_ram8(g, WRAM_SCENE_VARS + 10u, ram8(g, WRAM_SCENE_VARS + 10u) | 8u);
}

ROUTINE(sigma_start_place) {
    if (ram8(g, WRAM_GAME_SUB_STEP + 6u) != 0u) {
        return;
    }
    set_obj8(g, OBJ_TILE_BASE, 0u);
    set_obj8(g, OBJ_HEALTH, 0u);
    set_obj8(g, OBJ_LAYER, 6u);
    set_obj8(g, OBJ_ATTR, 0x29u);
    set_obj8(g, 0x38u, 0x29u);
    set_obj16(g, OBJ_X, ram16(g, WRAM_CAMERA_X) + 0x00D0u);
    set_obj16(g, OBJ_Y_ACCEL, ram16(g, WRAM_CAMERA_Y) + 0x00A0u);
    set_obj16(g, OBJ_Y, 0u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)SIGMA_START_PLACE_DATA);
    set_obj16(g, OBJ_Y_SPEED, 0x0020u);
    set_obj16(g, OBJ_X_SPEED, 0x00F0u);
    set_obj8(g, OBJ_SUB_STATE, 4u);
    set_obj8(g, 0x39u, 0x1Eu);
    g->a = 0u;
    set_anim(g);
}

ROUTINE(sigma_intro) {
    g->x = obj8(g, OBJ_STEP);
    switch (obj8(g, OBJ_STEP)) {
    case 0u: sigma_intro_wait_for_landing(g); break;
    case 2u: sigma_intro_wait_for_walk(g); break;
    case 4u: sigma_intro_make_shield(g); break;
    case 6u: sigma_intro_beam_in(g); break;
    case 8u: sigma_intro_talk(g); break;
    case 0x0Au: sigma_intro_fill_health(g); break;
    default: break;
    }
    draw_on_screen(g);
    step_anim(g);
}

ROUTINE(sigma_intro_wait_for_landing) {
    if ((ram8(g, WRAM_PLAYER_TERRAIN_TOUCH) & 4u) != 0u) {
        g->a = 0x0740u;
        force_walk_to_x(g);
        set_obj8(g, OBJ_STEP, 2u);
    }
}

ROUTINE(sigma_intro_wait_for_walk) {
    if ((int16_t)(ram16(g, WRAM_PLAYER_X) - 0x0742u) < 0) {
        set_ram16(g, WRAM_BOSS_OBJECT, g->dp);
        set_obj8(g, OBJ_STEP, 4u);
        set_ram8(g, WRAM_PLAYER_ATTR, ram8(g, WRAM_PLAYER_ATTR) | 0x40u);
    }
}

ROUTINE(sigma_intro_make_shield) {
    set_obj8(g, OBJ_STEP, 6u);
    set_obj8(g, 0x39u, 0u);
    set_ram8(g, 0x1CD91u, 0u);
    sigma_spawn_shield(g);
    start_anim(g, 0u);
}

ROUTINE(sigma_intro_beam_in) {
    beam_in_as_two_images(g);
    if (g->z) {
        set_obj8(g, OBJ_STEP, 8u);
        set_ram8(g, WRAM_SCENE_VARS + 3u, 8u);
        set_ram8(g, 8u, 0x32u);
        set_a8(g, 0x32u);
        open_message_window(g);
    }
}

ROUTINE(sigma_intro_talk) {
    if ((ram8(g, WRAM_MESSAGE_STATE) & 0x80u) == 0u) {
        set_obj8(g, OBJ_STEP, 0x0Au);
        set_obj8(g, 0x39u, 2u);
        return;
    }
    set_ram8(g, 0u, 0u);
    set_ram8(g, 1u, 1u);
    set_ram8(g, 2u, 0u);
    set_talking_anim(g);
}

ROUTINE(sigma_intro_fill_health) {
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
        set_obj8(g, 0x36u, 2u);
        set_a8(g, 2u);
        player_end_scene(g);
        set_a8(g, 0x2Du);
        sound_play_song_long(g);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(sigma_run) {
    end_if_player_dead(g);
    blink_boss_after_hit(g);
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: sigma_wait(g); break;
    case 2u: sigma_fireballs(g); break;
    case 4u: sigma_leap(g); break;
    case 6u: sigma_throw_shield(g); break;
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
            start_anim(g, 0u);
            index = (uint8_t)g->y;
        } else {
            hurt_player_on_touch(g);
            index = (uint8_t)g->y;
        }
        set_ram8(g, WRAM_SCENE_VARS + 1u, obj8(g, OBJ_STATE));
        set_ram8(g, WRAM_SCENE_VARS + 2u, obj8(g, OBJ_SUB_STATE));
        set_ram8(g, WRAM_SCENE_VARS + 3u, obj8(g, OBJ_STEP));
        g->y = index;
        step_anim(g);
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
    start_anim(g, 0u);
    index = (uint8_t)g->y;
    set_ram8(g, WRAM_SCENE_VARS + 1u, obj8(g, OBJ_STATE));
    set_ram8(g, WRAM_SCENE_VARS + 2u, obj8(g, OBJ_SUB_STATE));
    set_ram8(g, WRAM_SCENE_VARS + 3u, obj8(g, OBJ_STEP));
    g->y = index;
    step_anim(g);
}

ROUTINE(sigma_wait) {
    if ((obj8(g, OBJ_X) & 0x80u) != 0u) {
        set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xBFu);
    } else {
        set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | 0x40u);
    }
    if (obj8(g, OBJ_STEP) == 0u) {
        set_obj8(g, 0x39u, 0x3Cu);
        add_obj8(g, OBJ_STEP, 1);
        set_obj8(g, 0x3Bu, 0u);
    }
    add_obj8(g, 0x39u, -1);
    if (obj8(g, 0x39u) == 0u) {
        set_obj8(g, OBJ_SUB_STATE, obj8(g, 0x36u));
        set_obj8(g, OBJ_STEP, 0u);
    }
}

ROUTINE(sigma_fireballs) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: sigma_fireballs_begin(g); break;
    case 2u: sigma_fireballs_fire(g); break;
    case 4u: sigma_fireballs_next(g); break;
    default: break;
    }
}

ROUTINE(sigma_fireballs_begin) {
    set_obj8(g, 0x3Au, 5u);
    set_obj8(g, OBJ_STEP, 2u);
    start_anim(g, 6u);
}

ROUTINE(sigma_fireballs_fire) {
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x40u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, OBJ_STEP, 4u);
        sigma_recoil(g);
        uint16_t second = g->y;
        sigma_spawn_fireball(g);
        play_sound_here(g, 1u);
        index = second;
    }
    g->y = index;
}

ROUTINE(sigma_fireballs_next) {
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        if ((obj8(g, 0x3Au) & 0x80u) == 0u) {
            set_obj8(g, OBJ_STEP, 2u);
            return;
        }
        set_obj8(g, 0x36u, 2u);
        if (ram8(g, 0x1CD91u) == 0u) {
            set_obj8(g, 0x36u, 4u);
        }
        set_obj8(g, OBJ_SUB_STATE, 0u);
        set_obj8(g, OBJ_STEP, 0u);
        start_anim(g, 0u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(sigma_leap) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: sigma_leap_begin(g); break;
    case 2u: sigma_leap_rise(g); break;
    case 4u: sigma_leap_fire(g); break;
    case 6u: sigma_leap_fire_end(g); break;
    case 8u: sigma_leap_fall(g); break;
    case 0x0Au: sigma_leap_land(g); break;
    default: break;
    }
}

ROUTINE(sigma_leap_begin) {
    set_obj8(g, OBJ_STEP, 2u);
    set_obj8(g, OBJ_Y_SPEED + 1u, 6u);
    set_obj8(g, OBJ_Y_SPEED, 0u);
    uint8_t value = 0u;
    if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
        value = 0xFCu;
    } else {
        value = 4u;
    }
    set_obj8(g, OBJ_X_SPEED + 1u, value);
    set_obj8(g, OBJ_X_SPEED, 0u);
    set_obj8(g, OBJ_Y_ACCEL, 0x40u);
    set_obj8(g, OBJ_X_ACCEL, 0u);
    set_obj8(g, 0x3Bu, 0u);
    start_anim(g, 2u);
}

ROUTINE(sigma_leap_rise) {
    uint8_t index = 0u;
    uint8_t index_2 = 0u;
    if (obj8(g, 0x3Bu) != 0u) {
        index = (uint8_t)g->y;
    } else {
        if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
            index_2 = (uint8_t)g->y;
            g->y = index_2;
            return;
        }
        add_obj8(g, 0x3Bu, 1);
        set_obj8(g, 0x3Cu, 0u);
        start_anim(g, 2u);
        index = (uint8_t)g->y;
    }
    move_brake_both(g);
    if ((obj8(g, OBJ_Y_SPEED + 1u) & 0x80u) == 0u) {
        index_2 = index;
    } else {
        g->y = 0x0060u;
        check_player_near_x(g);
        if (!g->c) {
            set_obj8(g, OBJ_STEP, 4u);
            set_obj8(g, 0x3Bu, 0u);
            g->y = 0x0020u;
            check_player_near_x(g);
            if (!g->c) {
                set_obj8(g, 0x3Cu, 1u);
                start_anim(g, 4u);
                return;
            }
            if (ram8(g, WRAM_PLAYER_X) >= obj8(g, OBJ_X)) {
                if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
                    set_obj8(g, 0x3Cu, 3u);
                    start_anim(g, 5u);
                    return;
                }
            } else if ((obj8(g, OBJ_ATTR) & 0x40u) != 0u) {
                set_obj8(g, 0x3Cu, 3u);
                start_anim(g, 5u);
                return;
            }
            set_obj8(g, 0x3Cu, 2u);
            start_anim(g, 3u);
            return;
        }
        set_obj8(g, OBJ_STEP, 8u);
        index_2 = 0x60u;
    }
    g->y = index_2;
}

ROUTINE(sigma_leap_fire) {
    uint16_t second = g->y;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u) {
        set_obj8(g, OBJ_STEP, 6u);
        start_anim(g, 2u);
        return;
    }
    if (obj8(g, 0x3Bu) != 0u) {
        if ((obj8(g, OBJ_FRAME_FLAGS) & 0x40u) == 0u) {
            set_obj8(g, 0x3Bu, 0u);
        }
    } else if ((obj8(g, OBJ_FRAME_FLAGS) & 0x40u) != 0u) {
        add_obj8(g, 0x3Bu, 1);
        play_sound_here(g, 1u);
        find_enemy_shot_slot(g);
        uint16_t slot = g->x;
        if (g->z) {
            sigma_init_shot(g);
            set_near8(g, slot + OBJ_PARAM, 4u);
        }
        g->y = (uint8_t)second;
    }
}

ROUTINE(sigma_leap_fire_end) {
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, OBJ_STEP, 8u);
        start_anim(g, 2u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(sigma_leap_fall) {
    move_brake_both(g);
    collide_terrain(g);
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 3u) != 0u) {
        set_obj8(g, OBJ_X_SPEED, 0u);
        set_obj8(g, OBJ_X_SPEED + 1u, 0u);
    }
    uint8_t index = 0u;
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 4u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, OBJ_STEP, 0x0Au);
        start_anim(g, 0u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(sigma_leap_land) {
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        if ((int8_t)(obj8(g, OBJ_HEALTH) - 0x10u) >= 0) {
            set_obj8(g, 0x36u, 2u);
        } else {
            set_obj8(g, 0x36u, 6u);
        }
        set_obj8(g, OBJ_SUB_STATE, 0u);
        set_obj8(g, OBJ_STEP, 0u);
        start_anim(g, 0u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(sigma_throw_shield) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: sigma_throw_shield_begin(g); break;
    case 2u: sigma_throw_shield_end(g); break;
    default: break;
    }
}

ROUTINE(sigma_throw_shield_begin) {
    set_obj8(g, OBJ_STEP, 2u);
    start_anim(g, 8u);
}

ROUTINE(sigma_throw_shield_end) {
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, 0x36u, 2u);
        set_obj8(g, OBJ_SUB_STATE, 0u);
        set_obj8(g, OBJ_STEP, 0u);
        start_anim(g, 0u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(sigma_defeat) {
    switch (obj8(g, 0x3Bu)) {
    case 0u: sigma_defeat_fall(g); break;
    case 2u: sigma_defeat_pass(g); break;
    case 4u: sigma_defeat_pass_again(g); break;
    case 6u: sigma_defeat_reset_fixed_colour(g); break;
    case 8u: sigma_defeat_explode(g); break;
    case 0x0Au: sigma_defeat_fade_begin(g); break;
    case 0x0Cu: sigma_defeat_fade_to_black(g); break;
    case 0x0Eu: sigma_defeat_become_kaiser(g); break;
    default: break;
    }
}

ROUTINE(sigma_defeat_fall) {
    if (obj8(g, OBJ_FLOOR_SNAP_OFF) != 0u) {
        move_brake_both(g);
        collide_terrain(g);
        if ((obj8(g, OBJ_TERRAIN_TOUCH) & 4u) == 0u) {
            draw_on_screen(g);
            return;
        }
        set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0u);
    }
    start_anim(g, 0u);
    set_obj8(g, 0x39u, 0x1Eu);
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | obj8(g, 0x38u));
    set_obj8(g, 0x3Bu, 2u);
    sigma_defeat_pass(g);
}

ROUTINE(sigma_defeat_pass) {
    set_obj8(g, 0x3Bu, 4u);
    draw_on_screen(g);
}

ROUTINE(sigma_defeat_pass_again) {
    set_obj8(g, 0x3Bu, 6u);
    draw_on_screen(g);
}

ROUTINE(sigma_defeat_reset_fixed_colour) {
    set_ram8(g, WRAM_FIXED_RED, 0u);
    set_ram8(g, WRAM_FIXED_GREEN, 0u);
    set_ram8(g, WRAM_FIXED_BLUE, 0u);
    set_obj8(g, 0x3Bu, 8u);
    set_obj8(g, OBJ_PARAM, 8u);
    draw_on_screen(g);
}

ROUTINE(sigma_defeat_explode) {
    if (obj8(g, 0x39u) != 0u) {
        add_obj8(g, 0x39u, -1);
        draw_on_screen(g);
        return;
    }
    boss_explode(g);
    if ((obj8(g, 0x34u) & 0x80u) != 0u) {
        set_obj8(g, 0x3Bu, 0x0Au);
        set_obj8(g, 0x39u, 0x1Eu);
    }
}

ROUTINE(sigma_defeat_fade_begin) {
    uint8_t own_bank = g->db;
    copy_bytes(g, 0x7F0000u + 0xCB40u, 0x000000u + 0x0300u, 0x0100u);
    g->db = 0x7Fu;
    g->db = own_bank;
    uint16_t index = 0x00FFu;
    do {
        set_ram16(g, 0x1C940u + index, 0u);
        index = index - 2u;
    } while ((index & 0x8000u) == 0u);
    set_ram8(g, WRAM_MESSAGE_FLAGS + 1u, ram8(g, WRAM_MESSAGE_FLAGS + 1u) | 0x50u);
    set_ram8(g, WRAM_SCENE_VARS + 4u, 0u);
    set_obj8(g, 0x3Bu, 0x0Cu);
    g->y = 0x0040u;
}

ROUTINE(sigma_defeat_fade_to_black) {
    set_ram16(g, 8u, 0x0080u);
    g->x = 0u;
    step_palette_to_target(g);
    uint8_t index = 0u;
    if (g->c) {
        index = (uint8_t)g->y;
    } else {
        g->x = 0x00A0u;
        g->y = 0x001Cu;
        load_palette_set_at(g);
        set_obj8(g, 0x3Bu, 0x0Eu);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(sigma_defeat_become_kaiser) {
    set_obj8(g, OBJ_TYPE, 0x5Fu);
    set_obj8(g, OBJ_STATE, 0u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
    set_obj8(g, OBJ_VISIBLE, 0u);
}

ROUTINE(sigma_recoil) {
    uint8_t index = 0u;
    uint8_t index_2 = 0u;
    if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
        index = 0xFEu;
        index_2 = 0xF0u;
    } else {
        index = 2u;
        index_2 = 0x10u;
    }
    set_obj8(g, OBJ_PROBE_X, index_2);
    set_obj8(g, OBJ_PROBE_Y, 0u);
    probe_terrain_long(g);
    if (index == 0u) {
        set_obj8(g, OBJ_X, 0u);
    }
}

ROUTINE(sigma_spawn_shield) {
    find_enemy_shot_slot(g);
    uint16_t slot = g->x;
    if (g->z) {
        sigma_init_shot(g);
        set_near8(g, slot + OBJ_PARAM, 0u);
    }
}

ROUTINE(sigma_spawn_fireball) {
    uint16_t second = g->y;
    find_enemy_shot_slot(g);
    uint16_t slot = g->x;
    if (g->z) {
        sigma_init_shot(g);
        set_near8(g, slot + OBJ_PARAM, 2u);
        set_near8(g, slot + 0x37u, obj8(g, 0x3Au));
        add_obj8(g, 0x3Au, -1);
    }
    g->y = (uint8_t)second;
}

ROUTINE(sigma_init_shot) {
    set_near8(g, g->x, near8(g, g->x) + 1u);
    set_near8(g, g->x + OBJ_TYPE, 0x2Cu);
    set_near8(g, g->x + OBJ_ATTR, (obj8(g, OBJ_ATTR) | obj8(g, 0x38u)) + 2u);
    set_near8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
    set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
    set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X));
    set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y));
    set_near16(g, g->x + 0x38u, g->dp);
    g->a = g->dp;
}

ROUTINE(beam_in_as_two_images) {
    add_obj8(g, 0x39u, 1);
    if ((obj8(g, 0x39u) & 7u) == 0u) {
        set_obj8(g, OBJ_Y_SPEED, obj8(g, OBJ_Y_SPEED) >> 1);
    }
    if ((obj8(g, 0x39u) & 1u) == 0u) {
        set_obj16(g, OBJ_Y, obj16(g, OBJ_Y_ACCEL) - obj16(g, OBJ_X_SPEED));
        if ((int16_t)((obj16(g, OBJ_Y_ACCEL) - obj16(g, OBJ_Y)) - 4u) < 0) {
            set_obj16(g, OBJ_Y, obj16(g, OBJ_Y_ACCEL));
            g->z = true;
            return;
        }
    } else {
        set_obj16(g, OBJ_X_SPEED, obj16(g, OBJ_X_SPEED) - obj16(g, OBJ_Y_SPEED));
        set_obj16(g, OBJ_Y, obj16(g, OBJ_X_SPEED) + obj16(g, OBJ_Y_ACCEL));
    }
    g->z = false;
}
