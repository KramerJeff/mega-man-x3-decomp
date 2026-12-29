#include "effects/common.h"

ROUTINE(update_rising_puff) {
    if (obj8(g, OBJ_STATE) == 0u) {
        add_obj8(g, OBJ_STATE, 1);
        set_obj8(g, OBJ_TILE_BASE, 0u);
        set_obj8(g, OBJ_ATTR, (uint8_t)((obj8(g, OBJ_ATTR) & 0x70u) | 4u));
        set_obj8(g, OBJ_LAYER, 0u);
        set_obj16(g, OBJ_X_SPEED, 0u);
        set_obj16(g, OBJ_Y_SPEED, 0u);
        g->x = obj8(g, OBJ_PARAM);
        set_obj16(g, OBJ_Y_ACCEL, g->x != 0u ? 0x08u : 0x10u);
        set_obj8(g, OBJ_SPRITE_SET, 0x17u);
        start_anim(g, obj8(g, OBJ_PARAM));
        return;
    }
    if (obj8(g, OBJ_FRAME_FLAGS) & 0x80u) {
        remove_object(g);
        return;
    }
    step_anim(g);
    move_speed_y_brake_x(g);
    draw_on_screen(g);
}
