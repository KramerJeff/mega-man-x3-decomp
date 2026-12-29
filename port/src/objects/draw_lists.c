#include "helpers.h"

#define CX4 0x060000u
#define CX4_OBJECT_COUNT (CX4 | 0x6620u)
#define CX4_OBJECTS 0x6220u
#define DRAW_INDEX 0x0Eu
#define SPECIAL_OBJECT 0x0AE8u
#define SPECIAL_SIZE 0x20u
#define FRAME_INDEX 0x14u
#define FRAME_POINTER 0x18u
#define FRAME_TABLE 0x1Cu

static void add_list(Game *g, uint32_t number, uint32_t list) {
    set_obj8(g, DRAW_INDEX, 0u);
    while (obj8(g, DRAW_INDEX) < obj8(g, WRAM_DRAW_COUNTS + number)) {
        g->x = ram16(g, list + (uint8_t)(obj8(g, DRAW_INDEX) * 2u));
        cx4_add_object(g);
        add_obj8(g, DRAW_INDEX, 1);
    }
}

ROUTINE(draw_sprites) {
    update_health_bar(g);
    update_weapon_bar(g);
    update_boss_bar(g);
    reg_write16(g, 0x6621u, ram16(g, WRAM_CAMERA_X));
    reg_write16(g, 0x6623u, ram16(g, WRAM_CAMERA_Y));
    reg_write8(g, 0x6626u, obj8(g, 0xE4u));
    reg_write8(g, 0x6625u, obj8(g, 0xE7u));
    reg_write16(g, 0x6627u, obj16(g, 0xE4u) << 2);
    reg_write8(g, 0x6629u, obj8(g, 0xE6u));
    reg_write8(g, 0x6620u, 0u);
    draw_front_lists(g);
    draw_special_objects(g);
    draw_player(g);
    draw_back_lists(g);
    set_a8(g, 0u);
    g->x = 1u;
    g->y = 0u;
    cx4_load_and_run(g);
    cx4_draw_big_sprites(g);
    uint16_t index = 0u;
    if (ram8(g, WRAM_COPY_SPRITES) == 0u) {
        index = g->y;
    } else {
        uint8_t own_bank = g->db;
        copy_bytes(g, 0x7F0000u + 0xC040u, 0x000000u + 0x6000u, 0x0220u);
        g->db = 0x7Fu;
        g->db = own_bank;
        index = 0x0060u;
    }
    uint16_t index_2 = 0u;
    if (ram8(g, WRAM_POOL_SURFACE_DRAW) == 0u) {
        index_2 = index;
    } else {
        set_ram8(g, WRAM_POOL_SURFACE_DRAW, 0u);
        reg_write8(g, 0x7F80u, ram8(g, WRAM_POOL_SURFACE_SHAPE));
        reg_write8(g, 0x7F81u, 0u);
        reg_write8(g, 0x7F82u, 0u);
        reg_write8(g, 0x7F83u, ram8(g, WRAM_POOL_SURFACE_SHAPE + 1u));
        reg_write8(g, 0x7F84u, 0u);
        reg_write8(g, 0x7F85u, 0u);
        set_a8(g, 0x0Cu);
        g->x = 1u;
        g->y = 0u;
        cx4_load_and_run(g);
        g->y = 0x00A0u;
        queue_uploads_long(g);
        index_2 = g->y;
    }
    set_obj16(g, 0xE2u, obj16(g, 0xE4u));
    set_obj16(g, 0xE4u, 0u);
    set_obj16(g, 0xE7u, 0u);
    set_obj16(g, 0xE9u, 0u);
    set_obj16(g, 0xEBu, 0u);
    set_obj16(g, 0xECu, 0u);
    g->a = obj16(g, 0xE2u);
    g->y = (uint8_t)index_2;
}

ROUTINE(draw_front_lists) {
    add_list(g, 0u, WRAM_DRAW_LIST_0);
    add_list(g, 1u, WRAM_DRAW_LIST_1);
    add_list(g, 2u, WRAM_DRAW_LIST_2);
}

ROUTINE(draw_back_lists) {
    add_list(g, 3u, WRAM_DRAW_LIST_3);
    add_list(g, 4u, WRAM_DRAW_LIST_4);
    add_list(g, 5u, WRAM_DRAW_LIST_5);
}

static void add_if_shown(Game *g, uint16_t slot) {
    if (ram8(g, slot) != 0u && ram8(g, (uint16_t)(slot + OBJ_VISIBLE)) != 0u) {
        g->x = slot;
        cx4_add_object(g);
    }
}

ROUTINE(draw_special_objects) {
    add_if_shown(g, SPECIAL_OBJECT + SPECIAL_SIZE);
    add_if_shown(g, SPECIAL_OBJECT + 2u * SPECIAL_SIZE);
    add_if_shown(g, SPECIAL_OBJECT);
}

static uint8_t slot_byte(Game *g, uint16_t slot, uint32_t field) {
    return mem8(g, (uint16_t)(g->dp + slot + field));
}

static uint16_t slot_word(Game *g, uint16_t slot, uint32_t field) {
    return mem16(g, (uint16_t)(g->dp + slot + field));
}

ROUTINE(cx4_add_object) {
    uint16_t slot = g->x;
    uint16_t entry = (uint16_t)(reg_read8(g, CX4_OBJECT_COUNT) * 16u);
    reg_write8(g, CX4_OBJECT_COUNT, (uint8_t)(reg_read8(g, CX4_OBJECT_COUNT) + 1u));
    uint32_t record = CX4 | (uint16_t)(CX4_OBJECTS + entry);
    reg_write8(g, record + 6u, slot_byte(g, slot, OBJ_ATTR) & 0xC0u);
    reg_write8(g, record + 4u, slot_byte(g, slot, OBJ_ATTR) & 0x3Fu);
    reg_write8(g, record + 5u, slot_byte(g, slot, OBJ_TILE_BASE));
    reg_write16(g, record, slot_word(g, slot, OBJ_X));
    reg_write16(g, record + 2u, slot_word(g, slot, OBJ_Y));
    set_obj16(g, FRAME_INDEX, slot_byte(g, slot, OBJ_SPRITE_SET));
    uint32_t set = obj8(g, FRAME_INDEX) * 3u;
    set_obj16(g, FRAME_TABLE, rom16(g, CX4_ADD_OBJECT_DATA + set));
    set_obj16(g, FRAME_TABLE + 2u, rom16(g, CX4_ADD_OBJECT_DATA + set + 2u));
    set_obj16(g, FRAME_INDEX, slot_byte(g, slot, OBJ_FRAME) & 0x7Fu);
    uint32_t table = ram24(g, (uint16_t)(g->dp + FRAME_TABLE));
    uint32_t frame = obj16(g, FRAME_INDEX) * 3u;
    set_obj16(g, FRAME_POINTER, mem16(g, table + frame));
    set_obj16(g, FRAME_POINTER + 1u, mem16(g, table + frame + 1u));
    reg_write8(g, record + 7u, obj8(g, FRAME_POINTER));
    reg_write8(g, record + 8u, obj8(g, FRAME_POINTER + 1u));
    reg_write8(g, record + 8u, obj8(g, FRAME_POINTER + 1u));
    reg_write8(g, record + 9u, obj8(g, FRAME_POINTER + 2u));
}

ROUTINE(draw_player) {
    g->x = WRAM_PLAYER_ACTIVE;
    if (slot_byte(g, g->x, OBJ_VISIBLE) != 0u) {
        cx4_add_object(g);
    }
}

ROUTINE(cx4_dma_test) {
    static const uint16_t setup[][2] = {
        {0x4200u, 0x01u}, {0x7F4Du, 0x00u}, {0x7F4Eu, 0x00u}, {0x7F40u, 0x00u}, {0x7F41u, 0xFDu}, {0x7F42u, 0x06u},
        {0x7F43u, 0x00u}, {0x7F44u, 0x02u}, {0x7F45u, 0x00u}, {0x7F46u, 0x60u}, {0x7F48u, 0x00u}, {0x4300u, 0x01u},
        {0x4301u, 0xE0u}, {0x4302u, 0x00u}, {0x4303u, 0xFDu}, {0x4304u, 0x06u}, {0x4305u, 0x00u}, {0x4306u, 0x02u},
        {0x420Bu, 0x01u},
    };
    for (uint32_t i = 0; i < sizeof setup / sizeof setup[0]; i++) {
        reg_write8(g, setup[i][0], (uint8_t)setup[i][1]);
    }
    set_a8(g, 0u);
    cx4_run_last_page(g);
    set_a8(g, 0x81u);
    reg_write8(g, 0x4200u, 0x81u);
}
