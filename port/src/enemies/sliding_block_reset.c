#include "helpers.h"

ROUTINE(update_sliding_block_reset) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: sliding_block_reset_start(g); break;
    case 2u: sliding_block_reset_fill_rows(g); break;
    case 4u: sliding_block_reset_clear_levels(g); break;
    case 6u: sliding_block_reset_remove(g); break;
    default: break;
    }
}

ROUTINE(sliding_block_reset_unused_return) {
    (void)g;
}

ROUTINE(sliding_block_reset_start) {
    if ((int16_t)(ram16(g, WRAM_PLAYER_X) - 0x0930u) >= 0 || (ram8(g, WRAM_SCENE_VARS) & 1u) == 0u) {
        set_obj8(g, OBJ_STATE, 6u);
        return;
    }
    set_obj8(g, 0x35u, 5u);
    set_obj8(g, 0x3Du, 6u);
    set_obj8(g, OBJ_STATE, 2u);
}

ROUTINE(sliding_block_reset_fill_rows) {
    add_obj8(g, 0x35u, -1);
    if ((obj8(g, 0x35u) & 0x80u) != 0u) {
        set_obj8(g, OBJ_STATE, 4u);
        set_obj8(g, 0x35u, 5u);
        set_obj8(g, 0x34u, 0u);
        return;
    }
    set_obj16(g, OBJ_X, rom16(g, SLIDING_BLOCK_RESET_FILL_ROWS_DATA + (uint8_t)(obj8(g, 0x35u) << 1)) + 0x0938u);
    set_obj16(g, OBJ_Y, 0x06BFu - rom16(g, SLIDING_BLOCK_RESET_FILL_ROWS_DATA_2 + (uint8_t)(obj8(g, 0x35u) << 1)));
    uint8_t value = 0u;
    if (obj8(g, 0x3Du) != 5u) {
        value = 5u;
    } else {
        value = 6u;
    }
    set_obj8(g, 0x3Du, value);
    sliding_block_reset_draw_blocks(g);
}

ROUTINE(sliding_block_reset_clear_levels) {
    add_obj8(g, 0x34u, -1);
    if ((obj8(g, 0x34u) & 0x80u) != 0u) {
        add_obj8(g, 0x35u, -1);
        if ((obj8(g, 0x35u) & 0x80u) != 0u) {
            set_obj8(g, OBJ_STATE, 6u);
            set_ram8(g, WRAM_SCENE_VARS, ram8(g, WRAM_SCENE_VARS) & 0xFEu);
            g->y = (uint8_t)g->y;
            return;
        }
        set_obj8(g, 0x34u, 7u);
    }
    set_obj16(g, OBJ_X, rom16(g, SLIDING_BLOCK_RESET_CLEAR_LEVELS_DATA + (uint8_t)(obj8(g, 0x34u) << 1)) + 0x0948u);
    set_obj16(g, OBJ_Y, 0x06BFu - rom16(g, SLIDING_BLOCK_RESET_FILL_ROWS_DATA_2 + (uint8_t)(obj8(g, 0x35u) << 1)));
    set_obj8(g, 0x3Du, 0x0Bu);
    sliding_block_reset_draw_blocks(g);
}

ROUTINE(sliding_block_reset_remove) {
    remove_and_respawn(g);
}

ROUTINE(sliding_block_reset_draw_blocks) {
    set_ram16(g, 0x002Cu, obj16(g, OBJ_X));
    set_ram16(g, 0x002Eu, obj16(g, OBJ_Y) - 0x0038u);
    set_a8(g, obj8(g, 0x3Du));
    change_blocks_at(g);
}
