#include "helpers.h"

ROUTINE(update_hotareeca) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: hotareeca_start(g); break;
    case 2u: hotareeca_run(g); break;
    case 4u: hotareeca_defeat(g); break;
    case 6u: hotareeca_caught(g); break;
    case 8u: hotareeca_resume(g); break;
    case 0x0Au: hotareeca_stunned(g); break;
    default: break;
    }
}

ROUTINE(hotareeca_start) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: hotareeca_start_load(g); break;
    case 2u: hotareeca_start_place(g); break;
    case 4u: hotareeca_start_rise_in(g); break;
    case 6u: hotareeca_start_wait(g); break;
    default: break;
    }
}

ROUTINE(hotareeca_start_load) {
    if (ram8(g, WRAM_SECTION_DATA) != 8u) {
        return;
    }
    set_ram8(g, WRAM_MESSAGE_FLAGS + 1u, ram8(g, WRAM_MESSAGE_FLAGS + 1u) | 1u);
    set_obj8(g, OBJ_SUB_STATE, 2u);
    player_enter_door(g);
    set_ram8(g, 0x1CD91u, ram8(g, WRAM_SECTION_DATA));
    set_ram8(g, WRAM_SECTION_DATA, 0x0Cu);
    set_ram8(g, WRAM_SCENE_VARS + 1u, 0u);
    set_ram8(g, WRAM_SCENE_VARS + 2u, 0u);
    set_ram8(g, WRAM_SCENE_VARS + 3u, 0u);
    set_obj8(g, 0x3Au, 0u);
    set_obj8(g, 0x34u, 0u);
    set_obj8(g, 0x3Bu, 0u);
    start_load_section_sprites_long(g);
}

ROUTINE(hotareeca_start_place) {
    if (ram8(g, WRAM_GAME_SUB_STEP + 6u) != 0u) {
        return;
    }
    init_object(g);
    set_obj16(g, OBJ_X, ram16(g, WRAM_CAMERA_X) + 0x0080u);
    set_obj16(g, OBJ_Y, ram16(g, WRAM_CAMERA_Y) + 0x0100u);
    set_obj16(g, OBJ_Y_SPEED, 0x0200u);
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)HOTAREECA_START_PLACE_DATA);
    set_obj8(g, OBJ_SUB_STATE, 4u);
    set_ram8(g, WRAM_SCENE_VARS + 2u, 4u);
    set_obj8(g, OBJ_STATE, 0u);
    set_obj8(g, OBJ_LAYER, 6u);
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 1u);
    set_obj8(g, 0x38u, 0x39u);
    set_obj8(g, OBJ_ATTR, 0x39u);
    set_ram8(g, WRAM_SCENE_VARS + 4u, obj8(g, OBJ_WEAKNESS));
    hotareeca_spawn_part(g);
    start_anim(g, 0u);
}

ROUTINE(hotareeca_start_rise_in) {
    draw_on_screen(g);
    move_object_y(g);
    if (obj16(g, OBJ_Y) != 0x0570u) {
        return;
    }
    set_obj16(g, OBJ_X_SPEED, 0xFF40u);
    set_obj16(g, OBJ_Y_SPEED, 0x00C0u);
    set_obj8(g, OBJ_SUB_STATE, 6u);
    set_ram8(g, WRAM_SCENE_VARS + 2u, 6u);
    set_obj8(g, 0x39u, 0x1Eu);
    player_end_scene_wait(g);
}

ROUTINE(hotareeca_start_wait) {
    add_obj8(g, 0x39u, -1);
    uint8_t index = 0u;
    if ((obj8(g, 0x39u) & 0x80u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, OBJ_STATE, 2u);
        set_ram8(g, WRAM_SCENE_VARS + 1u, 2u);
        set_obj8(g, OBJ_SUB_STATE, 0u);
        set_ram8(g, WRAM_SCENE_VARS + 2u, 0u);
        set_obj8(g, OBJ_STEP, 0u);
        set_ram8(g, WRAM_SCENE_VARS + 3u, 0u);
        set_obj8(g, 0x3Cu, 0u);
        set_obj8(g, 0x3Bu, 0u);
        set_obj8(g, 0x36u, 0u);
        set_ram8(g, 0x1CD90u, 0u);
        set_ram8(g, 0x1CD92u, 0u);
        set_obj8(g, 0x39u, 0x1Eu);
        set_obj8(g, 0x3Du, 0x7Fu);
        set_obj8(g, OBJ_HITBOX, 0xE0u);
        set_obj8(g, OBJ_HITBOX + 1u, 0xC8u);
        start_anim(g, 2u);
        index = (uint8_t)g->y;
    }
    g->y = index;
    draw_on_screen(g);
}

ROUTINE(hotareeca_caught) {
    if ((obj8(g, 0x33u) & 0x80u) == 0u) {
        add_obj8(g, OBJ_INVULNERABLE, -1);
        if (obj8(g, OBJ_INVULNERABLE) != 0u) {
            hotareeca_run(g);
            return;
        }
    }
    run_gravity_well_catch(g);
}

ROUTINE(hotareeca_resume) {
    set_obj8(g, OBJ_STATE, 2u);
    set_ram8(g, WRAM_SCENE_VARS + 1u, 2u);
    hotareeca_run(g);
}

ROUTINE(hotareeca_stunned) {
    run_enemy_stun(g);
}

ROUTINE(hotareeca_run) {
    draw_on_screen(g);
    uint8_t index = 0u;
    if (obj8(g, 0x3Cu) == 0u) {
        hotareeca_move(g);
        index = (uint8_t)g->y;
    } else {
        hotareeca_bob(g);
        hotareeca_set_swim_anim(g);
        index = (uint8_t)g->y;
    }
    add_obj8(g, 0x3Du, -1);
    switch (obj8(g, OBJ_STEP)) {
    case 0u: hotareeca_wait_for_shots(g); break;
    case 2u: hotareeca_fire(g); break;
    default: break;
    }
    g->y = index;
    take_shot_hits(g);
    if (g->n) {
        hotareeca_set_hurt_anim(g);
        set_obj8(g, OBJ_STATE, 4u);
        set_ram8(g, WRAM_SCENE_VARS + 1u, 4u);
        set_obj8(g, OBJ_SUB_STATE, 0u);
        set_ram8(g, WRAM_SCENE_VARS + 2u, 0u);
        set_obj8(g, OBJ_STEP, 0u);
        set_ram8(g, WRAM_SCENE_VARS + 3u, 0u);
        return;
    }
    if (!g->z) {
        add_obj8(g, 0x36u, 1);
    }
    uint8_t index_2 = 0u;
    if (obj8(g, 0x36u) == 0u) {
        index_2 = (uint8_t)g->y;
    } else {
        hotareeca_flinch(g);
        index_2 = (uint8_t)g->y;
    }
    g->y = index_2;
    step_anim(g);
    hurt_player_on_touch(g);
}

ROUTINE(hotareeca_move) {
    uint16_t second = g->y;
    move_object(g);
    g->y = (uint8_t)second;
    collide_terrain(g);
    uint8_t index_2 = 0u;
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 3u) == 0u) {
        uint8_t index = 0u;
        if ((obj8(g, 0x3Du) & 0x80u) == 0u) {
            index = ram8(g, 0x1CD92u) << 2;
        } else {
            set_obj8(g, OBJ_X_SPEED, 0u);
            set_obj8(g, OBJ_X_SPEED + 1u, 0u);
            set_obj8(g, OBJ_Y_SPEED, 0u);
            set_obj8(g, OBJ_Y_SPEED + 1u, 0u);
            set_obj8(g, 0x3Du, 0x3Cu);
            set_obj8(g, OBJ_SUB_STATE, 8u);
            index = ram8(g, 0x1CD92u);
        }
        g->y = index;
        switch (obj8(g, OBJ_SUB_STATE)) {
        case 0u: hotareeca_swim_rise_slow(g); break;
        case 2u: hotareeca_swim_sink(g); break;
        case 4u: hotareeca_swim_sink_slow(g); break;
        case 6u: hotareeca_swim_rise(g); break;
        case 8u: hotareeca_pause(g); break;
        case 0x0Au: hotareeca_change_height(g); break;
        case 0x0Cu: hotareeca_swim_again(g); break;
        default: break;
        }
        index_2 = (uint8_t)g->y;
    } else {
        set_obj16(g, OBJ_X_SPEED, 0u - obj16(g, OBJ_X_SPEED));
        add_obj8(g, 0x3Cu, 1);
        index_2 = (uint8_t)g->y;
    }
    g->y = index_2;
}

ROUTINE(hotareeca_swim_rise_slow) {
    if (((uint8_t)(rom8(g, HOTAREECA_SWIM_RISE_SLOW_DATA + g->y) - obj8(g, OBJ_Y)) & 0x80u) != 0u) {
        if ((int16_t)(obj16(g, OBJ_Y_SPEED) - 0x0040u) >= 0) {
            add_obj16(g, OBJ_Y_SPEED, -16);
        }
        return;
    }
    set_obj8(g, OBJ_SUB_STATE, 2u);
    set_obj16(g, OBJ_Y_SPEED, 0u - obj16(g, OBJ_Y_SPEED));
}

ROUTINE(hotareeca_swim_sink) {
    if (((uint8_t)(rom8(g, HOTAREECA_SWIM_SINK_DATA + g->y) - obj8(g, OBJ_Y)) & 0x80u) != 0u) {
        set_obj8(g, OBJ_SUB_STATE, 4u);
        return;
    }
    if ((int16_t)(obj16(g, OBJ_Y_SPEED) - 0xFF40u) >= 0) {
        add_obj16(g, OBJ_Y_SPEED, -16);
    }
}

ROUTINE(hotareeca_swim_sink_slow) {
    if (((uint8_t)(rom8(g, HOTAREECA_SWIM_SINK_SLOW_DATA + g->y) - obj8(g, OBJ_Y)) & 0x80u) == 0u) {
        if ((int16_t)(obj16(g, OBJ_Y_SPEED) - 0xFFC0u) < 0) {
            set_obj16(g, OBJ_Y_SPEED, obj16(g, OBJ_Y_SPEED) - 0xFFF0u);
        }
        return;
    }
    set_obj8(g, OBJ_SUB_STATE, 6u);
    set_obj16(g, OBJ_Y_SPEED, 0u - obj16(g, OBJ_Y_SPEED));
}

ROUTINE(hotareeca_swim_rise) {
    if (((uint8_t)(rom8(g, HOTAREECA_SWIM_RISE_DATA + g->y) - obj8(g, OBJ_Y)) & 0x80u) == 0u) {
        set_obj8(g, OBJ_SUB_STATE, 0u);
        return;
    }
    if ((int16_t)(obj16(g, OBJ_Y_SPEED) - 0x00C0u) < 0) {
        add_obj16(g, OBJ_Y_SPEED, 16);
    }
}

ROUTINE(hotareeca_pause) {
    hotareeca_bob(g);
    uint8_t index = 0u;
    if ((obj8(g, 0x3Du) & 0x80u) == 0u && obj8(g, 0x3Du) != 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, 0x3Du, 0x7Fu);
        set_obj8(g, OBJ_SUB_STATE, 0x0Au);
        set_obj16(g, OBJ_Y_SPEED, rom16(g, HOTAREECA_PAUSE_DATA + (uint8_t)(ram8(g, 0x1CD92u) << 1)));
        index = ram8(g, 0x1CD92u) << 1;
    }
    g->y = index;
}

ROUTINE(hotareeca_change_height) {
    if (ram8(g, 0x1CD92u) != 0u) {
        if ((int8_t)(obj8(g, OBJ_Y) - 0x70u) >= 0) {
            return;
        }
    } else if ((int8_t)(obj8(g, OBJ_Y) - 0x80u) < 0) {
        return;
    }
    set_obj8(g, OBJ_Y_SPEED, 0u);
    set_obj8(g, OBJ_Y_SPEED + 1u, 0u);
    set_obj8(g, 0x3Du, 1u);
    set_obj8(g, OBJ_SUB_STATE, 0x0Cu);
}

ROUTINE(hotareeca_swim_again) {
    uint8_t index = 0u;
    if ((obj8(g, 0x3Du) & 0x80u) == 0u && obj8(g, 0x3Du) != 0u) {
        index = (uint8_t)g->y;
    } else {
        set_ram8(g, 0x1CD92u, ram8(g, 0x1CD92u) ^ 1u);
        set_obj8(g, 0x3Du, 0x7Fu);
        set_obj8(g, OBJ_SUB_STATE, 0u);
        direction_to_player(g);
        uint16_t value = 0u;
        if ((int8_t)((uint8_t)g->a - 0x10u) >= 0) {
            value = 0xFF40u;
        } else {
            value = 0x00C0u;
        }
        set_obj16(g, OBJ_X_SPEED, value);
        set_obj16(g, OBJ_Y_SPEED, 0x00C0u);
        add_obj8(g, 0x3Cu, 1);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(hotareeca_wait_for_shots) {
    if (ram8(g, 0x1CD90u) == 0u) {
        add_obj8(g, 0x39u, -1);
        if (obj8(g, 0x39u) == 0u) {
            set_obj8(g, 0x39u, 0x1Eu);
            set_obj8(g, 0x35u, 0u);
            set_obj8(g, OBJ_PARAM, obj8(g, OBJ_PARAM) ^ 1u);
            set_obj8(g, OBJ_STEP, 2u);
            set_ram8(g, WRAM_SCENE_VARS + 3u, 2u);
        }
    }
}

ROUTINE(hotareeca_fire) {
    uint16_t second = g->y;
    if (rom8(g, HOTAREECA_FIRE_DATA + obj8(g, OBJ_PARAM)) == obj8(g, 0x35u)) {
        set_obj8(g, OBJ_STEP, 0u);
        set_ram8(g, WRAM_SCENE_VARS + 3u, 0u);
        set_obj8(g, 0x39u, 0x1Eu);
        g->y = (uint8_t)g->y;
        return;
    }
    add_obj8(g, 0x39u, -1);
    if (obj8(g, 0x39u) == 0u) {
        hotareeca_spawn_shot(g);
        set_obj8(g, 0x39u, 0x1Eu);
    }
    g->y = (uint8_t)second;
}

ROUTINE(hotareeca_defeat) {
    switch (obj8(g, 0x3Au)) {
    case 0u: hotareeca_defeat_begin(g); break;
    case 2u: hotareeca_defeat_explode(g); break;
    case 4u: hotareeca_defeat_end(g); break;
    default: break;
    }
}

ROUTINE(hotareeca_defeat_begin) {
    set_obj8(g, 0x3Eu, 0u);
    set_obj8(g, 0x3Fu, 0u);
    set_obj8(g, OBJ_PARAM, 1u);
    boss_death_begin(g);
    set_obj8(g, 0x39u, 0x1Eu);
}

ROUTINE(hotareeca_defeat_explode) {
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

ROUTINE(hotareeca_defeat_end) {
    set_a8(g, rom8(g, STAGE_LOAD_DATA + ram8(g, WRAM_STAGE)));
    g->x = ram8(g, WRAM_STAGE);
    sound_play_song_long(g);
    set_obj8(g, OBJ_PARAM, 0u);
    g->x = 0x00A0u;
    g->y = 0x001Cu;
    load_palette_set_at(g);
    uint16_t second = g->y;
    set_ram8(g, WRAM_MESSAGE_FLAGS + 1u, ram8(g, WRAM_MESSAGE_FLAGS + 1u) & 0x7Eu);
    set_ram8(g, WRAM_FREEZE_PALETTE_SCRIPTS, 0u);
    set_a8(g, 1u);
    drop_random_item(g);
    player_end_scene_wait(g);
    g->y = (uint8_t)second;
    remove_object(g);
}

ROUTINE(hotareeca_set_swim_anim) {
    uint8_t index = 0u;
    if (obj8(g, OBJ_FRAME_FLAGS) != 1u) {
        index = (uint8_t)g->y;
    } else {
        uint8_t value = 0u;
        if ((obj16(g, OBJ_X_SPEED) & 0x8000u) != 0u) {
            value = 2u;
        } else {
            value = 1u;
        }
        g->a = (obj8(g, OBJ_X_SPEED + 1u) << 8) | value;
        set_anim(g);
        set_obj8(g, 0x3Cu, 0u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(hotareeca_bob) {
    set_obj8(g, OBJ_Y, rom8(g, HOTAREECA_BOB_DATA + (obj8(g, 0x3Du) & 0x1Fu)) + obj8(g, OBJ_Y));
    g->y = obj8(g, 0x3Du) & 0x1Fu;
}

ROUTINE(hotareeca_set_hurt_anim) {
    direction_to_player(g);
    uint8_t value = 0u;
    if ((int8_t)((uint8_t)g->a - 0x10u) >= 0) {
        value = 6u;
    } else {
        value = 5u;
    }
    start_anim(g, value);
}

ROUTINE(hotareeca_flinch) {
    uint8_t index = 0u;
    if (obj8(g, 0x3Bu) != 0u) {
        set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | obj8(g, 0x38u));
        add_obj8(g, 0x3Bu, -1);
        if ((obj8(g, 0x3Bu) & 0x80u) == 0u && obj8(g, 0x3Bu) != 0u) {
            index = (uint8_t)g->y;
        } else {
            set_obj8(g, 0x36u, 0u);
            set_obj8(g, OBJ_HITBOX, 0xE0u);
            set_obj8(g, OBJ_HITBOX + 1u, 0xC8u);
            set_obj8(g, 0x3Bu, 0u);
            uint8_t value = 0u;
            if ((obj16(g, OBJ_X_SPEED) & 0x8000u) != 0u) {
                value = rom8(g, HOTAREECA_FLINCH_DATA_2 + (obj8(g, OBJ_SUB_STATE) >> 1));
            } else {
                value = rom8(g, HOTAREECA_FLINCH_DATA + (obj8(g, OBJ_SUB_STATE) >> 1));
            }
            g->a = (obj8(g, OBJ_X_SPEED + 1u) << 8) | value;
            set_anim(g);
            index = (uint8_t)g->y;
        }
    } else {
        hotareeca_set_hurt_anim(g);
        set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xF1u);
        set_obj8(g, 0x3Bu, 0x0Au);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(hotareeca_spawn_shot) {
    uint16_t second = g->y;
    find_enemy_shot_slot(g);
    if (g->z) {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x30u);
        set_near8(g, g->x + 0x37u, obj8(g, 0x35u));
        add_obj8(g, 0x35u, 1);
        set_near8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
        set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
        set_near8(g, g->x + OBJ_PARAM, obj8(g, OBJ_PARAM) << 1);
        set_near8(g, g->x + OBJ_ATTR, obj8(g, 0x38u) + 2u);
        set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X));
        set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y));
    }
    g->y = (uint8_t)second;
}

ROUTINE(hotareeca_spawn_part) {
    find_effect_slot(g);
    uint8_t value = 0u;
    uint8_t value_2 = 0u;
    if (!g->z) {
        value = high_byte(g->a);
        value_2 = (uint8_t)g->a;
    } else {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x1Eu);
        set_near8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
        set_near8(g, g->x + OBJ_ATTR, obj8(g, 0x38u) + 2u);
        set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
        set_near8(g, g->x + OBJ_LAYER, 6u);
        set_near8(g, g->x + OBJ_Y_ACCEL, 7u);
        set_near16(g, g->x + OBJ_X_SPEED + 1u, g->dp);
        set_obj16(g, 0x3Eu, g->x);
        value = high_byte(g->dp);
        value_2 = 0u;
    }
    g->a = (value << 8) | value_2;
}
