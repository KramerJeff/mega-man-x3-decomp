#include "helpers.h"

ROUTINE(update_hornet_shot) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: hornet_shot_start(g); break;
    case 2u: hornet_shot_run(g); break;
    case 4u: hornet_shot_remove(g); break;
    case 6u: hornet_shot_caught(g); break;
    case 8u: hornet_shot_explode_after_catch(g); break;
    case 0x0Au: hornet_shot_stunned(g); break;
    default: break;
    }
}

ROUTINE(hornet_shot_caught) {
    if (obj8(g, 0x3Fu) == 0u) {
        if ((obj8(g, 0x33u) & 0x80u) == 0u) {
            add_obj8(g, OBJ_INVULNERABLE, -1);
            if (obj8(g, OBJ_INVULNERABLE) != 0u) {
                hornet_shot_run(g);
                return;
            }
        }
        run_gravity_well_catch(g);
        if (obj8(g, OBJ_STATE) != 4u) {
            return;
        }
        hornet_shot_explode_after_catch(g);
        return;
    }
    hornet_shot_run(g);
}

ROUTINE(hornet_shot_explode_after_catch) {
    set_obj8(g, OBJ_STATE, 4u);
    spawn_explosion(g);
    hornet_shot_run(g);
}

ROUTINE(hornet_shot_stunned) {
    run_enemy_stun(g);
    if (obj8(g, OBJ_STATE) != 4u) {
        return;
    }
    hornet_shot_explode_after_catch(g);
}

ROUTINE(hornet_shot_start) {
    set_obj8(g, OBJ_LAYER, 2u);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    switch (obj8(g, 0x37u)) {
    case 0u: hornet_sticky_shot_start(g); break;
    case 2u: baby_hornet_start(g); break;
    case 4u: hornet_sight_start(g); break;
    default: break;
    }
}

ROUTINE(hornet_sight_start) {
    set_obj16(g, OBJ_HITBOX, (uint16_t)HORNET_SIGHT_START_DATA);
    set_obj16(g, OBJ_X_SPEED, 0xFE00u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj16(g, 0x34u, 0x012Cu);
    if ((obj8(g, OBJ_ATTR) & 0x40u) != 0u) {
        set_obj8(g, OBJ_X_SPEED + 1u, 2u);
    }
    set_obj8(g, OBJ_PARAM, 0x0Au);
    set_obj8(g, OBJ_STEP, 0x30u);
    set_obj8(g, OBJ_WEAKNESS, 2u);
    set_obj8(g, OBJ_DAMAGE, 3u);
    set_obj8(g, OBJ_HEALTH, 3u);
    g->a = 0x0100u;
    set_anim(g);
}

ROUTINE(baby_hornet_start) {
    set_obj16(g, OBJ_HITBOX, (uint16_t)HORNET_SIGHT_START_DATA);
    set_obj8(g, OBJ_WEAKNESS, 3u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    set_obj8(g, OBJ_GROUP, obj8(g, OBJ_ATTR));
    set_obj8(g, OBJ_DAMAGE, 2u);
    set_obj8(g, OBJ_HEALTH, 6u);
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 1u);
    set_obj8(g, 0x34u, 0x0Au);
    set_obj8(g, 0x35u, 0x18u);
    if ((obj8(g, OBJ_ATTR) & 0x40u) != 0u) {
        set_obj8(g, 0x3Au, 0x50u);
        set_obj8(g, 0x3Bu, 0x70u);
    } else {
        set_obj8(g, 0x3Au, 0x30u);
        set_obj8(g, 0x3Bu, 0x50u);
    }
    baby_hornet_move_in_circle(g);
    start_anim(g, 3u);
}

ROUTINE(hornet_sticky_shot_start) {
    set_obj16(g, OBJ_HITBOX, (uint16_t)HORNET_SIGHT_START_DATA);
    set_obj16(g, OBJ_X_SPEED, rom16(g, SLOW_DIRECTION_X_SPEEDS + (uint8_t)(obj8(g, OBJ_PARAM) << 2)) << 1);
    set_obj16(g, OBJ_Y_SPEED, rom16(g, SLOW_DIRECTION_Y_SPEEDS + (uint8_t)(obj8(g, OBJ_PARAM) << 2)) << 1);
    set_obj8(g, OBJ_WEAKNESS, 3u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    set_obj8(g, OBJ_GROUP, obj8(g, OBJ_ATTR));
    set_obj8(g, OBJ_DAMAGE, 2u);
    set_obj8(g, OBJ_HEALTH, 6u);
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 1u);
    g->a = (high_byte(obj16(g, OBJ_Y_SPEED)) << 8) | 4u;
    set_anim(g);
}

ROUTINE(hornet_shot_run) {
    if (ram8(g, WRAM_SCENE_VARS + 1u) != 4u) {
        switch (obj8(g, 0x37u)) {
        case 0u: hornet_sticky_shot_run(g); break;
        case 2u: baby_hornet_run(g); break;
        case 4u: hornet_sight_run(g); break;
        default: break;
        }
        return;
    }
    set_obj8(g, OBJ_STATE, ram8(g, WRAM_SCENE_VARS + 1u));
    set_obj8(g, 0x37u, 6u);
    hornet_shot_remove(g);
}

ROUTINE(hornet_sticky_shot_run) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: hornet_sticky_shot_fly(g); break;
    case 2u: hornet_sticky_shot_stay_on_wall(g); break;
    case 4u: hornet_sticky_shot_stay_on_player(g); break;
    case 6u: hornet_sticky_shot_burst(g); break;
    default: break;
    }
    uint8_t index = 0u;
    uint8_t index_2 = 0u;
    if (obj8(g, OBJ_HEALTH) == 0u) {
        index = (uint8_t)g->y;
    } else {
        hurt_player_on_touch(g);
        take_shot_hits(g);
        uint16_t second = g->y;
        if (!g->n) {
            index_2 = (uint8_t)g->y;
            draw_on_screen(g);
            g->y = index_2;
            step_anim(g);
            return;
        }
        spawn_explosion(g);
        index = second;
    }
    set_obj8(g, OBJ_STATE, 4u);
    if (near8(g, obj16(g, 0x38u) + 0x36u) == 0u) {
        index_2 = index;
    } else {
        set_near8(g, obj16(g, 0x38u) + 0x36u, near8(g, obj16(g, 0x38u) + 0x36u) - 1u);
        index_2 = index;
    }
    draw_on_screen(g);
    g->y = index_2;
    step_anim(g);
}

ROUTINE(hornet_sticky_shot_fly) {
    move_object(g);
    collide_terrain(g);
    uint16_t second = g->y;
    if (obj8(g, OBJ_TERRAIN_TOUCH) != 0u) {
        set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0u);
        start_anim(g, 4u);
        set_obj8(g, 0x34u, 0xB4u);
        set_obj8(g, OBJ_SUB_STATE, 2u);
        return;
    }
    g->x = 0x09D8u;
    check_overlap(g);
    if (g->c) {
        set_obj8(g, 0x34u, 0xB4u);
        set_obj8(g, OBJ_SUB_STATE, 4u);
        set_obj8(g, 0x3Eu, ram8(g, WRAM_PLAYER_ATTR));
        set_obj16(g, 0x3Au, ram16(g, WRAM_PLAYER_X) - obj16(g, OBJ_X));
        set_obj16(g, 0x3Cu, ram16(g, WRAM_PLAYER_Y) - obj16(g, OBJ_Y));
    }
    g->y = (uint8_t)second;
}

ROUTINE(hornet_sticky_shot_stay_on_wall) {
    add_obj8(g, 0x34u, -1);
    if (obj8(g, 0x34u) != 0u) {
        return;
    }
    set_obj16(g, OBJ_HITBOX, (uint16_t)HORNET_STICKY_SHOT_STAY_ON_PLAYER_DATA);
    set_obj8(g, OBJ_SUB_STATE, 6u);
    set_obj8(g, 0x3Fu, 0u);
    g->a = (high_byte((uint16_t)HORNET_STICKY_SHOT_STAY_ON_PLAYER_DATA) << 8) | 5u;
    set_anim(g);
}

ROUTINE(hornet_sticky_shot_stay_on_player) {
    if (((ram8(g, WRAM_PLAYER_ATTR) ^ obj8(g, 0x3Eu)) & 0x40u) != 0u) {
        set_obj8(g, 0x3Eu, ram8(g, WRAM_PLAYER_ATTR));
        set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) ^ 0x40u);
        set_obj16(g, 0x3Au, 0u - obj16(g, 0x3Au));
    }
    set_obj16(g, OBJ_X, ram16(g, WRAM_PLAYER_X) - obj16(g, 0x3Au));
    set_obj16(g, OBJ_Y, ram16(g, WRAM_PLAYER_Y) - obj16(g, 0x3Cu));
    add_obj8(g, 0x34u, -1);
    uint8_t index = 0u;
    if (obj8(g, 0x34u) != 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj16(g, OBJ_HITBOX, (uint16_t)HORNET_STICKY_SHOT_STAY_ON_PLAYER_DATA);
        set_obj8(g, OBJ_SUB_STATE, 6u);
        set_obj8(g, 0x3Fu, 0u);
        g->a = (high_byte((uint16_t)HORNET_STICKY_SHOT_STAY_ON_PLAYER_DATA) << 8) | 5u;
        set_anim(g);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(hornet_sticky_shot_burst) {
    if (obj8(g, 0x3Fu) != 0u) {
        if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u) {
            set_obj8(g, OBJ_HEALTH, 0u);
        }
    } else if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u) {
        add_obj8(g, 0x3Fu, 1);
        set_obj8(g, OBJ_DAMAGE, obj8(g, OBJ_DAMAGE) << 1);
        start_anim(g, 6u);
    }
}

ROUTINE(hornet_sight_run) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: hornet_sight_seek(g); break;
    case 2u: hornet_sight_lock_on(g); break;
    case 4u: hornet_sight_report_lock(g); break;
    case 6u: hornet_sight_follow_player(g); break;
    default: break;
    }
    hornet_sight_check_over(g);
    if ((ram8(g, WRAM_FRAME_COUNTER) & 1u) == 0u) {
        return;
    }
    draw_on_screen(g);
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        set_obj8(g, OBJ_STATE, 4u);
    }
    step_anim(g);
}

ROUTINE(hornet_sight_seek) {
    uint16_t second = g->y;
    move_object(g);
    uint16_t value = obj16(g, 0x34u);
    if (value == 0u) {
        set_near8(g, obj16(g, 0x38u) + 0x3Fu, near8(g, obj16(g, 0x38u) + 0x3Fu) | 0x40u);
        g->y = (uint8_t)second;
        return;
    }
    add_obj16(g, 0x34u, -1);
    g->a = value;
    hornet_sight_aim(g);
    uint16_t second_2 = g->y;
    g->x = 0x09D8u;
    check_overlap(g);
    uint8_t index = 0u;
    if (!g->c) {
        index = second_2;
    } else {
        set_obj8(g, OBJ_SUB_STATE, 2u);
        play_sound_centred(g, 0x72u);
        start_anim(g, 1u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(hornet_sight_lock_on) {
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        set_obj16(g, OBJ_X, ram16(g, WRAM_PLAYER_X));
        set_obj16(g, OBJ_Y, ram16(g, WRAM_PLAYER_Y));
        return;
    }
    set_obj8(g, OBJ_SUB_STATE, 4u);
    start_anim(g, 2u);
    hornet_sight_report_lock(g);
}

ROUTINE(hornet_sight_report_lock) {
    set_near8(g, obj16(g, 0x38u) + 0x3Fu, near8(g, obj16(g, 0x38u) + 0x3Fu) | 0x80u);
    set_obj8(g, OBJ_SUB_STATE, 6u);
    set_obj16(g, OBJ_X, ram16(g, WRAM_PLAYER_X));
    set_obj16(g, OBJ_Y, ram16(g, WRAM_PLAYER_Y));
    g->y = (uint8_t)g->y;
}

ROUTINE(hornet_sight_check_over) {
    uint8_t index = 0u;
    uint8_t index_2 = 0u;
    if (ram8(g, WRAM_SCENE_VARS + 3u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        if ((near8(g, obj16(g, 0x38u) + 0x3Bu) & 0x80u) == 0u) {
            index_2 = (uint8_t)g->y;
            g->y = index_2;
            return;
        }
        index = (uint8_t)g->y;
    }
    set_obj8(g, OBJ_STATE, 4u);
    index_2 = index;
    g->y = index_2;
}

ROUTINE(hornet_sight_follow_player) {
    set_obj16(g, OBJ_X, ram16(g, WRAM_PLAYER_X));
    set_obj16(g, OBJ_Y, ram16(g, WRAM_PLAYER_Y));
    g->y = (uint8_t)g->y;
}

ROUTINE(baby_hornet_run) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: baby_hornet_hatch(g); break;
    case 2u: baby_hornet_circle(g); break;
    case 4u: baby_hornet_set_off(g); break;
    case 6u: baby_hornet_chase(g); break;
    case 8u: baby_hornet_burst(g); break;
    case 0x0Au: baby_hornet_fly_off(g); break;
    default: break;
    }
    take_shot_hits(g);
    if (!g->z) {
        spawn_explosion(g);
        set_obj8(g, OBJ_STATE, 4u);
    }
    hurt_player_on_touch(g);
    draw_on_screen(g);
    step_anim(g);
}

ROUTINE(baby_hornet_hatch) {
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        start_anim(g, 4u);
        set_obj8(g, 0x3Fu, 0u);
        set_obj8(g, OBJ_SUB_STATE, 2u);
        index = (uint8_t)g->y;
    }
    g->y = index;
    baby_hornet_move_in_circle(g);
}

ROUTINE(baby_hornet_circle) {
    uint16_t second = g->y;
    baby_hornet_move_in_circle(g);
    if ((near8(g, obj16(g, 0x38u) + 0x3Fu) & 0xC0u) != 0u) {
        set_obj8(g, 0x35u, (0u - (obj8(g, 0x3Bu) >> 2)) & 0x1Fu);
        set_obj16(g, OBJ_X_SPEED, rom16(g, DIRECTION_X_SPEEDS + (uint8_t)(obj8(g, 0x35u) << 2)));
        set_obj16(g, OBJ_Y_SPEED, rom16(g, DIRECTION_Y_SPEEDS + (uint8_t)(obj8(g, 0x35u) << 2)));
        set_obj16(g, 0x3Cu, 0x012Cu);
        set_obj8(g, OBJ_SUB_STATE, 4u);
        set_obj8(g, 0x34u, 0x14u);
    }
    g->y = (uint8_t)second;
}

ROUTINE(baby_hornet_set_off) {
    uint16_t second = g->y;
    uint8_t index = 0u;
    if (obj8(g, OBJ_VISIBLE) != 0u) {
        move_object(g);
        if ((near8(g, obj16(g, 0x38u) + 0x3Fu) & 0x80u) == 0u) {
            index = second;
        } else {
            add_obj8(g, 0x34u, -1);
            if (obj8(g, 0x34u) != 0u) {
                index = second;
            } else {
                set_obj8(g, 0x34u, 4u);
                set_obj8(g, OBJ_SUB_STATE, 6u);
                index = second;
            }
        }
    } else {
        set_obj8(g, OBJ_STATE, 4u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(baby_hornet_chase) {
    uint16_t second = g->y;
    g->x = 0x09D8u;
    check_overlap(g);
    if (g->c) {
        start_anim(g, 5u);
        set_obj8(g, 0x34u, 0u);
        set_obj8(g, OBJ_SUB_STATE, 8u);
        return;
    }
    add_obj16(g, 0x3Cu, -1);
    uint8_t index = 0u;
    if (obj16(g, 0x3Cu) != 0u && obj8(g, OBJ_VISIBLE) != 0u) {
        move_object(g);
        add_obj8(g, 0x34u, -1);
        if (obj8(g, 0x34u) != 0u) {
            index = second;
        } else {
            set_obj8(g, 0x34u, 4u);
            direction_to_player(g);
            if ((uint8_t)g->a != obj8(g, 0x35u)) {
                set_ram8(g, 0u, (uint8_t)g->a);
                set_ram8(g, 2u, obj8(g, 0x35u));
                turn_toward_direction(g);
                set_obj8(g, 0x35u, (uint8_t)g->a);
                set_obj16(g, OBJ_X_SPEED, rom16(g, DIRECTION_X_SPEEDS + (uint8_t)((uint8_t)g->a << 2)));
                set_obj16(g, OBJ_Y_SPEED, rom16(g, DIRECTION_Y_SPEEDS + (uint8_t)((uint8_t)g->a << 2)));
                uint8_t value = 0u;
                if ((obj8(g, 0x35u) & 0x10u) == 0u) {
                    value = obj8(g, OBJ_ATTR) | 0x40u;
                } else {
                    value = obj8(g, OBJ_ATTR) & 0xBFu;
                }
                set_obj8(g, OBJ_ATTR, value);
                return;
            }
            set_obj8(g, 0x34u, 0x14u);
            index = (uint8_t)g->y;
        }
    } else {
        set_obj8(g, OBJ_SUB_STATE, 0x0Au);
        index = second;
    }
    g->y = index;
}

ROUTINE(baby_hornet_burst) {
    uint8_t index = 0u;
    if (obj8(g, 0x34u) == 0u) {
        if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
            index = (uint8_t)g->y;
        } else {
            add_obj8(g, 0x3Fu, 1);
            add_obj8(g, 0x34u, 1);
            start_anim(g, 6u);
            index = (uint8_t)g->y;
        }
    } else {
        if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u) {
            set_obj8(g, OBJ_STATE, 4u);
            return;
        }
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(baby_hornet_fly_off) {
    move_object(g);
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        set_obj8(g, OBJ_STATE, 4u);
    }
}

ROUTINE(hornet_shot_remove) {
    switch (obj8(g, 0x37u)) {
    case 0u: hornet_shot_remove_plain(g); break;
    case 2u: baby_hornet_remove(g); break;
    case 4u: hornet_sight_remove(g); break;
    case 6u: hornet_shot_remove_with_explosion(g); break;
    default: break;
    }
}

ROUTINE(baby_hornet_draw_unused) {
    draw_on_screen(g);
    step_anim(g);
}

ROUTINE(hornet_shot_remove_with_explosion) {
    spawn_explosion(g);
    remove_enemy(g);
}

ROUTINE(baby_hornet_remove) {
    set_near8(g, obj16(g, 0x38u) + 0x3Bu, near8(g, obj16(g, 0x38u) + 0x3Bu) + 1u);
    if (near8(g, obj16(g, 0x38u) + 0x3Bu) != 4u) {
        hornet_shot_remove_plain(g);
        return;
    }
    set_near8(g, obj16(g, 0x38u) + 0x3Bu, near8(g, obj16(g, 0x38u) + 0x3Bu) | 0x80u);
    g->y = (uint8_t)g->y;
    hornet_shot_remove_plain(g);
}

ROUTINE(hornet_shot_remove_plain) {
    remove_enemy(g);
}

ROUTINE(hornet_sight_remove) {
    set_near8(g, obj16(g, 0x38u) + 0x3Fu, near8(g, obj16(g, 0x38u) + 0x3Fu) | 0x40u);
    g->y = (uint8_t)g->y;
    remove_enemy(g);
}

ROUTINE(hornet_sight_aim) {
    uint8_t index = 0u;
    uint8_t value = 0u;
    uint8_t value_2 = 0u;
    if (obj8(g, OBJ_STEP) == 0u) {
        value = high_byte(g->a);
        value_2 = obj8(g, OBJ_STEP);
        index = (uint8_t)g->y;
    } else {
        add_obj8(g, OBJ_PARAM, -1);
        if (obj8(g, OBJ_PARAM) != 0u) {
            value = high_byte(g->a);
            value_2 = obj8(g, OBJ_STEP);
            index = (uint8_t)g->y;
        } else {
            add_obj8(g, OBJ_STEP, -1);
            set_obj8(g, OBJ_PARAM, 0x0Au);
            direction_to_player(g);
            set_obj16(g, OBJ_X_SPEED, rom16(g, SLOW_DIRECTION_X_SPEEDS + (uint8_t)(((uint8_t)g->a & 0x1Fu) << 2)));
            set_obj16(g, OBJ_Y_SPEED, rom16(g, SLOW_DIRECTION_Y_SPEEDS + (uint8_t)(((uint8_t)g->a & 0x1Fu) << 2)));
            value = rom8(g, SLOW_DIRECTION_Y_SPEEDS + 1u + (uint8_t)(((uint8_t)g->a & 0x1Fu) << 2));
            value_2 = rom8(g, SLOW_DIRECTION_Y_SPEEDS + (uint8_t)(((uint8_t)g->a & 0x1Fu) << 2));
            index = (uint8_t)g->y;
        }
    }
    g->a = (value << 8) | value_2;
    g->y = index;
}

ROUTINE(baby_hornet_move_in_circle) {
    uint16_t value = 0u;
    if ((rom8(g, BABY_HORNET_MOVE_IN_CIRCLE_DATA + obj8(g, 0x3Au)) & 0x80u) == 0u) {
        value = rom8(g, BABY_HORNET_MOVE_IN_CIRCLE_DATA + obj8(g, 0x3Au));
    } else {
        value = rom8(g, BABY_HORNET_MOVE_IN_CIRCLE_DATA + obj8(g, 0x3Au)) | 0xFF00u;
    }
    set_ram16(g, 0u, value);
    uint16_t value_2 = 0u;
    if ((rom8(g, BABY_HORNET_MOVE_IN_CIRCLE_DATA + obj8(g, 0x3Bu)) & 0x80u) == 0u) {
        value_2 = rom8(g, BABY_HORNET_MOVE_IN_CIRCLE_DATA + obj8(g, 0x3Bu));
    } else {
        value_2 = rom8(g, BABY_HORNET_MOVE_IN_CIRCLE_DATA + obj8(g, 0x3Bu)) | 0xFF00u;
    }
    set_obj16(g, OBJ_Y, value_2 + near16(g, obj16(g, 0x38u) + OBJ_Y));
    set_obj16(g, OBJ_X, near16(g, obj16(g, 0x38u) + OBJ_X) + ram16(g, 0u));
    set_obj8(g, 0x3Au, (obj8(g, 0x3Au) + 1u) & 0x7Fu);
    set_obj8(g, 0x3Bu, (obj8(g, 0x3Bu) + 1u) & 0x7Fu);
    uint8_t value_3 = 0u;
    if (((obj8(g, 0x3Au) - 0x20u) & 0x40u) != 0u) {
        value_3 = obj8(g, OBJ_ATTR) & 0xBFu;
    } else {
        value_3 = obj8(g, OBJ_ATTR) | 0x40u;
    }
    set_obj8(g, OBJ_ATTR, value_3);
    g->a = (high_byte(obj16(g, OBJ_X)) << 8) | value_3;
    g->y = (uint8_t)g->y;
}
