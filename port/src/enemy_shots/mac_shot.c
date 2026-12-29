#include "helpers.h"

ROUTINE(update_mac_shot) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: mac_shot_start(g); break;
    case 2u:
    case 6u:
    case 8u:
    case 0x0Au: mac_shot_run(g); break;
    case 4u: mac_shot_remove(g); break;
    default: break;
    }
}

ROUTINE(mac_shot_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_DAMAGE, 2u);
    start_anim(g, (obj8(g, OBJ_PARAM) & 0x0Fu) + 9u);
    add_obj8(g, OBJ_ATTR, 2);
    if ((obj8(g, OBJ_PARAM) & 0x80u) != 0u) {
        set_obj8(g, OBJ_SUB_STATE, 4u);
    } else {
        set_obj8(g, OBJ_SUB_STATE, obj8(g, OBJ_PARAM) << 1);
    }
    set_obj16(g, OBJ_HITBOX, (uint16_t)MAC_SHOT_START_DATA);
    if ((obj16(g, OBJ_TYPE) & 0x8000u) != 0u) {
        set_obj16(g, OBJ_X_SPEED, 0xF800u);
    }
    draw_on_screen(g);
}

ROUTINE(mac_shot_run) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: mac_shot_big(g); break;
    case 2u: mac_shot_rapid(g); break;
    case 4u: mac_shot_catch(g); break;
    default: break;
    }
}

ROUTINE(mac_shot_big) {
    move_object(g);
    g->x = 0x09D8u;
    check_overlap(g);
    if (!g->c) {
        if (obj8(g, OBJ_VISIBLE) == 0u) {
            set_obj8(g, OBJ_STATE, 4u);
            return;
        }
        step_anim(g);
        draw_on_screen(g);
        return;
    }
    set_obj8(g, OBJ_STATE, 4u);
    damage_player_long(g);
    start_anim(g, 8u);
    draw_on_screen(g);
}

ROUTINE(mac_shot_rapid) {
    move_object(g);
    hurt_player_on_touch(g);
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        set_obj8(g, OBJ_STATE, 4u);
        return;
    }
    step_anim(g);
    draw_on_screen(g);
}

ROUTINE(mac_shot_catch) {
    move_object_x(g);
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        set_obj8(g, OBJ_STATE, 4u);
        return;
    }
    step_anim(g);
    draw_on_screen(g);
}

ROUTINE(mac_shot_remove) {
    remove_enemy(g);
}
