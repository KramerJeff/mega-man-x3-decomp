#include "helpers.h"

ROUTINE(update_rhino_drill) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: rhino_drill_start(g); break;
    case 2u: rhino_drill_run(g); break;
    case 4u: rhino_drill_remove(g); break;
    case 6u: rhino_drill_caught(g); break;
    case 8u: rhino_drill_resume(g); break;
    case 0x0Au: rhino_drill_stunned(g); break;
    default: break;
    }
}

ROUTINE(rhino_drill_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
    set_obj8(g, OBJ_WEAKNESS, 0x0Du);
}

ROUTINE(rhino_drill_caught) {
    if ((obj8(g, 0x33u) & 0x80u) == 0u) {
        add_obj8(g, OBJ_INVULNERABLE, -1);
        if (obj8(g, OBJ_INVULNERABLE) != 0u) {
            rhino_drill_run(g);
            return;
        }
    }
    run_gravity_well_catch(g);
}

ROUTINE(rhino_drill_resume) {
    set_obj8(g, OBJ_STATE, 2u);
    rhino_drill_run(g);
}

ROUTINE(rhino_drill_stunned) {
    run_enemy_stun_undrawn(g);
    rhino_drill_run(g);
}

ROUTINE(rhino_drill_run) {
    if (ram8(g, WRAM_SCENE_VARS + 1u) != 4u) {
        switch (obj8(g, 0x3Cu)) {
        case 0u: rhino_big_drill_run(g); break;
        case 2u: rhino_toss_run(g); break;
        case 4u: rhino_small_drill_run(g); break;
        default: break;
        }
        return;
    }
    set_obj8(g, OBJ_STATE, ram8(g, WRAM_SCENE_VARS + 1u));
    set_obj8(g, 0x3Cu, 6u);
    rhino_drill_remove(g);
}

ROUTINE(rhino_big_drill_run) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: rhino_big_drill_begin(g); break;
    case 2u: rhino_big_drill_line_up(g); break;
    case 4u: rhino_big_drill_fly(g); break;
    case 6u: rhino_big_drill_bore_into_wall(g); break;
    default: break;
    }
    take_shot_hits(g);
    if (g->n) {
        rhino_drill_end(g);
        spawn_explosion(g);
        return;
    }
    hurt_player_on_touch(g);
    draw_on_screen(g);
    step_anim(g);
}

ROUTINE(rhino_big_drill_begin) {
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)RHINO_BIG_DRILL_BEGIN_DATA);
    uint8_t index = 0u;
    if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
        index = 0u;
    } else {
        index = 2u;
    }
    set_obj16(g, OBJ_X, rom16(g, RHINO_BIG_DRILL_BEGIN_DATA_2 + index) + obj16(g, OBJ_X));
    add_obj8(g, OBJ_Y, -8);
    set_obj8(g, 0x3Bu, rom8(g, RHINO_BIG_DRILL_BEGIN_DATA_3 + (uint8_t)(obj8(g, OBJ_PARAM) - 1u)));
    set_obj8(g, 0x3Au, rom8(g, RHINO_BIG_DRILL_BEGIN_DATA_4 + (uint8_t)(obj8(g, OBJ_PARAM) - 1u)));
    set_obj8(g, OBJ_Y_SPEED + 1u, rom8(g, RHINO_BIG_DRILL_BEGIN_DATA_5 + (uint8_t)(obj8(g, OBJ_PARAM) - 1u)));
    set_obj8(g, OBJ_STEP, 2u);
    set_obj8(g, OBJ_DAMAGE, 4u);
    set_obj8(g, OBJ_HEALTH, 0x12u);
    set_obj8(g, OBJ_WEAKNESS, 0x0Du);
    g->a = (high_byte(obj16(g, OBJ_X)) << 8) | 0x0Fu;
    set_anim(g);
}

ROUTINE(rhino_big_drill_line_up) {
    uint16_t second = g->y;
    uint8_t index = 0u;
    if (obj8(g, 0x3Bu) == 0u) {
        add_obj8(g, 0x3Au, -1);
        if (obj8(g, 0x3Au) != 0u) {
            index = (uint8_t)g->y;
        } else {
            uint8_t value = 0u;
            if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
                value = 0xC0u;
            } else {
                value = 0x40u;
            }
            set_obj8(g, OBJ_X_ACCEL, value);
            set_obj8(g, OBJ_Y_SPEED + 1u, 0u);
            set_obj8(g, OBJ_STEP, 4u);
            start_anim(g, 0x0Cu);
            index = (uint8_t)g->y;
        }
    } else {
        add_obj8(g, 0x3Bu, -1);
        move_object(g);
        index = second;
    }
    g->y = index;
}

ROUTINE(rhino_big_drill_fly) {
    if (obj16(g, OBJ_X_SPEED) != 0x0400u && obj16(g, OBJ_X_SPEED) != 0xFC00u) {
        uint16_t value = 0u;
        if ((obj8(g, OBJ_X_ACCEL) & 0x80u) == 0u) {
            value = obj8(g, OBJ_X_ACCEL);
        } else {
            value = obj8(g, OBJ_X_ACCEL) | 0xFF00u;
        }
        set_obj16(g, OBJ_X_SPEED, value + obj16(g, OBJ_X_SPEED));
    }
    move_object_x(g);
    collide_terrain(g);
    if (obj8(g, OBJ_TERRAIN_TOUCH) != 0u) {
        set_obj8(g, OBJ_X_SPEED, 0x50u);
        if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
            set_obj8(g, OBJ_X_SPEED + 1u, 0xFFu);
        } else {
            set_obj8(g, OBJ_X_SPEED + 1u, 0u);
        }
        set_obj8(g, OBJ_STEP, 6u);
        set_obj8(g, 0x3Au, 0u);
    }
}

ROUTINE(rhino_big_drill_bore_into_wall) {
    move_object_x(g);
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        rhino_drill_end(g);
        return;
    }
    if ((obj8(g, 0x3Au) & 0x1Fu) == 0u) {
        play_sound_centred(g, 0x73u);
    }
    add_obj8(g, 0x3Au, 1);
}

ROUTINE(rhino_toss_run) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: rhino_toss_begin(g); break;
    case 2u: rhino_toss_carry_player(g); break;
    default: break;
    }
}

ROUTINE(rhino_toss_begin) {
    set_obj16(g, OBJ_HITBOX, (uint16_t)RHINO_TOSS_BEGIN_DATA);
    set_obj8(g, OBJ_X_SPEED, 0u);
    set_obj8(g, OBJ_Y_SPEED, 0u);
    set_obj8(g, OBJ_X_ACCEL, 0u);
    set_obj8(g, OBJ_Y_SPEED + 1u, 4u);
    if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
        set_obj8(g, OBJ_X_SPEED + 1u, 0xFFu);
    } else {
        set_obj8(g, OBJ_X_SPEED + 1u, 1u);
    }
    set_obj8(g, OBJ_Y_ACCEL, 0x40u);
    set_obj8(g, OBJ_STEP, 2u);
}

ROUTINE(rhino_toss_carry_player) {
    move_brake_both(g);
    collide_terrain(g);
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 4u) != 0u) {
        set_obj8(g, OBJ_STATE, 4u);
        set_obj8(g, OBJ_SUB_STATE, 0u);
        return;
    }
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 3u) != 0u) {
        set_obj8(g, OBJ_X_SPEED + 1u, 0u);
    }
    set_ram16(g, WRAM_PLAYER_X, obj16(g, OBJ_X));
    set_ram16(g, WRAM_PLAYER_Y, obj16(g, OBJ_Y));
}

ROUTINE(rhino_small_drill_run) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: rhino_small_drill_begin(g); break;
    case 2u: rhino_small_drill_fly(g); break;
    case 4u: rhino_small_drill_bore_into_wall(g); break;
    default: break;
    }
    take_shot_hits(g);
    if (g->n) {
        rhino_drill_end(g);
        spawn_explosion(g);
        return;
    }
    hurt_player_on_touch(g);
    draw_on_screen(g);
    step_anim(g);
}

ROUTINE(rhino_small_drill_begin) {
    uint8_t index = 0u;
    if ((uint8_t)(obj8(g, OBJ_PARAM) - 1u) != 0u) {
        set_obj8(g, OBJ_HITBOX, 0xB8u);
        set_obj8(g, OBJ_HITBOX + 1u, 0xEFu);
        set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xBFu);
        index = obj8(g, OBJ_PARAM) - 1u;
    } else {
        set_obj8(g, OBJ_HITBOX, 0xC2u);
        set_obj8(g, OBJ_HITBOX + 1u, 0xEFu);
        if ((obj8(g, OBJ_ATTR) & 0x40u) != 0u) {
            index = obj8(g, OBJ_PARAM) - 1u;
        } else {
            index = 3u;
        }
    }
    set_obj16(g, OBJ_X_SPEED, rom16(g, DIRECTION_X_SPEEDS + rom8(g, RHINO_SMALL_DRILL_BEGIN_DATA_2 + index)));
    set_obj16(g, OBJ_Y_SPEED, rom16(g, DIRECTION_Y_SPEEDS + rom8(g, RHINO_SMALL_DRILL_BEGIN_DATA_2 + index)));
    set_obj16(g, OBJ_X, rom16(g, RHINO_SMALL_DRILL_BEGIN_DATA_3 + (uint8_t)(index << 2)) + obj16(g, OBJ_X));
    set_obj16(g, OBJ_Y, rom16(g, RHINO_SMALL_DRILL_BEGIN_DATA_4 + (uint8_t)(index << 2)) + obj16(g, OBJ_Y));
    set_obj8(g, OBJ_DAMAGE, 4u);
    set_obj8(g, OBJ_HEALTH, 0x10u);
    set_obj8(g, OBJ_WEAKNESS, 0x0Du);
    set_obj8(g, OBJ_STEP, 2u);
    g->a = (high_byte(obj16(g, OBJ_Y)) << 8) | (uint8_t)((obj8(g, OBJ_PARAM) & 3u) + 0x0Bu);
    set_anim(g);
}

ROUTINE(rhino_small_drill_fly) {
    move_object(g);
    collide_terrain(g);
    uint8_t index = 0u;
    if (obj8(g, OBJ_TERRAIN_TOUCH) == 0u) {
        index = (uint8_t)g->y;
    } else {
        rhino_small_drill_slow_down(g);
        set_obj8(g, OBJ_STEP, 4u);
        set_obj8(g, 0x3Au, 0u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(rhino_small_drill_bore_into_wall) {
    move_object(g);
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        rhino_drill_end(g);
        return;
    }
    if ((obj8(g, 0x3Au) & 0x1Fu) == 0u) {
        play_sound_centred(g, 0x73u);
    }
    add_obj8(g, 0x3Au, 1);
}

ROUTINE(rhino_drill_end) {
    if (near8(g, obj16(g, 0x38u) + 0x3Du) != 0u) {
        set_near8(g, obj16(g, 0x38u) + 0x3Du, near8(g, obj16(g, 0x38u) + 0x3Du) - 1u);
    }
    set_obj8(g, OBJ_STATE, 4u);
    g->y = (uint8_t)g->y;
}

ROUTINE(rhino_drill_remove) {
    if (obj8(g, 0x3Cu) == 6u || ram8(g, WRAM_SCENE_VARS + 1u) == 4u) {
        spawn_explosion(g);
    }
    remove_enemy(g);
}

ROUTINE(rhino_small_drill_slow_down) {
    uint8_t index = 0u;
    if ((uint8_t)(obj8(g, OBJ_PARAM) - 1u) != 0u) {
        index = obj8(g, OBJ_PARAM) - 1u;
    } else if ((obj8(g, OBJ_ATTR) & 0x40u) != 0u) {
        index = obj8(g, OBJ_PARAM) - 1u;
    } else {
        index = 3u;
    }
    set_obj16(g, OBJ_X_SPEED, rom16(g, DIRECTION_X_SPEEDS + rom8(g, RHINO_SMALL_DRILL_BEGIN_DATA_2 + index)));
    set_obj16(g, OBJ_Y_SPEED, rom16(g, DIRECTION_Y_SPEEDS + rom8(g, RHINO_SMALL_DRILL_BEGIN_DATA_2 + index)));
    uint16_t value = 0u;
    if ((obj16(g, OBJ_X_SPEED) & 0x8000u) == 0u) {
        value = obj16(g, OBJ_X_SPEED) >> 2;
    } else {
        value = (obj16(g, OBJ_X_SPEED) >> 2) | 0xC000u;
    }
    set_obj16(g, OBJ_X_SPEED, value);
    uint16_t value_2 = 0u;
    if ((obj16(g, OBJ_Y_SPEED) & 0x8000u) == 0u) {
        value_2 = obj16(g, OBJ_Y_SPEED) >> 2;
    } else {
        value_2 = (obj16(g, OBJ_Y_SPEED) >> 2) | 0xC000u;
    }
    set_obj16(g, OBJ_Y_SPEED, value_2);
    g->y = index;
}
