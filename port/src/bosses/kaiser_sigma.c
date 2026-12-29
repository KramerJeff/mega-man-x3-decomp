#include "helpers.h"

ROUTINE(update_kaiser_sigma) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: kaiser_sigma_start(g); break;
    case 2u: kaiser_sigma_run(g); break;
    case 4u: kaiser_sigma_defeat(g); break;
    case 6u: kaiser_sigma_caught(g); break;
    case 8u: kaiser_sigma_resume(g); break;
    case 0x0Au: kaiser_sigma_stunned(g); break;
    default: break;
    }
}

ROUTINE(kaiser_sigma_caught) {
    if ((obj8(g, 0x33u) & 0x80u) == 0u) {
        add_obj8(g, OBJ_INVULNERABLE, -1);
        if (obj8(g, OBJ_INVULNERABLE) != 0u) {
            kaiser_sigma_run(g);
            return;
        }
    }
    run_gravity_well_catch(g);
}

ROUTINE(kaiser_sigma_resume) {
    set_obj8(g, OBJ_STATE, 2u);
    kaiser_sigma_run(g);
}

ROUTINE(kaiser_sigma_stunned) {
    run_enemy_stun_undrawn(g);
    if (obj8(g, OBJ_STATE) != 4u) {
        kaiser_sigma_run(g);
        return;
    }
    set_obj8(g, OBJ_STATE, 4u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
    set_obj8(g, 0x3Au, 0u);
    set_obj8(g, 0x34u, 0u);
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | obj8(g, 0x38u));
    set_a8(g, 0xF6u);
    g->y = 1u;
    sound_queue_long(g);
    player_enter_door(g);
    draw_on_screen(g);
    set_ram8(g, WRAM_SCENE_VARS + 1u, obj8(g, OBJ_STATE));
    set_ram8(g, WRAM_SCENE_VARS + 2u, obj8(g, OBJ_SUB_STATE));
    set_ram8(g, WRAM_SCENE_VARS + 3u, obj8(g, OBJ_STEP));
    step_anim(g);
}

ROUTINE(kaiser_sigma_start) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: kaiser_sigma_start_load(g); break;
    case 2u: kaiser_sigma_start_save_palettes(g); break;
    case 4u: kaiser_sigma_start_place(g); break;
    case 6u: kaiser_sigma_start_wait_for_walk(g); break;
    case 8u: kaiser_sigma_start_show(g); break;
    case 0x0Au: kaiser_sigma_intro(g); break;
    default: break;
    }
}

ROUTINE(kaiser_sigma_start_load) {
    if (obj8(g, OBJ_STEP) != 0u) {
        if (obj8(g, 0x39u) != 0u) {
            add_obj8(g, 0x39u, -1);
            return;
        }
        set_obj8(g, OBJ_SUB_STATE, 2u);
        set_obj8(g, OBJ_STATE, 0u);
        set_obj8(g, OBJ_STEP, 0u);
        set_obj8(g, 0x37u, 0u);
        set_ram8(g, WRAM_SECTION_DATA, 3u);
        start_load_section_sprites_long(g);
        return;
    }
    set_obj8(g, 0x39u, 0x10u);
    set_ram8(g, WRAM_BACK_LAYER_OFFSET_X, 0x80u);
    set_ram8(g, WRAM_BACK_LAYER_OFFSET_Y, 0u);
    add_obj8(g, OBJ_STEP, 1);
    uint16_t own_page = g->dp;
    g->dp = 0u;
    set_ram8(g, WRAM_DRAW_COUNTS + 10u, 0xDAu);
    start_load_graphics_set_long(g);
    g->dp = own_page;
}

ROUTINE(kaiser_sigma_start_save_palettes) {
    if (ram8(g, WRAM_GAME_SUB_STEP + 6u) != 0u) {
        return;
    }
    set_ram8(g, WRAM_MESSAGE_FLAGS + 1u, ram8(g, WRAM_MESSAGE_FLAGS + 1u) | 0x80u);
    uint8_t own_bank = g->db;
    copy_bytes(g, 0x7F0000u + 0xC940u, 0x7F0000u + 0xCB40u, 0x0100u);
    g->db = 0x7Fu;
    copy_bytes(g, 0x7F0000u + 0xCAC0u, 0x000000u + 0x0480u, 0x0040u);
    g->db = 0x7Fu;
    g->db = own_bank;
    uint16_t index = 0x001Eu;
    do {
        set_ram16(g, 0x04A0u + index, ram16(g, 0x0480u + index));
        index = index - 2u;
    } while ((index & 0x8000u) == 0u);
    set_ram8(g, WRAM_PALETTE_DIRTY, 1u);
    set_obj8(g, OBJ_SUB_STATE, 4u);
    g->y = 0u;
}

ROUTINE(kaiser_sigma_start_place) {
    set_obj8(g, OBJ_DAMAGE, 8u);
    set_obj8(g, OBJ_WEAKNESS, 0x20u);
    set_ram8(g, WRAM_SCENE_VARS + 4u, 0x20u);
    set_obj8(g, OBJ_TILE_BASE, 0u);
    set_obj8(g, OBJ_HEALTH, 0u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    set_ram8(g, WRAM_SCENE_VARS + 1u, 0u);
    set_ram8(g, WRAM_SCENE_VARS + 2u, 0u);
    set_ram8(g, WRAM_SCENE_VARS + 3u, 0u);
    set_ram8(g, WRAM_KAISER_INTRO_STEP, 0u);
    random(g);
    set_obj8(g, 0x35u, (uint8_t)g->a & 3u);
    set_obj8(g, OBJ_LAYER, 0x0Cu);
    set_obj8(g, OBJ_SPRITE_SET, 0xB3u);
    set_obj8(g, OBJ_ATTR, 0x39u);
    set_obj8(g, 0x38u, 0x39u);
    set_obj16(g, OBJ_X, ram16(g, WRAM_CAMERA_X) + 0x00B4u);
    set_obj16(g, OBJ_Y, ram16(g, WRAM_CAMERA_Y) + 0x0080u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)KAISER_SIGMA_START_PLACE_DATA);
    set_obj16(g, OBJ_Y_ACCEL, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_ram16(g, WRAM_BOSS_OBJECT, g->dp);
    g->a = 0x0740u;
    force_walk_to_x(g);
    set_obj8(g, 0x36u, obj8(g, 0x36u) | 1u);
    kaiser_sigma_spawn_body(g);
    kaiser_sigma_spawn_right_arm(g);
    kaiser_sigma_spawn_left_arm(g);
    kaiser_sigma_spawn_beam(g);
    kaiser_sigma_spawn_mouth(g);
    set_obj8(g, OBJ_SUB_STATE, 6u);
    set_ram8(g, WRAM_SCENE_VARS + 2u, 6u);
}

ROUTINE(kaiser_sigma_start_wait_for_walk) {
    if ((int16_t)(ram16(g, WRAM_PLAYER_X) - 0x0742u) < 0) {
        set_obj8(g, OBJ_SUB_STATE, 8u);
        set_ram8(g, WRAM_SCENE_VARS + 2u, 8u);
        set_obj8(g, 0x39u, 0x3Cu);
        set_ram8(g, WRAM_PLAYER_ATTR, ram8(g, WRAM_PLAYER_ATTR) | 0x40u);
    }
}

ROUTINE(kaiser_sigma_start_show) {
    add_obj8(g, 0x39u, -1);
    if (obj8(g, 0x39u) != 0u) {
        return;
    }
    set_obj8(g, OBJ_SUB_STATE, 0x0Au);
    set_ram8(g, WRAM_SCENE_VARS + 2u, 0x0Au);
    set_ram8(g, WRAM_SCENE_VARS + 3u, 0u);
    reg_write8(g, BG2SC, 0x58u);
    set_ram8(g, WRAM_BACK_LAYER_OFFSET_X, 0x4Cu);
    set_ram8(g, WRAM_BACK_LAYER_OFFSET_Y, 0u);
    play_sound_centred(g, 0x41u);
    start_anim(g, 0x10u);
}

ROUTINE(kaiser_sigma_intro) {
    g->x = obj8(g, OBJ_STEP);
    switch (obj8(g, OBJ_STEP)) {
    case 0u: kaiser_sigma_intro_appear(g); break;
    case 2u: kaiser_sigma_intro_wait_for_message(g); break;
    case 4u: kaiser_sigma_intro_pause(g); break;
    case 6u: kaiser_sigma_intro_fade_in(g); break;
    case 8u: kaiser_sigma_intro_fill_health(g); break;
    default: break;
    }
    set_ram8(g, WRAM_KAISER_INTRO_STEP, obj8(g, OBJ_STEP));
    draw_on_screen(g);
    step_anim(g);
}

ROUTINE(kaiser_sigma_intro_appear) {
    uint16_t second = g->y;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u) {
        uint8_t index = 0x1Eu;
        do {
            set_ram16(g, 0x0480u + index, 0u);
            index = index - 2u;
        } while ((index & 0x80u) == 0u);
        set_ram8(g, WRAM_PALETTE_DIRTY, 1u);
        set_obj8(g, OBJ_LAYER, 0x0Cu);
        set_obj8(g, OBJ_STEP, 2u);
        set_ram8(g, 8u, 0x33u);
        set_a8(g, 0x33u);
        open_message_window(g);
    }
    g->y = second;
}

ROUTINE(kaiser_sigma_intro_wait_for_message) {
    if ((ram8(g, WRAM_MESSAGE_STATE) & 0x80u) == 0u) {
        set_obj8(g, OBJ_STEP, 4u);
        set_obj8(g, 0x39u, 0x3Cu);
    }
}

ROUTINE(kaiser_sigma_intro_pause) {
    add_obj8(g, 0x39u, -1);
    uint8_t index = 0u;
    if ((obj8(g, 0x39u) & 0x80u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, OBJ_STEP, 6u);
        set_obj8(g, 0x36u, obj8(g, 0x36u) & 0xFEu);
        set_obj8(g, OBJ_LAYER, 6u);
        set_ram8(g, WRAM_SCENE_VARS + 4u, 0u);
        start_anim(g, 0x17u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(kaiser_sigma_intro_fade_in) {
    if ((ram8(g, WRAM_SCENE_VARS + 4u) & 3u) != 3u) {
        restore_boss_palettes(g);
        return;
    }
    set_obj8(g, OBJ_STEP, 8u);
    set_ram8(g, WRAM_MESSAGE_FLAGS + 1u, ram8(g, WRAM_MESSAGE_FLAGS + 1u) & 0x7Fu);
    set_obj8(g, 0x39u, 2u);
}

ROUTINE(kaiser_sigma_intro_fill_health) {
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
        set_obj8(g, 0x3Cu, 0u);
        set_ram8(g, WRAM_SCENE_VARS + 3u, 0u);
        set_obj8(g, OBJ_WEAKNESS, 0x20u);
        set_ram8(g, WRAM_SCENE_VARS + 4u, 0x20u);
        set_a8(g, 0x20u);
        player_end_scene(g);
        set_a8(g, 0x2Eu);
        sound_play_song_long(g);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(kaiser_sigma_run) {
    end_if_player_dead(g);
    blink_boss_after_hit(g);
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: kaiser_sigma_move(g); break;
    case 2u: kaiser_sigma_missiles(g); break;
    case 4u: kaiser_sigma_beam(g); break;
    default: break;
    }
    kaiser_sigma_spawn_drifting_shot(g);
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
            set_obj8(g, 0x3Au, 0u);
            set_obj8(g, 0x34u, 0u);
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
        draw_on_screen(g);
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
    set_obj8(g, 0x3Au, 0u);
    set_obj8(g, 0x34u, 0u);
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | obj8(g, 0x38u));
    set_a8(g, 0xF6u);
    g->y = 1u;
    sound_queue_long(g);
    player_enter_door(g);
    index = 1u;
    draw_on_screen(g);
    set_ram8(g, WRAM_SCENE_VARS + 1u, obj8(g, OBJ_STATE));
    set_ram8(g, WRAM_SCENE_VARS + 2u, obj8(g, OBJ_SUB_STATE));
    set_ram8(g, WRAM_SCENE_VARS + 3u, obj8(g, OBJ_STEP));
    g->y = index;
    step_anim(g);
}

ROUTINE(kaiser_sigma_move) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: kaiser_sigma_move_begin(g); break;
    case 2u: kaiser_sigma_move_take_off(g); break;
    case 4u: kaiser_sigma_move_rise(g); break;
    case 6u: kaiser_sigma_move_left(g); break;
    case 8u: kaiser_sigma_move_right(g); break;
    case 0x0Au: kaiser_sigma_move_fall(g); break;
    case 0x0Cu: kaiser_sigma_move_land(g); break;
    default: break;
    }
}

ROUTINE(kaiser_sigma_move_begin) {
    set_ram8(g, WRAM_KAISER_RIGHT_ARM_ANIM, 8u);
    set_ram8(g, WRAM_KAISER_LEFT_ARM_ANIM, 0x0Cu);
    set_ram8(g, WRAM_KAISER_BODY_ANIM, 1u);
    set_obj8(g, OBJ_STEP, 2u);
    start_anim(g, 0x18u);
}

ROUTINE(kaiser_sigma_move_take_off) {
    uint8_t index = 0u;
    if ((ram8(g, WRAM_KAISER_BODY_ANIM_FLAGS) & 0x80u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        set_ram8(g, WRAM_KAISER_BODY_ANIM, 2u);
        set_ram8(g, WRAM_KAISER_RIGHT_ARM_ANIM, 6u);
        set_ram8(g, WRAM_KAISER_LEFT_ARM_ANIM, 9u);
        set_obj8(g, OBJ_STEP, 4u);
        start_anim(g, 0x17u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(kaiser_sigma_move_rise) {
    add_ram8(g, WRAM_BACK_LAYER_OFFSET_Y, 1);
    add_obj8(g, OBJ_Y, -1);
    uint8_t index_2 = 0u;
    if (obj8(g, OBJ_Y) >= 0x40u) {
        index_2 = (uint8_t)g->y;
    } else {
        uint8_t index = 0u;
        uint8_t value = 0u;
        if (obj8(g, 0x3Cu) != 0u) {
            start_anim(g, 0x1Au);
            set_ram8(g, WRAM_KAISER_BODY_ANIM, 4u);
            value = 8u;
            index = (uint8_t)g->y;
        } else {
            set_ram8(g, WRAM_KAISER_BODY_ANIM, 3u);
            value = 6u;
            index = (uint8_t)g->y;
        }
        set_obj8(g, OBJ_STEP, value);
        set_obj8(g, OBJ_Y_ACCEL, 0x40u);
        set_obj8(g, OBJ_Y_SPEED, 0u);
        set_obj8(g, OBJ_Y_SPEED + 1u, 0u);
        index_2 = index;
    }
    g->y = index_2;
}

ROUTINE(kaiser_sigma_move_left) {
    add_ram8(g, WRAM_BACK_LAYER_OFFSET_X, 1);
    add_obj8(g, OBJ_X, -1);
    if (obj8(g, OBJ_X) < 0x60u) {
        set_obj8(g, OBJ_X, 0x60u);
        set_obj8(g, OBJ_STEP, 0x0Au);
    }
}

ROUTINE(kaiser_sigma_move_right) {
    add_ram8(g, WRAM_BACK_LAYER_OFFSET_X, -1);
    add_obj8(g, OBJ_X, 1);
    uint8_t index = 0u;
    if (obj8(g, OBJ_X) < 0xB4u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, OBJ_X, 0xB4u);
        set_ram8(g, WRAM_BACK_LAYER_OFFSET_X, 0x4Cu);
        set_ram8(g, WRAM_KAISER_BODY_ANIM, 0u);
        set_obj8(g, OBJ_STEP, 0x0Au);
        start_anim(g, 0x17u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(kaiser_sigma_move_fall) {
    uint16_t second = g->y;
    move_brake_both(g);
    set_ram8(g, WRAM_BACK_LAYER_OFFSET_Y, (obj8(g, OBJ_LAST_Y) - obj8(g, OBJ_Y)) + ram8(g, WRAM_BACK_LAYER_OFFSET_Y));
    uint8_t index = 0u;
    if (obj8(g, OBJ_Y) < 0x80u) {
        index = second;
    } else {
        set_obj8(g, OBJ_Y, 0x80u);
        set_ram8(g, WRAM_BACK_LAYER_OFFSET_Y, 0u);
        set_obj8(g, 0x39u, 0x3Cu);
        set_a8(g, 0x14u);
        start_shake_y(g);
        play_sound_centred(g, 0x49u);
        set_ram8(g, WRAM_KAISER_BODY_ANIM, 1u);
        set_ram8(g, WRAM_KAISER_RIGHT_ARM_ANIM, 8u);
        set_ram8(g, WRAM_KAISER_LEFT_ARM_ANIM, 0x0Cu);
        set_obj8(g, 0x3Bu, 0u);
        set_obj8(g, OBJ_STEP, 0x0Cu);
        start_anim(g, 0x18u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(kaiser_sigma_move_land) {
    uint8_t index = 0u;
    uint8_t index_2 = 0u;
    if (obj8(g, 0x3Bu) != 0u) {
        index = (uint8_t)g->y;
    } else {
        if ((ram8(g, WRAM_KAISER_BODY_ANIM_FLAGS) & 0x80u) == 0u) {
            index_2 = (uint8_t)g->y;
            g->y = index_2;
            return;
        }
        add_obj8(g, 0x3Bu, 1);
        set_ram8(g, WRAM_KAISER_BODY_ANIM, 0u);
        set_ram8(g, WRAM_KAISER_RIGHT_ARM_ANIM, 6u);
        set_ram8(g, WRAM_KAISER_LEFT_ARM_ANIM, 9u);
        start_anim(g, 0x17u);
        index = (uint8_t)g->y;
    }
    add_obj8(g, 0x39u, -1);
    if (obj8(g, 0x39u) != 0u) {
        index_2 = index;
    } else {
        set_obj8(g, OBJ_STEP, 0u);
        set_obj8(g, 0x3Cu, obj8(g, 0x3Cu) ^ 1u);
        if (obj8(g, 0x3Cu) == 0u) {
            set_obj8(g, OBJ_SUB_STATE, 4u);
            g->y = index;
            return;
        }
        set_obj8(g, OBJ_SUB_STATE, 2u);
        index_2 = index;
    }
    g->y = index_2;
}

ROUTINE(kaiser_sigma_missiles) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: kaiser_sigma_missiles_choose(g); break;
    case 2u: kaiser_sigma_missiles_fire_all(g); break;
    case 4u: kaiser_sigma_missiles_fire_in_turn(g); break;
    case 6u: kaiser_sigma_missiles_wait(g); break;
    default: break;
    }
}

ROUTINE(kaiser_sigma_missiles_choose) {
    set_obj8(g, 0x3Au, 3u);
    random(g);
    set_obj8(g, OBJ_STEP, (((uint8_t)g->a & 1u) + 1u) << 1);
}

ROUTINE(kaiser_sigma_missiles_fire_all) {
    kaiser_sigma_spawn_missile(g);
    add_obj8(g, 0x3Au, -1);
    kaiser_sigma_spawn_missile(g);
    add_obj8(g, 0x3Au, -1);
    kaiser_sigma_spawn_missile(g);
    add_obj8(g, 0x3Au, -1);
    kaiser_sigma_spawn_missile(g);
    add_obj8(g, 0x3Au, -1);
    set_obj8(g, OBJ_STEP, 6u);
}

ROUTINE(kaiser_sigma_missiles_fire_in_turn) {
    if (obj8(g, 0x39u) != 0u) {
        add_obj8(g, 0x39u, -1);
        return;
    }
    kaiser_sigma_spawn_missile(g);
    set_obj8(g, 0x39u, 0x14u);
    add_obj8(g, 0x3Au, -1);
    if ((obj8(g, 0x3Au) & 0x80u) != 0u) {
        set_obj8(g, OBJ_STEP, 6u);
    }
}

ROUTINE(kaiser_sigma_missiles_wait) {
    add_obj8(g, 0x39u, -1);
    if (obj8(g, 0x39u) == 0u) {
        set_obj8(g, OBJ_SUB_STATE, 0u);
        set_obj8(g, OBJ_STEP, 0u);
    }
}

ROUTINE(kaiser_sigma_beam) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: kaiser_sigma_beam_aim(g); break;
    case 2u: kaiser_sigma_beam_fire(g); break;
    case 4u: kaiser_sigma_beam_wait(g); break;
    default: break;
    }
}

ROUTINE(kaiser_sigma_beam_aim) {
    uint8_t value = 0u;
    if (ram8(g, WRAM_PLAYER_Y) < 0x60u) {
        value = 0x0Au;
    } else {
        value = 0x0Eu;
    }
    set_ram8(g, WRAM_KAISER_LEFT_ARM_ANIM, value);
    set_obj8(g, 0x39u, 0x3Cu);
    set_ram8(g, WRAM_SCENE_VARS + 5u, 0u);
    play_sound_centred(g, 0x73u);
    set_obj8(g, OBJ_STEP, 2u);
}

ROUTINE(kaiser_sigma_beam_fire) {
    add_obj8(g, 0x39u, -1);
    if ((obj8(g, 0x39u) & 0x80u) != 0u) {
        uint8_t value = 0u;
        if (ram8(g, WRAM_KAISER_LEFT_ARM_ANIM) == 0x0Au) {
            value = ram8(g, WRAM_KAISER_LEFT_ARM_ANIM) - 1u;
        } else {
            value = ram8(g, WRAM_KAISER_LEFT_ARM_ANIM) + 1u;
        }
        set_ram8(g, WRAM_KAISER_LEFT_ARM_ANIM, value);
        set_ram8(g, WRAM_SCENE_VARS + 5u, 1u);
        play_sound_centred(g, 0x72u);
        set_obj8(g, 0x39u, 0x78u);
        set_obj8(g, OBJ_STEP, 4u);
    }
}

ROUTINE(kaiser_sigma_beam_wait) {
    if ((ram8(g, WRAM_SCENE_VARS + 5u) & 0x80u) != 0u) {
        set_obj8(g, 0x39u, 0x3Cu);
        set_obj8(g, OBJ_SUB_STATE, 0u);
        set_obj8(g, OBJ_STEP, 0u);
    }
}

ROUTINE(kaiser_sigma_defeat) {
    switch (obj8(g, 0x3Au)) {
    case 0u: kaiser_sigma_defeat_begin(g); break;
    case 2u: kaiser_sigma_defeat_reset_fixed_colour(g); break;
    case 4u: kaiser_sigma_defeat_explode(g); break;
    case 6u: kaiser_sigma_defeat_restore_room(g); break;
    case 8u: kaiser_sigma_defeat_open_message(g); break;
    case 0x0Au: kaiser_sigma_defeat_wait_for_message(g); break;
    case 0x0Cu: kaiser_sigma_defeat_spawn_virus(g); break;
    default: break;
    }
}

ROUTINE(kaiser_sigma_defeat_begin) {
    set_a8(g, 0xF1u);
    sound_queue_long(g);
    set_obj8(g, 0x39u, 0x5Au);
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | obj8(g, 0x38u));
    set_obj8(g, 0x3Au, 2u);
    set_ram8(g, WRAM_BOSS_OBJECT, 0u);
    set_ram8(g, WRAM_BOSS_OBJECT + 1u, 0u);
    draw_on_screen(g);
}

ROUTINE(kaiser_sigma_defeat_reset_fixed_colour) {
    set_ram8(g, WRAM_FIXED_RED, 0u);
    set_ram8(g, WRAM_FIXED_GREEN, 0u);
    set_ram8(g, WRAM_FIXED_BLUE, 0u);
    set_obj8(g, 0x3Au, 4u);
    set_obj8(g, OBJ_PARAM, 4u);
    set_ram8(g, WRAM_SCENE_VARS + 10u, ram8(g, WRAM_SCENE_VARS + 10u) | 1u);
    draw_on_screen(g);
}

ROUTINE(kaiser_sigma_defeat_explode) {
    if (obj8(g, 0x39u) != 0u) {
        add_obj8(g, 0x39u, -1);
        draw_on_screen(g);
        return;
    }
    boss_explode(g);
    if (obj8(g, 0x34u) != 0u) {
        set_ram8(g, WRAM_MAIN_LAYERS, 0x11u);
        set_obj8(g, 0x3Au, 6u);
        set_obj8(g, 0x39u, 0x1Eu);
    }
}

ROUTINE(kaiser_sigma_defeat_restore_room) {
    add_obj8(g, 0x39u, -1);
    if (obj8(g, 0x39u) != 0u) {
        return;
    }
    set_ram8(g, WRAM_SCENE_VARS + 10u, ram8(g, WRAM_SCENE_VARS + 10u) & 0xFEu);
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_X, 0x8000u);
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_Y, 0x8000u);
    g->x = 0x00A0u;
    g->y = 0x001Cu;
    load_palette_set_at(g);
    set_a8(g, 0x1Bu);
    g->x = (uint8_t)g->x;
    g->y = (uint8_t)g->y;
    sound_play_song_long(g);
    set_obj8(g, 0x39u, 0x1Eu);
    set_obj8(g, 0x3Au, 8u);
}

ROUTINE(kaiser_sigma_defeat_open_message) {
    add_obj8(g, 0x39u, -1);
    if (obj8(g, 0x39u) == 0u) {
        set_ram8(g, 8u, 0x1Fu);
        set_a8(g, 0x1Fu);
        open_message_window(g);
        set_obj8(g, 0x3Au, 0x0Au);
    }
}

ROUTINE(kaiser_sigma_defeat_wait_for_message) {
    if ((ram8(g, WRAM_MESSAGE_STATE) & 0x80u) == 0u) {
        set_obj8(g, 0x3Au, 0x0Cu);
        player_end_scene_wait(g);
    }
}

ROUTINE(kaiser_sigma_defeat_spawn_virus) {
    uint16_t second = g->y;
    find_enemy_slot(g);
    if (!g->z) {
        g->y = (uint8_t)second;
        return;
    }
    set_near8(g, g->x, near8(g, g->x) + 1u);
    set_near8(g, g->x + OBJ_TYPE, 0x60u);
    g->y = (uint8_t)second;
    remove_object(g);
}

ROUTINE(kaiser_sigma_spawn_body) {
    uint16_t second = g->y;
    find_enemy_slot(g);
    uint16_t slot = g->x;
    if (g->z) {
        kaiser_sigma_init_part(g);
        set_near8(g, slot + OBJ_PARAM, 4u);
    }
    g->y = (uint8_t)second;
}

ROUTINE(kaiser_sigma_spawn_right_arm) {
    uint16_t second = g->y;
    find_enemy_slot(g);
    uint16_t slot = g->x;
    if (g->z) {
        kaiser_sigma_init_part(g);
        set_near8(g, slot + OBJ_PARAM, 0u);
    }
    g->y = (uint8_t)second;
}

ROUTINE(kaiser_sigma_spawn_left_arm) {
    uint16_t second = g->y;
    find_enemy_slot(g);
    uint16_t slot = g->x;
    if (g->z) {
        kaiser_sigma_init_part(g);
        set_near8(g, slot + OBJ_PARAM, 2u);
    }
    g->y = (uint8_t)second;
}

ROUTINE(kaiser_sigma_init_part) {
    set_near8(g, g->x, near8(g, g->x) + 1u);
    set_near8(g, g->x + OBJ_TYPE, 0x44u);
    set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
    set_near8(g, g->x + OBJ_TILE_BASE, 0u);
    set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X));
    set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y));
    set_near16(g, g->x + 0x3Eu, g->dp);
}

ROUTINE(kaiser_sigma_spawn_mouth) {
    uint16_t second = g->y;
    find_effect_slot(g);
    if (g->z) {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x38u);
        set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
        set_near8(g, g->x + OBJ_TILE_BASE, 0u);
        set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X));
        set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y));
    }
    g->y = (uint8_t)second;
}

ROUTINE(kaiser_sigma_spawn_missile) {
    uint16_t second = g->y;
    find_enemy_shot_slot(g);
    uint16_t slot = g->x;
    if (g->z) {
        kaiser_sigma_init_shot(g);
        set_near8(g, slot + OBJ_PARAM, 8u);
        set_near8(g, slot + 0x37u, obj8(g, 0x3Au));
    }
    g->y = (uint8_t)second;
}

ROUTINE(kaiser_sigma_spawn_drifting_shot) {
    uint16_t second = g->y;
    if ((ram8(g, WRAM_FRAME_COUNTER) & 0x7Fu) == 0u) {
        find_enemy_shot_slot(g);
        uint16_t slot = g->x;
        if (g->z) {
            kaiser_sigma_init_shot(g);
            set_near8(g, slot + OBJ_PARAM, 6u);
            set_near8(g, slot + 0x37u, obj8(g, 0x35u));
            set_obj8(g, 0x35u, (obj8(g, 0x35u) + 1u) & 3u);
        }
    }
    g->y = (uint8_t)second;
}

ROUTINE(kaiser_sigma_init_shot) {
    set_near8(g, g->x, near8(g, g->x) + 1u);
    set_near8(g, g->x + OBJ_TYPE, 0x2Cu);
    set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
    set_near8(g, g->x + OBJ_ATTR, (obj8(g, OBJ_ATTR) | obj8(g, 0x38u)) | 0x30u);
    set_near8(g, g->x + OBJ_TILE_BASE, 0u);
    set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X));
    set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y));
    set_near16(g, g->x + 0x38u, g->dp);
}

ROUTINE(kaiser_sigma_spawn_beam) {
    uint16_t second = g->y;
    find_enemy_shot_slot(g);
    if (g->z) {
        set_near8(g, g->x, 0x41u);
        set_near8(g, g->x + OBJ_TYPE, 0x2Du);
    }
    g->y = (uint8_t)second;
}
