#include "engine/hardware.h"

#define QUEUE_PLACE 0x1Eu
#define WIDEST_PAN 0x7F

static uint8_t add_to_queue(Game *g, uint8_t command, uint8_t value) {
    uint8_t at = ram8(g, WRAM_SOUND_QUEUE_END);
    set_ram8(g, WRAM_SOUND_QUEUE + at, command);
    set_ram8(g, WRAM_SOUND_QUEUE + 1u + at, value);
    at = (uint8_t)(at + 2u);
    set_ram8(g, WRAM_SOUND_QUEUE_END, at & QUEUE_PLACE);
    return at;
}

static int pan_from_player(const Game *g) {
    int pan = (int16_t)(uint16_t)(obj16(g, OBJ_X) - ram16(g, WRAM_PLAYER_X)) >> 1;
    return pan > WIDEST_PAN ? WIDEST_PAN : pan < -WIDEST_PAN ? -WIDEST_PAN : pan;
}

ROUTINE(sound_queue_at_object_long) {
    add_to_queue(g, (uint8_t)g->a, (uint8_t)pan_from_player(g));
    g->n = (g->x > 0xFFu ? g->x & 0x8000u : g->x & 0x80u) != 0u;
    set_a8(g, ram8(g, WRAM_SOUND_QUEUE_END));
}

ROUTINE(sound_queue_centred_long) {
    add_to_queue(g, (uint8_t)g->a, 0u);
    set_a8(g, ram8(g, WRAM_SOUND_QUEUE_END));
}

ROUTINE(load_palette_set_at) {
    uint16_t own_page = g->dp;
    set_ram16(g, 2u, g->x);
    set_ram8(g, 3u, 0u);
    set_ram8(g, 2u, ram8(g, 2u) << 1);
    g->dp = 0u;
    set_ram8(g, 0x10u, rom8(g, LOAD_PALETTE_SET_DATA + g->y));
    set_ram8(g, 0x11u, rom8(g, LOAD_PALETTE_SET_DATA + 1u + g->y));
    set_ram8(g, 0x16u, 0x0Cu);
    set_ram8(g, 1u, 0u);
    uint8_t value = high_byte(g->a);
    uint16_t index = g->x;
    uint16_t value_3 = 0u;
    while (mem8(g, 0x060000u + (uint32_t)ram16(g, 0x10u) + 0u) != 0u) {
        set_ram8(g, 0u, mem8(g, 0x060000u + (uint32_t)ram16(g, 0x10u) + 0u));
        set_ram16(g, 0x14u, mem16(g, 0x060000u + (uint32_t)ram16(g, 0x10u) + 1u));
        uint16_t value_2 = (mem8(g, 0x060000u + (uint32_t)ram16(g, 0x10u) + 3u) << 1) + ram16(g, 2u);
        set_ram16(g, 0x10u, (ram16(g, 0x10u) + 4u) + (((uint32_t)(uint16_t)(mem8(g, 0x060000u + (uint32_t)ram16(g, 0x10u) + 3u) << 1) + ram16(g, 2u) > 0xFFFFu) ? 1u : 0u));
        uint16_t index_2 = value_2;
        uint16_t index_3 = 0u;
        for (;;) {
            value_3 = mem16(g, ram24(g, 0x14u) + index_3);
            set_ram16(g, WRAM_PALETTE + index_2, value_3);
            add_ram16(g, 0u, -1);
            index_2 = index_2 + 2u;
            if (ram16(g, 0u) == 0u) {
                break;
            }
            index_3 = index_3 + 2u;
        }
        value = high_byte(value_3);
        index = index_2;
    }
    set_ram8(g, WRAM_PALETTE_DIRTY, 1u);
    g->dp = own_page;
    g->a = (value << 8) | 1u;
    g->x = (uint8_t)index;
    g->y = 0u;
}

ROUTINE(load_palette_set) {
    uint16_t own_page = g->dp;
    set_ram8(g, 2u, 0u);
    set_ram8(g, 3u, 0u);
    g->dp = 0u;
    set_ram8(g, 0x10u, rom8(g, LOAD_PALETTE_SET_DATA + g->y));
    set_ram8(g, 0x11u, rom8(g, LOAD_PALETTE_SET_DATA + 1u + g->y));
    set_ram8(g, 0x16u, 0x0Cu);
    set_ram8(g, 1u, 0u);
    uint8_t value = high_byte(g->a);
    uint16_t index = g->x;
    uint16_t value_3 = 0u;
    while (mem8(g, 0x060000u + (uint32_t)ram16(g, 0x10u) + 0u) != 0u) {
        set_ram8(g, 0u, mem8(g, 0x060000u + (uint32_t)ram16(g, 0x10u) + 0u));
        set_ram16(g, 0x14u, mem16(g, 0x060000u + (uint32_t)ram16(g, 0x10u) + 1u));
        uint16_t value_2 = (mem8(g, 0x060000u + (uint32_t)ram16(g, 0x10u) + 3u) << 1) + ram16(g, 2u);
        set_ram16(g, 0x10u, (ram16(g, 0x10u) + 4u) + (((uint32_t)(uint16_t)(mem8(g, 0x060000u + (uint32_t)ram16(g, 0x10u) + 3u) << 1) + ram16(g, 2u) > 0xFFFFu) ? 1u : 0u));
        uint16_t index_2 = value_2;
        uint16_t index_3 = 0u;
        for (;;) {
            value_3 = mem16(g, ram24(g, 0x14u) + index_3);
            set_ram16(g, WRAM_PALETTE + index_2, value_3);
            add_ram16(g, 0u, -1);
            index_2 = index_2 + 2u;
            if (ram16(g, 0u) == 0u) {
                break;
            }
            index_3 = index_3 + 2u;
        }
        value = high_byte(value_3);
        index = index_2;
    }
    set_ram8(g, WRAM_PALETTE_DIRTY, 1u);
    g->dp = own_page;
    g->a = (value << 8) | 1u;
    g->x = (uint8_t)index;
    g->y = 0u;
}
