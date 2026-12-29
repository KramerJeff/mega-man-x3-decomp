#include "helpers.h"

#define BOX_HIDDEN OBJ_Y_ACCEL

static bool is_above_stage_4_water(Game *g) {
    return ram8(g, WRAM_STAGE) == 4u && (int16_t)(ram16(g, WRAM_CAMERA_X) - 0x1000u) >= 0 && (int16_t)(ram16(g, WRAM_PLAYER_Y) - 0x02C0u) < 0;
}

ROUTINE(update_water_box) {
    if ((obj8(g, OBJ_PARAM) & 0x80u) != 0u) {
        switch (obj8(g, OBJ_STATE)) {
        case 0u: water_tint_start(g); break;
        case 2u: water_tint_run(g); break;
        case 4u: water_tint_end(g); break;
        default: break;
        }
        return;
    }
    water_box_check_stage_4_top(g);
    if (is_above_stage_4_water(g)) {
        return;
    }
    if (obj8(g, OBJ_STATE) != 0u || (ram8(g, WRAM_MESSAGE_STATE) & 0x80u) == 0u) {
        switch (obj8(g, OBJ_STATE)) {
        case 0u: water_box_start(g); break;
        case 2u: water_box_run(g); break;
        case 4u: water_box_drain(g); break;
        default: break;
        }
        return;
    }
    if ((obj8(g, OBJ_ACTIVE) & 0x40u) == 0u) {
        remove_and_respawn(g);
        return;
    }
    set_ram8(g, WRAM_MAIN_LAYERS, 0x13u);
    reg_write8(g, TM, 0x13u);
    set_ram8(g, WRAM_SUB_LAYERS, 0u);
    reg_write8(g, TS, 0u);
    reg_write8(g, W34SEL, 0u);
    set_ram8(g, WRAM_WINDOW_BG34, 0u);
    reg_write8(g, CGWSEL, 0u);
    set_ram8(g, WRAM_COLOUR_SELECT, 0u);
    reg_write8(g, CGADSUB, 0u);
    set_ram8(g, WRAM_COLOUR_MATH, 0u);
    reg_write8(g, TMW, 0u);
    set_ram8(g, WRAM_WINDOW_MAIN, 0u);
    set_a8(g, 0x13u);
    water_box_close_hdma(g);
    remove_and_respawn(g);
}

ROUTINE(water_box_start) {
    uint16_t second = g->y;
    if (obj8(g, OBJ_PARAM) != 3u) {
        set_obj8(g, OBJ_Y_ACCEL, 0u);
        set_ram8(g, WRAM_SCENE_VARS, ram8(g, WRAM_SCENE_VARS) | 1u);
    }
    set_ram8(g, WRAM_BG3_MAP, 8u);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_ram8(g, WRAM_MESSAGE_STATE, ram8(g, WRAM_MESSAGE_STATE) | 0x80u);
    if (ram8(g, WRAM_STAGE) == 0x0Bu) {
        water_box_fix_palette(g);
    }
    reg_write8(g, COLDATA, 0xE0u);
    set_ram8(g, WRAM_FIXED_RED, 0xE0u);
    reg_write8(g, WH0, 1u);
    reg_write8(g, WH1, 0u);
    set_ram8(g, WRAM_MAIN_LAYERS, 0x13u);
    set_ram8(g, WRAM_SUB_LAYERS, 0x13u);
    reg_write8(g, W34SEL, 3u);
    set_ram8(g, WRAM_WINDOW_BG34, 3u);
    reg_write8(g, CGWSEL, 2u);
    set_ram8(g, WRAM_COLOUR_SELECT, 2u);
    reg_write8(g, CGADSUB, 0x7Fu);
    set_ram8(g, WRAM_COLOUR_MATH, 0x7Fu);
    reg_write8(g, TMW, 4u);
    set_ram8(g, WRAM_WINDOW_MAIN, 4u);
    set_ram16(g, WRAM_BG3_Y, 0u);
    set_ram16(g, WRAM_BG3_X, 0u);
    uint8_t index = 0u;
    while (ram8(g, WRAM_HDMA_CHANNELS + index) != 0u) {
        index = index + 7u;
    }
    set_obj8(g, OBJ_STEP, index);
    set_ram8(g, WRAM_HDMA_CHANNELS + 1u + index, 0x41u);
    set_ram8(g, WRAM_HDMA_CHANNELS + 2u + index, 0x26u);
    set_ram8(g, WRAM_HDMA_CHANNELS + 3u + index, 2u);
    set_ram8(g, WRAM_HDMA_CHANNELS + 4u + index, 9u);
    set_ram8(g, WRAM_HDMA_CHANNELS + 5u + index, 0u);
    set_ram8(g, WRAM_HDMA_CHANNELS + 6u + index, 0u);
    add_ram8(g, WRAM_HDMA_CHANNELS + index, 1);
    set_obj8(g, OBJ_ACTIVE, obj8(g, OBJ_ACTIVE) | 0x40u);
    g->y = second;
    water_box_run(g);
}

ROUTINE(water_box_run) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: water_box_load_first_tiles(g); break;
    case 2u:
    case 4u: water_box_load_more_tiles(g); break;
    case 6u: water_box_show(g); break;
    default: break;
    }
}

ROUTINE(water_box_load_first_tiles) {
    if (ram8(g, WRAM_GAME_SUB_STEP + 6u) == 0u) {
        set_ram8(g, WRAM_SECTION_DATA + 1u, 1u);
        start_load_section_tiles_long(g);
        set_ram8(g, WRAM_MESSAGE_FLAGS + 2u, 0x70u);
        set_obj8(g, OBJ_SUB_STATE, 2u);
    }
}

ROUTINE(water_box_load_more_tiles) {
    if ((ram8(g, WRAM_SCENE_VARS + 10u) & 4u) == 0u) {
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_ram8(g, WRAM_SECTION_DATA + 1u, 1);
        if ((int8_t)(ram8(g, WRAM_SECTION_DATA + 1u) - 3u) < 0) {
            start_load_section_tiles_long(g);
        }
    }
}

ROUTINE(water_box_show) {
    set_ram8(g, WRAM_MAIN_LAYERS, ram8(g, WRAM_MAIN_LAYERS) | 4u);
    set_ram16(g, 0x0Eu, rom16(g, WATER_BOX_SHOW_DATA + (uint8_t)(obj8(g, OBJ_PARAM) << 3)));
    water_box_build_table(g);
    if (obj8(g, OBJ_PARAM) == 0u) {
        if (ram16(g, WRAM_CAMERA_X) >= 0x1200u) {
            set_obj16(g, OBJ_X_SUB, 0x0500u);
            set_obj8(g, OBJ_STATE, 4u);
            return;
        }
    } else if (obj8(g, OBJ_PARAM) == 3u) {
        set_ram8(g, WRAM_MESSAGE_FLAGS + 2u, 0u);
        remove_object(g);
        return;
    }
    water_box_player_past_right(g);
    if (!g->c) {
        water_box_check_zone(g);
        if (g->c) {
            check_far_off_screen(g);
            if (g->c) {
                set_ram8(g, WRAM_MESSAGE_STATE, ram8(g, WRAM_MESSAGE_STATE) & 0x7Fu);
                set_ram8(g, WRAM_MAIN_LAYERS, 0x13u);
                reg_write8(g, TM, 0x13u);
                set_ram8(g, WRAM_SUB_LAYERS, 0u);
                reg_write8(g, TS, 0u);
                reg_write8(g, W34SEL, 0u);
                set_ram8(g, WRAM_WINDOW_BG34, 0u);
                reg_write8(g, CGWSEL, 0u);
                set_ram8(g, WRAM_COLOUR_SELECT, 0u);
                reg_write8(g, CGADSUB, 0u);
                set_ram8(g, WRAM_COLOUR_MATH, 0u);
                reg_write8(g, TMW, 0u);
                set_ram8(g, WRAM_WINDOW_MAIN, 0u);
                set_a8(g, 0x13u);
                water_box_close_hdma(g);
                remove_and_respawn(g);
                return;
            }
        }
        return;
    }
    set_ram8(g, WRAM_MESSAGE_STATE, ram8(g, WRAM_MESSAGE_STATE) & 0x7Fu);
    set_ram8(g, WRAM_MAIN_LAYERS, 0x13u);
    reg_write8(g, TM, 0x13u);
    set_ram8(g, WRAM_SUB_LAYERS, 0u);
    reg_write8(g, TS, 0u);
    reg_write8(g, W34SEL, 0u);
    set_ram8(g, WRAM_WINDOW_BG34, 0u);
    reg_write8(g, CGWSEL, 0u);
    set_ram8(g, WRAM_COLOUR_SELECT, 0u);
    reg_write8(g, CGADSUB, 0u);
    set_ram8(g, WRAM_COLOUR_MATH, 0u);
    reg_write8(g, TMW, 0u);
    set_ram8(g, WRAM_WINDOW_MAIN, 0u);
    set_a8(g, 0x13u);
    water_box_close_hdma(g);
    remove_and_respawn(g);
}

ROUTINE(water_box_close_hdma) {
    if ((obj8(g, OBJ_ACTIVE) & 0x40u) != 0u) {
        set_ram8(g, WRAM_HDMA_CHANNELS + obj8(g, OBJ_STEP), 0u);
    }
    set_ram8(g, WRAM_MESSAGE_FLAGS + 2u, 0u);
    set_ram8(g, WRAM_SCENE_VARS, ram8(g, WRAM_SCENE_VARS) & 0xFEu);
}

ROUTINE(water_box_drain) {
    add_obj16(g, OBJ_X_SUB, 1);
    set_ram16(g, 0x0Eu, obj16(g, OBJ_X_SUB));
    if (obj16(g, OBJ_X_SUB) < 0x05FFu) {
        water_box_build_table(g);
        return;
    }
    player_end_scene_wait(g);
    set_ram8(g, WRAM_FREEZE_SHOTS, 0u);
    set_ram8(g, WRAM_FREEZE_ENEMY_SHOTS, 0u);
    set_ram8(g, WRAM_FREEZE_ENEMIES, 0u);
    set_ram8(g, WRAM_MESSAGE_STATE, ram8(g, WRAM_MESSAGE_STATE) & 0x7Fu);
    set_ram8(g, WRAM_MAIN_LAYERS, 0x13u);
    reg_write8(g, TM, 0x13u);
    set_ram8(g, WRAM_SUB_LAYERS, 0u);
    reg_write8(g, TS, 0u);
    reg_write8(g, W34SEL, 0u);
    set_ram8(g, WRAM_WINDOW_BG34, 0u);
    reg_write8(g, CGWSEL, 0u);
    set_ram8(g, WRAM_COLOUR_SELECT, 0u);
    reg_write8(g, CGADSUB, 0u);
    set_ram8(g, WRAM_COLOUR_MATH, 0u);
    reg_write8(g, TMW, 0u);
    set_ram8(g, WRAM_WINDOW_MAIN, 0u);
    set_a8(g, 0x13u);
    water_box_close_hdma(g);
    remove_and_respawn(g);
}

ROUTINE(water_box_build_table) {
    uint8_t value_7 = obj8(g, OBJ_PARAM) << 3;
    set_ram16(g, WRAM_BG3_X, ram16(g, WRAM_CAMERA_X));
    uint16_t value_9 = rom16(g, WATER_BOX_BUILD_TABLE_DATA + value_7) - ram16(g, WRAM_CAMERA_X);
    if (rom16(g, WATER_BOX_BUILD_TABLE_DATA + value_7) >= ram16(g, WRAM_CAMERA_X) && value_9 != 0u) {
        uint16_t value = 0u;
        if (value_9 < 0x0100u) {
            value = value_9;
        } else {
            value = 0x00FFu;
        }
        set_ram16(g, 2u, value);
        uint16_t value_8 = (ram16(g, WRAM_CAMERA_X) + 0x0100u) - rom16(g, WATER_BOX_BUILD_TABLE_DATA_2 + value_7);
        if ((uint16_t)(ram16(g, WRAM_CAMERA_X) + 0x0100u) >= rom16(g, WATER_BOX_BUILD_TABLE_DATA_2 + value_7) && value_8 != 0u) {
            uint16_t value_2 = 0u;
            if (value_8 < 0x0100u) {
                set_ram16(g, 0u, value_8);
                value_2 = 0x0100u - ram16(g, 0u);
            } else {
                value_2 = 0u;
            }
            set_ram16(g, 0u, value_2);
            uint16_t value_3 = 0u;
            if (((uint16_t)(ram16(g, 0x0Eu) - ram16(g, WRAM_CAMERA_Y)) & 0x8000u) != 0u) {
                value_3 = 0u;
            } else {
                if ((uint16_t)(ram16(g, 0x0Eu) - ram16(g, WRAM_CAMERA_Y)) >= 0x00E0u) {
                    set_ram16(g, 0x0962u, 0u);
                    set_ram16(g, WRAM_WINDOW_BOX_TABLE, 1u);
                    set_ram16(g, WRAM_WINDOW_BOX_TABLE + 1u, 0x0012u);
                    set_ram16(g, WRAM_WINDOW_BOX_TABLE + 2u, 9u);
                    g->x = value_7;
                    return;
                }
                value_3 = ram16(g, 0x0Eu) - ram16(g, WRAM_CAMERA_Y);
            }
            set_ram16(g, 4u, value_3);
            if (ram16(g, WRAM_CAMERA_Y) < rom16(g, WATER_BOX_BUILD_TABLE_DATA_3 + value_7)) {
                if ((uint16_t)(ram16(g, WRAM_CAMERA_Y) + 0x00E0u) >= rom16(g, WATER_BOX_BUILD_TABLE_DATA_3 + value_7)) {
                    set_ram16(g, 6u, (ram16(g, WRAM_CAMERA_Y) + 0x00E0u) - rom16(g, WATER_BOX_BUILD_TABLE_DATA_3 + value_7));
                    set_ram16(g, 6u, 0x00E0u - ram16(g, 6u));
                    set_ram16(g, 8u, ram16(g, 6u) - ram16(g, 4u));
                } else {
                    set_ram16(g, 6u, 0x00F0u);
                    set_ram16(g, 8u, 0x00F0u);
                }
                set_ram16(g, 0x0962u, 0u);
                set_ram8(g, 0x0964u, ram8(g, 0u));
                set_ram8(g, 0x0965u, ram8(g, 2u));
                uint8_t index_2 = 0u;
                if (ram8(g, 4u) == 0u) {
                    index_2 = 0u;
                } else {
                    uint8_t index = 0u;
                    uint8_t value_4 = 0u;
                    if ((ram8(g, 4u) & 0x80u) == 0u) {
                        value_4 = ram8(g, 4u);
                        index = 0u;
                    } else {
                        set_ram8(g, WRAM_WINDOW_BOX_TABLE + 0u, 0x7Fu);
                        set_ram8(g, WRAM_WINDOW_BOX_TABLE + 1u + 0u, 0x12u);
                        set_ram8(g, WRAM_WINDOW_BOX_TABLE + 2u + 0u, 9u);
                        value_4 = ram8(g, 4u) - 0x7Fu;
                        index = 3u;
                    }
                    set_ram8(g, WRAM_WINDOW_BOX_TABLE + index, value_4);
                    set_ram8(g, WRAM_WINDOW_BOX_TABLE + 1u + index, 0x12u);
                    set_ram8(g, WRAM_WINDOW_BOX_TABLE + 2u + index, 9u);
                    index_2 = index + 3u;
                }
                uint8_t index_3 = 0u;
                uint8_t value_5 = 0u;
                if ((ram8(g, 8u) & 0x80u) == 0u) {
                    value_5 = ram8(g, 8u);
                    index_3 = index_2;
                } else {
                    set_ram8(g, WRAM_WINDOW_BOX_TABLE + index_2, 0x7Fu);
                    set_ram8(g, WRAM_WINDOW_BOX_TABLE + 1u + index_2, 0x14u);
                    set_ram8(g, WRAM_WINDOW_BOX_TABLE + 2u + index_2, 9u);
                    value_5 = ram8(g, 8u) - 0x7Fu;
                    index_3 = index_2 + 3u;
                }
                set_ram8(g, WRAM_WINDOW_BOX_TABLE + index_3, value_5);
                set_ram8(g, WRAM_WINDOW_BOX_TABLE + 1u + index_3, 0x14u);
                set_ram8(g, WRAM_WINDOW_BOX_TABLE + 2u + index_3, 9u);
                set_ram8(g, WRAM_WINDOW_BOX_TABLE + (uint8_t)(index_3 + 3u), 1u);
                set_ram8(g, WRAM_WINDOW_BOX_TABLE + 1u + (uint8_t)(index_3 + 3u), 0x12u);
                set_ram8(g, WRAM_WINDOW_BOX_TABLE + 2u + (uint8_t)(index_3 + 3u), 9u);
                set_ram8(g, WRAM_WINDOW_BOX_TABLE + 3u + (uint8_t)(index_3 + 3u), 0u);
                uint16_t value_6 = 0u;
                if ((uint16_t)(ram16(g, WRAM_CAMERA_Y) - ram16(g, 0x0Eu)) >= 0xFF10u) {
                    value_6 = ram16(g, WRAM_CAMERA_Y) - ram16(g, 0x0Eu);
                } else if ((uint16_t)(ram16(g, WRAM_CAMERA_Y) - ram16(g, 0x0Eu)) < 0x0010u) {
                    value_6 = ram16(g, WRAM_CAMERA_Y) - ram16(g, 0x0Eu);
                } else {
                    value_6 = 0xFF10u;
                }
                set_ram16(g, WRAM_BG3_Y, value_6);
                g->x = value_7;
                g->y = (uint8_t)(index_3 + 3u);
                return;
            }
        }
    }
    set_ram16(g, 0x0962u, 0u);
    set_ram16(g, WRAM_WINDOW_BOX_TABLE, 1u);
    set_ram16(g, WRAM_WINDOW_BOX_TABLE + 1u, 0x0012u);
    set_ram16(g, WRAM_WINDOW_BOX_TABLE + 2u, 9u);
    g->x = value_7;
}

ROUTINE(water_tint_start) {
    water_tint_check_zone(g);
    if (g->c) {
        water_tint_end(g);
        return;
    }
    set_ram8(g, WRAM_MAIN_LAYERS, 0x13u);
    set_ram8(g, WRAM_SUB_LAYERS, 0x10u);
    set_ram8(g, WRAM_COLOUR_SELECT, 2u);
    set_ram8(g, WRAM_COLOUR_MATH, 0x4Bu);
    set_obj8(g, OBJ_STATE, 2u);
}

ROUTINE(water_tint_run) {
    water_tint_check_zone(g);
    if (!g->c) {
        return;
    }
    water_tint_end(g);
}

ROUTINE(water_tint_end) {
    set_ram8(g, WRAM_MAIN_LAYERS, 0x13u);
    set_ram8(g, WRAM_SUB_LAYERS, 0u);
    set_ram8(g, WRAM_COLOUR_SELECT, 0u);
    set_ram8(g, WRAM_COLOUR_MATH, 0u);
    remove_and_respawn(g);
}

ROUTINE(water_box_check_zone) {
    bool flag = false;
    if ((uint16_t)(ram16(g, WRAM_CAMERA_X) - 0x0040u) >= rom16(g, WATER_BOX_BUILD_TABLE_DATA + (uint8_t)(obj8(g, OBJ_PARAM) << 3))) {
        flag = (uint16_t)(ram16(g, WRAM_CAMERA_X) - 0x0040u) >= rom16(g, WATER_BOX_BUILD_TABLE_DATA + (uint8_t)(obj8(g, OBJ_PARAM) << 3));
    } else {
        if ((uint16_t)(rom16(g, WATER_BOX_BUILD_TABLE_DATA_2 + (uint8_t)(obj8(g, OBJ_PARAM) << 3)) - 0x0140u) < ram16(g, WRAM_CAMERA_X)) {
            g->y = (uint8_t)g->y;
            g->c = (uint16_t)(rom16(g, WATER_BOX_BUILD_TABLE_DATA_2 + (uint8_t)(obj8(g, OBJ_PARAM) << 3)) - 0x0140u) >= ram16(g, WRAM_CAMERA_X);
            return;
        }
        flag = (uint16_t)(rom16(g, WATER_BOX_BUILD_TABLE_DATA_2 + (uint8_t)(obj8(g, OBJ_PARAM) << 3)) - 0x0140u) >= ram16(g, WRAM_CAMERA_X);
    }
    g->y = (uint8_t)g->y;
    g->c = flag;
}

ROUTINE(water_box_player_past_right) {
    g->c = ram16(g, WRAM_PLAYER_X) >= rom16(g, WATER_BOX_BUILD_TABLE_DATA + g->x);
}

ROUTINE(flood_surface_unused_return) {
    (void)g;
}

ROUTINE(flood_surface_unused_return_2) {
    (void)g;
}

ROUTINE(flood_surface_unused_return_3) {
    (void)g;
}

ROUTINE(water_box_fix_palette) {
    set_ram16(g, 0x0312u, ram16(g, 0x0312u) | 0x1000u);
    set_ram16(g, 0x0314u, ram16(g, 0x0314u) & 0xEFFFu);
    set_ram16(g, 0x0316u, ram16(g, 0x0316u) & 0xEFFFu);
    set_ram16(g, 0x031Cu, ram16(g, 0x031Cu) & 0xEFFFu);
    set_ram16(g, 0x0314u, ram16(g, 0x0314u) | 0x2000u);
    set_ram16(g, 0x0316u, ram16(g, 0x0316u) | 0x2000u);
    set_ram16(g, 0x031Cu, ram16(g, 0x031Cu) | 0x2000u);
}

ROUTINE(water_tint_check_zone) {
    if (ram16(g, WRAM_PLAYER_X) >= 0x0400u && ram16(g, WRAM_PLAYER_X) < 0x07F0u) {
        g->c = false;
        return;
    }
    g->c = true;
}

ROUTINE(water_box_check_stage_4_top) {
    if (is_above_stage_4_water(g)) {
        if (obj8(g, BOX_HIDDEN) == 0u) {
            set_ram8(g, WRAM_MESSAGE_STATE, ram8(g, WRAM_MESSAGE_STATE) & 0x7Fu);
            set_obj8(g, OBJ_STATE, 0u);
            set_obj8(g, BOX_HIDDEN, 1u);
            water_box_close_hdma(g);
        }
        return;
    }
    if (obj8(g, BOX_HIDDEN) != 0u) {
        set_obj8(g, BOX_HIDDEN, 0u);
        set_ram16(g, WRAM_PALETTE + 28u, 0x1840u);
        set_ram16(g, WRAM_PALETTE + 30u, 0x1840u);
    }
}
