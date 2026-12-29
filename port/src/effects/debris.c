#include "helpers.h"

ROUTINE(update_debris) {
    if (obj8(g, OBJ_STATE) == 0u) {
        add_obj8(g, OBJ_STATE, 1);
        if (obj8(g, OBJ_TYPE) == 0x37u) {
            set_obj8(g, OBJ_ACTIVE, 0x88u);
        }
        if ((obj8(g, OBJ_ATTR) & 0x0Fu) == 0u) {
            set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0x71u);
            set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | (ram8(g, 0x18300u + g->x) & 0x0Fu));
        }
        g->a = obj8(g, OBJ_PARAM) & 0x7Fu;
        set_anim(g);
        set_obj8(g, OBJ_GROUP, 0u);
        if ((obj16(g, OBJ_TYPE) & 0x8000u) == 0u) {
            set_obj16(g, OBJ_Y_ACCEL, 0x0030u);
            random(g);
            set_obj16(g, OBJ_X_SPEED, rom16(g, BLINKING_DEBRIS_START_DATA + ((uint8_t)g->a & 0x0Eu)));
            random(g);
            set_obj16(g, OBJ_Y_SPEED, rom16(g, BLINKING_DEBRIS_START_DATA_2 + ((uint8_t)g->a & 0x0Eu)));
        }
        set_obj8(g, OBJ_PARAM, (g->dp - 0x1818u) & 0x20u);
        return;
    }
    if ((obj8(g, OBJ_Y_ACCEL) == 0u || (obj8(g, OBJ_Y_SPEED + 1u) & 0x80u) != 0u || (obj8(g, OBJ_Y_SPEED + 1u) | obj8(g, OBJ_Y_SPEED)) == 0u) && obj8(g, OBJ_TYPE) != 0x37u) {
        set_obj8(g, OBJ_ACTIVE, obj8(g, OBJ_ACTIVE) | 0x40u);
    }
    if (obj16(g, OBJ_SPAWN_FLAG) != 0u && obj16(g, OBJ_SPAWN_FLAG) < obj16(g, OBJ_Y)) {
        set_obj16(g, OBJ_Y, obj16(g, OBJ_SPAWN_FLAG));
        set_obj16(g, OBJ_SPAWN_FLAG, 0u);
        set_obj16(g, OBJ_Y_SPEED, (uint16_t)(0u - obj16(g, OBJ_Y_SPEED)) >> 1);
    }
    add_obj8(g, OBJ_GROUP, 1);
    check_far_off_screen(g);
    if (g->c) {
        if (obj8(g, OBJ_TYPE) == 0x37u) {
            add_ram8(g, WRAM_PLAYER_SHOT_TRAIL_COUNT, -1);
        }
        remove_object(g);
        return;
    }
    move_brake_both(g);
    step_anim(g);
    if (obj8(g, OBJ_PARAM) == 0u) {
        if ((obj8(g, OBJ_GROUP) & 1u) == 0u) {
            return;
        }
    } else if ((obj8(g, OBJ_GROUP) & 1u) != 0u) {
        return;
    }
    draw_on_screen(g);
}
