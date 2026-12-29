#include "helpers.h"

ROUTINE(update_armour_overlay) {
    if ((obj8(g, OBJ_STATE) & 0x80u) != 0u) {
        set_obj8(g, OBJ_VISIBLE, 0u);
        return;
    }
    if (obj8(g, OBJ_STATE) == 0u) {
        add_obj8(g, OBJ_STATE, 1);
        set_obj8(g, OBJ_TILE_BASE, 0u);
        set_obj8(g, OBJ_SPRITE_SET, obj8(g, OBJ_PARAM) + obj8(g, OBJ_GROUP));
    }
    set_obj8(g, OBJ_VISIBLE, ram8(g, WRAM_PLAYER_VISIBLE));
    set_obj8(g, OBJ_FRAME, ram8(g, WRAM_PLAYER_FRAME));
    set_obj8(g, OBJ_ATTR, ram8(g, WRAM_PLAYER_ATTR));
    set_obj8(g, OBJ_ANIM_FLAGS, ram8(g, WRAM_PLAYER_TILE_BASE + 1u));
    set_obj16(g, OBJ_X, ram16(g, WRAM_PLAYER_X));
    set_obj16(g, OBJ_Y, ram16(g, WRAM_PLAYER_Y));
}
