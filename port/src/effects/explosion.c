#include "helpers.h"

ROUTINE(update_explosion) {
    if (obj8(g, OBJ_STATE) != 0u) {
        uint8_t index = 0u;
        if (obj8(g, OBJ_VISIBLE) == 0u) {
            index = (uint8_t)g->y;
        } else {
            step_anim(g);
            if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
                draw_on_screen(g);
                return;
            }
            index = (uint8_t)g->y;
        }
        g->y = index;
        remove_object(g);
        return;
    }
    add_obj8(g, OBJ_STATE, 1);
    uint8_t value = 0u;
    if ((ram8(g, WRAM_SCENE_VARS + 10u) & 1u) == 0u) {
        value = (ram8(g, WRAM_PLAYER_ATTR) & 0x30u) | 4u;
    } else {
        value = 0x34u;
    }
    set_obj8(g, OBJ_ATTR, value);
    set_obj8(g, OBJ_LAYER, 0u);
    start_anim(g, obj8(g, OBJ_PARAM));
    draw_on_screen(g);
}
