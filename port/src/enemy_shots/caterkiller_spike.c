#include "helpers.h"

ROUTINE(update_caterkiller_spike) {
    g->y = (uint8_t)g->y;
    switch (obj8(g, OBJ_STATE)) {
    case 0u: caterkiller_spike_start(g); break;
    case 2u: caterkiller_spike_run(g); break;
    case 4u: caterkiller_spike_remove(g); break;
    case 6u:
    case 8u:
    case 0x0Au: caterkiller_spike_resume(g); break;
    default: break;
    }
}

ROUTINE(caterkiller_spike_start) {
    set_obj8(g, OBJ_LAYER, 2u);
    set_obj8(g, OBJ_DAMAGE, 3u);
    set_obj8(g, OBJ_HEALTH, 0x20u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    set_obj8(g, OBJ_WEAKNESS, 1u);
    set_obj8(g, OBJ_GROUP, obj8(g, OBJ_ATTR));
    if ((obj8(g, OBJ_ATTR) & 0x40u) != 0u) {
        add_obj8(g, OBJ_PARAM, 1);
        add_obj8(g, OBJ_PARAM, 1);
    }
    if (near8(g, obj16(g, 0x35u) + OBJ_DAMAGE) != 2u) {
        add_obj8(g, OBJ_DAMAGE, 1);
    }
    start_anim(g, 3u);
    set_obj16(g, 0x38u, obj16(g, OBJ_X));
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_Y_ACCEL, 0u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)CATERKILLER_SPIKE_START_DATA);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
    g->y = (uint8_t)g->y;
}

ROUTINE(caterkiller_spike_resume) {
    set_obj8(g, OBJ_STATE, 2u);
    caterkiller_spike_run(g);
}

ROUTINE(caterkiller_spike_run) {
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_GROUP));
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: caterkiller_spike_grow(g); break;
    case 2u: caterkiller_spike_fly_out(g); break;
    case 4u: caterkiller_spike_pause(g); break;
    case 6u: caterkiller_spike_fly_back(g); break;
    default: break;
    }
    step_anim(g);
    uint16_t second = g->y;
    check_far_off_screen(g);
    uint8_t index_2 = 0u;
    uint8_t index_3 = 0u;
    if (g->c) {
        index_2 = second;
    } else {
        uint8_t index = 0u;
        if (obj8(g, OBJ_SUB_STATE) != 0u) {
            index = second;
        } else {
            take_shot_hits(g);
            if (g->z) {
                index = (uint8_t)g->y;
            } else {
                set_obj8(g, OBJ_HEALTH, 0x20u);
                index = (uint8_t)g->y;
            }
        }
        g->y = index;
        hurt_player_on_touch(g);
        uint16_t second_2 = g->y;
        draw_on_screen(g);
        if (obj8(g, OBJ_VISIBLE) == 0u) {
            index_2 = second_2;
        } else {
            if (near8(g, obj16(g, 0x35u) + OBJ_STATE) < 4u) {
                index_3 = second_2;
                g->y = index_3;
                return;
            }
            index_2 = second_2;
        }
    }
    set_obj8(g, OBJ_STATE, 4u);
    index_3 = index_2;
    g->y = index_3;
}

ROUTINE(caterkiller_spike_grow) {
    uint16_t second = g->y;
    caterkiller_spike_follow_owner(g);
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        index = second;
    } else {
        caterkiller_spike_place_at_corner(g);
        caterkiller_spike_set_speed(g);
        start_anim(g, 4u);
        set_obj8(g, OBJ_INVULNERABLE, 1u);
        set_obj8(g, 0x3Au, 0x43u);
        set_obj8(g, OBJ_SUB_STATE, 2u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(caterkiller_spike_fly_out) {
    move_object(g);
    add_obj8(g, 0x3Au, -1);
    if (obj8(g, 0x3Au) == 0u) {
        set_obj8(g, 0x3Au, 0x30u);
        set_obj8(g, OBJ_SUB_STATE, 4u);
    }
}

ROUTINE(caterkiller_spike_pause) {
    add_obj8(g, 0x3Au, -1);
    if (obj8(g, 0x3Au) == 0u) {
        set_obj16(g, OBJ_Y_SPEED, 0u - obj16(g, OBJ_Y_SPEED));
        set_obj16(g, OBJ_X_SPEED, 0u - obj16(g, OBJ_X_SPEED));
        set_obj8(g, OBJ_SUB_STATE, 6u);
    }
}

ROUTINE(caterkiller_spike_fly_back) {
    move_object(g);
    if ((obj8(g, OBJ_ATTR) & 0x40u) != 0u) {
        if (obj16(g, OBJ_X) >= obj16(g, 0x38u)) {
            return;
        }
    } else if (obj16(g, OBJ_X) < obj16(g, 0x38u)) {
        return;
    }
    set_obj8(g, OBJ_STATE, 4u);
}

ROUTINE(caterkiller_spike_remove) {
    remove_enemy(g);
}

ROUTINE(caterkiller_spike_follow_owner) {
    set_obj16(g, OBJ_Y, near16(g, obj16(g, 0x35u) + OBJ_Y));
    set_obj16(g, OBJ_X, near16(g, obj16(g, 0x35u) + OBJ_X));
}

ROUTINE(caterkiller_spike_place_at_corner) {
    uint16_t x = obj16(g, OBJ_X);
    set_obj16(g, OBJ_X, x + rom16(g, CATERKILLER_SPIKE_PLACE_AT_CORNER_DATA_2 + (uint8_t)(obj8(g, OBJ_PARAM) << 2)));
    uint16_t value = (obj16(g, OBJ_Y) + rom16(g, CATERKILLER_SPIKE_PLACE_AT_CORNER_DATA_2 + (uint8_t)((obj8(g, OBJ_PARAM) << 2) + 2u))) + (((uint32_t)x + rom16(g, CATERKILLER_SPIKE_PLACE_AT_CORNER_DATA_2 + (uint8_t)(obj8(g, OBJ_PARAM) << 2)) > 0xFFFFu) ? 1u : 0u);
    set_obj16(g, OBJ_Y, value);
    set_obj16(g, OBJ_HITBOX, (uint16_t)CATERKILLER_SPIKE_PLACE_AT_CORNER_DATA);
}

ROUTINE(caterkiller_spike_set_speed) {
    set_obj16(g, OBJ_X_SPEED, rom16(g, CIRCLE_X_SPEEDS + (uint8_t)(rom8(g, CATERKILLER_SPIKE_SET_SPEED_DATA + obj8(g, OBJ_PARAM)) << 2)));
    set_obj16(g, OBJ_Y_SPEED, rom16(g, CIRCLE_Y_SPEEDS + (uint8_t)(rom8(g, CATERKILLER_SPIKE_SET_SPEED_DATA + obj8(g, OBJ_PARAM)) << 2)));
    g->a = rom16(g, CIRCLE_Y_SPEEDS + (uint8_t)(rom8(g, CATERKILLER_SPIKE_SET_SPEED_DATA + obj8(g, OBJ_PARAM)) << 2));
}
