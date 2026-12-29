#include "helpers.h"

ROUTINE(update_maoh) {
    g->y = (uint8_t)g->y;
    switch (obj8(g, OBJ_STATE)) {
    case 0u: maoh_start(g); break;
    case 2u: maoh_run(g); break;
    case 4u: maoh_defeat(g); break;
    default: break;
    }
}

ROUTINE(maoh_start) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: maoh_start_wait_section(g); break;
    case 2u: maoh_start_place(g); break;
    default: break;
    }
}

ROUTINE(maoh_start_wait_section) {
    uint16_t second = g->y;
    uint8_t index_2 = 0u;
    if (ram8(g, WRAM_SECTION_DATA) != 6u) {
        index_2 = (uint8_t)g->y;
    } else {
        if (ram8(g, WRAM_OPENING_DONE) != 0u) {
            add_ram8(g, WRAM_STAGE_END, 1);
            remove_object(g);
            return;
        }
        player_enter_door(g);
        uint8_t index = 0u;
        if (ram8(g, WRAM_BOSS_MUSIC_ON) == 0u) {
            index = second;
        } else {
            set_a8(g, 0x27u);
            sound_play_song_long(g);
            index = (uint8_t)g->y;
        }
        set_obj8(g, OBJ_SUB_STATE, 2u);
        index_2 = index;
    }
    g->y = index_2;
}

ROUTINE(maoh_start_place) {
    init_object(g);
    set_ram8(g, WRAM_SCENE_VARS + 4u, obj8(g, OBJ_WEAKNESS));
    set_obj8(g, OBJ_ATTR, 0x29u);
    set_obj8(g, 0x38u, 0x29u);
    set_obj8(g, OBJ_LAYER, 6u);
    set_obj8(g, OBJ_TILE_BASE, 0u);
    set_obj8(g, 0x39u, 0u);
    set_obj8(g, OBJ_HEALTH, 0u);
    set_obj8(g, 0x37u, 0u);
    set_ram8(g, WRAM_SCENE_VARS + 3u, 0u);
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj16(g, OBJ_X, 0x1B00u);
    set_obj16(g, 0x3Cu, 0x1B00u);
    set_obj16(g, OBJ_Y, 0x01D8u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)MAOH_START_PLACE_DATA);
    g->a = 0x1B00u;
    force_walk_to_x(g);
    set_obj8(g, 0x39u, 1u);
    maoh_spawn_fists(g);
    set_obj8(g, 0x39u, 2u);
    maoh_spawn_arm_links(g);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, 0x3Bu, 0u);
    start_anim(g, 2u);
}

ROUTINE(maoh_run) {
    set_obj16(g, OBJ_X, obj16(g, 0x3Cu));
    set_ram16(g, WRAM_CAMERA_LAST_X, ram16(g, WRAM_CAMERA_X));
    set_ram16(g, 0x1CDA2u, ram16(g, WRAM_CAMERA_X) & 0x01FFu);
    set_ram16(g, 0x1CDA4u, ram8(g, WRAM_BACK_LAYER_X));
    g->a = ram8(g, WRAM_BACK_LAYER_X);
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: maoh_intro_wait_for_player(g); break;
    case 2u: maoh_intro_rise(g); break;
    case 4u: maoh_intro_fill_health(g); break;
    case 6u: maoh_choose(g); break;
    case 8u:
    case 0x0Au: maoh_wait_for_fist(g); break;
    case 0x0Cu: maoh_bob(g); break;
    case 0x0Eu:
    case 0x10u: maoh_do_nothing(g); break;
    case 0x12u: maoh_fist_run(g); break;
    case 0x14u: maoh_arm_link_run(g); break;
    default: break;
    }
    set_obj16(g, 0x3Cu, obj16(g, OBJ_X));
    set_obj16(g, OBJ_X, (obj16(g, OBJ_X) + ram16(g, 0x1CDA2u)) - ram16(g, 0x1CDA4u));
    uint8_t index_2 = 0u;
    if (obj8(g, 0x3Bu) != 0u) {
        index_2 = (uint8_t)g->y;
    } else {
        draw_on_screen(g);
        step_anim(g);
        if ((int8_t)(obj8(g, OBJ_SUB_STATE) - 8u) < 0) {
            index_2 = (uint8_t)g->y;
        } else if ((int8_t)(obj8(g, OBJ_SUB_STATE) - 0x10u) >= 0) {
            uint8_t index = 0u;
            if ((int8_t)(obj8(g, OBJ_STEP) - 4u) < 0) {
                index = (uint8_t)g->y;
            } else if (obj8(g, OBJ_SUB_STATE) == 0x14u) {
                index = (uint8_t)g->y;
            } else {
                hurt_player_on_touch(g);
                take_shot_hits(g);
                index = (uint8_t)g->y;
            }
            set_obj8(g, OBJ_ATTR, near8(g, obj16(g, 0x3Eu) + OBJ_ATTR));
            index_2 = index;
        } else {
            set_ram8(g, WRAM_CAMERA_TARGET_MIN_X, 0x80u);
            blink_boss_after_hit(g);
            take_shot_hits(g);
            if (g->z) {
                index_2 = (uint8_t)g->y;
            } else {
                if (g->n) {
                    set_obj8(g, OBJ_STATE, 4u);
                    set_obj8(g, OBJ_SUB_STATE, 0u);
                    set_obj8(g, OBJ_STEP, 0u);
                    set_obj8(g, 0x3Bu, 0u);
                    set_obj8(g, 0x34u, 0u);
                    return;
                }
                set_obj8(g, 0x37u, 0x3Cu);
                set_obj8(g, OBJ_WEAKNESS, 1u);
                index_2 = (uint8_t)g->y;
            }
        }
    }
    g->y = index_2;
}

ROUTINE(maoh_intro_wait_for_player) {
    uint8_t index = 0u;
    if ((int16_t)(ram16(g, WRAM_PLAYER_X) - 0x1AFEu) < 0) {
        index = (uint8_t)g->y;
    } else if (ram8(g, 0x1CDA0u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        set_ram16(g, WRAM_BOSS_OBJECT, g->dp);
        set_obj8(g, OBJ_SUB_STATE, 2u);
        set_a8(g, 0x80u);
        g->x = 2u;
        g->y = 1u;
        start_shake_y_with(g);
        index = 1u;
    }
    g->y = index;
}

ROUTINE(maoh_intro_rise) {
    if ((ram8(g, WRAM_FRAME_COUNTER) & 0x1Fu) == 0u) {
        play_sound_centred(g, 0x48u);
    }
    if ((int16_t)(obj16(g, OBJ_Y) - 0x013Cu) >= 0) {
        add_obj16(g, OBJ_Y, -1);
        add_ram16(g, WRAM_BACK_LAYER_OFFSET_Y, 1);
        return;
    }
    set_obj8(g, 0x39u, 2u);
    set_obj8(g, OBJ_SUB_STATE, 4u);
    g->a = (obj8(g, OBJ_Y + 1u) << 8) | 3u;
    set_anim(g);
}

ROUTINE(maoh_intro_fill_health) {
    add_obj8(g, 0x39u, -1);
    uint8_t index = 0u;
    if (obj8(g, 0x39u) != 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, 0x39u, 2u);
        if (obj8(g, OBJ_HEALTH) != 0x20u) {
            add_obj8(g, OBJ_HEALTH, 1);
            play_sound_centred(g, 0x15u);
            return;
        }
        set_a8(g, 0x1Au);
        sound_play_song_long(g);
        start_anim(g, 0u);
        set_obj8(g, OBJ_SUB_STATE, 6u);
        set_obj8(g, OBJ_WEAKNESS, ram8(g, WRAM_SCENE_VARS + 4u));
        set_a8(g, ram8(g, WRAM_SCENE_VARS + 4u));
        player_end_scene(g);
        start_anim(g, 4u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(maoh_choose) {
    random(g);
    if (((uint8_t)g->a & 1u) == 0u && ram8(g, WRAM_SCENE_VARS + 3u) != 2u) {
        add_ram8(g, WRAM_SCENE_VARS + 3u, 1);
        set_obj8(g, 0x39u, 0x60u);
        set_obj8(g, OBJ_Y_SPEED, 0u);
        set_obj8(g, OBJ_Y_SPEED + 1u, 0u);
        set_obj8(g, OBJ_Y_ACCEL, 0x10u);
        set_obj8(g, OBJ_SUB_STATE, 0x0Cu);
        return;
    }
    set_ram8(g, WRAM_SCENE_VARS + 3u, 0u);
    random(g);
    if (((uint8_t)g->a & 1u) != 0u) {
        set_obj16(g, OBJ_X_SPEED, 0u);
        set_obj16(g, OBJ_Y_SPEED, 0x0400u);
        set_obj8(g, OBJ_SUB_STATE, 8u);
        random(g);
        set_obj8(g, OBJ_PARAM, ((uint8_t)g->a & 1u) | 0x80u);
        set_obj8(g, OBJ_STEP, 0u);
        return;
    }
    set_obj8(g, OBJ_SUB_STATE, 0x0Au);
    maoh_pick_fist_near_player(g);
    set_ram16(g, 0u, ((obj16(g, OBJ_X) - rom16(g, MAOH_CHOOSE_DATA + (uint8_t)((obj8(g, OBJ_PARAM) & 1u) << 1))) + ram16(g, 0x1CDA2u)) - ram16(g, 0x1CDA4u));
    set_ram16(g, 2u, obj16(g, OBJ_Y));
    set_ram16(g, 4u, ram16(g, WRAM_PLAYER_X));
    set_ram16(g, 6u, ram16(g, WRAM_PLAYER_Y));
    direction_between(g);
    set_obj16(g, OBJ_X_SPEED, rom16(g, DIRECTION_X_SPEEDS + (uint8_t)((uint8_t)g->a << 2)) << 1);
    uint16_t value_3 = rom16(g, DIRECTION_Y_SPEEDS + (uint8_t)((uint8_t)g->a << 2)) << 1;
    uint16_t value = 0u;
    if ((rom16(g, DIRECTION_Y_SPEEDS + (uint8_t)((uint8_t)g->a << 2)) & 0x4000u) == 0u) {
        value = value_3;
    } else {
        uint16_t value_2 = 0u - value_3;
        value = value_2;
    }
    set_obj16(g, OBJ_Y_SPEED, value);
}

ROUTINE(maoh_pick_fist_near_player) {
    uint8_t value = 0u;
    if ((int16_t)(ram16(g, WRAM_PLAYER_X) - 0x1B80u) >= 0) {
        value = 0u;
    } else {
        value = 1u;
    }
    set_obj8(g, OBJ_PARAM, value | 0x80u);
}

ROUTINE(maoh_unused_return) {
    (void)g;
}

ROUTINE(maoh_wait_for_fist) {
    if (obj8(g, OBJ_PARAM) == 0u) {
        set_obj8(g, OBJ_SUB_STATE, 6u);
    }
}

ROUTINE(maoh_bob) {
    uint16_t value = 0u;
    if ((obj16(g, OBJ_Y_SPEED) & 0x8000u) == 0u) {
        value = obj16(g, OBJ_Y_SPEED);
    } else {
        value = 0u - obj16(g, OBJ_Y_SPEED);
    }
    if (value >= 0x0100u) {
        set_obj16(g, OBJ_Y_ACCEL, obj16(g, OBJ_Y_ACCEL) ^ 0x00E0u);
    }
    uint16_t value_2 = 0u;
    if ((obj8(g, OBJ_Y_ACCEL) & 0x80u) == 0u) {
        value_2 = obj8(g, OBJ_Y_ACCEL);
    } else {
        value_2 = obj8(g, OBJ_Y_ACCEL) | 0xFF00u;
    }
    set_obj16(g, OBJ_Y_SPEED, value_2 + obj16(g, OBJ_Y_SPEED));
    move_object_y(g);
    set_ram8(g, WRAM_BACK_LAYER_OFFSET_Y, (obj8(g, OBJ_LAST_Y) - obj8(g, OBJ_Y)) + ram8(g, WRAM_BACK_LAYER_OFFSET_Y));
    if (obj8(g, 0x39u) != 0u) {
        add_obj8(g, 0x39u, -1);
        return;
    }
    if (0x3Bu == obj8(g, OBJ_Y)) {
        set_obj8(g, OBJ_Y, 0x3Bu);
        set_ram8(g, WRAM_BACK_LAYER_OFFSET_Y, 0x8Du);
        set_obj8(g, OBJ_SUB_STATE, 6u);
    }
}

ROUTINE(maoh_do_nothing) {
    (void)g;
}

ROUTINE(maoh_defeat) {
    set_ram8(g, WRAM_CAMERA_TARGET_MIN_X, 0x80u);
    switch (obj8(g, 0x3Bu)) {
    case 0u: maoh_defeat_begin(g); break;
    case 2u: maoh_defeat_explode(g); break;
    case 4u: maoh_defeat_end(g); break;
    case 6u: maoh_part_defeat_wait(g); break;
    case 8u: maoh_part_defeat_fall(g); break;
    case 0x0Au: maoh_part_defeat_remove(g); break;
    default: break;
    }
}

ROUTINE(maoh_defeat_begin) {
    set_ram8(g, WRAM_FIXED_RED, 0u);
    set_ram8(g, WRAM_FIXED_GREEN, 0u);
    set_ram8(g, WRAM_FIXED_BLUE, 0u);
    set_obj8(g, OBJ_PARAM, 0u);
    set_obj8(g, 0x3Bu, 2u);
    set_ram8(g, WRAM_BOSS_OBJECT, 0u);
    set_ram8(g, WRAM_BOSS_OBJECT + 1u, 0u);
    draw_on_screen(g);
}

ROUTINE(maoh_defeat_explode) {
    boss_explode(g);
    if ((obj8(g, 0x34u) & 0x80u) == 0u) {
        return;
    }
    set_obj8(g, 0x3Bu, 4u);
    set_obj8(g, 0x39u, 0xFAu);
}

ROUTINE(maoh_defeat_unused_return) {
    (void)g;
}

ROUTINE(maoh_defeat_end) {
    add_obj8(g, 0x39u, -1);
    if (obj8(g, 0x39u) != 0u) {
        return;
    }
    set_ram8(g, WRAM_OPENING_DONE, 1u);
    add_ram8(g, WRAM_VEHICLE_ACTIVE, -1);
    set_ram8(g, WRAM_VEHICLE_TYPE, 1u);
    set_ram8(g, WRAM_VEHICLE_STATE, 6u);
    set_ram8(g, WRAM_VEHICLE_SUB_STATE, 0u);
    remove_object(g);
}

ROUTINE(maoh_part_defeat_wait) {
    uint16_t second = g->y;
    if (near8(g, obj16(g, 0x3Eu) + 0x34u) == 0u) {
        if (obj8(g, OBJ_SUB_STATE) == 0x14u && obj8(g, OBJ_STEP) == 2u) {
            g->y = (uint8_t)g->y;
            return;
        }
        draw_on_screen(g);
        g->y = (uint8_t)second;
        return;
    }
    set_obj16(g, OBJ_Y_SPEED, 0xFB00u);
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_Y, ram16(g, WRAM_CAMERA_Y) - 0x0030u);
    random(g);
    set_obj16(g, OBJ_X, ((((uint8_t)g->a & 0x3Fu) << 1) + ram16(g, WRAM_CAMERA_X)) + 0x0040u);
    set_obj8(g, 0x3Bu, 8u);
    set_obj8(g, 0x39u, 0u);
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | obj8(g, 0x38u));
    set_obj8(g, 0x3Au, rom8(g, MAOH_PART_DEFEAT_WAIT_DATA + (uint8_t)((obj8(g, OBJ_PARAM) & 0x0Fu) << 1)));
    g->a = (high_byte(obj16(g, OBJ_X)) << 8) | rom8(g, MAOH_PART_DEFEAT_WAIT_DATA_2 + (uint8_t)((obj8(g, OBJ_PARAM) & 0x0Fu) << 1));
    set_anim(g);
}

ROUTINE(maoh_part_defeat_fall) {
    uint16_t second = g->y;
    if (obj8(g, 0x3Au) != 0u) {
        add_obj8(g, 0x3Au, -1);
        return;
    }
    move_object(g);
    add_obj8(g, 0x39u, -1);
    uint8_t index = 0u;
    if ((obj8(g, 0x39u) & 1u) == 0u) {
        index = second;
    } else {
        draw_on_screen(g);
        step_anim(g);
        if ((uint16_t)(ram16(g, WRAM_CAMERA_Y) + 0x0100u) >= obj16(g, OBJ_Y)) {
            index = (uint8_t)g->y;
        } else {
            add_obj8(g, 0x3Bu, 1);
            add_obj8(g, 0x3Bu, 1);
            index = (uint8_t)g->y;
        }
    }
    g->y = index;
}

ROUTINE(maoh_part_defeat_remove) {
    remove_object(g);
}

ROUTINE(maoh_fist_run) {
    if (near8(g, obj16(g, 0x3Eu) + OBJ_STATE) == 4u) {
        set_obj8(g, OBJ_STATE, near8(g, obj16(g, 0x3Eu) + OBJ_STATE));
        set_obj8(g, 0x3Bu, 6u);
        return;
    }
    g->y = (uint8_t)g->y;
    switch (obj8(g, OBJ_STEP)) {
    case 0u: maoh_fist_start(g); break;
    case 2u: maoh_part_wait_for_order(g); break;
    case 4u: maoh_fist_fly(g); break;
    case 6u: maoh_fist_rest(g); break;
    case 8u: maoh_fist_return(g); break;
    default: break;
    }
    set_obj8(g, 0x3Bu, 0u);
}

ROUTINE(maoh_fist_start) {
    init_object(g);
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj8(g, OBJ_DAMAGE, 1u);
    set_obj8(g, OBJ_WEAKNESS, 0x0Du);
    set_obj8(g, 0x39u, 0u);
    set_obj8(g, OBJ_TILE_BASE, 0u);
    set_obj8(g, OBJ_ATTR, (((((((obj8(g, OBJ_PARAM) & 1u) >> 1) | ((g->c ? 1u : 0u) << 7)) >> 1) | ((((obj8(g, OBJ_PARAM) & 1u) != 0u) ? 1u : 0u) << 7)) >> 1) | (((((((obj8(g, OBJ_PARAM) & 1u) >> 1) | ((g->c ? 1u : 0u) << 7)) & 1u) != 0u) ? 1u : 0u) << 7)) | 0x29u);
    set_obj8(g, 0x38u, obj8(g, OBJ_ATTR));
    start_anim(g, 0u);
    set_obj8(g, OBJ_STEP, 2u);
    maoh_part_wait_for_order(g);
}

ROUTINE(maoh_part_wait_for_order) {
    set_obj8(g, 0x3Bu, 0u);
    if (near8(g, obj16(g, 0x3Eu) + OBJ_PARAM) != 0u) {
        if (((near8(g, obj16(g, 0x3Eu) + OBJ_PARAM) ^ obj8(g, OBJ_PARAM)) & 1u) != 0u) {
            set_obj8(g, OBJ_STEP, 4u);
            uint16_t body = obj16(g, 0x3Eu);
            uint16_t body_speed = near16(g, body + OBJ_X_SPEED);
            bool leftward = (body_speed & 0x8000u) != 0u;
            set_ram16(g, 0u, leftward ? 0u - body_speed : body_speed);
            maoh_part_scale_speed(g);
            set_obj16(g, OBJ_X_SPEED, leftward ? 0u - ram16(g, 0u) : ram16(g, 0u));
            set_ram16(g, 0u, near16(g, body + OBJ_Y_SPEED));
            maoh_part_scale_speed(g);
            set_obj16(g, OBJ_Y_SPEED, 0u - ram16(g, 0u));
        } else {
            set_obj8(g, 0x3Bu, 1u);
        }
    } else {
        set_obj8(g, 0x3Bu, 1u);
    }
    uint16_t value = (obj8(g, OBJ_PARAM) & 1u) << 1;
    set_obj16(g, OBJ_X, rom16(g, MAOH_CHOOSE_DATA + value) + 0x1B00u);
    set_obj16(g, 0x3Cu, obj16(g, OBJ_X));
    set_obj16(g, OBJ_Y, near16(g, obj16(g, 0x3Eu) + OBJ_Y));
    g->y = (uint8_t)value;
}

ROUTINE(maoh_fist_fly) {
    uint16_t y = 0u;
    uint16_t second = g->y;
    add_obj8(g, 0x39u, 1);
    move_object(g);
    set_ram16(g, 0x1CDA6u, obj16(g, OBJ_X));
    set_obj16(g, OBJ_X, (obj16(g, OBJ_X) + ram16(g, 0x1CDA2u)) - ram16(g, 0x1CDA4u));
    uint8_t index = 0u;
    uint8_t index_2 = 0u;
    if ((int16_t)(obj16(g, OBJ_X) - 0x1C00u) >= 0) {
        index = second;
    } else {
        y = obj16(g, OBJ_Y);
        if ((int16_t)(y - 0x0100u) < 0) {
            index = second;
        } else {
            if ((int16_t)(y - 0x0184u) < 0) {
                g->y = (uint8_t)second;
                collide_terrain(g);
                if (obj8(g, OBJ_TERRAIN_TOUCH) == 0u) {
                    index_2 = (uint8_t)g->y;
                    set_obj8(g, OBJ_X, ram8(g, 0x1CDA6u));
                    set_obj8(g, OBJ_X + 1u, ram8(g, 0x1CDA7u));
                    g->y = index_2;
                    return;
                }
            }
            play_sound_centred(g, 0x49u);
            set_a8(g, 0x1Eu);
            g->x = 2u;
            g->y = 1u;
            start_shake_y_with(g);
            g->c = y >= 0x0184u;
            maoh_fist_spawn_debris(g);
            index = 1u;
        }
    }
    set_obj8(g, 0x3Au, 0x3Cu);
    set_near8(g, obj16(g, 0x3Eu) + OBJ_STEP, 1u);
    set_obj8(g, OBJ_STEP, 6u);
    index_2 = index;
    set_obj8(g, OBJ_X, ram8(g, 0x1CDA6u));
    set_obj8(g, OBJ_X + 1u, ram8(g, 0x1CDA7u));
    g->y = index_2;
}

ROUTINE(maoh_fist_rest) {
    uint8_t index = 0u;
    if (obj8(g, 0x3Au) != 0x3Cu) {
        index = (uint8_t)g->y;
    } else if (obj8(g, OBJ_Y) >= 0x82u) {
        index = (uint8_t)g->y;
    } else if ((obj8(g, OBJ_TERRAIN_TOUCH) & 4u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        maoh_fist_break_floor(g);
        index = (uint8_t)g->y;
    }
    add_obj8(g, 0x3Au, -1);
    if (obj8(g, 0x3Au) == 0u) {
        set_near8(g, obj16(g, 0x3Eu) + OBJ_STEP, 2u);
        set_obj8(g, OBJ_STEP, 8u);
        set_obj16(g, OBJ_X_SPEED, 0u - obj16(g, OBJ_X_SPEED));
        set_obj16(g, OBJ_Y_SPEED, 0u - obj16(g, OBJ_Y_SPEED));
    }
    g->y = index;
}

ROUTINE(maoh_fist_return) {
    uint16_t second = g->y;
    move_object(g);
    add_obj8(g, 0x39u, -1);
    uint8_t index = 0u;
    if (obj8(g, 0x39u) != 0u) {
        index = second;
    } else {
        set_near8(g, obj16(g, 0x3Eu) + OBJ_STEP, 0u);
        set_near8(g, obj16(g, 0x3Eu) + OBJ_PARAM, 0u);
        set_obj8(g, OBJ_STEP, 2u);
        index = second;
    }
    g->y = index;
}

ROUTINE(maoh_arm_link_run) {
    if (near8(g, obj16(g, 0x3Eu) + OBJ_STATE) != 4u) {
        g->y = (uint8_t)g->y;
        switch (obj8(g, OBJ_STEP)) {
        case 0u: maoh_arm_link_start(g); break;
        case 2u: maoh_part_wait_for_order(g); break;
        case 4u: maoh_arm_link_fly(g); break;
        case 6u: maoh_arm_link_rest(g); break;
        case 8u: maoh_arm_link_return(g); break;
        default: break;
        }
        return;
    }
    set_obj8(g, OBJ_STATE, near8(g, obj16(g, 0x3Eu) + OBJ_STATE));
    set_obj8(g, 0x3Bu, 6u);
}

ROUTINE(maoh_arm_link_start) {
    init_object(g);
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj8(g, OBJ_ATTR, 0x29u);
    set_obj8(g, 0x38u, 0x29u);
    set_obj8(g, OBJ_TILE_BASE, 0u);
    set_obj8(g, OBJ_WEAKNESS, 0u);
    set_obj8(g, OBJ_INVULNERABLE, 1u);
    start_anim(g, 1u);
    set_obj8(g, OBJ_STEP, 2u);
    maoh_part_wait_for_order(g);
}

ROUTINE(maoh_arm_link_fly) {
    uint16_t second = g->y;
    move_object(g);
    if (near8(g, obj16(g, 0x3Eu) + OBJ_STEP) != 0u) {
        set_obj8(g, OBJ_STEP, 6u);
    }
    g->y = (uint8_t)second;
}

ROUTINE(maoh_arm_link_rest) {
    if (near8(g, obj16(g, 0x3Eu) + OBJ_STEP) == 2u) {
        set_obj8(g, OBJ_STEP, 8u);
        set_obj16(g, OBJ_X_SPEED, 0u - obj16(g, OBJ_X_SPEED));
        set_obj16(g, OBJ_Y_SPEED, 0u - obj16(g, OBJ_Y_SPEED));
    }
    g->y = (uint8_t)g->y;
}

ROUTINE(maoh_arm_link_return) {
    uint16_t second = g->y;
    move_object(g);
    if (near8(g, obj16(g, 0x3Eu) + OBJ_STEP) == 0u) {
        set_obj8(g, OBJ_STEP, 2u);
    }
    g->y = (uint8_t)second;
}

ROUTINE(maoh_fist_break_floor) {
    set_obj8(g, 0x35u, 0u);
    set_obj8(g, 0x36u, 0u);
    uint8_t index = 0u;
    for (;;) {
        set_ram16(g, 0u, rom16(g, MAOH_FIST_BREAK_FLOOR_DATA + index));
        set_ram16(g, 2u, rom16(g, MAOH_FIST_BREAK_FLOOR_DATA_2 + index));
        maoh_fist_read_floor_block(g);
        uint8_t value = obj8(g, 0x36u);
        set_obj8(g, 0x36u, value + 4u);
        if (((uint8_t)(value - 0x24u) & 0x80u) == 0u) {
            break;
        }
        index = obj8(g, 0x36u);
    }
    maoh_fist_pick_broken_blocks(g);
    maoh_fist_write_floor_blocks(g);
}

ROUTINE(maoh_fist_read_floor_block) {
    set_ram16(g, 0u, ((obj16(g, OBJ_X) + ram16(g, 0x1CDA2u)) - ram16(g, 0x1CDA4u)) + ram16(g, 0u));
    set_ram16(g, 2u, obj16(g, OBJ_Y) + ram16(g, 2u));
    get_block_long(g);
    uint8_t value = obj8(g, 0x35u);
    set_ram16(g, 0x1CDB0u + value, g->a);
    set_ram16(g, 0x1CDD0u + value, g->a);
    set_obj8(g, 0x35u, value + 2u);
}

ROUTINE(maoh_fist_pick_broken_blocks) {
    uint8_t index = 0x12u;
    for (;;) {
        if (ram16(g, 0x1CDB0u + index) != 0u && (ram16(g, 0x1CDB0u + index) == 0x0123u || ram16(g, 0x1CDB0u + index) == 0x0124u)) {
            set_ram16(g, 0x1CDB0u + index, 0u);
        }
        if (((uint8_t)(index - 0x0Cu) & 0x80u) != 0u) {
            break;
        }
        index = index - 2u;
    }
    if (ram16(g, 0x1CDB4u) == 0u || ram16(g, 0x1CDB4u) == 0x00F0u || ram16(g, 0x1CDB4u) == 0x00F1u) {
        return;
    }
    if (ram16(g, 0x1CDB4u) != 0x0127u && ram16(g, 0x1CDB4u) != 0x0019u && ram16(g, 0x1CDB4u) != 0x00B0u) {
        if (ram16(g, 0x1CDB2u) != 0u && ram16(g, 0x1CDB2u) != 0x00F0u && ram16(g, 0x1CDB2u) != 0x00F1u) {
            if (ram16(g, 0x1CDB0u) == 0x00F1u) {
                set_ram16(g, 0x1CDB2u, 0x004Du);
            } else {
                set_ram16(g, 0x1CDB2u, 0x00B0u);
            }
        }
        if (ram16(g, 0x1CDB6u) != 0u && ram16(g, 0x1CDB6u) != 0x00F0u && ram16(g, 0x1CDB6u) != 0x00F1u) {
            if (ram16(g, 0x1CDB8u) == 0x00F1u) {
                set_ram16(g, 0x1CDB6u, 0x004Du);
            } else {
                set_ram16(g, 0x1CDB6u, 0x0019u);
            }
        }
        set_ram16(g, 0x1CDB4u, 0x00F1u);
        return;
    }
    if (ram16(g, 0x1CDB2u) != 0u && ram16(g, 0x1CDB2u) != 0x00F0u && ram16(g, 0x1CDB2u) != 0x00F1u) {
        if (ram16(g, 0x1CDB0u) == 0x00F0u) {
            set_ram16(g, 0x1CDB2u, 0x004Du);
        } else {
            set_ram16(g, 0x1CDB2u, 0x0018u);
        }
    }
    if (ram16(g, 0x1CDB6u) != 0u && ram16(g, 0x1CDB6u) != 0x00F0u && ram16(g, 0x1CDB6u) != 0x00F1u) {
        if (ram16(g, 0x1CDB8u) == 0x00F0u) {
            set_ram16(g, 0x1CDB6u, 0x004Du);
        } else {
            set_ram16(g, 0x1CDB6u, 0x00AFu);
        }
    }
    set_ram16(g, 0x1CDB4u, 0x00F0u);
}

ROUTINE(maoh_fist_write_floor_blocks) {
    set_obj8(g, 0x35u, 0u);
    set_obj8(g, 0x36u, 0u);
    uint8_t index = 0u;
    uint8_t index_2 = 0u;
    for (;;) {
        set_ram16(g, 0u, ((rom16(g, MAOH_FIST_BREAK_FLOOR_DATA + index_2) + obj16(g, OBJ_X)) + ram16(g, 0x1CDA2u)) - ram16(g, 0x1CDA4u));
        set_ram16(g, 2u, rom16(g, MAOH_FIST_BREAK_FLOOR_DATA_2 + index_2) + obj16(g, OBJ_Y));
        set_ram16(g, 8u, ram16(g, 0x1CDB0u + index));
        set_block_long(g);
        redraw_front_block_long(g);
        add_obj8(g, 0x36u, 4);
        uint8_t value = obj8(g, 0x35u);
        set_obj8(g, 0x35u, value + 2u);
        if (((uint8_t)(value - 0x14u) & 0x80u) == 0u) {
            break;
        }
        index = obj8(g, 0x35u);
        index_2 = obj8(g, 0x36u);
    }
    g->y = obj8(g, 0x36u);
}

ROUTINE(maoh_spawn_fists) {
    do {
        find_enemy_slot(g);
        uint16_t slot = g->x;
        if (!g->z) {
            break;
        }
        maoh_set_up_part(g);
        set_near8(g, slot + OBJ_SUB_STATE, 0x12u);
        add_obj8(g, 0x39u, -1);
    } while ((obj8(g, 0x39u) & 0x80u) == 0u);
}

ROUTINE(maoh_spawn_arm_links) {
    for (;;) {
        find_enemy_slot(g);
        uint16_t slot = g->x;
        if (!g->z) {
            break;
        }
        maoh_set_up_part(g);
        set_near8(g, slot + OBJ_SUB_STATE, 0x14u);
        add_obj8(g, 0x39u, 1);
        if (obj8(g, 0x39u) == 8u) {
            set_obj8(g, 0x39u, 0u);
            break;
        }
    }
}

ROUTINE(maoh_set_up_part) {
    set_near8(g, g->x, near8(g, g->x) + 1u);
    set_near8(g, g->x + OBJ_TYPE, 0x50u);
    set_near8(g, g->x + OBJ_TILE_BASE, 0u);
    set_near8(g, g->x + OBJ_PARAM, obj8(g, 0x39u));
    set_near8(g, g->x + OBJ_STATE, 2u);
    set_near8(g, g->x + OBJ_STEP, 0u);
    set_near16(g, g->x + OBJ_X, rom16(g, MAOH_CHOOSE_DATA + (uint16_t)((obj8(g, 0x39u) & 1u) << 1)) + 0x1B00u);
    set_near16(g, g->x + 0x3Cu, near16(g, g->x + OBJ_X));
    set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y));
    set_near16(g, g->x + OBJ_HITBOX, (uint16_t)MAOH_SET_UP_PART_DATA);
    set_near16(g, g->x + 0x3Eu, g->dp);
    g->a = g->dp;
}

ROUTINE(maoh_part_scale_speed) {
    switch (obj8(g, OBJ_PARAM) & 0x0Eu) {
    case 0u: maoh_part_scale_speed_end(g); break;
    case 2u: maoh_part_three_quarter_speed(g); break;
    case 4u: maoh_part_half_speed(g); break;
    case 6u: maoh_part_quarter_speed(g); break;
    default: break;
    }
}

ROUTINE(maoh_part_three_quarter_speed) {
    uint16_t value_3 = ram16(g, 0u);
    set_ram16(g, 0u, value_3 >> 1);
    uint16_t value_2 = value_3 >> 2;
    uint16_t value = value_2 + ram16(g, 0u);
    set_ram16(g, 0u, value);
    maoh_part_scale_speed_end(g);
}

ROUTINE(maoh_part_half_speed) {
    set_ram16(g, 0u, ram16(g, 0u) >> 1);
    maoh_part_scale_speed_end(g);
}

ROUTINE(maoh_part_quarter_speed) {
    set_ram16(g, 0u, ram16(g, 0u) >> 2);
    maoh_part_scale_speed_end(g);
}

ROUTINE(maoh_part_scale_speed_end) {
    (void)g;
}

ROUTINE(maoh_fist_spawn_debris) {
    set_ram8(g, 0u, 2u);
    set_a8(g, 6u);
    spawn_debris_piece(g);
    if (!g->c) {
        maoh_fist_place_debris(g);
        set_a8(g, 7u);
        spawn_debris_piece(g);
        if (!g->c) {
            maoh_fist_place_debris(g);
            set_a8(g, 8u);
            spawn_debris_piece(g);
            if (!g->c) {
                maoh_fist_place_debris(g);
                set_a8(g, 9u);
                spawn_debris_piece(g);
                if (!g->c) {
                    maoh_fist_place_debris(g);
                }
            }
        }
    }
}

ROUTINE(maoh_fist_place_debris) {
    uint16_t y = near16(g, ram16(g, 2u) + OBJ_Y);
    set_near16(g, ram16(g, 2u) + OBJ_Y, y + 0x0010u);
    set_near8(g, ram16(g, 2u) + OBJ_ATTR, (near8(g, ram16(g, 2u) + OBJ_ATTR) | obj8(g, 0x38u)) | 0x30u);
    g->y = (uint8_t)g->y;
    g->c = y >= 0xFFF0u;
}
