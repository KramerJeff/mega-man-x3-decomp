#include "helpers.h"

ROUTINE(update_ride_armour_effect) {
    if (obj8(g, OBJ_STATE) == 0u) {
        add_obj8(g, OBJ_STATE, 1);
        set_obj8(g, OBJ_TILE_BASE, ram8(g, 0x18225u));
        set_obj8(g, OBJ_LAYER, 0u);
        if (obj8(g, OBJ_PARAM) != 0u) {
            set_obj8(g, OBJ_LAYER, ram8(g, WRAM_RIDE_ARMOUR_FLAGS + 7u));
        }
        set_obj8(g, OBJ_SPRITE_SET, 0x3Du);
        start_anim(g, obj8(g, OBJ_PARAM));
        return;
    }
    if (obj16(g, OBJ_SPAWN_FLAG) != 0u) {
        set_obj16(g, OBJ_X, near16(g, obj16(g, OBJ_SPAWN_FLAG) + OBJ_X));
        set_obj16(g, OBJ_Y, near16(g, obj16(g, OBJ_SPAWN_FLAG) + OBJ_Y));
    }
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u) {
        g->y = (uint8_t)g->y;
        remove_object(g);
        return;
    }
    g->y = (uint8_t)g->y;
    step_anim(g);
    draw_on_screen(g);
}
