#include "helpers.h"

ROUTINE(update_spiral_shot_orb) {
    if ((ram8(g, WRAM_MESSAGE_FLAGS + 1u) & 0x40u) != 0u) {
        remove_object(g);
        return;
    }
    if (obj8(g, OBJ_STATE) == 0u) {
        set_obj8(g, OBJ_ACTIVE, 0x88u);
        add_ram8(g, WRAM_PLAYER_SHOT_TRAIL_COUNT, 1);
        add_obj8(g, OBJ_STATE, 1);
        set_obj8(g, OBJ_SPRITE_SET, 0x3Au);
        start_anim(g, 4u);
    }
    uint16_t value = near16(g, obj16(g, OBJ_SPAWN_FLAG) + 0x3Du) + rom16(g, UPDATE_SPIRAL_SHOT_ORB_DATA + (uint16_t)(obj8(g, OBJ_PARAM) << 1));
    g->db = 0x7Fu;
    if (mem16(g, 0x7F0000u + (uint32_t)obj16(g, OBJ_X_SPEED) + (uint8_t)value) == 0xFFFFu) {
        g->db = 6u;
        add_ram8(g, WRAM_PLAYER_SHOT_TRAIL_COUNT, -1);
        g->y = (uint8_t)value;
        remove_object(g);
        return;
    }
    set_obj16(g, OBJ_X, mem16(g, 0x7F0000u + (uint32_t)obj16(g, OBJ_X_SPEED) + (uint8_t)value));
    set_obj16(g, OBJ_Y, mem16(g, 0x7F0000u + (uint32_t)obj16(g, OBJ_X_SPEED) + (uint16_t)((uint8_t)value + 2u)));
    uint16_t value_3 = (uint8_t)value + 4u;
    set_obj8(g, OBJ_LAYER, mem8(g, 0x7F0000u + (uint32_t)obj16(g, OBJ_X_SPEED) + value_3));
    g->db = 6u;
    uint16_t value_2 = (uint8_t)value_3;
    g->y = value_2;
    draw_on_screen(g);
}
