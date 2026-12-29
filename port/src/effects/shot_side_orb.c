#include "helpers.h"

ROUTINE(update_shot_side_orb) {
    if (obj8(g, OBJ_STATE) == 0u) {
        set_obj8(g, OBJ_ACTIVE, 0x88u);
        add_obj8(g, OBJ_STATE, 1);
        add_ram8(g, WRAM_PLAYER_SHOT_TRAIL_COUNT, 1);
        set_obj8(g, OBJ_GROUP, 0xFFu);
        set_obj8(g, OBJ_LAYER, 2u);
        if ((obj8(g, OBJ_PARAM) & 0xF0u) != 0u) {
            set_obj8(g, OBJ_SPRITE_SET, 0x3Au);
            start_anim(g, (obj8(g, OBJ_PARAM) & 0x0Fu) + 3u);
            set_obj8(g, OBJ_PARAM, obj8(g, OBJ_PARAM) & 0x0Fu);
        } else {
            set_obj8(g, OBJ_TILE_BASE, 0u);
            set_obj8(g, OBJ_SPRITE_SET, 0x0Du);
            start_anim(g, obj8(g, OBJ_PARAM) + 4u);
        }
    }
    uint8_t value = (near8(g, obj16(g, OBJ_SPAWN_FLAG) + 0x3Du) + rom16(g, UPDATE_SHOT_SIDE_ORB_DATA + (uint16_t)(obj8(g, OBJ_PARAM) << 1))) & 0x7Fu;
    g->db = 0x7Fu;
    if (mem16(g, 0x7F0000u + (uint32_t)obj16(g, OBJ_X_SPEED) + value) == 0xFFFFu) {
        g->db = 6u;
        add_ram8(g, WRAM_PLAYER_SHOT_TRAIL_COUNT, -1);
        g->y = value;
        remove_object(g);
        return;
    }
    set_obj16(g, OBJ_X, mem16(g, 0x7F0000u + (uint32_t)obj16(g, OBJ_X_SPEED) + value));
    uint16_t value_3 = value + 2u;
    set_obj16(g, OBJ_Y, mem16(g, 0x7F0000u + (uint32_t)obj16(g, OBJ_X_SPEED) + value_3));
    g->db = 6u;
    uint16_t value_2 = (uint8_t)value_3;
    g->y = value_2;
    step_anim(g);
    draw_on_screen(g);
}
