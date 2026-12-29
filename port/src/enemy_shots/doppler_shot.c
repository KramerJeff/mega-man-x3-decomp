#include "helpers.h"

ROUTINE(update_doppler_shot) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: doppler_shot_start(g); break;
    case 2u: doppler_shot_run(g); break;
    case 4u: doppler_shot_remove(g); break;
    case 6u: doppler_shot_caught(g); break;
    case 8u: doppler_shot_resume(g); break;
    case 0x0Au: doppler_shot_stunned(g); break;
    default: break;
    }
}

ROUTINE(doppler_shot_caught) {
    if ((obj8(g, 0x33u) & 0x80u) == 0u) {
        add_obj8(g, OBJ_INVULNERABLE, -1);
        if (obj8(g, OBJ_INVULNERABLE) != 0u) {
            doppler_shot_run(g);
            return;
        }
    }
    run_gravity_well_catch(g);
}

ROUTINE(doppler_shot_resume) {
    set_obj8(g, OBJ_SUB_STATE, 2u);
    doppler_shot_run(g);
}

ROUTINE(doppler_shot_stunned) {
    run_enemy_stun(g);
    doppler_shot_run(g);
}

ROUTINE(doppler_shot_start) {
    switch (obj8(g, OBJ_PARAM)) {
    case 0u: doppler_energy_ball_start(g); break;
    case 2u: doppler_barrier_start(g); break;
    default: break;
    }
}

ROUTINE(doppler_energy_ball_start) {
    uint8_t index = 0u;
    if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
        index = 0u;
    } else {
        index = 2u;
    }
    set_obj16(g, OBJ_HITBOX, (uint16_t)DOPPLER_ENERGY_BALL_START_DATA);
    set_obj16(g, OBJ_X, obj16(g, OBJ_X) + rom16(g, DOPPLER_ENERGY_BALL_START_DATA_2 + index));
    add_obj8(g, OBJ_Y, -5);
    set_obj8(g, OBJ_HEALTH, 6u);
    set_obj8(g, OBJ_DAMAGE, 6u);
    set_obj8(g, OBJ_STATE, 2u);
    direction_to_player(g);
    set_obj16(g, OBJ_X_SPEED, rom16(g, DIRECTION_X_SPEEDS + (uint8_t)((uint8_t)g->a << 2)) << 1);
    set_obj16(g, OBJ_Y_SPEED, rom16(g, DIRECTION_Y_SPEEDS + (uint8_t)((uint8_t)g->a << 2)) << 1);
    g->a = (high_byte(obj16(g, OBJ_Y_SPEED)) << 8) | 2u;
    set_anim(g);
}

ROUTINE(doppler_barrier_start) {
    set_obj8(g, OBJ_ACTIVE, obj8(g, OBJ_ACTIVE) | 0x40u);
    set_obj8(g, OBJ_HITBOX, 0x35u);
    set_obj8(g, OBJ_HITBOX + 1u, 0xEEu);
    set_obj8(g, OBJ_WEAKNESS, 0x0Du);
    set_obj8(g, OBJ_HEALTH, 8u);
    set_obj8(g, OBJ_DAMAGE, 8u);
    set_obj8(g, OBJ_STATE, 2u);
    start_anim(g, 3u);
}

ROUTINE(doppler_shot_run) {
    switch (obj8(g, OBJ_PARAM)) {
    case 0u: doppler_energy_ball_run(g); break;
    case 2u: doppler_barrier_run(g); break;
    default: break;
    }
}

ROUTINE(doppler_energy_ball_run) {
    uint8_t index = 0u;
    if (ram8(g, WRAM_SCENE_VARS + 1u) != 4u) {
        move_object(g);
        draw_on_screen(g);
        hurt_player_on_touch(g);
        if (obj8(g, OBJ_VISIBLE) != 0u) {
            step_anim(g);
            return;
        }
        index = (uint8_t)g->y;
    } else {
        index = (uint8_t)g->y;
    }
    set_obj8(g, OBJ_STATE, 4u);
    g->y = index;
}

ROUTINE(doppler_barrier_run) {
    if (ram8(g, WRAM_SCENE_VARS + 1u) != 4u) {
        switch (obj8(g, OBJ_SUB_STATE)) {
        case 0u: doppler_barrier_form(g); break;
        case 2u: doppler_barrier_hold(g); break;
        case 4u: doppler_barrier_dash(g); break;
        default: break;
        }
        return;
    }
    set_obj8(g, OBJ_STATE, 4u);
}

ROUTINE(doppler_barrier_form) {
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, OBJ_SUB_STATE, 2u);
        start_anim(g, 4u);
        index = (uint8_t)g->y;
    }
    draw_on_screen(g);
    g->y = index;
    take_shot_hits(g);
    hurt_player_on_touch(g);
    step_anim(g);
}

ROUTINE(doppler_barrier_hold) {
    set_obj16(g, OBJ_X, near16(g, obj16(g, 0x3Cu) + OBJ_X));
    uint16_t y = near16(g, obj16(g, 0x3Cu) + OBJ_Y);
    set_obj16(g, OBJ_Y, y);
    uint8_t index = 0u;
    uint8_t index_2 = 0u;
    if (ram8(g, WRAM_SCENE_VARS + 3u) == 0x0Cu) {
        set_obj8(g, OBJ_SUB_STATE, 4u);
        g->a = (high_byte(y) << 8) | 6u;
        set_anim(g);
        index = (uint8_t)g->y;
    } else {
        if ((ram8(g, WRAM_TASK_FRAMES) & 1u) == 0u) {
            index_2 = (uint8_t)g->y;
            g->y = index_2;
            take_shot_hits(g);
            hurt_player_on_touch(g);
            step_anim(g);
            return;
        }
        index = (uint8_t)g->y;
    }
    draw_on_screen(g);
    index_2 = index;
    g->y = index_2;
    take_shot_hits(g);
    hurt_player_on_touch(g);
    step_anim(g);
}

ROUTINE(doppler_barrier_dash) {
    uint16_t second = g->y;
    if (ram8(g, WRAM_SCENE_VARS + 3u) == 0x10u) {
        set_obj8(g, OBJ_STATE, 4u);
        return;
    }
    uint8_t value = 0u;
    if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
        value = near8(g, obj16(g, 0x3Cu) + OBJ_X) - 0x12u;
    } else {
        value = near8(g, obj16(g, 0x3Cu) + OBJ_X) + 0x12u;
    }
    set_obj8(g, OBJ_X, value);
    draw_on_screen(g);
    g->y = (uint8_t)second;
    take_shot_hits(g);
    hurt_player_on_touch(g);
    step_anim(g);
}

ROUTINE(doppler_shot_remove) {
    remove_enemy(g);
}
