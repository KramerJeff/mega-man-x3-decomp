#include "helpers.h"

ROUTINE(update_opening_clouds) {
    uint8_t index = 0u;
    if (obj8(g, OBJ_STATE) != 0u) {
        index = (uint8_t)g->y;
    } else {
        set_ram8(g, 0x1D0Au, 0x0Cu);
        set_ram8(g, WRAM_HEALTH_BAR_STATE, 4u);
        add_obj8(g, OBJ_STATE, 1);
        uint16_t own_page = g->dp;
        g->dp = 0u;
        set_ram8(g, WRAM_DRAW_COUNTS + 10u, 0x64u);
        start_load_graphics_set_long(g);
        g->dp = own_page;
        set_ram8(g, WRAM_COLOUR_SELECT, 2u);
        set_ram8(g, WRAM_COLOUR_MATH, 0x7Fu);
        set_ram8(g, WRAM_MAIN_LAYERS, 0x13u);
        set_ram8(g, WRAM_SUB_LAYERS, 4u);
        set_ram8(g, WRAM_BG3_MAP, 9u);
        g->y = 0x00B0u;
        load_palette_set(g);
        index = (uint8_t)g->y;
    }
    uint16_t camera_target_min_x = ram16(g, WRAM_CAMERA_TARGET_MIN_X);
    set_ram16(g, WRAM_CAMERA_TARGET_MIN_X, camera_target_min_x + 2u);
    if (((uint16_t)(camera_target_min_x + 0xF602u) & 0x8000u) != 0u) {
        add_ram16(g, WRAM_BG3_X, 12);
        g->y = index;
        return;
    }
    set_ram16(g, WRAM_CAMERA_TARGET_MIN_X, 0x0A00u);
    set_ram16(g, WRAM_CAMERA_TARGET_MAX_Y, 0x0400u);
    set_ram8(g, WRAM_BG3_MAP, 0x0Au);
    set_ram8(g, WRAM_COLOUR_SELECT, 0u);
    set_ram8(g, WRAM_COLOUR_MATH, 0u);
    set_ram8(g, WRAM_SUB_LAYERS, 0u);
    set_ram8(g, WRAM_BG3_X, 0u);
    set_ram8(g, WRAM_BG3_X + 1u, 0u);
    set_ram8(g, WRAM_BG3_Y, 0u);
    set_ram8(g, WRAM_BG3_Y + 1u, 0u);
    g->y = index;
    remove_and_respawn(g);
}
