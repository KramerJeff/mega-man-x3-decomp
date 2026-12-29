#include "helpers.h"

ROUTINE(update_drifting_clouds) {
    g->y = (uint8_t)g->y;
    switch (obj8(g, OBJ_STATE)) {
    case 0u: drifting_clouds_start(g); break;
    case 2u: drifting_clouds_run(g); break;
    case 4u: drifting_clouds_end(g); break;
    default: break;
    }
}

ROUTINE(drifting_clouds_start) {
    list_same_small_objects(g);
    if ((uint8_t)g->y == 0u) {
        drifting_clouds_check_zone(g);
        if (!g->c) {
            set_obj8(g, OBJ_STATE, 2u);
            set_obj8(g, OBJ_SUB_STATE, 0u);
            set_ram8(g, WRAM_COLOUR_SELECT, 2u);
            reg_write8(g, CGWSEL, 2u);
            set_ram8(g, WRAM_COLOUR_MATH, 0x3Fu);
            reg_write8(g, CGADSUB, 0x3Fu);
            set_ram8(g, WRAM_MAIN_LAYERS, 0x13u);
            reg_write8(g, TM, 0x13u);
            set_ram8(g, WRAM_SUB_LAYERS, 0u);
            reg_write8(g, TS, 0u);
            set_ram8(g, WRAM_BG3_MAP, 9u);
            reg_write8(g, BG3SC, 9u);
            set_obj8(g, OBJ_STEP, 0x20u);
            set_obj8(g, OBJ_Y_ACCEL, 0u);
            set_ram16(g, WRAM_BG3_Y, 0u);
            set_ram16(g, WRAM_BG3_X, 0u);
            set_obj16(g, OBJ_X, 0u);
            set_obj16(g, OBJ_Y, 0u);
            set_ram16(g, WRAM_PALETTE + 2u, 0x0421u);
            set_ram16(g, WRAM_PALETTE + 4u, 0x0421u);
            set_ram16(g, WRAM_PALETTE + 6u, 0x0421u);
            return;
        }
    }
    remove_and_respawn(g);
}

ROUTINE(drifting_clouds_end) {
    set_ram8(g, WRAM_MAIN_LAYERS, 0x13u);
    reg_write8(g, TM, 0x13u);
    set_ram8(g, WRAM_SUB_LAYERS, 0u);
    reg_write8(g, TS, 0u);
    set_ram8(g, WRAM_BG3_MAP, 8u);
    reg_write8(g, BG3SC, 8u);
    reg_write8(g, CGWSEL, 0u);
    set_ram8(g, WRAM_COLOUR_SELECT, 0u);
    reg_write8(g, CGADSUB, 0u);
    set_ram8(g, WRAM_COLOUR_MATH, 0u);
    set_ram8(g, WRAM_MESSAGE_FLAGS + 2u, 0u);
    remove_and_respawn(g);
}

ROUTINE(drifting_clouds_run) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: drifting_clouds_load_first_tiles(g); break;
    case 2u:
    case 4u: drifting_clouds_load_more_tiles(g); break;
    case 6u: drifting_clouds_show(g); break;
    case 8u: drifting_clouds_fade_in(g); break;
    case 0x0Au: drifting_clouds_drift(g); break;
    case 0x0Cu: drifting_clouds_fade_out(g); break;
    default: break;
    }
}

ROUTINE(drifting_clouds_load_first_tiles) {
    if (ram8(g, WRAM_GAME_SUB_STEP + 6u) == 0u) {
        set_ram8(g, WRAM_SECTION_DATA + 1u, 2u);
        start_load_section_tiles_long(g);
        set_ram8(g, WRAM_MESSAGE_FLAGS + 2u, 0x64u);
        set_obj8(g, OBJ_SUB_STATE, 2u);
    }
}

ROUTINE(drifting_clouds_load_more_tiles) {
    if ((ram8(g, WRAM_SCENE_VARS + 10u) & 4u) == 0u) {
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_ram8(g, WRAM_SECTION_DATA + 1u, 1);
        if (ram8(g, WRAM_SECTION_DATA + 1u) < 4u) {
            start_load_section_tiles_long(g);
        }
    }
}

ROUTINE(drifting_clouds_show) {
    add_obj8(g, OBJ_STEP, -1);
    if (obj8(g, OBJ_STEP) == 0u) {
        set_ram8(g, WRAM_SUB_LAYERS, 4u);
        reg_write8(g, TS, 4u);
        set_obj8(g, OBJ_SUB_STATE, 8u);
    }
}

ROUTINE(drifting_clouds_fade_in) {
    set_ram16(g, WRAM_PALETTE + 2u, ram16(g, WRAM_PALETTE + 2u) + 0x0421u);
    if (obj8(g, OBJ_Y_ACCEL) >= 4u) {
        set_ram16(g, WRAM_PALETTE + 4u, ram16(g, WRAM_PALETTE + 4u) + 0x0421u);
        if (obj8(g, OBJ_Y_ACCEL) >= 5u) {
            set_ram16(g, WRAM_PALETTE + 6u, ram16(g, WRAM_PALETTE + 6u) + 0x0421u);
        }
    }
    add_obj8(g, OBJ_Y_ACCEL, 1);
    if (obj8(g, OBJ_Y_ACCEL) == 0x0Cu) {
        set_obj8(g, OBJ_SUB_STATE, 0x0Au);
    }
    drifting_clouds_scroll(g);
}

ROUTINE(drifting_clouds_drift) {
    drifting_clouds_check_zone(g);
    if (g->c) {
        set_obj8(g, OBJ_STEP, 0x10u);
        set_obj8(g, OBJ_SUB_STATE, 0x0Cu);
    }
    drifting_clouds_scroll(g);
}

ROUTINE(drifting_clouds_fade_out) {
    if (ram16(g, WRAM_PALETTE + 2u) != 0x0421u) {
        set_ram16(g, WRAM_PALETTE + 2u, ram16(g, WRAM_PALETTE + 2u) - 0x0421u);
    }
    if (ram16(g, WRAM_PALETTE + 4u) != 0x0421u) {
        set_ram16(g, WRAM_PALETTE + 4u, ram16(g, WRAM_PALETTE + 4u) - 0x0421u);
    }
    if (ram16(g, WRAM_PALETTE + 6u) != 0x0421u) {
        set_ram16(g, WRAM_PALETTE + 6u, ram16(g, WRAM_PALETTE + 6u) - 0x0421u);
    }
    add_obj8(g, OBJ_STEP, -1);
    if (obj8(g, OBJ_STEP) == 0u) {
        set_obj8(g, OBJ_STATE, 4u);
        set_obj8(g, OBJ_SUB_STATE, 0u);
    }
    drifting_clouds_scroll(g);
}

ROUTINE(drifting_clouds_check_zone) {
    if (ram16(g, WRAM_CAMERA_X) >= 0x0A00u && ram16(g, WRAM_CAMERA_X) < 0x0F80u) {
        if (ram16(g, WRAM_CAMERA_X) >= 0x0E00u) {
            if (ram16(g, WRAM_CAMERA_Y) >= 0x0880u) {
                g->c = true;
                return;
            }
        } else if (ram16(g, WRAM_CAMERA_Y) >= 0x0AC0u) {
            g->c = true;
            return;
        }
        g->c = false;
        return;
    }
    g->c = true;
}

ROUTINE(drifting_clouds_scroll) {
    set_ram16(g, 0u, ram16(g, WRAM_CAMERA_X) - ram16(g, WRAM_CAMERA_LAST_X));
    set_ram16(g, WRAM_BG3_X, (ram16(g, WRAM_BG3_X) - 2u) + ram16(g, 0u));
    g->y = (uint8_t)g->y;
}

ROUTINE(drifting_clouds_unused_return) {
    (void)g;
}
