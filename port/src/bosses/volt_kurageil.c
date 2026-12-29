#include "helpers.h"

ROUTINE(update_volt_kurageil) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: volt_kurageil_start(g); break;
    case 2u: volt_kurageil_run(g); break;
    case 4u: volt_kurageil_defeat(g); break;
    case 6u: volt_kurageil_caught(g); break;
    case 8u: volt_kurageil_resume(g); break;
    case 0x0Au: volt_kurageil_stunned(g); break;
    default: break;
    }
}

ROUTINE(volt_kurageil_start) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: volt_kurageil_start_darken(g); break;
    case 2u: volt_kurageil_start_body(g); break;
    case 4u: volt_kurageil_intro(g); break;
    case 6u: volt_kurageil_start_left_gun(g); break;
    case 8u: volt_kurageil_start_right_gun(g); break;
    case 0x0Au: volt_kurageil_start_bottom_gun(g); break;
    case 0x0Cu: volt_kurageil_start_left_hand(g); break;
    case 0x0Eu: volt_kurageil_start_right_hand(g); break;
    default: break;
    }
}

ROUTINE(volt_kurageil_start_darken) {
    set_a8(g, 0x27u);
    sound_play_song_long(g);
    uint8_t own_bank = g->db;
    copy_bytes(g, 0x7F0000u + 0xCB40u, 0x000000u + 0x0300u, 0x0100u);
    g->db = 0x7Fu;
    g->db = own_bank;
    uint16_t index = 0x00FFu;
    do {
        set_ram16(g, 0x1C940u + index, 0u);
        index = index - 2u;
    } while ((index & 0x8000u) == 0u);
    set_ram8(g, WRAM_MESSAGE_FLAGS + 1u, ram8(g, WRAM_MESSAGE_FLAGS + 1u) | 0x80u);
    set_obj8(g, OBJ_SUB_STATE, 2u);
    set_obj8(g, 0x3Bu, 0u);
    player_enter_door(g);
    g->y = 0x0040u;
}

ROUTINE(volt_kurageil_start_body) {
    if (obj8(g, 0x3Bu) == 0u) {
        volt_kurageil_fade_palettes(g);
        return;
    }
    init_object(g);
    set_obj8(g, OBJ_HEALTH, 0u);
    set_obj8(g, OBJ_LAYER, 0x0Cu);
    set_obj8(g, OBJ_ATTR, 0x39u);
    set_obj8(g, 0x38u, 0x39u);
    set_ram8(g, WRAM_SCENE_VARS + 4u, obj8(g, OBJ_WEAKNESS));
    set_obj16(g, OBJ_X, ram16(g, WRAM_CAMERA_X) + 0x0100u);
    set_ram16(g, 0x1CD92u, obj16(g, OBJ_X));
    set_obj16(g, OBJ_Y, ram16(g, WRAM_CAMERA_Y) + 0x0118u);
    set_ram16(g, 0x1CD94u, obj16(g, OBJ_Y));
    set_obj16(g, OBJ_HITBOX, (uint16_t)VOLT_KURAGEIL_START_BODY_DATA);
    player_end_scene_wait(g);
    set_ram8(g, WRAM_BACK_LAYER_STATE, 0x0Cu);
    uint16_t own_page = g->dp;
    g->dp = 0u;
    set_ram8(g, WRAM_DRAW_COUNTS + 10u, 0xD8u);
    start_load_graphics_set_long(g);
    g->dp = own_page;
    reg_write8(g, BG2SC, 0x59u);
    set_ram8(g, WRAM_MAIN_LAYERS, 0x17u);
    set_ram8(g, WRAM_SUB_LAYERS, 0x13u);
    set_ram8(g, WRAM_BG2_X, 0u);
    set_ram8(g, WRAM_BG2_Y, 0u);
    volt_kurageil_scroll_back_layer(g);
    g->a = 0x1200u;
    force_walk_to_x(g);
    set_obj8(g, OBJ_SUB_STATE, 4u);
    set_obj8(g, OBJ_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
    set_ram8(g, 0x1CD90u, 0u);
    start_anim(g, 6u);
    step_anim(g);
}

ROUTINE(volt_kurageil_intro) {
    volt_kurageil_scroll_back_layer(g);
    g->x = obj8(g, OBJ_STEP);
    switch (obj8(g, OBJ_STEP)) {
    case 0u: volt_kurageil_intro_walk_player_in(g); break;
    case 2u: volt_kurageil_intro_fade_in(g); break;
    case 4u: volt_kurageil_intro_fill_health(g); break;
    default: break;
    }
    draw_on_screen(g);
    step_anim(g);
}

ROUTINE(volt_kurageil_intro_walk_player_in) {
    uint8_t index = 0u;
    if (0x11F8u >= ram16(g, WRAM_PLAYER_X)) {
        index = (uint8_t)g->y;
    } else {
        set_ram16(g, WRAM_PLAYER_X, 0x11F8u);
        set_a8(g, 0xF8u);
        player_end_scene(g);
        set_ram16(g, WRAM_BOSS_OBJECT, g->dp);
        player_enter_door(g);
        set_obj8(g, OBJ_STEP, 2u);
        g->y = 1u;
        volt_kurageil_spawn_gun(g);
        g->y = 2u;
        volt_kurageil_spawn_gun(g);
        g->y = 3u;
        volt_kurageil_spawn_gun(g);
        g->y = 4u;
        volt_kurageil_spawn_hand(g);
        g->y = 5u;
        volt_kurageil_spawn_hand(g);
        uint8_t own_bank = g->db;
        copy_bytes(g, 0x7F0000u + 0xC940u, 0x7F0000u + 0xCB40u, 0x0100u);
        g->db = 0x7Fu;
        g->db = own_bank;
        set_obj8(g, 0x3Bu, 0u);
        index = 0x40u;
    }
    g->y = index;
}

ROUTINE(volt_kurageil_intro_fade_in) {
    if (obj8(g, 0x3Bu) == 0u) {
        volt_kurageil_fade_palettes(g);
        return;
    }
    set_ram8(g, WRAM_MESSAGE_FLAGS + 1u, ram8(g, WRAM_MESSAGE_FLAGS + 1u) & 0x7Fu);
    set_obj8(g, OBJ_STEP, 4u);
    set_obj8(g, 0x39u, 2u);
}

ROUTINE(volt_kurageil_intro_fill_health) {
    add_obj8(g, 0x39u, -1);
    uint8_t index = 0u;
    if (obj8(g, 0x39u) != 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, 0x39u, 2u);
        if ((obj8(g, OBJ_HEALTH) & 0x7Fu) != 0x20u) {
            set_obj8(g, OBJ_HEALTH, ((obj8(g, OBJ_HEALTH) & 0x7Fu) + 1u) | 0x80u);
            set_obj8(g, OBJ_FLOOR_SNAP_OFF, 1u);
            set_ram16(g, WRAM_CAMERA_TARGET_MIN_Y, 0x01C8u);
            play_sound_centred(g, 0x15u);
            return;
        }
        set_obj8(g, OBJ_STATE, 2u);
        set_obj8(g, OBJ_SUB_STATE, 0u);
        set_obj8(g, OBJ_STEP, 0u);
        set_obj8(g, 0x39u, 0x1Eu);
        player_end_scene_wait(g);
        set_a8(g, 0x1Au);
        sound_play_song_long(g);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(volt_kurageil_start_left_gun) {
    init_object(g);
    set_obj8(g, OBJ_LAYER, 2u);
    set_obj8(g, OBJ_INVULNERABLE, 1u);
    set_obj8(g, OBJ_ATTR, 0x39u);
    set_obj8(g, 0x38u, 0x39u);
    start_anim(g, 0u);
    volt_kurageil_follow_body(g);
    set_obj16(g, OBJ_Y, 0x0204u);
    set_obj8(g, OBJ_SUB_STATE, 4u);
    set_obj8(g, OBJ_STEP, 0u);
    set_obj8(g, OBJ_STATE, 2u);
}

ROUTINE(volt_kurageil_start_right_gun) {
    init_object(g);
    set_obj8(g, OBJ_LAYER, 2u);
    set_obj8(g, OBJ_INVULNERABLE, 1u);
    set_obj8(g, OBJ_ATTR, 0x79u);
    set_obj8(g, 0x38u, 0x79u);
    start_anim(g, 0u);
    volt_kurageil_follow_body(g);
    set_obj16(g, OBJ_Y, 0x0204u);
    set_obj8(g, OBJ_SUB_STATE, 4u);
    set_obj8(g, OBJ_STEP, 0u);
    set_obj8(g, OBJ_STATE, 2u);
}

ROUTINE(volt_kurageil_start_bottom_gun) {
    init_object(g);
    set_obj8(g, OBJ_LAYER, 2u);
    set_obj8(g, OBJ_INVULNERABLE, 1u);
    set_obj8(g, OBJ_ATTR, 0x39u);
    set_obj8(g, 0x38u, 0x39u);
    start_anim(g, 3u);
    volt_kurageil_follow_body(g);
    set_obj16(g, OBJ_Y, 0x0264u);
    set_obj8(g, OBJ_SUB_STATE, 2u);
    set_obj8(g, OBJ_STEP, 0u);
    set_obj8(g, OBJ_STATE, 2u);
}

ROUTINE(volt_kurageil_start_left_hand) {
    set_obj8(g, OBJ_LAYER, 2u);
    set_obj8(g, OBJ_INVULNERABLE, 1u);
    set_obj8(g, OBJ_ATTR, 0x39u);
    set_obj8(g, 0x38u, 0x39u);
    start_anim(g, 0u);
    volt_kurageil_follow_body(g);
    set_obj16(g, OBJ_Y, 0x0234u);
    set_obj8(g, OBJ_SUB_STATE, 6u);
    set_obj8(g, OBJ_STEP, 6u);
    set_obj8(g, OBJ_STATE, 2u);
}

ROUTINE(volt_kurageil_start_right_hand) {
    set_obj8(g, OBJ_LAYER, 2u);
    set_obj8(g, OBJ_INVULNERABLE, 1u);
    set_obj8(g, OBJ_ATTR, 0x79u);
    set_obj8(g, 0x38u, 0x79u);
    start_anim(g, 0u);
    volt_kurageil_follow_body(g);
    set_obj16(g, OBJ_Y, (g->c ? 1u : 0u) + 0x0234u);
    set_obj8(g, OBJ_SUB_STATE, 6u);
    set_obj8(g, OBJ_STEP, 6u);
    set_obj8(g, OBJ_STATE, 2u);
}

ROUTINE(volt_kurageil_caught) {
    if ((obj8(g, 0x33u) & 0x80u) == 0u) {
        add_obj8(g, OBJ_INVULNERABLE, -1);
        if (obj8(g, OBJ_INVULNERABLE) != 0u) {
            volt_kurageil_run(g);
            return;
        }
    }
    run_gravity_well_catch(g);
}

ROUTINE(volt_kurageil_resume) {
    set_obj8(g, OBJ_SUB_STATE, 2u);
    volt_kurageil_run(g);
}

ROUTINE(volt_kurageil_stunned) {
    run_enemy_stun_undrawn(g);
    if (obj8(g, OBJ_STATE) != 4u && (obj8(g, OBJ_PARAM) != 0u || (obj8(g, OBJ_HEALTH) != 0u && (obj8(g, OBJ_HEALTH) & 0x80u) == 0u))) {
        volt_kurageil_run(g);
        return;
    }
    set_ram8(g, WRAM_WEAPON_SWITCH_OFF, 0x7Fu);
    set_ram8(g, WRAM_PAUSE_OFF, 0x7Fu);
    set_obj8(g, OBJ_STATE, 4u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
    set_obj8(g, 0x3Bu, 0u);
}

ROUTINE(volt_kurageil_run) {
    uint8_t index = 0u;
    if (obj8(g, OBJ_PARAM) == 0u) {
        index = (uint8_t)g->y;
    } else {
        if (near8(g, obj16(g, 0x3Eu)) == 0u || near8(g, obj16(g, 0x3Eu) + OBJ_STATE) == 4u) {
            uint8_t index_2 = 0u;
            if (ram8(g, 0x1CD90u) != obj8(g, OBJ_PARAM)) {
                index_2 = (uint8_t)g->y;
            } else {
                volt_kurageil_draw_part_closed(g);
                index_2 = (uint8_t)g->y;
            }
            set_obj8(g, 0x3Bu, 4u);
            set_obj8(g, OBJ_STATE, 4u);
            set_obj8(g, OBJ_SUB_STATE, 0u);
            set_obj8(g, OBJ_STEP, 0u);
            g->y = index_2;
            return;
        }
        index = (uint8_t)g->y;
    }
    g->y = index;
    switch ((uint8_t)(obj8(g, OBJ_PARAM) << 1)) {
    case 0u: volt_kurageil_body(g); break;
    case 2u:
    case 4u: volt_kurageil_side_gun(g); break;
    case 6u: volt_kurageil_bottom_gun(g); break;
    case 8u:
    case 0x0Au: volt_kurageil_hand(g); break;
    default: break;
    }
}

ROUTINE(volt_kurageil_body) {
    set_ram16(g, WRAM_CAMERA_TARGET_MIN_Y, 0x01C8u);
    end_if_player_dead(g);
    blink_boss_after_hit(g);
    volt_kurageil_blink(g);
    volt_kurageil_body_act(g);
    hurt_player_on_touch(g);
    take_shot_hits(g);
    if (g->n) {
        set_ram8(g, WRAM_WEAPON_SWITCH_OFF, 0x7Fu);
        set_ram8(g, WRAM_PAUSE_OFF, 0x7Fu);
        set_obj8(g, OBJ_STATE, 4u);
        set_obj8(g, OBJ_SUB_STATE, 0u);
        set_obj8(g, OBJ_STEP, 0u);
        set_obj8(g, 0x3Bu, 0u);
        set_obj8(g, 0x34u, 0u);
        player_enter_door(g);
    } else if (!g->z) {
        play_sound_centred(g, 0x21u);
        set_obj8(g, 0x37u, 0x3Cu);
        set_obj8(g, OBJ_WEAKNESS, 1u);
        set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xF1u);
    }
}

ROUTINE(volt_kurageil_body_act) {
    uint16_t second = g->y;
    draw_on_screen(g);
    uint8_t index = 0u;
    if (ram8(g, 0x1CD90u) != 0u) {
        index = second;
    } else {
        add_obj8(g, 0x39u, -1);
        if (obj8(g, 0x39u) == 0u) {
            set_obj8(g, 0x39u, 0x70u);
            volt_kurageil_pick_attack(g);
            if (g->z) {
                set_ram8(g, 0x1CD90u, 3u);
                return;
            }
            if ((uint8_t)g->a == 1u) {
                set_ram8(g, 0x1CD90u, 1u);
                volt_kurageil_check_player_on_left(g);
                if (g->z) {
                    set_ram8(g, 0x1CD90u, 2u);
                }
                return;
            }
            set_ram8(g, 0x1CD90u, 4u);
            volt_kurageil_check_player_on_left(g);
            if (g->z) {
                set_ram8(g, 0x1CD90u, 5u);
            }
            return;
        }
        volt_kurageil_follow_player_x(g);
        index = (uint8_t)g->y;
    }
    volt_kurageil_scroll_back_layer(g);
    g->y = index;
    step_anim(g);
}

ROUTINE(volt_kurageil_bottom_gun) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: volt_kurageil_bottom_gun_wait(g); break;
    case 2u: volt_kurageil_bottom_gun_open(g); break;
    case 4u: volt_kurageil_bottom_gun_fire(g); break;
    case 6u: volt_kurageil_bottom_gun_pause(g); break;
    case 8u: volt_kurageil_bottom_gun_close(g); break;
    default: break;
    }
    take_shot_hits(g);
    volt_kurageil_follow_body(g);
}

ROUTINE(volt_kurageil_bottom_gun_wait) {
    if (ram8(g, 0x1CD90u) == 3u) {
        set_obj8(g, OBJ_LAYER, 2u);
        set_obj8(g, OBJ_STEP, 2u);
        set_obj8(g, 0x3Au, 5u);
        start_anim(g, 4u);
        set_a8(g, 4u);
        volt_kurageil_draw_part_tiles(g);
    }
}

ROUTINE(volt_kurageil_bottom_gun_open) {
    if (obj8(g, OBJ_FRAME_FLAGS) != 0u) {
        start_anim(g, 5u);
        set_obj8(g, OBJ_STEP, 4u);
        set_obj8(g, 0x39u, 0x10u);
    }
    step_anim(g);
    draw_on_screen(g);
}

ROUTINE(volt_kurageil_bottom_gun_fire) {
    add_obj8(g, 0x39u, -1);
    if (obj8(g, 0x39u) == 0u) {
        volt_kurageil_spawn_homing_shot(g);
        play_sound_centred(g, 0x50u);
        set_obj8(g, 0x39u, 0x20u);
        add_obj8(g, 0x3Au, -1);
        if ((obj8(g, 0x3Au) & 0x80u) != 0u) {
            set_obj8(g, 0x39u, 0x50u);
            set_obj8(g, OBJ_STEP, 6u);
            draw_on_screen(g);
            return;
        }
    }
    draw_on_screen(g);
}

ROUTINE(volt_kurageil_bottom_gun_pause) {
    add_obj8(g, 0x39u, -1);
    if ((obj8(g, 0x39u) & 0x80u) != 0u) {
        start_anim(g, 8u);
        set_obj8(g, OBJ_STEP, 8u);
    }
    draw_on_screen(g);
}

ROUTINE(volt_kurageil_bottom_gun_close) {
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u) {
        start_anim(g, 3u);
        set_obj8(g, OBJ_LAYER, 0x0Cu);
        set_a8(g, 9u);
        volt_kurageil_draw_part_tiles(g);
        set_ram8(g, 0x1CD90u, 0u);
        set_obj8(g, OBJ_STEP, 0u);
    }
    step_anim(g);
    draw_on_screen(g);
}

ROUTINE(volt_kurageil_side_gun) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: volt_kurageil_side_gun_wait(g); break;
    case 2u: volt_kurageil_side_gun_fire(g); break;
    case 4u: volt_kurageil_side_gun_hold(g); break;
    case 6u: volt_kurageil_side_gun_pause(g); break;
    case 8u: volt_kurageil_side_gun_close(g); break;
    case 0x0Au: volt_kurageil_side_gun_sit_out(g); break;
    default: break;
    }
    volt_kurageil_follow_body(g);
}

ROUTINE(volt_kurageil_side_gun_wait) {
    if (ram8(g, 0x1CD90u) != 0u) {
        if (ram8(g, 0x1CD90u) != obj8(g, OBJ_PARAM)) {
            set_obj8(g, OBJ_STEP, 0x0Au);
            return;
        }
        start_anim(g, 1u);
        set_a8(g, obj8(g, OBJ_PARAM) - 1u);
        volt_kurageil_draw_part_tiles(g);
        set_obj8(g, OBJ_STEP, 2u);
        draw_on_screen(g);
    }
}

ROUTINE(volt_kurageil_side_gun_fire) {
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u) {
        direction_to_player(g);
        set_ram8(g, 0x1CD91u, (uint8_t)g->a);
        g->y = 0u;
        volt_kurageil_spawn_spiral_shot(g);
        g->y = 1u;
        volt_kurageil_spawn_spiral_shot(g);
        g->y = 2u;
        volt_kurageil_spawn_spiral_shot(g);
        set_obj8(g, 0x39u, 0x30u);
        play_sound_centred(g, 0x38u);
        start_anim(g, 2u);
        set_obj8(g, OBJ_STEP, 4u);
    }
    step_anim(g);
    draw_on_screen(g);
}

ROUTINE(volt_kurageil_side_gun_hold) {
    add_obj8(g, 0x39u, -1);
    if (obj8(g, 0x39u) == 0u) {
        set_obj8(g, 0x39u, 0x70u);
        set_obj8(g, OBJ_STEP, 6u);
    }
    draw_on_screen(g);
}

ROUTINE(volt_kurageil_side_gun_pause) {
    add_obj8(g, 0x39u, -1);
    if (obj8(g, 0x39u) == 0u) {
        start_anim(g, 7u);
        set_obj8(g, OBJ_STEP, 8u);
    }
    draw_on_screen(g);
}

ROUTINE(volt_kurageil_side_gun_close) {
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u) {
        start_anim(g, 0u);
        set_a8(g, obj8(g, OBJ_PARAM) + 4u);
        volt_kurageil_draw_part_tiles(g);
        set_obj8(g, OBJ_STEP, 0u);
        set_ram8(g, 0x1CD90u, 0u);
    }
    draw_on_screen(g);
    step_anim(g);
}

ROUTINE(volt_kurageil_side_gun_sit_out) {
    if (ram8(g, 0x1CD90u) == 0u) {
        set_obj8(g, OBJ_STEP, 0u);
    }
}

ROUTINE(volt_kurageil_hand) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: volt_kurageil_hand_wait(g); break;
    case 2u: volt_kurageil_hand_launch(g); break;
    case 4u: volt_kurageil_hand_wait_for_return(g); break;
    case 6u: volt_kurageil_hand_sit_out(g); break;
    default: break;
    }
    volt_kurageil_follow_body(g);
}

ROUTINE(volt_kurageil_hand_wait) {
    if (ram8(g, 0x1CD90u) != 0u) {
        if (ram8(g, 0x1CD90u) != obj8(g, OBJ_PARAM)) {
            set_obj8(g, OBJ_STEP, 6u);
            return;
        }
        start_anim(g, 0u);
        set_a8(g, obj8(g, OBJ_PARAM) - 2u);
        volt_kurageil_draw_part_tiles(g);
        set_obj8(g, OBJ_STEP, 2u);
        draw_on_screen(g);
    }
}

ROUTINE(volt_kurageil_hand_launch) {
    if (obj8(g, OBJ_FRAME_FLAGS) != 0u) {
        if (obj8(g, OBJ_FRAME_FLAGS) != 1u) {
            set_obj8(g, OBJ_STEP, 4u);
            draw_on_screen(g);
            return;
        }
        volt_kurageil_spawn_flying_hand(g);
    }
    step_anim(g);
    draw_on_screen(g);
}

ROUTINE(volt_kurageil_hand_wait_for_return) {
    if (ram8(g, 0x1CD96u) != 0u) {
        set_a8(g, obj8(g, OBJ_PARAM) + 3u);
        volt_kurageil_draw_part_tiles(g);
        set_ram8(g, 0x1CD90u, 0u);
        set_obj8(g, OBJ_STEP, 0u);
    }
    draw_on_screen(g);
}

ROUTINE(volt_kurageil_hand_sit_out) {
    if (ram8(g, 0x1CD90u) == 0u) {
        set_obj8(g, OBJ_STEP, 0u);
    }
}

ROUTINE(volt_kurageil_defeat) {
    volt_kurageil_scroll_back_layer(g);
    switch (obj8(g, 0x3Bu)) {
    case 0u: volt_kurageil_defeat_begin(g); break;
    case 2u: volt_kurageil_defeat_explode(g); break;
    case 4u: volt_kurageil_defeat_end(g); break;
    default: break;
    }
}

ROUTINE(volt_kurageil_defeat_begin) {
    set_ram8(g, WRAM_FIXED_RED, 0u);
    set_ram8(g, WRAM_FIXED_GREEN, 0u);
    set_ram8(g, WRAM_FIXED_BLUE, 0u);
    set_obj8(g, OBJ_PARAM, 0u);
    set_obj8(g, 0x3Bu, 2u);
    set_ram8(g, WRAM_BOSS_OBJECT, 0u);
    set_ram8(g, WRAM_BOSS_OBJECT + 1u, 0u);
    set_obj8(g, 0x39u, 0x1Eu);
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | obj8(g, 0x38u));
    set_ram8(g, WRAM_MAIN_LAYERS, ram8(g, WRAM_MAIN_LAYERS) ^ 2u);
    set_ram8(g, WRAM_SUB_LAYERS, ram8(g, WRAM_SUB_LAYERS) ^ 2u);
    draw_on_screen(g);
}

ROUTINE(volt_kurageil_defeat_explode) {
    uint8_t index = 0u;
    if (obj8(g, 0x39u) == 0u) {
        boss_explode(g);
        if ((obj8(g, 0x34u) & 0x80u) != 0u) {
            set_obj8(g, 0x3Bu, 4u);
            return;
        }
        if (obj8(g, 0x34u) == 1u) {
            set_ram8(g, WRAM_MAIN_LAYERS, ram8(g, WRAM_MAIN_LAYERS) & 0xFDu);
            set_ram8(g, WRAM_SUB_LAYERS, ram8(g, WRAM_SUB_LAYERS) & 0xFDu);
            return;
        }
        index = (uint8_t)g->y;
    } else {
        add_obj8(g, 0x39u, -1);
        index = (uint8_t)g->y;
    }
    set_ram8(g, WRAM_MAIN_LAYERS, ram8(g, WRAM_MAIN_LAYERS) ^ 2u);
    set_ram8(g, WRAM_SUB_LAYERS, ram8(g, WRAM_SUB_LAYERS) ^ 2u);
    draw_on_screen(g);
    g->y = index;
}

ROUTINE(volt_kurageil_defeat_end) {
    if (obj8(g, OBJ_PARAM) == 0u) {
        add_ram8(g, WRAM_STAGE_END, 1);
        set_ram8(g, WRAM_FINAL_STAGE, 2u);
    }
    remove_object(g);
}

ROUTINE(volt_kurageil_spawn_gun) {
    uint16_t second = g->y;
    find_enemy_slot(g);
    if (g->z) {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x4Au);
        set_near8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
        set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
        set_near8(g, g->x + OBJ_PARAM, second);
        set_near8(g, g->x + OBJ_SUB_STATE, (near8(g, g->x + OBJ_PARAM) + 2u) << 1);
        set_near16(g, g->x + 0x3Eu, g->dp);
    }
}

ROUTINE(volt_kurageil_spawn_hand) {
    uint16_t second = g->y;
    find_enemy_slot(g);
    if (g->z) {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x4Au);
        set_near8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
        set_near8(g, g->x + OBJ_SPRITE_SET, 0xA1u);
        set_near8(g, g->x + OBJ_PARAM, second);
        set_near8(g, g->x + OBJ_SUB_STATE, (near8(g, g->x + OBJ_PARAM) + 2u) << 1);
        set_near16(g, g->x + 0x3Eu, g->dp);
    }
}

ROUTINE(volt_kurageil_pick_attack) {
    if (((uint16_t)(ram16(g, WRAM_PLAYER_Y) - obj16(g, OBJ_Y)) & 0x8000u) != 0u) {
        set_a8(g, 1u);
        g->z = false;
        return;
    }
    uint16_t value = 0u;
    if (((uint16_t)(ram16(g, WRAM_PLAYER_X) - obj16(g, OBJ_X)) & 0x8000u) == 0u) {
        value = ram16(g, WRAM_PLAYER_X) - obj16(g, OBJ_X);
    } else {
        value = 0u - (ram16(g, WRAM_PLAYER_X) - obj16(g, OBJ_X));
    }
    if ((int16_t)(value - 0x0040u) < 0) {
        set_a8(g, 0u);
        g->z = true;
        return;
    }
    set_a8(g, 2u);
    g->z = false;
}

ROUTINE(volt_kurageil_spawn_homing_shot) {
    find_enemy_shot_slot(g);
    if (g->z) {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x1Au);
        set_near8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
        set_near8(g, g->x + OBJ_SPRITE_SET, 0xA2u);
        set_near8(g, g->x + OBJ_ATTR, obj8(g, 0x38u));
        set_near8(g, g->x + OBJ_PARAM, 0u);
        set_near8(g, g->x + 0x3Au, obj8(g, 0x3Au));
        set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X));
        set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y));
        set_near16(g, g->x + 0x3Eu, g->dp);
    }
}

ROUTINE(volt_kurageil_spawn_spiral_shot) {
    uint16_t second = g->y;
    find_enemy_shot_slot(g);
    uint8_t value = 0u;
    uint8_t value_2 = 0u;
    if (!g->z) {
        value = high_byte(g->a);
        value_2 = (uint8_t)g->a;
    } else {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x1Au);
        set_near8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
        set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
        set_near8(g, g->x + OBJ_ATTR, obj8(g, 0x38u));
        set_near8(g, g->x + OBJ_PARAM, 2u);
        uint16_t index = 0u;
        if ((obj8(g, OBJ_ATTR) & 0x40u) != 0u) {
            index = second;
        } else {
            index = (high_byte(g->a) << 8) | (uint8_t)(second + 3u);
        }
        set_near8(g, g->x + 0x34u, rom8(g, VOLT_KURAGEIL_SPAWN_SPIRAL_SHOT_DATA_3 + index));
        uint8_t value_5 = second << 2;
        uint16_t index_2 = 0u;
        if ((obj8(g, OBJ_ATTR) & 0x40u) != 0u) {
            index_2 = (high_byte(g->a) << 8) | value_5;
        } else {
            uint8_t value_4 = value_5 + 0x0Cu;
            uint16_t value_3 = (high_byte(g->a) << 8) | value_4;
            index_2 = value_3;
        }
        set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X) + rom16(g, VOLT_KURAGEIL_SPAWN_SPIRAL_SHOT_DATA + index_2));
        set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y) + rom16(g, VOLT_KURAGEIL_SPAWN_SPIRAL_SHOT_DATA_2 + index_2));
        set_near16(g, g->x + 0x3Eu, g->dp);
        value = high_byte(g->dp);
        value_2 = (uint8_t)g->dp;
    }
    g->a = (value << 8) | value_2;
}

ROUTINE(volt_kurageil_spawn_flying_hand) {
    find_enemy_shot_slot(g);
    if (g->z) {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x1Au);
        set_near8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
        set_near8(g, g->x + OBJ_SPRITE_SET, 0xA1u);
        set_near8(g, g->x + OBJ_PARAM, 4u);
        set_near8(g, g->x + OBJ_ATTR, (obj8(g, OBJ_ATTR) | obj8(g, 0x38u)) ^ 0x40u);
        uint16_t index = 0u;
        if (obj8(g, OBJ_PARAM) != 5u) {
            index = 0u;
        } else {
            index = 4u;
        }
        set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X) + rom16(g, VOLT_KURAGEIL_SPAWN_FLYING_HAND_DATA + (uint8_t)index));
        set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y) - 0x0010u);
        set_near16(g, g->x + 0x3Eu, g->dp);
        set_ram8(g, 0x1CD96u, 0u);
    }
}

ROUTINE(volt_kurageil_check_player_on_left) {
    if (((uint16_t)(ram16(g, WRAM_PLAYER_X) - obj16(g, OBJ_X)) & 0x8000u) == 0u) {
        g->z = true;
        return;
    }
    g->z = false;
}

ROUTINE(volt_kurageil_scroll_back_layer) {
    set_ram16(g, WRAM_BACK_LAYER_X, (0u - (obj16(g, OBJ_X) - ram16(g, WRAM_CAMERA_X))) + 0x0080u);
    set_ram16(g, WRAM_BACK_LAYER_Y, (0u - (obj16(g, OBJ_Y) - ram16(g, WRAM_CAMERA_Y))) + 0x006Bu);
}

ROUTINE(volt_kurageil_follow_player_x) {
    direction_to_player(g);
    if (((uint8_t)g->a & 0x0Fu) == 0u) {
        set_ram8(g, 0x1CD92u, obj8(g, OBJ_X));
    } else {
        if (((uint8_t)g->a & 0x10u) != 0u) {
            add_obj16(g, OBJ_X, -1);
            if ((int16_t)(obj16(g, OBJ_X) - 0x11A0u) < 0) {
                set_obj16(g, OBJ_X, 0x11A0u);
            }
        } else {
            add_obj16(g, OBJ_X, 1);
            if ((int16_t)(obj16(g, OBJ_X) - 0x1270u) >= 0) {
                set_obj16(g, OBJ_X, 0x1270u);
            }
        }
        set_ram16(g, 0x1CD92u, obj16(g, OBJ_X));
    }
}

ROUTINE(volt_kurageil_follow_body) {
    set_obj16(g, OBJ_X, ram16(g, 0x1CD92u) + rom16(g, VOLT_KURAGEIL_FOLLOW_BODY_DATA + (uint8_t)(obj8(g, OBJ_PARAM) << 2)));
    set_obj16(g, OBJ_Y, ram16(g, 0x1CD94u) + rom16(g, VOLT_KURAGEIL_FOLLOW_BODY_DATA_2 + (uint8_t)(obj8(g, OBJ_PARAM) << 2)));
    g->y = (uint8_t)(obj8(g, OBJ_PARAM) << 2);
    g->c = (uint32_t)ram16(g, 0x1CD94u) + rom16(g, VOLT_KURAGEIL_FOLLOW_BODY_DATA_2 + (uint8_t)(obj8(g, OBJ_PARAM) << 2)) > 0xFFFFu;
}

ROUTINE(volt_kurageil_draw_part_tiles) {
    uint16_t own_page = g->dp;
    set_ram8(g, 0u, (uint8_t)g->a);
    g->dp = 0u;
    set_ram16(g, 0x10u, rom16(g, VOLT_KURAGEIL_DRAW_PART_TILES_DATA + (uint8_t)((uint8_t)g->a << 1)));
    uint8_t index = ram8(g, WRAM_TILEMAP_QUEUE_SIZE);
    uint8_t index_2 = 0u;
    while (mem8(g, 0x060000u + (uint32_t)ram16(g, 0x10u) + index_2) != 0u) {
        set_ram8(g, 0u, mem8(g, 0x060000u + (uint32_t)ram16(g, 0x10u) + index_2));
        set_ram8(g, WRAM_TILEMAP_QUEUE + 3u + index, ram8(g, 0u));
        set_ram8(g, WRAM_TILEMAP_QUEUE + index, 0x80u);
        set_ram16(g, WRAM_TILEMAP_QUEUE + (uint8_t)(index + 1u), mem16(g, 0x060000u + (uint32_t)ram16(g, 0x10u) + (uint8_t)(index_2 + 1u)));
        uint8_t index_3 = index + 4u;
        uint8_t index_4 = index_2 + 3u;
        do {
            set_ram8(g, WRAM_TILEMAP_QUEUE + index_3, mem8(g, 0x060000u + (uint32_t)ram16(g, 0x10u) + index_4));
            add_ram8(g, 0u, -1);
            index_3 = index_3 + 1u;
            index_4 = index_4 + 1u;
        } while (ram8(g, 0u) != 0u);
        index = index_3;
        index_2 = index_4;
    }
    set_ram8(g, WRAM_TILEMAP_QUEUE_SIZE, index);
    g->dp = own_page;
    g->y = index_2;
}

ROUTINE(volt_kurageil_fade_palettes) {
    set_ram16(g, 8u, 0x0080u);
    g->x = 0u;
    step_palette_to_target(g);
    if (!g->c) {
        set_obj8(g, 0x3Bu, obj8(g, 0x3Bu) | 1u);
    }
    g->y = (uint8_t)g->y;
}

ROUTINE(volt_kurageil_draw_part_closed) {
    set_a8(g, rom8(g, VOLT_KURAGEIL_DRAW_PART_CLOSED_DATA + obj8(g, OBJ_PARAM)));
    volt_kurageil_draw_part_tiles(g);
}

ROUTINE(volt_kurageil_blink) {
    if (obj8(g, 0x37u) == 0u) {
        set_ram8(g, WRAM_MAIN_LAYERS, ram8(g, WRAM_MAIN_LAYERS) | 2u);
        set_ram8(g, WRAM_SUB_LAYERS, ram8(g, WRAM_SUB_LAYERS) | 2u);
        return;
    }
    set_ram8(g, WRAM_MAIN_LAYERS, ram8(g, WRAM_MAIN_LAYERS) ^ 2u);
    set_ram8(g, WRAM_SUB_LAYERS, ram8(g, WRAM_SUB_LAYERS) ^ 2u);
}
