#include "helpers.h"

ROUTINE(update_player_aura) {
    if (ram8(g, WRAM_PLAYER_CHARACTER) != 0u || ram8(g, WRAM_PLAYER_SUB_STATE) == 0x2Cu || ram8(g, WRAM_PLAYER_SUB_STATE) == 0x76u || (ram8(g, WRAM_PLAYER_HEALTH) & 0x7Fu) == 0u) {
        remove_object(g);
        return;
    }
    if (obj8(g, OBJ_STATE) == 0u) {
        add_obj8(g, OBJ_STATE, 1);
        set_obj8(g, OBJ_ACTIVE, obj8(g, OBJ_ACTIVE) | 0x80u);
        set_obj8(g, OBJ_LAYER, 2u);
        set_obj8(g, OBJ_ATTR, (ram8(g, WRAM_PLAYER_ATTR) & 0x70u) | 4u);
        set_obj8(g, OBJ_TILE_BASE, 0u);
        set_obj8(g, OBJ_SPRITE_SET, obj8(g, OBJ_PARAM) + 0x63u);
        start_anim(g, 0u);
        return;
    }
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0x0Fu);
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | (ram8(g, WRAM_PLAYER_ATTR) & 0xF0u));
    set_obj16(g, OBJ_X, ram16(g, WRAM_PLAYER_X));
    set_obj16(g, OBJ_Y, ram16(g, WRAM_PLAYER_Y));
    if (obj8(g, OBJ_PARAM) == 0u) {
        if ((ram8(g, WRAM_PLAYER_SHOT_CONTROL) & 4u) != 0u) {
            if (ram8(g, WRAM_PLAYER_WEAPON) == 0x12u) {
                step_anim(g);
                draw_on_screen(g);
                return;
            }
            set_ram8(g, WRAM_PLAYER_SHOT_CONTROL, ram8(g, WRAM_PLAYER_SHOT_CONTROL) & 0xFBu);
        }
        remove_object(g);
        return;
    }
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u) {
        remove_object(g);
        return;
    }
    step_anim(g);
    draw_on_screen(g);
}
