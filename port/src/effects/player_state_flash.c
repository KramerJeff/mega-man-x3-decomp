#include "helpers.h"

ROUTINE(update_player_state_flash) {
    uint8_t index = 0u;
    if (obj8(g, OBJ_STATE) != 0u) {
        index = (uint8_t)g->y;
    } else {
        add_obj8(g, OBJ_STATE, 1);
        set_obj8(g, OBJ_ACTIVE, obj8(g, OBJ_ACTIVE) | 0x80u);
        set_obj8(g, OBJ_TILE_BASE, 0u);
        set_obj8(g, OBJ_LAYER, 2u);
        set_obj8(g, OBJ_ATTR, (obj8(g, OBJ_ATTR) & 0x70u) | 2u);
        set_obj16(g, OBJ_X, ram16(g, WRAM_PLAYER_X));
        uint16_t player_y = ram16(g, WRAM_PLAYER_Y);
        set_obj16(g, OBJ_Y, player_y);
        if (obj8(g, OBJ_PARAM) != 3u) {
            set_obj8(g, OBJ_SPRITE_SET, 0x60u);
            g->a = (high_byte(player_y) << 8) | rom8(g, UPDATE_PLAYER_STATE_FLASH_DATA + obj8(g, OBJ_PARAM));
            set_anim(g);
            return;
        }
        set_obj8(g, OBJ_SPRITE_SET, 0x39u);
        g->a = (high_byte(player_y) << 8) | 0u;
        set_anim(g);
        index = (uint8_t)g->y;
    }
    if (obj8(g, OBJ_PARAM) == 0u) {
        set_obj16(g, OBJ_X, ram16(g, WRAM_PLAYER_X));
        set_obj16(g, OBJ_Y, ram16(g, WRAM_PLAYER_Y));
    }
    if (ram8(g, WRAM_PLAYER_SUB_STATE) != rom8(g, UPDATE_PLAYER_STATE_FLASH_DATA_2 + obj8(g, OBJ_PARAM)) || (obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u) {
        g->y = index;
        remove_object(g);
        return;
    }
    draw_on_screen(g);
    g->y = index;
    step_anim(g);
}
