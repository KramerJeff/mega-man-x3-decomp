#include "helpers.h"

#define SHELL_BLINK_TIMER 0x36u
#define SHELL_CORE 0x3Eu
#define CORE_SHELL_TIMER 0x35u
#define CORE_HAS_SHELL 0x3Au

ROUTINE(update_de_voux_shell) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: de_voux_shell_start(g); break;
    case 2u: de_voux_shell_run(g); break;
    case 4u: de_voux_shell_remove(g); break;
    case 6u: de_voux_shell_caught(g); break;
    case 8u: de_voux_shell_resume(g); break;
    case 0x0Au: de_voux_shell_stunned(g); break;
    default: break;
    }
}

ROUTINE(de_voux_shell_start) {
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_GROUP, obj8(g, OBJ_ATTR));
    switch (obj8(g, OBJ_STEP)) {
    case 0u: de_voux_shell_start_whole(g); break;
    case 2u: de_voux_shell_piece_start(g); break;
    default: break;
    }
}

ROUTINE(de_voux_shell_start_whole) {
    set_obj8(g, OBJ_DAMAGE, 6u);
    set_obj8(g, OBJ_HEALTH, 9u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    set_obj8(g, OBJ_ACTIVE, obj8(g, OBJ_ACTIVE) | 0x40u);
    set_obj8(g, OBJ_WEAKNESS, 2u);
    start_anim(g, 0u);
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 1u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)DE_VOUX_SHELL_START_WHOLE_DATA);
}

ROUTINE(de_voux_shell_piece_start) {
    set_obj8(g, OBJ_DAMAGE, 2u);
    set_obj8(g, OBJ_HEALTH, 2u);
    set_obj8(g, OBJ_INVULNERABLE, 2u);
    set_obj16(g, OBJ_X_SPEED, (rom16(g, DIRECTION_X_SPEEDS + (uint8_t)(obj8(g, OBJ_PARAM) << 2)) << 1) + rom16(g, DIRECTION_X_SPEEDS + (uint8_t)(obj8(g, OBJ_PARAM) << 2)));
    set_obj16(g, OBJ_Y_SPEED, (rom16(g, DIRECTION_Y_SPEEDS + (uint8_t)(obj8(g, OBJ_PARAM) << 2)) << 1) + rom16(g, DIRECTION_Y_SPEEDS + (uint8_t)(obj8(g, OBJ_PARAM) << 2)));
    set_obj16(g, OBJ_HITBOX, (uint16_t)DE_VOUX_SHELL_PIECE_START_DATA);
    set_obj8(g, OBJ_Y_ACCEL, 0u);
    set_obj8(g, OBJ_X_ACCEL, 0u);
    set_obj8(g, OBJ_SUB_STATE, 6u);
    g->a = (high_byte((uint16_t)DE_VOUX_SHELL_PIECE_START_DATA) << 8) | 3u;
    set_anim(g);
}

ROUTINE(de_voux_shell_caught) {
    if ((obj8(g, 0x33u) & 0x80u) == 0u) {
        add_obj8(g, OBJ_INVULNERABLE, -1);
        if (obj8(g, OBJ_INVULNERABLE) != 0u) {
            de_voux_shell_run(g);
            return;
        }
    }
    run_gravity_well_catch(g);
}

ROUTINE(de_voux_shell_resume) {
    set_obj8(g, OBJ_STATE, 2u);
    de_voux_shell_run(g);
}

ROUTINE(de_voux_shell_stunned) {
    run_enemy_stun(g);
    if (obj8(g, OBJ_HEALTH) == 0u) {
        set_obj8(g, OBJ_STATE, 2u);
        set_obj8(g, OBJ_SUB_STATE, 2u);
    }
}

ROUTINE(de_voux_shell_run) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: de_voux_shell_cover_core(g); break;
    case 2u: de_voux_shell_break(g); break;
    case 4u: de_voux_shell_blink_out(g); break;
    case 6u: de_voux_shell_piece_fly_in(g); break;
    case 8u: de_voux_shell_piece_wait(g); break;
    case 0x0Au: de_voux_shell_piece_fall(g); break;
    default: break;
    }
}

ROUTINE(de_voux_shell_remove) {
    uint8_t index = 0u;
    if (obj8(g, OBJ_SUB_STATE) != 0u) {
        index = (uint8_t)g->y;
    } else {
        set_near8(g, obj16(g, 0x3Eu) + 0x3Au, 0u);
        set_near8(g, obj16(g, 0x3Eu) + 0x36u, 0x30u);
        set_near8(g, obj16(g, 0x3Eu) + OBJ_SUB_STATE, 0x0Cu);
        index = (uint8_t)g->y;
    }
    remove_enemy(g);
    g->y = index;
}

static void lose_shell(Game *g) {
    uint16_t core = obj16(g, SHELL_CORE);
    set_near8(g, core + CORE_HAS_SHELL, 0u);
    set_near8(g, core + CORE_SHELL_TIMER, 0u);
    set_obj8(g, OBJ_SUB_STATE, 2u);
}

ROUTINE(de_voux_shell_cover_core) {
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | obj8(g, OBJ_GROUP));
    draw_on_screen(g);
    uint16_t core = obj16(g, SHELL_CORE);
    if (near8(g, core) == 0u || near8(g, core + OBJ_STATE) == 4u) {
        set_obj8(g, OBJ_STATE, 4u);
        set_obj8(g, OBJ_SUB_STATE, 4u);
        return;
    }
    switch (near8(g, core + OBJ_SUB_STATE)) {
    case 0u:
    case 2u: return;
    case 0x0Au:
        set_obj8(g, SHELL_BLINK_TIMER, 0x20u);
        set_obj8(g, OBJ_SUB_STATE, 4u);
        return;
    default: break;
    }
    hurt_player_on_touch(g);
    take_shot_hits(g);
    if (!g->z) {
        if (g->n) {
            lose_shell(g);
            return;
        }
        set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xF1u);
    }
    step_anim(g);
}

ROUTINE(de_voux_shell_break) {
    set_ram8(g, 0u, 2u);
    set_ram8(g, 1u, 0x2Bu);
    set_a8(g, 3u);
    spawn_debris_piece(g);
    set_a8(g, 3u);
    spawn_debris_piece(g);
    set_a8(g, 4u);
    spawn_debris_piece(g);
    set_a8(g, 5u);
    spawn_debris_piece(g);
    set_obj8(g, OBJ_STATE, 4u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
}

ROUTINE(de_voux_shell_blink_out) {
    if (obj8(g, 0x36u) == 0u) {
        set_obj8(g, OBJ_STATE, 4u);
        set_obj8(g, OBJ_SUB_STATE, 4u);
        return;
    }
    if ((int8_t)(obj8(g, 0x36u) - 0x20u) < 0) {
        if ((int8_t)(obj8(g, 0x36u) - 0x10u) >= 0) {
            if ((obj8(g, 0x36u) & 3u) == 0u) {
                draw_on_screen(g);
            }
        } else if ((obj8(g, 0x36u) & 7u) == 0u) {
            draw_on_screen(g);
        }
        add_obj8(g, 0x36u, -1);
        return;
    }
    if ((obj8(g, 0x36u) & 1u) != 0u) {
        add_obj8(g, 0x36u, -1);
        return;
    }
    draw_on_screen(g);
    add_obj8(g, 0x36u, -1);
}

ROUTINE(de_voux_shell_piece_fly_in) {
    uint16_t second = g->y;
    draw_on_screen(g);
    move_brake_both_signed(g);
    if (near8(g, obj16(g, 0x3Eu)) == 0u || near8(g, obj16(g, 0x3Eu) + OBJ_STATE) == 4u) {
        set_obj8(g, OBJ_SUB_STATE, 0x0Au);
        set_obj8(g, OBJ_Y_ACCEL, 0x40u);
        set_obj8(g, OBJ_Y_SPEED, 0u);
        set_obj8(g, OBJ_Y_SPEED + 1u, 0u);
        set_obj8(g, OBJ_X_SPEED, 0u);
        set_obj8(g, OBJ_X_SPEED + 1u, 0u);
        g->y = (uint8_t)second;
        return;
    }
    uint16_t value_3 = obj16(g, OBJ_X) - near16(g, obj16(g, 0x3Eu) + OBJ_X);
    uint16_t value = 0u;
    if ((value_3 & 0x8000u) == 0u) {
        value = value_3;
    } else {
        uint16_t value_2 = 0u - value_3;
        value = value_2;
    }
    if ((int16_t)(value - 0x000Au) < 0) {
        set_obj8(g, 0x36u, 0x10u);
        set_obj8(g, OBJ_SUB_STATE, 8u);
    }
    g->y = (uint8_t)second;
    hurt_player_on_touch(g);
}

ROUTINE(de_voux_shell_piece_wait) {
    draw_on_screen(g);
    add_obj8(g, 0x36u, -1);
    if (obj8(g, 0x36u) == 0u) {
        set_obj8(g, OBJ_STATE, 4u);
        set_obj8(g, OBJ_SUB_STATE, 4u);
    }
}

ROUTINE(de_voux_shell_piece_fall) {
    draw_on_screen(g);
    if (obj8(g, OBJ_VISIBLE) != 0u) {
        move_brake_both_signed(g);
        return;
    }
    set_obj8(g, OBJ_STATE, 4u);
    set_obj8(g, OBJ_SUB_STATE, 4u);
}
