#include "helpers.h"

ROUTINE(update_blast_hornet) {
    g->y = (uint8_t)g->y;
    switch (obj8(g, OBJ_STATE)) {
    case 0u: blast_hornet_start(g); break;
    case 2u: blast_hornet_run(g); break;
    case 4u: blast_hornet_defeat(g); break;
    case 6u: blast_hornet_caught(g); break;
    case 8u: blast_hornet_resume(g); break;
    case 0x0Au: blast_hornet_stunned(g); break;
    default: break;
    }
}

ROUTINE(blast_hornet_caught) {
    uint8_t index = 0u;
    if (obj8(g, 0x35u) != 0u) {
        index = (uint8_t)g->y;
    } else {
        add_obj8(g, 0x35u, 1);
        set_obj8(g, OBJ_PARAM, 8u);
        start_anim(g, 8u);
        index = (uint8_t)g->y;
    }
    if ((ram8(g, WRAM_PLAYER_FLAGS) & 8u) == 0u) {
        if ((obj8(g, 0x35u) & 2u) == 0u) {
            set_obj8(g, 0x35u, obj8(g, 0x35u) | 2u);
            set_obj8(g, 0x37u, 0x78u);
            play_sound_here(g, 0x21u);
            set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xF1u);
        }
        blink_boss_after_hit(g);
        if ((obj8(g, 0x37u) & 0x1Fu) == 2u) {
            play_sound_here(g, 0x21u);
            add_obj8(g, OBJ_HEALTH, -1);
            if (obj8(g, OBJ_HEALTH) == 0u) {
                set_obj8(g, OBJ_STATE, 4u);
                set_obj8(g, OBJ_SUB_STATE, 0u);
                set_obj8(g, OBJ_STEP, 0u);
                set_obj8(g, 0x3Au, 0u);
                set_obj8(g, OBJ_PARAM, 8u);
                start_anim(g, 8u);
                set_ram8(g, WRAM_SCENE_VARS + 1u, obj8(g, OBJ_STATE));
                set_ram8(g, WRAM_SCENE_VARS + 2u, obj8(g, OBJ_SUB_STATE));
                set_ram8(g, WRAM_SCENE_VARS + 3u, obj8(g, OBJ_STEP));
                draw_on_screen(g);
                step_anim(g);
                return;
            }
        }
    } else {
        set_obj8(g, 0x35u, obj8(g, 0x35u) | 4u);
        set_obj8(g, OBJ_STEP, 0u);
    }
    g->y = index;
    run_gravity_well_catch(g);
}

ROUTINE(blast_hornet_resume) {
    if ((obj8(g, 0x35u) & 4u) != 0u) {
        if (obj8(g, OBJ_STEP) == 0u) {
            set_obj8(g, OBJ_Y_SPEED + 1u, 0xF8u);
            set_obj8(g, OBJ_Y_SPEED, 0u);
        }
        move_object_y(g);
        collide_terrain(g);
        uint8_t index = 0u;
        if ((obj8(g, OBJ_TERRAIN_TOUCH) & 4u) == 0u) {
            index = (uint8_t)g->y;
        } else {
            if ((int8_t)(obj8(g, OBJ_HEALTH) - 7u) >= 0) {
                add_obj8(g, OBJ_HEALTH, -6);
                play_sound_here(g, 0x21u);
                set_obj8(g, 0x37u, 0x78u);
                set_obj8(g, OBJ_SUB_STATE, 4u);
                set_obj8(g, OBJ_STEP, 4u);
                set_obj8(g, OBJ_PARAM, 4u);
                start_anim(g, 4u);
                set_obj8(g, OBJ_STATE, 2u);
                set_obj8(g, 0x35u, 0u);
                set_obj8(g, 0x33u, 0u);
                blast_hornet_run(g);
                return;
            }
            set_obj8(g, OBJ_HEALTH, 0u);
            set_obj8(g, OBJ_STATE, 4u);
            set_obj8(g, OBJ_SUB_STATE, 0u);
            set_obj8(g, OBJ_STEP, 0u);
            set_obj8(g, 0x3Au, 0u);
            set_obj8(g, OBJ_PARAM, 8u);
            start_anim(g, 8u);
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
    set_obj8(g, 0x37u, 0x78u);
    set_obj8(g, OBJ_SUB_STATE, 4u);
    set_obj8(g, OBJ_STEP, 4u);
    set_obj8(g, OBJ_PARAM, 4u);
    start_anim(g, 4u);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, 0x35u, 0u);
    set_obj8(g, 0x33u, 0u);
    blast_hornet_run(g);
}

ROUTINE(blast_hornet_stunned) {
    run_enemy_stun_undrawn(g);
    if (obj8(g, OBJ_STATE) != 4u) {
        blast_hornet_run(g);
        return;
    }
    set_obj8(g, OBJ_STATE, 4u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
    set_obj8(g, 0x3Au, 0u);
    set_obj8(g, OBJ_PARAM, 8u);
    start_anim(g, 8u);
    set_ram8(g, WRAM_SCENE_VARS + 1u, obj8(g, OBJ_STATE));
    set_ram8(g, WRAM_SCENE_VARS + 2u, obj8(g, OBJ_SUB_STATE));
    set_ram8(g, WRAM_SCENE_VARS + 3u, obj8(g, OBJ_STEP));
    draw_on_screen(g);
    step_anim(g);
}

ROUTINE(blast_hornet_start) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: blast_hornet_start_load(g); break;
    case 2u: blast_hornet_start_place(g); break;
    case 4u: blast_hornet_intro(g); break;
    default: break;
    }
}

ROUTINE(blast_hornet_start_load) {
    uint16_t second = g->y;
    check_stage_12(g);
    uint8_t index_2 = 0u;
    if (g->z) {
        if (ram8(g, WRAM_PLAYER_SUB_STATE) != 0u) {
            index_2 = second;
            g->y = index_2;
            return;
        }
    } else if ((ram8(g, WRAM_WEAPON_ENERGY + 2u) & 0x40u) != 0u) {
        blast_hornet_defeat_end(g);
        return;
    }
    player_enter_door(g);
    set_ram8(g, WRAM_SCENE_VARS + 1u, 0u);
    set_ram8(g, WRAM_SCENE_VARS + 2u, 0u);
    set_ram8(g, WRAM_SCENE_VARS + 3u, 0u);
    set_obj8(g, 0x35u, 0u);
    set_obj8(g, OBJ_SUB_STATE, 2u);
    set_a8(g, 0x58u);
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
        set_ram8(g, WRAM_SECTION_DATA, 4u);
        start_load_section_sprites_long(g);
        index_2 = index;
    }
    g->y = index_2;
}

ROUTINE(blast_hornet_start_place) {
    if (ram8(g, WRAM_GAME_SUB_STEP + 6u) != 0u) {
        return;
    }
    init_object(g);
    set_ram8(g, WRAM_SCENE_VARS + 4u, obj8(g, OBJ_WEAKNESS));
    set_obj8(g, OBJ_DAMAGE, 3u);
    set_obj8(g, OBJ_HEALTH, 0u);
    set_obj8(g, 0x37u, 0u);
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 1u);
    set_obj8(g, OBJ_ATTR, 0x29u);
    set_obj8(g, OBJ_LAYER, 6u);
    object_face_player(g);
    set_obj8(g, 0x38u, obj8(g, OBJ_ATTR));
    blast_hornet_spawn_wings(g);
    set_obj16(g, OBJ_X, ram16(g, WRAM_CAMERA_X) + 0x00D0u);
    set_obj16(g, OBJ_Y, ram16(g, WRAM_CAMERA_Y) - 0x0020u);
    set_obj16(g, OBJ_Y_SPEED, 0xFA00u);
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)BLAST_HORNET_START_PLACE_DATA);
    set_ram16(g, WRAM_BOSS_OBJECT, g->dp);
    set_obj8(g, 0x39u, 0x3Cu);
    set_obj8(g, OBJ_SUB_STATE, 4u);
    set_ram8(g, WRAM_SCENE_VARS + 2u, 4u);
    set_obj8(g, OBJ_STEP, 0u);
    set_obj8(g, OBJ_STATE, 0u);
    set_obj8(g, OBJ_PARAM, 4u);
    g->a = (high_byte(g->dp) << 8) | 4u;
    set_anim(g);
}

ROUTINE(blast_hornet_intro) {
    g->x = obj8(g, OBJ_STEP);
    switch (obj8(g, OBJ_STEP)) {
    case 0u: blast_hornet_intro_wait(g); break;
    case 2u: blast_hornet_intro_come_down(g); break;
    case 4u: blast_hornet_intro_hover(g); break;
    case 6u: blast_hornet_intro_pose(g); break;
    case 8u: blast_hornet_intro_end_pose(g); break;
    case 0x0Au: blast_hornet_intro_fill_health(g); break;
    default: break;
    }
    draw_on_screen(g);
    step_anim(g);
}

ROUTINE(blast_hornet_intro_wait) {
    add_obj8(g, 0x39u, -1);
    if (obj8(g, 0x39u) == 0u) {
        set_obj8(g, 0x39u, 0x12u);
        set_obj8(g, 0x3Au, 0x2Cu);
        set_obj8(g, OBJ_Y_ACCEL, 0x40u);
        set_obj8(g, OBJ_STEP, 2u);
    }
}

ROUTINE(blast_hornet_intro_come_down) {
    if (obj8(g, 0x39u) != 0u) {
        add_obj8(g, 0x39u, -1);
        move_object(g);
        return;
    }
    add_obj8(g, 0x3Au, -1);
    if (obj8(g, 0x3Au) != 0u) {
        move_speed_y_brake_x(g);
        return;
    }
    set_obj8(g, OBJ_STEP, 4u);
    set_obj8(g, 0x39u, 0x14u);
}

ROUTINE(blast_hornet_intro_hover) {
    if (obj8(g, 0x39u) != 0u) {
        add_obj8(g, 0x39u, -1);
        return;
    }
    set_obj8(g, OBJ_PARAM, 1u);
    start_anim(g, 1u);
    set_obj8(g, OBJ_STEP, 6u);
}

ROUTINE(blast_hornet_intro_pose) {
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, OBJ_STEP, 8u);
        set_obj8(g, OBJ_PARAM, 7u);
        start_anim(g, 7u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(blast_hornet_intro_end_pose) {
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, OBJ_STEP, 0x0Au);
        set_obj8(g, 0x39u, 2u);
        set_obj8(g, OBJ_PARAM, 4u);
        start_anim(g, 4u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(blast_hornet_intro_fill_health) {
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
        set_obj8(g, OBJ_SUB_STATE, 0u);
        set_obj8(g, OBJ_STEP, 0u);
        set_obj8(g, 0x3Au, 0u);
        set_obj8(g, 0x3Cu, 0u);
        set_obj8(g, 0x36u, 0u);
        set_obj8(g, 0x34u, 0u);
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

ROUTINE(blast_hornet_run) {
    end_if_player_dead(g);
    blink_boss_after_hit(g);
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: blast_hornet_rise_to_path(g); break;
    case 2u: blast_hornet_fly_path(g); break;
    case 4u: blast_hornet_sting_dive(g); break;
    case 6u: blast_hornet_spread_shot(g); break;
    case 8u: blast_hornet_swarm(g); break;
    default: break;
    }
    take_shot_hits(g);
    uint16_t second = g->y;
    uint8_t index_2 = 0u;
    if (!g->n) {
        if (!g->z) {
            play_sound_here(g, 0x21u);
            set_obj8(g, 0x37u, 0x3Cu);
            set_obj8(g, OBJ_WEAKNESS, 1u);
            set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xF1u);
            index_2 = second;
        } else if (obj8(g, OBJ_HEALTH) == 0u) {
            set_obj8(g, OBJ_STATE, 4u);
            set_obj8(g, OBJ_SUB_STATE, 0u);
            set_obj8(g, OBJ_STEP, 0u);
            set_obj8(g, 0x3Au, 0u);
            set_obj8(g, OBJ_PARAM, 8u);
            start_anim(g, 8u);
            index_2 = (uint8_t)g->y;
        } else {
            uint8_t index = 0u;
            if (obj8(g, OBJ_PARAM) != 4u) {
                set_obj8(g, OBJ_HITBOX, 0xC7u);
                set_obj8(g, OBJ_HITBOX + 1u, 0xEAu);
                index = (uint8_t)g->y;
            } else {
                set_obj8(g, OBJ_HITBOX, 0xDBu);
                set_obj8(g, OBJ_HITBOX + 1u, 0xEAu);
                hurt_player_on_touch(g);
                set_obj8(g, OBJ_HITBOX, 0xD1u);
                set_obj8(g, OBJ_HITBOX + 1u, 0xEAu);
                index = (uint8_t)g->y;
            }
            g->y = index;
            hurt_player_on_touch(g);
            index_2 = (uint8_t)g->y;
        }
        set_ram8(g, WRAM_SCENE_VARS + 1u, obj8(g, OBJ_STATE));
        set_ram8(g, WRAM_SCENE_VARS + 2u, obj8(g, OBJ_SUB_STATE));
        set_ram8(g, WRAM_SCENE_VARS + 3u, obj8(g, OBJ_STEP));
        draw_on_screen(g);
        g->y = index_2;
        step_anim(g);
        return;
    }
    set_obj8(g, OBJ_STATE, 4u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
    set_obj8(g, 0x3Au, 0u);
    set_obj8(g, OBJ_PARAM, 8u);
    start_anim(g, 8u);
    index_2 = (uint8_t)g->y;
    set_ram8(g, WRAM_SCENE_VARS + 1u, obj8(g, OBJ_STATE));
    set_ram8(g, WRAM_SCENE_VARS + 2u, obj8(g, OBJ_SUB_STATE));
    set_ram8(g, WRAM_SCENE_VARS + 3u, obj8(g, OBJ_STEP));
    draw_on_screen(g);
    g->y = index_2;
    step_anim(g);
}

ROUTINE(blast_hornet_rise_to_path) {
    add_obj8(g, OBJ_Y, -1);
    add_obj8(g, OBJ_Y, -1);
    set_ram16(g, 0x1CD90u, 0u);
    uint8_t value = 0u;
    if (((uint16_t)((ram16(g, WRAM_CAMERA_Y) + 0x0058u) - obj16(g, OBJ_Y)) & 0x8000u) != 0u) {
        value = ram16(g, WRAM_CAMERA_Y) + 0x0058u;
    } else {
        set_obj8(g, 0x3Au, 0u);
        set_obj8(g, OBJ_SUB_STATE, 2u);
        value = 2u;
    }
    g->a = (high_byte((uint16_t)(ram16(g, WRAM_CAMERA_Y) + 0x0058u)) << 8) | value;
}

ROUTINE(blast_hornet_fly_path) {
    uint16_t second = g->y;
    object_face_player(g);
    blast_hornet_advance_on_path(g);
    uint8_t index = 0u;
    if (obj8(g, 0x3Au) != 0x10u && obj8(g, 0x3Au) != 0x90u) {
        index = second;
    } else {
        random(g);
        if (((uint8_t)g->a & 0x0Fu) == 0u) {
            index = second;
        } else {
            set_obj8(g, OBJ_SUB_STATE, 4u);
            set_obj8(g, OBJ_STEP, 0u);
            set_obj8(g, OBJ_PARAM, 6u);
            start_anim(g, 6u);
            index = (uint8_t)g->y;
        }
    }
    g->y = index;
}

ROUTINE(blast_hornet_sting_dive) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: blast_hornet_sting_dive_aim(g); break;
    case 2u: blast_hornet_sting_dive_fly(g); break;
    case 4u: blast_hornet_sting_dive_recover(g); break;
    case 6u: blast_hornet_sting_dive_return(g); break;
    default: break;
    }
}

ROUTINE(blast_hornet_sting_dive_aim) {
    uint8_t index = 0u;
    uint8_t value = 0u;
    uint8_t value_2 = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        value = high_byte(g->a);
        value_2 = obj8(g, OBJ_FRAME_FLAGS);
        index = (uint8_t)g->y;
    } else {
        object_face_player(g);
        direction_to_player(g);
        set_obj16(g, OBJ_X_SPEED, rom16(g, DIRECTION_X_SPEEDS + (uint8_t)((uint8_t)g->a << 2)) << 1);
        set_obj16(g, OBJ_Y_SPEED, rom16(g, DIRECTION_Y_SPEEDS + (uint8_t)((uint8_t)g->a << 2)) << 1);
        set_obj8(g, OBJ_DAMAGE, 8u);
        set_obj8(g, OBJ_STEP, 2u);
        value = high_byte(obj16(g, OBJ_Y_SPEED));
        value_2 = 2u;
        index = (uint8_t)g->y;
    }
    g->a = (value << 8) | value_2;
    g->y = index;
}

ROUTINE(blast_hornet_sting_dive_fly) {
    move_object(g);
    collide_terrain(g);
    uint8_t index = 0u;
    if (obj8(g, OBJ_TERRAIN_TOUCH) == 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, OBJ_STEP, 4u);
        set_obj8(g, OBJ_DAMAGE, 3u);
        set_obj8(g, OBJ_PARAM, 7u);
        start_anim(g, 7u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(blast_hornet_sting_dive_recover) {
    uint8_t index = 0u;
    uint8_t value = 0u;
    uint8_t value_2 = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        value = high_byte(g->a);
        value_2 = obj8(g, OBJ_FRAME_FLAGS);
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, OBJ_PARAM, 4u);
        start_anim(g, 4u);
        random(g);
        set_obj8(g, 0x3Au, ((uint8_t)g->a & 0x80u) + 0x10u);
        set_ram16(g, 0u, obj16(g, OBJ_X));
        set_ram16(g, 4u, obj16(g, OBJ_X));
        set_ram16(g, 0x1CD98u, obj16(g, OBJ_X));
        set_ram16(g, 2u, obj16(g, OBJ_Y));
        set_ram16(g, 6u, obj16(g, OBJ_Y));
        set_ram16(g, 0x1CD9Au, obj16(g, OBJ_Y));
        set_ram8(g, 4u, rom8(g, BLAST_HORNET_STING_DIVE_RECOVER_DATA + obj8(g, 0x3Au)));
        set_ram8(g, 0x1CD98u, rom8(g, BLAST_HORNET_STING_DIVE_RECOVER_DATA + obj8(g, 0x3Au)));
        set_ram8(g, 6u, rom8(g, BLAST_HORNET_STING_DIVE_RECOVER_DATA_2 + (obj8(g, 0x3Au) & 0x7Fu)));
        set_ram8(g, 0x1CD9Au, rom8(g, BLAST_HORNET_STING_DIVE_RECOVER_DATA_2 + (obj8(g, 0x3Au) & 0x7Fu)));
        direction_between(g);
        set_obj16(g, OBJ_X_SPEED, rom16(g, DIRECTION_X_SPEEDS + (uint8_t)((uint8_t)g->a << 2)));
        set_obj16(g, OBJ_Y_SPEED, rom16(g, DIRECTION_Y_SPEEDS + (uint8_t)((uint8_t)g->a << 2)));
        set_obj8(g, OBJ_STEP, 6u);
        if ((obj8(g, OBJ_X_SPEED + 1u) & 0x80u) == 0u) {
            set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | 0x40u);
            value = rom8(g, DIRECTION_Y_SPEEDS + 1u + (uint8_t)((uint8_t)g->a << 2));
            value_2 = obj8(g, OBJ_ATTR);
            index = (uint8_t)g->y;
        } else {
            set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xBFu);
            value = rom8(g, DIRECTION_Y_SPEEDS + 1u + (uint8_t)((uint8_t)g->a << 2));
            value_2 = obj8(g, OBJ_ATTR);
            index = (uint8_t)g->y;
        }
    }
    g->a = (value << 8) | value_2;
    g->y = index;
}

ROUTINE(blast_hornet_sting_dive_return) {
    move_object(g);
    if ((uint16_t)((ram16(g, 0x1CD98u) - obj16(g, OBJ_X)) + 2u) < 4u) {
        set_obj16(g, OBJ_X_SPEED, 0u);
    }
    if ((uint16_t)((ram16(g, 0x1CD9Au) - obj16(g, OBJ_Y)) + 2u) < 4u) {
        set_obj16(g, OBJ_Y_SPEED, 0u);
    }
    uint16_t value_2 = obj16(g, OBJ_X_SPEED) | obj16(g, OBJ_Y_SPEED);
    uint8_t value = 0u;
    if (value_2 != 0u) {
        value = value_2;
    } else {
        set_obj8(g, 0x3Cu, obj8(g, 0x3Cu) ^ 1u);
        if (obj8(g, 0x36u) == 0u) {
            set_obj8(g, OBJ_SUB_STATE, 6u);
            set_obj8(g, OBJ_STEP, 0u);
            object_face_player(g);
            blast_hornet_swarm_if_weak(g);
            return;
        }
        set_obj8(g, OBJ_SUB_STATE, 2u);
        set_obj8(g, OBJ_STEP, 0u);
        blast_hornet_swarm_if_weak(g);
        value = (uint8_t)g->a;
    }
    g->a = (high_byte(value_2) << 8) | value;
}

ROUTINE(blast_hornet_spread_shot) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: blast_hornet_spread_shot_begin(g); break;
    case 2u: blast_hornet_spread_shot_fire(g); break;
    case 4u: blast_hornet_spread_shot_end(g); break;
    default: break;
    }
}

ROUTINE(blast_hornet_spread_shot_begin) {
    set_obj8(g, OBJ_STEP, 2u);
    set_obj8(g, OBJ_PARAM, 5u);
    start_anim(g, 5u);
}

ROUTINE(blast_hornet_spread_shot_fire) {
    uint8_t index_2 = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x40u) == 0u) {
        index_2 = (uint8_t)g->y;
    } else {
        direction_to_player(g);
        set_obj8(g, 0x3Bu, ((uint8_t)g->a - 2u) & 0x1Fu);
        set_obj8(g, 0x39u, 5u);
        uint8_t index = (uint8_t)g->y;
        for (;;) {
            g->y = index;
            blast_hornet_spawn_spread_shot(g);
            add_obj8(g, 0x39u, -1);
            if (obj8(g, 0x39u) == 0u) {
                break;
            }
            index = (uint8_t)g->y;
        }
        set_obj8(g, OBJ_STEP, 4u);
        index_2 = (uint8_t)g->y;
    }
    g->y = index_2;
}

ROUTINE(blast_hornet_spread_shot_end) {
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, OBJ_SUB_STATE, 2u);
        set_obj8(g, OBJ_STEP, 0u);
        set_obj8(g, OBJ_PARAM, 4u);
        start_anim(g, 4u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(blast_hornet_swarm) {
    object_face_player(g);
    blast_hornet_advance_on_path(g);
    switch (obj8(g, OBJ_STEP)) {
    case 0u: blast_hornet_swarm_send_sight(g); break;
    case 2u: blast_hornet_swarm_pause(g); break;
    case 4u: blast_hornet_swarm_open(g); break;
    case 6u: blast_hornet_swarm_wait_frame(g); break;
    case 8u: blast_hornet_swarm_release(g); break;
    case 0x0Au: blast_hornet_swarm_next(g); break;
    case 0x0Cu: blast_hornet_swarm_close(g); break;
    case 0x0Eu: blast_hornet_swarm_wait_gone(g); break;
    default: break;
    }
}

ROUTINE(blast_hornet_swarm_send_sight) {
    add_obj8(g, 0x39u, -1);
    uint8_t index = 0u;
    if (obj8(g, 0x39u) != 0u) {
        index = (uint8_t)g->y;
    } else {
        blast_hornet_spawn_sight(g);
        set_obj8(g, 0x3Bu, 4u);
        set_obj8(g, 0x3Fu, 0u);
        set_obj8(g, 0x39u, 0x28u);
        set_obj8(g, OBJ_STEP, 2u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(blast_hornet_swarm_pause) {
    add_obj8(g, 0x39u, -1);
    uint8_t index = 0u;
    if (obj8(g, 0x39u) != 0u) {
        index = (uint8_t)g->y;
    } else {
        start_anim(g, 9u);
        set_obj8(g, OBJ_STEP, 4u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(blast_hornet_swarm_open) {
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        start_anim(g, 0x0Au);
        set_obj8(g, OBJ_STEP, 6u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(blast_hornet_swarm_wait_frame) {
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x40u) != 0u) {
        set_obj8(g, OBJ_STEP, 8u);
    }
}

ROUTINE(blast_hornet_swarm_release) {
    if ((obj8(g, 0x3Fu) & 0xC0u) != 0u && obj8(g, 0x3Bu) != 4u) {
        start_anim(g, 0x0Bu);
        set_obj8(g, OBJ_STEP, 0x0Cu);
        return;
    }
    uint8_t index = 0u;
    if (obj8(g, 0x3Bu) == 0u) {
        index = (uint8_t)g->y;
    } else {
        blast_hornet_spawn_baby_hornet(g);
        set_obj8(g, OBJ_STEP, 0x0Au);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(blast_hornet_swarm_next) {
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u) {
        set_obj8(g, OBJ_STEP, 6u);
    }
}

ROUTINE(blast_hornet_swarm_close) {
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, OBJ_STEP, 0x0Eu);
        start_anim(g, 4u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(blast_hornet_swarm_wait_gone) {
    if ((obj8(g, 0x3Bu) & 0x80u) != 0u) {
        set_obj8(g, 0x39u, 0x1Eu);
        set_obj8(g, OBJ_STEP, 0u);
    }
}

ROUTINE(blast_hornet_defeat) {
    g->x = obj8(g, 0x3Au);
    switch (obj8(g, 0x3Au)) {
    case 0u: blast_hornet_defeat_begin(g); break;
    case 2u: blast_hornet_defeat_fall_and_explode(g); break;
    case 4u: blast_hornet_defeat_end(g); break;
    default: break;
    }
}

ROUTINE(blast_hornet_defeat_begin) {
    set_ram8(g, WRAM_FIXED_RED, 0u);
    set_ram8(g, WRAM_FIXED_GREEN, 0u);
    set_ram8(g, WRAM_FIXED_BLUE, 0u);
    set_obj8(g, 0x3Cu, 0u);
    set_obj8(g, OBJ_PARAM, 0u);
    set_obj8(g, 0x3Au, 2u);
    set_obj8(g, OBJ_Y_ACCEL, 0x40u);
    set_obj8(g, 0x39u, 0x1Eu);
    player_enter_door(g);
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | obj8(g, 0x38u));
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj16(g, OBJ_X_SPEED, 0u);
    draw_on_screen(g);
}

ROUTINE(blast_hornet_defeat_fall_and_explode) {
    uint8_t index = 0u;
    uint8_t index_2 = 0u;
    if (obj8(g, 0x3Cu) != 0u) {
        index_2 = (uint8_t)g->y;
    } else {
        move_brake_both(g);
        collide_terrain(g);
        if ((obj8(g, OBJ_TERRAIN_TOUCH) & 4u) == 0u) {
            index = (uint8_t)g->y;
            draw_on_screen(g);
            g->y = index;
            return;
        }
        add_obj8(g, 0x3Cu, 1);
        set_ram8(g, WRAM_BOSS_OBJECT, 0u);
        set_ram8(g, WRAM_BOSS_OBJECT + 1u, 0u);
        index_2 = (uint8_t)g->y;
    }
    if (obj8(g, 0x39u) == 0u) {
        if (obj8(g, 0x3Cu) != 0u) {
            g->y = index_2;
            boss_explode(g);
            if ((obj8(g, 0x34u) & 0x80u) == 0u) {
                return;
            }
            set_obj8(g, 0x3Au, 4u);
            blast_hornet_defeat_end(g);
            return;
        }
        index = index_2;
    } else {
        add_obj8(g, 0x39u, -1);
        index = index_2;
    }
    draw_on_screen(g);
    g->y = index;
}

ROUTINE(blast_hornet_defeat_end) {
    uint16_t second = g->y;
    check_stage_12(g);
    uint8_t index = 0u;
    if (g->z) {
        end_rematch(g);
        set_ram8(g, WRAM_REMATCHES_WON, ram8(g, WRAM_REMATCHES_WON) | 1u);
        index = (uint8_t)g->y;
    } else {
        set_ram8(g, WRAM_WEAPON_ENERGY + 2u, 0xFFu);
        add_ram8(g, WRAM_STAGE_END, 1);
        index = second;
    }
    g->y = index;
    remove_object(g);
}

ROUTINE(blast_hornet_advance_on_path) {
    if (obj8(g, OBJ_SUB_STATE) != 8u) {
        if ((obj8(g, 0x3Cu) & 1u) != 0u) {
            add_obj8(g, 0x3Au, -1);
            if ((ram8(g, WRAM_FRAME_COUNTER) & 1u) == 0u) {
                add_obj8(g, 0x3Au, -1);
            }
        } else {
            add_obj8(g, 0x3Au, 1);
        }
    } else {
        add_obj8(g, 0x3Au, 1);
        if ((ram8(g, WRAM_FRAME_COUNTER) & 1u) == 0u) {
            add_obj8(g, 0x3Au, 1);
        }
    }
    set_obj8(g, OBJ_X, rom8(g, BLAST_HORNET_STING_DIVE_RECOVER_DATA + obj8(g, 0x3Au)));
    set_obj8(g, OBJ_Y, rom8(g, BLAST_HORNET_STING_DIVE_RECOVER_DATA_2 + (obj8(g, 0x3Au) & 0x7Fu)) + 8u);
}

ROUTINE(blast_hornet_place_on_path) {
    add_obj8(g, 0x3Au, -1);
    set_obj8(g, OBJ_X, rom8(g, BLAST_HORNET_STING_DIVE_RECOVER_DATA + obj8(g, 0x3Au)));
    set_obj8(g, OBJ_Y, rom8(g, BLAST_HORNET_STING_DIVE_RECOVER_DATA_2 + (obj8(g, 0x3Au) & 0x7Fu)) + 8u);
}

ROUTINE(blast_hornet_spawn_baby_hornet) {
    uint16_t second = g->y;
    find_enemy_shot_slot(g);
    uint16_t slot = g->x;
    uint16_t index_2 = 0u;
    uint8_t value = 0u;
    uint8_t value_2 = 0u;
    if (!g->z) {
        value = high_byte(g->a);
        value_2 = (uint8_t)g->a;
        index_2 = second;
    } else {
        blast_hornet_set_up_shot(g);
        set_near8(g, slot + 0x37u, 2u);
        add_obj8(g, 0x3Bu, -1);
        set_near8(g, slot + OBJ_PARAM, obj8(g, 0x3Bu) | 0x80u);
        uint16_t index = 0u;
        if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
            index = 0xFFF0u;
        } else {
            index = 0x0010u;
        }
        set_near16(g, slot + OBJ_X, index + obj16(g, OBJ_X));
        set_near16(g, slot + OBJ_Y, obj16(g, OBJ_Y) + 0x0014u);
        value = high_byte(near16(g, slot + OBJ_Y));
        value_2 = near16(g, slot + OBJ_Y);
        index_2 = index;
    }
    g->a = (value << 8) | value_2;
    g->y = (uint8_t)index_2;
}

ROUTINE(blast_hornet_spawn_spread_shot) {
    uint16_t second = g->y;
    find_enemy_shot_slot(g);
    uint16_t slot = g->x;
    uint16_t index_2 = 0u;
    uint8_t value = 0u;
    uint8_t value_2 = 0u;
    if (!g->z) {
        value = high_byte(g->a);
        value_2 = (uint8_t)g->a;
        index_2 = second;
    } else {
        blast_hornet_set_up_shot(g);
        set_near8(g, slot + 0x37u, 0u);
        set_near8(g, slot + OBJ_PARAM, obj8(g, 0x3Bu));
        add_obj8(g, 0x3Bu, 1);
        uint16_t index = 0u;
        if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
            index = 0xFFE0u;
        } else {
            index = 0x0020u;
        }
        set_near16(g, slot + OBJ_X, index + obj16(g, OBJ_X));
        set_near16(g, slot + OBJ_Y, obj16(g, OBJ_Y) - 0x000Fu);
        value = high_byte(near16(g, slot + OBJ_Y));
        value_2 = near16(g, slot + OBJ_Y);
        index_2 = index;
    }
    g->a = (value << 8) | value_2;
    g->y = (uint8_t)index_2;
}

ROUTINE(blast_hornet_spawn_sight) {
    uint16_t second = g->y;
    find_enemy_shot_slot(g);
    uint16_t slot = g->x;
    uint16_t index_2 = 0u;
    uint8_t value = 0u;
    uint8_t value_2 = 0u;
    if (!g->z) {
        value = high_byte(g->a);
        value_2 = (uint8_t)g->a;
        index_2 = second;
    } else {
        blast_hornet_set_up_shot(g);
        set_obj8(g, 0x39u, 0x1Eu);
        set_near8(g, slot + 0x37u, 4u);
        uint16_t index = 0u;
        if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
            index = 0xFFF8u;
        } else {
            index = 8u;
        }
        set_near16(g, slot + OBJ_X, index + obj16(g, OBJ_X));
        set_near16(g, slot + OBJ_Y, obj16(g, OBJ_Y) - 0x0018u);
        value = high_byte(near16(g, slot + OBJ_Y));
        value_2 = near16(g, slot + OBJ_Y);
        index_2 = index;
    }
    g->a = (value << 8) | value_2;
    g->y = (uint8_t)index_2;
}

ROUTINE(blast_hornet_spawn_wings) {
    find_effect_slot(g);
    if (!g->z) {
        return;
    }
    set_near8(g, g->x, near8(g, g->x) + 1u);
    set_near8(g, g->x + OBJ_TYPE, 0x1Du);
    set_near8(g, g->x + OBJ_STATE, 0u);
    set_near8(g, g->x + OBJ_SUB_STATE, 0u);
    set_near8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
    set_near8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR));
    set_near16(g, g->x + OBJ_Y_ACCEL, g->dp);
}

ROUTINE(blast_hornet_set_up_shot) {
    set_near8(g, g->x, near8(g, g->x) + 1u);
    set_near8(g, g->x + OBJ_TYPE, 0x21u);
    set_near8(g, g->x + OBJ_STATE, 0u);
    set_near8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
    set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET) + 1u);
    set_near8(g, g->x + OBJ_ATTR, (obj8(g, OBJ_ATTR) | obj8(g, 0x38u)) + 2u);
    set_near16(g, g->x + 0x38u, g->dp);
}

ROUTINE(blast_hornet_swarm_if_weak) {
    if ((int8_t)(obj8(g, OBJ_HEALTH) - 0x14u) < 0) {
        set_obj8(g, OBJ_SUB_STATE, 8u);
        set_obj8(g, OBJ_STEP, 0u);
    }
    g->y = (uint8_t)g->y;
}
