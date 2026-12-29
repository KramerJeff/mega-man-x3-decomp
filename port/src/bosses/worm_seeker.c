#include "helpers.h"

ROUTINE(update_worm_seeker) {
    g->y = (uint8_t)g->y;
    switch (obj8(g, OBJ_STATE)) {
    case 0u: worm_seeker_start(g); break;
    case 2u: worm_seeker_run(g); break;
    case 4u: worm_seeker_defeat(g); break;
    case 6u: worm_seeker_ignore_catch(g); break;
    case 8u: worm_seeker_resume(g); break;
    case 0x0Au: worm_seeker_ignore_stun(g); break;
    default: break;
    }
}

ROUTINE(worm_seeker_start) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: worm_seeker_start_hold_player(g); break;
    case 2u: worm_seeker_start_load(g); break;
    case 4u: worm_seeker_start_head(g); break;
    case 6u: worm_seeker_start_segment(g); break;
    default: break;
    }
}

ROUTINE(worm_seeker_start_hold_player) {
    set_ram8(g, WRAM_MESSAGE_FLAGS + 1u, ram8(g, WRAM_MESSAGE_FLAGS + 1u) | 1u);
    set_obj8(g, OBJ_SUB_STATE, 2u);
    player_enter_door(g);
    set_obj8(g, 0x39u, 0x3Cu);
}

ROUTINE(worm_seeker_start_load) {
    add_obj8(g, 0x39u, -1);
    if (obj8(g, 0x39u) == 0u) {
        set_ram8(g, WRAM_SECTION_DATA, 3u);
        set_obj8(g, OBJ_SUB_STATE, 4u);
        start_load_section_sprites_long(g);
    }
}

ROUTINE(worm_seeker_start_head) {
    if (ram8(g, WRAM_GAME_SUB_STEP + 6u) != 0u) {
        return;
    }
    init_object(g);
    set_ram8(g, 0x1CFFCu, obj8(g, OBJ_HEALTH) >> 1);
    object_face_player(g);
    set_obj8(g, 0x38u, obj8(g, OBJ_ATTR));
    set_ram8(g, WRAM_SCENE_VARS + 4u, obj8(g, OBJ_WEAKNESS));
    set_obj16(g, OBJ_X, ram16(g, WRAM_CAMERA_X) + 0x00E0u);
    set_obj16(g, OBJ_Y, ram16(g, WRAM_CAMERA_Y) + 0x0010u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)WORM_SEEKER_HEAD_BOX);
    set_obj16(g, OBJ_TILE_SET, (uint16_t)WORM_SEEKER_FRAME_TILES);
    set_obj16(g, 0x3Cu, g->dp);
    set_obj16(g, 0x39u, 0u);
    set_obj16(g, 0x34u, 0u);
    set_obj16(g, 0x3Eu, 0u);
    set_ram8(g, 0x1CFFFu, obj8(g, OBJ_Y + 1u));
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
    set_obj8(g, 0x37u, 0u);
    set_ram8(g, 0x1CFFDu, 0u);
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0u);
    set_obj8(g, OBJ_LAYER, 4u);
    set_ram8(g, 0x1CFFEu, 0u);
    set_obj8(g, 0x36u, 0u);
    set_obj8(g, 0x3Bu, 0u);
    g->a = (high_byte(g->dp) << 8) | 2u;
    set_anim(g);
    load_frame_tiles(g);
    player_end_scene_wait(g);
    if (ram8(g, WRAM_BOSS_MUSIC_ON) != 0u) {
        set_obj16(g, 0x34u, 0u);
    }
}

ROUTINE(worm_seeker_start_segment) {
    init_object(g);
    set_obj8(g, OBJ_SUB_STATE, 6u);
    set_obj8(g, OBJ_LAYER, 6u);
    set_obj8(g, OBJ_WEAKNESS, 0x22u);
    set_obj8(g, 0x38u, obj8(g, OBJ_ATTR));
    set_obj16(g, 0x39u, 0u);
    set_obj16(g, OBJ_TILE_SET, (uint16_t)WORM_SEEKER_FRAME_TILES);
    set_obj16(g, OBJ_HITBOX, (uint16_t)WORM_SEEKER_START_SEGMENT_DATA);
    set_obj8(g, 0x36u, 0xE0u);
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0u);
    uint8_t value = 0u;
    if (obj8(g, 0x3Bu) == 1u) {
        value = 0x0Du;
    } else if (obj8(g, 0x3Bu) == 6u) {
        value = 4u;
    } else {
        value = 3u;
    }
    g->a = (high_byte((uint16_t)WORM_SEEKER_START_SEGMENT_DATA) << 8) | value;
    set_anim(g);
    load_frame_tiles(g);
}

ROUTINE(worm_seeker_ignore_catch) {
    set_obj8(g, OBJ_STATE, 2u);
    worm_seeker_run(g);
}

ROUTINE(worm_seeker_resume) {
    set_obj8(g, OBJ_STATE, 2u);
    worm_seeker_run(g);
}

ROUTINE(worm_seeker_ignore_stun) {
    if (obj8(g, OBJ_HEALTH) != 0u) {
        set_obj8(g, OBJ_INVULNERABLE, 0u);
        worm_seeker_run(g);
        return;
    }
    set_ram8(g, WRAM_WEAPON_SWITCH_OFF, 0x7Fu);
    set_ram8(g, WRAM_PAUSE_OFF, 0x7Fu);
    set_obj8(g, OBJ_STATE, 4u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
    set_obj8(g, 0x34u, 0u);
    set_obj8(g, 0x3Bu, 0u);
}

ROUTINE(worm_seeker_unused_return) {
    (void)g;
}

ROUTINE(worm_seeker_run) {
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | obj8(g, 0x38u));
    if (obj8(g, OBJ_PARAM) == 0u) {
        blink_boss_after_hit(g);
        end_if_player_dead(g);
    }
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: worm_seeker_loop(g); break;
    case 2u: worm_seeker_climb(g); break;
    case 4u: worm_seeker_descend(g); break;
    case 6u: worm_seeker_follow(g); break;
    case 8u: worm_seeker_segment_explode(g); break;
    default: break;
    }
    uint8_t index = 0u;
    if (obj8(g, OBJ_ACTIVE) == 0u) {
        index = (uint8_t)g->y;
    } else {
        worm_seeker_draw(g);
        if (obj8(g, OBJ_SUB_STATE) == 8u) {
            index = (uint8_t)g->y;
        } else {
            take_shot_hits(g);
            if (g->n) {
                set_ram8(g, WRAM_WEAPON_SWITCH_OFF, 0x7Fu);
                set_ram8(g, WRAM_PAUSE_OFF, 0x7Fu);
                set_obj8(g, OBJ_STATE, 4u);
                set_obj8(g, OBJ_SUB_STATE, 0u);
                set_obj8(g, OBJ_STEP, 0u);
                set_obj8(g, 0x34u, 0u);
                set_obj8(g, 0x3Bu, 0u);
                return;
            }
            if (!g->z) {
                play_sound_here(g, 0x21u);
                set_obj8(g, 0x37u, 0x60u);
                set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xF1u);
                return;
            }
            hurt_player_on_touch(g);
            index = (uint8_t)g->y;
        }
    }
    g->y = index;
}

ROUTINE(worm_seeker_loop) {
    worm_seeker_move_on_loop(g);
    worm_seeker_turn_head(g);
    if (obj8(g, 0x36u) != 0u) {
        if (obj16(g, 0x34u) == 0x0060u || obj16(g, 0x34u) == 0x0120u) {
            random(g);
            if ((ram8(g, WRAM_RANDOM_SEED + 1u) & 1u) != 0u) {
                set_obj8(g, OBJ_SUB_STATE, 2u);
                random(g);
                if ((ram8(g, WRAM_RANDOM_SEED) & 1u) != 0u) {
                    set_ram8(g, 0x1CFFEu, 4u);
                } else {
                    set_ram8(g, 0x1CFFEu, 0x0Cu);
                }
                set_obj16(g, 0x34u, 0x007Au);
            }
        }
    } else if (obj16(g, 0x34u) == 0u || obj16(g, 0x34u) == 0x00C0u) {
        random(g);
        if ((ram8(g, WRAM_RANDOM_SEED + 1u) & 3u) != 0u) {
            set_obj8(g, OBJ_SUB_STATE, 4u);
            set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0x7Fu);
            set_obj16(g, 0x34u, 3u);
        }
    }
}

ROUTINE(worm_seeker_climb) {
    uint16_t second = g->y;
    worm_seeker_move_on_line(g);
    if (obj16(g, 0x34u) == 6u) {
        if (ram8(g, 0x1CFFEu) != 0x0Cu) {
            set_obj16(g, 0x34u, 0x0061u);
        } else {
            set_obj16(g, 0x34u, 0x0121u);
        }
        set_obj8(g, 0x36u, 0u);
        set_obj8(g, OBJ_SUB_STATE, 0u);
        return;
    }
    uint8_t index = 0u;
    if (obj16(g, 0x34u) != 0x0030u) {
        index = second;
    } else {
        g->y = 0u;
        worm_seeker_spawn_shot(g);
        g->y = 1u;
        worm_seeker_spawn_shot(g);
        index = 1u;
    }
    g->y = index;
}

ROUTINE(worm_seeker_descend) {
    uint16_t second = g->y;
    worm_seeker_move_on_line(g);
    if (obj16(g, 0x34u) == 0x0078u) {
        set_obj16(g, OBJ_Y, ram16(g, WRAM_CAMERA_Y) + 0x00C0u);
        set_obj16(g, 0x34u, 0u);
        set_obj8(g, 0x36u, 0xB0u);
        set_ram8(g, 0x1CFFEu, 0u);
        if (obj8(g, OBJ_X) != 0xE0u) {
            set_obj16(g, 0x34u, 0x00C0u);
            set_ram8(g, 0x1CFFEu, 8u);
        }
        set_obj8(g, OBJ_SUB_STATE, 0u);
        return;
    }
    uint8_t index = 0u;
    if (obj16(g, 0x34u) != 0x0030u) {
        index = second;
    } else {
        g->y = 0u;
        worm_seeker_spawn_shot(g);
        g->y = 1u;
        worm_seeker_spawn_shot(g);
        index = 1u;
    }
    g->y = index;
}

ROUTINE(worm_seeker_defeat) {
    switch (obj8(g, 0x3Bu)) {
    case 0u: worm_seeker_defeat_begin(g); break;
    case 2u: worm_seeker_defeat_explode(g); break;
    case 4u: worm_seeker_defeat_end(g); break;
    default: break;
    }
}

ROUTINE(worm_seeker_defeat_begin) {
    set_ram8(g, WRAM_FIXED_RED, 0u);
    set_ram8(g, WRAM_FIXED_GREEN, 0u);
    set_ram8(g, WRAM_FIXED_BLUE, 0u);
    set_obj8(g, 0x3Bu, 2u);
    set_obj8(g, OBJ_PARAM, 1u);
    set_obj8(g, 0x39u, 0x1Eu);
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | obj8(g, 0x38u));
    draw_on_screen(g);
}

ROUTINE(worm_seeker_defeat_explode) {
    if (obj8(g, 0x39u) != 0u) {
        add_obj8(g, 0x39u, -1);
        draw_on_screen(g);
        return;
    }
    boss_explode(g);
    if ((obj8(g, 0x34u) & 0x80u) == 0u) {
        return;
    }
    set_obj8(g, 0x3Bu, 4u);
    set_a8(g, 1u);
    drop_random_item(g);
    set_a8(g, 0x19u);
    sound_play_song_long(g);
    player_end_scene_wait(g);
    set_obj8(g, OBJ_PARAM, 0u);
    g->x = 0x00A0u;
    g->y = 0x001Cu;
    load_palette_set_at(g);
    set_ram8(g, WRAM_FREEZE_PALETTE_SCRIPTS, 0u);
    g->y = (uint8_t)g->y;
    worm_seeker_defeat_end(g);
}

ROUTINE(worm_seeker_defeat_end) {
    set_ram8(g, WRAM_MESSAGE_FLAGS + 1u, ram8(g, WRAM_MESSAGE_FLAGS + 1u) & 0x7Eu);
    remove_object(g);
}

ROUTINE(worm_seeker_follow) {
    uint16_t second = g->y;
    if (near8(g, obj16(g, 0x3Cu) + OBJ_STATE) == 4u) {
        set_obj8(g, 0x39u, 0x28u);
        set_obj8(g, OBJ_SUB_STATE, 8u);
        g->y = (uint8_t)g->y;
        return;
    }
    worm_seeker_replay_position(g);
    g->y = (uint8_t)second;
    worm_seeker_turn_segment(g);
}

ROUTINE(worm_seeker_segment_explode) {
    uint16_t second = g->y;
    add_obj8(g, 0x39u, -1);
    uint8_t index = 0u;
    if (obj8(g, 0x39u) != 0u) {
        index = (uint8_t)g->y;
    } else {
        add_obj8(g, 0x39u, 1);
        set_ram16(g, 0u, 0u);
        set_ram16(g, 2u, 0u);
        set_ram16(g, 4u, 0x0010u);
        set_ram16(g, 6u, 0x0010u);
        set_ram8(g, 8u, 0x1Fu);
        spawn_random_explosions(g);
        if (near8(g, obj16(g, 0x3Cu) + 0x34u) == 0u) {
            index = second;
        } else {
            remove_object(g);
            index = second;
        }
    }
    g->y = index;
}

ROUTINE(worm_seeker_move_on_loop) {
    uint16_t second = g->y;
    if ((ram8(g, 0x1CFFDu) & 1u) == 0u) {
        add_obj16(g, 0x34u, 1);
        if ((int16_t)(obj16(g, 0x34u) - 0x0180u) >= 0) {
            set_obj16(g, 0x34u, 0u);
        }
    }
    set_ram8(g, 0x1CFFDu, ram8(g, 0x1CFFDu) ^ 1u);
    set_obj8(g, OBJ_Y + 1u, ram8(g, 0x1CFFFu));
    set_obj8(g, OBJ_X, rom8(g, WORM_SEEKER_MOVE_ON_LOOP_DATA + obj16(g, 0x34u)));
    set_obj8(g, OBJ_Y, rom8(g, WORM_SEEKER_MOVE_ON_LOOP_DATA_2 + obj16(g, 0x34u)) + obj8(g, 0x36u));
    if (obj8(g, 0x36u) == 0u && (obj8(g, OBJ_Y) & 0x80u) != 0u) {
        add_obj8(g, OBJ_Y + 1u, -1);
    }
    worm_seeker_record_position(g);
    g->y = (uint8_t)second;
    worm_seeker_fire_on_loop(g);
    worm_seeker_grow_first_segment(g);
}

ROUTINE(worm_seeker_record_position) {
    uint16_t value = obj16(g, 0x39u);
    set_ram8(g, 0x1CD90u + value, obj8(g, OBJ_X));
    set_ram8(g, 0x1CEB0u + value, obj8(g, OBJ_Y));
    add_obj16(g, 0x39u, 1);
    if ((int16_t)(obj16(g, 0x39u) - 0x0120u) >= 0) {
        set_obj16(g, 0x39u, 0u);
    }
    g->y = (uint8_t)g->y;
}

ROUTINE(worm_seeker_move_on_line) {
    uint16_t second = g->y;
    if (obj8(g, 0x36u) != 0u) {
        add_obj16(g, 0x34u, -1);
    } else {
        add_obj16(g, 0x34u, 1);
    }
    set_obj8(g, OBJ_Y, rom8(g, WORM_SEEKER_MOVE_ON_LINE_DATA + obj16(g, 0x34u)));
    worm_seeker_record_position(g);
    g->y = (uint8_t)second;
}

ROUTINE(worm_seeker_replay_position) {
    uint16_t second = g->y;
    uint16_t value_2 = obj16(g, 0x39u);
    if ((int16_t)(value_2 - 0x0120u) >= 0) {
        set_obj16(g, 0x39u, 0u);
    }
    set_obj8(g, OBJ_Y + 1u, ram8(g, 0x1CFFFu));
    set_obj8(g, OBJ_X, ram8(g, 0x1CD90u + obj16(g, 0x39u)));
    set_obj8(g, OBJ_Y, ram8(g, 0x1CEB0u + obj16(g, 0x39u)));
    uint8_t value = 0u;
    if (near8(g, obj16(g, 0x3Cu) + 0x36u) != 0u) {
        value = near8(g, obj16(g, 0x3Cu) + 0x36u);
    } else if (near8(g, obj16(g, 0x3Cu) + OBJ_SUB_STATE) != 0u) {
        value = near8(g, obj16(g, 0x3Cu) + OBJ_SUB_STATE);
    } else if ((obj8(g, OBJ_Y) & 0x80u) == 0u) {
        value = obj8(g, OBJ_Y);
    } else {
        add_obj8(g, OBJ_Y + 1u, -1);
        value = obj8(g, OBJ_Y);
    }
    add_obj16(g, 0x39u, 1);
    g->a = (high_byte(value_2) << 8) | value;
    worm_seeker_grow_next_segment(g);
    g->y = (uint8_t)second;
}

ROUTINE(worm_seeker_grow_next_segment) {
    uint16_t value = 0u;
    if (obj8(g, 0x3Eu) == 0u) {
        value = (high_byte(g->a) << 8) | obj8(g, 0x3Eu);
    } else if ((uint16_t)(obj16(g, 0x39u) - 5u) != 8u) {
        value = obj16(g, 0x39u) - 5u;
    } else if (obj8(g, 0x3Bu) == 5u) {
        value = (high_byte((uint16_t)(obj16(g, 0x39u) - 5u)) << 8) | obj8(g, 0x3Bu);
    } else {
        worm_seeker_spawn_segment(g);
        set_obj16(g, 0x3Eu, 0u);
        value = g->a;
    }
    g->a = value;
}

ROUTINE(worm_seeker_turn_head) {
    uint8_t index = 0u;
    if (obj16(g, 0x34u) != rom16(g, WORM_SEEKER_TURN_HEAD_DATA + (uint8_t)(ram8(g, 0x1CFFEu) << 1))) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0x3Fu);
        set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | rom8(g, WORM_SEEKER_TURN_HEAD_DATA_2 + ((uint8_t)(ram8(g, 0x1CFFEu) << 1) >> 1)));
        g->a = (obj8(g, 0x35u) << 8) | rom8(g, WORM_SEEKER_TURN_HEAD_DATA_3 + ((uint8_t)(ram8(g, 0x1CFFEu) << 1) >> 1));
        set_anim(g);
        load_frame_tiles(g);
        add_ram8(g, 0x1CFFEu, 1);
        if (ram8(g, 0x1CFFEu) != 0x10u) {
            index = (uint8_t)g->y;
        } else {
            set_ram8(g, 0x1CFFEu, 0u);
            index = (uint8_t)g->y;
        }
    }
    g->y = index;
}

ROUTINE(worm_seeker_grow_first_segment) {
    if (obj16(g, 0x3Eu) == 0u && obj16(g, 0x34u) == 8u) {
        worm_seeker_spawn_segment(g);
        add_obj8(g, 0x3Eu, 1);
    }
}

ROUTINE(worm_seeker_spawn_segment) {
    uint16_t second = g->y;
    find_enemy_slot(g);
    uint8_t value = 0u;
    uint8_t value_2 = 0u;
    if (!g->z) {
        value = high_byte(g->a);
        value_2 = (uint8_t)g->a;
    } else {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x27u);
        set_near8(g, g->x + OBJ_SUB_STATE, 6u);
        set_near8(g, g->x + 0x3Bu, obj8(g, 0x3Bu) + 1u);
        set_near8(g, g->x + OBJ_PARAM, 1u);
        set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X));
        set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y));
        set_near16(g, g->x + 0x3Cu, obj16(g, 0x3Cu));
        set_near16(g, g->x + 0x3Eu, g->dp);
        set_near8(g, g->x + OBJ_X, ram8(g, 0x1CD90u));
        set_near8(g, g->x + OBJ_Y, ram8(g, 0x1CEB0u));
        value = high_byte(g->dp);
        value_2 = ram8(g, 0x1CEB0u);
    }
    g->a = (value << 8) | value_2;
    g->y = (uint8_t)second;
}

ROUTINE(worm_seeker_fire_on_loop) {
    uint16_t index = 0u;
    if (obj8(g, 0x36u) != 0u) {
        index = g->y;
    } else if (obj16(g, 0x34u) != 0x0033u && obj16(g, 0x34u) != 0x00EFu) {
        index = g->y;
    } else if (ram8(g, 0x1CFFDu) != 0u) {
        index = (uint8_t)g->y;
    } else {
        g->y = 0u;
        worm_seeker_spawn_shot(g);
        g->y = 1u;
        worm_seeker_spawn_shot(g);
        index = 1u;
    }
    g->y = (uint8_t)index;
}

ROUTINE(worm_seeker_spawn_shot) {
    uint16_t second = g->y;
    find_enemy_shot_slot(g);
    if (g->z) {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x11u);
        set_near8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
        set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
        set_near8(g, g->x + OBJ_PARAM, second);
        set_obj8(g, OBJ_STEP, 0u);
        if ((int8_t)(obj8(g, OBJ_X) - 0x77u) < 0) {
            set_obj8(g, OBJ_STEP, obj8(g, OBJ_STEP) | 1u);
        }
        if ((int8_t)(obj8(g, OBJ_Y) - 0x67u) < 0) {
            set_obj8(g, OBJ_STEP, obj8(g, OBJ_STEP) | 2u);
        }
        set_near8(g, g->x + OBJ_STEP, obj8(g, OBJ_STEP));
        set_obj8(g, OBJ_STEP, 0u);
        set_near8(g, g->x + OBJ_SUB_STATE, 0u);
        set_near8(g, g->x + OBJ_ATTR, obj8(g, 0x38u));
        set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X));
        set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y));
        set_near16(g, g->x + 0x3Eu, g->dp);
    }
    g->y = (uint8_t)second;
}

ROUTINE(worm_seeker_turn_segment) {
    if ((obj8(g, OBJ_X) & 0xF0u) == 0x80u && obj8(g, OBJ_Y) == 0x60u) {
        if (ram8(g, 0x1CFFEu) != 0x0Cu) {
            set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xBFu);
        } else {
            set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | 0x40u);
        }
    }
    uint8_t index = 0u;
    if ((obj8(g, OBJ_X) & 0xF0u) == obj8(g, 0x36u)) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, 0x36u, obj8(g, OBJ_X) & 0xF0u);
        if (obj8(g, OBJ_X) != 0x2Fu) {
            if (obj8(g, OBJ_X) == 0xE0u) {
                set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) ^ 0x40u);
            }
        } else {
            set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) ^ 0x40u);
        }
        uint8_t value = 0u;
        if (obj8(g, 0x3Bu) == 1u) {
            value = rom8(g, WORM_SEEKER_TURN_SEGMENT_DATA_3 + (uint8_t)((obj8(g, OBJ_X) >> 4) - 2u));
        } else if (obj8(g, 0x3Bu) != 5u) {
            value = rom8(g, WORM_SEEKER_TURN_SEGMENT_DATA + (uint8_t)((obj8(g, OBJ_X) >> 4) - 2u));
        } else {
            value = rom8(g, WORM_SEEKER_TURN_SEGMENT_DATA_2 + (uint8_t)((obj8(g, OBJ_X) >> 4) - 2u));
        }
        start_anim(g, value);
        load_frame_tiles(g);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(worm_seeker_draw) {
    uint8_t index = 0u;
    if (obj8(g, OBJ_Y) >= 0x20u && obj8(g, OBJ_Y) < 0xC0u) {
        index = (uint8_t)g->y;
    } else if (ram8(g, WRAM_CAMERA_SHAKE + 1u) != 0u) {
        index = (uint8_t)g->y;
    } else {
        set_a8(g, 0x10u);
        g->x = 1u;
        g->y = 1u;
        start_shake_x_with(g);
        index = 1u;
    }
    if (obj8(g, OBJ_Y) >= 0x18u && obj8(g, OBJ_Y) < 0xC8u) {
        draw_on_screen(g);
    }
    g->y = index;
}
