#include "helpers.h"

ROUTINE(direction_to_player) {
    set_ram16(g, 0u, obj16(g, OBJ_X));
    set_ram16(g, 2u, obj16(g, OBJ_Y));
    set_ram16(g, 4u, ram16(g, WRAM_PLAYER_X));
    set_ram16(g, 6u, ram16(g, WRAM_PLAYER_Y));
    uint16_t own_page = g->dp;
    g->dp = 0u;
    set_ram16(g, 8u, ram16(g, 4u) - ram16(g, 0u));
    uint8_t index = 0u;
    if ((ram16(g, 8u) & 0x8000u) == 0u) {
        index = 0u;
    } else {
        set_ram16(g, 8u, 0u - ram16(g, 8u));
        index = 0x20u;
    }
    set_ram16(g, 0x0Au, ram16(g, 2u) - ram16(g, 6u));
    uint8_t index_2 = 0u;
    if ((ram16(g, 0x0Au) & 0x8000u) == 0u) {
        index_2 = index;
    } else {
        set_ram16(g, 0x0Au, 0u - ram16(g, 0x0Au));
        index_2 = index + 0x0010u;
    }
    uint16_t value_2 = ram16(g, 0x0Au);
    uint8_t index_3 = 0u;
    if (value_2 >= ram16(g, 8u)) {
        index_3 = index_2;
    } else {
        set_ram16(g, 0x0Au, ram16(g, 8u));
        set_ram16(g, 8u, value_2);
        index_3 = index_2 + 8u;
    }
    set_ram16(g, 8u, ram16(g, 8u) << 3);
    set_ram16(g, 0x0Cu, ram16(g, 0x0Au) << 1);
    uint8_t index_4 = index_3;
    uint8_t index_5 = 4u;
    uint8_t index_6 = 0u;
    uint8_t index_7 = 0u;
    uint16_t value = 0u;
    for (;;) {
        if (ram16(g, 0x0Au) >= ram16(g, 8u)) {
            value = ram16(g, 0x0Au);
            index_6 = index_4;
            index_7 = index_5;
            break;
        }
        set_ram16(g, 0x0Au, ram16(g, 0x0Au) + ram16(g, 0x0Cu));
        index_4 = index_4 + 1u;
        index_5 = index_5 - 1u;
        if (index_5 == 0u) {
            value = ram16(g, 0x0Au);
            index_6 = index_4;
            index_7 = index_5;
            break;
        }
    }
    g->dp = own_page;
    g->a = (high_byte(value) << 8) | rom8(g, DIRECTION_BETWEEN_DATA + index_6);
    g->y = index_7;
}

ROUTINE(direction_between) {
    uint16_t own_page = g->dp;
    g->dp = 0u;
    set_ram16(g, 8u, ram16(g, 4u) - ram16(g, 0u));
    uint8_t index = 0u;
    if ((ram16(g, 8u) & 0x8000u) == 0u) {
        index = 0u;
    } else {
        set_ram16(g, 8u, 0u - ram16(g, 8u));
        index = 0x20u;
    }
    set_ram16(g, 0x0Au, ram16(g, 2u) - ram16(g, 6u));
    uint8_t index_2 = 0u;
    if ((ram16(g, 0x0Au) & 0x8000u) == 0u) {
        index_2 = index;
    } else {
        set_ram16(g, 0x0Au, 0u - ram16(g, 0x0Au));
        index_2 = index + 0x0010u;
    }
    uint16_t value_2 = ram16(g, 0x0Au);
    uint8_t index_3 = 0u;
    if (value_2 >= ram16(g, 8u)) {
        index_3 = index_2;
    } else {
        set_ram16(g, 0x0Au, ram16(g, 8u));
        set_ram16(g, 8u, value_2);
        index_3 = index_2 + 8u;
    }
    set_ram16(g, 8u, ram16(g, 8u) << 3);
    set_ram16(g, 0x0Cu, ram16(g, 0x0Au) << 1);
    uint8_t index_4 = index_3;
    uint8_t index_5 = 4u;
    uint8_t index_6 = 0u;
    uint8_t index_7 = 0u;
    uint16_t value = 0u;
    for (;;) {
        if (ram16(g, 0x0Au) >= ram16(g, 8u)) {
            value = ram16(g, 0x0Au);
            index_6 = index_4;
            index_7 = index_5;
            break;
        }
        set_ram16(g, 0x0Au, ram16(g, 0x0Au) + ram16(g, 0x0Cu));
        index_4 = index_4 + 1u;
        index_5 = index_5 - 1u;
        if (index_5 == 0u) {
            value = ram16(g, 0x0Au);
            index_6 = index_4;
            index_7 = index_5;
            break;
        }
    }
    g->dp = own_page;
    g->a = (high_byte(value) << 8) | rom8(g, DIRECTION_BETWEEN_DATA + index_6);
    g->y = index_7;
}
