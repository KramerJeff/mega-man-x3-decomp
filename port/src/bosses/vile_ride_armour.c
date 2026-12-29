#include "helpers.h"

ROUTINE(update_vile_ride_armour) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: vile_ride_armour_start(g); break;
    case 2u: vile_ride_armour_run(g); break;
    case 4u: vile_ride_armour_defeat(g); break;
    case 6u: vile_ride_armour_caught(g); break;
    case 8u: vile_ride_armour_resume(g); break;
    case 0x0Au: vile_ride_armour_stunned(g); break;
    default: break;
    }
}

ROUTINE(vile_ride_armour_caught) {
    if ((obj8(g, 0x33u) & 0x80u) == 0u) {
        add_obj8(g, OBJ_INVULNERABLE, -1);
        if (obj8(g, OBJ_INVULNERABLE) != 0u) {
            vile_ride_armour_run(g);
            return;
        }
    }
    run_gravity_well_catch(g);
}

ROUTINE(vile_ride_armour_resume) {
    set_obj8(g, OBJ_STATE, 2u);
    vile_ride_armour_run(g);
}

ROUTINE(vile_ride_armour_stunned) {
    run_enemy_stun_undrawn(g);
    if (obj8(g, OBJ_STATE) != 4u) {
        vile_ride_armour_run(g);
        return;
    }
    set_obj8(g, OBJ_STATE, 4u);
    set_obj8(g, 0x3Bu, 0u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
    set_obj8(g, 0x39u, 0x60u);
    player_enter_door(g);
    set_ram8(g, WRAM_SCENE_VARS + 1u, obj8(g, OBJ_STATE));
    set_ram8(g, WRAM_SCENE_VARS + 2u, obj8(g, OBJ_SUB_STATE));
    set_ram8(g, WRAM_SCENE_VARS + 3u, obj8(g, OBJ_STEP));
    draw_on_screen(g);
    step_anim(g);
}

ROUTINE(vile_ride_armour_start) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: vile_ride_armour_start_load(g); break;
    case 2u: vile_ride_armour_start_place(g); break;
    case 4u: vile_ride_armour_intro(g); break;
    default: break;
    }
}

ROUTINE(vile_ride_armour_start_load) {
    init_object(g);
    set_ram8(g, WRAM_SCENE_VARS + 4u, obj8(g, OBJ_WEAKNESS));
    set_obj8(g, OBJ_SUB_STATE, 2u);
    set_obj8(g, OBJ_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
    set_ram8(g, WRAM_MESSAGE_FLAGS + 1u, ram8(g, WRAM_MESSAGE_FLAGS + 1u) | 1u);
    player_enter_door(g);
}

ROUTINE(vile_ride_armour_start_place) {
    if (ram8(g, WRAM_GAME_SUB_STEP + 6u) != 0u) {
        return;
    }
    set_obj8(g, OBJ_HEALTH, 0u);
    set_obj8(g, OBJ_TILE_BASE, 0u);
    set_obj8(g, 0x37u, 0u);
    set_obj8(g, OBJ_LAYER, 6u);
    set_obj8(g, 0x38u, 0x2Du);
    set_obj8(g, OBJ_ATTR, 0x2Du);
    set_obj16(g, OBJ_X, ram16(g, WRAM_CAMERA_X) + 0x00C0u);
    set_obj16(g, OBJ_Y_ACCEL, ram16(g, WRAM_CAMERA_Y) + 0x00A0u);
    set_obj16(g, OBJ_Y, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0x0020u);
    set_obj16(g, OBJ_X_SPEED, 0x00F0u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)VILE_RIDE_ARMOUR_START_PLACE_DATA);
    set_ram16(g, WRAM_BOSS_OBJECT, g->dp);
    set_obj8(g, OBJ_SUB_STATE, 4u);
    set_obj8(g, 0x39u, 0x1Eu);
    vile_ride_armour_spawn_vile(g);
    set_obj8(g, 0x36u, 0u);
    start_anim(g, 0u);
}

ROUTINE(vile_ride_armour_intro) {
    g->x = obj8(g, OBJ_STEP);
    switch (obj8(g, OBJ_STEP)) {
    case 0u: vile_ride_armour_intro_wait(g); break;
    case 2u: vile_ride_armour_intro_beam_in(g); break;
    case 4u: vile_ride_armour_intro_wait_for_message(g); break;
    case 6u: vile_ride_armour_intro_fill_health(g); break;
    default: break;
    }
    draw_on_screen(g);
    step_anim(g);
}

ROUTINE(vile_ride_armour_intro_wait) {
    if (obj8(g, 0x39u) == 0u) {
        set_obj8(g, OBJ_STEP, 2u);
        return;
    }
    add_obj8(g, 0x39u, -1);
}

ROUTINE(vile_ride_armour_intro_beam_in) {
    beam_in_as_two_images(g);
    if (!g->z) {
        return;
    }
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj16(g, OBJ_Y_ACCEL, 0u);
    if ((ram8(g, WRAM_PROGRESS_FLAGS) & 0x10u) != 0u) {
        set_obj8(g, 0x39u, 0x78u);
        set_obj8(g, OBJ_STEP, 6u);
        return;
    }
    set_ram8(g, WRAM_PROGRESS_FLAGS, ram8(g, WRAM_PROGRESS_FLAGS) | 0x10u);
    set_obj8(g, OBJ_STEP, 4u);
    set_ram8(g, 8u, 0x1Au);
    set_a8(g, 0x1Au);
    open_message_window(g);
}

ROUTINE(vile_ride_armour_intro_wait_for_message) {
    if ((ram8(g, WRAM_MESSAGE_STATE) & 0x80u) == 0u) {
        set_obj8(g, OBJ_STEP, 6u);
        set_obj8(g, 0x39u, 2u);
    }
}

ROUTINE(vile_ride_armour_intro_fill_health) {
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
        set_obj8(g, 0x3Bu, 4u);
        set_obj8(g, 0x39u, 4u);
        player_end_scene_wait(g);
        set_a8(g, 0x1Au);
        sound_play_song_long(g);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(vile_ride_armour_run) {
    end_if_player_dead(g);
    blink_boss_after_hit(g);
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: vile_ride_armour_attack(g); break;
    default: break;
    }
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
            set_obj8(g, 0x3Bu, 0u);
            set_obj8(g, OBJ_SUB_STATE, 0u);
            set_obj8(g, OBJ_STEP, 0u);
            set_obj8(g, 0x39u, 0x60u);
            player_enter_door(g);
            index = second;
        } else {
            hurt_player_on_touch(g);
            index = (uint8_t)g->y;
        }
        set_ram8(g, WRAM_SCENE_VARS + 1u, obj8(g, OBJ_STATE));
        set_ram8(g, WRAM_SCENE_VARS + 2u, obj8(g, OBJ_SUB_STATE));
        set_ram8(g, WRAM_SCENE_VARS + 3u, obj8(g, OBJ_STEP));
        draw_on_screen(g);
        g->y = index;
        step_anim(g);
        return;
    }
    set_obj8(g, OBJ_STATE, 4u);
    set_obj8(g, 0x3Bu, 0u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
    set_obj8(g, 0x39u, 0x60u);
    player_enter_door(g);
    index = second;
    set_ram8(g, WRAM_SCENE_VARS + 1u, obj8(g, OBJ_STATE));
    set_ram8(g, WRAM_SCENE_VARS + 2u, obj8(g, OBJ_SUB_STATE));
    set_ram8(g, WRAM_SCENE_VARS + 3u, obj8(g, OBJ_STEP));
    draw_on_screen(g);
    g->y = index;
    step_anim(g);
}

ROUTINE(vile_ride_armour_attack) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: vile_ride_armour_attack_begin(g); break;
    case 2u: vile_ride_armour_attack_dash(g); break;
    case 4u: vile_ride_armour_attack_stop(g); break;
    case 6u: vile_ride_armour_attack_punch(g); break;
    case 8u: vile_ride_armour_attack_rest(g); break;
    default: break;
    }
}

ROUTINE(vile_ride_armour_attack_begin) {
    object_face_player(g);
    if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
        set_obj8(g, OBJ_X_SPEED, 0xC0u);
        set_obj8(g, OBJ_X_SPEED + 1u, 0xFFu);
    } else {
        set_obj8(g, OBJ_X_SPEED, 0x28u);
        set_obj8(g, OBJ_X_SPEED + 1u, 0u);
    }
    set_obj8(g, OBJ_STEP, 2u);
    set_obj8(g, 0x36u, 6u);
    start_anim(g, 6u);
    play_sound_centred(g, 0x31u);
}

ROUTINE(vile_ride_armour_attack_dash) {
    g->y = 0x0030u;
    check_player_near_x(g);
    uint8_t index = 0u;
    if (g->c) {
        move_object(g);
        vile_ride_armour_speed_up(g);
        vile_ride_armour_spawn_smoke(g);
        collide_terrain(g);
        if ((obj8(g, OBJ_TERRAIN_TOUCH) & 3u) == 0u) {
            index = (uint8_t)g->y;
            g->y = index;
            return;
        }
    }
    set_obj8(g, OBJ_STEP, 4u);
    set_obj8(g, 0x36u, 7u);
    start_anim(g, 7u);
    index = (uint8_t)g->y;
    g->y = index;
}

ROUTINE(vile_ride_armour_attack_stop) {
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, OBJ_STEP, 6u);
        set_obj8(g, 0x36u, 2u);
        start_anim(g, 2u);
        uint16_t second = g->y;
        set_obj8(g, 0x35u, 0u);
        play_sound_centred(g, 0x34u);
        index = second;
    }
    g->y = index;
}

ROUTINE(vile_ride_armour_attack_punch) {
    uint16_t second = g->y;
    if (obj8(g, 0x35u) == 0u) {
        add_obj8(g, 0x35u, 1);
        vile_ride_armour_spawn_punch(g);
    }
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        index = second;
    } else {
        set_obj8(g, OBJ_STEP, 8u);
        uint8_t value = 0u;
        if (ram8(g, WRAM_PLAYER_SUB_STATE) == 0x74u) {
            value = 0x78u;
        } else {
            value = 0x3Cu;
        }
        set_obj8(g, 0x39u, value);
        set_obj8(g, 0x36u, 0u);
        start_anim(g, 0u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(vile_ride_armour_attack_rest) {
    add_obj8(g, 0x39u, -1);
    if (obj8(g, 0x39u) != 0u) {
        return;
    }
    g->y = 0x0030u;
    check_player_near_x(g);
    if (g->c) {
        set_obj8(g, OBJ_STEP, 0u);
        return;
    }
    object_face_player(g);
    set_obj8(g, OBJ_STEP, 6u);
    set_obj8(g, 0x36u, 2u);
    start_anim(g, 2u);
    set_obj8(g, 0x35u, 0u);
    play_sound_centred(g, 0x34u);
}

ROUTINE(vile_ride_armour_defeat) {
    add_obj8(g, 0x39u, -1);
    if (obj8(g, 0x39u) == 0u) {
        remove_object(g);
        return;
    }
    if ((obj8(g, 0x39u) & 7u) == 0u) {
        set_ram16(g, 0u, 0xFFF9u);
        set_ram16(g, 2u, 0u);
        set_ram16(g, 4u, 0x001Fu);
        set_ram16(g, 6u, 0x001Fu);
        set_ram8(g, 8u, 0u);
        spawn_random_explosions(g);
    }
    if ((int8_t)(obj8(g, 0x39u) - 0x14u) >= 0) {
        if ((obj8(g, 0x39u) & 1u) != 0u) {
            return;
        }
    } else if ((obj8(g, 0x39u) & 3u) != 0u) {
        return;
    }
    draw_on_screen(g);
}

ROUTINE(vile_ride_armour_spawn_smoke) {
    uint8_t index = 0u;
    if ((ram8(g, WRAM_FRAME_COUNTER) & 3u) != 0u) {
        index = (uint8_t)g->y;
    } else {
        set_ram16(g, 0u, 0x0010u);
        set_ram16(g, 2u, 0x0020u);
        set_ram16(g, 4u, 0u);
        set_ram16(g, 6u, 0x00C0u);
        spawn_moving_smoke(g);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(vile_ride_armour_speed_up) {
    if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
        if (obj16(g, OBJ_X_SPEED) >= 0xFA00u) {
            add_obj16(g, OBJ_X_SPEED, -64);
        }
    } else if (obj16(g, OBJ_X_SPEED) < 0x0600u) {
        add_obj16(g, OBJ_X_SPEED, 64);
    }
}

ROUTINE(vile_ride_armour_spawn_vile) {
    find_enemy_slot(g);
    uint16_t value = 0u;
    if (!g->z) {
        value = g->a;
    } else {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x61u);
        set_near8(g, g->x + OBJ_PARAM, 0u);
        set_near16(g, g->x + 0x3Cu, g->dp);
        value = g->dp;
    }
    g->a = value;
}

ROUTINE(vile_ride_armour_spawn_punch) {
    uint16_t second = g->y;
    find_enemy_shot_slot(g);
    uint16_t value = 0u;
    if (!g->z) {
        value = g->a;
    } else {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x2Bu);
        set_near8(g, g->x + OBJ_PARAM, 0u);
        set_near8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR));
        set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X));
        set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y));
        value = near16(g, g->x + OBJ_Y);
    }
    g->a = value;
    g->y = (uint8_t)second;
}
