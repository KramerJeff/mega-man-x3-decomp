#include "effects/common.h"

#define SPLIT_PHASE OBJ_GROUP
#define SPLIT_TABLE OBJ_ANIM_STEP
#define SPLIT_OFFSET OBJ_Y_SPEED
#define SPLIT_SCROLL 0x1E5Du
#define SPLIT_ENABLE (WRAM_HDMA_CHANNELS + 14u)

static void put_split(Game *g, uint8_t at, uint16_t value) {
    set_ram16(g, 0x10000u + (uint32_t)obj16(g, SPLIT_TABLE) + at, value);
}

static uint16_t halved_offset(Game *g) {
    uint16_t offset = (uint16_t)(obj16(g, SPLIT_OFFSET) >> 1);
    set_obj16(g, SPLIT_OFFSET, offset);
    return offset;
}

ROUTINE(parallax_split_swap_table) {
    g->x = (obj8(g, SPLIT_PHASE) & 1u) ? 0xD000u : 0xD200u;
    set_obj16(g, SPLIT_TABLE, g->x);
    set_ram16(g, WRAM_HDMA_CHANNELS + 17u, g->x);
}

ROUTINE(parallax_split_build_table) {
    set_obj16(g, SPLIT_OFFSET, (uint16_t)(ram16(g, SPLIT_SCROLL) >> 1));
    uint8_t at = 0u;
    for (uint8_t line = 0; line < 7u; line++) {
        put_split(g, at, rom8(g, PARALLAX_SPLIT_BUILD_TABLE_DATA + line));
        at++;
        put_split(g, at, halved_offset(g));
        at = (uint8_t)(at + 2u);
    }
    set_obj16(g, SPLIT_OFFSET, ram16(g, SPLIT_SCROLL));
    at = 0x21u;
    for (int line = 4; line >= 0; line--) {
        put_split(g, at, rom8(g, PARALLAX_SPLIT_BUILD_TABLE_DATA_2 + (uint32_t)line));
        at++;
        put_split(g, at, halved_offset(g));
        at = (uint8_t)(at - 4u);
    }
    put_split(g, 0x24u, 0u);
    g->x = 0xFFu;
    g->y = 0x24u;
}

ROUTINE(parallax_split_start) {
    list_same_effects(g);
    if ((uint8_t)g->y != 0u) {
        remove_object(g);
        return;
    }
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, SPLIT_PHASE, 0u);
    for (uint32_t i = 0; i < 7u; i++) {
        set_ram8(g, 0x08DFu + i, table8(g, PARALLAX_SPLIT_START_DATA, (uint16_t)i));
    }
    set_ram16(g, WRAM_PICTURE_TILEMAP + 1u, 0u);
    set_ram16(g, 0x01D201u, 0u);
    set_ram16(g, WRAM_PICTURE_TILEMAP + 3u, 0u);
    set_ram16(g, 0x01D203u, 0u);
    set_ram8(g, WRAM_PICTURE_TILEMAP, 1u);
    set_ram8(g, 0x01D200u, 1u);
    g->x = (uint8_t)(PARALLAX_SPLIT_START_DATA + 7u);
    g->y = 0xE6u;
}

ROUTINE(parallax_split_run) {
    set_ram8(g, SPLIT_ENABLE, 0u);
    bool shown = ram8(g, WRAM_ENDING_STARTED) != 0u;
    if (!shown) {
        if (ram16(g, WRAM_PLAYER_Y) < 0x0480u) {
            remove_object(g);
            return;
        }
        uint16_t x = ram16(g, WRAM_PLAYER_X);
        shown = x >= 0x0B80u && x < 0x1600u;
    }
    if (shown) {
        add_ram16(g, SPLIT_ENABLE, 1);
    }
    parallax_split_swap_table(g);
    parallax_split_build_table(g);
    narrow_index(g);
    add_obj8(g, SPLIT_PHASE, 1);
}

ROUTINE(parallax_split_remove) {
    remove_object(g);
}

ROUTINE(update_parallax_split) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: parallax_split_start(g); break;
    case 2u: parallax_split_run(g); break;
    case 4u: parallax_split_remove(g); break;
    default: break;
    }
}
