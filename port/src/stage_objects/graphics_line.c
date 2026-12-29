#include "helpers.h"

ROUTINE(update_graphics_line) {
    g->y = (uint8_t)g->y;
    switch (obj8(g, OBJ_STATE)) {
    case 0u: graphics_line_start(g); break;
    case 2u: graphics_line_run(g); break;
    case 4u: graphics_line_remove(g); break;
    default: break;
    }
}

ROUTINE(graphics_line_start) {
    list_same_small_objects(g);
    if ((uint8_t)g->y != 0u) {
        graphics_line_remove(g);
        return;
    }
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
}

ROUTINE(graphics_line_remove) {
    remove_and_respawn(g);
}

ROUTINE(graphics_line_run) {
    if (obj8(g, OBJ_SUB_STATE) != 0u) {
        if (ram16(g, WRAM_PLAYER_X) >= 0x1920u) {
            set_obj8(g, OBJ_STATE, 4u);
        }
        return;
    }
    if (ram16(g, WRAM_PLAYER_X) >= 0x15F0u) {
        set_ram8(g, WRAM_DRAW_COUNTS + 10u, 0x62u);
        start_load_graphics_set_long(g);
        set_obj8(g, OBJ_SUB_STATE, 2u);
    }
}
