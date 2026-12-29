#include "helpers.h"

ROUTINE(update_beaten_teleporter_blocks) {
    uint8_t index = 0u;
    uint8_t index_2 = (uint8_t)g->y;
    uint8_t index_3 = 0u;
    for (;;) {
        if ((ram8(g, WRAM_REMATCHES_WON) & rom8(g, UPDATE_BEATEN_TELEPORTER_BLOCKS_DATA + index)) == 0u) {
            index_3 = index_2;
        } else {
            set_ram16(g, 0x002Cu, rom16(g, UPDATE_BEATEN_TELEPORTER_BLOCKS_DATA_2 + (uint8_t)(index << 2)));
            set_ram16(g, 0x002Eu, rom16(g, UPDATE_BEATEN_TELEPORTER_BLOCKS_DATA_3 + (uint8_t)(index << 2)));
            set_a8(g, 0u);
            change_blocks_at(g);
            index_3 = (uint8_t)g->y;
        }
        index = index + 1u;
        if (index == 8u) {
            break;
        }
        index_2 = index_3;
    }
    g->y = index_3;
    remove_object(g);
}
