#include "helpers.h"

ROUTINE(run_opening_searchlight) {
    uint16_t own_page = g->dp;
    g->dp = 0x1518u;
    switch (obj8(g, OBJ_STATE)) {
    case 0u: opening_searchlight_start(g); break;
    case 2u: opening_searchlight_show(g); break;
    case 4u: opening_searchlight_run(g); break;
    default: break;
    }
    g->dp = own_page;
}

ROUTINE(opening_searchlight_start) {
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0u);
    uint8_t own_bank = g->db;
    copy_bytes(g, 0x000000u + 0x08E6u, 0x060000u + (uint16_t)OPENING_SEARCHLIGHT_START_DATA, 0x000Eu);
    g->db = 0u;
    g->db = own_bank;
    uint16_t index = 0x00FEu;
    do {
        set_ram16(g, 0x1E000u + index, 0xFFFFu);
        set_ram16(g, 0x1E200u + index, 0xFFFFu);
        set_ram16(g, 0x1E100u + index, 0u);
        set_ram16(g, 0x1E300u + index, 0u);
        index = index - 2u;
    } while ((index & 0x8000u) == 0u);
    set_obj16(g, OBJ_LAST_X, ram16(g, WRAM_BG2_X));
    set_obj16(g, OBJ_WEAKNESS, ram16(g, WRAM_BG2_X) + 0x0190u);
    set_obj16(g, OBJ_PROBE_Y, ram16(g, WRAM_BG2_Y) + 0x0060u);
    set_obj16(g, OBJ_WALL_TILE, 0x0060u);
    set_obj16(g, OBJ_X_SPEED, ram16(g, WRAM_BG2_X));
    set_obj16(g, OBJ_Y_SPEED, ram16(g, WRAM_BG2_X));
    set_ram8(g, WRAM_FIXED_RED, 0x1Eu);
    set_ram8(g, WRAM_FIXED_GREEN, 0x1Eu);
    set_ram8(g, WRAM_FIXED_BLUE, 0x13u);
    set_obj8(g, OBJ_STATE, 2u);
    g->y = 0x00F4u;
}

ROUTINE(opening_searchlight_show) {
    set_ram8(g, 0x08E6u, 0u);
    set_ram8(g, 0x08EDu, 0u);
    set_ram8(g, 0x08F4u, 0u);
    reg_write8(g, WH2, 0xFFu);
    reg_write8(g, WH3, 0u);
    set_ram8(g, WRAM_WINDOW_OBJ, ram8(g, WRAM_WINDOW_OBJ) | 0x80u);
    set_obj8(g, OBJ_DAMAGE, 0u);
    set_obj8(g, OBJ_HEALTH, 0xFFu);
    set_obj8(g, OBJ_STATE, 4u);
    set_ram8(g, WRAM_WINDOW_MAIN, 0x17u);
    set_ram8(g, WRAM_WINDOW_SUB, 0x17u);
    reg_write8(g, TMW, 0x17u);
    reg_write8(g, TSW, 0x17u);
    set_ram8(g, WRAM_COLOUR_SELECT, 0x10u);
    reg_write8(g, CGWSEL, 0x10u);
    set_ram8(g, WRAM_COLOUR_MATH, 0x42u);
    reg_write8(g, CGADSUB, 0x42u);
}

ROUTINE(opening_searchlight_run) {
    opening_searchlight_swing(g);
    opening_searchlight_set_edges(g);
    opening_searchlight_load_lines(g);
    if (obj8(g, OBJ_FLOOR_SNAP_OFF) == 0u) {
        add_obj8(g, OBJ_FLOOR_SNAP_OFF, 1);
        return;
    }
    set_ram8(g, 0x08E6u, 1u);
    set_ram8(g, 0x08EDu, 1u);
}

ROUTINE(opening_searchlight_swing) {
    set_obj8(g, OBJ_DAMAGE, obj8(g, OBJ_DAMAGE) + obj8(g, OBJ_HEALTH));
    if ((obj8(g, OBJ_DAMAGE) & 0x80u) == 0u) {
        if ((int8_t)(obj8(g, OBJ_DAMAGE) - 0x60u) < 0) {
            return;
        }
    } else if (obj8(g, OBJ_DAMAGE) >= 0xA0u) {
        return;
    }
    set_obj8(g, OBJ_HEALTH, 0u - obj8(g, OBJ_HEALTH));
}

ROUTINE(opening_searchlight_set_edges) {
    reg_write16(g, 0x7F8Cu, obj8(g, OBJ_DAMAGE) - 0x0010u);
    reg_write16(g, 0x7F8Fu, obj8(g, OBJ_DAMAGE) + 0x0010u);
    reg_write16(g, 0x7F92u, 0u);
    opening_searchlight_build(g);
}

ROUTINE(opening_searchlight_build) {
    if (ram16(g, WRAM_BG2_X) != obj16(g, OBJ_Y_SPEED)) {
        set_obj16(g, OBJ_Y_SPEED, ram16(g, WRAM_BG2_X));
        add_obj16(g, OBJ_X_SPEED, 1);
    }
    reg_write16(g, 0x7F80u, obj16(g, OBJ_X_SPEED));
    reg_write16(g, 0x7F83u, ram16(g, WRAM_BG2_Y));
    reg_write16(g, 0x7F86u, obj16(g, OBJ_WEAKNESS));
    reg_write16(g, 0x7F89u, obj16(g, OBJ_PROBE_Y));
    uint8_t index = 0x12u;
    do {
        reg_write8(g, 0x7F82u + index, 0u);
        index = index - 3u;
    } while ((index & 0x80u) == 0u);
    set_a8(g, 2u);
    g->y = 0x0022u;
    cx4_run(g);
}

ROUTINE(opening_searchlight_load_lines) {
    uint8_t own_bank = g->db;
    uint8_t index_5 = 0u;
    if ((ram8(g, WRAM_TASK_FRAMES) & 1u) != 0u) {
        copy_bytes(g, 0x000000u + 0x0972u, 0x060000u + (uint16_t)OPENING_SEARCHLIGHT_LOAD_LINES_DATA_2, 8u);
        g->db = 0u;
        uint8_t index_3 = 0u;
        uint8_t index_4 = obj8(g, OBJ_WALL_TILE) << 1;
        do {
            set_ram8(g, 0x1E200u + index_3, reg_read8(g, 0x6800u + index_4));
            set_ram8(g, 0x1E300u + index_3, reg_read8(g, 0x6900u + index_4));
            index_3 = index_3 + 1u;
            index_4 = index_4 - 1u;
        } while (index_4 != 0u);
        index_5 = index_4;
    } else {
        copy_bytes(g, 0x000000u + 0x0972u, 0x060000u + (uint16_t)OPENING_SEARCHLIGHT_LOAD_LINES_DATA, 8u);
        g->db = 0u;
        uint8_t index = 0u;
        uint8_t index_2 = obj8(g, OBJ_WALL_TILE) << 1;
        do {
            set_ram8(g, 0x1E000u + index, reg_read8(g, 0x6800u + index_2));
            set_ram8(g, 0x1E100u + index, reg_read8(g, 0x6900u + index_2));
            index = index + 1u;
            index_2 = index_2 - 1u;
        } while (index_2 != 0u);
        index_5 = index_2;
    }
    g->db = own_bank;
    g->y = index_5;
}
