#include "stage_objects/common.h"

#define LINE_AXIS OBJ_SUB_STATE

ROUTINE(update_checkpoint_line) {
    if (obj8(g, OBJ_STATE) == 0u) {
        add_obj8(g, OBJ_STATE, 1);
        if ((obj8(g, OBJ_PARAM) & 0x3Fu) <= ram8(g, WRAM_CHECKPOINT)) {
            remove_and_respawn(g);
            return;
        }
        set_obj8(g, LINE_AXIS, obj8(g, OBJ_PARAM) & 0x40u);
    }
    g->x = obj8(g, LINE_AXIS);
    bool below = g->x == 0u ? obj16(g, OBJ_X) >= ram16(g, WRAM_PLAYER_X)
                            : obj16(g, OBJ_Y) >= ram16(g, WRAM_PLAYER_Y);
    if (!(((below ? 0x80u : 0u) ^ obj8(g, OBJ_PARAM)) & 0x80u)) {
        set_ram8(g, WRAM_CHECKPOINT, obj8(g, OBJ_PARAM) & 0x3Fu);
        remove_and_respawn(g);
        return;
    }
    remove_if_far(g);
}
