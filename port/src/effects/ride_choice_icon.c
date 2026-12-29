#include "helpers.h"

ROUTINE(update_ride_choice_icon) {
    if (near8(g, obj16(g, OBJ_SPAWN_FLAG) + OBJ_STATE) != 2u) {
        g->y = obj16(g, OBJ_SPAWN_FLAG);
        remove_object(g);
        return;
    }
    g->y = obj8(g, OBJ_SPAWN_FLAG);
    switch (obj8(g, OBJ_STATE)) {
    case 0u: ride_choice_icon_start(g); break;
    case 2u: ride_choice_icon_run(g); break;
    default: break;
    }
    uint16_t index = 0u;
    if (!g->c) {
        index = g->y;
    } else {
        if (near8(g, obj16(g, OBJ_SPAWN_FLAG) + 0x3Au) != 0u) {
            g->y = obj16(g, OBJ_SPAWN_FLAG);
            draw_on_screen(g);
            return;
        }
        index = obj16(g, OBJ_SPAWN_FLAG);
    }
    g->y = index;
}

ROUTINE(ride_choice_icon_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj8(g, OBJ_SPRITE_SET, 0x3Eu);
    set_obj8(g, OBJ_STEP, 0xFFu);
    set_obj8(g, OBJ_SUB_STATE, (obj8(g, OBJ_PARAM) & 0x7Fu) << 1);
    start_anim(g, rom8(g, RIDE_CHOICE_ICON_START_DATA_2 + (obj8(g, OBJ_PARAM) & 0x7Fu)));
    set_obj16(g, OBJ_Y, rom16(g, RIDE_CHOICE_ICON_START_DATA + (uint16_t)((obj8(g, OBJ_PARAM) & 0x7Fu) << 1)) + near16(g, obj16(g, OBJ_SPAWN_FLAG) + OBJ_Y));
    uint16_t value = 0u;
    if ((obj16(g, OBJ_TYPE) & 0x8000u) == 0u) {
        value = 0x0048u;
    } else {
        value = 0xFFB8u;
    }
    set_obj16(g, OBJ_X, value + near16(g, obj16(g, OBJ_SPAWN_FLAG) + OBJ_X));
    g->y = obj8(g, OBJ_SPAWN_FLAG);
    ride_choice_icon_run(g);
}

ROUTINE(ride_choice_icon_run) {
    ride_choice_icon_set_look(g);
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u:
    case 2u:
    case 4u:
    case 6u: ride_choice_icon_check_owned(g); break;
    case 8u: ride_choice_icon_follow_cursor(g); break;
    default: break;
    }
}

ROUTINE(ride_choice_icon_check_owned) {
    if ((ram8(g, WRAM_RIDE_ARMOURS_AND_CHIPS) & rom8(g, RIDE_CHOICE_ICON_CHECK_OWNED_DATA + (obj8(g, OBJ_PARAM) & 0x7Fu))) == 0u) {
        g->c = false;
        return;
    }
    g->c = true;
}

ROUTINE(ride_choice_icon_follow_cursor) {
    if (near8(g, obj16(g, OBJ_SPAWN_FLAG) + 0x34u) != obj8(g, OBJ_STEP)) {
        g->a = rom8(g, RIDE_CHOICE_ICON_FOLLOW_CURSOR_DATA + near8(g, obj16(g, OBJ_SPAWN_FLAG) + 0x34u));
        set_anim(g);
    }
    set_obj16(g, OBJ_Y, rom16(g, RIDE_CHOICE_ICON_START_DATA + (uint16_t)(near8(g, obj16(g, OBJ_SPAWN_FLAG) + 0x34u) << 1)) + near16(g, obj16(g, OBJ_SPAWN_FLAG) + OBJ_Y));
    set_obj8(g, OBJ_STEP, near8(g, obj16(g, OBJ_SPAWN_FLAG) + 0x34u));
    g->y = obj8(g, OBJ_SPAWN_FLAG);
    step_anim(g);
    g->c = true;
}

ROUTINE(ride_choice_icon_set_look) {
    set_obj8(g, OBJ_TILE_BASE, ram8(g, 0x1823Bu));
    set_obj8(g, OBJ_ATTR, ram8(g, 0x1833Bu));
}
