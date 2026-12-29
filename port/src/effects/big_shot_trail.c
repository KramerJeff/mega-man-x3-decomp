#include "helpers.h"

ROUTINE(update_big_shot_trail) {
    uint8_t index = 0u;
    if (obj8(g, OBJ_STATE) != 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, OBJ_ACTIVE, 0x88u);
        add_obj8(g, OBJ_STATE, 1);
        add_ram8(g, WRAM_PLAYER_SHOT_TRAIL_COUNT, 1);
        set_obj8(g, OBJ_LAYER, 2u);
        set_obj8(g, OBJ_SPRITE_SET, 0x9Eu);
        start_anim(g, 4u);
        uint16_t second = g->y;
        set_a8(g, 0xD8u);
        negate_if_mirrored(g);
        set_obj8(g, OBJ_X_ACCEL, (uint8_t)g->a);
        set_obj8(g, OBJ_Y_ACCEL, 0u);
        random(g);
        set_ram8(g, 0u, (uint8_t)g->a);
        set_ram8(g, 1u, 0u);
        g->a = rom16(g, UPDATE_BIG_SHOT_TRAIL_DATA_2 + obj8(g, OBJ_GROUP));
        negate_if_mirrored(g);
        set_obj16(g, OBJ_X_SPEED, g->a);
        set_obj16(g, OBJ_Y_SPEED, 0u);
        g->a = 0x0010u;
        negate_if_mirrored(g);
        set_obj16(g, OBJ_X, g->a + obj16(g, OBJ_X));
        uint16_t value = 0u;
        if ((rom8(g, UPDATE_BIG_SHOT_TRAIL_DATA + (obj8(g, OBJ_PARAM) & 0x0Fu)) & 0x80u) == 0u) {
            value = rom8(g, UPDATE_BIG_SHOT_TRAIL_DATA + (obj8(g, OBJ_PARAM) & 0x0Fu));
        } else {
            value = rom8(g, UPDATE_BIG_SHOT_TRAIL_DATA + (obj8(g, OBJ_PARAM) & 0x0Fu)) | 0xFF00u;
        }
        set_obj16(g, OBJ_Y, value + obj16(g, OBJ_Y));
        index = second;
    }
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        if ((obj16(g, OBJ_GROUP) & 0x4000u) != 0u) {
            if (((uint16_t)(near16(g, obj16(g, OBJ_SPAWN_FLAG) + OBJ_X) - obj16(g, OBJ_X)) & 0x8000u) != 0u) {
                add_ram8(g, WRAM_PLAYER_SHOT_TRAIL_COUNT, -1);
                g->y = index;
                remove_object(g);
                return;
            }
        } else if (((uint16_t)(near16(g, obj16(g, OBJ_SPAWN_FLAG) + OBJ_X) - obj16(g, OBJ_X)) & 0x8000u) == 0u) {
            add_ram8(g, WRAM_PLAYER_SHOT_TRAIL_COUNT, -1);
            g->y = index;
            remove_object(g);
            return;
        }
        move_brake_both_signed(g);
        g->y = index;
        step_anim(g);
        draw_on_screen(g);
        return;
    }
    add_ram8(g, WRAM_PLAYER_SHOT_TRAIL_COUNT, -1);
    g->y = index;
    remove_object(g);
}
