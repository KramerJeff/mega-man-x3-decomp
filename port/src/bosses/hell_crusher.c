#include "helpers.h"

ROUTINE(update_hell_crusher) {
    g->y = (uint8_t)g->y;
    switch (obj8(g, OBJ_STATE)) {
    case 0u: hell_crusher_start(g); break;
    case 2u: hell_crusher_run(g); break;
    case 4u: hell_crusher_defeat(g); break;
    case 6u: hell_crusher_ignore_catch(g); break;
    case 8u: hell_crusher_resume(g); break;
    case 0x0Au: hell_crusher_stunned(g); break;
    default: break;
    }
}

ROUTINE(hell_crusher_start) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: hell_crusher_start_load(g); break;
    case 2u: hell_crusher_start_make_parts(g); break;
    case 4u: hell_crusher_start_break_wall(g); break;
    case 6u: hell_crusher_start_drive_in(g); break;
    case 8u: hell_crusher_start_arm(g); break;
    case 0x0Au: hell_crusher_start_tracks(g); break;
    default: break;
    }
}

ROUTINE(hell_crusher_start_load) {
    if (ram8(g, WRAM_SECTION_DATA) == 0x0Au) {
        set_obj8(g, OBJ_SUB_STATE, 2u);
        player_enter_door(g);
        set_ram8(g, 0x1CD91u, 0u);
        set_ram16(g, 0x1CD92u, ram16(g, WRAM_CAMERA_TARGET_MIN_X));
        set_ram16(g, 0x1CD94u, ram16(g, WRAM_CAMERA_TARGET_MAX_X));
        set_ram16(g, WRAM_CAMERA_TARGET_MAX_X, ram16(g, WRAM_CAMERA_X));
        set_ram8(g, 0x1CD90u, ram8(g, WRAM_SECTION_DATA));
        set_ram8(g, WRAM_SECTION_DATA, 9u);
        start_load_section_sprites_long(g);
    }
}

ROUTINE(hell_crusher_start_make_parts) {
    uint8_t index = 0u;
    if (ram8(g, WRAM_GAME_SUB_STEP + 6u) != 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj16(g, OBJ_X, ram16(g, WRAM_CAMERA_X) + 0x0180u);
        set_obj16(g, OBJ_Y, ram16(g, WRAM_CAMERA_Y) + 0x0090u);
        set_obj16(g, OBJ_HITBOX, (uint16_t)HELL_CRUSHER_START_MAKE_PARTS_DATA);
        set_obj16(g, 0x3Eu, g->dp);
        set_ram16(g, 0x1CDC0u, 0u);
        set_ram16(g, 0x1CDC2u, 0u);
        init_object(g);
        set_obj8(g, OBJ_STATE, 0u);
        set_obj8(g, OBJ_SUB_STATE, 4u);
        set_obj8(g, 0x35u, 5u);
        set_obj8(g, OBJ_LAYER, 8u);
        set_obj8(g, 0x37u, 0u);
        set_obj8(g, 0x39u, 0x0Au);
        g->y = 8u;
        hell_crusher_spawn_part(g);
        g->y = 0x000Au;
        hell_crusher_spawn_part(g);
        index = 0x0Au;
    }
    g->y = index;
}

ROUTINE(hell_crusher_start_break_wall) {
    add_obj8(g, 0x39u, -1);
    uint8_t index_2 = 0u;
    if (obj8(g, 0x39u) != 0u) {
        index_2 = (uint8_t)g->y;
    } else {
        hell_crusher_spawn_wall_blasts(g);
        set_a8(g, 0x20u);
        start_shake_x(g);
        uint8_t index = 6u;
        do {
            hell_crusher_spawn_wall_rubble(g);
            index = index - 1u;
        } while ((index & 0x80u) == 0u);
        set_a8(g, obj8(g, 0x35u));
        hell_crusher_clear_wall_blocks(g);
        add_obj8(g, 0x35u, -1);
        if ((obj8(g, 0x35u) & 0x80u) != 0u) {
            set_obj8(g, 0x38u, obj8(g, OBJ_ATTR));
            set_ram8(g, WRAM_SCENE_VARS + 4u, obj8(g, OBJ_WEAKNESS));
            set_obj8(g, OBJ_SUB_STATE, 6u);
            set_obj8(g, OBJ_STATE, 0u);
            set_obj8(g, 0x35u, 0u);
            set_obj16(g, OBJ_X_SPEED, 0xFDC0u);
            set_obj16(g, OBJ_Y_SPEED, 0u);
            g->a = 0xFD04u;
            set_anim(g);
            draw_on_screen(g);
            return;
        }
        set_obj8(g, 0x39u, 0x0Au);
        index_2 = (uint8_t)g->y;
    }
    g->y = index_2;
}

ROUTINE(hell_crusher_start_drive_in) {
    draw_on_screen(g);
    move_object_x(g);
    step_anim(g);
    hell_crusher_animate_tracks(g);
    hell_crusher_check_arrived(g);
    if (g->z) {
        set_obj8(g, OBJ_STATE, 2u);
        set_obj8(g, OBJ_SUB_STATE, 0u);
        set_obj8(g, OBJ_STEP, 0u);
        set_obj8(g, 0x35u, 0u);
        set_obj8(g, 0x3Cu, 0u);
        set_obj8(g, 0x39u, 0x3Cu);
        player_end_scene_wait(g);
    }
}

ROUTINE(hell_crusher_start_arm) {
    init_object(g);
    set_obj8(g, OBJ_INVULNERABLE, 1u);
    set_obj8(g, OBJ_ATTR, 0x39u);
    set_obj8(g, 0x38u, 0x39u);
    set_obj8(g, OBJ_LAYER, 2u);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 2u);
    set_obj8(g, OBJ_STEP, 0u);
    set_obj8(g, 0x35u, 0u);
    set_obj8(g, 0x34u, 1u);
    start_anim(g, 9u);
    set_obj16(g, OBJ_X, near16(g, obj16(g, 0x3Eu) + OBJ_X) + rom16(g, HELL_CRUSHER_START_ARM_DATA + 0u));
    set_obj16(g, OBJ_Y, near16(g, obj16(g, 0x3Eu) + OBJ_Y) + rom16(g, HELL_CRUSHER_START_ARM_DATA_2 + 0u));
    g->y = 0u;
}

ROUTINE(hell_crusher_start_tracks) {
    init_object(g);
    set_obj8(g, OBJ_LAYER, 0x0Cu);
    set_obj8(g, OBJ_WEAKNESS, 0x0Du);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 4u);
    set_obj8(g, OBJ_STEP, 0u);
    set_obj8(g, 0x35u, 0u);
    set_obj16(g, OBJ_X, near16(g, obj16(g, 0x3Eu) + OBJ_X) + rom16(g, HELL_CRUSHER_START_ARM_DATA + 4u));
    set_obj16(g, OBJ_LAST_X, obj16(g, OBJ_X));
    set_obj16(g, OBJ_Y, near16(g, obj16(g, 0x3Eu) + OBJ_Y) + rom16(g, HELL_CRUSHER_START_ARM_DATA_2 + 4u));
    set_obj16(g, OBJ_LAST_Y, obj16(g, OBJ_Y));
    set_ram16(g, WRAM_BACK_LAYER_Y, obj16(g, OBJ_Y));
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_X, 0xFA00u);
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_Y, 0xFE80u);
    set_ram8(g, WRAM_MAIN_LAYERS, 0x13u);
    set_obj8(g, 0x36u, 0u);
    g->y = 4u;
}

ROUTINE(hell_crusher_ignore_catch) {
    set_obj8(g, OBJ_STATE, 2u);
    hell_crusher_run(g);
}

ROUTINE(hell_crusher_resume) {
    set_obj8(g, OBJ_STATE, 2u);
    hell_crusher_run(g);
}

ROUTINE(hell_crusher_stunned) {
    run_enemy_stun(g);
    if (obj8(g, OBJ_PARAM) != 0u) {
        hell_crusher_run(g);
        return;
    }
    if (obj8(g, OBJ_STATE) != 4u) {
        hell_crusher_run(g);
        return;
    }
    set_obj8(g, OBJ_HEALTH, 0u);
    set_ram8(g, WRAM_WEAPON_SWITCH_OFF, 0x7Fu);
    set_ram8(g, WRAM_PAUSE_OFF, 0x7Fu);
    set_obj8(g, OBJ_STATE, 4u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
    set_obj8(g, 0x35u, 0u);
    set_obj8(g, 0x3Bu, 0u);
    set_obj8(g, 0x34u, 0u);
}

ROUTINE(hell_crusher_run) {
    draw_on_screen(g);
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | obj8(g, 0x38u));
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: hell_crusher_body(g); break;
    case 2u: hell_crusher_arm(g); break;
    case 4u: hell_crusher_tracks(g); break;
    default: break;
    }
}

ROUTINE(hell_crusher_body) {
    set_ram8(g, WRAM_CAMERA_TARGET_MAX_X, 0u);
    set_ram8(g, WRAM_CAMERA_TARGET_MAX_X + 1u, 0x10u);
    blink_boss_after_hit(g);
    end_if_player_dead(g);
    switch (obj8(g, OBJ_STEP)) {
    case 0u: hell_crusher_body_choose(g); break;
    case 2u: hell_crusher_body_patrol(g); break;
    case 4u: hell_crusher_body_ram(g); break;
    case 6u: hell_crusher_body_wait_for_arm(g); break;
    case 8u: hell_crusher_body_hang(g); break;
    case 0x0Au: hell_crusher_body_back_away(g); break;
    default: break;
    }
    take_shot_hits(g);
    if (g->n) {
        set_ram8(g, WRAM_WEAPON_SWITCH_OFF, 0x7Fu);
        set_ram8(g, WRAM_PAUSE_OFF, 0x7Fu);
        set_obj8(g, OBJ_STATE, 4u);
        set_obj8(g, OBJ_SUB_STATE, 0u);
        set_obj8(g, OBJ_STEP, 0u);
        set_obj8(g, 0x35u, 0u);
        set_obj8(g, 0x3Bu, 0u);
        set_obj8(g, 0x34u, 0u);
        return;
    }
    if (g->z) {
        hurt_player_on_touch(g);
        hell_crusher_shake_holds_player(g);
        hell_crusher_match_drill_palette(g);
        return;
    }
    play_sound_here(g, 0x21u);
    set_obj8(g, 0x37u, 0x60u);
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xF1u);
    hell_crusher_match_drill_palette(g);
}

ROUTINE(hell_crusher_body_choose) {
    add_obj8(g, 0x39u, -1);
    uint8_t index = 0u;
    if (obj8(g, 0x39u) != 0u) {
        index = (uint8_t)g->y;
    } else {
        hell_crusher_pick_attack(g);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(hell_crusher_body_patrol) {
    add_obj8(g, 0x39u, -1);
    if (obj8(g, 0x39u) == 0u) {
        set_obj8(g, OBJ_STEP, 0u);
        set_obj8(g, 0x39u, 0x3Cu);
        return;
    }
    move_object_x(g);
    collide_terrain(g);
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 2u) == 0u) {
        hell_crusher_check_right_edge(g);
        if (g->z) {
            step_anim(g);
            return;
        }
    }
    set_obj16(g, OBJ_X_SPEED, 0u - obj16(g, OBJ_X_SPEED));
}

ROUTINE(hell_crusher_body_ram) {
    switch (obj8(g, 0x35u)) {
    case 0u: hell_crusher_body_ram_wall(g); break;
    case 2u: hell_crusher_body_ram_return(g); break;
    default: break;
    }
    step_anim(g);
}

ROUTINE(hell_crusher_body_ram_wall) {
    move_object_x(g);
    collide_terrain(g);
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 2u) == 0u) {
        return;
    }
    set_a8(g, 0x3Cu);
    start_shake_x(g);
    set_obj16(g, OBJ_X_SPEED, 0x0100u);
    set_obj8(g, 0x35u, 2u);
}

ROUTINE(hell_crusher_body_ram_return) {
    uint16_t second = g->y;
    move_object_x(g);
    hell_crusher_check_back_in_place(g);
    uint8_t index = 0u;
    if (!g->z) {
        index = second;
    } else {
        set_obj8(g, OBJ_STEP, 0u);
        set_obj8(g, 0x35u, 0u);
        start_anim(g, 0u);
        set_obj8(g, 0x39u, 0x3Cu);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(hell_crusher_body_wait_for_arm) {
    if (ram8(g, 0x1CD91u) == 0u) {
        set_obj8(g, OBJ_STEP, 0u);
        set_obj8(g, 0x39u, 1u);
    }
}

ROUTINE(hell_crusher_body_hang) {
    switch (obj8(g, 0x35u)) {
    case 0u: hell_crusher_body_hang_fire_drill(g); break;
    case 2u: hell_crusher_body_hang_wait_for_drill(g); break;
    case 4u: hell_crusher_body_hang_rise(g); break;
    case 6u: hell_crusher_body_hang_wait_for_tracks(g); break;
    case 8u: hell_crusher_body_hang_lower(g); break;
    case 0x0Au: hell_crusher_body_hang_wait_drill_back(g); break;
    case 0x0Cu: hell_crusher_body_hang_end(g); break;
    default: break;
    }
}

ROUTINE(hell_crusher_body_hang_fire_drill) {
    uint8_t index = 0u;
    if (obj8(g, OBJ_FRAME_FLAGS) == 0u) {
        index = (uint8_t)g->y;
    } else if (obj8(g, OBJ_FRAME_FLAGS) != 1u) {
        set_obj8(g, 0x35u, 2u);
        start_anim(g, 2u);
        index = (uint8_t)g->y;
    } else {
        play_sound_centred(g, 0x34u);
        g->y = 1u;
        hell_crusher_spawn_drill(g);
        index = (uint8_t)g->y;
    }
    g->y = index;
    step_anim(g);
}

ROUTINE(hell_crusher_body_hang_wait_for_drill) {
    if (ram8(g, 0x1CD91u) == 2u) {
        set_obj16(g, OBJ_Y_SPEED, 0x0130u);
        set_obj8(g, 0x35u, 4u);
    }
}

ROUTINE(hell_crusher_body_hang_rise) {
    move_object_y(g);
    if ((int16_t)((obj16(g, OBJ_Y) - ram16(g, WRAM_CAMERA_Y)) - 0x0050u) >= 0) {
        hell_crusher_put_chain_behind(g);
        return;
    }
    set_obj16(g, OBJ_Y, ram16(g, WRAM_CAMERA_Y) + 0x0050u);
    set_ram8(g, 0x1CD91u, 3u);
    set_obj8(g, 0x35u, 6u);
}

ROUTINE(hell_crusher_body_hang_wait_for_tracks) {
    if (ram8(g, 0x1CD91u) == 5u) {
        set_obj16(g, OBJ_Y_SPEED, 0u - obj16(g, OBJ_Y_SPEED));
        set_obj8(g, 0x35u, 8u);
    }
}

ROUTINE(hell_crusher_body_hang_lower) {
    move_object_y(g);
    if ((int16_t)((obj16(g, OBJ_Y) - ram16(g, WRAM_CAMERA_Y)) - 0x0090u) < 0) {
        hell_crusher_restore_chain_layer(g);
        return;
    }
    set_obj16(g, OBJ_Y, ram16(g, WRAM_CAMERA_Y) + 0x0090u);
    play_sound_centred(g, 0x32u);
    set_obj8(g, 0x35u, 0x0Au);
}

ROUTINE(hell_crusher_body_hang_wait_drill_back) {
    uint8_t index = 0u;
    if (ram8(g, 0x1CD91u) != 4u) {
        index = (uint8_t)g->y;
    } else {
        play_sound_centred(g, 0x32u);
        start_anim(g, 3u);
        set_obj8(g, 0x35u, 0x0Cu);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(hell_crusher_body_hang_end) {
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        start_anim(g, 0u);
        set_obj8(g, 0x39u, 1u);
        set_obj8(g, OBJ_STEP, 0u);
        set_obj8(g, 0x35u, 0u);
        index = (uint8_t)g->y;
    }
    g->y = index;
    step_anim(g);
}

ROUTINE(hell_crusher_body_back_away) {
    uint16_t second_2 = g->y;
    move_object_x(g);
    hell_crusher_stop_at_right_end(g);
    uint8_t index = 0u;
    if (!g->z) {
        index = second_2;
    } else {
        set_obj16(g, OBJ_X_SPEED, 0u);
        start_anim(g, 1u);
        uint16_t second = g->y;
        play_sound_centred(g, 0x30u);
        set_obj8(g, OBJ_STEP, 8u);
        set_obj8(g, 0x35u, 0u);
        index = second;
    }
    g->y = index;
}

ROUTINE(hell_crusher_arm) {
    uint16_t second = g->y;
    if (near8(g, obj16(g, 0x3Eu)) == 0u || (near8(g, obj16(g, 0x3Eu) + 0x3Bu) == 2u && near8(g, obj16(g, 0x3Eu) + OBJ_STEP) == 4u)) {
        remove_object(g);
        g->y = (uint8_t)second;
        return;
    }
    set_obj8(g, OBJ_ATTR, near8(g, obj16(g, 0x3Eu) + OBJ_ATTR) | 0x30u);
    g->y = (uint8_t)g->y;
    switch (obj8(g, OBJ_STEP)) {
    case 0u: hell_crusher_arm_follow(g); break;
    case 2u: hell_crusher_arm_attack(g); break;
    default: break;
    }
}

ROUTINE(hell_crusher_arm_follow) {
    if (ram8(g, 0x1CD91u) == 1u || ram8(g, 0x1CD91u) == 3u) {
        start_anim(g, 6u);
        play_sound_centred(g, 0x30u);
        set_obj8(g, OBJ_STEP, 2u);
        return;
    }
    g->y = 0u;
    hell_crusher_follow_body_x(g);
    g->y = 0u;
    hell_crusher_follow_body_y(g);
    hell_crusher_match_arm_anim(g);
    step_anim(g);
}

ROUTINE(hell_crusher_arm_attack) {
    switch (obj8(g, 0x35u)) {
    case 0u: hell_crusher_arm_fire_drill(g); break;
    case 2u: hell_crusher_arm_wait_for_drill(g); break;
    case 4u: hell_crusher_arm_end(g); break;
    default: break;
    }
    step_anim(g);
}

ROUTINE(hell_crusher_arm_fire_drill) {
    uint8_t index = 0u;
    if (obj8(g, OBJ_FRAME_FLAGS) == 0u) {
        index = (uint8_t)g->y;
    } else {
        if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
            g->y = 0u;
            hell_crusher_spawn_drill(g);
            play_sound_centred(g, 0x34u);
            return;
        }
        set_obj8(g, 0x35u, 2u);
        start_anim(g, 7u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(hell_crusher_arm_wait_for_drill) {
    uint8_t index = 0u;
    if (ram8(g, 0x1CD91u) != 2u) {
        index = (uint8_t)g->y;
    } else {
        play_sound_centred(g, 0x32u);
        set_obj8(g, 0x35u, 4u);
        start_anim(g, 8u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(hell_crusher_arm_end) {
    uint8_t index = 0u;
    if (obj8(g, OBJ_FRAME_FLAGS) == 0u) {
        index = (uint8_t)g->y;
    } else {
        start_anim(g, 5u);
        if (ram8(g, 0x1CD91u) != 5u) {
            index = (uint8_t)g->y;
        } else {
            set_ram8(g, 0x1CD91u, 0u);
            set_obj8(g, OBJ_STEP, 0u);
            set_obj8(g, 0x35u, 0u);
            index = (uint8_t)g->y;
        }
    }
    g->y = index;
}

ROUTINE(hell_crusher_tracks) {
    uint16_t second = g->y;
    uint16_t index = 0u;
    if (near8(g, obj16(g, 0x3Eu)) != 0u) {
        if (near8(g, obj16(g, 0x3Eu) + OBJ_STATE) == 4u) {
            if (near8(g, obj16(g, 0x3Eu) + 0x3Bu) != 2u) {
                index = second;
            } else if (near8(g, obj16(g, 0x3Eu) + OBJ_STEP) != 4u) {
                index = second;
            } else {
                remove_object(g);
                index = (uint8_t)second;
            }
            g->y = (uint8_t)index;
            return;
        }
        set_obj8(g, OBJ_CONTACT, 0x80u);
        set_a8(g, 0x80u);
        g->y = (uint8_t)g->y;
        push_player_out(g);
        switch (obj8(g, OBJ_STEP)) {
        case 0u: hell_crusher_tracks_follow(g); break;
        case 2u: hell_crusher_tracks_wait(g); break;
        case 4u: hell_crusher_tracks_ram_wall(g); break;
        case 6u: hell_crusher_tracks_rest_at_wall(g); break;
        case 8u: hell_crusher_tracks_back_away(g); break;
        case 0x0Au: hell_crusher_tracks_return(g); break;
        default: break;
        }
        hell_crusher_scroll_back_layer(g);
        if ((obj8(g, OBJ_CONTACT) & 1u) != 0u) {
            carry_player(g);
        }
        set_obj16(g, OBJ_HITBOX, (uint16_t)HELL_CRUSHER_TRACKS_DATA);
        hurt_player_on_touch(g);
        take_shot_hits(g);
        set_obj16(g, OBJ_HITBOX, (uint16_t)HELL_CRUSHER_TRACKS_DATA_3);
        hurt_player_on_touch(g);
        take_shot_hits(g);
        set_obj16(g, OBJ_HITBOX, (uint16_t)HELL_CRUSHER_TRACKS_DATA_2);
        hell_crusher_animate_tracks(g);
        return;
    }
    remove_object(g);
    index = (uint8_t)second;
    g->y = (uint8_t)index;
}

ROUTINE(hell_crusher_tracks_follow) {
    g->y = 4u;
    hell_crusher_follow_body_x(g);
    if (ram8(g, 0x1CD91u) != 3u) {
        if (ram8(g, 0x1CD91u) == 2u) {
            set_ram8(g, 0x1CD91u, 5u);
        }
    } else {
        set_obj8(g, OBJ_STEP, 2u);
        set_obj8(g, 0x39u, 0x60u);
    }
}

ROUTINE(hell_crusher_tracks_wait) {
    add_obj8(g, 0x39u, -1);
    if (obj8(g, 0x39u) == 0u) {
        set_obj16(g, OBJ_X_SPEED, 0xFD00u);
        set_obj8(g, OBJ_STEP, 4u);
    }
}

ROUTINE(hell_crusher_tracks_ram_wall) {
    move_object_x(g);
    collide_terrain(g);
    uint8_t index = 0u;
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 2u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, 0x39u, 0x78u);
        set_a8(g, 0x3Cu);
        start_shake_x(g);
        set_obj8(g, OBJ_STEP, 6u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(hell_crusher_tracks_rest_at_wall) {
    add_obj8(g, 0x39u, -1);
    if (obj8(g, 0x39u) == 0u) {
        set_obj16(g, OBJ_X_SPEED, 0u - obj16(g, OBJ_X_SPEED));
        set_obj8(g, OBJ_STEP, 8u);
    }
}

ROUTINE(hell_crusher_tracks_back_away) {
    move_object_x(g);
    hell_crusher_stop_at_right_end(g);
    if (g->z) {
        set_obj16(g, OBJ_X_SPEED, 0xFE80u);
        set_obj8(g, OBJ_STEP, 0x0Au);
    }
}

ROUTINE(hell_crusher_tracks_return) {
    move_object_x(g);
    hell_crusher_check_under_body(g);
    if (g->z) {
        set_obj8(g, OBJ_STEP, 0u);
        set_ram8(g, 0x1CD91u, 5u);
    }
}

ROUTINE(hell_crusher_defeat) {
    hell_crusher_match_drill_palette(g);
    set_ram8(g, WRAM_CAMERA_TARGET_MAX_X, 0u);
    set_ram8(g, WRAM_CAMERA_TARGET_MAX_X + 1u, 0x10u);
    switch (obj8(g, 0x3Bu)) {
    case 0u: hell_crusher_defeat_begin(g); break;
    case 2u: hell_crusher_defeat_explode(g); break;
    case 4u: hell_crusher_defeat_end(g); break;
    default: break;
    }
}

ROUTINE(hell_crusher_defeat_begin) {
    set_ram8(g, WRAM_PLAYER_INVULNERABLE, 1u);
    set_ram8(g, WRAM_FIXED_RED, 0u);
    set_ram8(g, WRAM_FIXED_GREEN, 0u);
    set_ram8(g, WRAM_FIXED_BLUE, 0u);
    if (obj8(g, 0x3Cu) != 0u) {
        player_end_scene_wait(g);
    }
    set_obj8(g, 0x3Bu, 2u);
    set_obj8(g, OBJ_PARAM, 1u);
    set_obj8(g, 0x39u, 0x1Eu);
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | obj8(g, 0x38u));
    draw_on_screen(g);
}

ROUTINE(hell_crusher_defeat_explode) {
    if (obj8(g, 0x39u) != 0u) {
        add_obj8(g, 0x39u, -1);
        draw_on_screen(g);
        return;
    }
    boss_explode(g);
    if (obj8(g, OBJ_STEP) == 4u) {
        set_ram8(g, WRAM_MAIN_LAYERS, ram8(g, WRAM_MAIN_LAYERS) & 0xFDu);
        hell_crusher_hide_back_layer(g);
        uint8_t index = 0x20u;
        do {
            set_ram8(g, 0x1CDA0u + index, 1u);
            index = index - 1u;
        } while ((index & 0x80u) == 0u);
    }
    if ((obj8(g, 0x34u) & 0x80u) == 0u) {
        return;
    }
    set_obj8(g, 0x3Bu, 4u);
    set_a8(g, 1u);
    drop_random_item(g);
    set_a8(g, 0x1Fu);
    sound_play_song_long(g);
    player_end_scene_wait(g);
    set_obj8(g, OBJ_PARAM, 0u);
    set_ram16(g, WRAM_CAMERA_TARGET_MIN_X, ram16(g, 0x1CD92u));
    set_ram16(g, WRAM_CAMERA_TARGET_MAX_X, ram16(g, 0x1CD94u));
    set_ram8(g, WRAM_PLAYER_INVULNERABLE, 0u);
    g->x = 0x00A0u;
    g->y = 0x001Cu;
    load_palette_set_at(g);
    set_ram8(g, WRAM_MESSAGE_FLAGS + 1u, ram8(g, WRAM_MESSAGE_FLAGS + 1u) & 0x7Eu);
    set_ram8(g, WRAM_FREEZE_PALETTE_SCRIPTS, 0u);
    set_ram8(g, WRAM_MAIN_LAYERS, ram8(g, WRAM_MAIN_LAYERS) | 2u);
    g->y = (uint8_t)g->y;
    hell_crusher_defeat_end(g);
}

ROUTINE(hell_crusher_defeat_end) {
    remove_object(g);
}

ROUTINE(hell_crusher_spawn_part) {
    uint16_t second = g->y;
    find_enemy_slot(g);
    if (g->z) {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x30u);
        set_near8(g, g->x + OBJ_STATE, 0u);
        set_near8(g, g->x + OBJ_SUB_STATE, second);
        set_near16(g, g->x + 0x3Eu, g->dp);
    }
    g->y = (uint8_t)second;
}

ROUTINE(hell_crusher_spawn_wall_blasts) {
    set_ram8(g, 6u, 0u);
    random(g);
    uint8_t index = 0u;
    if (((uint8_t)g->a & 3u) == 0u) {
        index = 0x0Au;
    } else if (((uint8_t)g->a & 3u) == 1u) {
        set_ram8(g, 6u, 0x14u);
        index = 0x0Au;
    } else {
        set_ram8(g, 6u, 0x0Au);
        index = 0x0Au;
    }
    do {
        set_ram16(g, 0u, (ram16(g, WRAM_CAMERA_X) + 0x00F8u) - rom16(g, HELL_CRUSHER_SPAWN_WALL_BLASTS_DATA_2 + (uint8_t)(index + ram16(g, 6u))));
        set_ram16(g, 2u, ram16(g, WRAM_CAMERA_Y) + rom16(g, HELL_CRUSHER_SPAWN_WALL_BLASTS_DATA + (uint8_t)(index + ram16(g, 6u))));
        set_ram16(g, 4u, 0x0508u);
        spawn_effect_at(g);
        index = index - 2u;
    } while ((index & 0x80u) == 0u);
}

ROUTINE(hell_crusher_check_arrived) {
    if ((uint16_t)(obj16(g, OBJ_X) - ram16(g, WRAM_CAMERA_X)) >= 0x0090u) {
        g->z = false;
        return;
    }
    g->z = true;
}

ROUTINE(hell_crusher_check_back_in_place) {
    if ((uint16_t)(obj16(g, OBJ_X) - ram16(g, WRAM_CAMERA_X)) < 0x0090u) {
        g->a = (high_byte((uint16_t)(obj16(g, OBJ_X) - ram16(g, WRAM_CAMERA_X))) << 8) | 1u;
        g->z = false;
        return;
    }
    g->a = (high_byte((uint16_t)(obj16(g, OBJ_X) - ram16(g, WRAM_CAMERA_X))) << 8) | 0u;
    g->z = true;
}

ROUTINE(hell_crusher_check_under_body) {
    if (((uint16_t)(near16(g, obj16(g, 0x3Eu) + OBJ_X) - obj16(g, OBJ_X)) & 0x8000u) == 0u) {
        g->y = (uint8_t)g->y;
        g->z = true;
        return;
    }
    g->y = (uint8_t)g->y;
    g->z = false;
}

ROUTINE(hell_crusher_stop_at_right_end) {
    if ((int16_t)(obj16(g, OBJ_X) - 0x10D0u) < 0) {
        g->a = (obj8(g, OBJ_X + 1u) << 8) | 1u;
        g->z = false;
        return;
    }
    set_obj16(g, OBJ_X, 0x10D0u);
    g->a = 0x1000u;
    g->z = true;
}

ROUTINE(hell_crusher_clear_wall_blocks) {
    set_ram16(g, 0x002Cu, ram16(g, WRAM_CAMERA_X) + 0x00F8u);
    set_ram16(g, 0x002Eu, ram16(g, WRAM_CAMERA_Y) + rom16(g, HELL_CRUSHER_CLEAR_WALL_BLOCKS_DATA + (uint8_t)((uint8_t)g->a << 1)));
    set_a8(g, rom8(g, HELL_CRUSHER_CLEAR_WALL_BLOCKS_DATA_2 + (uint8_t)g->a));
    change_blocks_at(g);
}

ROUTINE(hell_crusher_draw_tracks_frame) {
    set_ram16(g, 0x002Cu, 0x0B60u);
    set_ram16(g, 0x002Eu, 0x01B0u);
    set_a8(g, rom8(g, HELL_CRUSHER_DRAW_TRACKS_FRAME_DATA + obj8(g, 0x36u)));
    change_blocks_at(g);
}

ROUTINE(hell_crusher_pick_attack) {
    if (((uint16_t)(obj16(g, OBJ_X) - ram16(g, WRAM_PLAYER_X)) & 0x8000u) != 0u) {
        set_obj16(g, OBJ_X_SPEED, 0x0280u);
        g->a = 0x0204u;
        set_anim(g);
        set_obj8(g, OBJ_STEP, 0x0Au);
        set_obj8(g, 0x35u, 0u);
        return;
    }
    g->y = 0x0036u;
    check_player_near_y(g);
    if (g->c) {
        set_obj16(g, OBJ_X_SPEED, 0u);
        start_anim(g, 1u);
        play_sound_centred(g, 0x30u);
        set_obj8(g, OBJ_STEP, 8u);
        set_obj8(g, 0x35u, 0u);
        return;
    }
    g->y = 0x0060u;
    check_player_near_x(g);
    if (!g->c) {
        set_obj16(g, OBJ_X_SPEED, 0u);
        set_ram8(g, 0x1CD91u, 1u);
        start_anim(g, 0u);
        set_obj8(g, OBJ_STEP, 6u);
        return;
    }
    set_obj16(g, OBJ_X_SPEED, 0xFD80u);
    g->a = 0xFD04u;
    set_anim(g);
    set_obj8(g, OBJ_STEP, 4u);
    set_obj8(g, 0x35u, 0u);
}

ROUTINE(hell_crusher_check_right_edge) {
    if (obj8(g, OBJ_X) >= 0xD4u) {
        g->z = false;
        return;
    }
    g->z = true;
}

ROUTINE(hell_crusher_follow_body_x) {
    set_obj16(g, OBJ_X, near16(g, obj16(g, 0x3Eu) + OBJ_X) + rom16(g, HELL_CRUSHER_START_ARM_DATA + (uint8_t)g->y));
    g->y = (uint8_t)g->y;
}

ROUTINE(hell_crusher_follow_body_y) {
    set_obj16(g, OBJ_Y, near16(g, obj16(g, 0x3Eu) + OBJ_Y) + rom16(g, HELL_CRUSHER_START_ARM_DATA_2 + (uint8_t)g->y));
    g->a = obj16(g, OBJ_Y);
    g->y = (uint8_t)g->y;
}

ROUTINE(hell_crusher_match_arm_anim) {
    uint16_t index = 0u;
    if (near8(g, obj16(g, 0x3Eu) + 0x3Bu) != 0u) {
        index = g->y;
    } else if (near8(g, obj16(g, 0x3Eu) + OBJ_STATE) == 0u) {
        index = g->y;
    } else {
        uint8_t value = 0u;
        if (near8(g, obj16(g, 0x3Eu) + OBJ_STEP) != 2u && near8(g, obj16(g, 0x3Eu) + OBJ_STEP) != 4u) {
            if (near8(g, obj16(g, 0x3Eu) + OBJ_STEP) == obj8(g, 0x34u)) {
                index = g->y;
                g->y = (uint8_t)index;
                return;
            }
            value = 5u;
        } else {
            set_obj8(g, 0x39u, 0xB4u);
            if (near8(g, obj16(g, 0x3Eu) + OBJ_STEP) == obj8(g, 0x34u)) {
                index = g->y;
                g->y = (uint8_t)index;
                return;
            }
            value = 9u;
        }
        set_obj8(g, 0x34u, near8(g, obj16(g, 0x3Eu) + OBJ_STEP));
        start_anim(g, value);
        index = g->y;
    }
    g->y = (uint8_t)index;
}

ROUTINE(hell_crusher_scroll_back_layer) {
    set_ram16(g, 0u, obj16(g, OBJ_X) - obj16(g, OBJ_LAST_X));
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_X, ram16(g, WRAM_BACK_LAYER_OFFSET_X) - ram16(g, 0u));
}

ROUTINE(hell_crusher_shake_holds_player) {
    if (obj8(g, 0x3Cu) == 0u) {
        if (ram8(g, WRAM_CAMERA_SHAKE + 1u) != 0u && ram8(g, WRAM_PLAYER_SUB_STATE) == 0x12u) {
            set_obj8(g, 0x3Cu, 1u);
            player_enter_door(g);
        }
    } else if (ram8(g, WRAM_CAMERA_SHAKE + 1u) == 0u) {
        set_obj8(g, 0x3Cu, 0u);
        player_end_scene_wait(g);
    }
}

ROUTINE(hell_crusher_animate_tracks) {
    uint8_t index = 0u;
    if ((uint16_t)(obj16(g, OBJ_X) - obj16(g, OBJ_LAST_X)) == 0u) {
        index = (uint8_t)g->y;
    } else {
        if (((uint16_t)(obj16(g, OBJ_X) - obj16(g, OBJ_LAST_X)) & 0x8000u) == 0u) {
            if (obj8(g, 0x36u) == 0u) {
                set_obj8(g, 0x36u, 2u);
            } else if (obj8(g, 0x36u) == 1u) {
                set_obj8(g, 0x36u, 0u);
            } else {
                set_obj8(g, 0x36u, 1u);
            }
            hell_crusher_draw_tracks_frame(g);
            index = (uint8_t)g->y;
            g->y = index;
            return;
        }
        if (obj8(g, 0x36u) != 0u) {
            if (obj8(g, 0x36u) == 1u) {
                set_obj8(g, 0x36u, 2u);
            } else {
                set_obj8(g, 0x36u, 0u);
            }
            hell_crusher_draw_tracks_frame(g);
            index = (uint8_t)g->y;
            g->y = index;
            return;
        }
        set_obj8(g, 0x36u, 1u);
        hell_crusher_draw_tracks_frame(g);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(hell_crusher_spawn_drill) {
    uint16_t second = g->y;
    find_enemy_shot_slot(g);
    uint8_t index = 0u;
    if (!g->z) {
        index = second;
    } else {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x2Fu);
        set_near8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
        set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
        set_near8(g, g->x + OBJ_ATTR, (obj8(g, 0x38u) & 0x0Eu) | obj8(g, OBJ_ATTR));
        uint8_t value_2 = second << 1;
        set_near8(g, g->x + OBJ_PARAM, value_2);
        uint8_t value = second << 2;
        uint16_t value_4 = (high_byte(g->a) << 8) | value;
        set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X) + rom16(g, HELL_CRUSHER_SPAWN_DRILL_DATA + value_4));
        uint16_t value_3 = obj16(g, OBJ_Y) + rom16(g, HELL_CRUSHER_SPAWN_DRILL_DATA_2 + value_4);
        set_near16(g, g->x + OBJ_Y, value_3);
        set_near16(g, g->x + 0x3Eu, obj16(g, 0x3Eu));
        if (value_4 != 0u) {
            set_ram16(g, 0x1CDC2u, g->x);
        } else {
            set_ram16(g, 0x1CDC0u, g->x);
        }
        index = value;
    }
    g->y = index;
}

ROUTINE(hell_crusher_put_chain_behind) {
    if ((int16_t)(obj16(g, OBJ_Y) - 0x0562u) < 0) {
        set_ram8(g, 0x1CDA0u, 2u);
        set_ram8(g, 0x1CDA1u, 2u);
    }
}

ROUTINE(hell_crusher_restore_chain_layer) {
    if ((int16_t)(obj16(g, OBJ_Y) - 0x0562u) >= 0) {
        set_ram8(g, 0x1CDA0u, 0u);
        set_ram8(g, 0x1CDA1u, 0u);
    }
}

ROUTINE(hell_crusher_spawn_wall_rubble) {
    find_effect_slot(g);
    uint16_t slot = g->x;
    if (g->z) {
        set_near8(g, slot, near8(g, slot) + 1u);
        set_near8(g, slot + OBJ_TYPE, 0x20u);
        set_near8(g, slot + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
        set_near8(g, slot + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
        set_near8(g, slot + OBJ_ATTR, obj8(g, OBJ_ATTR));
        random(g);
        set_near8(g, slot + OBJ_ANIM_FLAGS, rom8(g, HELL_CRUSHER_SPAWN_WALL_RUBBLE_DATA + ((uint8_t)g->a & 3u)));
        random(g);
        set_near16(g, slot + OBJ_X_SPEED, (g->a & 0x01FFu) - 0x0300u);
        random(g);
        set_near16(g, slot + OBJ_Y, ram16(g, WRAM_CAMERA_Y) + rom16(g, HELL_CRUSHER_SPAWN_WALL_BLASTS_DATA + (uint16_t)(((uint8_t)g->a & 0x0Eu) << 1)));
        set_near16(g, slot + OBJ_X, ram16(g, WRAM_CAMERA_X) + 0x00F0u);
    }
}

ROUTINE(hell_crusher_hide_back_layer) {
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_X, 0xFA00u);
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_Y, 0xFF80u);
}

ROUTINE(hell_crusher_match_drill_palette) {
    if (ram16(g, 0x1CDC0u) != 0u) {
        set_ram8(g, 0u, obj8(g, OBJ_ATTR) & 0x0Eu);
        set_near8(g, ram16(g, 0x1CDC0u) + OBJ_ATTR, (near8(g, ram16(g, 0x1CDC0u) + OBJ_ATTR) & 0xF1u) | ram8(g, 0u));
    }
    if (ram16(g, 0x1CDC2u) != 0u) {
        set_ram8(g, 0u, obj8(g, OBJ_ATTR) & 0x0Eu);
        set_near8(g, ram16(g, 0x1CDC2u) + OBJ_ATTR, (near8(g, ram16(g, 0x1CDC2u) + OBJ_ATTR) & 0xF1u) | ram8(g, 0u));
    }
    g->y = (uint8_t)g->y;
}
