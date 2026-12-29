#include "helpers.h"

ROUTINE(update_byte) {
    g->y = (uint8_t)g->y;
    switch (obj8(g, OBJ_STATE)) {
    case 0u: byte_start(g); break;
    case 2u: byte_run(g); break;
    case 4u: byte_defeat(g); break;
    case 6u: byte_caught(g); break;
    case 8u: byte_resume(g); break;
    case 0x0Au: byte_stunned(g); break;
    default: break;
    }
}

ROUTINE(byte_caught) {
    if ((obj8(g, 0x33u) & 0x80u) == 0u) {
        add_obj8(g, OBJ_INVULNERABLE, -1);
        if (obj8(g, OBJ_INVULNERABLE) != 0u) {
            byte_run(g);
            return;
        }
    }
    run_gravity_well_catch(g);
}

ROUTINE(byte_resume) {
    set_obj8(g, OBJ_SUB_STATE, 2u);
    byte_run(g);
}

ROUTINE(byte_stunned) {
    run_enemy_stun_undrawn(g);
    if (obj8(g, OBJ_STATE) != 4u) {
        byte_run(g);
        return;
    }
    byte_check_destroyed(g);
    set_obj8(g, OBJ_STATE, 4u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
    set_obj8(g, 0x3Au, 0u);
    set_obj8(g, 0x34u, 0u);
    set_a8(g, 0xF6u);
    g->y = 1u;
    sound_queue_long(g);
    start_anim(g, 0u);
    player_enter_door(g);
    set_ram8(g, WRAM_SCENE_VARS + 1u, obj8(g, OBJ_STATE));
    set_ram8(g, WRAM_SCENE_VARS + 2u, obj8(g, OBJ_SUB_STATE));
    set_ram8(g, WRAM_SCENE_VARS + 3u, obj8(g, OBJ_STEP));
    draw_on_screen(g);
    step_anim(g);
    load_frame_tiles(g);
}

ROUTINE(byte_start) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: byte_start_check_appears(g); break;
    case 2u: byte_start_load(g); break;
    case 4u: byte_start_place(g); break;
    case 6u: byte_intro(g); break;
    default: break;
    }
}

ROUTINE(byte_start_check_appears) {
    uint16_t second_2 = g->y;
    if (((ram8(g, WRAM_SCENE_VARS + 10u) & 4u) | ram8(g, WRAM_GAME_SUB_STEP + 6u)) != 0u) {
        return;
    }
    check_stage_weapon_owned(g);
    uint8_t index = 0u;
    if (g->c) {
        index = second_2;
    } else {
        count_owned_weapons(g);
        uint16_t second = g->y;
        if ((uint8_t)g->a != 7u) {
            if ((int8_t)((uint8_t)g->a - 5u) < 0) {
                index = (uint8_t)g->y;
            } else {
                if ((ram8(g, WRAM_RIVALS_APPEARED) >> 4) != ram8(g, WRAM_STAGE)) {
                    random(g);
                    if (((uint8_t)g->a & 1u) == 0u) {
                        index = second;
                        g->y = index;
                        remove_object(g);
                        return;
                    }
                }
                if ((ram8(g, WRAM_RIVALS_BEATEN) & 0x0Cu) == 0u) {
                    set_ram8(g, WRAM_RIVALS_APPEARED, ((ram8(g, WRAM_STAGE) & 0x0Fu) << 4) | ram8(g, WRAM_RIVALS_APPEARED));
                    set_a8(g, 0xF6u);
                    g->y = 1u;
                    sound_queue_long(g);
                    init_object(g);
                    set_ram8(g, WRAM_SCENE_VARS + 4u, obj8(g, OBJ_WEAKNESS));
                    set_obj8(g, OBJ_SUB_STATE, 2u);
                    set_obj8(g, OBJ_STATE, 0u);
                    set_obj8(g, OBJ_STEP, 0u);
                    set_obj8(g, 0x37u, 0u);
                    set_ram8(g, WRAM_MESSAGE_FLAGS + 1u, ram8(g, WRAM_MESSAGE_FLAGS + 1u) | 1u);
                    set_obj8(g, 0x39u, 0x1Eu);
                    player_enter_door(g);
                    return;
                }
                index = second;
            }
            g->y = index;
            remove_object(g);
            return;
        }
        if ((ram8(g, WRAM_RIVALS_BEATEN) & 0x0Cu) == 0u) {
            set_ram8(g, WRAM_RIVALS_APPEARED, ((ram8(g, WRAM_STAGE) & 0x0Fu) << 4) | ram8(g, WRAM_RIVALS_APPEARED));
            set_a8(g, 0xF6u);
            g->y = 1u;
            sound_queue_long(g);
            init_object(g);
            set_ram8(g, WRAM_SCENE_VARS + 4u, obj8(g, OBJ_WEAKNESS));
            set_obj8(g, OBJ_SUB_STATE, 2u);
            set_obj8(g, OBJ_STATE, 0u);
            set_obj8(g, OBJ_STEP, 0u);
            set_obj8(g, 0x37u, 0u);
            set_ram8(g, WRAM_MESSAGE_FLAGS + 1u, ram8(g, WRAM_MESSAGE_FLAGS + 1u) | 1u);
            set_obj8(g, 0x39u, 0x1Eu);
            player_enter_door(g);
            return;
        }
        index = second;
    }
    g->y = index;
    remove_object(g);
}

ROUTINE(byte_start_load) {
    add_obj8(g, 0x39u, -1);
    if (obj8(g, 0x39u) != 0u) {
        return;
    }
    set_obj8(g, OBJ_SUB_STATE, 4u);
    set_ram8(g, WRAM_SECTION_DATA, rom8(g, BYTE_START_LOAD_SECTION_DATA + ram8(g, WRAM_STAGE)));
    start_load_section_sprites_long(g);
}

ROUTINE(byte_start_place) {
    if (ram8(g, WRAM_GAME_SUB_STEP + 6u) != 0u) {
        return;
    }
    set_obj8(g, OBJ_HEALTH, 0u);
    set_obj8(g, OBJ_TILE_BASE, 0u);
    set_obj8(g, OBJ_LAYER, 6u);
    set_obj8(g, OBJ_ATTR, 0x29u);
    set_obj8(g, 0x38u, 0x29u);
    set_obj8(g, OBJ_GROUP, 0xCCu);
    set_obj16(g, OBJ_X, ram16(g, WRAM_CAMERA_X) + 0x00C0u);
    set_obj16(g, OBJ_Y, ram16(g, WRAM_CAMERA_Y) - 0x0020u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)BYTE_START_PLACE_DATA);
    set_obj16(g, OBJ_Y_SPEED, 0xFD00u);
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_TILE_SET, (uint16_t)BYTE_FRAME_TILES);
    set_ram16(g, WRAM_BOSS_OBJECT, g->dp);
    set_obj8(g, OBJ_SUB_STATE, 6u);
    set_obj8(g, 0x39u, 0x1Eu);
}

ROUTINE(byte_intro) {
    g->x = obj8(g, OBJ_STEP);
    switch (obj8(g, OBJ_STEP)) {
    case 0u: byte_intro_begin(g); break;
    case 2u: byte_intro_drop_in(g); break;
    case 4u: byte_intro_land(g); break;
    case 6u: byte_intro_open_message(g); break;
    case 8u: byte_intro_wait_for_message(g); break;
    case 0x0Au: byte_intro_fill_health(g); break;
    default: break;
    }
    draw_on_screen(g);
    step_anim(g);
    load_frame_tiles(g);
}

ROUTINE(byte_intro_begin) {
    set_obj8(g, OBJ_STEP, 2u);
    start_anim(g, 0u);
}

ROUTINE(byte_intro_drop_in) {
    uint16_t second = g->y;
    move_object_y(g);
    uint8_t index = 0u;
    if (((uint16_t)((ram16(g, WRAM_CAMERA_Y) + 0x0078u) - obj16(g, OBJ_Y)) & 0x8000u) == 0u) {
        index = second;
    } else {
        collide_terrain(g);
        if ((obj8(g, OBJ_TERRAIN_TOUCH) & 4u) == 0u) {
            index = (uint8_t)g->y;
        } else {
            set_obj8(g, OBJ_STEP, 4u);
            start_anim(g, 0u);
            index = (uint8_t)g->y;
        }
    }
    g->y = index;
}

ROUTINE(byte_intro_land) {
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        return;
    }
    set_obj8(g, OBJ_STEP, 6u);
    start_anim(g, 0u);
}

ROUTINE(byte_intro_open_message) {
    if (obj8(g, 0x39u) != 0u) {
        add_obj8(g, 0x39u, -1);
        return;
    }
    if ((ram8(g, WRAM_PROGRESS_FLAGS) & 8u) != 0u) {
        set_obj8(g, 0x39u, 0x78u);
        set_obj8(g, OBJ_STEP, 0x0Au);
        return;
    }
    set_ram8(g, WRAM_PROGRESS_FLAGS, ram8(g, WRAM_PROGRESS_FLAGS) | 8u);
    set_obj8(g, OBJ_STEP, 8u);
    set_obj8(g, 0x3Bu, 8u);
    set_ram8(g, 8u, 0x35u);
    set_ram8(g, WRAM_SCENE_VARS + 3u, 0x35u);
    set_a8(g, 0x35u);
    open_message_window(g);
}

ROUTINE(byte_intro_wait_for_message) {
    if ((ram8(g, WRAM_MESSAGE_STATE) & 0x80u) == 0u) {
        set_obj8(g, OBJ_STEP, 0x0Au);
        set_obj8(g, 0x39u, 2u);
        return;
    }
    set_ram8(g, 0u, 0u);
    set_ram8(g, 1u, 0x0Au);
    set_ram8(g, 2u, 0u);
    set_talking_anim(g);
}

ROUTINE(byte_intro_fill_health) {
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
        player_end_scene_wait(g);
        set_a8(g, 0x1Au);
        sound_play_song_long(g);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(byte_run) {
    end_if_player_dead(g);
    blink_boss_after_hit(g);
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: byte_pause(g); break;
    case 2u: byte_throw_mine(g); break;
    case 4u: byte_charge(g); break;
    case 6u: byte_combo(g); break;
    default: break;
    }
    take_shot_hits(g);
    uint16_t second_2 = g->y;
    uint8_t index = 0u;
    uint16_t second = 0u;
    if (!g->n) {
        if (!g->z) {
            play_sound_here(g, 0x21u);
            set_obj8(g, 0x37u, 0x3Cu);
            set_obj8(g, OBJ_WEAKNESS, 1u);
            set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xF1u);
            index = second_2;
        } else if (obj8(g, OBJ_HEALTH) == 0u) {
            byte_check_destroyed(g);
            set_obj8(g, OBJ_STATE, 4u);
            set_obj8(g, OBJ_SUB_STATE, 0u);
            set_obj8(g, OBJ_STEP, 0u);
            set_obj8(g, 0x3Au, 0u);
            set_obj8(g, 0x34u, 0u);
            set_a8(g, 0xF6u);
            g->y = 1u;
            sound_queue_long(g);
            start_anim(g, 0u);
            second = g->y;
            player_enter_door(g);
            index = second;
        } else {
            set_obj8(g, 0x36u, 0u);
            hurt_player_on_touch(g);
            if (g->z) {
                index = (uint8_t)g->y;
            } else {
                add_obj8(g, 0x36u, 1);
                index = (uint8_t)g->y;
            }
        }
        set_ram8(g, WRAM_SCENE_VARS + 1u, obj8(g, OBJ_STATE));
        set_ram8(g, WRAM_SCENE_VARS + 2u, obj8(g, OBJ_SUB_STATE));
        set_ram8(g, WRAM_SCENE_VARS + 3u, obj8(g, OBJ_STEP));
        draw_on_screen(g);
        g->y = index;
        step_anim(g);
        load_frame_tiles(g);
        return;
    }
    byte_check_destroyed(g);
    set_obj8(g, OBJ_STATE, 4u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
    set_obj8(g, 0x3Au, 0u);
    set_obj8(g, 0x34u, 0u);
    set_a8(g, 0xF6u);
    g->y = 1u;
    sound_queue_long(g);
    start_anim(g, 0u);
    second = g->y;
    player_enter_door(g);
    index = second;
    set_ram8(g, WRAM_SCENE_VARS + 1u, obj8(g, OBJ_STATE));
    set_ram8(g, WRAM_SCENE_VARS + 2u, obj8(g, OBJ_SUB_STATE));
    set_ram8(g, WRAM_SCENE_VARS + 3u, obj8(g, OBJ_STEP));
    draw_on_screen(g);
    g->y = index;
    step_anim(g);
    load_frame_tiles(g);
}

ROUTINE(byte_check_destroyed) {
    if (ram8(g, WRAM_HIT_SHOT_TYPE) != 0x0Bu && ram8(g, WRAM_HIT_SHOT_TYPE) != 0x14u && ram8(g, WRAM_HIT_SHOT_TYPE) != 0x1Cu && ram8(g, WRAM_HIT_SHOT_TYPE) != 0x0Eu && ram8(g, WRAM_HIT_SHOT_TYPE) != 0x17u) {
        set_obj8(g, 0x3Du, 1u);
    } else {
        set_obj8(g, 0x3Du, 0u);
    }
}

ROUTINE(byte_pause) {
    object_face_player(g);
    add_obj8(g, 0x39u, -1);
    if (obj8(g, 0x39u) == 0u) {
        set_obj8(g, OBJ_SUB_STATE, obj8(g, OBJ_STEP));
        set_obj8(g, OBJ_STEP, 0u);
    }
}

ROUTINE(byte_throw_mine) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: byte_throw_mine_begin(g); break;
    case 2u: byte_throw_mine_release(g); break;
    case 4u: byte_throw_mine_end(g); break;
    default: break;
    }
}

ROUTINE(byte_throw_mine_begin) {
    set_obj8(g, OBJ_STEP, 2u);
    set_obj8(g, 0x3Du, 0u);
    start_anim(g, 0x0Eu);
}

ROUTINE(byte_throw_mine_release) {
    uint16_t second = g->y;
    uint8_t index = 0u;
    if (obj8(g, 0x3Du) == 0u) {
        if ((obj8(g, OBJ_FRAME_FLAGS) & 0x40u) == 0u) {
            index = (uint8_t)g->y;
            g->y = index;
            return;
        }
        add_obj8(g, 0x3Du, 1);
        byte_spawn_mine(g);
    }
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        index = second;
    } else {
        set_obj8(g, OBJ_STEP, 4u);
        start_anim(g, 0x0Fu);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(byte_throw_mine_end) {
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, OBJ_SUB_STATE, 0u);
        set_obj8(g, OBJ_STEP, 4u);
        set_obj8(g, 0x39u, 0x3Cu);
        start_anim(g, 0u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(byte_charge) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: byte_charge_begin(g); break;
    case 2u: byte_charge_run(g); break;
    case 4u: byte_charge_hit_wall(g); break;
    default: break;
    }
}

ROUTINE(byte_charge_begin) {
    uint8_t value = 0u;
    if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
        value = 0xFCu;
    } else {
        value = 4u;
    }
    set_obj8(g, OBJ_X_SPEED + 1u, value);
    set_obj8(g, OBJ_X_SPEED, 0u);
    set_obj8(g, OBJ_STEP, 2u);
    set_obj8(g, 0x3Du, 0u);
    start_anim(g, 1u);
}

ROUTINE(byte_charge_run) {
    uint8_t index = 0u;
    uint8_t index_2 = 0u;
    if (obj8(g, 0x3Du) != 0u) {
        index = (uint8_t)g->y;
    } else {
        if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
            index_2 = (uint8_t)g->y;
            g->y = index_2;
            return;
        }
        add_obj8(g, 0x3Du, 1);
        start_anim(g, 2u);
        index = (uint8_t)g->y;
    }
    move_object_x(g);
    g->y = index;
    byte_spawn_smoke(g);
    if (obj8(g, 0x36u) != 0u) {
        object_face_player(g);
        set_obj8(g, OBJ_SUB_STATE, 6u);
        set_obj8(g, OBJ_STEP, 0u);
        set_obj8(g, 0x3Du, 0u);
        start_anim(g, 3u);
        return;
    }
    collide_terrain(g);
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 3u) == 0u) {
        index_2 = (uint8_t)g->y;
    } else {
        set_obj8(g, 0x3Du, 0u);
        set_obj8(g, 0x39u, 0x3Cu);
        set_a8(g, 0x3Cu);
        start_shake_x(g);
        set_obj8(g, OBJ_STEP, 4u);
        index_2 = (uint8_t)g->y;
    }
    g->y = index_2;
}

ROUTINE(byte_charge_hit_wall) {
    add_obj8(g, 0x39u, -1);
    uint8_t index = 0u;
    if (obj8(g, 0x39u) == 0u) {
        set_obj8(g, 0x39u, 0x3Cu);
        set_obj8(g, OBJ_STEP, 2u);
        set_obj8(g, OBJ_SUB_STATE, 0u);
        set_obj8(g, 0x3Du, 0u);
        player_end_scene_wait(g);
        start_anim(g, 0u);
        index = (uint8_t)g->y;
    } else {
        if (obj8(g, 0x3Du) != 0u) {
            if ((obj8(g, 0x3Du) & 1u) == 0u) {
                index = (uint8_t)g->y;
                g->y = index;
                return;
            }
            if (ram8(g, WRAM_PLAYER_INVULNERABLE) != 0u) {
                add_obj8(g, 0x3Du, 1);
                player_end_scene_wait(g);
                return;
            }
        }
        if ((ram8(g, WRAM_PLAYER_TERRAIN_TOUCH) & 3u) != 0u) {
            player_enter_door(g);
            add_obj8(g, 0x3Du, 1);
            return;
        }
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(byte_combo) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: byte_combo_uppercut(g); break;
    case 2u: byte_combo_face_player(g); break;
    case 4u: byte_combo_wait_for_player(g); break;
    case 6u: byte_combo_punch(g); break;
    default: break;
    }
}

ROUTINE(byte_combo_uppercut) {
    uint8_t index = 0u;
    if (obj8(g, 0x3Du) != 0u) {
        if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
            index = (uint8_t)g->y;
        } else {
            set_obj8(g, OBJ_STEP, 2u);
            set_obj8(g, 0x39u, 0x0Au);
            start_anim(g, 5u);
            index = (uint8_t)g->y;
        }
    } else {
        if ((obj8(g, OBJ_FRAME_FLAGS) & 0x40u) != 0u) {
            byte_throw_player_up(g);
            add_obj8(g, 0x3Du, 1);
            return;
        }
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(byte_combo_face_player) {
    object_face_player(g);
    add_obj8(g, 0x39u, -1);
    if (obj8(g, 0x39u) != 0u) {
        return;
    }
    set_obj8(g, OBJ_STEP, 4u);
}

ROUTINE(byte_combo_wait_for_player) {
    object_face_player(g);
    g->y = 0x0038u;
    check_player_near_x(g);
    if (g->c) {
        set_obj8(g, 0x39u, 0x78u);
        set_obj8(g, OBJ_STEP, 4u);
        set_obj8(g, OBJ_SUB_STATE, 0u);
        return;
    }
    g->y = 0x0040u;
    check_player_near_y(g);
    uint8_t index = 0u;
    if (g->c) {
        index = 0x40u;
    } else {
        set_obj8(g, OBJ_STEP, 6u);
        set_obj8(g, 0x3Du, 0u);
        start_anim(g, 6u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(byte_combo_punch) {
    uint8_t index = 0u;
    if (obj8(g, 0x3Du) != 0u) {
        if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
            index = (uint8_t)g->y;
        } else {
            set_obj8(g, 0x39u, 0x3Cu);
            set_obj8(g, OBJ_STEP, 4u);
            set_obj8(g, OBJ_SUB_STATE, 0u);
            start_anim(g, 0u);
            index = (uint8_t)g->y;
        }
    } else {
        if ((obj8(g, OBJ_FRAME_FLAGS) & 0x40u) != 0u) {
            damage_player(g);
            byte_knock_player_away(g);
            add_obj8(g, 0x3Du, 1);
            return;
        }
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(byte_defeat) {
    if (obj8(g, 0x3Du) == 0u) {
        switch (obj8(g, 0x3Au)) {
        case 0u:
        case 0x0Cu: byte_defeat_begin(g); break;
        case 2u: byte_destroyed_open_message(g); break;
        case 4u:
        case 0x10u: byte_defeat_wait_for_message(g); break;
        case 6u: byte_mark_destroyed(g); break;
        case 8u: byte_defeat_explode(g); break;
        case 0x0Au:
        case 0x16u: byte_defeat_end(g); break;
        case 0x0Eu: byte_retreat_open_message(g); break;
        case 0x12u: byte_retreat_begin(g); break;
        case 0x14u: byte_retreat_beam_out(g); break;
        default: break;
        }
        return;
    }
    switch (obj8(g, 0x3Au)) {
    case 0u: byte_defeat_begin(g); break;
    case 2u: byte_retreat_open_message(g); break;
    case 4u: byte_defeat_wait_for_message(g); break;
    case 6u: byte_retreat_begin(g); break;
    case 8u: byte_retreat_beam_out(g); break;
    case 0x0Au: byte_defeat_end(g); break;
    default: break;
    }
}

ROUTINE(byte_defeat_begin) {
    set_obj8(g, 0x39u, 0x1Eu);
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | obj8(g, 0x38u));
    set_ram8(g, WRAM_BOSS_OBJECT, 0u);
    set_ram8(g, WRAM_BOSS_OBJECT + 1u, 0u);
    set_ram8(g, WRAM_PLAYER_FACING, ram8(g, WRAM_PLAYER_FACING) & 0xBFu);
    object_face_player(g);
    set_ram8(g, WRAM_PLAYER_FACING, ((obj8(g, OBJ_ATTR) & 0x40u) ^ 0x40u) | ram8(g, WRAM_PLAYER_FACING));
    set_obj8(g, 0x3Au, 2u);
    draw_on_screen(g);
}

ROUTINE(byte_destroyed_open_message) {
    add_obj8(g, 0x39u, -1);
    if (obj8(g, 0x39u) == 0u) {
        set_obj8(g, 0x3Au, 4u);
        set_ram8(g, WRAM_SCENE_VARS + 3u, 0x37u);
        set_ram8(g, 8u, 0x37u);
        set_a8(g, 0x37u);
        open_message_window(g);
    }
    draw_on_screen(g);
}

ROUTINE(byte_retreat_open_message) {
    add_obj8(g, 0x39u, -1);
    if (obj8(g, 0x39u) == 0u) {
        set_obj8(g, 0x3Au, 4u);
        set_obj8(g, 0x3Bu, 4u);
        set_ram8(g, 8u, 0x36u);
        set_ram8(g, WRAM_SCENE_VARS + 3u, 0x36u);
        set_a8(g, 0x36u);
        open_message_window(g);
    }
    draw_on_screen(g);
}

ROUTINE(byte_defeat_wait_for_message) {
    if ((ram8(g, WRAM_MESSAGE_STATE) & 0x80u) == 0u) {
        set_obj8(g, 0x3Au, 6u);
        draw_on_screen(g);
        return;
    }
    set_ram8(g, 0u, 0u);
    set_ram8(g, 1u, 0x0Au);
    set_ram8(g, 2u, 0u);
    set_talking_anim(g);
    draw_on_screen(g);
    step_anim(g);
    load_frame_tiles(g);
}

ROUTINE(byte_mark_destroyed) {
    set_ram8(g, WRAM_FIXED_RED, 0u);
    set_ram8(g, WRAM_FIXED_GREEN, 0u);
    set_ram8(g, WRAM_FIXED_BLUE, 0u);
    set_ram8(g, WRAM_RIVALS_BEATEN, ram8(g, WRAM_RIVALS_BEATEN) | 0x0Cu);
    set_obj8(g, 0x3Au, 8u);
    set_obj8(g, OBJ_PARAM, 8u);
    draw_on_screen(g);
}

ROUTINE(byte_defeat_explode) {
    if (obj8(g, 0x39u) != 0u) {
        add_obj8(g, 0x39u, -1);
        draw_on_screen(g);
        return;
    }
    boss_explode(g);
    if ((obj8(g, 0x34u) & 0x80u) != 0u) {
        set_obj8(g, 0x3Au, 0x0Au);
        set_obj8(g, 0x39u, 0x1Eu);
    }
}

ROUTINE(byte_defeat_end) {
    add_obj8(g, 0x39u, -1);
    if (obj8(g, 0x39u) != 0u) {
        return;
    }
    g->x = 0x00A0u;
    g->y = 0x001Cu;
    load_palette_set_at(g);
    set_a8(g, rom8(g, STAGE_LOAD_DATA + ram8(g, WRAM_STAGE)));
    g->x = ram8(g, WRAM_STAGE);
    g->y = (uint8_t)g->y;
    sound_play_song_long(g);
    uint16_t second = g->y;
    player_end_scene_wait(g);
    set_ram8(g, WRAM_MESSAGE_FLAGS + 1u, ram8(g, WRAM_MESSAGE_FLAGS + 1u) & 0x7Eu);
    set_ram8(g, WRAM_FREEZE_PALETTE_SCRIPTS, 0u);
    g->y = (uint8_t)second;
    remove_object(g);
}

ROUTINE(byte_retreat_begin) {
    set_ram8(g, WRAM_RIVALS_BEATEN, ram8(g, WRAM_RIVALS_BEATEN) | 4u);
    beam_out_as_two_images_begin(g);
}

ROUTINE(byte_retreat_beam_out) {
    beam_out_as_two_images(g);
}

ROUTINE(byte_spawn_smoke) {
    uint8_t index = 0u;
    if ((ram8(g, WRAM_TASK_FRAMES) & 3u) != 0u) {
        index = (uint8_t)g->y;
    } else {
        set_ram16(g, 0u, 0x0022u);
        set_ram16(g, 2u, 0x0024u);
        set_ram16(g, 4u, 0x0024u);
        set_ram16(g, 6u, 0x00C0u);
        spawn_moving_smoke(g);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(byte_throw_player_up) {
    uint16_t second = g->y;
    find_enemy_shot_slot(g);
    uint16_t slot = g->x;
    if (g->z) {
        byte_init_shot(g);
        set_near8(g, slot + OBJ_PARAM, 2u);
    }
    g->y = (uint8_t)second;
}

ROUTINE(byte_knock_player_away) {
    uint16_t second = g->y;
    find_enemy_shot_slot(g);
    uint16_t slot = g->x;
    if (g->z) {
        byte_init_shot(g);
        set_near8(g, slot + OBJ_PARAM, 4u);
    }
    g->y = (uint8_t)second;
}

ROUTINE(byte_spawn_mine) {
    uint16_t second = g->y;
    find_enemy_shot_slot(g);
    uint16_t slot = g->x;
    if (g->z) {
        byte_init_shot(g);
        set_near8(g, slot + OBJ_PARAM, 0u);
    }
    g->y = (uint8_t)second;
}

ROUTINE(byte_init_shot) {
    set_near8(g, g->x, near8(g, g->x) + 1u);
    set_near8(g, g->x + OBJ_TYPE, 0x1Fu);
    set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
    set_near8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR) | obj8(g, 0x38u));
    set_near8(g, g->x + OBJ_WEAKNESS, 0x1Bu);
    set_near8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
    set_near8(g, g->x + OBJ_LAYER, 8u);
    uint16_t value = 0u;
    if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
        value = 0xFFE4u;
    } else {
        value = 0x001Cu;
    }
    set_near16(g, g->x + OBJ_X, value + obj16(g, OBJ_X));
    set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y) - 2u);
    set_near16(g, g->x + 0x38u, g->dp);
    g->a = g->dp;
}
