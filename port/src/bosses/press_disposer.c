#include "helpers.h"

#define PRESS_ORDER (WRAM_BOSS_VARS + 64u)
#define PRESS_JUNK_SEEN (WRAM_BOSS_VARS + 65u)
#define PRESS_FIRST_JUNK (WRAM_BOSS_VARS + 66u)
#define PRESS_SECOND_JUNK (WRAM_BOSS_VARS + 68u)
#define PRESS_SPITTER_BROKEN (WRAM_BOSS_VARS + 70u)
#define PRESS_FLOODED (WRAM_BOSS_VARS + 71u)
#define PART_LOOK 0x38u
#define PART_TIMER 0x39u
#define PART_BODY 0x3Eu
#define JUNK_NUMBER 0x35u

enum {
    ORDER_NONE = 0,
    ORDER_HAND = 1,
    ORDER_SPIT = 2,
    ORDER_SPITTER_LOST = 3,
    ORDER_SLAM = 4,
    ORDER_SPITTER_STOP = 5,
    ORDER_HAND_STOP = 6
};

ROUTINE(update_press_disposer) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: press_disposer_start(g); break;
    case 2u: press_disposer_run(g); break;
    case 4u: press_disposer_defeat(g); break;
    case 6u: press_disposer_caught(g); break;
    case 8u: press_disposer_resume(g); break;
    case 0x0Au: press_disposer_stunned(g); break;
    default: break;
    }
}

ROUTINE(press_disposer_start) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: press_disposer_start_set_up(g); break;
    case 2u: press_disposer_start_body(g); break;
    case 4u: press_disposer_start_fill_health(g); break;
    case 6u: press_disposer_start_spitter(g); break;
    case 8u: press_disposer_start_hand(g); break;
    case 0x0Au: press_disposer_start_grinder(g); break;
    case 0x0Cu: press_disposer_start_crane(g); break;
    default: break;
    }
}

ROUTINE(press_disposer_start_set_up) {
    set_a8(g, 0xF6u);
    g->y = 1u;
    sound_queue_long(g);
    init_object(g);
    set_obj8(g, OBJ_SUB_STATE, 2u);
    set_obj8(g, OBJ_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
    set_obj8(g, 0x37u, 0u);
    player_enter_door(g);
    set_ram8(g, 0x1CD90u, 0u);
    press_disposer_set_up_room(g);
    g->y = 1u;
    press_disposer_spawn_part(g);
    g->y = 2u;
    press_disposer_spawn_part(g);
    g->y = 3u;
    press_disposer_spawn_part(g);
    g->y = 4u;
    press_disposer_spawn_part(g);
}

ROUTINE(press_disposer_start_body) {
    set_obj8(g, OBJ_DAMAGE, 6u);
    set_obj8(g, OBJ_HEALTH, 0u);
    set_obj8(g, OBJ_TILE_BASE, 0u);
    set_obj8(g, OBJ_LAYER, 0x0Cu);
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0u);
    set_obj8(g, OBJ_ATTR, 9u);
    set_obj8(g, 0x38u, 9u);
    set_ram8(g, WRAM_SCENE_VARS + 4u, obj8(g, OBJ_WEAKNESS));
    set_obj16(g, OBJ_X, ram16(g, WRAM_CAMERA_X) + 0x00D0u);
    set_obj16(g, OBJ_Y, ram16(g, WRAM_CAMERA_Y) + 0x0040u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)PRESS_DISPOSER_START_BODY_DATA);
    set_obj16(g, OBJ_Y_SPEED, 0xFD00u);
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_ram16(g, WRAM_BOSS_OBJECT, g->dp);
    set_ram16(g, 0x1CD98u, g->dp);
    set_obj8(g, OBJ_SUB_STATE, 4u);
    set_ram8(g, 0x1CD91u, 1u);
    set_obj8(g, 0x39u, 0x1Eu);
}

ROUTINE(press_disposer_start_fill_health) {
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
        g->y = 0x000Cu;
        press_disposer_change_floor_blocks(g);
        player_end_scene_wait(g);
        set_a8(g, 0x1Au);
        sound_play_song_long(g);
        set_ram8(g, 0x1CD91u, 0u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(press_disposer_start_spitter) {
    init_object(g);
    start_anim(g, 0x0Du);
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0u);
    press_disposer_place_part(g);
    set_obj8(g, 0x38u, obj8(g, OBJ_ATTR));
    set_obj16(g, OBJ_HITBOX, (uint16_t)PRESS_DISPOSER_START_SPITTER_DATA);
    set_obj8(g, OBJ_SUB_STATE, 2u);
    set_obj8(g, OBJ_LAYER, 8u);
    set_ram8(g, 0x1CD96u, 0u);
    set_ram8(g, 0x1CD97u, 0u);
}

ROUTINE(press_disposer_start_hand) {
    init_object(g);
    start_anim(g, 0x15u);
    set_obj8(g, OBJ_INVULNERABLE, 1u);
    press_disposer_place_part(g);
    set_obj8(g, OBJ_WEAKNESS, 0x0Du);
    set_obj8(g, OBJ_LAYER, 6u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)PRESS_DISPOSER_START_HAND_DATA);
    set_obj8(g, OBJ_SUB_STATE, 4u);
}

ROUTINE(press_disposer_start_grinder) {
    init_object(g);
    start_anim(g, 1u);
    set_obj8(g, OBJ_INVULNERABLE, 1u);
    press_disposer_place_part(g);
    set_obj8(g, OBJ_DAMAGE, 0x20u);
    set_obj8(g, OBJ_LAYER, 6u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)PRESS_DISPOSER_START_GRINDER_DATA);
    set_obj8(g, OBJ_SUB_STATE, 6u);
}

ROUTINE(press_disposer_start_crane) {
    init_object(g);
    start_anim(g, 0u);
    set_obj8(g, OBJ_INVULNERABLE, 1u);
    press_disposer_place_part(g);
    set_obj8(g, OBJ_LAYER, 2u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)PRESS_DISPOSER_START_CRANE_DATA);
    set_obj16(g, OBJ_X_SPEED, 0x0080u);
    set_obj8(g, OBJ_SUB_STATE, 8u);
}

ROUTINE(press_disposer_caught) {
    if ((obj8(g, 0x33u) & 0x80u) == 0u) {
        add_obj8(g, OBJ_INVULNERABLE, -1);
        if (obj8(g, OBJ_INVULNERABLE) != 0u) {
            press_disposer_run(g);
            return;
        }
    }
    run_gravity_well_catch(g);
}

ROUTINE(press_disposer_resume) {
    set_obj8(g, OBJ_SUB_STATE, 2u);
    press_disposer_run(g);
}

ROUTINE(press_disposer_stunned) {
    run_enemy_stun_undrawn(g);
    if (obj8(g, OBJ_PARAM) != 0u) {
        if (obj8(g, OBJ_HEALTH) != 0u && (obj8(g, OBJ_HEALTH) & 0x80u) == 0u) {
            press_disposer_run(g);
            return;
        }
        set_obj8(g, OBJ_STATE, 2u);
        set_obj8(g, 0x39u, 0x20u);
        set_obj8(g, OBJ_STEP, 0x0Au);
        return;
    }
    if (obj8(g, OBJ_STATE) != 4u) {
        press_disposer_run(g);
        return;
    }
    set_obj8(g, OBJ_HEALTH, 0u);
    set_ram8(g, WRAM_WEAPON_SWITCH_OFF, 0x7Fu);
    set_ram8(g, WRAM_PAUSE_OFF, 0x7Fu);
    set_obj8(g, OBJ_STATE, 4u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
    set_obj8(g, 0x3Bu, 0u);
    set_obj8(g, 0x34u, 0u);
    set_ram8(g, WRAM_WINDOW_MAIN, ram8(g, WRAM_WINDOW_MAIN) & 0xFBu);
    set_ram8(g, WRAM_WINDOW_SUB, ram8(g, WRAM_WINDOW_SUB) & 0xFBu);
    set_ram8(g, WRAM_MAIN_LAYERS, ram8(g, WRAM_MAIN_LAYERS) & 0xFBu);
    set_ram8(g, WRAM_SUB_LAYERS, ram8(g, WRAM_SUB_LAYERS) & 0xFBu);
    set_a8(g, 0xF6u);
    g->y = 1u;
    sound_queue_long(g);
    player_enter_door(g);
}

ROUTINE(press_disposer_run) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: press_disposer_body(g); break;
    case 2u: press_disposer_spitter(g); break;
    case 4u: press_disposer_hand(g); break;
    case 6u: press_disposer_grinder(g); break;
    case 8u: press_disposer_crane(g); break;
    default: break;
    }
}

ROUTINE(press_disposer_body) {
    end_if_player_dead(g);
    blink_boss_after_hit(g);
    press_disposer_blink_body(g);
    switch (obj8(g, OBJ_STEP)) {
    case 0u: press_disposer_body_wait(g); break;
    case 2u: press_disposer_body_shake(g); break;
    case 4u: press_disposer_body_slam(g); break;
    case 6u: press_disposer_body_stay_down(g); break;
    case 8u: press_disposer_body_rise(g); break;
    case 0x0Au: press_disposer_body_wait_for_flood(g); break;
    default: break;
    }
    draw_on_screen(g);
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
        set_ram8(g, WRAM_WINDOW_MAIN, ram8(g, WRAM_WINDOW_MAIN) & 0xFBu);
        set_ram8(g, WRAM_WINDOW_SUB, ram8(g, WRAM_WINDOW_SUB) & 0xFBu);
        set_ram8(g, WRAM_MAIN_LAYERS, ram8(g, WRAM_MAIN_LAYERS) & 0xFBu);
        set_ram8(g, WRAM_SUB_LAYERS, ram8(g, WRAM_SUB_LAYERS) & 0xFBu);
        set_a8(g, 0xF6u);
        g->y = 1u;
        sound_queue_long(g);
        player_enter_door(g);
        return;
    }
    if (!g->z) {
        play_sound_here(g, 0x21u);
        set_obj8(g, 0x37u, 0x3Cu);
        set_obj8(g, OBJ_WEAKNESS, 1u);
        set_ram8(g, WRAM_MAIN_LAYERS, ram8(g, WRAM_MAIN_LAYERS) & 0xFDu);
        set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xF1u);
        return;
    }
    uint8_t weakness = obj8(g, OBJ_WEAKNESS);
    set_obj8(g, OBJ_WEAKNESS, 0x0Du);
    set_obj16(g, OBJ_HITBOX, (uint16_t)PRESS_DISPOSER_BODY_DATA);
    hurt_player_on_touch(g);
    take_shot_hits(g);
    set_obj16(g, OBJ_HITBOX, (uint16_t)PRESS_DISPOSER_START_BODY_DATA);
    set_obj8(g, OBJ_WEAKNESS, weakness);
}

ROUTINE(press_disposer_body_wait) {
    press_disposer_check_slam(g);
    if (!g->z) {
        set_obj8(g, OBJ_STEP, 2u);
        set_obj8(g, 0x39u, 0x30u);
        return;
    }
    if (ram8(g, 0x1CD90u) == 0u) {
        if (ram8(g, 0x1CD97u) != 0u) {
            add_obj8(g, 0x39u, -1);
            if (obj8(g, 0x39u) == 0u) {
                set_ram8(g, 0x1CD90u, 1u);
                set_obj8(g, 0x39u, 0x3Cu);
            }
            return;
        }
        add_obj8(g, 0x39u, -1);
        if (obj8(g, 0x39u) == 0u) {
            set_ram8(g, 0x1CD90u, 2u);
            set_obj8(g, 0x39u, 0x3Cu);
        }
    }
}

ROUTINE(press_disposer_body_shake) {
    add_obj8(g, 0x39u, -1);
    if (obj8(g, 0x39u) != 0u) {
        set_ram16(g, WRAM_BACK_LAYER_OFFSET_Y, ram16(g, WRAM_BACK_LAYER_OFFSET_Y) ^ 2u);
        set_obj16(g, OBJ_Y, obj16(g, OBJ_Y) ^ 2u);
        return;
    }
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_Y, 0x0200u);
    set_obj16(g, OBJ_Y, ram16(g, WRAM_CAMERA_Y) + 0x0040u);
    set_obj8(g, OBJ_STEP, 4u);
    set_obj8(g, 0x39u, 0x14u);
}

ROUTINE(press_disposer_body_slam) {
    press_disposer_crush_player(g);
    press_disposer_crush_junk(g);
    add_obj8(g, 0x39u, -1);
    if (obj8(g, 0x39u) != 0u) {
        press_disposer_move_body(g);
        return;
    }
    play_sound_centred(g, 0x49u);
    set_a8(g, 0x3Cu);
    start_shake_y(g);
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_Y, 0x01B0u);
    set_obj16(g, OBJ_Y, ram16(g, WRAM_CAMERA_Y) + 0x0090u);
    if (ram8(g, 0x1CD97u) == 0u && ram8(g, 0x1CD96u) != 0u) {
        press_disposer_spawn_flood(g);
        set_obj8(g, OBJ_STEP, 0x0Au);
        return;
    }
    set_obj8(g, OBJ_STEP, 6u);
    set_obj8(g, 0x39u, 0x78u);
}

ROUTINE(press_disposer_body_stay_down) {
    add_obj8(g, 0x39u, -1);
    if (obj8(g, 0x39u) == 0u) {
        set_obj8(g, 0x39u, 0x50u);
        set_obj8(g, OBJ_STEP, 8u);
    }
}

ROUTINE(press_disposer_body_rise) {
    add_obj8(g, 0x39u, -1);
    if (obj8(g, 0x39u) != 0u) {
        press_disposer_move_body(g);
        return;
    }
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_Y, 0x0200u);
    set_obj16(g, OBJ_Y, ram16(g, WRAM_CAMERA_Y) + 0x0040u);
    set_obj8(g, 0x39u, 0x3Cu);
    if (ram8(g, 0x1CD90u) != 3u) {
        set_ram8(g, 0x1CD90u, 1u);
    }
    set_obj8(g, OBJ_STEP, 0u);
}

ROUTINE(press_disposer_body_wait_for_flood) {
    uint8_t index = 0u;
    if (ram8(g, 0x1CD97u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, 0x39u, 0x32u);
        g->y = 0x000Du;
        press_disposer_change_floor_blocks(g);
        set_obj8(g, OBJ_STEP, 6u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(press_disposer_spitter) {
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | obj8(g, PART_LOOK));
    press_disposer_follow_body(g);
    uint16_t body = obj16(g, PART_BODY);
    if (near8(g, body) == 0u || near8(g, body + OBJ_STATE) == 4u) {
        press_disposer_end_part(g);
        return;
    }
    switch (obj8(g, OBJ_STEP)) {
    case 0u: press_disposer_spitter_wait(g); break;
    case 2u: press_disposer_spitter_push_out(g); break;
    case 4u: press_disposer_spitter_pull_in(g); break;
    case 6u: press_disposer_spitter_next(g); break;
    case 8u: press_disposer_spitter_rest(g); break;
    case 0x0Au: press_disposer_spitter_break(g); break;
    default: break;
    }
    draw_on_screen(g);
    take_shot_hits(g);
    if (g->n) {
        set_obj8(g, PART_TIMER, 0x20u);
        set_obj8(g, OBJ_STEP, 0x0Au);
    } else if (!g->z) {
        set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xF1u);
    }
}

ROUTINE(press_disposer_spitter_wait) {
    uint8_t index = 0u;
    if (ram8(g, 0x1CD90u) != 2u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, 0x3Bu, 2u);
        set_obj8(g, 0x3Au, 2u);
        g->y = 0u;
        press_disposer_spawn_spitter_segment(g);
        g->y = 1u;
        press_disposer_spawn_spitter_segment(g);
        g->y = 2u;
        press_disposer_spawn_spitter_segment(g);
        set_obj8(g, 0x39u, 4u);
        set_obj16(g, OBJ_X_SPEED, 0x0200u);
        set_obj16(g, OBJ_Y_SPEED, 0x0200u);
        set_obj8(g, OBJ_STEP, 2u);
        g->y = 0x000Eu;
        press_disposer_change_spitter_blocks(g);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(press_disposer_spitter_push_out) {
    move_object(g);
    add_obj8(g, 0x39u, -1);
    if (obj8(g, 0x39u) == 0u) {
        set_obj8(g, 0x39u, 4u);
        set_obj16(g, OBJ_X_SPEED, 0u - obj16(g, OBJ_X_SPEED));
        set_obj16(g, OBJ_Y_SPEED, 0u - obj16(g, OBJ_Y_SPEED));
        set_obj8(g, OBJ_STEP, 4u);
    }
}

ROUTINE(press_disposer_spitter_pull_in) {
    move_object(g);
    add_obj8(g, 0x39u, -1);
    if (obj8(g, 0x39u) == 0u) {
        press_disposer_spawn_glob(g);
        set_obj8(g, OBJ_STEP, 6u);
    }
}

ROUTINE(press_disposer_spitter_next) {
    if (ram8(g, 0x1CD90u) == 5u) {
        g->y = 0x0013u;
        press_disposer_change_spitter_blocks(g);
        set_ram8(g, 0x1CD90u, 0u);
        set_obj8(g, OBJ_STEP, 0u);
        return;
    }
    add_obj8(g, 0x3Au, -1);
    if (obj8(g, 0x3Au) == 0u) {
        add_obj8(g, 0x3Bu, -1);
        if (obj8(g, 0x3Bu) == 0u) {
            g->y = 0x0013u;
            press_disposer_change_spitter_blocks(g);
            set_obj8(g, 0x39u, 0x3Cu);
            set_obj8(g, OBJ_STEP, 8u);
            return;
        }
        set_obj8(g, 0x3Au, 2u);
    }
    set_obj8(g, 0x39u, 4u);
    set_obj16(g, OBJ_X_SPEED, 0x0200u);
    set_obj16(g, OBJ_Y_SPEED, 0x0200u);
    set_obj8(g, OBJ_STEP, 2u);
}

ROUTINE(press_disposer_spitter_rest) {
    add_obj8(g, 0x39u, -1);
    if (obj8(g, 0x39u) == 0u) {
        set_ram8(g, 0x1CD90u, 1u);
        set_obj8(g, OBJ_STEP, 0u);
    }
}

ROUTINE(press_disposer_spitter_break) {
    add_obj8(g, 0x39u, -1);
    if (obj8(g, 0x39u) == 0u) {
        set_ram8(g, 0x1CD90u, 3u);
        g->y = 0x000Eu;
        press_disposer_change_spitter_blocks(g);
        press_disposer_spawn_spitter_debris(g);
        press_disposer_end_part(g);
        return;
    }
    set_ram16(g, 0u, 0x000Fu);
    set_ram16(g, 2u, 0x000Fu);
    set_ram16(g, 4u, 8u);
    set_ram16(g, 6u, 8u);
    set_ram8(g, 8u, 7u);
    spawn_random_explosions(g);
}

ROUTINE(press_disposer_hand) {
    uint16_t second = g->y;
    if (near8(g, obj16(g, 0x3Eu)) == 0u || near8(g, obj16(g, 0x3Eu) + OBJ_STATE) == 4u) {
        press_disposer_end_part(g);
        g->y = (uint8_t)second;
        return;
    }
    g->y = (uint8_t)g->y;
    switch (obj8(g, OBJ_STEP)) {
    case 0u: press_disposer_hand_wait(g); break;
    case 2u: press_disposer_hand_launch(g); break;
    case 4u: press_disposer_hand_fly(g); break;
    case 6u: press_disposer_hand_return(g); break;
    case 8u: press_disposer_hand_rest(g); break;
    default: break;
    }
    press_disposer_follow_body(g);
    take_shot_hits(g);
    if (obj8(g, OBJ_STEP) != 0u) {
        draw_on_screen(g);
    }
}

ROUTINE(press_disposer_hand_wait) {
    if (ram8(g, 0x1CD90u) == 6u) {
        set_ram8(g, 0x1CD90u, 0u);
        return;
    }
    uint8_t index = 0u;
    if (ram8(g, 0x1CD90u) != 1u) {
        index = (uint8_t)g->y;
    } else {
        g->y = 1u;
        press_disposer_change_hand_blocks(g);
        set_obj8(g, OBJ_STEP, 2u);
        set_obj8(g, OBJ_INVULNERABLE, 0u);
        set_obj8(g, 0x3Bu, 1u);
        start_anim(g, 2u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(press_disposer_hand_launch) {
    if (ram8(g, 0x1CD90u) == 6u) {
        set_obj8(g, OBJ_STEP, 0u);
        g->y = 0u;
        press_disposer_change_hand_blocks(g);
        set_ram8(g, 0x1CD90u, 0u);
        return;
    }
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        start_anim(g, 3u);
        direction_to_player(g);
        uint8_t value = 0u;
        if ((int8_t)((uint8_t)g->a - 0x11u) >= 0) {
            value = (uint8_t)g->a;
        } else {
            value = 0x11u;
        }
        set_a8(g, value);
        press_disposer_hand_aim(g);
        g->y = 3u;
        press_disposer_spawn_chain_link(g);
        g->y = 0u;
        press_disposer_spawn_chain_link(g);
        g->y = 1u;
        press_disposer_spawn_chain_link(g);
        g->y = 2u;
        press_disposer_spawn_chain_link(g);
        play_sound_centred(g, 0x30u);
        set_obj8(g, OBJ_STEP, 4u);
        set_obj8(g, 0x35u, 0u);
        index = 2u;
    }
    g->y = index;
    step_anim(g);
}

ROUTINE(press_disposer_hand_fly) {
    move_object(g);
    collide_terrain(g);
    uint8_t index = 0u;
    uint8_t index_2 = 0u;
    if (obj8(g, OBJ_TERRAIN_TOUCH) != 0u) {
        index = (uint8_t)g->y;
    } else {
        hurt_player_on_touch(g);
        uint16_t second = g->y;
        if (g->z) {
            index_2 = (uint8_t)g->y;
            g->y = index_2;
            return;
        }
        set_obj8(g, 0x35u, 1u);
        player_held_by_boss(g);
        index = second;
    }
    press_disposer_hand_reverse(g);
    set_obj8(g, OBJ_STEP, 6u);
    index_2 = index;
    g->y = index_2;
}

ROUTINE(press_disposer_hand_return) {
    uint16_t second = g->y;
    move_object(g);
    if (obj8(g, 0x35u) != 0u) {
        press_disposer_hand_check_let_go(g);
        if (g->z) {
            press_disposer_hand_move_player(g);
        }
    }
    press_disposer_hand_check_home(g);
    uint8_t index = 0u;
    if (!g->z) {
        index = second;
    } else {
        start_anim(g, 0x16u);
        set_obj8(g, 0x39u, 0x3Cu);
        set_obj8(g, OBJ_STEP, 8u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(press_disposer_hand_rest) {
    if (ram8(g, 0x1CD90u) == 6u) {
        set_obj8(g, OBJ_STEP, 0u);
        g->y = 0u;
        press_disposer_change_hand_blocks(g);
        set_ram8(g, 0x1CD90u, 0u);
        return;
    }
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        start_anim(g, 0x15u);
        index = (uint8_t)g->y;
    }
    add_obj8(g, 0x39u, -1);
    uint8_t index_2 = 0u;
    if (obj8(g, 0x39u) != 0u) {
        index_2 = index;
    } else {
        add_obj8(g, 0x3Bu, -1);
        if (obj8(g, 0x3Bu) != 0u) {
            start_anim(g, 2u);
            set_obj8(g, OBJ_STEP, 2u);
            return;
        }
        set_ram8(g, 0x1CD90u, 0u);
        set_obj8(g, OBJ_STEP, 0u);
        set_obj8(g, OBJ_INVULNERABLE, 1u);
        g->y = 0u;
        press_disposer_change_hand_blocks(g);
        index_2 = (uint8_t)g->y;
    }
    g->y = index_2;
    step_anim(g);
}

ROUTINE(press_disposer_grinder) {
    uint16_t second = g->y;
    if (near8(g, obj16(g, 0x3Eu)) == 0u || near8(g, obj16(g, 0x3Eu) + OBJ_STATE) == 4u) {
        press_disposer_end_part(g);
        g->y = (uint8_t)second;
        return;
    }
    g->y = (uint8_t)g->y;
    switch (obj8(g, OBJ_STEP)) {
    case 0u: press_disposer_grinder_run(g); break;
    case 2u: press_disposer_grinder_weaken(g); break;
    case 4u: press_disposer_grinder_do_nothing(g); break;
    default: break;
    }
    draw_on_screen(g);
}

ROUTINE(press_disposer_grinder_run) {
    hurt_player_on_touch(g);
    step_anim(g);
    if (ram8(g, 0x1CD97u) != 0u) {
        set_obj8(g, OBJ_STEP, 4u);
    }
}

ROUTINE(press_disposer_grinder_weaken) {
    uint8_t index = 0u;
    if (obj8(g, OBJ_FRAME_FLAGS) == 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, OBJ_DAMAGE, 5u);
        start_anim(g, 1u);
        set_obj8(g, OBJ_STEP, 4u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(press_disposer_grinder_do_nothing) {
    (void)g;
}

ROUTINE(press_disposer_crane) {
    uint16_t second = g->y;
    if (near8(g, obj16(g, 0x3Eu)) == 0u || near8(g, obj16(g, 0x3Eu) + OBJ_STATE) == 4u) {
        press_disposer_end_part(g);
        g->y = (uint8_t)second;
        return;
    }
    switch (obj8(g, OBJ_STEP)) {
    case 0u: press_disposer_crane_move(g); break;
    case 2u: press_disposer_crane_drop(g); break;
    case 4u: press_disposer_crane_do_nothing(g); break;
    default: break;
    }
    draw_on_screen(g);
    g->y = (uint8_t)second;
}

ROUTINE(press_disposer_crane_move) {
    press_disposer_crane_turn_at_ends(g);
    add_obj8(g, 0x39u, -1);
    if (obj8(g, 0x39u) != 0u) {
        move_object(g);
        return;
    }
    set_obj8(g, OBJ_STEP, 2u);
    set_obj8(g, 0x39u, 0x1Eu);
    set_obj8(g, 0x3Au, 0u);
}

ROUTINE(press_disposer_crane_drop) {
    add_obj8(g, 0x39u, -1);
    if (obj8(g, 0x39u) != 0u) {
        set_obj16(g, OBJ_X, obj16(g, OBJ_X) ^ 1u);
        return;
    }
    if (obj8(g, 0x3Au) == 0u) {
        press_disposer_check_crane_blocked(g);
        if (g->z) {
            press_disposer_spawn_junk(g);
            set_obj8(g, 0x39u, 0x1Eu);
            add_obj8(g, 0x3Au, 1);
            return;
        }
    }
    set_obj8(g, 0x39u, 0x78u);
    set_obj8(g, OBJ_STEP, 0u);
}

ROUTINE(press_disposer_crane_do_nothing) {
    (void)g;
}

ROUTINE(press_disposer_defeat) {
    switch (obj8(g, 0x3Bu)) {
    case 0u: press_disposer_defeat_begin(g); break;
    case 2u: press_disposer_defeat_explode(g); break;
    case 4u: press_disposer_defeat_end(g); break;
    default: break;
    }
}

ROUTINE(press_disposer_defeat_begin) {
    g->y = 0x000Du;
    press_disposer_change_floor_blocks(g);
    set_ram8(g, WRAM_FIXED_RED, 0u);
    set_ram8(g, WRAM_FIXED_GREEN, 0u);
    set_ram8(g, WRAM_FIXED_BLUE, 0u);
    set_ram8(g, WRAM_BOSS_OBJECT, 0u);
    set_ram8(g, WRAM_BOSS_OBJECT + 1u, 0u);
    set_obj8(g, 0x3Bu, 2u);
    set_obj8(g, 0x39u, 0x1Eu);
    set_obj8(g, OBJ_PARAM, 0u);
    set_ram8(g, WRAM_MAIN_LAYERS, ram8(g, WRAM_MAIN_LAYERS) ^ 2u);
    set_ram8(g, WRAM_SUB_LAYERS, ram8(g, WRAM_SUB_LAYERS) ^ 2u);
    draw_on_screen(g);
}

ROUTINE(press_disposer_defeat_explode) {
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

ROUTINE(press_disposer_defeat_end) {
    if (obj8(g, OBJ_PARAM) == 0u) {
        set_ram8(g, WRAM_FINAL_STAGE, 1u);
        add_ram8(g, WRAM_STAGE_END, 1);
    }
    remove_object(g);
}

ROUTINE(press_disposer_spawn_part) {
    uint16_t second = g->y;
    find_enemy_slot(g);
    uint8_t index = 0u;
    if (!g->z) {
        index = second;
    } else {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x5Au);
        set_near8(g, g->x + OBJ_PARAM, second);
        set_near8(g, g->x + OBJ_SUB_STATE, (near8(g, g->x + OBJ_PARAM) + 2u) << 1);
        set_near16(g, g->x + 0x3Eu, g->dp);
        index = near8(g, g->x + OBJ_PARAM);
    }
    g->y = index;
}

ROUTINE(press_disposer_spawn_junk) {
    uint16_t second = g->y;
    if (ram8(g, 0x1CD96u) == 0u || ram8(g, 0x1CD97u) != 0u) {
        find_enemy_shot_slot(g);
        if (g->z) {
            set_near8(g, g->x, near8(g, g->x) + 1u);
            set_near8(g, g->x + OBJ_TYPE, 0x1Bu);
            set_near8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
            set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
            set_near8(g, g->x + OBJ_ATTR, (obj8(g, OBJ_ATTR) | obj8(g, 0x38u)) & 0xEFu);
            set_near8(g, g->x + OBJ_PARAM, 2u);
            set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X));
            set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y));
            set_near16(g, g->x + 0x3Eu, g->dp);
            set_ram8(g, 0x1CD91u, ram8(g, 0x1CD91u) | 1u);
            set_near8(g, g->x + 0x35u, 1u);
            set_ram16(g, 0x1CD92u, g->x);
            g->y = (uint8_t)second;
        }
    }
}

ROUTINE(press_disposer_note_second_junk_unused) {
    set_ram8(g, PRESS_JUNK_SEEN, ram8(g, PRESS_JUNK_SEEN) | 2u);
    set_near8(g, g->x + JUNK_NUMBER, 2u);
    set_ram16(g, PRESS_SECOND_JUNK, g->x);
}

ROUTINE(press_disposer_spawn_glob) {
    uint16_t second = g->y;
    find_enemy_shot_slot(g);
    uint16_t index = 0u;
    if (!g->z) {
        index = second;
    } else {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x1Bu);
        set_near8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
        set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
        set_near8(g, g->x + OBJ_ATTR, obj8(g, 0x38u) + 2u);
        set_near8(g, g->x + OBJ_PARAM, 0u);
        set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X) - 8u);
        set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y));
        set_near16(g, g->x + 0x3Eu, g->dp);
        play_sound_centred(g, 0x42u);
        index = (uint8_t)second;
    }
    g->y = index;
}

ROUTINE(press_disposer_spawn_flood) {
    uint16_t second = g->y;
    find_enemy_shot_slot(g);
    uint8_t index = 0u;
    if (!g->z) {
        index = second;
    } else {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x1Bu);
        set_near8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
        set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
        set_near8(g, g->x + OBJ_ATTR, (obj8(g, 0x38u) + 2u) | 0x30u);
        set_near8(g, g->x + OBJ_PARAM, 4u);
        set_near16(g, g->x + OBJ_X, 0x16B5u);
        set_near16(g, g->x + OBJ_Y, 0x0694u);
        set_near16(g, g->x + 0x3Eu, g->dp);
        index = second;
    }
    g->y = index;
}

ROUTINE(press_disposer_place_part) {
    set_obj8(g, OBJ_ATTR, 0x39u);
    set_obj8(g, 0x38u, 0x39u);
    set_obj16(g, OBJ_X, ram16(g, WRAM_CAMERA_X) + rom16(g, PRESS_DISPOSER_PLACE_PART_DATA + (uint8_t)(obj8(g, OBJ_PARAM) << 2)));
    set_obj16(g, OBJ_Y, ram16(g, WRAM_CAMERA_Y) + rom16(g, PRESS_DISPOSER_PLACE_PART_DATA_2 + (uint8_t)(obj8(g, OBJ_PARAM) << 2)));
    g->y = (uint8_t)(obj8(g, OBJ_PARAM) << 2);
}

ROUTINE(press_disposer_crane_turn_at_ends) {
    if ((int16_t)(obj8(g, OBJ_X) - 0x0028u) < 0) {
        set_obj16(g, OBJ_X, (obj16(g, OBJ_X) & 0xFF00u) + 0x0028u);
    } else {
        if ((int16_t)(obj8(g, OBJ_X) - 0x0080u) < 0) {
            return;
        }
        set_obj16(g, OBJ_X, (obj16(g, OBJ_X) & 0xFF00u) + 0x0080u);
    }
    set_obj16(g, OBJ_X_SPEED, 0u - obj16(g, OBJ_X_SPEED));
    press_disposer_check_crane_blocked(g);
    if (g->z) {
        set_obj8(g, OBJ_STEP, 2u);
        set_obj8(g, 0x39u, 0x1Eu);
        set_obj8(g, 0x3Au, 0u);
    }
}

ROUTINE(press_disposer_end_part) {
    set_obj8(g, OBJ_STATE, 4u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
    set_obj8(g, 0x3Bu, 4u);
}

static bool someone_is_on_the_right(Game *g) {
    if ((int16_t)(ram16(g, WRAM_PLAYER_X) - 0x16D0u) >= 0) {
        return (int16_t)(ram16(g, WRAM_PLAYER_Y) - 0x0680u) >= 0;
    }
    return (int16_t)(near16(g, ram16(g, PRESS_FIRST_JUNK) + OBJ_X) - 0x16C0u) >= 0;
}

static bool may_slam(Game *g) {
    uint8_t order = ram8(g, PRESS_ORDER);
    if (ram8(g, PRESS_FLOODED) != 0u || order == ORDER_SPITTER_STOP || order == ORDER_HAND_STOP) {
        return false;
    }
    if (order == ORDER_SPITTER_LOST) {
        set_ram8(g, PRESS_SPITTER_BROKEN, 1u);
        set_ram8(g, PRESS_ORDER, ORDER_HAND_STOP);
        return false;
    }
    if (ram8(g, PRESS_SPITTER_BROKEN) != 0u) {
        return true;
    }
    if (!someone_is_on_the_right(g)) {
        return false;
    }
    if (order == ORDER_HAND) {
        set_ram8(g, PRESS_ORDER, ORDER_HAND_STOP);
        return false;
    }
    if (order == ORDER_SPIT) {
        set_ram8(g, PRESS_ORDER, ORDER_SPITTER_STOP);
        return false;
    }
    return true;
}

ROUTINE(press_disposer_check_slam) {
    bool slam = may_slam(g);
    if (slam) {
        set_ram8(g, PRESS_ORDER, ORDER_SLAM);
    }
    g->z = !slam;
}

ROUTINE(press_disposer_move_body) {
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_Y, ram16(g, WRAM_BACK_LAYER_OFFSET_Y) - rom16(g, PRESS_DISPOSER_MOVE_BODY_DATA + ((obj8(g, OBJ_STEP) >> 2) & 2u)));
    set_obj16(g, OBJ_Y, obj16(g, OBJ_Y) + rom16(g, PRESS_DISPOSER_MOVE_BODY_DATA + ((obj8(g, OBJ_STEP) >> 2) & 2u)));
    g->y = (obj8(g, OBJ_STEP) >> 2) & 2u;
}

ROUTINE(press_disposer_change_floor_blocks) {
    set_ram16(g, 0x002Cu, ram16(g, WRAM_CAMERA_X) + 0x0018u);
    set_ram16(g, 0x002Eu, ram16(g, WRAM_CAMERA_Y) + 0x00C8u);
    set_a8(g, (uint8_t)g->y);
    change_blocks_at(g);
}

ROUTINE(press_disposer_crush_player) {
    uint8_t damage = obj8(g, OBJ_DAMAGE);
    set_obj8(g, OBJ_DAMAGE, 0x20u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)PRESS_DISPOSER_CRUSH_PLAYER_DATA);
    hurt_player_on_touch(g);
    set_obj8(g, OBJ_DAMAGE, damage);
    set_obj16(g, OBJ_HITBOX, (uint16_t)PRESS_DISPOSER_START_BODY_DATA);
}

ROUTINE(press_disposer_check_crane_blocked) {
    uint8_t index_2 = 0u;
    if (ram8(g, 0x1CD91u) != 0u) {
        uint8_t index_3 = 0u;
        if ((ram8(g, 0x1CD91u) & 1u) != 0u) {
            index_3 = (uint8_t)g->y;
        } else {
            uint16_t index = 0u;
            if ((ram8(g, 0x1CD91u) & 1u) != 0u) {
                index = ram16(g, 0x1CD94u);
            } else {
                index = ram16(g, 0x1CD92u);
            }
            uint16_t value_3 = near16(g, index + OBJ_X) - obj16(g, OBJ_X);
            uint16_t value = 0u;
            if ((value_3 & 0x8000u) == 0u) {
                value = value_3;
            } else {
                uint16_t value_2 = 0u - value_3;
                value = value_2;
            }
            if ((int16_t)(value - 0x0024u) >= 0) {
                index_2 = (uint8_t)g->y;
                g->y = index_2;
                g->z = true;
                return;
            }
            index_3 = (uint8_t)g->y;
        }
        g->y = index_3;
        g->z = false;
        return;
    }
    index_2 = (uint8_t)g->y;
    g->y = index_2;
    g->z = true;
}

ROUTINE(press_disposer_change_hand_blocks) {
    set_ram16(g, 0x002Cu, 0x0FD8u);
    set_ram16(g, 0x002Eu, 0x0518u);
    set_a8(g, (uint8_t)g->y + 0x0Fu);
    change_blocks_at(g);
}

ROUTINE(press_disposer_change_spitter_blocks) {
    set_ram16(g, 0x002Cu, 0x0F90u);
    set_ram16(g, 0x002Eu, 0x0538u);
    set_a8(g, (uint8_t)g->y);
    change_blocks_at(g);
}

ROUTINE(press_disposer_hand_reverse) {
    set_obj16(g, OBJ_Y_SPEED, obj16(g, OBJ_Y_SPEED) ^ 0xFFFFu);
    set_obj16(g, OBJ_X_SPEED, obj16(g, OBJ_X_SPEED) ^ 0xFFFFu);
}

ROUTINE(press_disposer_hand_aim) {
    set_obj16(g, OBJ_X_SPEED, rom16(g, DIRECTION_X_SPEEDS + (uint8_t)((uint8_t)g->a << 2)) << 1);
    set_obj16(g, OBJ_Y_SPEED, rom16(g, DIRECTION_Y_SPEEDS + (uint8_t)((uint8_t)g->a << 2)) << 1);
}

ROUTINE(press_disposer_hand_check_let_go) {
    if ((int16_t)(ram8(g, WRAM_PLAYER_X) - 0x00C8u) < 0) {
        g->z = true;
        return;
    }
    player_release_grab(g);
    set_obj8(g, 0x35u, 0u);
    g->z = false;
}

ROUTINE(press_disposer_hand_move_player) {
    set_ram16(g, WRAM_PLAYER_X, obj16(g, OBJ_X));
    set_ram16(g, WRAM_PLAYER_Y, obj16(g, OBJ_Y));
}

ROUTINE(press_disposer_hand_check_home) {
    if ((int16_t)(obj8(g, OBJ_X) - 0x00D8u) < 0) {
        g->a = 1u;
        g->z = false;
        return;
    }
    set_obj16(g, OBJ_X, ram16(g, WRAM_CAMERA_X) + 0x00D8u);
    set_obj16(g, OBJ_Y, ram16(g, WRAM_CAMERA_Y) + 0x002Bu);
    g->a = (high_byte(obj16(g, OBJ_Y)) << 8) | 0u;
    g->z = true;
}

ROUTINE(press_disposer_spawn_chain_link) {
    uint16_t second = g->y;
    find_enemy_slot(g);
    uint16_t slot = g->x;
    if (g->z) {
        set_near8(g, slot, near8(g, slot) + 1u);
        set_near8(g, slot + OBJ_TYPE, 0x67u);
        set_near8(g, slot + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
        set_near8(g, slot + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
        set_near8(g, slot + OBJ_ATTR, obj8(g, OBJ_ATTR));
        set_near8(g, slot + OBJ_SUB_STATE, 0u);
        press_disposer_set_chain_link_speed(g);
        set_near16(g, slot + OBJ_X, obj16(g, OBJ_X));
        set_near16(g, slot + OBJ_Y, obj16(g, OBJ_Y));
        set_near16(g, slot + 0x3Eu, g->dp);
    }
    g->y = (uint8_t)second;
}

ROUTINE(press_disposer_set_chain_link_speed) {
    if ((uint8_t)g->y == 0u) {
        set_near16(g, g->x + OBJ_X_SPEED, (((obj16(g, OBJ_X_SPEED) >> 1) | 0x8000u) >> 1) | 0x8000u);
        bool flag = false;
        if ((obj16(g, OBJ_Y_SPEED) & 0x8000u) == 0u) {
            flag = false;
        } else {
            flag = true;
        }
        bool flag_2 = false;
        if ((((obj16(g, OBJ_Y_SPEED) >> 1) | ((flag ? 1u : 0u) << 15)) & 0x8000u) == 0u) {
            flag_2 = false;
        } else {
            flag_2 = true;
        }
        set_near16(g, g->x + OBJ_Y_SPEED, (((obj16(g, OBJ_Y_SPEED) >> 1) | ((flag ? 1u : 0u) << 15)) >> 1) | ((flag_2 ? 1u : 0u) << 15));
    } else if ((uint8_t)g->y == 1u) {
        set_near16(g, g->x + OBJ_X_SPEED, (obj16(g, OBJ_X_SPEED) >> 1) | 0x8000u);
        bool flag_3 = false;
        if ((obj16(g, OBJ_Y_SPEED) & 0x8000u) == 0u) {
            flag_3 = false;
        } else {
            flag_3 = true;
        }
        set_near16(g, g->x + OBJ_Y_SPEED, (obj16(g, OBJ_Y_SPEED) >> 1) | ((flag_3 ? 1u : 0u) << 15));
    } else {
        if ((uint8_t)g->y != 2u) {
            set_near16(g, g->x + OBJ_X_SPEED, 0u);
            set_near16(g, g->x + OBJ_Y_SPEED, 0u);
            return;
        }
        set_obj16(g, 0x34u, (obj16(g, OBJ_X_SPEED) >> 1) | 0x8000u);
        set_near16(g, g->x + OBJ_X_SPEED, ((obj16(g, 0x34u) >> 1) | 0x8000u) + obj16(g, 0x34u));
        bool flag_4 = false;
        if ((obj16(g, OBJ_Y_SPEED) & 0x8000u) == 0u) {
            flag_4 = false;
        } else {
            flag_4 = true;
        }
        set_obj16(g, 0x34u, (obj16(g, OBJ_Y_SPEED) >> 1) | ((flag_4 ? 1u : 0u) << 15));
        bool flag_5 = false;
        if ((obj16(g, 0x34u) & 0x8000u) == 0u) {
            flag_5 = false;
        } else {
            flag_5 = true;
        }
        set_near16(g, g->x + OBJ_Y_SPEED, ((obj16(g, 0x34u) >> 1) | ((flag_5 ? 1u : 0u) << 15)) + obj16(g, 0x34u));
    }
}

ROUTINE(press_disposer_crush_junk) {
    if (ram8(g, 0x1CD91u) != 0u && (int16_t)(obj8(g, OBJ_Y) - 0x0070u) >= 0 && (int16_t)(near8(g, ram16(g, 0x1CD92u) + OBJ_X) - 0x00C8u) >= 0) {
        set_near16(g, ram16(g, 0x1CD92u) + 0x37u, near16(g, ram16(g, 0x1CD92u) + 0x37u) + 1u);
    }
}

ROUTINE(press_disposer_follow_body) {
    set_ram16(g, 0u, near16(g, obj16(g, 0x3Eu) + OBJ_Y) - near16(g, obj16(g, 0x3Eu) + OBJ_LAST_Y));
    set_obj16(g, OBJ_Y, obj16(g, OBJ_Y) + ram16(g, 0u));
    g->y = (uint8_t)g->y;
}

ROUTINE(press_disposer_spawn_spitter_debris) {
    set_a8(g, 0x0Du);
    spawn_debris_piece(g);
    set_a8(g, 0x0Cu);
    spawn_debris_piece(g);
    set_a8(g, 0x0Cu);
    spawn_debris_piece(g);
    set_a8(g, 0x0Cu);
    spawn_debris_piece(g);
}

ROUTINE(press_disposer_spawn_spitter_segment) {
    uint16_t second = g->y;
    find_enemy_slot(g);
    uint16_t slot = g->x;
    if (g->z) {
        set_near8(g, slot, near8(g, slot) + 1u);
        set_near8(g, slot + OBJ_TYPE, 0x68u);
        set_near8(g, slot + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
        set_near8(g, slot + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
        set_near8(g, slot + OBJ_ATTR, obj8(g, OBJ_ATTR));
        set_near8(g, slot + OBJ_SUB_STATE, 4u);
        set_near8(g, slot + OBJ_PARAM, second);
        press_disposer_place_spitter_segment(g);
        set_near16(g, slot + 0x3Eu, g->dp);
    }
}

ROUTINE(press_disposer_place_spitter_segment) {
    set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X) + rom16(g, PRESS_DISPOSER_PLACE_SPITTER_SEGMENT_DATA + (uint16_t)((uint8_t)g->y << 2)));
    set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y) + rom16(g, PRESS_DISPOSER_PLACE_SPITTER_SEGMENT_DATA_2 + (uint16_t)((uint8_t)g->y << 2)));
}

ROUTINE(press_disposer_set_up_room) {
    set_ram8(g, WRAM_SECTION_DATA + 1u, 1u);
    start_load_section_tiles_long(g);
    uint16_t own_page = g->dp;
    g->dp = 0u;
    set_ram8(g, WRAM_DRAW_COUNTS + 10u, 0x70u);
    start_load_graphics_set_long(g);
    g->dp = own_page;
    set_ram8(g, WRAM_FIXED_RED, 0xE0u);
    reg_write8(g, WH0, 0xFFu);
    reg_write8(g, WH1, 0u);
    g->x = 0u;
    g->y = 0x0054u;
    load_palette_set_at(g);
    set_ram8(g, WRAM_MESSAGE_STATE, ram8(g, WRAM_MESSAGE_STATE) | 0x80u);
    set_ram8(g, WRAM_WINDOW_BG34, 2u);
    set_ram8(g, WRAM_COLOUR_SELECT, 2u);
    set_ram8(g, WRAM_COLOUR_MATH, 0x7Fu);
    set_ram8(g, WRAM_WINDOW_MAIN, 4u);
    reg_write8(g, TMW, 4u);
    set_ram8(g, WRAM_WINDOW_SUB, 4u);
    reg_write8(g, TSW, 4u);
    set_ram8(g, WRAM_HDMA_ENABLE, 3u);
    set_ram8(g, WRAM_MAIN_LAYERS, 0x13u);
    set_ram8(g, WRAM_SUB_LAYERS, 0x13u);
    set_ram16(g, WRAM_MESSAGE_FLAGS + 2u, 0x0070u);
    set_ram16(g, WRAM_BG3_Y, 0u);
    set_ram16(g, WRAM_BG3_X, 0u);
    uint8_t own_bank = g->db;
    copy_bytes(g, 0x000000u + 0x08EDu, 0x060000u + (uint16_t)PRESS_DISPOSER_SET_UP_ROOM_DATA, 0x000Eu);
    g->db = 0u;
    copy_bytes(g, 0x7F0000u + 0xD000u, 0x060000u + (uint16_t)PRESS_DISPOSER_SET_UP_ROOM_DATA_2, 0x001Au);
    g->db = 0x7Fu;
    g->db = own_bank;
    uint16_t index = 0x0028u;
    do {
        set_ram16(g, 0x1D040u + index, 0xFFFFu);
        set_ram16(g, 0x1D080u + index, 0xFFFFu);
        set_ram16(g, 0x1D0C0u + index, 0u);
        set_ram16(g, 0x1D100u + index, 0u);
        index = index - 2u;
    } while ((index & 0x8000u) == 0u);
    set_ram8(g, 0x08EDu, 0u);
    set_ram8(g, 0x08F4u, 0u);
}

ROUTINE(press_disposer_blink_body) {
    if (obj8(g, 0x37u) == 0u) {
        set_ram8(g, WRAM_MAIN_LAYERS, ram8(g, WRAM_MAIN_LAYERS) | 2u);
        return;
    }
    set_ram8(g, WRAM_MAIN_LAYERS, ram8(g, WRAM_MAIN_LAYERS) ^ 2u);
}
