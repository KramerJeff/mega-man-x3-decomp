#include "effects/common.h"

#define TEXT_DELAY OBJ_SPAWN_FLAG

ROUTINE(update_ready_text) {
    if (obj8(g, OBJ_STATE) == 0u) {
        add_obj8(g, OBJ_STATE, 1);
        set_obj8(g, OBJ_ATTR, 0x32u);
        g->x = obj8(g, OBJ_PARAM);
        set_obj8(g, OBJ_TILE_BASE, g->x != 0u ? 0x60u : 0u);
        set_obj16(g, OBJ_X, (uint16_t)(ram16(g, WRAM_CAMERA_X) + 0x80u));
        set_obj16(g, OBJ_Y, (uint16_t)(ram16(g, WRAM_CAMERA_Y) + 0x70u));
        set_obj8(g, TEXT_DELAY, 0x20u);
        set_obj8(g, OBJ_SPRITE_SET, 0x19u);
        start_anim(g, 0u);
        return;
    }
    if (obj8(g, TEXT_DELAY) != 0u) {
        add_obj8(g, TEXT_DELAY, -1);
    } else if (obj8(g, OBJ_FRAME_FLAGS) & 0x80u) {
        remove_object(g);
    } else {
        step_and_draw(g);
    }
}
