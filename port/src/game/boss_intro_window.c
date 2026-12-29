#include "engine/hardware.h"

#define FLASH_SOUND 0x2Bu

ROUTINE(boss_intro_build_window) {
    add_obj8(g, OBJ_PROBE_X, -1);
    uint8_t index = 0u;
    uint8_t index_2 = 0u;
    uint8_t value = 0u;
    if (obj8(g, OBJ_PROBE_X) < 0x80u) {
        value = obj8(g, OBJ_PROBE_X);
        index = 0u;
        index_2 = (uint8_t)g->y;
    } else {
        set_ram8(g, 0u, 0x17u);
        set_a8(g, obj8(g, OBJ_PROBE_X));
        g->x = 0u;
        boss_intro_window_long_line(g);
        value = (uint8_t)g->a;
        index = (uint8_t)g->x;
        index_2 = 0x17u;
    }
    set_ram8(g, WRAM_WINDOW_BOX_TABLE + index, value);
    set_ram8(g, WRAM_WINDOW_BOX_TABLE + 1u + index, 0x17u);
    add_obj8(g, OBJ_PROBE_Y, 1);
    add_obj8(g, OBJ_PROBE_Y, 1);
    uint8_t index_3 = 0u;
    uint8_t index_4 = 0u;
    uint8_t value_2 = 0u;
    if (obj8(g, OBJ_PROBE_Y) < 0x80u) {
        value_2 = obj8(g, OBJ_PROBE_Y);
        index_3 = index + 2u;
        index_4 = index_2;
    } else {
        set_ram8(g, 0u, 0x16u);
        set_a8(g, obj8(g, OBJ_PROBE_Y));
        g->x = (uint8_t)(index + 2u);
        boss_intro_window_long_line(g);
        value_2 = (uint8_t)g->a;
        index_3 = (uint8_t)g->x;
        index_4 = 0x16u;
    }
    set_ram8(g, WRAM_WINDOW_BOX_TABLE + index_3, value_2);
    set_ram8(g, WRAM_WINDOW_BOX_TABLE + 1u + index_3, 0x16u);
    uint8_t value_3 = (0xE0u - obj8(g, OBJ_PROBE_X)) - obj8(g, OBJ_PROBE_Y);
    uint8_t index_5 = 0u;
    uint8_t index_6 = 0u;
    if (value_3 < 0x80u) {
        index_5 = index_3 + 2u;
        index_6 = index_4;
    } else {
        set_ram8(g, 0u, 0x17u);
        set_a8(g, value_3);
        g->x = (uint8_t)(index_3 + 2u);
        boss_intro_window_long_line(g);
        index_5 = (uint8_t)g->x;
        index_6 = 0x17u;
    }
    set_ram8(g, WRAM_WINDOW_BOX_TABLE + index_5, obj8(g, OBJ_PROBE_X));
    set_ram8(g, WRAM_WINDOW_BOX_TABLE + 1u + index_5, 0x17u);
    set_ram8(g, WRAM_WINDOW_BOX_TABLE + (uint8_t)(index_5 + 2u), 0u);
    g->y = index_6;
}

ROUTINE(boss_intro_window_long_line) {
    set_ram8(g, WRAM_WINDOW_BOX_TABLE + g->x, 0x7Fu);
    set_ram8(g, WRAM_WINDOW_BOX_TABLE + 1u + g->x, ram8(g, 0u));
    set_a8(g, (uint8_t)g->a - 0x7Fu);
    g->x = (uint8_t)((uint8_t)g->x + 2u);
}

ROUTINE(boss_intro_nothing) {
    (void)g;
}

ROUTINE(boss_intro_nothing_2) {
    (void)g;
}

ROUTINE(spawn_boss_intro_pieces) {
    uint16_t second = g->y;
    do {
        add_ram8(g, 1u, -1);
        find_enemy_slot(g);
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x69u);
        set_near8(g, g->x + OBJ_PARAM, ram8(g, 1u));
        set_near8(g, g->x + OBJ_STATE, 0u);
        set_near8(g, g->x + OBJ_SUB_STATE, 0u);
        set_near8(g, g->x + OBJ_STEP, 0u);
    } while (ram8(g, 1u) != ram8(g, 0u));
    g->y = (uint8_t)second;
}

ROUTINE(spawn_boss_intro_effect) {
    find_effect_slot(g);
    set_near8(g, g->x, near8(g, g->x) + 1u);
    set_near8(g, g->x + OBJ_TYPE, 0x1Du);
    set_near8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR) & 0x31u);
    set_near8(g, g->x + OBJ_STATE, 0u);
    set_near8(g, g->x + OBJ_SUB_STATE, 0u);
    set_near8(g, g->x + OBJ_STEP, 0u);
    set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X));
    set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y));
    set_near16(g, g->x + OBJ_Y_ACCEL, g->dp);
    set_obj16(g, OBJ_Y_ACCEL, g->x);
}

ROUTINE(remove_boss_intro_effect) {
    set_near16(g, obj16(g, OBJ_Y_ACCEL), 0u);
    set_near16(g, obj16(g, OBJ_Y_ACCEL) + OBJ_SUB_STATE, 0u);
}

ROUTINE(boss_intro_nothing_3) {
    (void)g;
}

ROUTINE(boss_intro_nothing_4) {
    (void)g;
}

ROUTINE(boss_intro_set_flash) {
    set_ram8(g, WRAM_FIXED_RED, obj8(g, 0x35u));
    set_ram8(g, WRAM_FIXED_GREEN, obj8(g, 0x35u));
    set_ram8(g, WRAM_FIXED_BLUE, obj8(g, 0x35u));
}

ROUTINE(load_boss_intro_first_palette) {
    uint8_t own_bank = g->db;
    copy_bytes(g, 0x000000u + 0x0320u, 0x0C0000u + (uint16_t)LOAD_BOSS_INTRO_FIRST_PALETTE_DATA, 0x0020u);
    g->db = 0u;
    g->db = own_bank;
    add_ram8(g, WRAM_PALETTE_DIRTY, 1);
}

ROUTINE(load_boss_intro_second_palette) {
    uint8_t own_bank = g->db;
    copy_bytes(g, 0x000000u + 0x0340u, 0x0C0000u + (uint16_t)LOAD_BOSS_INTRO_SECOND_PALETTE_DATA, 0x0020u);
    g->db = 0u;
    g->db = own_bank;
    add_ram8(g, WRAM_PALETTE_DIRTY, 1);
    g->y = 0x0060u;
}

ROUTINE(boss_intro_nothing_5) {
    (void)g;
}

ROUTINE(play_boss_intro_flash_sound) {
    set_obj16(g, OBJ_X, (g->a & 0xFFu) != 0u ? 0xFFu : 0u);
    set_ram16(g, WRAM_PLAYER_X, 0x80u);
    play_sound_here(g, FLASH_SOUND);
}
