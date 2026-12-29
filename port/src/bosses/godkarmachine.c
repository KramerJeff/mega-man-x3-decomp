#include "helpers.h"

ROUTINE(update_godkarmachine) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: godkarmachine_start(g); break;
    case 2u: godkarmachine_run(g); break;
    case 4u: godkarmachine_defeat(g); break;
    case 6u: godkarmachine_caught(g); break;
    case 8u: godkarmachine_resume(g); break;
    case 0x0Au: godkarmachine_stunned(g); break;
    default: break;
    }
}

ROUTINE(godkarmachine_caught) {
    if ((obj8(g, 0x33u) & 0x80u) == 0u) {
        add_obj8(g, OBJ_INVULNERABLE, -1);
        if (obj8(g, OBJ_INVULNERABLE) != 0u) {
            godkarmachine_run(g);
            return;
        }
    }
    run_gravity_well_catch(g);
}

ROUTINE(godkarmachine_resume) {
    set_obj8(g, OBJ_STATE, 2u);
    godkarmachine_run(g);
}

ROUTINE(godkarmachine_stunned) {
    run_enemy_stun_undrawn(g);
    if (obj8(g, OBJ_STATE) != 4u) {
        godkarmachine_run(g);
        return;
    }
    set_obj8(g, OBJ_STATE, 4u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
    set_obj8(g, 0x3Au, 0u);
    set_obj8(g, 0x34u, 0u);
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

ROUTINE(godkarmachine_start) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: godkarmachine_start_load_sprites(g); break;
    case 2u: godkarmachine_start_set_up(g); break;
    case 4u: godkarmachine_intro(g); break;
    default: break;
    }
}

ROUTINE(godkarmachine_start_load_sprites) {
    set_obj8(g, OBJ_SUB_STATE, 2u);
    set_ram8(g, WRAM_SECTION_DATA, 0x0Cu);
    start_load_section_sprites_long(g);
}

ROUTINE(godkarmachine_start_set_up) {
    if (ram8(g, WRAM_GAME_SUB_STEP + 6u) != 0u) {
        return;
    }
    uint8_t own_bank = g->db;
    copy_bytes(g, 0x7F0000u + 0xCAC0u, 0x000000u + 0x0480u, 0x0040u);
    g->db = 0x7Fu;
    g->db = own_bank;
    uint16_t index = 0x003Eu;
    do {
        set_ram16(g, 0x0480u + index, 0x7FFFu);
        index = index - 2u;
    } while ((index & 0x8000u) == 0u);
    set_ram8(g, WRAM_PALETTE_DIRTY, 1u);
    set_ram8(g, WRAM_BACK_LAYER_OFFSET_Y + 1u, 2u);
    init_object(g);
    set_obj8(g, OBJ_SUB_STATE, 2u);
    set_obj8(g, OBJ_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
    set_obj8(g, 0x37u, 0u);
    set_obj8(g, OBJ_DAMAGE, 8u);
    set_obj8(g, OBJ_HEALTH, 0u);
    set_obj8(g, OBJ_TILE_BASE, 0u);
    set_obj8(g, OBJ_GROUP, 0u);
    set_obj8(g, OBJ_LAYER, 6u);
    set_obj8(g, OBJ_ATTR, 0x39u);
    set_obj8(g, 0x38u, 0x39u);
    set_obj16(g, OBJ_X, ram16(g, WRAM_CAMERA_X) + 0x009Cu);
    set_obj16(g, OBJ_Y, ram16(g, WRAM_CAMERA_Y) + 0x008Au);
    set_obj16(g, OBJ_Y_ACCEL, ram16(g, WRAM_CAMERA_Y) + 0x018Au);
    set_obj16(g, OBJ_HITBOX, (uint16_t)GODKARMACHINE_START_SET_UP_DATA_2);
    set_obj16(g, OBJ_TILE_SET, (uint16_t)GODKARMACHINE_START_SET_UP_DATA);
    set_obj8(g, OBJ_SUB_STATE, 4u);
    set_obj8(g, 0x39u, 0x1Eu);
    g->y = 0u;
}

ROUTINE(godkarmachine_intro) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: godkarmachine_intro_begin(g); break;
    case 2u: godkarmachine_intro_fade_in(g); break;
    case 4u: godkarmachine_intro_wait(g); break;
    case 6u: godkarmachine_intro_second_wait(g); break;
    case 8u: godkarmachine_intro_begin_health(g); break;
    case 0x0Au: godkarmachine_intro_fill_health(g); break;
    default: break;
    }
    draw_on_screen(g);
    step_anim(g);
    load_frame_tiles(g);
}

ROUTINE(godkarmachine_intro_begin) {
    set_obj8(g, OBJ_STEP, 2u);
    set_ram8(g, WRAM_SCENE_VARS + 4u, 0u);
    reg_write8(g, W12SEL, 0u);
    set_ram8(g, WRAM_WINDOW_BG12, 0u);
    start_anim(g, 0u);
}

ROUTINE(godkarmachine_intro_fade_in) {
    if (ram8(g, WRAM_SCENE_VARS + 4u) != 3u) {
        restore_boss_palettes(g);
        return;
    }
    set_ram8(g, WRAM_MESSAGE_FLAGS + 1u, ram8(g, WRAM_MESSAGE_FLAGS + 1u) & 0x7Fu);
    set_obj8(g, 0x39u, 0x1Eu);
    set_obj8(g, OBJ_STEP, 4u);
}

ROUTINE(godkarmachine_intro_wait) {
    add_obj8(g, 0x39u, -1);
    if (obj8(g, 0x39u) != 0u) {
        return;
    }
    set_obj8(g, OBJ_STEP, 6u);
    set_obj8(g, 0x39u, 0x1Eu);
    set_ram16(g, WRAM_BOSS_OBJECT, g->dp);
}

ROUTINE(godkarmachine_intro_second_wait) {
    if (obj8(g, 0x39u) == 0u) {
        set_obj8(g, OBJ_STEP, 8u);
        return;
    }
    add_obj8(g, 0x39u, -1);
}

ROUTINE(godkarmachine_intro_begin_health) {
    set_obj8(g, OBJ_STEP, 0x0Au);
    set_obj8(g, 0x39u, 2u);
}

ROUTINE(godkarmachine_intro_fill_health) {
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
        set_ram8(g, WRAM_SCENE_VARS + 4u, obj8(g, OBJ_WEAKNESS));
        set_obj8(g, 0x39u, 0x0Au);
        godkarmachine_spawn_body_part(g);
        player_end_scene_wait(g);
        set_a8(g, 0x22u);
        sound_play_song_long(g);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(godkarmachine_run) {
    end_if_player_dead(g);
    blink_boss_after_hit(g);
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: godkarmachine_choose(g); break;
    case 2u: godkarmachine_cannon(g); break;
    case 4u: godkarmachine_hands(g); break;
    case 6u: godkarmachine_homing(g); break;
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
            set_obj8(g, 0x3Au, 0u);
            set_obj8(g, 0x34u, 0u);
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
    set_obj8(g, 0x3Au, 0u);
    set_obj8(g, 0x34u, 0u);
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

ROUTINE(godkarmachine_choose) {
    add_obj8(g, 0x39u, -1);
    if (obj8(g, 0x39u) == 0u) {
        set_obj8(g, OBJ_STEP, 0u);
        if (ram8(g, WRAM_PLAYER_X) < 0xA0u) {
            random(g);
            if (((uint8_t)g->a & 1u) == 0u) {
                set_obj8(g, OBJ_SUB_STATE, 2u);
                return;
            }
            set_obj8(g, OBJ_SUB_STATE, 4u);
            return;
        }
        set_obj8(g, OBJ_SUB_STATE, 6u);
    }
}

ROUTINE(godkarmachine_cannon) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: godkarmachine_cannon_begin(g); break;
    case 2u: godkarmachine_cannon_raise(g); break;
    case 4u: godkarmachine_cannon_aim(g); break;
    case 6u: godkarmachine_cannon_fly_up(g); break;
    case 8u: godkarmachine_cannon_fire(g); break;
    case 0x0Au: godkarmachine_cannon_fall(g); break;
    case 0x0Cu: godkarmachine_cannon_next(g); break;
    case 0x0Eu: godkarmachine_cannon_lower(g); break;
    default: break;
    }
}

ROUTINE(godkarmachine_cannon_begin) {
    random(g);
    set_obj8(g, 0x35u, ((uint8_t)g->a & 3u) + 1u);
    set_obj8(g, OBJ_STEP, 2u);
    set_obj8(g, 0x39u, 0x14u);
    godkarmachine_spawn_cannon(g);
    start_anim(g, 2u);
}

ROUTINE(godkarmachine_cannon_raise) {
    add_obj8(g, 0x39u, -1);
    if (obj8(g, 0x39u) == 0u) {
        set_obj8(g, OBJ_STEP, 4u);
        set_obj8(g, 0x3Bu, 0u);
    }
}

ROUTINE(godkarmachine_cannon_aim) {
    uint16_t second = g->y;
    if (ram8(g, WRAM_PLAYER_Y) >= obj8(g, OBJ_Y)) {
        set_obj8(g, OBJ_STEP, 8u);
        set_obj8(g, 0x3Bu, 8u);
        set_obj8(g, 0x36u, 0u);
        start_anim(g, 4u);
        play_sound_centred(g, 0x46u);
        return;
    }
    set_obj8(g, 0x39u, 0x50u);
    set_obj8(g, OBJ_STEP, 6u);
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj16(g, OBJ_Y_ACCEL, 0u);
    set_obj8(g, OBJ_Y_ACCEL, 0x40u);
    set_obj8(g, 0x3Au, 2u);
    do {
        find_effect_slot(g);
        if (!g->z) {
            break;
        }
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x1Au);
        set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
        set_near8(g, g->x + OBJ_TILE_BASE, 0u);
        set_near8(g, g->x + OBJ_ATTR, (obj8(g, OBJ_ATTR) | obj8(g, 0x38u)) + 2u);
        set_near8(g, g->x + OBJ_PARAM, obj8(g, 0x3Au) << 1);
        set_near16(g, g->x + OBJ_Y_ACCEL, g->dp);
        add_obj8(g, 0x3Au, -1);
    } while ((obj8(g, 0x3Au) & 0x80u) == 0u);
    g->y = (uint8_t)second;
}

ROUTINE(godkarmachine_cannon_fly_up) {
    g->y = 0x0020u;
    check_player_near_y(g);
    if (g->c) {
        add_ram8(g, WRAM_BACK_LAYER_OFFSET_Y, 1);
        add_obj8(g, OBJ_Y, -1);
        add_obj8(g, 0x39u, -1);
        if (obj8(g, 0x39u) == 0u) {
            set_obj8(g, OBJ_STEP, 0x0Au);
        }
        return;
    }
    set_obj8(g, OBJ_STEP, 8u);
    set_obj8(g, 0x36u, 0u);
    start_anim(g, 4u);
    play_sound_centred(g, 0x46u);
}

ROUTINE(godkarmachine_cannon_fire) {
    if (obj8(g, 0x36u) == 0u) {
        if ((obj8(g, OBJ_FRAME_FLAGS) & 0x40u) == 0u) {
            return;
        }
        add_obj8(g, 0x36u, 1);
        godkarmachine_spawn_cannon_shot(g);
    }
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u) {
        if (obj8(g, 0x3Bu) != 0u) {
            set_obj8(g, 0x39u, 0x30u);
            set_obj8(g, OBJ_STEP, 0x0Cu);
            return;
        }
        set_obj8(g, OBJ_STEP, 0x0Au);
    }
}

ROUTINE(godkarmachine_cannon_fall) {
    uint16_t second_2 = g->y;
    move_brake_both(g);
    set_ram8(g, 0u, obj8(g, OBJ_Y) - obj8(g, OBJ_LAST_Y));
    set_ram8(g, WRAM_BACK_LAYER_OFFSET_Y, ram8(g, WRAM_BACK_LAYER_OFFSET_Y) - ram8(g, 0u));
    uint8_t index = 0u;
    if (obj8(g, OBJ_Y) < 0x8Au) {
        index = second_2;
    } else {
        set_obj16(g, OBJ_Y, ram16(g, WRAM_CAMERA_Y) + 0x008Au);
        set_ram16(g, WRAM_BACK_LAYER_OFFSET_Y, 0x0280u);
        set_a8(g, 0x1Eu);
        start_shake_y(g);
        uint16_t second = g->y;
        set_obj8(g, 0x39u, 0x30u);
        set_obj8(g, OBJ_STEP, 0x0Cu);
        play_sound_centred(g, 0x48u);
        index = second;
    }
    g->y = index;
}

ROUTINE(godkarmachine_cannon_next) {
    add_obj8(g, 0x39u, -1);
    uint8_t index = 0u;
    if (obj8(g, 0x39u) != 0u) {
        index = (uint8_t)g->y;
    } else {
        add_obj8(g, 0x35u, -1);
        if (obj8(g, 0x35u) != 0u) {
            set_obj8(g, OBJ_STEP, 4u);
            set_obj8(g, 0x3Bu, 0u);
            return;
        }
        set_obj8(g, OBJ_STEP, 0x0Eu);
        set_obj8(g, 0x39u, 0x1Eu);
        start_anim(g, 3u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(godkarmachine_cannon_lower) {
    add_obj8(g, 0x39u, -1);
    uint8_t index = 0u;
    if (obj8(g, 0x39u) != 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, 0x39u, 0x3Cu);
        set_obj8(g, OBJ_SUB_STATE, 0u);
        start_anim(g, 0u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(godkarmachine_hands) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: godkarmachine_hands_begin(g); break;
    case 2u: godkarmachine_hands_send_grab(g); break;
    case 4u: godkarmachine_hands_wait_for_grab(g); break;
    case 6u: godkarmachine_hands_send_punch(g); break;
    case 8u: godkarmachine_hands_wait_for_punch(g); break;
    default: break;
    }
}

ROUTINE(godkarmachine_hands_begin) {
    set_obj8(g, OBJ_STEP, 2u);
    set_ram8(g, 0x1CD90u, 0u);
    start_anim(g, 5u);
}

ROUTINE(godkarmachine_hands_send_grab) {
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x40u) != 0u) {
        godkarmachine_spawn_grab_hand(g);
        set_obj8(g, OBJ_STEP, 4u);
    }
}

ROUTINE(godkarmachine_hands_wait_for_grab) {
    if ((ram8(g, 0x1CD90u) & 1u) != 0u) {
        set_obj8(g, OBJ_STEP, 6u);
        start_anim(g, 6u);
        return;
    }
    uint8_t index = 0u;
    if ((ram8(g, 0x1CD90u) & 2u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, 0x39u, 0x3Cu);
        set_obj8(g, OBJ_SUB_STATE, 0u);
        start_anim(g, 0u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(godkarmachine_hands_send_punch) {
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x40u) != 0u) {
        godkarmachine_spawn_punch_hand(g);
        set_obj8(g, OBJ_STEP, 8u);
    }
}

ROUTINE(godkarmachine_hands_wait_for_punch) {
    uint8_t index = 0u;
    if ((ram8(g, 0x1CD90u) & 0x80u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, 0x39u, 0x3Cu);
        set_obj8(g, OBJ_SUB_STATE, 0u);
        start_anim(g, 0u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(godkarmachine_homing) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: godkarmachine_homing_begin(g); break;
    case 2u: godkarmachine_homing_fire(g); break;
    case 4u: godkarmachine_homing_wait(g); break;
    default: break;
    }
}

ROUTINE(godkarmachine_homing_begin) {
    set_obj8(g, 0x39u, 0x1Eu);
    set_obj8(g, OBJ_STEP, 2u);
    start_anim(g, 1u);
}

ROUTINE(godkarmachine_homing_fire) {
    add_obj8(g, 0x39u, -1);
    if (obj8(g, 0x39u) == 0u) {
        set_ram8(g, 0x1CD91u, 0u);
        godkarmachine_spawn_homing_pair(g);
        set_obj8(g, OBJ_STEP, 4u);
    }
}

ROUTINE(godkarmachine_homing_wait) {
    uint8_t index = 0u;
    if (ram8(g, 0x1CD91u) != 3u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, 0x39u, 0x3Cu);
        set_obj8(g, OBJ_SUB_STATE, 0u);
        start_anim(g, 0u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(godkarmachine_defeat) {
    switch (obj8(g, 0x3Au)) {
    case 0u: godkarmachine_defeat_begin(g); break;
    case 2u: godkarmachine_defeat_wait(g); break;
    case 4u: godkarmachine_defeat_skip_step(g); break;
    case 6u: godkarmachine_defeat_clear_colours(g); break;
    case 8u: godkarmachine_defeat_explode(g); break;
    case 0x0Au: godkarmachine_defeat_end(g); break;
    default: break;
    }
}

ROUTINE(godkarmachine_defeat_begin) {
    set_obj8(g, 0x39u, 0x1Eu);
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | obj8(g, 0x38u));
    set_obj8(g, 0x3Au, 2u);
    godkarmachine_defeat_wait(g);
}

ROUTINE(godkarmachine_defeat_wait) {
    add_obj8(g, 0x39u, -1);
    if (obj8(g, 0x39u) == 0u) {
        set_obj8(g, 0x3Au, 4u);
    }
    draw_on_screen(g);
}

ROUTINE(godkarmachine_defeat_skip_step) {
    set_obj8(g, 0x3Au, 6u);
    draw_on_screen(g);
}

ROUTINE(godkarmachine_defeat_clear_colours) {
    set_ram8(g, WRAM_FIXED_RED, 0u);
    set_ram8(g, WRAM_FIXED_GREEN, 0u);
    set_ram8(g, WRAM_FIXED_BLUE, 0u);
    set_obj8(g, 0x3Au, 8u);
    set_obj8(g, OBJ_PARAM, 8u);
    set_ram8(g, WRAM_BOSS_OBJECT, 0u);
    set_ram8(g, WRAM_BOSS_OBJECT + 1u, 0u);
    draw_on_screen(g);
}

ROUTINE(godkarmachine_defeat_explode) {
    if (obj8(g, 0x39u) != 0u) {
        add_obj8(g, 0x39u, -1);
        draw_on_screen(g);
        return;
    }
    boss_explode(g);
    if ((obj8(g, 0x34u) & 0x80u) == 0u) {
        if (obj8(g, 0x34u) == 0u) {
            return;
        }
        set_ram8(g, WRAM_MAIN_LAYERS, ram8(g, WRAM_MAIN_LAYERS) & 0xFDu);
    }
    set_obj8(g, 0x3Au, 0x0Au);
    set_obj8(g, 0x39u, 0x1Eu);
}

ROUTINE(godkarmachine_defeat_end) {
    add_obj8(g, 0x39u, -1);
    if (obj8(g, 0x39u) != 0u) {
        return;
    }
    set_ram8(g, WRAM_FINAL_STAGE, 1u);
    add_ram8(g, WRAM_STAGE_END, 1);
    remove_object(g);
}

ROUTINE(godkarmachine_spawn_homing_pair) {
    uint16_t second = g->y;
    find_enemy_shot_slot(g);
    uint16_t slot = g->x;
    if (g->z) {
        godkarmachine_init_shot(g);
        set_near8(g, slot + OBJ_PARAM, 2u);
        set_near8(g, slot + 0x3Au, 1u);
        find_enemy_shot_slot(g);
        uint16_t slot_2 = g->x;
        if (g->z) {
            godkarmachine_init_shot(g);
            set_near8(g, slot_2 + OBJ_PARAM, 2u);
            set_near8(g, slot_2 + 0x3Au, 2u);
        }
    }
    g->y = (uint8_t)second;
}

ROUTINE(godkarmachine_spawn_cannon) {
    find_enemy_shot_slot(g);
    uint16_t slot = g->x;
    if (g->z) {
        godkarmachine_init_shot(g);
        set_near8(g, slot + OBJ_PARAM, 4u);
    }
}

ROUTINE(godkarmachine_spawn_cannon_shot) {
    uint16_t second = g->y;
    find_enemy_shot_slot(g);
    uint16_t slot = g->x;
    if (g->z) {
        godkarmachine_init_shot(g);
        set_near8(g, slot + OBJ_PARAM, 0u);
    }
    g->y = (uint8_t)second;
}

ROUTINE(godkarmachine_init_shot) {
    set_near8(g, g->x, near8(g, g->x) + 1u);
    set_near8(g, g->x + OBJ_TYPE, 0x1Du);
    set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
    set_near8(g, g->x + OBJ_TILE_BASE, 0u);
    set_near8(g, g->x + OBJ_ATTR, ((obj8(g, OBJ_ATTR) | obj8(g, 0x38u)) | 0x30u) + 2u);
    set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X));
    set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y));
    set_near16(g, g->x + 0x3Eu, g->dp);
    g->a = g->dp;
}

ROUTINE(godkarmachine_spawn_body_part) {
    uint16_t second = g->y;
    find_enemy_slot(g);
    uint16_t slot = g->x;
    if (g->z) {
        godkarmachine_init_part(g);
        set_near8(g, slot + OBJ_PARAM, 0u);
        set_near8(g, slot + OBJ_WEAKNESS, obj8(g, OBJ_WEAKNESS));
    }
    g->x = (uint8_t)slot;
    g->y = (uint8_t)second;
}

ROUTINE(godkarmachine_spawn_grab_hand) {
    uint16_t second = g->y;
    find_enemy_slot(g);
    uint16_t slot = g->x;
    if (g->z) {
        godkarmachine_init_part(g);
        set_near8(g, slot + OBJ_PARAM, 2u);
    }
    g->y = (uint8_t)second;
}

ROUTINE(godkarmachine_spawn_punch_hand) {
    uint16_t second = g->y;
    find_enemy_slot(g);
    uint16_t slot = g->x;
    if (g->z) {
        godkarmachine_init_part(g);
        set_near8(g, slot + OBJ_PARAM, 4u);
    }
    g->y = (uint8_t)second;
}

ROUTINE(godkarmachine_init_part) {
    set_near8(g, g->x, near8(g, g->x) + 1u);
    set_near8(g, g->x + OBJ_TYPE, 0x43u);
    set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
    set_near8(g, g->x + OBJ_TILE_BASE, 0u);
    set_near8(g, g->x + OBJ_ATTR, (obj8(g, OBJ_ATTR) | obj8(g, 0x38u)) | 0x30u);
    set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X));
    set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y));
    set_near16(g, g->x + 0x3Eu, g->dp);
}
