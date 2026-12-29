#include "helpers.h"

ROUTINE(update_rival_gate) {
    g->y = (uint8_t)g->y;
    switch (obj8(g, OBJ_STATE)) {
    case 0u: rival_gate_start(g); break;
    case 2u: rival_gate_run(g); break;
    case 4u: rival_gate_remove(g); break;
    default: break;
    }
}

ROUTINE(rival_gate_start) {
    if (((ram8(g, WRAM_RIVALS_BEATEN) & 0x0Fu) ^ 0x0Fu) != 0u) {
        remove_for_good(g);
        return;
    }
    list_same_small_objects(g);
    if ((uint8_t)g->y != 0u) {
        rival_gate_remove(g);
        return;
    }
    g->x = 0u;
    rival_gate_change_blocks(g);
    g->x = 1u;
    rival_gate_change_blocks(g);
    set_obj8(g, OBJ_STATE, 2u);
}

ROUTINE(rival_gate_remove) {
    remove_object(g);
}

ROUTINE(rival_gate_run) {
    if (ram16(g, WRAM_CAMERA_X) < 0x1300u || ram16(g, WRAM_CAMERA_X) >= 0x1600u) {
        set_obj8(g, OBJ_STATE, 4u);
    }
}

ROUTINE(rival_gate_change_blocks) {
    set_ram16(g, 0x002Cu, rom16(g, RIVAL_GATE_CHANGE_BLOCKS_DATA_2 + (uint8_t)((uint8_t)g->x << 2)) - 0x0010u);
    set_ram16(g, 0x002Eu, rom16(g, RIVAL_GATE_CHANGE_BLOCKS_DATA_3 + (uint8_t)((uint8_t)g->x << 2)) - 0x0020u);
    set_a8(g, rom8(g, RIVAL_GATE_CHANGE_BLOCKS_DATA + (uint8_t)g->x));
    change_blocks_at(g);
}
