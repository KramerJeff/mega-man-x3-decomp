#include "effects/water_common.h"

ROUTINE(bubble_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SPRITE_SET, 0x2Bu);
    set_obj8(g, OBJ_TILE_BASE, ram8(g, WRAM_SPRITE_SET_TILE + 41u));
    set_obj_bits(g, OBJ_ATTR, 0x25u);
    start_anim(g, obj8(g, OBJ_PARAM));
    if (obj8(g, OBJ_PARAM) == 0u) {
        set_obj8(g, OBJ_STATE, 2u);
    } else {
        set_obj8(g, OBJ_STATE, 4u);
        set_obj16(g, OBJ_Y_SPEED, 0x0100u);
    }
    draw_on_screen(g);
}

ROUTINE(bubble_attached) {
    uint16_t owner = obj16(g, OBJ_SPAWN_FLAG);
    g->x = owner & 0xFFu;
    g->y &= 0xFFu;
    if (slot8(g, owner, 3u) == 0u) {
        remove_object(g);
        return;
    }
    step_and_draw(g);
}

ROUTINE(get_water_tile_at_bubble) {
    water_tile_below(g, 0x12u);
}

ROUTINE(bubble_rise) {
    move_object_y(g);
    get_water_tile_at_bubble(g);
    uint8_t tile = (uint8_t)g->a;
    if (tile == WATER_TILE || tile == WATER_SURFACE_TILE) {
        step_and_draw(g);
        if (obj8(g, OBJ_VISIBLE) != 0u) {
            return;
        }
    }
    remove_object(g);
}

ROUTINE(update_bubble) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: bubble_start(g); break;
    case 2u: bubble_attached(g); break;
    case 4u: bubble_rise(g); break;
    default: break;
    }
}
