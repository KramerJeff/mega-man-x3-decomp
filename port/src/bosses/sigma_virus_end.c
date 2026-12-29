#include "helpers.h"

ROUTINE(update_sigma_virus_end) {
    if (obj8(g, OBJ_STATE) != 0u) {
        switch (obj8(g, OBJ_SUB_STATE)) {
        case 0u: sigma_virus_end_wait_for_player(g); break;
        case 2u: sigma_virus_end_wait_for_first_message(g); break;
        case 4u: sigma_virus_end_split(g); break;
        case 6u: sigma_virus_end_spiral_in(g); break;
        case 8u: sigma_virus_end_pause(g); break;
        case 0x0Au: sigma_virus_end_wait_for_threat(g); break;
        case 0x0Cu: sigma_virus_end_call_rescuer(g); break;
        case 0x0Eu: sigma_virus_end_wait_for_zero_hit(g); break;
        case 0x10u: sigma_virus_end_struck(g); break;
        case 0x12u: sigma_virus_end_wait_for_doppler_hit(g); break;
        case 0x14u: sigma_virus_end_follow_doppler(g); break;
        case 0x16u: sigma_virus_end_explode(g); break;
        case 0x18u: sigma_virus_end_explode_everywhere(g); break;
        case 0x1Au: sigma_virus_end_cuts(g); break;
        default: break;
        }
        return;
    }
    add_obj8(g, OBJ_STATE, 1);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    if (obj8(g, OBJ_PARAM) != 0u) {
        set_obj8(g, OBJ_SUB_STATE, 0x1Au);
        set_obj8(g, OBJ_GROUP, 0xFFu);
        set_obj8(g, OBJ_TILE_BASE, 0xA0u);
        set_obj8(g, OBJ_LAYER, 0u);
        set_obj8(g, 0x34u, 4u);
        set_obj16(g, OBJ_TILE_SET, (uint16_t)SABRE_WAVE_START_DATA);
        set_obj8(g, OBJ_SPRITE_SET, 0x4Fu);
        g->a = (high_byte((uint16_t)SABRE_WAVE_START_DATA) << 8) | 0x10u;
        set_anim(g);
        load_frame_tiles_second_page(g);
        draw_on_screen(g);
        return;
    }
    set_obj8(g, OBJ_TILE_BASE, ram8(g, 0x182D7u));
    set_obj8(g, OBJ_ATTR, ram8(g, 0x183D7u) | 0x40u);
    set_obj8(g, OBJ_GROUP, obj8(g, OBJ_ATTR));
    set_obj8(g, OBJ_LAYER, 2u);
    set_obj8(g, 0x3Au, 1u);
    set_obj8(g, OBJ_SPRITE_SET, 0xB8u);
    start_anim(g, 2u);
    g->y = 0x00C8u;
    load_palette_set(g);
    set_obj16(g, OBJ_HITBOX, (uint16_t)UPDATE_SIGMA_VIRUS_END_DATA);
    set_ram8(g, WRAM_SCENE_VARS, ram8(g, WRAM_SCENE_VARS) | 3u);
}

ROUTINE(sigma_virus_end_wait_for_player) {
    if (ram8(g, WRAM_PLAYER_SUB_STATE) != 0x66u || ram8(g, WRAM_PLAYER_STEP) != 8u) {
        return;
    }
    add_obj8(g, OBJ_SUB_STATE, 1);
    add_obj8(g, OBJ_SUB_STATE, 1);
    set_a8(g, 0xF6u);
    g->y = 1u;
    sound_queue_long(g);
    set_a8(g, 0x50u);
    open_raised_message_window(g);
}

ROUTINE(sigma_virus_end_wait_for_first_message) {
    if ((ram8(g, WRAM_MESSAGE_STATE) & 0x80u) == 0u) {
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_obj8(g, OBJ_SUB_STATE, 1);
        set_obj8(g, 0x34u, 0x5Au);
    }
}

ROUTINE(sigma_virus_end_split) {
    add_obj8(g, 0x34u, -1);
    if (obj8(g, 0x34u) != 0u) {
        return;
    }
    add_obj8(g, OBJ_SUB_STATE, 1);
    add_obj8(g, OBJ_SUB_STATE, 1);
    set_obj8(g, 0x35u, 0u);
    sigma_virus_end_spawn_twin(g);
    set_a8(g, obj8(g, 0x35u));
    g->y = g->dp;
    sigma_virus_end_place_on_spiral(g);
    set_a8(g, (obj8(g, 0x35u) + 0x0010u) & 0x1Fu);
    g->y = obj16(g, 0x38u);
    sigma_virus_end_place_on_spiral(g);
    set_near8(g, obj16(g, 0x38u) + OBJ_STEP, ram8(g, WRAM_TASK_FRAMES) & 1u);
    if (near8(g, obj16(g, 0x38u) + OBJ_STEP) != 0u) {
        return;
    }
    draw_on_screen(g);
}

ROUTINE(sigma_virus_end_spiral_in) {
    set_obj8(g, 0x35u, (obj8(g, 0x35u) + 1u) & 0x1Fu);
    if (obj8(g, 0x35u) == 0u) {
        add_obj8(g, 0x3Au, 1);
        if ((int8_t)(obj8(g, 0x3Au) - 5u) >= 0) {
            set_obj8(g, 0x38u, 0u);
            set_obj8(g, 0x39u, 0u);
            add_obj8(g, OBJ_SUB_STATE, 1);
            add_obj8(g, OBJ_SUB_STATE, 1);
            set_obj8(g, 0x34u, 0x3Cu);
            set_obj16(g, OBJ_X, 0x0A8Eu);
            set_obj16(g, OBJ_Y, 0x0673u);
            draw_on_screen(g);
            return;
        }
    }
    set_a8(g, obj8(g, 0x35u));
    g->y = g->dp;
    sigma_virus_end_place_on_spiral(g);
    set_a8(g, (obj8(g, 0x35u) + 0x0010u) & 0x1Fu);
    g->y = obj16(g, 0x38u);
    sigma_virus_end_place_on_spiral(g);
    set_near8(g, obj16(g, 0x38u) + OBJ_STEP, ram8(g, WRAM_TASK_FRAMES) & 1u);
    if (near8(g, obj16(g, 0x38u) + OBJ_STEP) != 0u) {
        return;
    }
    draw_on_screen(g);
}

ROUTINE(sigma_virus_end_pause) {
    add_obj8(g, 0x34u, -1);
    if (obj8(g, 0x34u) == 0u) {
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_obj8(g, OBJ_SUB_STATE, 1);
        set_ram8(g, WRAM_PLAYER_FACING, ram8(g, WRAM_PLAYER_FACING) & 0xBFu);
        set_a8(g, 0x18u);
        open_raised_message_window(g);
    }
    draw_on_screen(g);
}

ROUTINE(sigma_virus_end_wait_for_threat) {
    if ((ram8(g, WRAM_MESSAGE_STATE) & 0x80u) == 0u) {
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_obj8(g, OBJ_SUB_STATE, 1);
        set_obj8(g, 0x34u, 0x5Au);
    }
    draw_on_screen(g);
}

ROUTINE(sigma_virus_end_call_rescuer) {
    add_obj8(g, 0x34u, -1);
    if (obj8(g, 0x34u) == 0u) {
        set_ram16(g, WRAM_CAMERA_TARGET_MIN_X, ram16(g, WRAM_CAMERA_X));
        set_a8(g, 0x12u);
        start_zero_scene(g);
        set_ram16(g, WRAM_RIDE_ARMOUR_FLAGS + 1u, g->dp);
        if ((ram8(g, WRAM_PROGRESS_FLAGS) & 0x40u) != 0u) {
            set_obj16(g, OBJ_SUB_STATE, 0x0012u);
        } else {
            set_obj16(g, OBJ_SUB_STATE, 0x000Eu);
        }
    }
    draw_on_screen(g);
}

ROUTINE(sigma_virus_end_wait_for_zero_hit) {
    uint8_t index = 0u;
    if ((ram8(g, WRAM_SCENE_VARS) & 2u) != 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, OBJ_SUB_STATE, 0x10u);
        start_anim(g, 1u);
        index = (uint8_t)g->y;
    }
    g->y = index;
    draw_on_screen(g);
}

ROUTINE(sigma_virus_end_wait_for_doppler_hit) {
    uint8_t index = 0u;
    if ((ram8(g, WRAM_SCENE_VARS) & 2u) != 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, OBJ_SUB_STATE, 0x14u);
        start_anim(g, 1u);
        index = (uint8_t)g->y;
    }
    g->y = index;
    draw_on_screen(g);
}

ROUTINE(sigma_virus_end_follow_doppler) {
    set_obj16(g, OBJ_X, ram16(g, WRAM_VEHICLE_X));
    set_obj16(g, OBJ_Y, ram16(g, WRAM_VEHICLE_Y) - 8u);
    g->a = obj16(g, OBJ_Y);
    sigma_virus_end_struck(g);
}

ROUTINE(sigma_virus_end_struck) {
    uint8_t index = 0u;
    if ((ram8(g, WRAM_SCENE_VARS) & 1u) != 0u) {
        index = (uint8_t)g->y;
    } else if ((ram8(g, WRAM_MESSAGE_STATE) & 0x80u) != 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, OBJ_SUB_STATE, 0x16u);
        set_a8(g, 0xF6u);
        g->y = 1u;
        sound_queue_long(g);
        set_obj8(g, 0x34u, 0xB4u);
        start_anim(g, 0u);
        index = (uint8_t)g->y;
    }
    g->y = index;
    step_anim(g);
    draw_on_screen(g);
}

ROUTINE(sigma_virus_end_explode) {
    add_obj8(g, 0x34u, -1);
    uint8_t index = 0u;
    if (obj8(g, 0x34u) != 0u) {
        index = (uint8_t)g->y;
    } else {
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_obj8(g, OBJ_SUB_STATE, 1);
        set_obj8(g, 0x34u, 0xF0u);
        set_a8(g, 0xF0u);
        start_shake_y(g);
        index = (uint8_t)g->y;
    }
    set_ram16(g, 0u, 0xFFE1u);
    set_ram16(g, 2u, 0xFFE1u);
    set_ram16(g, 4u, 0x003Fu);
    set_ram16(g, 6u, 0x003Fu);
    set_ram16(g, 8u, 7u);
    spawn_random_explosions(g);
    g->y = index;
    step_anim(g);
    draw_on_screen(g);
}

ROUTINE(sigma_virus_end_explode_everywhere) {
    if (obj8(g, 0x34u) == 0u) {
        set_ram8(g, WRAM_SCENE_VARS, ram8(g, WRAM_SCENE_VARS) | 1u);
    } else {
        add_obj8(g, 0x34u, -1);
    }
    add_ram8(g, WRAM_CAMERA_SHAKE + 2u, 1);
    set_ram8(g, WRAM_PLAYER_FACING, ram8(g, WRAM_PLAYER_FACING) | 0x30u);
    set_ram16(g, 0u, 0xFF80u);
    set_ram16(g, 2u, 0xFF80u);
    set_ram16(g, 4u, 0x00FFu);
    set_ram16(g, 6u, 0x00FFu);
    set_ram16(g, 8u, 3u);
    spawn_random_explosions(g);
    step_anim(g);
    draw_on_screen(g);
}

ROUTINE(sigma_virus_end_cuts) {
    step_anim(g);
    load_frame_tiles_second_page(g);
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u) {
        add_obj8(g, 0x34u, -1);
        if (obj8(g, 0x34u) == 0u) {
            remove_object(g);
            return;
        }
        if ((uint8_t)(obj8(g, 0x34u) - 1u) != 0u && (uint8_t)(obj8(g, 0x34u) - 2u) == 0u) {
            set_obj8(g, OBJ_ATTR, (obj8(g, OBJ_ATTR) ^ 0x40u) | 0x80u);
        } else {
            set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) ^ 0x40u);
        }
    }
    draw_on_screen(g);
}

ROUTINE(sigma_virus_end_spawn_twin) {
    find_effect_slot(g);
    if (!g->z) {
        return;
    }
    set_near8(g, g->x, 0x88u);
    set_near8(g, g->x + OBJ_TYPE, 0x10u);
    set_near8(g, g->x + OBJ_PARAM, 0x2Eu);
    set_near8(g, g->x + OBJ_SUB_STATE, 0x1Eu);
    set_near8(g, g->x + OBJ_STEP, near8(g, g->x + OBJ_STEP) + 1u);
    set_near8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR));
    set_near8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
    set_obj16(g, 0x38u, g->x);
    set_near16(g, g->x + OBJ_SPAWN_FLAG, g->dp + 0x0038u);
}

ROUTINE(sigma_virus_end_place_on_spiral) {
    set_ram16(g, 0u, obj8(g, 0x3Au));
    uint16_t own_page = g->dp;
    g->dp = g->y;
    uint16_t value_3 = 0u;
    if (ram16(g, 0u) == 0u) {
        value_3 = rom16(g, SIGMA_VIRUS_END_PLACE_ON_SPIRAL_DATA + (uint16_t)((uint8_t)g->a << 2));
    } else {
        uint16_t value = rom16(g, SIGMA_VIRUS_END_PLACE_ON_SPIRAL_DATA + (uint16_t)((uint8_t)g->a << 2));
        uint16_t index = ram16(g, 0u);
        uint16_t value_2 = 0u;
        for (;;) {
            if (((value >> 1) & 0x4000u) == 0u) {
                value_2 = value >> 1;
            } else {
                value_2 = (value >> 1) | 0x8000u;
            }
            index = index - 1u;
            if (index == 0u) {
                break;
            }
            value = value_2;
        }
        value_3 = value_2;
    }
    set_obj16(g, OBJ_X, value_3 + 0x0A8Eu);
    uint16_t value_7 = ram16(g, 0u);
    uint16_t value_6 = 0u;
    if (value_7 == 0u) {
        value_6 = rom16(g, SIGMA_VIRUS_END_PLACE_ON_SPIRAL_DATA_2 + (uint16_t)((uint8_t)g->a << 2));
    } else {
        uint16_t value_4 = rom16(g, SIGMA_VIRUS_END_PLACE_ON_SPIRAL_DATA_2 + (uint16_t)((uint8_t)g->a << 2));
        uint16_t value_5 = 0u;
        for (;;) {
            if (((value_4 >> 1) & 0x4000u) == 0u) {
                value_5 = value_4 >> 1;
            } else {
                value_5 = (value_4 >> 1) | 0x8000u;
            }
            add_ram16(g, 0u, -1);
            if (ram16(g, 0u) == 0u) {
                break;
            }
            value_4 = value_5;
        }
        value_6 = value_5;
    }
    set_obj16(g, OBJ_Y, value_6 + 0x0673u);
    g->dp = own_page;
    g->y = value_7;
}
