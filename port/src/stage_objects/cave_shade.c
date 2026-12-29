#include "helpers.h"

ROUTINE(update_cave_shade) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: cave_shade_start(g); break;
    case 2u: cave_shade_run(g); break;
    case 4u: cave_shade_end(g); break;
    default: break;
    }
}

ROUTINE(cave_shade_start) {
    list_same_small_objects(g);
    if ((uint8_t)g->y != 0u) {
        remove_and_respawn(g);
        return;
    }
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_ram8(g, WRAM_MAIN_LAYERS, 0x17u);
    set_obj8(g, OBJ_PARAM, 0u);
    if ((ram8(g, WRAM_WEAPON_ENERGY + 4u) & 0x40u) == 0u) {
        add_obj8(g, OBJ_PARAM, 1);
    }
    set_ram8(g, WRAM_BG3_MAP, 0x0Au);
    set_ram8(g, WRAM_FIXED_RED, 0u);
    set_ram8(g, WRAM_FIXED_GREEN, 0u);
    set_ram8(g, WRAM_FIXED_BLUE, 0u);
    set_obj8(g, OBJ_STEP, 1u);
    set_ram16(g, WRAM_BG3_Y, 0x0100u);
    set_ram16(g, WRAM_BG3_X, 0u);
    set_ram16(g, WRAM_PALETTE, 0u);
    set_ram16(g, WRAM_PALETTE + 2u, 0x39CEu);
    set_ram16(g, WRAM_PALETTE + 4u, 0x318Cu);
    set_ram16(g, WRAM_PALETTE + 6u, 0x294Au);
}

ROUTINE(cave_shade_end) {
    set_ram8(g, WRAM_MESSAGE_FLAGS + 2u, 0u);
    set_ram8(g, WRAM_MAIN_LAYERS, 0x13u);
    set_ram8(g, WRAM_SUB_LAYERS, 0u);
    set_ram8(g, WRAM_BG3_MAP, 0x0Au);
    set_ram8(g, WRAM_COLOUR_SELECT, 0u);
    set_ram8(g, WRAM_COLOUR_MATH, 0u);
    set_ram8(g, WRAM_FIXED_RED, 0xE0u);
    remove_and_respawn(g);
}

ROUTINE(cave_shade_run) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: cave_shade_wait(g); break;
    case 2u: cave_shade_load_first_tiles(g); break;
    case 4u:
    case 6u: cave_shade_load_more_tiles(g); break;
    case 8u: cave_shade_darken(g); break;
    case 0x0Au: cave_shade_fade_in(g); break;
    case 0x0Cu: cave_shade_hold(g); break;
    case 0x0Eu: cave_shade_fade_out(g); break;
    case 0x10u: cave_shade_lighten(g); break;
    default: break;
    }
}

ROUTINE(cave_shade_wait) {
    g->x = 0x0010u;
    cave_shade_check_zone(g);
    if (g->c) {
        set_obj8(g, OBJ_STATE, 4u);
        return;
    }
    g->x = 0u;
    cave_shade_check_zone(g);
    if (!g->c) {
        add_obj8(g, OBJ_STEP, -1);
        if (obj8(g, OBJ_STEP) == 0u) {
            set_obj8(g, OBJ_SUB_STATE, 2u);
            set_ram8(g, WRAM_COLOUR_SELECT, 0u);
            reg_write8(g, CGWSEL, 0u);
            set_ram8(g, WRAM_COLOUR_MATH, 0xBFu);
            reg_write8(g, CGADSUB, 0xBFu);
            cave_shade_set_palette(g);
            set_obj8(g, OBJ_STEP, 0u);
        }
    }
}

ROUTINE(cave_shade_load_first_tiles) {
    if (ram8(g, WRAM_GAME_SUB_STEP + 6u) == 0u) {
        set_ram8(g, WRAM_SECTION_DATA + 1u, 1u);
        start_load_section_tiles_long(g);
        set_ram8(g, WRAM_MESSAGE_FLAGS + 2u, 0x3Au);
        set_obj8(g, OBJ_SUB_STATE, 4u);
    }
}

ROUTINE(cave_shade_load_more_tiles) {
    if ((ram8(g, WRAM_SCENE_VARS + 10u) & 4u) == 0u) {
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_ram8(g, WRAM_SECTION_DATA + 1u, 1);
        if (ram8(g, WRAM_SECTION_DATA + 1u) < 3u) {
            start_load_section_tiles_long(g);
        }
    }
}

ROUTINE(cave_shade_darken) {
    cave_shade_scroll(g);
    add_obj8(g, OBJ_STEP, 1);
    if (((obj8(g, OBJ_STEP) >> 3) & 0x1Fu) < 8u) {
        set_ram8(g, WRAM_FIXED_RED, (obj8(g, OBJ_STEP) >> 3) & 7u);
        set_ram8(g, WRAM_FIXED_GREEN, ram8(g, WRAM_FIXED_RED));
        set_ram8(g, WRAM_FIXED_BLUE, ram8(g, WRAM_FIXED_RED));
        return;
    }
    set_obj8(g, OBJ_SUB_STATE, 0x0Au);
    set_ram8(g, WRAM_COLOUR_SELECT, 2u);
    set_ram8(g, WRAM_COLOUR_MATH, 0x7Fu);
    set_ram8(g, WRAM_MAIN_LAYERS, 0x14u);
    set_ram8(g, WRAM_SUB_LAYERS, 0x13u);
    set_obj8(g, OBJ_STEP, 0x1Eu);
}

ROUTINE(cave_shade_fade_in) {
    cave_shade_scroll(g);
    add_obj8(g, OBJ_STEP, -1);
    if (obj8(g, OBJ_STEP) == 0u) {
        set_obj8(g, OBJ_SUB_STATE, 0x0Cu);
    }
}

ROUTINE(cave_shade_hold) {
    cave_shade_scroll(g);
    g->x = 8u;
    cave_shade_check_zone(g);
    if (g->c) {
        set_obj8(g, OBJ_SUB_STATE, 0x0Eu);
        set_obj8(g, OBJ_STEP, 0x1Eu);
    }
}

ROUTINE(cave_shade_fade_out) {
    add_obj8(g, OBJ_STEP, -1);
    if (obj8(g, OBJ_STEP) == 0u) {
        set_obj8(g, OBJ_SUB_STATE, 0x10u);
        set_ram8(g, WRAM_FIXED_RED, 7u);
        set_ram8(g, WRAM_FIXED_GREEN, 7u);
        set_ram8(g, WRAM_FIXED_BLUE, 7u);
        set_ram8(g, WRAM_COLOUR_SELECT, 0u);
        set_ram8(g, WRAM_COLOUR_MATH, 0x83u);
        set_ram8(g, WRAM_MAIN_LAYERS, 0x13u);
        set_ram8(g, WRAM_SUB_LAYERS, 0u);
        set_obj8(g, OBJ_STEP, 0x3Fu);
    }
}

ROUTINE(cave_shade_lighten) {
    add_obj8(g, OBJ_STEP, -1);
    if ((obj8(g, OBJ_STEP) & 0x80u) != 0u) {
        set_obj8(g, OBJ_SUB_STATE, 0u);
        set_obj8(g, OBJ_STEP, 0x3Cu);
        set_ram8(g, WRAM_COLOUR_MATH, 0u);
        return;
    }
    set_ram8(g, WRAM_FIXED_RED, (obj8(g, OBJ_STEP) >> 3) & 7u);
    set_ram8(g, WRAM_FIXED_GREEN, ram8(g, WRAM_FIXED_RED));
    set_ram8(g, WRAM_FIXED_BLUE, ram8(g, WRAM_FIXED_RED));
}

ROUTINE(cave_shade_scroll) {
    if (obj8(g, OBJ_PARAM) != 0u) {
        set_ram16(g, WRAM_BG3_X, 0u);
        set_ram16(g, WRAM_BG3_Y, 0x0100u);
    } else {
        set_ram16(g, WRAM_BG3_X, ram16(g, WRAM_CAMERA_X) + 0xF400u);
        set_ram16(g, WRAM_BG3_Y, ram16(g, WRAM_CAMERA_Y));
    }
}

ROUTINE(cave_shade_check_zone) {
    bool flag = false;
    if (ram16(g, WRAM_CAMERA_X) >= rom16(g, CAVE_SHADE_CHECK_ZONE_DATA + g->x)) {
        flag = ram16(g, WRAM_CAMERA_X) >= rom16(g, CAVE_SHADE_CHECK_ZONE_DATA + g->x);
    } else if (rom16(g, CAVE_SHADE_CHECK_ZONE_DATA_2 + g->x) >= ram16(g, WRAM_CAMERA_X)) {
        flag = rom16(g, CAVE_SHADE_CHECK_ZONE_DATA_2 + g->x) >= ram16(g, WRAM_CAMERA_X);
    } else if (ram16(g, WRAM_CAMERA_Y) >= rom16(g, CAVE_SHADE_CHECK_ZONE_DATA_3 + g->x)) {
        flag = ram16(g, WRAM_CAMERA_Y) >= rom16(g, CAVE_SHADE_CHECK_ZONE_DATA_3 + g->x);
    } else {
        if (rom16(g, CAVE_SHADE_CHECK_ZONE_DATA_4 + g->x) < ram16(g, WRAM_CAMERA_Y)) {
            g->c = rom16(g, CAVE_SHADE_CHECK_ZONE_DATA_4 + g->x) >= ram16(g, WRAM_CAMERA_Y);
            return;
        }
        flag = rom16(g, CAVE_SHADE_CHECK_ZONE_DATA_4 + g->x) >= ram16(g, WRAM_CAMERA_Y);
    }
    g->c = flag;
}

ROUTINE(cave_shade_unused_return) {
    (void)g;
}

ROUTINE(cave_shade_set_palette) {
    set_ram16(g, WRAM_PALETTE, 0u);
    set_ram16(g, WRAM_PALETTE + 2u, 0x39CEu);
    set_ram16(g, WRAM_PALETTE + 4u, 0x318Cu);
    set_ram16(g, WRAM_PALETTE + 6u, 0x294Au);
}
