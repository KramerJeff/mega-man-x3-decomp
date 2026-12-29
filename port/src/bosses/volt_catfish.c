#include "helpers.h"

#define CATFISH_BLINK_TIMER 0x37u
#define CATFISH_LOOK 0x38u
#define CATFISH_TIMER 0x39u
#define PLAYER_CAUGHT_IN_NET 0x74u

ROUTINE(update_volt_catfish) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: volt_catfish_start(g); break;
    case 2u: volt_catfish_run(g); break;
    case 4u: volt_catfish_defeat(g); break;
    case 6u: volt_catfish_caught(g); break;
    case 8u: volt_catfish_resume(g); break;
    case 0x0Au: volt_catfish_stunned(g); break;
    default: break;
    }
}

ROUTINE(volt_catfish_caught) {
    if ((obj8(g, 0x33u) & 0x80u) == 0u) {
        add_obj8(g, OBJ_INVULNERABLE, -1);
        if (obj8(g, OBJ_INVULNERABLE) != 0u) {
            volt_catfish_run(g);
            return;
        }
    }
    run_gravity_well_catch(g);
}

ROUTINE(volt_catfish_resume) {
    set_obj8(g, OBJ_STATE, 2u);
    volt_catfish_run(g);
}

ROUTINE(volt_catfish_stunned) {
    run_enemy_stun_undrawn(g);
    if (obj8(g, OBJ_STATE) != 4u) {
        volt_catfish_run(g);
        return;
    }
    set_obj8(g, OBJ_STATE, 4u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
    set_obj8(g, 0x3Au, 0u);
    set_obj8(g, OBJ_ATTR, (obj8(g, OBJ_ATTR) & 0x40u) | obj8(g, 0x38u));
    start_anim(g, 0x10u);
    set_ram8(g, WRAM_SCENE_VARS + 1u, obj8(g, OBJ_STATE));
    set_ram8(g, WRAM_SCENE_VARS + 2u, obj8(g, OBJ_SUB_STATE));
    set_ram8(g, WRAM_SCENE_VARS + 3u, obj8(g, OBJ_STEP));
    draw_on_screen(g);
    step_anim(g);
    load_frame_tiles(g);
}

ROUTINE(volt_catfish_start) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: volt_catfish_start_check_beaten(g); break;
    case 2u: volt_catfish_start_set_up(g); break;
    case 4u: volt_catfish_intro(g); break;
    default: break;
    }
}

ROUTINE(volt_catfish_start_check_beaten) {
    uint16_t second = g->y;
    check_stage_12(g);
    uint8_t index_2 = 0u;
    if (g->z) {
        if (ram8(g, WRAM_PLAYER_SUB_STATE) != 0u) {
            index_2 = second;
            g->y = index_2;
            return;
        }
    } else if ((ram8(g, WRAM_WEAPON_ENERGY + 4u) & 0x40u) != 0u) {
        volt_catfish_defeat_end(g);
        return;
    }
    player_enter_door(g);
    set_ram8(g, WRAM_SCENE_VARS + 1u, 0u);
    set_ram8(g, WRAM_SCENE_VARS + 2u, 0u);
    set_ram8(g, WRAM_SCENE_VARS + 3u, 0u);
    set_obj8(g, OBJ_SUB_STATE, 2u);
    set_a8(g, 0x5Cu);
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
        set_ram8(g, WRAM_SECTION_DATA, 8u);
        start_load_section_sprites_long(g);
        index_2 = index;
    }
    g->y = index_2;
}

ROUTINE(volt_catfish_start_set_up) {
    if (ram8(g, WRAM_GAME_SUB_STEP + 6u) != 0u) {
        return;
    }
    init_object(g);
    set_ram8(g, WRAM_SCENE_VARS + 4u, obj8(g, OBJ_WEAKNESS));
    set_obj8(g, OBJ_HEALTH, 0u);
    set_obj8(g, 0x3Bu, 0u);
    set_obj8(g, 0x37u, 0u);
    set_obj8(g, OBJ_DAMAGE, 2u);
    set_obj8(g, OBJ_LAYER, 6u);
    set_obj8(g, OBJ_ATTR, 0x29u);
    set_obj8(g, 0x38u, 0x29u);
    object_face_player(g);
    set_obj16(g, OBJ_X, ram16(g, WRAM_CAMERA_X) + 0x00D0u);
    set_obj16(g, OBJ_Y, ram16(g, WRAM_CAMERA_Y) - 0x0020u);
    set_obj16(g, OBJ_Y_SPEED, 0xFD00u);
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_TILE_SET, (uint16_t)VOLT_CATFISH_FRAME_TILES);
    set_obj16(g, OBJ_HITBOX, (uint16_t)VOLT_CATFISH_START_SET_UP_DATA);
    set_ram16(g, WRAM_BOSS_OBJECT, g->dp);
    set_obj8(g, OBJ_SUB_STATE, 4u);
    set_obj8(g, OBJ_STEP, 0u);
    set_obj8(g, OBJ_STATE, 0u);
    g->a = (high_byte(g->dp) << 8) | 4u;
    volt_catfish_intro(g);
}

ROUTINE(volt_catfish_intro) {
    g->x = obj8(g, OBJ_STEP);
    switch (obj8(g, OBJ_STEP)) {
    case 0u: volt_catfish_intro_begin(g); break;
    case 2u: volt_catfish_intro_drop(g); break;
    case 4u: volt_catfish_intro_land(g); break;
    case 6u: volt_catfish_intro_pose(g); break;
    case 8u: volt_catfish_intro_fill_health(g); break;
    default: break;
    }
    draw_on_screen(g);
    step_anim(g);
    load_frame_tiles(g);
}

ROUTINE(volt_catfish_intro_begin) {
    start_anim(g, 4u);
    set_obj8(g, OBJ_STEP, 2u);
}

ROUTINE(volt_catfish_intro_drop) {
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
            set_obj8(g, 0x39u, 0x14u);
            start_anim(g, 7u);
            index = (uint8_t)g->y;
        }
    }
    g->y = index;
}

ROUTINE(volt_catfish_intro_land) {
    if (obj8(g, 0x39u) != 0u) {
        add_obj8(g, 0x39u, -1);
        return;
    }
    start_anim(g, 2u);
    set_obj8(g, OBJ_STEP, 6u);
}

ROUTINE(volt_catfish_intro_pose) {
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u) {
        set_obj8(g, OBJ_STEP, 8u);
        set_obj8(g, 0x39u, 2u);
    }
}

ROUTINE(volt_catfish_intro_fill_health) {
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
        set_obj8(g, OBJ_SUB_STATE, 2u);
        set_obj8(g, OBJ_STEP, 0u);
        set_obj8(g, 0x39u, 0x1Eu);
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

static void start_defeat(Game *g) {
    set_obj8(g, OBJ_STATE, 4u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
    set_obj8(g, 0x3Au, 0u);
    set_obj8(g, OBJ_ATTR, (obj8(g, OBJ_ATTR) & 0x40u) | obj8(g, CATFISH_LOOK));
    start_anim(g, 0x10u);
}

static void start_flinch(Game *g) {
    set_obj8(g, CATFISH_TIMER, 0x3Cu);
    set_obj8(g, OBJ_SUB_STATE, 0x0Au);
    set_obj8(g, OBJ_STEP, 0u);
    start_anim(g, 0x10u);
}

static void show_hit(Game *g) {
    play_sound_here(g, 0x21u);
    set_obj8(g, CATFISH_BLINK_TIMER, 0x3Cu);
    set_obj8(g, OBJ_WEAKNESS, 1u);
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xF1u);
}

static void take_drill_hit(Game *g) {
    volt_catfish_check_tornado_fang_hit(g);
    if (!g->c) {
        return;
    }
    for (uint8_t damage = 0u; damage < 2u; damage++) {
        add_obj8(g, OBJ_HEALTH, -1);
        if (obj8(g, OBJ_HEALTH) == 0u) {
            start_defeat(g);
            return;
        }
    }
    start_flinch(g);
    show_hit(g);
}

static void react_to_shots(Game *g) {
    take_shot_hits(g);
    if (g->n) {
        start_defeat(g);
    } else if (g->v) {
        take_drill_hit(g);
    } else if (!g->z) {
        volt_catfish_check_tornado_fang_hit(g);
        if (g->c) {
            start_flinch(g);
        }
        show_hit(g);
    } else if (obj8(g, OBJ_HEALTH) == 0u) {
        start_defeat(g);
    } else if (ram8(g, WRAM_PLAYER_SUB_STATE) != PLAYER_CAUGHT_IN_NET) {
        hurt_player_on_touch(g);
    }
}

ROUTINE(volt_catfish_run) {
    end_if_player_dead(g);
    blink_boss_after_hit(g);
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: volt_catfish_rest(g); break;
    case 2u: volt_catfish_hop(g); break;
    case 4u: volt_catfish_spit_spark(g); break;
    case 6u: volt_catfish_net(g); break;
    case 8u: volt_catfish_charge_up(g); break;
    case 0x0Au: volt_catfish_flinch(g); break;
    default: break;
    }
    react_to_shots(g);
    set_ram8(g, WRAM_SCENE_VARS + 1u, obj8(g, OBJ_STATE));
    set_ram8(g, WRAM_SCENE_VARS + 2u, obj8(g, OBJ_SUB_STATE));
    set_ram8(g, WRAM_SCENE_VARS + 3u, obj8(g, OBJ_STEP));
    draw_on_screen(g);
    step_anim(g);
    load_frame_tiles(g);
}

ROUTINE(volt_catfish_check_tornado_fang_hit) {
    if (ram8(g, WRAM_HIT_SHOT_TYPE) != 0x0Eu && ram8(g, WRAM_HIT_SHOT_TYPE) != 0x17u) {
        g->c = false;
        return;
    }
    g->c = true;
}

ROUTINE(volt_catfish_rest) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: volt_catfish_rest_begin(g); break;
    case 2u: volt_catfish_rest_wait(g); break;
    default: break;
    }
}

ROUTINE(volt_catfish_rest_begin) {
    set_obj8(g, 0x39u, 0x3Cu);
    set_obj8(g, OBJ_STEP, 2u);
}

ROUTINE(volt_catfish_rest_wait) {
    add_obj8(g, 0x39u, -1);
    if ((obj8(g, 0x39u) & 0x80u) != 0u) {
        if (ram8(g, WRAM_PLAYER_SUB_STATE) == 0x74u) {
            set_obj8(g, OBJ_SUB_STATE, 0u);
            set_obj8(g, OBJ_STEP, 0u);
            return;
        }
        set_obj8(g, OBJ_STEP, 0u);
        set_obj8(g, 0x3Cu, 0u);
        if ((int8_t)(obj8(g, OBJ_HEALTH) - 0x10u) >= 0) {
            set_obj8(g, OBJ_SUB_STATE, 2u);
            return;
        }
        set_obj8(g, OBJ_SUB_STATE, 8u);
    }
}

ROUTINE(volt_catfish_hop) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: volt_catfish_hop_begin(g); break;
    case 2u: volt_catfish_hop_crouch(g); break;
    case 4u: volt_catfish_hop_fly(g); break;
    case 6u: volt_catfish_hop_land(g); break;
    default: break;
    }
}

ROUTINE(volt_catfish_hop_begin) {
    object_face_player(g);
    set_obj16(g, OBJ_Y_SPEED, 0x0600u);
    set_obj16(g, OBJ_X_SPEED, 0x0200u);
    if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
        set_obj8(g, OBJ_X_SPEED + 1u, 0xFEu);
    }
    set_obj8(g, OBJ_Y_ACCEL, 0x40u);
    set_obj8(g, OBJ_STEP, 2u);
    set_obj8(g, 0x3Du, 2u);
    set_obj8(g, 0x3Au, 2u);
    g->a = 0x0204u;
    set_anim(g);
}

ROUTINE(volt_catfish_hop_crouch) {
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        move_brake_both(g);
        set_obj8(g, OBJ_STEP, 4u);
        start_anim(g, 4u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(volt_catfish_hop_fly) {
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 1u);
    uint8_t index = 0u;
    if (obj8(g, 0x3Du) != 0u) {
        index = (uint8_t)g->y;
    } else if ((obj8(g, OBJ_Y_SPEED + 1u) & 0x80u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        add_obj8(g, 0x3Du, 1);
        start_anim(g, 5u);
        index = (uint8_t)g->y;
    }
    move_brake_both(g);
    g->y = index;
    collide_terrain(g);
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 7u) != 0u) {
        if ((obj8(g, OBJ_TERRAIN_TOUCH) & 4u) != 0u) {
            volt_catfish_spawn_landing_dust(g);
            add_obj8(g, 0x3Au, -1);
            if (obj8(g, 0x3Au) == 0u) {
                set_obj8(g, OBJ_STEP, 6u);
                set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0u);
                start_anim(g, 7u);
                return;
            }
            set_obj8(g, OBJ_Y_SPEED + 1u, 3u);
            set_obj8(g, OBJ_Y_SPEED, 0u);
            set_obj8(g, OBJ_STEP, 4u);
            start_anim(g, 6u);
            return;
        }
        set_obj8(g, OBJ_X_SPEED, 0u);
        set_obj8(g, OBJ_X_SPEED + 1u, 0u);
    }
}

ROUTINE(volt_catfish_hop_land) {
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, OBJ_STEP, 0u);
        object_face_player(g);
        start_anim(g, 0u);
        uint16_t second = g->y;
        random(g);
        set_obj8(g, OBJ_SUB_STATE, (((uint8_t)g->a & 1u) + 2u) << 1);
        set_obj8(g, OBJ_STEP, 0u);
        index = second;
    }
    g->y = index;
}

ROUTINE(volt_catfish_spit_spark) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: volt_catfish_spit_spark_begin(g); break;
    case 2u: volt_catfish_spit_spark_fire(g); break;
    case 4u: volt_catfish_spit_spark_end(g); break;
    default: break;
    }
}

ROUTINE(volt_catfish_spit_spark_begin) {
    set_obj8(g, 0x39u, 0x3Cu);
    set_obj8(g, OBJ_STEP, 2u);
    start_anim(g, 8u);
}

ROUTINE(volt_catfish_spit_spark_fire) {
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x40u) != 0u) {
        volt_catfish_spawn_running_spark(g);
        set_obj8(g, OBJ_STEP, 4u);
    }
}

ROUTINE(volt_catfish_spit_spark_end) {
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, OBJ_STEP, 0u);
        set_obj8(g, OBJ_SUB_STATE, 0u);
        start_anim(g, 0u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(volt_catfish_net) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: volt_catfish_net_begin(g); break;
    case 2u: volt_catfish_net_fire_first_three(g); break;
    case 4u: volt_catfish_net_wait_for_first_three(g); break;
    case 6u: volt_catfish_net_fire_second_three(g); break;
    case 8u: volt_catfish_net_wait_for_second_three(g); break;
    case 0x0Au: volt_catfish_net_pull_in(g); break;
    case 0x0Cu: volt_catfish_net_end(g); break;
    default: break;
    }
}

ROUTINE(volt_catfish_net_begin) {
    object_face_player(g);
    if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
        if ((obj8(g, OBJ_X) & 0x80u) == 0u) {
            set_obj8(g, OBJ_SUB_STATE, 2u);
            set_obj8(g, OBJ_STEP, 0u);
            return;
        }
    } else if ((obj8(g, OBJ_X) & 0x80u) != 0u) {
        set_obj8(g, OBJ_SUB_STATE, 2u);
        set_obj8(g, OBJ_STEP, 0u);
        return;
    }
    set_obj8(g, OBJ_STEP, 2u);
    set_obj8(g, 0x3Du, 0u);
    set_obj8(g, 0x3Cu, 0u);
    start_anim(g, 9u);
}

ROUTINE(volt_catfish_net_fire_first_three) {
    uint16_t second = g->y;
    uint8_t index = 0u;
    if (obj8(g, 0x3Du) == 0u) {
        if ((obj8(g, OBJ_FRAME_FLAGS) & 0x40u) == 0u) {
            index = (uint8_t)g->y;
            g->y = index;
            return;
        }
        play_sound_here(g, 0x3Cu);
        add_obj8(g, 0x3Du, 1);
        volt_catfish_spawn_first_net_balls(g);
    }
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        index = second;
    } else {
        set_obj8(g, OBJ_STEP, 4u);
        set_obj8(g, 0x3Du, 0u);
        start_anim(g, 0u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(volt_catfish_net_wait_for_first_three) {
    uint8_t index = 0u;
    if ((obj8(g, 0x3Cu) & 1u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, OBJ_STEP, 6u);
        start_anim(g, 8u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(volt_catfish_net_fire_second_three) {
    uint16_t second = g->y;
    uint8_t index = 0u;
    if (obj8(g, 0x3Du) == 0u) {
        if ((obj8(g, OBJ_FRAME_FLAGS) & 0x40u) == 0u) {
            index = (uint8_t)g->y;
            g->y = index;
            return;
        }
        play_sound_here(g, 0x3Du);
        add_obj8(g, 0x3Du, 1);
        volt_catfish_spawn_second_net_balls(g);
    }
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        index = second;
    } else {
        set_obj8(g, OBJ_STEP, 8u);
        set_obj8(g, 0x3Du, 0u);
        start_anim(g, 0u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(volt_catfish_net_wait_for_second_three) {
    uint8_t index = 0u;
    if ((obj8(g, 0x3Cu) & 2u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, OBJ_STEP, 0x0Au);
        start_anim(g, 0x0Au);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(volt_catfish_net_pull_in) {
    if ((obj8(g, 0x3Cu) & 4u) == 0u) {
        if ((ram8(g, WRAM_PLAYER_TERRAIN_TOUCH) & 3u) == 0u) {
            if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
                if (ram8(g, WRAM_PLAYER_X) < obj8(g, OBJ_X)) {
                    add_ram8(g, WRAM_PLAYER_X, 1);
                }
            } else if (ram8(g, WRAM_PLAYER_X) >= obj8(g, OBJ_X)) {
                add_ram8(g, WRAM_PLAYER_X, -1);
            }
        }
        return;
    }
    set_obj8(g, OBJ_STEP, 0x0Cu);
    play_sound_here(g, 0x3Eu);
    volt_catfish_spawn_shock_pair(g);
    start_anim(g, 0x0Cu);
}

ROUTINE(volt_catfish_net_end) {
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

ROUTINE(volt_catfish_charge_up) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: volt_catfish_charge_up_begin(g); break;
    case 2u: volt_catfish_charge_up_crouch(g); break;
    case 4u: volt_catfish_charge_up_jump_to_middle(g); break;
    case 6u: volt_catfish_charge_up_call_lightning(g); break;
    case 8u: volt_catfish_charge_up_struck(g); break;
    case 0x0Au: volt_catfish_charge_up_make_guards(g); break;
    case 0x0Cu: volt_catfish_charge_up_throw_sparks(g); break;
    case 0x0Eu: volt_catfish_charge_up_begin_dash(g); break;
    case 0x10u: volt_catfish_charge_up_dash(g); break;
    default: break;
    }
}

ROUTINE(volt_catfish_charge_up_begin) {
    if ((obj8(g, OBJ_X) & 0x80u) != 0u) {
        set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xBFu);
    } else {
        set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | 0x40u);
    }
    set_ram16(g, 0u, (ram16(g, WRAM_CAMERA_X) + 0x0080u) - obj16(g, OBJ_X));
    set_obj16(g, OBJ_X_SPEED, (ram16(g, 0u) << 2) + ram16(g, 0u));
    set_obj16(g, OBJ_Y_SPEED, 0x0700u);
    set_obj8(g, OBJ_Y_ACCEL, 0x40u);
    set_obj8(g, OBJ_STEP, 2u);
    g->a = 0x0703u;
    set_anim(g);
}

ROUTINE(volt_catfish_charge_up_crouch) {
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        return;
    }
    set_obj8(g, 0x3Du, 0u);
    set_obj8(g, OBJ_STEP, 4u);
    start_anim(g, 4u);
    volt_catfish_charge_up_jump_to_middle(g);
}

ROUTINE(volt_catfish_charge_up_jump_to_middle) {
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 1u);
    uint8_t index = 0u;
    if (obj8(g, 0x3Du) != 0u) {
        index = (uint8_t)g->y;
    } else if ((obj8(g, OBJ_Y_SPEED + 1u) & 0x80u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        add_obj8(g, 0x3Du, 1);
        start_anim(g, 5u);
        index = (uint8_t)g->y;
    }
    move_brake_both(g);
    g->y = index;
    collide_terrain(g);
    uint8_t index_2 = 0u;
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 4u) == 0u) {
        index_2 = (uint8_t)g->y;
    } else {
        set_a8(g, 0x0Au);
        g->x = 1u;
        g->y = 1u;
        start_shake_y_with(g);
        set_obj8(g, OBJ_STEP, 6u);
        set_obj8(g, 0x3Du, 0u);
        start_anim(g, 7u);
        index_2 = (uint8_t)g->y;
    }
    g->y = index_2;
}

ROUTINE(volt_catfish_charge_up_call_lightning) {
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, OBJ_STEP, 8u);
        volt_catfish_spawn_lightning(g);
        set_obj8(g, 0x39u, 0x14u);
        play_sound_centred(g, 0x74u);
        start_anim(g, 0x0Cu);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(volt_catfish_charge_up_struck) {
    add_obj8(g, 0x39u, -1);
    uint8_t index = 0u;
    if (obj8(g, 0x39u) != 0u) {
        index = (uint8_t)g->y;
    } else {
        play_sound_centred(g, 0x70u);
        set_obj8(g, OBJ_STEP, 0x0Au);
        set_obj8(g, OBJ_WEAKNESS, 0x0Du);
        set_ram8(g, WRAM_SCENE_VARS + 4u, 0x0Du);
        set_obj8(g, 0x3Du, 0u);
        start_anim(g, 0x0Eu);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(volt_catfish_charge_up_make_guards) {
    volt_catfish_flash_colours(g);
    if (obj8(g, 0x3Du) != 0u) {
        add_obj8(g, 0x39u, -1);
        if (obj8(g, 0x39u) == 0u) {
            play_sound_centred(g, 0x71u);
            set_obj8(g, OBJ_STEP, 0x0Cu);
            set_obj8(g, 0x3Au, 8u);
            set_obj8(g, 0x39u, 0x28u);
            set_a8(g, 0x28u);
            g->x = 3u;
            g->y = 1u;
            start_shake_y_with(g);
            start_anim(g, 0x0Fu);
        }
    } else if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u) {
        set_obj8(g, 0x39u, 0x14u);
        add_obj8(g, 0x3Du, 1);
        volt_catfish_spawn_guards(g);
    }
}

ROUTINE(volt_catfish_charge_up_throw_sparks) {
    volt_catfish_flash_colours(g);
    if (obj8(g, 0x39u) != 0u) {
        add_obj8(g, 0x39u, -1);
        if ((obj8(g, 0x39u) & 0x0Fu) == 0u) {
            volt_catfish_spawn_thrown_spark(g);
        }
        return;
    }
    play_sound_centred(g, 0x48u);
    set_obj8(g, 0x39u, 0x28u);
    add_obj8(g, 0x3Au, -1);
    if (obj8(g, 0x3Au) == 0u) {
        set_obj8(g, OBJ_STEP, 0x0Eu);
        return;
    }
    set_a8(g, 0x28u);
    g->x = 3u;
    g->y = 1u;
    start_shake_y_with(g);
}

ROUTINE(volt_catfish_charge_up_begin_dash) {
    volt_catfish_flash_colours(g);
    object_face_player(g);
    uint8_t value = 0u;
    if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
        value = 0xFDu;
    } else {
        value = 3u;
    }
    set_obj8(g, OBJ_X_SPEED + 1u, value);
    set_obj8(g, OBJ_X_SPEED, 0u);
    set_obj8(g, OBJ_STEP, 0x10u);
    set_obj8(g, OBJ_DAMAGE, 6u);
    start_anim(g, 0x11u);
}

ROUTINE(volt_catfish_charge_up_dash) {
    volt_catfish_flash_colours(g);
    move_object_x(g);
    collide_terrain(g);
    uint8_t index = 0u;
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 3u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, OBJ_ATTR, (obj8(g, OBJ_ATTR) & 0x40u) | obj8(g, 0x38u));
        set_obj8(g, OBJ_DAMAGE, 2u);
        set_obj8(g, OBJ_WEAKNESS, 0x16u);
        set_ram8(g, WRAM_SCENE_VARS + 4u, 0x16u);
        set_obj8(g, OBJ_SUB_STATE, 0u);
        set_obj8(g, OBJ_STEP, 0u);
        start_anim(g, 0u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(volt_catfish_flinch) {
    if (obj8(g, OBJ_STEP) == 0u) {
        if (obj8(g, OBJ_WEAKNESS) == 0x0Du) {
            set_obj8(g, OBJ_ATTR, (obj8(g, OBJ_ATTR) & 0x40u) | obj8(g, 0x38u));
        }
        if (obj8(g, OBJ_FLOOR_SNAP_OFF) != 0u) {
            set_obj8(g, OBJ_X_SPEED, 0u);
            set_obj8(g, OBJ_X_SPEED + 1u, 0u);
            set_obj8(g, OBJ_Y_SPEED, 0u);
            set_obj8(g, OBJ_Y_SPEED + 1u, 0u);
        }
        set_obj8(g, 0x37u, 0xB4u);
        set_obj8(g, 0x39u, 0x3Cu);
        set_obj8(g, OBJ_STEP, 2u);
        return;
    }
    if (obj8(g, OBJ_FLOOR_SNAP_OFF) != 0u) {
        move_brake_both(g);
        collide_terrain(g);
        return;
    }
    add_obj8(g, 0x39u, -1);
    uint8_t index = 0u;
    if (obj8(g, 0x39u) != 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, 0x39u, 0x3Cu);
        set_obj8(g, OBJ_SUB_STATE, 0u);
        set_obj8(g, OBJ_STEP, 0u);
        start_anim(g, 0u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(volt_catfish_defeat) {
    g->x = obj8(g, 0x3Au);
    switch (obj8(g, 0x3Au)) {
    case 0u: volt_catfish_defeat_begin(g); break;
    case 2u: volt_catfish_defeat_explode(g); break;
    case 4u: volt_catfish_defeat_end(g); break;
    default: break;
    }
}

ROUTINE(volt_catfish_defeat_begin) {
    set_obj8(g, OBJ_PARAM, 0u);
    boss_death_begin(g);
}

ROUTINE(volt_catfish_defeat_explode) {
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

ROUTINE(volt_catfish_defeat_end) {
    uint16_t second = g->y;
    check_stage_12(g);
    uint8_t index = 0u;
    if (g->z) {
        end_rematch(g);
        set_ram8(g, WRAM_REMATCHES_WON, ram8(g, WRAM_REMATCHES_WON) | 0x10u);
        index = (uint8_t)g->y;
    } else {
        set_ram8(g, WRAM_WEAPON_ENERGY + 4u, 0xFFu);
        add_ram8(g, WRAM_STAGE_END, 1);
        index = second;
    }
    g->y = index;
    remove_object(g);
}

ROUTINE(volt_catfish_spawn_landing_dust) {
    set_ram16(g, 0u, 0x0018u);
    set_ram16(g, 2u, 0x0018u);
    set_ram16(g, 4u, 0u);
    set_ram16(g, 6u, 0x00C0u);
    spawn_moving_smoke(g);
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) ^ 0x40u);
    spawn_moving_smoke(g);
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) ^ 0x40u);
}

ROUTINE(volt_catfish_flash_colours) {
    set_ram8(g, 0u, (ram8(g, WRAM_FRAME_COUNTER) & 2u) + 0x2Du);
    set_obj8(g, OBJ_ATTR, (obj8(g, OBJ_ATTR) & 0x40u) + ram8(g, 0u));
}

ROUTINE(volt_catfish_spawn_guards) {
    uint16_t second = g->y;
    find_enemy_shot_slot(g);
    uint16_t slot_2 = g->x;
    if (g->z) {
        volt_catfish_init_shot(g);
        set_near8(g, slot_2 + OBJ_PARAM, 0x0Au);
        set_near8(g, slot_2 + 0x3Au, 0u);
        find_enemy_shot_slot(g);
        uint16_t slot = g->x;
        if (g->z) {
            volt_catfish_init_shot(g);
            set_near8(g, slot + OBJ_PARAM, 0x0Au);
            set_near8(g, slot + 0x3Au, 1u);
        }
    }
    g->y = (uint8_t)second;
}

ROUTINE(volt_catfish_spawn_thrown_spark) {
    uint16_t second = g->y;
    find_enemy_shot_slot(g);
    uint16_t slot = g->x;
    if (g->z) {
        volt_catfish_init_shot(g);
        set_near8(g, slot + OBJ_PARAM, 8u);
    }
    g->y = (uint8_t)second;
}

ROUTINE(volt_catfish_spawn_shock_pair) {
    set_obj8(g, 0x39u, 1u);
    do {
        find_enemy_shot_slot(g);
        uint16_t slot = g->x;
        if (!g->z) {
            break;
        }
        volt_catfish_init_shot(g);
        set_near8(g, slot + OBJ_PARAM, 6u);
        set_near8(g, slot + 0x3Au, obj8(g, 0x39u));
        add_obj8(g, 0x39u, -1);
    } while ((obj8(g, 0x39u) & 0x80u) == 0u);
}

ROUTINE(volt_catfish_spawn_running_spark) {
    uint16_t second = g->y;
    find_enemy_shot_slot(g);
    uint16_t slot = g->x;
    if (g->z) {
        volt_catfish_init_shot(g);
        set_near8(g, slot + OBJ_PARAM, 0u);
    }
    g->y = (uint8_t)second;
}

ROUTINE(volt_catfish_spawn_first_net_balls) {
    uint16_t second = g->y;
    set_obj8(g, 0x39u, 2u);
    do {
        find_enemy_shot_slot(g);
        uint16_t slot = g->x;
        if (!g->z) {
            break;
        }
        volt_catfish_init_shot(g);
        set_near8(g, slot + OBJ_PARAM, 2u);
        set_near8(g, slot + 0x3Au, obj8(g, 0x39u));
        add_obj8(g, 0x39u, -1);
    } while ((obj8(g, 0x39u) & 0x80u) == 0u);
    g->y = (uint8_t)second;
}

ROUTINE(volt_catfish_spawn_second_net_balls) {
    uint16_t second = g->y;
    set_obj8(g, 0x39u, 2u);
    do {
        find_enemy_shot_slot(g);
        uint16_t slot = g->x;
        if (!g->z) {
            break;
        }
        volt_catfish_init_shot(g);
        set_near8(g, slot + OBJ_PARAM, 4u);
        set_near8(g, slot + 0x3Au, obj8(g, 0x39u));
        add_obj8(g, 0x39u, -1);
    } while ((obj8(g, 0x39u) & 0x80u) == 0u);
    g->y = (uint8_t)second;
}

ROUTINE(volt_catfish_init_shot) {
    set_near8(g, g->x, near8(g, g->x) + 1u);
    set_near8(g, g->x + OBJ_TYPE, 0x27u);
    set_near8(g, g->x + OBJ_STATE, 0u);
    set_near8(g, g->x + OBJ_WEAKNESS, 0x16u);
    set_near8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
    set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET) + 1u);
    set_near8(g, g->x + OBJ_ATTR, (obj8(g, OBJ_ATTR) | obj8(g, 0x38u)) + 2u);
    set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X));
    set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y));
    set_near16(g, g->x + 0x3Eu, g->dp);
    g->a = g->dp;
}

ROUTINE(volt_catfish_spawn_lightning) {
    find_effect_slot(g);
    uint16_t slot = g->x;
    if (g->z) {
        volt_catfish_init_effect(g);
        set_near8(g, slot + OBJ_PARAM, 0u);
    }
}

ROUTINE(volt_catfish_init_effect) {
    set_near8(g, g->x, 1u);
    set_near8(g, g->x + OBJ_TYPE, 0x0Du);
    set_near8(g, g->x + OBJ_ATTR, (obj8(g, OBJ_ATTR) | obj8(g, 0x38u)) + 2u);
    set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET) + 1u);
    set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X));
    set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y));
    set_near16(g, g->x + OBJ_Y_ACCEL, g->dp);
    g->a = g->dp;
}
