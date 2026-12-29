#include "helpers.h"

ROUTINE(update_doppler) {
    if (obj8(g, OBJ_PARAM) == 0u) {
        switch (obj8(g, OBJ_STATE)) {
        case 0u: doppler_start(g); break;
        case 2u: doppler_run(g); break;
        case 4u: doppler_defeat(g); break;
        case 6u: doppler_caught(g); break;
        case 8u: doppler_resume(g); break;
        case 0x0Au: doppler_stunned(g); break;
        default: break;
        }
        return;
    }
    if (obj8(g, OBJ_SUB_STATE) != 0u) {
        check_far_off_screen(g);
        if (!g->c) {
            return;
        }
        set_ram8(g, WRAM_MESSAGE_FLAGS + 1u, ram8(g, WRAM_MESSAGE_FLAGS + 1u) & 0x7Fu);
        remove_and_respawn(g);
        return;
    }
    set_obj8(g, OBJ_WEAKNESS, 2u);
    set_obj8(g, OBJ_INVULNERABLE, 2u);
    uint8_t own_bank = g->db;
    copy_bytes(g, 0x7F0000u + 0xC9E0u, 0x000000u + 0x03A0u, 0x0060u);
    g->db = 0x7Fu;
    g->db = own_bank;
    uint16_t index = 0x005Eu;
    do {
        set_ram16(g, 0x03A0u + index, 0u);
        index = index - 2u;
    } while ((index & 0x8000u) == 0u);
    set_ram8(g, WRAM_PALETTE_DIRTY, 1u);
    set_obj8(g, OBJ_SUB_STATE, 1u);
    set_ram8(g, WRAM_MESSAGE_FLAGS + 1u, ram8(g, WRAM_MESSAGE_FLAGS + 1u) | 0x80u);
    g->y = 0x0040u;
}

ROUTINE(doppler_caught) {
    if ((obj8(g, 0x33u) & 0x80u) == 0u) {
        add_obj8(g, OBJ_INVULNERABLE, -1);
        if (obj8(g, OBJ_INVULNERABLE) != 0u) {
            doppler_run(g);
            return;
        }
    }
    run_gravity_well_catch(g);
}

ROUTINE(doppler_resume) {
    set_obj8(g, OBJ_STATE, 2u);
    doppler_run(g);
}

ROUTINE(doppler_stunned) {
    run_enemy_stun_undrawn(g);
    if (obj8(g, OBJ_STATE) != 4u) {
        doppler_run(g);
        return;
    }
    set_obj8(g, OBJ_STATE, 4u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
    set_obj8(g, 0x3Au, 0u);
    set_obj8(g, OBJ_X_SPEED, 0u);
    set_obj8(g, OBJ_X_SPEED + 1u, 0u);
    set_obj8(g, OBJ_Y_SPEED, 0u);
    set_obj8(g, OBJ_Y_SPEED + 1u, 0u);
    set_obj8(g, OBJ_Y_ACCEL, 0x40u);
    player_enter_door(g);
    start_anim(g, 0x1Bu);
    set_ram8(g, WRAM_SCENE_VARS + 1u, obj8(g, OBJ_STATE));
    set_ram8(g, WRAM_SCENE_VARS + 2u, obj8(g, OBJ_SUB_STATE));
    set_ram8(g, WRAM_SCENE_VARS + 3u, obj8(g, OBJ_STEP));
    step_anim(g);
    load_frame_tiles(g);
}

ROUTINE(doppler_start) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: doppler_start_load(g); break;
    case 2u: doppler_start_place(g); break;
    case 4u: doppler_intro(g); break;
    default: break;
    }
}

ROUTINE(doppler_start_load) {
    init_object(g);
    set_ram8(g, WRAM_SCENE_VARS + 4u, obj8(g, OBJ_WEAKNESS));
    set_ram8(g, WRAM_MESSAGE_FLAGS + 1u, ram8(g, WRAM_MESSAGE_FLAGS + 1u) | 0x80u);
    set_obj8(g, OBJ_SUB_STATE, 2u);
    set_obj8(g, OBJ_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
    set_obj8(g, 0x37u, 0u);
    player_enter_door(g);
}

ROUTINE(doppler_start_place) {
    if (ram8(g, WRAM_GAME_SUB_STEP + 6u) != 0u) {
        return;
    }
    set_obj8(g, OBJ_HEALTH, 0u);
    set_obj8(g, OBJ_TILE_BASE, 0u);
    set_obj8(g, OBJ_LAYER, 6u);
    set_obj8(g, OBJ_ATTR, 0x29u);
    set_obj8(g, 0x38u, 0x29u);
    set_obj16(g, OBJ_X, ram16(g, WRAM_CAMERA_X) + 0x00D0u);
    set_obj16(g, OBJ_Y, ram16(g, WRAM_CAMERA_Y) + 0x00A8u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)DOPPLER_START_PLACE_DATA);
    set_obj16(g, OBJ_TILE_SET, (uint16_t)DOPPLER_FRAME_TILES);
    set_ram16(g, WRAM_BOSS_OBJECT, g->dp);
    uint8_t own_bank = g->db;
    copy_bytes(g, 0x7F0000u + 0xCAC0u, 0x000000u + 0x0480u, 0x0020u);
    g->db = 0x7Fu;
    g->db = own_bank;
    uint16_t index = 0x001Eu;
    do {
        set_ram16(g, 0x0480u + index, 0u);
        index = index - 2u;
    } while ((index & 0x8000u) == 0u);
    set_ram8(g, WRAM_PALETTE_DIRTY, 1u);
    set_obj8(g, OBJ_SUB_STATE, 4u);
    set_ram8(g, WRAM_SCENE_VARS + 4u, 0u);
    g->a = 0u;
    set_anim(g);
}

ROUTINE(doppler_intro) {
    g->x = obj8(g, OBJ_STEP);
    switch (obj8(g, OBJ_STEP)) {
    case 0u: doppler_intro_fade_in(g); break;
    case 2u: doppler_intro_open_message(g); break;
    case 4u: doppler_intro_talk(g); break;
    case 6u: doppler_intro_throw_coat(g); break;
    case 8u: doppler_intro_fill_health(g); break;
    default: break;
    }
    draw_on_screen(g);
    step_anim(g);
    load_frame_tiles(g);
}

ROUTINE(doppler_intro_fade_in) {
    if ((ram8(g, WRAM_SCENE_VARS + 4u) & 3u) != 3u) {
        doppler_fade_in_palettes(g);
        return;
    }
    set_obj8(g, OBJ_STEP, 2u);
    set_ram8(g, WRAM_MESSAGE_FLAGS + 1u, ram8(g, WRAM_MESSAGE_FLAGS + 1u) & 0x7Fu);
    set_obj8(g, 0x39u, 0x1Eu);
}

ROUTINE(doppler_intro_open_message) {
    if (obj8(g, 0x39u) != 0u) {
        add_obj8(g, 0x39u, -1);
        return;
    }
    set_obj8(g, OBJ_STEP, 4u);
    set_ram8(g, WRAM_SCENE_VARS + 3u, 0x1Du);
    set_ram8(g, 8u, 0x1Du);
    set_a8(g, 0x1Du);
    open_message_window(g);
}

ROUTINE(doppler_intro_talk) {
    if ((ram8(g, WRAM_MESSAGE_STATE) & 0x80u) != 0u) {
        set_ram8(g, 0u, 0u);
        set_ram8(g, 1u, 1u);
        set_ram8(g, 2u, 1u);
        set_talking_anim(g);
        return;
    }
    set_obj8(g, OBJ_STEP, 6u);
    set_obj8(g, 0x36u, 0u);
    start_anim(g, 2u);
}

ROUTINE(doppler_intro_throw_coat) {
    uint16_t second = g->y;
    uint8_t index = 0u;
    if (obj8(g, 0x36u) == 0u) {
        if ((obj8(g, OBJ_FRAME_FLAGS) & 0x40u) == 0u) {
            index = (uint8_t)g->y;
            g->y = index;
            return;
        }
        add_obj8(g, 0x36u, 1);
        doppler_spawn_coat(g);
    }
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        index = second;
    } else {
        set_obj8(g, OBJ_STEP, 8u);
        set_obj8(g, 0x39u, 2u);
        start_anim(g, 4u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(doppler_intro_fill_health) {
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
        set_obj8(g, 0x3Cu, 2u);
        set_obj8(g, OBJ_STATE, 2u);
        set_obj8(g, OBJ_SUB_STATE, 0u);
        set_obj8(g, OBJ_STEP, 0u);
        set_obj8(g, OBJ_WEAKNESS, 0x1Eu);
        set_ram8(g, WRAM_SCENE_VARS + 4u, 0x1Eu);
        player_end_scene_wait(g);
        set_a8(g, 0x22u);
        sound_play_song_long(g);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(doppler_run) {
    end_if_player_dead(g);
    blink_boss_after_hit(g);
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: doppler_guard(g); break;
    case 2u: doppler_throw(g); break;
    case 4u: doppler_charge(g); break;
    default: break;
    }
    draw_on_screen(g);
    take_shot_hits(g);
    uint16_t second = g->y;
    uint8_t index = 0u;
    if (!g->n) {
        if (!g->z) {
            play_sound_here(g, 0x21u);
            set_obj8(g, 0x37u, 0x60u);
            set_obj8(g, OBJ_WEAKNESS, 1u);
            set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xF1u);
            index = second;
        } else if (obj8(g, OBJ_HEALTH) == 0u) {
            set_obj8(g, OBJ_STATE, 4u);
            set_obj8(g, OBJ_SUB_STATE, 0u);
            set_obj8(g, OBJ_STEP, 0u);
            set_obj8(g, 0x3Au, 0u);
            set_obj8(g, OBJ_X_SPEED, 0u);
            set_obj8(g, OBJ_X_SPEED + 1u, 0u);
            set_obj8(g, OBJ_Y_SPEED, 0u);
            set_obj8(g, OBJ_Y_SPEED + 1u, 0u);
            set_obj8(g, OBJ_Y_ACCEL, 0x40u);
            player_enter_door(g);
            start_anim(g, 0x1Bu);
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
        load_frame_tiles(g);
        return;
    }
    set_obj8(g, OBJ_STATE, 4u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
    set_obj8(g, 0x3Au, 0u);
    set_obj8(g, OBJ_X_SPEED, 0u);
    set_obj8(g, OBJ_X_SPEED + 1u, 0u);
    set_obj8(g, OBJ_Y_SPEED, 0u);
    set_obj8(g, OBJ_Y_SPEED + 1u, 0u);
    set_obj8(g, OBJ_Y_ACCEL, 0x40u);
    player_enter_door(g);
    start_anim(g, 0x1Bu);
    index = (uint8_t)g->y;
    set_ram8(g, WRAM_SCENE_VARS + 1u, obj8(g, OBJ_STATE));
    set_ram8(g, WRAM_SCENE_VARS + 2u, obj8(g, OBJ_SUB_STATE));
    set_ram8(g, WRAM_SCENE_VARS + 3u, obj8(g, OBJ_STEP));
    g->y = index;
    step_anim(g);
    load_frame_tiles(g);
}

ROUTINE(doppler_guard) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: doppler_guard_begin(g); break;
    case 2u: doppler_guard_wait_for_shot(g); break;
    case 4u: doppler_guard_raise_shield(g); break;
    case 6u: doppler_guard_heal(g); break;
    case 8u: doppler_guard_end(g); break;
    default: break;
    }
}

ROUTINE(doppler_guard_begin) {
    object_face_player(g);
    set_obj8(g, 0x39u, 0x78u);
    set_obj8(g, OBJ_STEP, 2u);
    start_anim(g, 4u);
}

ROUTINE(doppler_guard_wait_for_shot) {
    if (ram8(g, WRAM_PLAYER_SHOT_COUNT) == 0u) {
        add_obj8(g, 0x39u, -1);
        if (obj8(g, 0x39u) == 0u) {
            set_obj8(g, OBJ_SUB_STATE, obj8(g, 0x3Cu));
            set_obj8(g, OBJ_STEP, 0u);
        }
        return;
    }
    set_obj8(g, OBJ_STEP, 4u);
    set_obj8(g, 0x3Au, obj8(g, OBJ_HEALTH));
    set_obj8(g, 0x36u, 0u);
    start_anim(g, 0x11u);
}

ROUTINE(doppler_guard_raise_shield) {
    uint16_t second = g->y;
    uint8_t index = 0u;
    if (obj8(g, 0x36u) != 0u) {
        if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
            index = (uint8_t)g->y;
        } else {
            set_obj8(g, OBJ_STEP, 6u);
            set_obj8(g, 0x39u, 0x5Au);
            set_obj8(g, 0x36u, 0u);
            start_anim(g, 0x13u);
            index = (uint8_t)g->y;
        }
    } else {
        if ((obj8(g, OBJ_FRAME_FLAGS) & 0x40u) != 0u) {
            add_obj8(g, 0x36u, 1);
            find_effect_slot(g);
            uint16_t slot = g->x;
            if (g->z) {
                doppler_init_effect(g);
                set_near8(g, slot + OBJ_PARAM, 2u);
            }
            g->y = (uint8_t)second;
            return;
        }
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(doppler_guard_heal) {
    uint8_t index = 0u;
    if (obj8(g, 0x36u) != 0u) {
        if ((ram8(g, WRAM_FRAME_COUNTER) & 3u) != 0u) {
            index = (uint8_t)g->y;
        } else {
            add_obj8(g, OBJ_HEALTH, 1);
            if ((obj8(g, OBJ_HEALTH) & 0x7Fu) == obj8(g, 0x3Au)) {
                set_obj8(g, 0x36u, 0u);
                return;
            }
            index = (uint8_t)g->y;
        }
    } else {
        add_obj8(g, 0x39u, -1);
        if (obj8(g, 0x39u) == 0u) {
            set_obj8(g, OBJ_STEP, 8u);
            start_anim(g, 0x14u);
            index = (uint8_t)g->y;
        } else {
            uint8_t value_4 = (obj8(g, OBJ_HEALTH) & 0x7Fu) - obj8(g, 0x3Au);
            if (value_4 != 0u) {
                uint8_t value_3 = 0u - value_4;
                uint8_t value_2 = value_3 + obj8(g, 0x3Au);
                uint8_t value = 0u;
                if ((int8_t)(value_2 - 0x20u) < 0) {
                    value = value_2;
                } else {
                    value = 0x20u;
                }
                set_obj8(g, 0x3Au, value);
                add_obj8(g, 0x36u, 1);
                return;
            }
            index = (uint8_t)g->y;
        }
    }
    g->y = index;
}

ROUTINE(doppler_guard_end) {
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        return;
    }
    set_obj8(g, OBJ_SUB_STATE, obj8(g, 0x3Cu));
    set_obj8(g, OBJ_STEP, 0u);
}

ROUTINE(doppler_throw) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: doppler_throw_begin(g); break;
    case 2u: doppler_throw_ball(g); break;
    case 4u: doppler_throw_end(g); break;
    default: break;
    }
}

ROUTINE(doppler_throw_begin) {
    set_obj8(g, 0x3Au, 2u);
    object_face_player(g);
    set_obj8(g, OBJ_STEP, 2u);
    set_obj8(g, 0x36u, 0u);
    start_anim(g, 0x0Fu);
}

ROUTINE(doppler_throw_ball) {
    uint16_t second = g->y;
    uint8_t index = 0u;
    if (obj8(g, 0x36u) != 0u) {
        if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
            index = (uint8_t)g->y;
        } else {
            set_obj8(g, OBJ_STEP, 4u);
            start_anim(g, 0x14u);
            index = (uint8_t)g->y;
        }
    } else {
        if ((obj8(g, OBJ_FRAME_FLAGS) & 0x40u) != 0u) {
            add_obj8(g, 0x36u, 1);
            find_enemy_shot_slot(g);
            uint16_t slot = g->x;
            if (g->z) {
                doppler_init_shot(g);
                set_near8(g, slot + OBJ_PARAM, 0u);
            }
            g->y = (uint8_t)second;
            return;
        }
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(doppler_throw_end) {
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        return;
    }
    add_obj8(g, 0x3Au, -1);
    if ((obj8(g, 0x3Au) & 0x80u) != 0u) {
        set_obj8(g, 0x3Cu, 4u);
        set_obj8(g, OBJ_SUB_STATE, 0u);
        set_obj8(g, OBJ_STEP, 0u);
        return;
    }
    object_face_player(g);
    set_obj8(g, OBJ_STEP, 2u);
    set_obj8(g, 0x36u, 0u);
    start_anim(g, 0x0Fu);
}

ROUTINE(doppler_charge) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: doppler_charge_begin(g); break;
    case 2u: doppler_charge_make_barrier(g); break;
    case 4u: doppler_charge_hold(g); break;
    case 6u: doppler_charge_take_off(g); break;
    case 8u: doppler_charge_rise(g); break;
    case 0x0Au: doppler_charge_turn(g); break;
    case 0x0Cu: doppler_charge_dash(g); break;
    case 0x0Eu: doppler_charge_wait_at_wall(g); break;
    case 0x10u: doppler_charge_fall(g); break;
    case 0x12u: doppler_charge_land(g); break;
    default: break;
    }
}

ROUTINE(doppler_charge_begin) {
    set_obj8(g, OBJ_STEP, 2u);
    start_anim(g, 0x11u);
}

ROUTINE(doppler_charge_make_barrier) {
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        doppler_spawn_barrier(g);
        set_obj8(g, 0x39u, 0x3Cu);
        set_obj8(g, OBJ_STEP, 4u);
        start_anim(g, 0x12u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(doppler_charge_hold) {
    add_obj8(g, 0x39u, -1);
    if (obj8(g, 0x39u) != 0u) {
        return;
    }
    set_obj8(g, OBJ_STEP, 6u);
    start_anim(g, 0x19u);
}

ROUTINE(doppler_charge_take_off) {
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        doppler_spawn_charge_glow(g);
        set_obj8(g, OBJ_STEP, 8u);
        set_obj8(g, OBJ_Y_SPEED + 1u, 1u);
        set_obj8(g, OBJ_Y_SPEED, 0u);
        set_obj8(g, OBJ_FLOOR_SNAP_OFF, 1u);
        start_anim(g, 6u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(doppler_charge_rise) {
    move_object_y(g);
    collide_terrain(g);
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 8u) == 0u) {
        g->y = 0x0010u;
        check_player_near_y(g);
        if (g->c) {
            if (obj16(g, OBJ_Y_SPEED) != 0x0300u) {
                set_obj16(g, OBJ_Y_SPEED, (obj16(g, OBJ_Y_SPEED) + 0x0040u) + ((obj16(g, OBJ_Y_SPEED) >= 0x0300u) ? 1u : 0u));
            }
            return;
        }
    }
    set_obj8(g, OBJ_STEP, 0x0Au);
    start_anim(g, 0x17u);
}

ROUTINE(doppler_charge_turn) {
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
            set_obj8(g, OBJ_X_SPEED, 0xC0u);
            set_obj8(g, OBJ_X_SPEED + 1u, 0xFFu);
        } else {
            set_obj8(g, OBJ_X_SPEED, 0x40u);
            set_obj8(g, OBJ_X_SPEED + 1u, 0u);
        }
        set_obj8(g, OBJ_STEP, 0x0Cu);
        start_anim(g, 0x18u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(doppler_charge_dash) {
    move_object_x(g);
    collide_terrain(g);
    uint8_t index = 0u;
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 3u) != 0u) {
        set_obj8(g, 0x39u, 0x3Cu);
        set_obj8(g, OBJ_STEP, 0x0Eu);
        set_a8(g, 0x3Cu);
        start_shake_x(g);
        index = (uint8_t)g->y;
    } else {
        uint16_t value = 0u;
        if ((obj16(g, OBJ_X_SPEED) & 0x8000u) == 0u) {
            value = obj16(g, OBJ_X_SPEED);
        } else {
            value = 0u - obj16(g, OBJ_X_SPEED);
        }
        if (value == 0x0300u) {
            index = (uint8_t)g->y;
        } else if ((obj16(g, OBJ_X_SPEED) & 0x8000u) != 0u) {
            set_obj16(g, OBJ_X_SPEED, obj16(g, OBJ_X_SPEED) - 0x0040u);
            index = (uint8_t)g->y;
        } else {
            add_obj16(g, OBJ_X_SPEED, 64);
            index = (uint8_t)g->y;
        }
    }
    g->y = index;
}

ROUTINE(doppler_charge_wait_at_wall) {
    add_obj8(g, 0x39u, -1);
    uint8_t index = 0u;
    if ((obj8(g, 0x39u) & 0x80u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, OBJ_STEP, 0x10u);
        set_obj16(g, OBJ_X_SPEED, 0u);
        set_obj16(g, OBJ_Y_SPEED, 0u);
        set_obj8(g, OBJ_Y_ACCEL, 0x40u);
        start_anim(g, 6u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(doppler_charge_fall) {
    move_brake_both(g);
    collide_terrain(g);
    uint8_t index = 0u;
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 4u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, OBJ_STEP, 0x12u);
        set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0u);
        start_anim(g, 7u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(doppler_charge_land) {
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u) {
        set_obj8(g, 0x3Cu, 2u);
        set_obj8(g, OBJ_SUB_STATE, 0u);
        set_obj8(g, OBJ_STEP, 0u);
    }
}

ROUTINE(doppler_defeat) {
    switch (obj8(g, 0x3Au)) {
    case 0u: doppler_defeat_begin(g); break;
    case 2u: doppler_defeat_fade_to_white(g); break;
    case 4u: doppler_defeat_restore_look(g); break;
    case 6u: doppler_defeat_fade_in(g); break;
    case 8u: doppler_defeat_open_message(g); break;
    case 0x0Au: doppler_defeat_talk(g); break;
    case 0x0Cu: doppler_defeat_end(g); break;
    default: break;
    }
}

ROUTINE(doppler_defeat_begin) {
    if (obj8(g, OBJ_FLOOR_SNAP_OFF) != 0u) {
        move_brake_both(g);
        collide_terrain(g);
        if ((obj8(g, OBJ_TERRAIN_TOUCH) & 4u) == 0u) {
            draw_on_screen(g);
            return;
        }
        set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0u);
    }
    set_obj8(g, 0x3Bu, 0x3Cu);
    set_ram8(g, WRAM_MESSAGE_FLAGS + 1u, ram8(g, WRAM_MESSAGE_FLAGS + 1u) | 0x80u);
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | obj8(g, 0x38u));
    set_ram8(g, WRAM_BOSS_OBJECT, 0u);
    set_ram8(g, WRAM_BOSS_OBJECT + 1u, 0u);
    set_ram8(g, WRAM_PLAYER_FACING, ram8(g, WRAM_PLAYER_FACING) & 0xBFu);
    object_face_player(g);
    set_ram8(g, WRAM_PLAYER_FACING, ((obj8(g, OBJ_ATTR) & 0x40u) ^ 0x40u) | ram8(g, WRAM_PLAYER_FACING));
    set_obj8(g, 0x3Au, 2u);
    set_a8(g, 0xF6u);
    g->y = 1u;
    sound_queue_long(g);
    save_boss_palettes(g);
    uint16_t second = g->y;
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
    draw_on_screen(g);
    g->y = (uint8_t)second;
    step_anim(g);
    load_frame_tiles(g);
}

ROUTINE(doppler_defeat_fade_to_white) {
    trail_smoke_every_fourth_frame_long(g);
    uint8_t index = 0u;
    if (obj8(g, 0x3Bu) == 0u) {
        if ((ram8(g, WRAM_SCENE_VARS + 4u) & 3u) == 3u) {
            set_obj8(g, 0x3Au, 4u);
            set_ram8(g, WRAM_SECTION_DATA, 0x11u);
            start_load_section_sprites_long(g);
            return;
        }
        restore_boss_palettes(g);
        index = (uint8_t)g->y;
    } else {
        add_obj8(g, 0x3Bu, -1);
        index = (uint8_t)g->y;
    }
    draw_on_screen(g);
    g->y = index;
    step_anim(g);
    load_frame_tiles(g);
}

ROUTINE(doppler_defeat_restore_look) {
    uint8_t index_2 = 0u;
    if (ram8(g, WRAM_GAME_SUB_STEP + 6u) != 0u) {
        index_2 = (uint8_t)g->y;
    } else {
        set_obj8(g, OBJ_SPRITE_SET, 0xBAu);
        start_anim(g, 2u);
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
        } while ((index & 0x80u) == 0u);
        set_ram8(g, WRAM_PALETTE_DIRTY, 1u);
        set_ram8(g, WRAM_SCENE_VARS + 4u, 0u);
        set_obj8(g, 0x3Au, 6u);
        index_2 = 0u;
    }
    g->y = index_2;
}

ROUTINE(doppler_defeat_fade_in) {
    if ((ram8(g, WRAM_SCENE_VARS + 4u) & 3u) != 3u) {
        restore_boss_palettes(g);
        draw_on_screen(g);
        return;
    }
    set_obj8(g, 0x39u, 0x1Eu);
    set_obj8(g, 0x3Au, 8u);
    draw_on_screen(g);
}

ROUTINE(doppler_defeat_open_message) {
    add_obj8(g, 0x39u, -1);
    if (obj8(g, 0x39u) == 0u) {
        set_obj8(g, 0x3Au, 0x0Au);
        set_ram8(g, 8u, 0x1Eu);
        set_ram8(g, WRAM_SCENE_VARS + 3u, 0x1Eu);
        set_a8(g, 0x1Eu);
        open_message_window(g);
    }
    draw_on_screen(g);
}

ROUTINE(doppler_defeat_talk) {
    if ((ram8(g, WRAM_MESSAGE_STATE) & 0x80u) == 0u) {
        set_obj8(g, 0x39u, 0x1Eu);
        set_obj8(g, 0x3Au, 0x0Cu);
        doppler_defeat_end(g);
        return;
    }
    set_ram8(g, 0u, 2u);
    set_ram8(g, 1u, 2u);
    set_ram8(g, 2u, 1u);
    set_talking_anim(g);
    uint8_t index = 0u;
    if (ram8(g, WRAM_MESSAGE_CUE) != ram8(g, 2u)) {
        index = (uint8_t)g->y;
    } else if (ram8(g, WRAM_SCENE_VARS + 3u) != 0u) {
        index = (uint8_t)g->y;
    } else {
        step_anim(g);
        index = (uint8_t)g->y;
    }
    g->y = index;
    draw_on_screen(g);
}

ROUTINE(doppler_defeat_end) {
    add_obj8(g, 0x39u, -1);
    if (obj8(g, 0x39u) == 0u) {
        set_ram8(g, WRAM_FINAL_STAGE, 3u);
        add_ram8(g, WRAM_STAGE_END, 1);
    }
    draw_on_screen(g);
}

ROUTINE(doppler_fade_in_palettes) {
    uint8_t index_2 = 0u;
    if ((ram8(g, WRAM_TASK_FRAMES) & 7u) != 0u) {
        index_2 = (uint8_t)g->y;
    } else {
        uint8_t index = 0u;
        if ((ram8(g, WRAM_SCENE_VARS + 4u) & 1u) != 0u) {
            index = (uint8_t)g->y;
        } else {
            doppler_fade_in_room(g);
            index = (uint8_t)g->y;
        }
        if ((ram8(g, WRAM_SCENE_VARS + 4u) & 2u) != 0u) {
            index_2 = index;
        } else {
            doppler_fade_in_body(g);
            index_2 = (uint8_t)g->y;
        }
    }
    g->y = index_2;
}

ROUTINE(doppler_fade_in_room) {
    set_ram16(g, 8u, 0x0030u);
    g->x = 0x00A0u;
    step_palette_to_target(g);
    if (!g->c) {
        set_ram8(g, WRAM_SCENE_VARS + 4u, ram8(g, WRAM_SCENE_VARS + 4u) | 1u);
    }
    g->y = (uint8_t)g->y;
}

ROUTINE(doppler_fade_in_body) {
    set_ram16(g, 8u, 0x0010u);
    g->x = 0x0180u;
    step_palette_to_target(g);
    if (!g->c) {
        set_ram8(g, WRAM_SCENE_VARS + 4u, ram8(g, WRAM_SCENE_VARS + 4u) | 2u);
    }
    g->y = (uint8_t)g->y;
}

ROUTINE(doppler_spawn_barrier) {
    find_enemy_shot_slot(g);
    uint16_t slot = g->x;
    if (g->z) {
        doppler_init_shot(g);
        set_near8(g, slot + OBJ_PARAM, 2u);
    }
}

ROUTINE(doppler_init_shot) {
    set_near8(g, g->x, near8(g, g->x) + 1u);
    set_near8(g, g->x + OBJ_TYPE, 0x1Eu);
    set_near8(g, g->x + OBJ_WEAKNESS, 2u);
    set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET) + 1u);
    set_near8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
    set_near8(g, g->x + OBJ_ATTR, (obj8(g, OBJ_ATTR) | obj8(g, 0x38u)) + 2u);
    set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X));
    set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y));
    set_near16(g, g->x + 0x3Cu, g->dp);
    g->a = g->dp;
}

ROUTINE(doppler_spawn_charge_glow) {
    find_effect_slot(g);
    uint16_t slot = g->x;
    if (g->z) {
        doppler_init_effect(g);
        set_near8(g, slot + OBJ_PARAM, 4u);
    }
}

ROUTINE(doppler_spawn_coat) {
    uint16_t second = g->y;
    find_effect_slot(g);
    uint16_t slot = g->x;
    if (g->z) {
        doppler_init_effect(g);
        set_near8(g, slot + OBJ_PARAM, 0u);
    }
    g->y = (uint8_t)second;
}

ROUTINE(doppler_init_effect) {
    set_near8(g, g->x, near8(g, g->x) + 1u);
    set_near8(g, g->x + OBJ_TYPE, 6u);
    set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
    set_near8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
    set_near8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR) | obj8(g, 0x38u));
    set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X));
    set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y));
    set_near16(g, g->x + OBJ_Y_ACCEL, g->dp);
    g->a = g->dp;
}
