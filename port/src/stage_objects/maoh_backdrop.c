#include "helpers.h"

ROUTINE(update_maoh_backdrop) {
    g->y = (uint8_t)g->y;
    switch (obj8(g, OBJ_STATE)) {
    case 0u: maoh_backdrop_start(g); break;
    case 2u: maoh_backdrop_run(g); break;
    case 4u: maoh_backdrop_remove(g); break;
    default: break;
    }
}

ROUTINE(maoh_backdrop_start) {
    list_same_small_objects(g);
    if ((uint8_t)g->y != 0u) {
        maoh_backdrop_remove(g);
        return;
    }
    set_ram8(g, WRAM_FIXED_RED, 0xE0u);
    reg_write8(g, COLDATA, 0xE0u);
    set_ram8(g, WRAM_COLOUR_SELECT, 0u);
    reg_write8(g, CGWSEL, 0u);
    set_ram8(g, 0x1CDA0u, 0u);
    set_ram8(g, WRAM_COLOUR_MATH, 0xA6u);
    reg_write8(g, CGADSUB, 0xA6u);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
}

ROUTINE(maoh_backdrop_remove) {
    set_ram8(g, WRAM_MESSAGE_FLAGS + 2u, 0u);
    remove_and_respawn(g);
}

ROUTINE(maoh_backdrop_run) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: maoh_backdrop_wait_player(g); break;
    case 2u: maoh_backdrop_fade_to_black(g); break;
    case 4u: maoh_backdrop_hide_back(g); break;
    case 6u: maoh_backdrop_load_sprites(g); break;
    case 8u:
    case 0x0Cu:
    case 0x10u: maoh_backdrop_load_tiles(g); break;
    case 0x0Au:
    case 0x0Eu:
    case 0x12u: maoh_backdrop_wait_tiles(g); break;
    case 0x14u: maoh_backdrop_show(g); break;
    case 0x16u: maoh_backdrop_fade_in(g); break;
    case 0x18u: maoh_backdrop_settle(g); break;
    case 0x1Au: maoh_backdrop_hold(g); break;
    default: break;
    }
}

ROUTINE(maoh_backdrop_wait_player) {
    if (ram16(g, WRAM_PLAYER_X) >= 0x1A10u) {
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_obj8(g, OBJ_SUB_STATE, 1);
    }
}

ROUTINE(maoh_backdrop_fade_to_black) {
    add_obj8(g, OBJ_STEP, 1);
    set_ram8(g, WRAM_FIXED_RED, (obj8(g, OBJ_STEP) >> 2) & 0x1Fu);
    set_ram8(g, WRAM_FIXED_GREEN, ram8(g, WRAM_FIXED_RED));
    set_ram8(g, WRAM_FIXED_BLUE, ram8(g, WRAM_FIXED_RED));
    if (ram8(g, WRAM_FIXED_RED) >= 0x1Fu) {
        set_obj8(g, OBJ_STEP, 8u);
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_obj8(g, OBJ_SUB_STATE, 1);
        set_ram8(g, WRAM_MAIN_LAYERS, 0x13u);
    }
}

ROUTINE(maoh_backdrop_hide_back) {
    add_obj8(g, OBJ_STEP, -1);
    if (obj8(g, OBJ_STEP) == 0u) {
        maoh_backdrop_set_back_layer(g);
        set_ram8(g, WRAM_BG3_MAP, 9u);
        reg_write8(g, BG3SC, 9u);
        set_obj8(g, OBJ_STEP, 0x50u);
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_obj8(g, OBJ_SUB_STATE, 1);
    }
}

ROUTINE(maoh_backdrop_load_sprites) {
    if (ram8(g, WRAM_GAME_SUB_STEP + 6u) == 0u) {
        set_obj8(g, OBJ_VISIBLE, ram8(g, WRAM_SECTION_DATA));
        set_ram8(g, WRAM_SECTION_DATA, 0x10u);
        set_ram8(g, WRAM_SECTION_DATA + 1u, 2u);
        start_load_section_sprites_long(g);
        set_ram8(g, WRAM_MESSAGE_FLAGS + 2u, 0x4Cu);
        set_obj8(g, OBJ_STEP, 0x7Fu);
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_obj8(g, OBJ_SUB_STATE, 1);
    }
}

ROUTINE(maoh_backdrop_load_tiles) {
    if (ram8(g, WRAM_GAME_SUB_STEP + 6u) == 0u) {
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_ram8(g, WRAM_SECTION_DATA, 1);
        start_load_section_tiles_long(g);
    }
}

ROUTINE(maoh_backdrop_wait_tiles) {
    if ((ram8(g, WRAM_SCENE_VARS + 10u) & 4u) == 0u) {
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_ram8(g, WRAM_SECTION_DATA + 1u, 1);
        if (ram8(g, WRAM_SECTION_DATA + 1u) < 5u) {
            start_load_section_sprites_long(g);
        }
    }
}

ROUTINE(maoh_backdrop_show) {
    maoh_backdrop_call_reset_scroll(g);
    set_ram8(g, WRAM_SECTION_DATA, obj8(g, OBJ_VISIBLE));
    set_ram8(g, WRAM_SECTION_DATA + 1u, 0u);
    set_ram8(g, WRAM_MAIN_LAYERS, 0x17u);
    add_obj8(g, OBJ_SUB_STATE, 1);
    add_obj8(g, OBJ_SUB_STATE, 1);
    maoh_backdrop_fade_in(g);
}

ROUTINE(maoh_backdrop_fade_in) {
    maoh_backdrop_scroll(g);
    add_obj8(g, OBJ_STEP, -1);
    set_ram8(g, WRAM_FIXED_RED, (obj8(g, OBJ_STEP) >> 2) & 0x1Fu);
    set_ram8(g, WRAM_FIXED_GREEN, ram8(g, WRAM_FIXED_RED));
    set_ram8(g, WRAM_FIXED_BLUE, ram8(g, WRAM_FIXED_RED));
    if (obj8(g, OBJ_STEP) == 0u) {
        set_obj8(g, OBJ_STEP, 0x1Eu);
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_obj8(g, OBJ_SUB_STATE, 1);
    }
}

ROUTINE(maoh_backdrop_settle) {
    maoh_backdrop_scroll(g);
    add_obj8(g, OBJ_STEP, -1);
    if (obj8(g, OBJ_STEP) == 0u) {
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_obj8(g, OBJ_SUB_STATE, 1);
        set_ram8(g, 0x1CDA0u, 1u);
    }
}

ROUTINE(maoh_backdrop_hold) {
    if (ram8(g, WRAM_RIDE_ARMOUR_MISSILE_COUNT + 4u) == 4u) {
        if (ram8(g, 0x0058u) == 4u) {
            maoh_backdrop_restore_back_layer(g);
            set_obj8(g, OBJ_STATE, 4u);
        }
    } else {
        maoh_backdrop_scroll(g);
    }
}

ROUTINE(maoh_backdrop_set_back_layer) {
    set_ram16(g, WRAM_BG2_Y, 0u);
    set_ram16(g, WRAM_BG2_X, 0u);
    set_ram16(g, WRAM_BACK_LAYER_X, 0u);
    set_ram16(g, WRAM_BACK_LAYER_Y, 0u);
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_X, 0x0100u);
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_Y, 0x03F0u);
}

ROUTINE(maoh_backdrop_restore_back_layer) {
    set_ram8(g, WRAM_MAIN_LAYERS, 0x17u);
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_X, 0x0080u);
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_Y, 0x0180u);
}

ROUTINE(maoh_backdrop_call_reset_scroll) {
    uint16_t second = g->y;
    uint16_t own_page = g->dp;
    g->dp = 0u;
    g->dp = own_page;
    maoh_backdrop_reset_scroll(g);
    g->y = (uint8_t)second;
}

ROUTINE(maoh_backdrop_reset_scroll) {
    set_obj8(g, OBJ_Y_SUB, 0u);
    set_obj8(g, OBJ_X_SUB, 0u);
    add_ram16(g, WRAM_BG3_X, 192);
    set_obj16(g, OBJ_Y, ram16(g, WRAM_BG3_X));
    set_obj16(g, OBJ_X, ram16(g, WRAM_BG3_Y));
}

ROUTINE(maoh_backdrop_scroll) {
    set_ram16(g, WRAM_BG3_X, (ram16(g, WRAM_CAMERA_X) >> 1) - 0x0A00u);
    set_ram16(g, WRAM_BG3_Y, (ram16(g, WRAM_CAMERA_Y) >> 1) - 0x0080u);
    if (((uint16_t)(ram16(g, WRAM_BG3_X) - obj16(g, OBJ_Y)) & 0x8000u) != 0u) {
        uint16_t value = 0u - (ram16(g, WRAM_BG3_X) - obj16(g, OBJ_Y));
        if ((int16_t)(value - 0x0010u) >= 0) {
            if ((int16_t)(value - 0x0108u) < 0) {
                set_ram16(g, WRAM_BG3_X, obj16(g, OBJ_Y) - 0x0010u);
            } else {
                set_ram16(g, WRAM_BG3_X, ram16(g, WRAM_BG3_X) + 0x0100u);
            }
        }
    } else if ((int16_t)((ram16(g, WRAM_BG3_X) - obj16(g, OBJ_Y)) - 0x0010u) >= 0) {
        if ((int16_t)((ram16(g, WRAM_BG3_X) - obj16(g, OBJ_Y)) - 0x0108u) < 0) {
            set_ram16(g, WRAM_BG3_X, obj16(g, OBJ_Y) + 0x0010u);
        } else {
            set_ram16(g, WRAM_BG3_X, ram16(g, WRAM_BG3_X) - 0x0100u);
        }
    }
    if (((uint16_t)(ram16(g, WRAM_BG3_Y) - obj16(g, OBJ_X)) & 0x8000u) != 0u) {
        uint16_t value_2 = 0u - (ram16(g, WRAM_BG3_Y) - obj16(g, OBJ_X));
        if ((int16_t)(value_2 - 0x0010u) >= 0) {
            if ((int16_t)(value_2 - 0x0108u) < 0) {
                set_ram16(g, WRAM_BG3_Y, obj16(g, OBJ_X) - 0x0010u);
            } else {
                set_ram16(g, WRAM_BG3_Y, ram16(g, WRAM_BG3_Y) + 0x0100u);
            }
        }
    } else if ((int16_t)((ram16(g, WRAM_BG3_Y) - obj16(g, OBJ_X)) - 0x0010u) >= 0) {
        if ((int16_t)((ram16(g, WRAM_BG3_Y) - obj16(g, OBJ_X)) - 0x0108u) < 0) {
            set_ram16(g, WRAM_BG3_Y, obj16(g, OBJ_X) + 0x0010u);
        } else {
            set_ram16(g, WRAM_BG3_Y, ram16(g, WRAM_BG3_Y) - 0x0100u);
        }
    }
    set_obj16(g, OBJ_Y, ram16(g, WRAM_BG3_X));
    set_obj16(g, OBJ_X, ram16(g, WRAM_BG3_Y));
}
