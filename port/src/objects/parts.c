#include "helpers.h"

static uint16_t part_list_of(Game *g, uint16_t number) {
    set_ram16(g, 0x0Eu, (uint16_t)(number * 2u));
    uint16_t list = (uint16_t)(rom16(g, SPAWN_PARTS_DATA + (uint16_t)(obj8(g, OBJ_SPRITE_SET) * 2u)) + number * 2u);
    return rom16(g, SPAWN_PARTS_DATA + list);
}

ROUTINE(spawn_parts) {
    g->db = 6u;
    set_ram16(g, 0x0Eu, (uint8_t)g->a << 1);
    set_ram16(g, 0u, rom8(g, SPAWN_PARTS_DATA + rom16(g, SPAWN_PARTS_DATA + (uint16_t)(rom16(g, SPAWN_PARTS_DATA + (uint16_t)(obj8(g, OBJ_SPRITE_SET) << 1)) + ram16(g, 0x0Eu)))));
    set_obj8(g, OBJ_GROUP, ram8(g, WRAM_PART_LIST_SIZE));
    uint16_t index = rom16(g, SPAWN_PARTS_DATA + (uint16_t)(rom16(g, SPAWN_PARTS_DATA + (uint16_t)(obj8(g, OBJ_SPRITE_SET) << 1)) + ram16(g, 0x0Eu))) + 1u;
    do {
        g->x = rom8(g, SPAWN_PARTS_DATA + index);
        find_slot_by_kind(g);
        if (!g->z || ram8(g, WRAM_PART_LIST_SIZE) >= 0x40u) {
            remove_parts(g);
            set_ram8(g, WRAM_PART_LIST_SIZE, obj8(g, OBJ_GROUP));
            break;
        }
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
        set_near8(g, g->x + OBJ_TYPE, rom8(g, SPAWN_PARTS_DATA + (uint16_t)(index + 1u)));
        set_near8(g, g->x + OBJ_PARAM, rom8(g, SPAWN_PARTS_DATA + (uint16_t)(index + 2u)));
        set_near8(g, g->x + OBJ_ATTR, rom8(g, SPAWN_PARTS_DATA + (uint16_t)(index + 3u)) | obj8(g, OBJ_ATTR));
        set_near8(g, g->x + OBJ_LAYER, rom8(g, SPAWN_PARTS_DATA + (uint16_t)(index + 4u)));
        set_near16(g, g->x + OBJ_X, rom16(g, SPAWN_PARTS_DATA + (uint16_t)(index + 5u)) + obj16(g, OBJ_X));
        set_near16(g, g->x + OBJ_Y, rom16(g, SPAWN_PARTS_DATA + (uint16_t)(index + 7u)) + obj16(g, OBJ_Y));
        set_ram16(g, 2u, ram8(g, WRAM_PART_LIST_SIZE));
        add_ram16(g, WRAM_PART_LIST_SIZE, 1);
        add_ram16(g, WRAM_PART_LIST_SIZE, 1);
        set_ram16(g, 0x1BE00u + ram16(g, 2u), g->x);
        add_ram16(g, 0u, -1);
        index = index + 9u;
    } while (ram16(g, 0u) != 0u);
    g->db = 6u;
}

ROUTINE(place_parts) {
    uint16_t at = part_list_of(g, (uint16_t)(g->a & 0xFFu));
    uint16_t count = rom8(g, SPAWN_PARTS_DATA + at);
    uint16_t index = obj8(g, OBJ_GROUP);
    set_ram16(g, 0u, count);
    set_ram16(g, 2u, index);
    at = (uint16_t)(at + 1u);
    do {
        uint16_t part = ram16(g, WRAM_PART_LIST + index);
        at = (uint16_t)(at + 3u);
        set_ram8(g, (uint16_t)(part + OBJ_ATTR), (uint8_t)(rom8(g, SPAWN_PARTS_DATA + at) | obj8(g, OBJ_ATTR)));
        at = (uint16_t)(at + 2u);
        set_ram16(g, (uint16_t)(part + OBJ_X), (uint16_t)(rom16(g, SPAWN_PARTS_DATA + at) + obj16(g, OBJ_X)));
        at = (uint16_t)(at + 2u);
        set_ram16(g, (uint16_t)(part + OBJ_Y), (uint16_t)(rom16(g, SPAWN_PARTS_DATA + at) + obj16(g, OBJ_Y)));
        at = (uint16_t)(at + 2u);
        index = (uint16_t)(index + 2u);
        set_ram16(g, 2u, index);
        count--;
        set_ram16(g, 0u, count);
    } while (count != 0u);
}

ROUTINE(remove_parts) {
    uint16_t index = obj8(g, OBJ_GROUP);
    g->a = index;
    set_ram16(g, 2u, index);
    while (index != ram16(g, WRAM_PART_LIST_SIZE)) {
        g->a = ram16(g, WRAM_PART_LIST + index);
        set_ram16(g, g->a, 0u);
        index = (uint16_t)(index + 2u);
        set_ram16(g, 2u, index);
    }
    g->x = (uint8_t)index;
    g->y &= 0xFFu;
}

ROUTINE(move_parts) {
    set_ram16(g, 0u, (uint8_t)g->a);
    uint16_t index = obj8(g, OBJ_GROUP);
    do {
        uint16_t value = ram16(g, 0x1BE00u + index);
        set_near16(g, value + OBJ_X, (obj16(g, OBJ_X) - obj16(g, OBJ_LAST_X)) + near16(g, value + OBJ_X));
        set_near16(g, value + OBJ_Y, (obj16(g, OBJ_Y) - obj16(g, OBJ_LAST_Y)) + near16(g, value + OBJ_Y));
        add_ram16(g, 0u, -1);
        index = index + 2u;
    } while (ram16(g, 0u) != 0u);
}
