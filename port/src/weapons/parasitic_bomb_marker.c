#include "helpers.h"

ROUTINE(update_parasitic_bomb_marker) {
    uint8_t index = 0u;
    uint16_t y = 0u;
    if (obj8(g, OBJ_STATE) != 0u) {
        index = (uint8_t)g->y;
    } else {
        add_obj8(g, OBJ_STATE, 1);
        set_obj8(g, OBJ_SUB_STATE, 0u);
        set_obj8(g, OBJ_TILE_BASE, near8(g, obj16(g, OBJ_SPAWN_FLAG) + OBJ_TILE_BASE));
        set_obj8(g, OBJ_SPRITE_SET, near8(g, obj16(g, OBJ_SPAWN_FLAG) + OBJ_SPRITE_SET));
        set_obj8(g, OBJ_LAYER, 0u);
        set_obj8(g, OBJ_GROUP, 0xFFu);
        set_obj8(g, OBJ_ATTR, near8(g, obj16(g, OBJ_SPAWN_FLAG) + OBJ_ATTR));
        start_anim(g, (obj8(g, OBJ_PARAM) >> 1) + 2u);
        index = (uint8_t)g->y;
    }
    if (near8(g, obj16(g, OBJ_SPAWN_FLAG)) == 0u || near8(g, obj16(g, OBJ_SPAWN_FLAG) + OBJ_STATE) == 0x0Au || near8(g, obj16(g, OBJ_SPAWN_FLAG) + OBJ_VISIBLE) == 0u) {
        g->y = index;
        remove_object(g);
        return;
    }
    set_obj16(g, OBJ_X, near16(g, obj16(g, OBJ_SPAWN_FLAG) + OBJ_X));
    y = near16(g, obj16(g, OBJ_SPAWN_FLAG) + OBJ_Y);
    set_obj16(g, OBJ_Y, y);
    if (obj8(g, OBJ_PARAM) == 4u && obj8(g, OBJ_SUB_STATE) == 0u && near8(g, obj16(g, OBJ_SPAWN_FLAG) + 0x37u) < 0x3Cu) {
        add_obj8(g, OBJ_SUB_STATE, 1);
        g->a = (high_byte(y) << 8) | 7u;
        set_anim(g);
    } else {
        g->y = index;
        step_anim(g);
    }
    draw_on_screen(g);
}
