#ifndef MMX3_EFFECTS_WATER_COMMON_H
#define MMX3_EFFECTS_WATER_COMMON_H

#include "common.h"

#define WATER_TILE 0x0Eu
#define WATER_SURFACE_TILE 0x0Du

static inline void water_tile_below(Game *g, uint16_t offset) {
    uint16_t page = g->dp;
    set_ram16(g, 0x0000u, obj16(g, OBJ_X));
    set_ram16(g, 0x0002u, (uint16_t)(obj16(g, OBJ_Y) - offset));
    g->dp = 0u;
    block_address_front_long(g);
    g->y = ram16(g, WRAM_BLOCK_MAP + g->x);
    set_ram16(g, 0x0010u, ram16(g, WRAM_COLLISION_TABLE));
    set_ram16(g, 0x0012u, ram16(g, WRAM_COLLISION_TABLE + 2u));
    g->a = mem8(g, ram24(g, 0x0010u) + g->y);
    g->dp = page;
    narrow_index(g);
}

#endif
