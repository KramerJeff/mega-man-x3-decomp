#include "helpers.h"

ROUTINE(update_back_layer_offset) {
    g->y = (uint8_t)g->y;
    switch (obj8(g, OBJ_STATE)) {
    case 0u: back_layer_offset_start(g); break;
    case 2u: back_layer_offset_finish(g); break;
    case 4u: back_layer_offset_remove(g); break;
    default: break;
    }
}

ROUTINE(back_layer_offset_start) {
    set_ram8(g, WRAM_BACK_LAYER_STATE, 2u);
    list_same_small_objects(g);
    if ((uint8_t)g->y != 0u) {
        back_layer_offset_remove(g);
        return;
    }
    set_ram8(g, 0x1E98u, 0u);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_STEP, 1u);
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_X, 0xFF80u);
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_Y, 0xFD00u);
    set_ram16(g, WRAM_BG2_Y, 0u);
    set_ram16(g, WRAM_BG2_X, 0u);
    set_obj16(g, OBJ_X, 0u);
    set_obj16(g, OBJ_Y, 0u);
    set_ram16(g, WRAM_BACK_LAYER_X, 0u);
    set_ram16(g, WRAM_BACK_LAYER_Y, 0u);
    set_ram16(g, WRAM_BACK_LAYER_LAST_X, 0u);
    set_ram16(g, WRAM_BACK_LAYER_LAST_Y, 0u);
    if (ram16(g, WRAM_CAMERA_X) >= 0x0800u) {
        set_ram16(g, WRAM_BACK_LAYER_OFFSET_X, 0xFB80u);
        set_ram16(g, WRAM_BACK_LAYER_OFFSET_Y, 0xFD00u);
        set_ram16(g, WRAM_BG2_Y, 0x0080u);
        set_obj16(g, OBJ_Y, 0x0080u);
        set_ram16(g, WRAM_BACK_LAYER_Y, 0x0080u);
        set_ram16(g, WRAM_BACK_LAYER_LAST_Y, 0x0080u);
        set_ram16(g, WRAM_BG2_X, 0x0180u);
        set_obj16(g, OBJ_X, 0x0180u);
        set_ram16(g, WRAM_BACK_LAYER_X, 0x0180u);
        set_ram16(g, WRAM_BACK_LAYER_LAST_X, 0x0180u);
    }
}

ROUTINE(back_layer_offset_remove) {
    remove_object(g);
}

ROUTINE(back_layer_offset_finish) {
    set_obj8(g, OBJ_STATE, 4u);
}
