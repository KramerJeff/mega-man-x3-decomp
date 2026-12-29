#include "helpers.h"

ROUTINE(clear_spawn_flags) {
    for (uint32_t i = 0; i < 0x400u; i += 2u) {
        set_ram16(g, WRAM_SPAWN_FLAGS + i, 0u);
    }
    g->x = 0xFEu;
}

ROUTINE(build_spawn_columns) {
    uint16_t own_page = g->dp;
    uint8_t own_bank = g->db;
    g->dp = 0u;
    g->db = 0x3Cu;
    set_ram16(g, 0x10u, rom16(g, STAGE_SPAWN_LISTS + (uint8_t)(ram8(g, WRAM_STAGE) << 1)));
    set_ram16(g, 0x14u, 0xF800u);
    set_ram16(g, 0x18u, 0xFA02u);
    set_ram16(g, 0u, 0u);
    add_ram16(g, 0u, -1);
    uint8_t own_bank_2 = 0u;
    uint16_t value_2 = 0u;
    uint8_t value_3 = 0u;
    uint16_t value_4 = 0u;
    for (;;) {
        uint16_t value = mem16(g, 0x3C0000u + (uint32_t)ram16(g, 0x10u));
        set_ram16(g, 2u, mem8(g, 0x3C0000u + (uint32_t)ram16(g, 0x10u)));
        add_ram16(g, 0x10u, 1);
        if ((uint8_t)value == ram16(g, 0u)) {
            break;
        }
        g->db = 0x7Eu;
        do {
            set_mem16(g, 0x7E0000u + (uint32_t)ram16(g, 0x14u), ram16(g, 0x18u));
            add_ram16(g, 0x14u, 1);
            add_ram16(g, 0x14u, 1);
            add_ram16(g, 0u, 1);
        } while (ram16(g, 0u) != ram16(g, 2u));
        g->db = 0x3Cu;
        do {
            value_2 = ram16(g, 0x10u);
            set_ram16(g, 4u, mem8(g, 0x3C0000u + (uint32_t)ram16(g, 0x10u)));
            add_ram16(g, 0x10u, 1);
            set_ram16(g, 6u, mem16(g, 0x3C0000u + (uint32_t)ram16(g, 0x10u)));
            add_ram16(g, 0x10u, 1);
            add_ram16(g, 0x10u, 1);
            own_bank_2 = g->db;
            g->db = 0x7Eu;
            if (mem8(g, 0x7E0000u + (uint32_t)ram16(g, 0x18u)) != 0x87u) {
                set_mem16(g, 0x7E0000u + (uint32_t)ram16(g, 0x18u), 0u);
            }
            add_ram16(g, 0x18u, 1);
            set_mem16(g, 0x7E0000u + (uint32_t)ram16(g, 0x18u), ram16(g, 6u));
            add_ram16(g, 0x18u, 1);
            add_ram16(g, 0x18u, 1);
            set_mem16(g, 0x7E0000u + (uint32_t)ram16(g, 0x18u), value_2);
            add_ram16(g, 0x18u, 1);
            add_ram16(g, 0x18u, 1);
            g->db = own_bank_2;
            add_ram16(g, 0x10u, 1);
            add_ram16(g, 0x10u, 1);
            add_ram16(g, 0x10u, 1);
            value_4 = mem16(g, 0x3C0000u + (uint32_t)ram16(g, 0x10u));
            add_ram16(g, 0x10u, 1);
            value_3 = value_4 & 0x80u;
        } while (value_3 == 0u);
    }
    g->db = 0x7Eu;
    do {
        set_mem16(g, 0x7E0000u + (uint32_t)ram16(g, 0x14u), ram16(g, 0x18u));
        add_ram16(g, 0x14u, 1);
        add_ram16(g, 0x14u, 1);
        add_ram16(g, 0u, 1);
    } while (ram16(g, 0u) != 0x0100u);
    g->dp = own_page;
    g->db = own_bank;
}

ROUTINE(spawn_on_scroll) {
    uint16_t own_page = g->dp;
    g->dp = 0u;
    if (((uint16_t)(ram16(g, WRAM_CAMERA_LAST_X) - ram16(g, WRAM_CAMERA_X)) & 0x8000u) != 0u) {
        set_ram16(g, 0u, ram16(g, WRAM_CAMERA_LAST_X) & 0xFFE0u);
        if ((ram16(g, WRAM_CAMERA_X) & 0xFFE0u) == ram16(g, 0u)) {
            if (ram16(g, WRAM_CAMERA_Y) != ram16(g, WRAM_CAMERA_LAST_Y)) {
                if (((uint16_t)(ram16(g, WRAM_CAMERA_Y) - ram16(g, WRAM_CAMERA_LAST_Y)) & 0x8000u) == 0u) {
                    set_ram16(g, 2u, ram16(g, WRAM_CAMERA_Y) + 0x00F0u);
                    set_ram16(g, 4u, 0x0020u);
                } else {
                    set_ram16(g, 2u, ram16(g, WRAM_CAMERA_Y) - 0x0020u);
                    set_ram16(g, 4u, 0x0020u);
                }
                set_ram16(g, 0u, ram16(g, WRAM_CAMERA_X) - 0x0020u);
                set_ram16(g, 6u, 0x000Au);
                do {
                    spawn_column(g);
                    add_ram16(g, 0u, 32);
                    add_ram16(g, 6u, -1);
                } while (ram16(g, 6u) != 0u);
            }
            g->dp = own_page;
            return;
        }
        set_ram16(g, 0u, ram16(g, WRAM_CAMERA_X) + 0x0100u);
    } else {
        set_ram16(g, 0u, ram16(g, WRAM_CAMERA_LAST_X) & 0xFFE0u);
        if ((ram16(g, WRAM_CAMERA_X) & 0xFFE0u) == ram16(g, 0u)) {
            if (ram16(g, WRAM_CAMERA_Y) != ram16(g, WRAM_CAMERA_LAST_Y)) {
                if (((uint16_t)(ram16(g, WRAM_CAMERA_Y) - ram16(g, WRAM_CAMERA_LAST_Y)) & 0x8000u) == 0u) {
                    set_ram16(g, 2u, ram16(g, WRAM_CAMERA_Y) + 0x00F0u);
                    set_ram16(g, 4u, 0x0020u);
                } else {
                    set_ram16(g, 2u, ram16(g, WRAM_CAMERA_Y) - 0x0020u);
                    set_ram16(g, 4u, 0x0020u);
                }
                set_ram16(g, 0u, ram16(g, WRAM_CAMERA_X) - 0x0020u);
                set_ram16(g, 6u, 0x000Au);
                do {
                    spawn_column(g);
                    add_ram16(g, 0u, 32);
                    add_ram16(g, 6u, -1);
                } while (ram16(g, 6u) != 0u);
            }
            g->dp = own_page;
            return;
        }
        set_ram16(g, 0u, ram16(g, WRAM_CAMERA_X));
    }
    set_ram16(g, 2u, ram16(g, WRAM_CAMERA_Y) - 0x0020u);
    set_ram16(g, 4u, 0x0120u);
    spawn_column(g);
    if (ram16(g, WRAM_CAMERA_Y) != ram16(g, WRAM_CAMERA_LAST_Y)) {
        if (((uint16_t)(ram16(g, WRAM_CAMERA_Y) - ram16(g, WRAM_CAMERA_LAST_Y)) & 0x8000u) == 0u) {
            set_ram16(g, 2u, ram16(g, WRAM_CAMERA_Y) + 0x00F0u);
            set_ram16(g, 4u, 0x0020u);
        } else {
            set_ram16(g, 2u, ram16(g, WRAM_CAMERA_Y) - 0x0020u);
            set_ram16(g, 4u, 0x0020u);
        }
        set_ram16(g, 0u, ram16(g, WRAM_CAMERA_X) - 0x0020u);
        set_ram16(g, 6u, 0x000Au);
        do {
            spawn_column(g);
            add_ram16(g, 0u, 32);
            add_ram16(g, 6u, -1);
        } while (ram16(g, 6u) != 0u);
    }
    g->dp = own_page;
}

ROUTINE(spawn_column) {
    uint8_t own_bank_2 = g->db;
    g->db = 0x7Eu;
    uint16_t index_3 = 0u;
    if ((ram16(g, 0u) & 0xE000u) == 0u) {
        set_ram16(g, 0x10u, ((ram16(g, 0u) & 0xFFE0u) >> 4) + 0xF800u);
        set_ram16(g, 0x14u, mem16(g, 0x7E0000u + (uint32_t)ram16(g, 0x10u)));
        add_ram16(g, 0x10u, 1);
        add_ram16(g, 0x10u, 1);
        set_ram16(g, 0x10u, mem16(g, 0x7E0000u + (uint32_t)ram16(g, 0x10u)));
        uint16_t value = ram16(g, 0x14u);
        uint16_t index = 0u;
        uint16_t index_2 = 0u;
        uint8_t own_bank = 0u;
        uint8_t own_bank_3 = 0u;
        for (;;) {
            if (value == ram16(g, 0x10u)) {
                index_3 = 1u;
                break;
            }
            if ((uint16_t)(mem16(g, 0x7E0000u + (uint32_t)ram16(g, 0x14u) + 1u) - ram16(g, 2u)) >= ram16(g, 4u)) {
                add_ram16(g, 0x14u, 5);
                value = ram16(g, 0x14u);
                continue;
            }
            for (;;) {
                if (mem8(g, 0x7E0000u + (uint32_t)ram16(g, 0x14u)) != 0u) {
                    index_2 = 1u;
                } else {
                    set_ram16(g, 0x18u, mem16(g, 0x7E0000u + (uint32_t)ram16(g, 0x14u) + 3u));
                    own_bank_3 = g->db;
                    g->db = 0x3Cu;
                    g->x = (mem8(g, 0x3C0000u + (uint32_t)ram16(g, 0x18u)) & 0x0Fu) << 1;
                    find_slot_by_kind(g);
                    if (!g->z) {
                        index = 3u;
                    } else {
                        own_bank = g->db;
                        g->db = 0x7Eu;
                        set_mem8(g, 0x7E0000u + (uint32_t)ram16(g, 0x14u), 1u);
                        g->db = own_bank;
                        set_near8(g, g->x + OBJ_Y, mem8(g, 0x3C0000u + (uint32_t)ram16(g, 0x18u) + 1u));
                        set_near8(g, g->x + OBJ_Y + 1u, mem8(g, 0x3C0000u + (uint32_t)ram16(g, 0x18u) + 2u));
                        set_near8(g, g->x + OBJ_TYPE, mem8(g, 0x3C0000u + (uint32_t)ram16(g, 0x18u) + 3u));
                        set_near8(g, g->x + OBJ_PARAM, mem8(g, 0x3C0000u + (uint32_t)ram16(g, 0x18u) + 4u));
                        set_near8(g, g->x + OBJ_X, mem8(g, 0x3C0000u + (uint32_t)ram16(g, 0x18u) + 5u));
                        set_near8(g, g->x + OBJ_X + 1u, mem8(g, 0x3C0000u + (uint32_t)ram16(g, 0x18u) + 6u) & 0x1Fu);
                        set_near8(g, g->x, near8(g, g->x) + 1u);
                        set_near16(g, g->x + OBJ_SPAWN_FLAG, ram16(g, 0x14u));
                        index = 6u;
                    }
                    g->db = own_bank_3;
                    index_2 = index;
                }
                add_ram16(g, 0x14u, 5);
                if (ram16(g, 0x14u) == ram16(g, 0x10u)) {
                    index_3 = index_2;
                    break;
                }
                if ((uint16_t)(mem16(g, 0x7E0000u + (uint32_t)ram16(g, 0x14u) + 1u) - ram16(g, 2u)) >= ram16(g, 4u)) {
                    index_3 = 1u;
                    break;
                }
            }
            break;
        }
    } else {
        index_3 = g->y;
    }
    g->db = own_bank_2;
    g->y = index_3;
}

ROUTINE(check_on_screen) {
    bool on = (uint16_t)(obj16(g, OBJ_X) - ram16(g, WRAM_CAMERA_X) + 0x20u) < 0x140u &&
              (uint16_t)(obj16(g, OBJ_Y) - ram16(g, WRAM_CAMERA_Y)) < 0xF2u;
    set_a8(g, on ? 1u : 0u);
}
