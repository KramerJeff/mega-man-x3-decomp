#include "helpers.h"

ROUTINE(update_crush_crawfish) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: crawfish_start(g); break;
    case 2u: crawfish_run(g); break;
    case 4u: crawfish_defeat(g); break;
    case 6u: crawfish_caught(g); break;
    case 8u: crawfish_resume(g); break;
    case 0x0Au: crawfish_stunned(g); break;
    default: break;
    }
}

ROUTINE(crawfish_caught) {
    uint8_t index = 0u;
    uint8_t value = 0u;
    if ((obj8(g, 0x33u) & 0x80u) == 0u) {
        add_obj8(g, OBJ_INVULNERABLE, -1);
        if (obj8(g, OBJ_INVULNERABLE) != 0u) {
            index = (uint8_t)g->y;
            if (obj8(g, OBJ_STATE) != 4u) {
                g->y = index;
                crawfish_run(g);
                return;
            }
            set_obj8(g, OBJ_STATE, 4u);
            set_obj8(g, OBJ_SUB_STATE, 0u);
            set_obj8(g, OBJ_STEP, 0u);
            set_obj8(g, 0x3Au, 0u);
            if ((obj8(g, 0x3Cu) & 0x80u) == 0u) {
                value = 0x0Du;
            } else {
                value = 0x0Cu;
            }
            start_anim(g, value);
            set_ram8(g, WRAM_SCENE_VARS + 1u, obj8(g, OBJ_STATE));
            set_ram8(g, WRAM_SCENE_VARS + 2u, obj8(g, OBJ_SUB_STATE));
            set_ram8(g, WRAM_SCENE_VARS + 3u, obj8(g, OBJ_STEP));
            draw_on_screen(g);
            step_anim(g);
            load_frame_tiles(g);
            return;
        }
    }
    run_gravity_well_catch(g);
    set_obj8(g, OBJ_SUB_STATE, 8u);
    index = (uint8_t)g->y;
    if (obj8(g, OBJ_STATE) != 4u) {
        g->y = index;
        crawfish_run(g);
        return;
    }
    set_obj8(g, OBJ_STATE, 4u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
    set_obj8(g, 0x3Au, 0u);
    if ((obj8(g, 0x3Cu) & 0x80u) == 0u) {
        value = 0x0Du;
    } else {
        value = 0x0Cu;
    }
    start_anim(g, value);
    set_ram8(g, WRAM_SCENE_VARS + 1u, obj8(g, OBJ_STATE));
    set_ram8(g, WRAM_SCENE_VARS + 2u, obj8(g, OBJ_SUB_STATE));
    set_ram8(g, WRAM_SCENE_VARS + 3u, obj8(g, OBJ_STEP));
    draw_on_screen(g);
    step_anim(g);
    load_frame_tiles(g);
}

ROUTINE(crawfish_resume) {
    set_obj8(g, OBJ_STATE, 2u);
    crawfish_run(g);
}

ROUTINE(crawfish_stunned) {
    run_enemy_stun_undrawn(g);
    if (obj8(g, OBJ_STATE) != 4u) {
        crawfish_run(g);
        return;
    }
    set_obj8(g, OBJ_STATE, 4u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
    set_obj8(g, 0x3Au, 0u);
    uint8_t value = 0u;
    if ((obj8(g, 0x3Cu) & 0x80u) == 0u) {
        value = 0x0Du;
    } else {
        value = 0x0Cu;
    }
    start_anim(g, value);
    set_ram8(g, WRAM_SCENE_VARS + 1u, obj8(g, OBJ_STATE));
    set_ram8(g, WRAM_SCENE_VARS + 2u, obj8(g, OBJ_SUB_STATE));
    set_ram8(g, WRAM_SCENE_VARS + 3u, obj8(g, OBJ_STEP));
    draw_on_screen(g);
    step_anim(g);
    load_frame_tiles(g);
}

ROUTINE(crawfish_start) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: crawfish_start_load(g); break;
    case 2u: crawfish_start_place(g); break;
    case 4u: crawfish_intro(g); break;
    default: break;
    }
}

ROUTINE(crawfish_start_load) {
    uint16_t second = g->y;
    check_stage_12(g);
    uint8_t index_2 = 0u;
    if (g->z) {
        if (ram8(g, WRAM_STAGE_KEPT_FLAGS) != 9u) {
            remove_object(g);
            return;
        }
        if (ram8(g, WRAM_PLAYER_SUB_STATE) != 0u) {
            index_2 = second;
            g->y = index_2;
            return;
        }
    } else if ((ram8(g, WRAM_WEAPON_ENERGY + 6u) & 0x40u) != 0u) {
        crawfish_defeat_end(g);
        return;
    }
    player_enter_door(g);
    set_ram8(g, WRAM_SCENE_VARS + 1u, 0u);
    set_ram8(g, WRAM_SCENE_VARS + 2u, 0u);
    set_ram8(g, WRAM_SCENE_VARS + 3u, 0u);
    set_obj8(g, OBJ_SUB_STATE, 2u);
    set_a8(g, 0x5Bu);
    sound_upload_long(g);
    uint8_t index = 0u;
    if (ram8(g, WRAM_BOSS_MUSIC_ON) == 0u) {
        index = (uint8_t)g->y;
    } else {
        set_a8(g, 0x27u);
        sound_play_song_long(g);
        index = (uint8_t)g->y;
    }
    if (ram8(g, WRAM_STAGE) != 0x0Cu) {
        index_2 = index;
        g->y = index_2;
        return;
    }
    set_ram8(g, WRAM_SECTION_DATA, 9u);
    g->y = index;
    start_load_section_sprites_long(g);
}

ROUTINE(crawfish_start_place) {
    if (ram8(g, WRAM_GAME_SUB_STEP + 6u) != 0u || (ram8(g, WRAM_PLAYER_TERRAIN_TOUCH) & 4u) == 0u) {
        return;
    }
    init_object(g);
    set_ram8(g, WRAM_SCENE_VARS + 4u, obj8(g, OBJ_WEAKNESS));
    set_obj8(g, OBJ_HEALTH, 0u);
    set_obj8(g, 0x3Bu, 0u);
    set_obj8(g, 0x37u, 0u);
    set_obj8(g, 0x3Du, 0u);
    set_obj8(g, 0x3Cu, 0x80u);
    set_obj8(g, OBJ_DAMAGE, 4u);
    set_obj8(g, OBJ_LAYER, 6u);
    set_obj8(g, OBJ_ATTR, 0x29u);
    set_obj8(g, 0x38u, 0x29u);
    object_face_player(g);
    set_obj16(g, OBJ_X, ram16(g, WRAM_CAMERA_X) + 0x00C0u);
    set_obj16(g, OBJ_Y, ram16(g, WRAM_CAMERA_Y) - 0x0020u);
    set_obj16(g, OBJ_Y_SPEED, 0xFD00u);
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_TILE_SET, (uint16_t)CRAWFISH_FRAME_TILES);
    set_obj16(g, OBJ_HITBOX, (uint16_t)CRAWFISH_START_PLACE_DATA);
    set_ram16(g, WRAM_BOSS_OBJECT, g->dp);
    set_obj8(g, OBJ_SUB_STATE, 4u);
    set_ram8(g, WRAM_SCENE_VARS + 2u, 4u);
    set_obj8(g, OBJ_STEP, 0u);
    set_obj8(g, OBJ_STATE, 0u);
    g->a = (high_byte(g->dp) << 8) | 4u;
    crawfish_intro(g);
}

ROUTINE(crawfish_intro) {
    g->x = obj8(g, OBJ_STEP);
    switch (obj8(g, OBJ_STEP)) {
    case 0u: crawfish_intro_begin(g); break;
    case 2u: crawfish_intro_drop(g); break;
    case 4u: crawfish_intro_land(g); break;
    case 6u: crawfish_intro_pose(g); break;
    case 8u: crawfish_intro_fill_health(g); break;
    default: break;
    }
    draw_on_screen(g);
    step_anim(g);
    load_frame_tiles(g);
}

ROUTINE(crawfish_intro_begin) {
    start_anim(g, 0u);
    set_obj8(g, OBJ_STEP, 2u);
}

ROUTINE(crawfish_intro_drop) {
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
            start_anim(g, 0u);
            index = (uint8_t)g->y;
        }
    }
    g->y = index;
}

ROUTINE(crawfish_intro_land) {
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        start_anim(g, 4u);
        set_obj8(g, OBJ_STEP, 6u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(crawfish_intro_pose) {
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u) {
        set_obj8(g, OBJ_STEP, 8u);
        set_obj8(g, 0x39u, 2u);
    }
}

ROUTINE(crawfish_intro_fill_health) {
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
        object_face_player(g);
        set_obj8(g, OBJ_STATE, 2u);
        set_obj8(g, OBJ_SUB_STATE, 0u);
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

ROUTINE(crawfish_run) {
    end_if_player_dead(g);
    blink_boss_after_hit(g);
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: crawfish_grab(g); break;
    case 2u: crawfish_back_dash(g); break;
    case 4u: crawfish_throw_claw(g); break;
    case 6u: crawfish_crawler_shots(g); break;
    case 8u: crawfish_choose(g); break;
    case 0x0Au: crawfish_shocked(g); break;
    case 0x0Cu: crawfish_quaked(g); break;
    default: break;
    }
    take_shot_hits(g);
    uint16_t second = g->y;
    uint8_t index_3 = 0u;
    uint8_t value = 0u;
    if (!g->n) {
        if (!g->z) {
            if (obj8(g, 0x37u) != 0u) {
                index_3 = (uint8_t)g->y;
            } else {
                crawfish_check_thunder_hit(g);
                uint8_t index_2 = 0u;
                if (!g->c) {
                    index_2 = second;
                } else {
                    uint8_t index = 0u;
                    if ((obj8(g, 0x3Cu) & 0x80u) == 0u) {
                        start_anim(g, 0x0Du);
                        index = (uint8_t)g->y;
                    } else {
                        start_anim(g, 0x0Cu);
                        index = (uint8_t)g->y;
                    }
                    set_obj8(g, 0x39u, 0x3Cu);
                    index_2 = index;
                }
                play_sound_here(g, 0x21u);
                set_obj8(g, 0x37u, 0x3Cu);
                set_obj8(g, OBJ_WEAKNESS, 1u);
                set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xF1u);
                index_3 = index_2;
            }
        } else if (obj8(g, OBJ_HEALTH) == 0u) {
            set_obj8(g, OBJ_STATE, 4u);
            set_obj8(g, OBJ_SUB_STATE, 0u);
            set_obj8(g, OBJ_STEP, 0u);
            set_obj8(g, 0x3Au, 0u);
            if ((obj8(g, 0x3Cu) & 0x80u) == 0u) {
                value = 0x0Du;
            } else {
                value = 0x0Cu;
            }
            start_anim(g, value);
            index_3 = (uint8_t)g->y;
        } else if ((obj8(g, 0x3Du) & 0x80u) != 0u) {
            index_3 = (uint8_t)g->y;
        } else if (ram8(g, WRAM_PLAYER_SUB_STATE) == 0x74u) {
            index_3 = (uint8_t)g->y;
        } else if (ram8(g, WRAM_PLAYER_BLINK_TIMER) != 0u) {
            index_3 = (uint8_t)g->y;
        } else {
            hurt_player_on_touch(g);
            index_3 = (uint8_t)g->y;
        }
        set_ram8(g, WRAM_SCENE_VARS + 1u, obj8(g, OBJ_STATE));
        set_ram8(g, WRAM_SCENE_VARS + 2u, obj8(g, OBJ_SUB_STATE));
        set_ram8(g, WRAM_SCENE_VARS + 3u, obj8(g, OBJ_STEP));
        draw_on_screen(g);
        g->y = index_3;
        step_anim(g);
        load_frame_tiles(g);
        return;
    }
    set_obj8(g, OBJ_STATE, 4u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
    set_obj8(g, 0x3Au, 0u);
    if ((obj8(g, 0x3Cu) & 0x80u) == 0u) {
        value = 0x0Du;
    } else {
        value = 0x0Cu;
    }
    start_anim(g, value);
    index_3 = (uint8_t)g->y;
    set_ram8(g, WRAM_SCENE_VARS + 1u, obj8(g, OBJ_STATE));
    set_ram8(g, WRAM_SCENE_VARS + 2u, obj8(g, OBJ_SUB_STATE));
    set_ram8(g, WRAM_SCENE_VARS + 3u, obj8(g, OBJ_STEP));
    draw_on_screen(g);
    g->y = index_3;
    step_anim(g);
    load_frame_tiles(g);
}

ROUTINE(crawfish_check_thunder_hit) {
    if (ram8(g, WRAM_HIT_SHOT_TYPE) == 0x12u) {
        set_obj8(g, OBJ_SUB_STATE, 0x0Cu);
    } else {
        if (ram8(g, WRAM_HIT_SHOT_TYPE) != 9u && ram8(g, WRAM_HIT_SHOT_TYPE) != 0x0Fu && ram8(g, WRAM_HIT_SHOT_TYPE) != 0x1Bu) {
            g->c = false;
            return;
        }
        set_obj8(g, OBJ_SUB_STATE, 0x0Au);
    }
    if (ram8(g, WRAM_PLAYER_SUB_STATE) == 0x16u) {
        player_release_grab(g);
    }
    g->c = true;
}

ROUTINE(crawfish_grab) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: crawfish_grab_begin(g); break;
    case 2u: crawfish_grab_dash(g); break;
    case 4u: crawfish_grab_crush(g); break;
    default: break;
    }
}

ROUTINE(crawfish_grab_begin) {
    object_face_player(g);
    uint8_t value = 0u;
    if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
        if (obj8(g, OBJ_X) >= 0x40u) {
            set_obj8(g, OBJ_X_SPEED, 0u);
            if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
                value = 0xFDu;
            } else {
                value = 3u;
            }
            set_obj8(g, OBJ_X_SPEED + 1u, value);
            set_obj8(g, 0x39u, 0x1Eu);
            set_obj8(g, OBJ_STEP, 2u);
            start_anim(g, 1u);
            return;
        }
    } else if (obj8(g, OBJ_X) < 0xC0u) {
        set_obj8(g, OBJ_X_SPEED, 0u);
        if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
            value = 0xFDu;
        } else {
            value = 3u;
        }
        set_obj8(g, OBJ_X_SPEED + 1u, value);
        set_obj8(g, 0x39u, 0x1Eu);
        set_obj8(g, OBJ_STEP, 2u);
        start_anim(g, 1u);
        return;
    }
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) ^ 0x40u);
    set_obj8(g, OBJ_X_SPEED, 0u);
    if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
        value = 0xFDu;
    } else {
        value = 3u;
    }
    set_obj8(g, OBJ_X_SPEED + 1u, value);
    set_obj8(g, 0x39u, 0x1Eu);
    set_obj8(g, OBJ_STEP, 2u);
    start_anim(g, 1u);
}

ROUTINE(crawfish_grab_dash) {
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        return;
    }
    add_obj8(g, 0x39u, -1);
    uint8_t index = 0u;
    if (obj8(g, 0x39u) != 0u) {
        move_object_x(g);
        crawfish_spawn_dash_smoke_ahead(g);
        uint16_t second = g->y;
        g->x = 0x09D8u;
        check_overlap(g);
        if (g->c && ram8(g, WRAM_PLAYER_HEALTH) != 0u) {
            player_held_by_boss(g);
            set_obj8(g, OBJ_DAMAGE, 1u);
            set_obj8(g, 0x39u, 0xBFu);
            set_obj8(g, 0x3Au, 0x1Eu);
            set_obj8(g, 0x36u, 0u);
            set_obj8(g, OBJ_STEP, 4u);
            start_anim(g, 5u);
            return;
        }
        g->y = (uint8_t)second;
        collide_terrain(g);
        if ((obj8(g, OBJ_TERRAIN_TOUCH) & 3u) == 0u) {
            index = (uint8_t)g->y;
            g->y = index;
            return;
        }
    }
    set_obj8(g, 0x39u, 0x28u);
    set_obj8(g, OBJ_SUB_STATE, 8u);
    set_obj8(g, OBJ_STEP, 0u);
    start_anim(g, 0u);
    index = (uint8_t)g->y;
    g->y = index;
}

ROUTINE(crawfish_grab_crush) {
    uint8_t value_4 = (obj8(g, OBJ_FRAME_FLAGS) & 3u) << 1;
    uint16_t value = 0u;
    if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
        value = rom16(g, CRAWFISH_GRAB_CRUSH_DATA_2 + value_4);
    } else {
        value = rom16(g, CRAWFISH_GRAB_CRUSH_DATA + value_4);
    }
    set_ram16(g, WRAM_PLAYER_X, value + obj16(g, OBJ_X));
    uint16_t value_5 = rom16(g, CRAWFISH_GRAB_CRUSH_DATA_3 + value_4) + obj16(g, OBJ_Y);
    set_ram16(g, WRAM_PLAYER_Y, value_5);
    add_obj8(g, 0x39u, -1);
    if (obj8(g, 0x39u) != 0u) {
        crawfish_check_player_struggle(g);
        if (!g->c) {
            if (obj8(g, 0x39u) == 0x10u) {
                play_sound_centred(g, 0x71u);
            }
            uint8_t index = 0u;
            uint8_t value_2 = 0u;
            uint8_t value_3 = 0u;
            if ((obj8(g, 0x39u) & 0x1Fu) != 0u) {
                value_2 = high_byte(value_5);
                value_3 = obj8(g, 0x39u) & 0x1Fu;
                index = value_4;
            } else {
                g->a = (high_byte(value_5) << 8) | (obj8(g, 0x39u) & 0x1Fu);
                g->y = value_4;
                damage_player(g);
                value_2 = high_byte(g->a);
                value_3 = (uint8_t)g->a;
                index = (uint8_t)g->y;
            }
            g->a = (value_2 << 8) | value_3;
            g->y = index;
            return;
        }
    }
    player_release_grab(g);
    set_obj8(g, OBJ_DAMAGE, 4u);
    set_obj8(g, OBJ_SUB_STATE, 8u);
    set_obj8(g, 0x39u, 0x5Au);
    g->a = (high_byte(value_5) << 8) | 0u;
    set_anim(g);
}

ROUTINE(crawfish_back_dash) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: crawfish_back_dash_wait(g); break;
    case 2u: crawfish_back_dash_run(g); break;
    case 4u: crawfish_back_dash_end(g); break;
    default: break;
    }
}

ROUTINE(crawfish_back_dash_wait) {
    if (obj8(g, 0x39u) != 0u) {
        add_obj8(g, 0x39u, -1);
        return;
    }
    set_obj8(g, OBJ_X_SPEED, 0u);
    uint8_t value = 0u;
    if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
        value = 5u;
    } else {
        value = 0xFBu;
    }
    set_obj8(g, OBJ_X_SPEED + 1u, value);
    set_obj8(g, OBJ_STEP, 2u);
    start_anim(g, 2u);
}

ROUTINE(crawfish_back_dash_run) {
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        return;
    }
    move_object_x(g);
    crawfish_spawn_dash_smoke_behind(g);
    uint16_t second = g->y;
    g->x = 0x09D8u;
    check_overlap(g);
    uint8_t index = 0u;
    if (!g->c) {
        g->y = (uint8_t)second;
        collide_terrain(g);
        if ((obj8(g, OBJ_TERRAIN_TOUCH) & 3u) == 0u) {
            index = (uint8_t)g->y;
        } else {
            object_face_player(g);
            set_obj8(g, 0x39u, 0x3Cu);
            set_obj8(g, OBJ_STEP, 4u);
            start_anim(g, 0u);
            index = (uint8_t)g->y;
        }
    } else {
        crawfish_spawn_shove(g);
        set_obj8(g, 0x39u, 0x78u);
        set_obj8(g, OBJ_STEP, 4u);
        start_anim(g, 5u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(crawfish_back_dash_end) {
    add_obj8(g, 0x39u, -1);
    if (obj8(g, 0x39u) != 0u) {
        return;
    }
    set_obj8(g, 0x39u, 0x14u);
    set_obj8(g, OBJ_SUB_STATE, 8u);
    start_anim(g, 0u);
}

ROUTINE(crawfish_throw_claw) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: crawfish_throw_claw_aim(g); break;
    case 2u: crawfish_throw_claw_release(g); break;
    case 4u: crawfish_throw_claw_wait_return(g); break;
    default: break;
    }
}

ROUTINE(crawfish_throw_claw_aim) {
    set_obj8(g, OBJ_STEP, 2u);
    object_face_player(g);
    set_obj8(g, 0x35u, 0u);
    if ((ram8(g, WRAM_PLAYER_Y) & 0x80u) == 0u) {
        set_obj8(g, 0x35u, 2u);
    }
    start_anim(g, 2u);
}

ROUTINE(crawfish_throw_claw_release) {
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x40u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        crawfish_spawn_claw(g);
        set_obj8(g, 0x3Cu, obj8(g, 0x3Cu) & 0x7Fu);
        play_sound_centred(g, 0x70u);
        set_obj8(g, OBJ_STEP, 4u);
        start_anim(g, 6u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(crawfish_throw_claw_wait_return) {
    if ((obj8(g, 0x3Du) & 1u) == 0u) {
        set_obj8(g, 0x3Du, obj8(g, 0x3Du) | 1u);
    }
    uint8_t index = 0u;
    if ((obj8(g, 0x3Cu) & 0x80u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, 0x3Du, 0u);
        set_obj8(g, 0x39u, 0x1Eu);
        set_obj8(g, OBJ_SUB_STATE, 8u);
        start_anim(g, 0u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(crawfish_crawler_shots) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: crawfish_crawler_shots_begin(g); break;
    case 2u: crawfish_crawler_shots_fire(g); break;
    case 4u: crawfish_crawler_shots_recover(g); break;
    case 6u: crawfish_crawler_shots_next(g); break;
    default: break;
    }
}

ROUTINE(crawfish_crawler_shots_begin) {
    object_face_player(g);
    set_obj8(g, 0x3Au, 2u);
    set_obj8(g, OBJ_STEP, 2u);
    start_anim(g, 0x0Bu);
}

ROUTINE(crawfish_crawler_shots_fire) {
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x40u) != 0u) {
        crawfish_spawn_crawler_shot(g);
        play_sound_centred(g, 0x72u);
        set_obj8(g, OBJ_STEP, 4u);
    }
}

ROUTINE(crawfish_crawler_shots_recover) {
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, OBJ_STEP, 6u);
        set_obj8(g, 0x39u, 0x1Eu);
        start_anim(g, 0u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(crawfish_crawler_shots_next) {
    add_obj8(g, 0x39u, -1);
    uint8_t index = 0u;
    if (obj8(g, 0x39u) != 0u) {
        index = (uint8_t)g->y;
    } else {
        add_obj8(g, 0x3Au, -1);
        if (obj8(g, 0x3Au) == 0u) {
            set_obj8(g, 0x39u, 0u);
            set_obj8(g, OBJ_SUB_STATE, 8u);
            return;
        }
        object_face_player(g);
        set_obj8(g, OBJ_STEP, 2u);
        start_anim(g, 0x0Bu);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(crawfish_choose) {
    if (obj8(g, OBJ_STATE) == 2u) {
        if (obj8(g, 0x39u) == 0u) {
            if (ram8(g, WRAM_PLAYER_Y) < 0x90u) {
                set_obj8(g, 0x3Bu, obj8(g, 0x3Bu) ^ 2u);
                if ((obj8(g, 0x3Bu) & 2u) == 0u) {
                    set_obj8(g, OBJ_SUB_STATE, 6u);
                    set_obj8(g, OBJ_STEP, 0u);
                    return;
                }
                set_obj8(g, OBJ_SUB_STATE, 4u);
                set_obj8(g, OBJ_STEP, 0u);
                return;
            }
            if ((int8_t)(obj8(g, OBJ_HEALTH) - 0x10u) < 0) {
                random(g);
                if (((uint8_t)g->a & 1u) != 0u) {
                    set_obj8(g, 0x39u, 0x0Au);
                    set_obj8(g, OBJ_SUB_STATE, 2u);
                    set_obj8(g, OBJ_STEP, 0u);
                    object_face_player(g);
                    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) ^ 0x40u);
                    return;
                }
            }
            set_obj8(g, OBJ_SUB_STATE, 0u);
            set_obj8(g, OBJ_STEP, 0u);
            return;
        }
        add_obj8(g, 0x39u, -1);
    }
}

ROUTINE(crawfish_shocked) {
    if (obj8(g, 0x39u) == 0u) {
        if ((obj8(g, 0x3Cu) & 0x80u) != 0u) {
            set_obj8(g, 0x39u, 0x0Au);
            set_obj8(g, 0x37u, 0x5Au);
            set_obj8(g, 0x3Eu, 0u);
            set_obj8(g, 0x3Du, 0u);
            set_obj8(g, OBJ_SUB_STATE, 8u);
            set_obj8(g, OBJ_STEP, 0u);
            start_anim(g, 0u);
            return;
        }
    } else {
        add_obj8(g, 0x39u, -1);
    }
    uint8_t index = 0u;
    if ((obj8(g, 0x3Cu) & 0x80u) == 0u) {
        index = (uint8_t)g->y;
    } else if ((obj8(g, 0x3Cu) & 0x40u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, 0x3Cu, obj8(g, 0x3Cu) & 0xBFu);
        start_anim(g, 0x0Cu);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(crawfish_quaked) {
    uint8_t index = 0u;
    if (obj8(g, 0x39u) != 0u) {
        add_obj8(g, 0x39u, -1);
        if (obj8(g, 0x39u) != 0u) {
            if ((obj8(g, 0x3Cu) & 0x80u) == 0u) {
                index = (uint8_t)g->y;
            } else if ((obj8(g, 0x3Cu) & 0x40u) == 0u) {
                index = (uint8_t)g->y;
            } else {
                set_obj8(g, 0x3Cu, obj8(g, 0x3Cu) & 0xBFu);
                start_anim(g, 0x0Cu);
                index = (uint8_t)g->y;
            }
            g->y = index;
            return;
        }
        set_obj8(g, OBJ_INVULNERABLE, 0u);
    }
    if ((obj8(g, 0x3Cu) & 0x80u) != 0u) {
        set_obj8(g, 0x39u, 0x0Au);
        set_obj8(g, 0x37u, 0x5Au);
        set_obj8(g, 0x3Eu, 0u);
        set_obj8(g, 0x3Du, 0u);
        set_obj8(g, OBJ_SUB_STATE, 8u);
        set_obj8(g, OBJ_STEP, 0u);
        start_anim(g, 0u);
        return;
    }
    if ((obj8(g, 0x3Cu) & 0x80u) == 0u) {
        index = (uint8_t)g->y;
    } else if ((obj8(g, 0x3Cu) & 0x40u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, 0x3Cu, obj8(g, 0x3Cu) & 0xBFu);
        start_anim(g, 0x0Cu);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(crawfish_defeat) {
    g->x = obj8(g, 0x3Au);
    switch (obj8(g, 0x3Au)) {
    case 0u: crawfish_defeat_begin(g); break;
    case 2u: crawfish_defeat_explode(g); break;
    case 4u: crawfish_defeat_end(g); break;
    default: break;
    }
}

ROUTINE(crawfish_defeat_begin) {
    set_obj8(g, OBJ_PARAM, 0u);
    boss_death_begin(g);
}

ROUTINE(crawfish_defeat_explode) {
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

ROUTINE(crawfish_defeat_end) {
    uint16_t second = g->y;
    check_stage_12(g);
    uint8_t index = 0u;
    if (g->z) {
        end_rematch(g);
        set_ram8(g, WRAM_REMATCHES_WON, ram8(g, WRAM_REMATCHES_WON) | 0x80u);
        index = (uint8_t)g->y;
    } else {
        set_ram8(g, WRAM_WEAPON_ENERGY + 6u, 0xFFu);
        add_ram8(g, WRAM_STAGE_END, 1);
        index = second;
    }
    g->y = index;
    remove_object(g);
}

ROUTINE(crawfish_spawn_dash_smoke_ahead) {
    set_ram16(g, 0u, 0x0018u);
    set_ram16(g, 2u, 0x0018u);
    set_ram16(g, 4u, 0u);
    set_ram16(g, 6u, 0x00C0u);
    uint8_t index = 0u;
    uint8_t value = 0u;
    uint8_t value_2 = 0u;
    if ((ram8(g, WRAM_FRAME_COUNTER) & 3u) != 0u) {
        value = 0u;
        value_2 = ram8(g, WRAM_FRAME_COUNTER) & 3u;
        index = (uint8_t)g->y;
    } else {
        spawn_moving_smoke(g);
        value = high_byte(g->a);
        value_2 = (uint8_t)g->a;
        index = (uint8_t)g->y;
    }
    g->a = (value << 8) | value_2;
    g->y = index;
}

ROUTINE(crawfish_spawn_dash_smoke_behind) {
    set_ram16(g, 0u, 0xFFF0u);
    set_ram16(g, 2u, 0x0018u);
    set_ram16(g, 4u, 0u);
    set_ram16(g, 6u, 0x00C0u);
    uint8_t index = 0u;
    if ((ram8(g, WRAM_FRAME_COUNTER) & 3u) != 0u) {
        index = (uint8_t)g->y;
    } else {
        spawn_moving_smoke(g);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(crawfish_spawn_claw) {
    find_enemy_shot_slot(g);
    uint16_t slot = g->x;
    uint8_t value = 0u;
    uint8_t value_2 = 0u;
    if (!g->z) {
        value = high_byte(g->a);
        value_2 = (uint8_t)g->a;
    } else {
        crawfish_set_up_shot(g);
        set_near8(g, slot + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
        set_near8(g, slot + OBJ_ATTR, obj8(g, OBJ_ATTR) | obj8(g, 0x38u));
        uint16_t tile_set = obj16(g, OBJ_TILE_SET);
        set_near16(g, slot + OBJ_TILE_SET, tile_set);
        set_near8(g, slot + 0x37u, 0u);
        value = high_byte(tile_set);
        value_2 = tile_set;
    }
    g->a = (value << 8) | value_2;
}

ROUTINE(crawfish_spawn_crawler_shot) {
    uint16_t second = g->y;
    find_enemy_shot_slot(g);
    uint16_t slot = g->x;
    if (g->z) {
        crawfish_set_up_shot(g);
        add_obj8(g, 0x3Cu, 1);
        set_near8(g, slot + 0x37u, 2u);
    }
    g->y = (uint8_t)second;
}

ROUTINE(crawfish_spawn_shot_unused) {
    find_enemy_shot_slot(g);
    uint16_t slot = g->x;
    if (g->z) {
        crawfish_set_up_shot(g);
        add_obj8(g, 0x3Cu, 1);
        set_near8(g, slot + 0x37u, 4u);
    }
}

ROUTINE(crawfish_spawn_shove) {
    find_enemy_shot_slot(g);
    uint16_t slot = g->x;
    uint8_t value = 0u;
    uint8_t value_2 = 0u;
    if (!g->z) {
        value = high_byte(g->a);
        value_2 = (uint8_t)g->a;
    } else {
        crawfish_set_up_shot(g);
        set_near8(g, slot + 0x37u, 6u);
        set_near16(g, slot + OBJ_X, ram16(g, WRAM_PLAYER_X));
        uint16_t player_y = ram16(g, WRAM_PLAYER_Y);
        set_near16(g, slot + OBJ_Y, player_y);
        value = high_byte(player_y);
        value_2 = player_y;
    }
    g->a = (value << 8) | value_2;
}

ROUTINE(crawfish_set_up_shot) {
    set_near8(g, g->x, near8(g, g->x) + 1u);
    set_near8(g, g->x + OBJ_TYPE, 0x24u);
    set_near8(g, g->x + OBJ_STATE, 0u);
    set_near8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
    set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
    set_near8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR) | obj8(g, 0x38u));
    set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X));
    set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y));
    set_near16(g, g->x + 0x38u, g->dp);
    g->a = g->dp;
}

ROUTINE(crawfish_check_player_struggle) {
    if ((ram8(g, WRAM_PAD1_PRESSED) | ram8(g, WRAM_PAD1_PRESSED + 1u)) != 0u) {
        add_obj8(g, 0x36u, 1);
    }
    add_obj8(g, 0x3Au, -1);
    if (obj8(g, 0x3Au) == 0u) {
        if ((int8_t)(obj8(g, 0x36u) - 8u) >= 0) {
            g->c = true;
            return;
        }
        set_obj8(g, 0x3Au, 0x1Eu);
        set_obj8(g, 0x36u, 0u);
    }
    g->c = false;
}
