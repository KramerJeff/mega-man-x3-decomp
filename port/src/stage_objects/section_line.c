#include "stage_objects/common.h"

#define FIRST_TYPE 0x15u

ROUTINE(compare_player_to_section_line) {
    g->x = (uint8_t)(obj8(g, OBJ_TYPE) - FIRST_TYPE);
    g->x = table16(g, COMPARE_PLAYER_TO_SECTION_LINE_DATA, g->x) & 0xFFu;
    g->n = negative16((uint32_t)ram16(g, WRAM_PLAYER_ACTIVE + g->x) - obj16(g, g->x));
}

ROUTINE(section_line_high_number) {
    set_a8(g, (uint8_t)(obj8(g, OBJ_PARAM) >> 4));
}

static void store_high(Game *g, uint32_t offset) {
    narrow_index(g);
    section_line_high_number(g);
    set_ram8(g, WRAM_SECTION_DATA + offset, (uint8_t)g->a);
}

static void store_low(Game *g, uint32_t offset) {
    narrow_index(g);
    set_a8(g, obj8(g, OBJ_PARAM) & 0x0Fu);
    set_ram8(g, WRAM_SECTION_DATA + offset, (uint8_t)g->a);
}

ROUTINE(section_load_sprites_high) {
    store_high(g, 0u);
    start_load_section_sprites_long(g);
}

ROUTINE(section_load_sprites_low) {
    store_low(g, 0u);
    start_load_section_sprites_long(g);
}

ROUTINE(section_load_tiles_high) {
    store_high(g, 1u);
    start_load_section_tiles_long(g);
}

ROUTINE(section_load_tiles_low) {
    store_low(g, 1u);
    start_load_section_tiles_long(g);
}

ROUTINE(section_set_data_3_high) {
    store_high(g, 3u);
}

ROUTINE(section_set_data_3_low) {
    store_low(g, 3u);
}

static void load(Game *g, uint16_t entry) {
    switch (entry) {
    case 0u:
    case 3u: section_load_sprites_high(g); break;
    case 1u:
    case 4u: section_load_tiles_high(g); break;
    case 2u:
    case 5u: section_load_palette_high(g); break;
    case 7u:
    case 8u: section_set_data_3_high(g); break;
    case 9u:
    case 12u: section_load_sprites_low(g); break;
    case 10u:
    case 13u: section_load_tiles_low(g); break;
    case 11u:
    case 14u: section_load_palette_low(g); break;
    case 16u:
    case 17u: section_set_data_3_low(g); break;
    default: break;
    }
}

static uint16_t kind_entry(Game *g) {
    g->x = (uint8_t)((obj16(g, OBJ_TYPE) - FIRST_TYPE) << 1);
    return g->x / 2u;
}

ROUTINE(section_line_before) {
    compare_player_to_section_line(g);
    if (g->n) {
        g->x = 2u;
        set_obj8(g, OBJ_SUB_STATE, 2u);
        uint16_t entry = kind_entry(g);
        load(g, entry);
    }
}

ROUTINE(section_line_after) {
    compare_player_to_section_line(g);
    if (!g->n) {
        set_obj16(g, OBJ_SUB_STATE, 0u);
        uint16_t entry = kind_entry(g);
        load(g, (uint16_t)(9u + entry));
    }
}

ROUTINE(section_line_run) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: section_line_before(g); break;
    case 2u: section_line_after(g); break;
    default: break;
    }
}

ROUTINE(section_line_start) {
    g->x = 2u;
    set_obj8(g, OBJ_STATE, 2u);
    compare_player_to_section_line(g);
    if (g->n) {
        g->x = 2u;
        set_obj8(g, OBJ_SUB_STATE, 2u);
    }
    section_line_run(g);
}

ROUTINE(update_section_line) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: section_line_start(g); break;
    case 2u: section_line_run(g); break;
    default: break;
    }
    remove_if_far(g);
}

ROUTINE(section_load_palette_high) {
    section_line_high_number(g);
    set_ram8(g, WRAM_SECTION_DATA + 2u, (uint8_t)g->a);
    load_section_palettes_long(g);
}

ROUTINE(section_load_palette_low) {
    set_ram8(g, WRAM_SECTION_DATA + 2u, obj8(g, OBJ_PARAM) & 0x0Fu);
    load_section_palettes_long(g);
}
