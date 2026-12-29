#include "helpers.h"

ROUTINE(update_walk_blaster_shot) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: walk_blaster_shot_start(g); break;
    case 2u: walk_blaster_shot_run(g); break;
    case 4u: walk_blaster_shot_remove(g); break;
    case 6u: walk_blaster_shot_caught(g); break;
    case 8u: walk_blaster_shot_resume(g); break;
    case 0x0Au: walk_blaster_shot_stunned(g); break;
    default: break;
    }
}

ROUTINE(walk_blaster_shot_start) {
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj8(g, OBJ_DAMAGE, 1u);
    set_obj8(g, OBJ_HEALTH, 1u);
    set_obj8(g, OBJ_INVULNERABLE, 1u);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_X_ACCEL, 0u);
    set_obj8(g, OBJ_Y_ACCEL, 0u);
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0u);
    set_obj8(g, 0x34u, 0x40u);
    uint16_t value = 0u;
    if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
        value = 0xFD00u;
    } else {
        value = 0x0300u;
    }
    set_obj16(g, OBJ_X_SPEED, value);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)WALK_BLASTER_SHOT_START_DATA);
    g->a = (high_byte((uint16_t)WALK_BLASTER_SHOT_START_DATA) << 8) | 6u;
    set_anim(g);
}

ROUTINE(walk_blaster_shot_caught) {
    if ((obj8(g, 0x33u) & 0x80u) == 0u) {
        add_obj8(g, OBJ_INVULNERABLE, -1);
        if (obj8(g, OBJ_INVULNERABLE) != 0u) {
            walk_blaster_shot_run(g);
            return;
        }
    }
    run_gravity_well_catch(g);
}

ROUTINE(walk_blaster_shot_resume) {
    set_obj8(g, OBJ_STATE, 2u);
    walk_blaster_shot_run(g);
}

ROUTINE(walk_blaster_shot_stunned) {
    run_enemy_stun(g);
}

ROUTINE(walk_blaster_shot_run) {
    uint16_t second = g->y;
    move_object(g);
    draw_on_screen(g);
    uint8_t index = 0u;
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        set_obj8(g, OBJ_SUB_STATE, 1u);
        index = second;
    } else {
        hurt_player_on_touch(g);
        step_anim(g);
        add_obj8(g, 0x34u, -1);
        if (obj8(g, 0x34u) != 0u) {
            return;
        }
        set_obj8(g, 0x34u, 0x20u);
        set_obj8(g, OBJ_SUB_STATE, 0u);
        index = (uint8_t)g->y;
    }
    set_obj8(g, OBJ_STATE, 4u);
    g->y = index;
}

ROUTINE(walk_blaster_shot_remove) {
    uint8_t index = 0u;
    if (obj8(g, OBJ_SUB_STATE) != 0u) {
        index = (uint8_t)g->y;
    } else {
        move_object(g);
        step_anim(g);
        add_obj8(g, 0x34u, -1);
        if (obj8(g, 0x34u) != 0u) {
            if ((int8_t)((uint8_t)g->a - 0x20u) < 0) {
                if ((int8_t)((uint8_t)g->a - 0x10u) >= 0) {
                    if (((uint8_t)g->a & 3u) == 0u) {
                        draw_on_screen(g);
                    }
                } else if (((uint8_t)g->a & 7u) == 0u) {
                    draw_on_screen(g);
                }
                return;
            }
            if (((uint8_t)g->a & 1u) != 0u) {
                return;
            }
            draw_on_screen(g);
            return;
        }
        index = (uint8_t)g->y;
    }
    remove_enemy(g);
    g->y = index;
}
