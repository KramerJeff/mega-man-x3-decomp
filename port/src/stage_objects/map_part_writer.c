#include "stage_objects/common.h"

ROUTINE(update_map_part_writer) {
    if ((obj8(g, OBJ_PARAM) & 0x80u) != 0u) {
        set_a8(g, obj8(g, OBJ_SPAWN_FLAG));
        change_blocks(g);
        remove_object(g);
        return;
    }
    set_ram16(g, 0x002Cu, obj16(g, OBJ_X));
    set_ram16(g, 0x002Eu, obj16(g, OBJ_Y));
    set_a8(g, obj8(g, OBJ_SPAWN_FLAG));
    change_blocks_at(g);
    remove_object(g);
}

ROUTINE(unused_next_state) {
    add_obj8(g, 1u, 1);
}

ROUTINE(spawn_map_part_writer) {
    find_small_object_slot(g);
    if (g->z) {
        uint16_t slot = g->x;
        set_slot8(g, slot, 0u, (uint8_t)(slot8(g, slot, 0u) + 1u));
        set_slot8(g, slot, OBJ_TYPE, 0x1Bu);
        set_slot8(g, slot, OBJ_PARAM, ram8(g, 0x0000u));
        set_slot8(g, slot, 0x0Cu, ram8(g, 0x0001u));
        set_slot16(g, slot, 5u, ram16(g, 0x002Cu));
        set_slot16(g, slot, 8u, ram16(g, 0x002Eu));
    }
    narrow_index(g);
}
