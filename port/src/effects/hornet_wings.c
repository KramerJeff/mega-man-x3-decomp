#include "effects/common.h"

ROUTINE(update_hornet_wings) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: hornet_wings_start(g); break;
    case 2u: hornet_wings_follow(g); break;
    case 4u: hornet_wings_boss_dying(g); break;
    default: break;
    }
}

ROUTINE(hornet_wings_start) {
    set_obj8(g, OBJ_LAYER, 8u);
    set_obj8(g, OBJ_SPRITE_SET, 0x52u);
    set_obj8(g, OBJ_STATE, 2u);
    start_anim(g, 2u);
}

ROUTINE(hornet_wings_follow) {
    uint16_t second = g->y;
    uint16_t y_accel = obj16(g, OBJ_Y_ACCEL);
    g->x = y_accel;
    hornet_wings_copy_position(g);
    set_obj8(g, OBJ_ATTR, near8(g, y_accel + OBJ_ATTR));
    if (ram8(g, WRAM_SCENE_VARS + 1u) != 4u) {
        draw_on_screen(g);
        g->y = (uint8_t)second;
        step_anim(g);
        return;
    }
    set_obj8(g, OBJ_STATE, ram8(g, WRAM_SCENE_VARS + 1u));
    start_anim(g, 3u);
    draw_on_screen(g);
}

ROUTINE(hornet_wings_boss_dying) {
    uint16_t second = g->y;
    uint16_t y_accel = obj16(g, OBJ_Y_ACCEL);
    g->x = y_accel;
    hornet_wings_copy_position(g);
    set_obj8(g, OBJ_ATTR, near8(g, y_accel + OBJ_ATTR));
    if (near8(g, y_accel + 0x34u) == 0u) {
        g->y = (uint8_t)second;
        draw_on_screen(g);
        return;
    }
    if ((near8(g, y_accel + 0x34u) & 0x80u) == 0u) {
        g->y = (uint8_t)second;
        return;
    }
    g->y = (uint8_t)second;
    remove_object(g);
}

ROUTINE(hornet_wings_copy_position) {
    set_obj16(g, OBJ_X, near16(g, g->x + OBJ_X));
    set_obj16(g, OBJ_Y, near16(g, g->x + OBJ_Y));
    g->a = obj16(g, OBJ_Y);
}
