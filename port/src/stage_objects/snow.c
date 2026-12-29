#include "stage_objects/common.h"

ROUTINE(update_snow) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: snow_start(g); break;
    case 2u: snow_run(g); break;
    case 4u: snow_end(g); break;
    default: break;
    }
}

ROUTINE(snow_start) {
    list_same_small_objects(g);
    if ((uint8_t)g->y != 0u) {
        remove_and_respawn(g);
        return;
    }
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_ram8(g, WRAM_MAIN_LAYERS, 0x13u);
    reg_write8(g, TM, 0x13u);
    set_ram8(g, WRAM_SUB_LAYERS, 4u);
    reg_write8(g, TS, 4u);
    set_ram8(g, WRAM_BG3_MAP, 8u);
    reg_write8(g, BG3SC, 8u);
    set_obj8(g, OBJ_STEP, 1u);
    set_ram16(g, WRAM_BG3_Y, 0u);
    set_ram16(g, WRAM_BG3_X, 0u);
    set_ram16(g, WRAM_PALETTE, 0u);
    set_ram16(g, WRAM_PALETTE + 10u, 0x0421u);
    set_ram16(g, WRAM_PALETTE + 12u, 0x0421u);
    set_ram16(g, WRAM_PALETTE + 14u, 0x0421u);
}

ROUTINE(snow_end) {
    set_ram8(g, WRAM_MAIN_LAYERS, 0x13u);
    reg_write8(g, TM, 0x13u);
    set_ram8(g, WRAM_SUB_LAYERS, 0u);
    reg_write8(g, TS, 0u);
    set_ram8(g, WRAM_BG3_MAP, 0x0Au);
    reg_write8(g, BG3SC, 0x0Au);
    reg_write8(g, CGWSEL, 0u);
    set_ram8(g, WRAM_COLOUR_SELECT, 0u);
    reg_write8(g, CGADSUB, 0u);
    set_ram8(g, WRAM_COLOUR_MATH, 0u);
    set_ram8(g, WRAM_FIXED_RED, 0xE0u);
    reg_write8(g, COLDATA, 0xE0u);
    set_ram8(g, WRAM_MESSAGE_FLAGS + 2u, 0u);
    if ((ram8(g, WRAM_SCENE_VARS) & 1u) != 0u) {
        remove_object(g);
        return;
    }
    remove_and_respawn(g);
}

ROUTINE(snow_run) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: snow_wait(g); break;
    case 2u: snow_load_first_tiles(g); break;
    case 4u:
    case 6u: snow_load_more_tiles(g); break;
    case 8u: snow_darken(g); break;
    case 0x0Au: snow_fade_in(g); break;
    case 0x0Cu: snow_fall(g); break;
    case 0x0Eu: snow_fade_out(g); break;
    case 0x10u: snow_lighten(g); break;
    default: break;
    }
}

ROUTINE(snow_wait) {
    if ((ram8(g, WRAM_SCENE_VARS) & 1u) != 0u) {
        set_obj8(g, OBJ_STATE, 4u);
    } else {
        g->x = 0x0010u;
        snow_check_zone(g);
        if (g->c) {
            set_obj8(g, OBJ_STATE, 4u);
            return;
        }
        g->x = 0u;
        snow_check_zone(g);
        if (!g->c) {
            add_obj8(g, OBJ_STEP, -1);
            if (obj8(g, OBJ_STEP) == 0u) {
                set_obj8(g, OBJ_SUB_STATE, 2u);
                set_ram8(g, WRAM_FIXED_RED, 0xE0u);
                reg_write8(g, COLDATA, 0xE0u);
                set_ram8(g, WRAM_COLOUR_SELECT, 0u);
                reg_write8(g, CGWSEL, 0u);
                set_ram8(g, WRAM_COLOUR_MATH, 0xBFu);
                reg_write8(g, CGADSUB, 0xBFu);
                set_obj8(g, OBJ_STEP, 0u);
            }
        }
    }
}

ROUTINE(snow_load_first_tiles) {
    if (ram8(g, WRAM_GAME_SUB_STEP + 6u) == 0u) {
        set_ram8(g, WRAM_SECTION_DATA + 1u, 1u);
        start_load_section_tiles_long(g);
        set_ram8(g, WRAM_MESSAGE_FLAGS + 2u, 0x3Cu);
        set_obj8(g, OBJ_SUB_STATE, 4u);
    }
}

ROUTINE(snow_load_more_tiles) {
    if ((ram8(g, WRAM_SCENE_VARS + 10u) & 4u) == 0u) {
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_ram8(g, WRAM_SECTION_DATA + 1u, 1);
        if (ram8(g, WRAM_SECTION_DATA + 1u) < 4u) {
            start_load_section_tiles_long(g);
        }
    }
}

ROUTINE(snow_darken) {
    add_obj8(g, OBJ_STEP, 1);
    if (((obj8(g, OBJ_STEP) >> 3) & 0x1Fu) < 8u) {
        set_ram8(g, WRAM_FIXED_RED, (obj8(g, OBJ_STEP) >> 3) & 7u);
        set_ram8(g, WRAM_FIXED_GREEN, ram8(g, WRAM_FIXED_RED));
        set_ram8(g, WRAM_FIXED_BLUE, ram8(g, WRAM_FIXED_RED));
        return;
    }
    set_obj8(g, OBJ_SUB_STATE, 0x0Au);
    set_ram8(g, WRAM_COLOUR_SELECT, 2u);
    reg_write8(g, CGWSEL, 2u);
    set_ram8(g, WRAM_COLOUR_MATH, 0x7Fu);
    reg_write8(g, CGADSUB, 0x7Fu);
    set_ram8(g, WRAM_MAIN_LAYERS, 4u);
    reg_write8(g, TM, 4u);
    set_ram8(g, WRAM_SUB_LAYERS, 0x13u);
    reg_write8(g, TS, 0x13u);
    set_obj8(g, OBJ_STEP, 0x1Eu);
}

ROUTINE(snow_fade_in) {
    snow_scroll(g);
    snow_brighten_palette(g);
    add_obj8(g, OBJ_STEP, -1);
    if (obj8(g, OBJ_STEP) == 0u) {
        set_obj8(g, OBJ_SUB_STATE, 0x0Cu);
    }
}

ROUTINE(snow_fall) {
    snow_scroll(g);
    if ((ram8(g, WRAM_SCENE_VARS) & 1u) == 0u) {
        g->x = 8u;
        snow_check_zone(g);
        if (!g->c) {
            return;
        }
    }
    set_obj8(g, OBJ_STEP, 0x1Eu);
    set_obj8(g, OBJ_SUB_STATE, 0x0Eu);
}

ROUTINE(snow_fade_out) {
    snow_scroll(g);
    snow_dim_palette(g);
    add_obj8(g, OBJ_STEP, -1);
    if (obj8(g, OBJ_STEP) == 0u) {
        set_obj8(g, OBJ_SUB_STATE, 0x10u);
        set_ram8(g, WRAM_FIXED_RED, 7u);
        set_ram8(g, WRAM_FIXED_GREEN, 7u);
        set_ram8(g, WRAM_FIXED_BLUE, 7u);
        set_ram8(g, WRAM_COLOUR_SELECT, 0u);
        reg_write8(g, CGWSEL, 0u);
        set_ram8(g, WRAM_COLOUR_MATH, 0x83u);
        reg_write8(g, CGADSUB, 0x83u);
        set_ram8(g, WRAM_MAIN_LAYERS, 0x13u);
        reg_write8(g, TM, 0x13u);
        set_ram8(g, WRAM_SUB_LAYERS, 0u);
        reg_write8(g, TS, 0u);
        set_obj8(g, OBJ_STEP, 0x3Fu);
    }
}

ROUTINE(snow_lighten) {
    add_obj8(g, OBJ_STEP, -1);
    if ((obj8(g, OBJ_STEP) & 0x80u) == 0u) {
        set_ram8(g, WRAM_FIXED_RED, (obj8(g, OBJ_STEP) >> 3) & 7u);
        set_ram8(g, WRAM_FIXED_GREEN, ram8(g, WRAM_FIXED_RED));
        set_ram8(g, WRAM_FIXED_BLUE, ram8(g, WRAM_FIXED_RED));
        return;
    }
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0x3Cu);
    set_ram8(g, WRAM_COLOUR_MATH, 0u);
    reg_write8(g, CGADSUB, 0u);
}

ROUTINE(snow_scroll) {
    set_ram16(g, 0u, ram16(g, WRAM_CAMERA_X) - ram16(g, WRAM_CAMERA_LAST_X));
    set_ram16(g, WRAM_BG3_X, (ram16(g, WRAM_BG3_X) + 1u) + ram16(g, 0u));
    set_ram16(g, 0u, ram16(g, WRAM_CAMERA_Y) - ram16(g, WRAM_CAMERA_LAST_Y));
    set_ram16(g, WRAM_BG3_Y, (ram16(g, WRAM_BG3_Y) - 1u) + ram16(g, 0u));
}

ROUTINE(snow_check_zone) {
    bool flag = false;
    if (ram16(g, WRAM_CAMERA_X) >= rom16(g, SNOW_CHECK_ZONE_DATA + g->x)) {
        flag = ram16(g, WRAM_CAMERA_X) >= rom16(g, SNOW_CHECK_ZONE_DATA + g->x);
    } else if (rom16(g, SNOW_CHECK_ZONE_DATA_2 + g->x) >= ram16(g, WRAM_CAMERA_X)) {
        flag = rom16(g, SNOW_CHECK_ZONE_DATA_2 + g->x) >= ram16(g, WRAM_CAMERA_X);
    } else if (ram16(g, WRAM_CAMERA_Y) >= rom16(g, SNOW_CHECK_ZONE_DATA_3 + g->x)) {
        flag = ram16(g, WRAM_CAMERA_Y) >= rom16(g, SNOW_CHECK_ZONE_DATA_3 + g->x);
    } else {
        if (rom16(g, SNOW_CHECK_ZONE_DATA_4 + g->x) < ram16(g, WRAM_CAMERA_Y)) {
            g->c = rom16(g, SNOW_CHECK_ZONE_DATA_4 + g->x) >= ram16(g, WRAM_CAMERA_Y);
            return;
        }
        flag = rom16(g, SNOW_CHECK_ZONE_DATA_4 + g->x) >= ram16(g, WRAM_CAMERA_Y);
    }
    g->c = flag;
}

ROUTINE(snow_unused_return) {
    (void)g;
}

ROUTINE(snow_brighten_palette) {
    uint8_t index = 0u;
    do {
        if ((ram16(g, WRAM_PALETTE + 10u) & rom16(g, SNOW_BRIGHTEN_PALETTE_DATA_2 + index)) != rom16(g, SNOW_BRIGHTEN_PALETTE_DATA + index)) {
            set_ram16(g, WRAM_PALETTE + 10u, ram16(g, WRAM_PALETTE + 10u) + rom16(g, SNOW_BRIGHTEN_PALETTE_DATA_3 + index));
        }
        index = index + 2u;
    } while (index != 6u);
    uint8_t index_2 = index;
    do {
        if ((ram16(g, WRAM_PALETTE + 12u) & rom16(g, SNOW_BRIGHTEN_PALETTE_DATA_2 + index_2)) != rom16(g, SNOW_BRIGHTEN_PALETTE_DATA + index_2)) {
            set_ram16(g, WRAM_PALETTE + 12u, ram16(g, WRAM_PALETTE + 12u) + rom16(g, SNOW_BRIGHTEN_PALETTE_DATA_3 + index_2));
        }
        index_2 = index_2 + 2u;
    } while (index_2 != 0x0Cu);
    uint8_t index_3 = index_2;
    do {
        if ((ram16(g, WRAM_PALETTE + 14u) & rom16(g, SNOW_BRIGHTEN_PALETTE_DATA_2 + index_3)) != rom16(g, SNOW_BRIGHTEN_PALETTE_DATA + index_3)) {
            set_ram16(g, WRAM_PALETTE + 14u, ram16(g, WRAM_PALETTE + 14u) + rom16(g, SNOW_BRIGHTEN_PALETTE_DATA_3 + index_3));
        }
        index_3 = index_3 + 2u;
    } while (index_3 != 0x12u);
    g->y = (uint8_t)g->y;
}

ROUTINE(snow_dim_palette) {
    uint8_t index = 0u;
    do {
        if ((ram16(g, WRAM_PALETTE + 10u) & rom16(g, SNOW_BRIGHTEN_PALETTE_DATA_2 + index)) != rom16(g, SNOW_BRIGHTEN_PALETTE_DATA_3 + index)) {
            set_ram16(g, WRAM_PALETTE + 10u, ram16(g, WRAM_PALETTE + 10u) - rom16(g, SNOW_BRIGHTEN_PALETTE_DATA_3 + index));
        }
        index = index + 2u;
    } while (index != 6u);
    uint8_t index_2 = index;
    do {
        if ((ram16(g, WRAM_PALETTE + 12u) & rom16(g, SNOW_BRIGHTEN_PALETTE_DATA_2 + index_2)) != rom16(g, SNOW_BRIGHTEN_PALETTE_DATA_3 + index_2)) {
            set_ram16(g, WRAM_PALETTE + 12u, ram16(g, WRAM_PALETTE + 12u) - rom16(g, SNOW_BRIGHTEN_PALETTE_DATA_3 + index_2));
        }
        index_2 = index_2 + 2u;
    } while (index_2 != 0x0Cu);
    uint8_t index_3 = index_2;
    do {
        if ((ram16(g, WRAM_PALETTE + 14u) & rom16(g, SNOW_BRIGHTEN_PALETTE_DATA_2 + index_3)) != rom16(g, SNOW_BRIGHTEN_PALETTE_DATA_3 + index_3)) {
            set_ram16(g, WRAM_PALETTE + 14u, ram16(g, WRAM_PALETTE + 14u) - rom16(g, SNOW_BRIGHTEN_PALETTE_DATA_3 + index_3));
        }
        index_3 = index_3 + 2u;
    } while (index_3 != 0x12u);
    g->y = (uint8_t)g->y;
}
