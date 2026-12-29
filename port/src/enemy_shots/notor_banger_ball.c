#include "helpers.h"

ROUTINE(update_notor_banger_ball) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: notor_banger_ball_start(g); break;
    case 2u: notor_banger_ball_run(g); break;
    case 4u: notor_banger_ball_remove(g); break;
    case 6u: notor_banger_ball_caught(g); break;
    case 8u: notor_banger_ball_resume(g); break;
    case 0x0Au: notor_banger_ball_stunned(g); break;
    default: break;
    }
}

ROUTINE(notor_banger_ball_start) {
    set_obj16(g, OBJ_HITBOX, (uint16_t)NOTOR_BANGER_BALL_START_DATA);
    set_obj16(g, OBJ_X_SPEED, rom16(g, NOTOR_BANGER_BALL_START_DATA_2 + obj8(g, OBJ_Y_ACCEL)));
    uint16_t value = rom16(g, NOTOR_BANGER_BALL_START_DATA_3 + obj8(g, OBJ_Y_ACCEL));
    set_obj16(g, OBJ_Y_SPEED, value);
    set_obj8(g, OBJ_Y_ACCEL, 0x40u);
    set_obj8(g, OBJ_X_ACCEL, 0u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    set_obj8(g, OBJ_WEAKNESS, 2u);
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj8(g, OBJ_DAMAGE, 2u);
    set_obj8(g, OBJ_HEALTH, 1u);
    g->a = (high_byte(value) << 8) | 0x0Bu;
    set_anim(g);
    set_obj8(g, OBJ_STATE, 2u);
}

ROUTINE(notor_banger_ball_caught) {
    if ((obj8(g, 0x33u) & 0x80u) == 0u) {
        add_obj8(g, OBJ_INVULNERABLE, -1);
        if (obj8(g, OBJ_INVULNERABLE) != 0u) {
            notor_banger_ball_run(g);
            return;
        }
    }
    run_gravity_well_catch(g);
}

ROUTINE(notor_banger_ball_resume) {
    set_obj8(g, OBJ_STATE, 2u);
    notor_banger_ball_run(g);
}

ROUTINE(notor_banger_ball_stunned) {
    run_enemy_stun(g);
}

ROUTINE(notor_banger_ball_run) {
    uint16_t second = g->y;
    check_far_off_screen(g);
    uint8_t index_2 = 0u;
    if (g->c) {
        set_obj8(g, OBJ_SUB_STATE, 4u);
        index_2 = second;
    } else {
        move_brake_both(g);
        collide_terrain(g);
        uint8_t index = 0u;
        if ((obj8(g, OBJ_TERRAIN_TOUCH) & 0x0Fu) != 0u) {
            index = (uint8_t)g->y;
        } else {
            take_shot_hits(g);
            if (!g->z) {
                index = (uint8_t)g->y;
            } else {
                hurt_player_on_touch(g);
                if (g->z) {
                    draw_on_screen(g);
                    return;
                }
                index = (uint8_t)g->y;
            }
        }
        set_obj8(g, OBJ_SUB_STATE, 0u);
        index_2 = index;
    }
    set_obj8(g, OBJ_STATE, 4u);
    g->y = index_2;
}

ROUTINE(notor_banger_ball_remove) {
    if (obj8(g, OBJ_SUB_STATE) != 0u) {
        remove_enemy(g);
        return;
    }
    spawn_explosion(g);
    add_obj8(g, OBJ_SUB_STATE, 1);
}
