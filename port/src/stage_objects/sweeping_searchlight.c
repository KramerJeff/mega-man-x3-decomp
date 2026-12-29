#include "helpers.h"
#include "enemy_shots/cx4.h"

#define WH0 0x2126u
#define WH1 0x2127u
#define TMW 0x212Eu
#define TSW 0x212Fu

static void set_screen_windows(Game *g) {
    reg_write8(g, TMW, 0x17u);
    set_ram8(g, WRAM_WINDOW_MAIN, 0x17u);
    reg_write8(g, TSW, 0x13u);
    set_ram8(g, WRAM_WINDOW_SUB, 0x13u);
}

ROUTINE(update_sweeping_searchlight) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: sweeping_searchlight_start(g); break;
    case 2u: sweeping_searchlight_open(g); break;
    case 4u: sweeping_searchlight_run(g); break;
    default: break;
    }
}

ROUTINE(sweeping_searchlight_start) {
    if (ram8(g, WRAM_SCENE_VARS + 3u) != 0u) {
        remove_and_respawn(g);
        return;
    }
    set_ram8(g, WRAM_SCENE_VARS + 3u, 1u);
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0u);
    uint8_t own_bank = g->db;
    copy_bytes(g, 0x000000u + 0x08EDu, 0x060000u + (uint16_t)SWEEPING_SEARCHLIGHT_START_DATA, 0x000Eu);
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
    set_obj16(g, OBJ_WEAKNESS, rom16(g, SWEEPING_SEARCHLIGHT_START_DATA_2 + (uint16_t)(obj8(g, OBJ_PARAM) << 2)));
    set_obj16(g, OBJ_PROBE_Y, rom16(g, SWEEPING_SEARCHLIGHT_START_DATA_3 + (uint16_t)(obj8(g, OBJ_PARAM) << 2)));
    set_obj16(g, OBJ_WALL_TILE, rom16(g, SWEEPING_SEARCHLIGHT_START_DATA_3 + (uint16_t)(obj8(g, OBJ_PARAM) << 2)) - ram16(g, WRAM_BACK_LAYER_Y));
    set_ram16(g, WRAM_PALETTE, 0x4FDEu);
    set_obj8(g, OBJ_CONTACT, ram8(g, WRAM_SECTION_DATA));
    set_obj8(g, OBJ_STATE, 2u);
    g->y = 0x00FBu;
}

ROUTINE(sweeping_searchlight_open) {
    set_ram8(g, 0x08EDu, 0u);
    set_ram8(g, 0x08F4u, 0u);
    reg_write8(g, TMW, 2u);
    set_ram8(g, WRAM_WINDOW_MAIN, 2u);
    reg_write8(g, WH0, 0xFFu);
    reg_write8(g, WH1, 0u);
    set_obj8(g, OBJ_DAMAGE, 0u);
    set_obj8(g, OBJ_HEALTH, 0xFFu);
    set_obj8(g, OBJ_STATE, 4u);
}

ROUTINE(sweeping_searchlight_run) {
    if (ram8(g, WRAM_SECTION_DATA) == obj8(g, OBJ_CONTACT)) {
        set_obj8(g, OBJ_WALL_TILE, 0x60u - ram8(g, WRAM_BACK_LAYER_Y));
        if ((obj8(g, OBJ_WALL_TILE) & 0x80u) == 0u) {
            sweeping_searchlight_swing(g);
            sweeping_searchlight_set_window(g);
            sweeping_searchlight_build_beam(g);
            searchlight_load_lines(g);
            set_ram8(g, 0x08EDu, 1u);
            set_ram8(g, 0x08F4u, 1u);
            set_ram8(g, WRAM_MESSAGE_STATE, 0x80u);
            return;
        }
    }
    set_ram8(g, WRAM_SCENE_VARS + 3u, 0u);
    hide_searchlight(g);
    remove_and_respawn(g);
}

ROUTINE(sweeping_searchlight_swing) {
    if ((ram8(g, WRAM_PLAYER_HEALTH) & 0x7Fu) != 0u) {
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
}

ROUTINE(searchlight_show_long_unused) {
    sweeping_searchlight_set_window(g);
}

ROUTINE(sweeping_searchlight_set_window) {
    if (obj8(g, OBJ_FLOOR_SNAP_OFF) != 3u) {
        add_obj8(g, OBJ_FLOOR_SNAP_OFF, 1);
        return;
    }
    set_ram8(g, WRAM_WINDOW_BG12, 0x20u);
    set_ram8(g, WRAM_WINDOW_BG34, 0u);
    set_ram8(g, WRAM_WINDOW_OBJ, 0u);
    set_ram8(g, WRAM_COLOUR_SELECT, (ram8(g, WRAM_COLOUR_SELECT) & 3u) | 0x82u);
    set_ram8(g, WRAM_COLOUR_MATH, ram8(g, WRAM_COLOUR_MATH) | 0x23u);
}

ROUTINE(sweeping_searchlight_build_beam) {
    reg_write16(g, 0x7F8Cu, obj8(g, OBJ_DAMAGE) - 0x0010u);
    reg_write16(g, 0x7F8Fu, obj8(g, OBJ_DAMAGE) + 0x0010u);
    reg_write16(g, 0x7F92u, 0u);
    sweeping_searchlight_draw_with_cx4(g);
}

ROUTINE(sweeping_searchlight_draw_with_cx4) {
    reg_write16(g, 0x7F80u, ram16(g, WRAM_BACK_LAYER_X));
    reg_write16(g, 0x7F83u, ram16(g, WRAM_BACK_LAYER_Y));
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

ROUTINE(hide_searchlight_long) {
    hide_searchlight(g);
}

ROUTINE(hide_searchlight) {
    set_ram8(g, WRAM_HDMA_CHANNELS + 28u, 0u);
    set_ram8(g, WRAM_HDMA_CHANNELS + 35u, 0u);
    set_ram8(g, WRAM_WINDOW_BG12, 0u);
    set_ram8(g, WRAM_WINDOW_BG34, 0u);
    set_ram8(g, WRAM_WINDOW_OBJ, 0u);
    set_ram8(g, WRAM_COLOUR_SELECT, (uint8_t)(ram8(g, WRAM_COLOUR_SELECT) & 0x0Fu));
    reg_write8(g, WH1, 0u);
    reg_write8(g, WH0, 0xFFu);
    set_screen_windows(g);
    set_ram8(g, WRAM_MESSAGE_STATE, (uint8_t)(ram8(g, WRAM_MESSAGE_STATE) & 0x7Fu));
    set_a8(g, 0x80u);
}

ROUTINE(copy_light_beam_windows_long) {
    copy_light_beam_windows(g);
}

static void copy_window_table(Game *g, uint32_t source, uint32_t target) {
    for (uint32_t i = 0u; i < 0xE2u; i++) {
        set_ram8(g, target + i, reg_read8(g, source + i));
    }
}

ROUTINE(copy_light_beam_windows) {
    bool odd = (ram16(g, WRAM_FRAME_COUNTER) & 1u) != 0u;
    copy_window_table(g, 0x6800u, odd ? 0x01E200u : 0x1E000u);
    copy_window_table(g, 0x6900u, odd ? 0x1E300u : 0x1E100u);
    uint32_t table = odd ? COPY_LIGHT_BEAM_WINDOWS_DATA_2 : COPY_LIGHT_BEAM_WINDOWS_DATA;
    for (uint32_t i = 0u; i < 14u; i++) {
        set_ram8(g, 0x095Cu + i, rom8(g, table + i));
    }
    g->a = 0xFFFFu;
    g->x = (uint8_t)(table + 14u);
    g->y = 0x6Au;
}

ROUTINE(searchlight_load_lines_long) {
    searchlight_load_lines(g);
}

ROUTINE(searchlight_load_lines) {
    uint8_t own_bank = g->db;
    uint8_t index_5 = 0u;
    if ((ram8(g, WRAM_FRAME_COUNTER) & 1u) != 0u) {
        copy_bytes(g, 0x000000u + 0x095Cu, 0x060000u + (uint16_t)COPY_LIGHT_BEAM_WINDOWS_DATA_2, 8u);
        g->db = 0u;
        uint8_t index_3 = 0u;
        uint8_t index_4 = obj8(g, OBJ_WALL_TILE) << 1;
        do {
            set_ram8(g, 0x1E200u + index_3, reg_read8(g, 0x6800u + index_4));
            set_ram8(g, 0x1E300u + index_3, reg_read8(g, 0x6900u + index_4));
            index_3 = index_3 + 1u;
            index_4 = index_4 - 1u;
        } while (index_3 != obj8(g, OBJ_WALL_TILE));
        index_5 = index_4;
    } else {
        copy_bytes(g, 0x000000u + 0x095Cu, 0x060000u + (uint16_t)COPY_LIGHT_BEAM_WINDOWS_DATA, 0x000Eu);
        g->db = 0u;
        uint8_t index = 0u;
        uint8_t index_2 = obj8(g, OBJ_WALL_TILE) << 1;
        do {
            set_ram8(g, 0x1E000u + index, reg_read8(g, 0x6800u + index_2));
            set_ram8(g, 0x1E100u + index, reg_read8(g, 0x6900u + index_2));
            index = index + 1u;
            index_2 = index_2 - 1u;
        } while (index != obj8(g, OBJ_WALL_TILE));
        index_5 = index_2;
    }
    g->db = own_bank;
    g->y = index_5;
}
