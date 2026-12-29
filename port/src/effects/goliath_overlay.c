#include "helpers.h"

ROUTINE(update_goliath_overlay) {
    if (obj8(g, OBJ_STATE) == 0u) {
        set_obj8(g, OBJ_PARAM, 0xFFu);
        set_obj8(g, OBJ_STATE, 2u);
        return;
    }
    set_obj16(g, OBJ_X, near16(g, obj16(g, OBJ_Y_ACCEL) + OBJ_X));
    uint16_t y = near16(g, obj16(g, OBJ_Y_ACCEL) + OBJ_Y);
    set_obj16(g, OBJ_Y, y);
    set_obj8(g, OBJ_ATTR, near8(g, obj16(g, OBJ_Y_ACCEL) + OBJ_ATTR) + 2u);
    set_obj8(g, OBJ_LAYER, 4u);
    if ((near8(g, obj16(g, OBJ_Y_ACCEL) + OBJ_FRAME_FLAGS) & 1u) != 0u) {
        set_obj8(g, OBJ_LAYER, 8u);
    }
    if (ram8(g, WRAM_SCENE_VARS + 1u) == 4u && (ram8(g, WRAM_SCENE_VARS + 4u) & 3u) == 3u) {
        g->y = (uint8_t)g->y;
        remove_object(g);
        return;
    }
    uint8_t index = 0u;
    if (ram8(g, WRAM_SCENE_VARS + 5u) == obj8(g, OBJ_PARAM)) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, OBJ_PARAM, ram8(g, WRAM_SCENE_VARS + 5u));
        g->a = (high_byte(y) << 8) | (uint8_t)(ram8(g, WRAM_SCENE_VARS + 5u) + 0x0Cu);
        set_anim(g);
        index = (uint8_t)g->y;
    }
    draw_on_screen(g);
    g->y = index;
    step_anim(g);
}
