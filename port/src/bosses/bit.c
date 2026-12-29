#include "helpers.h"

ROUTINE(update_bit) {
    g->y = (uint8_t)g->y;
    switch (obj8(g, OBJ_STATE)) {
    case 0u: bit_start(g); break;
    case 2u: bit_run(g); break;
    case 4u: bit_defeat(g); break;
    case 6u: bit_caught(g); break;
    case 8u: bit_resume(g); break;
    case 0x0Au: bit_stunned(g); break;
    default: break;
    }
}

ROUTINE(bit_caught) {
    if ((obj8(g, 0x33u) & 0x80u) == 0u) {
        add_obj8(g, OBJ_INVULNERABLE, -1);
        if (obj8(g, OBJ_INVULNERABLE) != 0u) {
            bit_run(g);
            return;
        }
    }
    run_gravity_well_catch(g);
}

ROUTINE(bit_resume) {
    set_obj8(g, OBJ_SUB_STATE, 2u);
    bit_run(g);
}

ROUTINE(bit_stunned) {
    run_enemy_stun_undrawn(g);
    if (obj8(g, OBJ_STATE) != 4u) {
        bit_run(g);
        return;
    }
    bit_check_destroyed(g);
    set_obj8(g, OBJ_STATE, 4u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
    set_obj8(g, 0x3Au, 0u);
    set_obj8(g, 0x34u, 0u);
    set_obj8(g, OBJ_X_SPEED, 0u);
    set_obj8(g, OBJ_X_SPEED + 1u, 0u);
    set_obj8(g, OBJ_Y_SPEED, 0u);
    set_obj8(g, OBJ_Y_SPEED + 1u, 0u);
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | obj8(g, 0x38u));
    player_enter_door(g);
    set_a8(g, 0xF6u);
    g->y = 1u;
    sound_queue_long(g);
    set_ram8(g, WRAM_SCENE_VARS + 1u, obj8(g, OBJ_STATE));
    set_ram8(g, WRAM_SCENE_VARS + 2u, obj8(g, OBJ_SUB_STATE));
    set_ram8(g, WRAM_SCENE_VARS + 3u, obj8(g, OBJ_STEP));
    step_anim(g);
}

ROUTINE(bit_start) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: bit_start_check_appears(g); break;
    case 2u: bit_start_load(g); break;
    case 4u: bit_start_place(g); break;
    case 6u: bit_intro(g); break;
    default: break;
    }
}

ROUTINE(bit_start_check_appears) {
    uint16_t second = g->y;
    check_stage_weapon_owned(g);
    uint8_t index = 0u;
    if (g->c) {
        index = second;
    } else {
        count_owned_weapons(g);
        uint16_t second_2 = g->y;
        if ((uint8_t)g->a != 4u) {
            if ((int8_t)((uint8_t)g->a - 5u) >= 0) {
                index = (uint8_t)g->y;
            } else if ((int8_t)((uint8_t)g->a - 2u) < 0) {
                index = (uint8_t)g->y;
            } else {
                if ((ram8(g, WRAM_RIVALS_APPEARED) & 0x0Fu) != ram8(g, WRAM_STAGE)) {
                    random(g);
                    if (((uint8_t)g->a & 1u) == 0u) {
                        index = second_2;
                        g->y = index;
                        remove_object(g);
                        return;
                    }
                }
                if ((ram8(g, WRAM_RIVALS_BEATEN) & 3u) == 0u) {
                    set_ram8(g, WRAM_RIVALS_APPEARED, (ram8(g, WRAM_STAGE) & 0x0Fu) | ram8(g, WRAM_RIVALS_APPEARED));
                    set_ram8(g, WRAM_MESSAGE_FLAGS + 1u, ram8(g, WRAM_MESSAGE_FLAGS + 1u) | 1u);
                    set_ram8(g, 0x1CD91u, 0u);
                    set_a8(g, 0xF6u);
                    g->y = 1u;
                    sound_queue_long(g);
                    init_object(g);
                    set_ram8(g, WRAM_SCENE_VARS + 4u, obj8(g, OBJ_WEAKNESS));
                    set_obj8(g, OBJ_SUB_STATE, 2u);
                    set_obj8(g, OBJ_STATE, 0u);
                    set_obj8(g, OBJ_STEP, 0u);
                    set_obj8(g, 0x37u, 0u);
                    set_obj8(g, 0x39u, 0x1Eu);
                    player_enter_door(g);
                    return;
                }
                index = second_2;
            }
            g->y = index;
            remove_object(g);
            return;
        }
        if ((ram8(g, WRAM_RIVALS_BEATEN) & 3u) == 0u) {
            set_ram8(g, WRAM_RIVALS_APPEARED, (ram8(g, WRAM_STAGE) & 0x0Fu) | ram8(g, WRAM_RIVALS_APPEARED));
            set_ram8(g, WRAM_MESSAGE_FLAGS + 1u, ram8(g, WRAM_MESSAGE_FLAGS + 1u) | 1u);
            set_ram8(g, 0x1CD91u, 0u);
            set_a8(g, 0xF6u);
            g->y = 1u;
            sound_queue_long(g);
            init_object(g);
            set_ram8(g, WRAM_SCENE_VARS + 4u, obj8(g, OBJ_WEAKNESS));
            set_obj8(g, OBJ_SUB_STATE, 2u);
            set_obj8(g, OBJ_STATE, 0u);
            set_obj8(g, OBJ_STEP, 0u);
            set_obj8(g, 0x37u, 0u);
            set_obj8(g, 0x39u, 0x1Eu);
            player_enter_door(g);
            return;
        }
        index = second_2;
    }
    g->y = index;
    remove_object(g);
}

ROUTINE(bit_start_load) {
    add_obj8(g, 0x39u, -1);
    if (obj8(g, 0x39u) != 0u) {
        return;
    }
    set_obj8(g, OBJ_SUB_STATE, 4u);
    set_ram8(g, 0x1CD90u, ram8(g, WRAM_SECTION_DATA));
    set_ram8(g, WRAM_SECTION_DATA, rom8(g, BIT_START_LOAD_SECTION_DATA + ram8(g, WRAM_STAGE)));
    start_load_section_sprites_long(g);
}

ROUTINE(bit_start_place) {
    if (ram8(g, WRAM_GAME_SUB_STEP + 6u) != 0u) {
        return;
    }
    set_obj8(g, OBJ_HEALTH, 0u);
    set_obj8(g, OBJ_TILE_BASE, 0u);
    set_obj8(g, OBJ_LAYER, 6u);
    set_obj8(g, OBJ_ATTR, 0x29u);
    set_obj8(g, 0x38u, 0x29u);
    set_obj16(g, OBJ_X, ram16(g, WRAM_CAMERA_X) + 0x00D0u);
    set_obj16(g, OBJ_Y, ram16(g, WRAM_CAMERA_Y) - 0x0020u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)BIT_START_PLACE_DATA);
    set_obj16(g, OBJ_Y_SPEED, 0xFD00u);
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_ram16(g, WRAM_BOSS_OBJECT, g->dp);
    set_obj8(g, OBJ_SUB_STATE, 6u);
    set_obj8(g, 0x39u, 0x1Eu);
    player_enter_door(g);
}

ROUTINE(bit_intro) {
    g->x = obj8(g, OBJ_STEP);
    switch (obj8(g, OBJ_STEP)) {
    case 0u: bit_intro_begin(g); break;
    case 2u: bit_intro_drop_in(g); break;
    case 4u: bit_intro_land(g); break;
    case 6u: bit_intro_open_message(g); break;
    case 8u: bit_intro_wait_for_message(g); break;
    case 0x0Au: bit_intro_fill_health(g); break;
    default: break;
    }
    draw_on_screen(g);
    step_anim(g);
}

ROUTINE(bit_intro_begin) {
    set_obj8(g, OBJ_STEP, 2u);
    start_anim(g, 4u);
}

ROUTINE(bit_intro_drop_in) {
    uint16_t second = g->y;
    move_object_y(g);
    uint8_t index = 0u;
    if (((uint16_t)((ram16(g, WRAM_CAMERA_Y) + 0x0098u) - obj16(g, OBJ_Y)) & 0x8000u) == 0u) {
        index = second;
    } else {
        collide_terrain(g);
        if ((obj8(g, OBJ_TERRAIN_TOUCH) & 4u) == 0u) {
            index = (uint8_t)g->y;
        } else {
            set_obj8(g, OBJ_STEP, 4u);
            step_anim(g);
            index = (uint8_t)g->y;
        }
    }
    g->y = index;
}

ROUTINE(bit_intro_land) {
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        return;
    }
    set_obj8(g, OBJ_STEP, 6u);
    start_anim(g, 0u);
}

ROUTINE(bit_intro_open_message) {
    if (obj8(g, 0x39u) != 0u) {
        add_obj8(g, 0x39u, -1);
        return;
    }
    if ((ram8(g, WRAM_PROGRESS_FLAGS) & 4u) != 0u) {
        set_obj8(g, OBJ_STEP, 0x0Au);
        set_obj8(g, 0x39u, 0x78u);
        return;
    }
    set_ram8(g, WRAM_PROGRESS_FLAGS, ram8(g, WRAM_PROGRESS_FLAGS) | 4u);
    set_obj8(g, OBJ_STEP, 8u);
    set_ram8(g, 8u, 0x38u);
    set_a8(g, 0x38u);
    open_message_window(g);
}

ROUTINE(bit_intro_wait_for_message) {
    if ((ram8(g, WRAM_MESSAGE_STATE) & 0x80u) == 0u) {
        set_obj8(g, OBJ_STEP, 0x0Au);
        set_obj8(g, 0x39u, 2u);
    }
}

ROUTINE(bit_intro_fill_health) {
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
        set_obj8(g, 0x3Du, 0u);
        player_end_scene_wait(g);
        set_a8(g, 0x1Au);
        sound_play_song_long(g);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(bit_run) {
    end_if_player_dead(g);
    blink_boss_after_hit(g);
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: bit_throw(g); break;
    case 2u: bit_dash(g); break;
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
            bit_check_destroyed(g);
            set_obj8(g, OBJ_STATE, 4u);
            set_obj8(g, OBJ_SUB_STATE, 0u);
            set_obj8(g, OBJ_STEP, 0u);
            set_obj8(g, 0x3Au, 0u);
            set_obj8(g, 0x34u, 0u);
            set_obj8(g, OBJ_X_SPEED, 0u);
            set_obj8(g, OBJ_X_SPEED + 1u, 0u);
            set_obj8(g, OBJ_Y_SPEED, 0u);
            set_obj8(g, OBJ_Y_SPEED + 1u, 0u);
            set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | obj8(g, 0x38u));
            player_enter_door(g);
            set_a8(g, 0xF6u);
            g->y = 1u;
            sound_queue_long(g);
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
        return;
    }
    bit_check_destroyed(g);
    set_obj8(g, OBJ_STATE, 4u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
    set_obj8(g, 0x3Au, 0u);
    set_obj8(g, 0x34u, 0u);
    set_obj8(g, OBJ_X_SPEED, 0u);
    set_obj8(g, OBJ_X_SPEED + 1u, 0u);
    set_obj8(g, OBJ_Y_SPEED, 0u);
    set_obj8(g, OBJ_Y_SPEED + 1u, 0u);
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | obj8(g, 0x38u));
    player_enter_door(g);
    set_a8(g, 0xF6u);
    g->y = 1u;
    sound_queue_long(g);
    index = 1u;
    set_ram8(g, WRAM_SCENE_VARS + 1u, obj8(g, OBJ_STATE));
    set_ram8(g, WRAM_SCENE_VARS + 2u, obj8(g, OBJ_SUB_STATE));
    set_ram8(g, WRAM_SCENE_VARS + 3u, obj8(g, OBJ_STEP));
    g->y = index;
    step_anim(g);
}

ROUTINE(bit_check_destroyed) {
    if (ram8(g, WRAM_HIT_SHOT_TYPE) != 0x0Du && ram8(g, WRAM_HIT_SHOT_TYPE) != 0x16u && ram8(g, WRAM_HIT_SHOT_TYPE) != 0x21u && ram8(g, WRAM_HIT_SHOT_TYPE) != 9u && ram8(g, WRAM_HIT_SHOT_TYPE) != 0x1Bu && ram8(g, WRAM_HIT_SHOT_TYPE) != 0x0Fu && ram8(g, WRAM_HIT_SHOT_TYPE) != 0x12u) {
        set_obj8(g, 0x3Du, 1u);
    } else {
        set_obj8(g, 0x3Du, 0u);
    }
}

ROUTINE(bit_throw) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: bit_throw_begin(g); break;
    case 2u: bit_throw_ring(g); break;
    case 4u: bit_throw_end(g); break;
    case 6u: bit_throw_again(g); break;
    default: break;
    }
}

ROUTINE(bit_throw_begin) {
    object_face_player(g);
    set_obj8(g, OBJ_STEP, 2u);
    set_obj8(g, 0x3Du, 0u);
    set_obj8(g, 0x3Au, 0u);
    start_anim(g, 2u);
    bit_throw_ring(g);
}

ROUTINE(bit_throw_ring) {
    uint16_t second = g->y;
    uint8_t index = 0u;
    if (obj8(g, 0x3Du) != 0u) {
        if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
            index = (uint8_t)g->y;
        } else {
            set_obj8(g, OBJ_STEP, 4u);
            set_obj8(g, 0x3Du, 0u);
            start_anim(g, 3u);
            index = (uint8_t)g->y;
        }
    } else if ((obj8(g, OBJ_FRAME_FLAGS) & 0x40u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        bit_spawn_ring(g);
        add_obj8(g, 0x3Du, 1);
        add_obj8(g, 0x3Au, 1);
        index = second;
    }
    g->y = index;
}

ROUTINE(bit_throw_end) {
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        if ((int8_t)(obj8(g, OBJ_HEALTH) - 0x10u) >= 0 || obj8(g, 0x3Au) == 2u) {
            random(g);
            set_obj8(g, 0x3Au, ((uint8_t)g->a & 3u) + 3u);
            object_face_player(g);
            set_obj8(g, OBJ_SUB_STATE, 2u);
            set_obj8(g, OBJ_STEP, 0u);
            set_obj8(g, OBJ_FLOOR_SNAP_OFF, 1u);
            set_obj8(g, OBJ_Y_SPEED + 1u, 7u);
            set_obj8(g, OBJ_Y_SPEED, 0u);
            set_obj8(g, OBJ_Y_ACCEL, 0x40u);
            set_obj8(g, 0x3Du, 0u);
            start_anim(g, 7u);
            return;
        }
        set_obj8(g, 0x39u, 0x28u);
        set_obj8(g, OBJ_STEP, 6u);
        start_anim(g, 0u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(bit_throw_again) {
    add_obj8(g, 0x39u, -1);
    uint8_t index = 0u;
    if (obj8(g, 0x39u) != 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, OBJ_STEP, 2u);
        start_anim(g, 2u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(bit_dash) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: bit_dash_jump(g); break;
    case 2u: bit_dash_aim(g); break;
    case 4u: bit_dash_slash(g); break;
    case 6u: bit_dash_fall(g); break;
    case 8u: bit_dash_land(g); break;
    default: break;
    }
}

ROUTINE(bit_dash_jump) {
    move_brake_both(g);
    collide_terrain(g);
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 4u) != 0u) {
        set_obj8(g, OBJ_STEP, 8u);
        set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0u);
        start_anim(g, 6u);
        return;
    }
    uint8_t index = 0u;
    if (obj8(g, 0x3Du) != 0u) {
        index = (uint8_t)g->y;
    } else if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        add_obj8(g, 0x3Du, 1);
        start_anim(g, 4u);
        index = (uint8_t)g->y;
    }
    uint8_t index_2 = 0u;
    if ((obj8(g, OBJ_Y_SPEED + 1u) & 0x80u) == 0u) {
        index_2 = index;
    } else {
        g->y = 0x0018u;
        check_player_near_y(g);
        if (g->c) {
            index_2 = 0x18u;
        } else {
            set_obj8(g, OBJ_STEP, 2u);
            start_anim(g, 1u);
            index_2 = (uint8_t)g->y;
        }
    }
    g->y = index_2;
}

ROUTINE(bit_dash_aim) {
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        object_face_player(g);
        set_obj8(g, OBJ_STEP, 4u);
        uint16_t value = 0u;
        if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
            value = 0x00FCu;
        } else {
            value = 4u;
        }
        set_obj16(g, OBJ_X_SPEED + 1u, value);
        set_obj16(g, OBJ_Y_SPEED, 0u);
        bit_spawn_sword(g);
        start_anim(g, 5u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(bit_dash_slash) {
    move_object_x(g);
    collide_terrain(g);
    uint8_t index = 0u;
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 3u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, OBJ_X_SPEED, 0u);
        set_obj8(g, OBJ_X_SPEED + 1u, 0u);
        set_obj8(g, OBJ_Y_ACCEL, 0x40u);
        set_obj8(g, OBJ_STEP, 6u);
        start_anim(g, 4u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(bit_dash_fall) {
    move_brake_both(g);
    collide_terrain(g);
    uint8_t index = 0u;
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 4u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, OBJ_STEP, 8u);
        set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0u);
        start_anim(g, 6u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(bit_dash_land) {
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u) {
        add_obj8(g, 0x3Au, -1);
        if (obj8(g, 0x3Au) != 0u) {
            object_face_player(g);
            set_obj8(g, OBJ_SUB_STATE, 2u);
            set_obj8(g, OBJ_STEP, 0u);
            set_obj8(g, OBJ_FLOOR_SNAP_OFF, 1u);
            set_obj8(g, OBJ_Y_SPEED + 1u, 7u);
            set_obj8(g, OBJ_Y_SPEED, 0u);
            set_obj8(g, OBJ_Y_ACCEL, 0x40u);
            set_obj8(g, 0x3Du, 0u);
            start_anim(g, 7u);
            return;
        }
        set_obj8(g, OBJ_SUB_STATE, 0u);
        set_obj8(g, OBJ_STEP, 0u);
        set_obj8(g, 0x3Du, 0u);
        add_obj8(g, 0x3Bu, 1);
    }
}

ROUTINE(bit_defeat) {
    if (obj8(g, 0x3Du) == 0u) {
        switch (obj8(g, 0x3Au)) {
        case 0u:
        case 0x0Cu: bit_defeat_begin(g); break;
        case 2u: bit_destroyed_open_message(g); break;
        case 4u:
        case 0x10u: bit_defeat_wait_for_message(g); break;
        case 6u: bit_mark_destroyed(g); break;
        case 8u: bit_defeat_explode(g); break;
        case 0x0Au:
        case 0x16u: bit_defeat_end(g); break;
        case 0x0Eu: bit_retreat_open_message(g); break;
        case 0x12u: bit_retreat_begin(g); break;
        case 0x14u: bit_retreat_beam_out(g); break;
        default: break;
        }
        return;
    }
    switch (obj8(g, 0x3Au)) {
    case 0u: bit_defeat_begin(g); break;
    case 2u: bit_retreat_open_message(g); break;
    case 4u: bit_defeat_wait_for_message(g); break;
    case 6u: bit_retreat_begin(g); break;
    case 8u: bit_retreat_beam_out(g); break;
    case 0x0Au: bit_defeat_end(g); break;
    default: break;
    }
}

ROUTINE(bit_defeat_begin) {
    if (obj8(g, OBJ_FLOOR_SNAP_OFF) != 0u) {
        bit_dash_fall(g);
        draw_on_screen(g);
        step_anim(g);
        return;
    }
    start_anim(g, 0u);
    set_ram8(g, WRAM_BOSS_OBJECT, 0u);
    set_ram8(g, WRAM_BOSS_OBJECT + 1u, 0u);
    set_ram8(g, WRAM_PLAYER_FACING, ram8(g, WRAM_PLAYER_FACING) & 0xBFu);
    object_face_player(g);
    set_ram8(g, WRAM_PLAYER_FACING, ((obj8(g, OBJ_ATTR) & 0x40u) ^ 0x40u) | ram8(g, WRAM_PLAYER_FACING));
    set_obj8(g, 0x39u, 0x1Eu);
    set_obj8(g, 0x3Au, 2u);
    set_obj8(g, OBJ_STEP, 0u);
    bit_destroyed_open_message(g);
}

ROUTINE(bit_destroyed_open_message) {
    add_obj8(g, 0x39u, -1);
    if (obj8(g, 0x39u) == 0u) {
        set_obj8(g, 0x3Au, 4u);
        set_ram8(g, 8u, 0x3Au);
        set_a8(g, 0x3Au);
        open_message_window(g);
    }
    draw_on_screen(g);
}

ROUTINE(bit_retreat_open_message) {
    add_obj8(g, 0x39u, -1);
    if (obj8(g, 0x39u) == 0u) {
        set_obj8(g, 0x3Au, 4u);
        set_ram8(g, 8u, 0x39u);
        set_a8(g, 0x39u);
        open_message_window(g);
    }
    draw_on_screen(g);
}

ROUTINE(bit_defeat_wait_for_message) {
    if ((ram8(g, WRAM_MESSAGE_STATE) & 0x80u) == 0u) {
        set_obj8(g, 0x3Au, 6u);
    }
    draw_on_screen(g);
}

ROUTINE(bit_mark_destroyed) {
    set_ram8(g, WRAM_FIXED_RED, 0u);
    set_ram8(g, WRAM_FIXED_GREEN, 0u);
    set_ram8(g, WRAM_FIXED_BLUE, 0u);
    set_ram8(g, WRAM_RIVALS_BEATEN, ram8(g, WRAM_RIVALS_BEATEN) | 3u);
    set_obj8(g, 0x3Au, 8u);
    set_obj8(g, OBJ_PARAM, 8u);
    draw_on_screen(g);
}

ROUTINE(bit_defeat_explode) {
    if (obj8(g, 0x39u) != 0u) {
        add_obj8(g, 0x39u, -1);
        draw_on_screen(g);
        return;
    }
    boss_explode(g);
    if ((obj8(g, 0x34u) & 0x80u) == 0u) {
        return;
    }
    set_obj8(g, 0x3Au, 0x0Au);
    set_obj8(g, 0x39u, 0x1Eu);
}

ROUTINE(bit_defeat_end) {
    add_obj8(g, 0x39u, -1);
    if (obj8(g, 0x39u) != 0u) {
        return;
    }
    g->x = 0x00A0u;
    g->y = 0x001Cu;
    load_palette_set_at(g);
    set_ram8(g, WRAM_MESSAGE_FLAGS + 1u, ram8(g, WRAM_MESSAGE_FLAGS + 1u) & 0x7Eu);
    set_ram8(g, WRAM_FREEZE_PALETTE_SCRIPTS, 0u);
    set_a8(g, rom8(g, STAGE_LOAD_DATA + ram8(g, WRAM_STAGE)));
    g->x = ram8(g, WRAM_STAGE);
    g->y = (uint8_t)g->y;
    sound_play_song_long(g);
    uint16_t second = g->y;
    player_end_scene_wait(g);
    g->y = (uint8_t)second;
    remove_object(g);
}

ROUTINE(bit_retreat_begin) {
    set_ram8(g, WRAM_RIVALS_BEATEN, ram8(g, WRAM_RIVALS_BEATEN) | 1u);
    beam_out_as_two_images_begin(g);
}

ROUTINE(bit_retreat_beam_out) {
    beam_out_as_two_images(g);
}

ROUTINE(bit_spawn_ring) {
    uint16_t second = g->y;
    find_enemy_shot_slot(g);
    uint16_t slot = g->x;
    if (g->z) {
        bit_init_shot(g);
        if ((obj8(g, 0x3Bu) & 1u) != 0u) {
            set_near8(g, slot + 0x37u, 4u);
        } else {
            set_near8(g, slot + 0x37u, 0u);
        }
    }
    g->y = (uint8_t)second;
}

ROUTINE(bit_spawn_sword) {
    find_enemy_shot_slot(g);
    uint16_t slot = g->x;
    if (g->z) {
        bit_init_shot(g);
        set_near8(g, slot + 0x37u, 2u);
    }
}

ROUTINE(bit_init_shot) {
    set_near8(g, g->x, near8(g, g->x) + 1u);
    set_near8(g, g->x + OBJ_TYPE, 0x2Au);
    set_near8(g, g->x + OBJ_WEAKNESS, 2u);
    set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
    set_near8(g, g->x + OBJ_ATTR, (obj8(g, 0x38u) | obj8(g, OBJ_ATTR)) + 2u);
    set_near16(g, g->x + 0x38u, g->dp);
    g->a = g->dp;
}
