#include "helpers.h"

ROUTINE(update_wall_cancer_ball) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: wall_cancer_ball_start(g); break;
    case 2u: wall_cancer_ball_run(g); break;
    case 4u: wall_cancer_ball_remove(g); break;
    case 6u: wall_cancer_ball_caught(g); break;
    case 8u: wall_cancer_ball_resume(g); break;
    case 0x0Au: wall_cancer_ball_stunned(g); break;
    default: break;
    }
}

ROUTINE(wall_cancer_ball_start) {
    set_obj8(g, OBJ_HEALTH, 1u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    set_obj8(g, OBJ_LAYER, 4u);
    switch (obj8(g, OBJ_PARAM)) {
    case 0u: wall_cancer_ball_start_single(g); break;
    case 2u: wall_cancer_ball_start_held(g); break;
    case 4u: wall_cancer_ball_start_joined(g); break;
    default: break;
    }
    set_obj8(g, OBJ_STATE, 2u);
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)WALL_CANCER_BALL_START_DATA);
}

ROUTINE(wall_cancer_ball_start_single) {
    set_obj8(g, OBJ_DAMAGE, 4u);
    set_obj8(g, 0x39u, 4u);
    start_anim(g, 5u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
}

ROUTINE(wall_cancer_ball_start_held) {
    set_obj8(g, OBJ_DAMAGE, 4u);
    set_obj8(g, 0x37u, 0x30u);
    set_obj8(g, 0x39u, 4u);
    start_anim(g, 5u);
    set_obj8(g, OBJ_SUB_STATE, 2u);
}

ROUTINE(wall_cancer_ball_start_joined) {
    set_obj8(g, OBJ_DAMAGE, 4u);
    start_anim(g, 5u);
    set_obj8(g, OBJ_SUB_STATE, 4u);
}

ROUTINE(wall_cancer_ball_caught) {
    if ((obj8(g, 0x33u) & 0x80u) == 0u) {
        add_obj8(g, OBJ_INVULNERABLE, -1);
        if (obj8(g, OBJ_INVULNERABLE) != 0u) {
            wall_cancer_ball_run(g);
            return;
        }
    }
    check_far_off_screen(g);
    if (!g->c) {
        set_obj8(g, OBJ_VISIBLE, 1u);
    }
    run_gravity_well_catch(g);
}

ROUTINE(wall_cancer_ball_resume) {
    set_obj8(g, OBJ_STATE, 2u);
    wall_cancer_ball_run(g);
}

ROUTINE(wall_cancer_ball_stunned) {
    run_enemy_stun(g);
}

ROUTINE(wall_cancer_ball_run) {
    uint16_t second = g->y;
    uint16_t index = 0u;
    if (obj8(g, OBJ_STEP) == 0u) {
        if (near8(g, obj16(g, 0x3Eu)) == 0u) {
            index = second;
        } else {
            if (near8(g, obj16(g, 0x3Eu) + OBJ_STATE) != 4u) {
                if (obj8(g, OBJ_SUB_STATE) != 6u) {
                    draw_on_screen(g);
                    if (obj8(g, OBJ_VISIBLE) == 0u) {
                        index = (uint8_t)second;
                        set_obj8(g, OBJ_STATE, 4u);
                        set_obj8(g, OBJ_SUB_STATE, 4u);
                        g->y = (uint8_t)index;
                        return;
                    }
                }
                g->y = (uint8_t)second;
                switch (obj8(g, OBJ_SUB_STATE)) {
                case 0u: wall_cancer_ball_single(g); break;
                case 2u: wall_cancer_ball_held(g); break;
                case 4u: wall_cancer_ball_joined(g); break;
                case 6u: wall_cancer_ball_blink_out(g); break;
                default: break;
                }
                hurt_player_on_touch(g);
                step_anim(g);
                return;
            }
            index = second;
        }
        set_obj8(g, OBJ_STATE, 4u);
        set_obj8(g, OBJ_SUB_STATE, 4u);
        g->y = (uint8_t)index;
        return;
    }
    if (obj8(g, OBJ_SUB_STATE) != 6u) {
        draw_on_screen(g);
        if (obj8(g, OBJ_VISIBLE) == 0u) {
            index = (uint8_t)second;
            set_obj8(g, OBJ_STATE, 4u);
            set_obj8(g, OBJ_SUB_STATE, 4u);
            g->y = (uint8_t)index;
            return;
        }
    }
    g->y = (uint8_t)second;
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: wall_cancer_ball_single(g); break;
    case 2u: wall_cancer_ball_held(g); break;
    case 4u: wall_cancer_ball_joined(g); break;
    case 6u: wall_cancer_ball_blink_out(g); break;
    default: break;
    }
    hurt_player_on_touch(g);
    step_anim(g);
}

ROUTINE(wall_cancer_ball_remove) {
    remove_enemy(g);
}

ROUTINE(wall_cancer_ball_single) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: wall_cancer_ball_single_wait(g); break;
    case 2u: wall_cancer_ball_single_launch(g); break;
    case 4u: wall_cancer_ball_bounce(g); break;
    default: break;
    }
}

ROUTINE(wall_cancer_ball_single_wait) {
    if ((near8(g, obj16(g, 0x3Eu) + 0x35u) >> 2) == 2u) {
        set_obj8(g, OBJ_STEP, 2u);
    }
    g->y = (uint8_t)g->y;
}

ROUTINE(wall_cancer_ball_single_launch) {
    uint16_t value = 0u;
    if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
        value = 0xFD00u;
    } else {
        value = 0x0300u;
    }
    set_obj16(g, OBJ_X_SPEED, value);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    g->a = (high_byte(value) << 8) | 6u;
    set_anim(g);
    set_obj8(g, OBJ_STEP, 4u);
}

ROUTINE(wall_cancer_ball_bounce) {
    move_object(g);
    collide_terrain(g);
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 0x7Fu) != 0u) {
        if ((obj8(g, OBJ_TERRAIN_TOUCH) & 0x0Cu) == 0u) {
            if (obj8(g, 0x39u) != 4u) {
                set_obj16(g, OBJ_X_SPEED, 0u - obj16(g, OBJ_X_SPEED));
            } else {
                wall_cancer_ball_turn_off_wall(g);
            }
        } else {
            set_obj16(g, OBJ_Y_SPEED, 0u - obj16(g, OBJ_Y_SPEED));
        }
        add_obj8(g, 0x39u, -1);
        if (obj8(g, 0x39u) == 0u) {
            set_obj8(g, OBJ_STATE, 4u);
            set_obj8(g, OBJ_SUB_STATE, 4u);
        }
    }
}

ROUTINE(wall_cancer_ball_held) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: wall_cancer_ball_held_charge(g); break;
    case 2u: wall_cancer_ball_held_fly(g); break;
    default: break;
    }
}

ROUTINE(wall_cancer_ball_held_charge) {
    if ((near8(g, obj16(g, 0x3Eu) + 0x35u) >> 2) != 3u) {
        uint8_t index = 0u;
        if (obj8(g, 0x37u) == 0u) {
            if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
                index = (uint8_t)g->y;
            } else {
                start_anim(g, 8u);
                index = (uint8_t)g->y;
            }
        } else {
            add_obj8(g, 0x37u, -1);
            if (obj8(g, 0x37u) != 0u) {
                index = (uint8_t)g->y;
            } else {
                start_anim(g, 7u);
                index = (uint8_t)g->y;
            }
        }
        g->y = index;
        return;
    }
    if (obj8(g, 0x37u) != 0u) {
        set_obj8(g, OBJ_SUB_STATE, 0u);
        set_obj8(g, OBJ_STEP, 2u);
        g->y = (uint8_t)g->y;
        return;
    }
    uint16_t value = 0u;
    if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
        value = 0xFB00u;
    } else {
        value = 0x0500u;
    }
    set_obj16(g, OBJ_X_SPEED, value);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    g->a = (high_byte(value) << 8) | 8u;
    set_anim(g);
    set_obj8(g, OBJ_DAMAGE, 8u);
    set_obj8(g, OBJ_STEP, 2u);
}

ROUTINE(wall_cancer_ball_held_fly) {
    move_object(g);
    collide_terrain(g);
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 0x7Fu) != 0u) {
        wall_cancer_ball_turn_off_wall(g);
        wall_cancer_ball_speed_up(g);
        add_obj8(g, 0x39u, -1);
        set_obj8(g, OBJ_SUB_STATE, 0u);
        set_obj8(g, OBJ_STEP, 4u);
    }
}

ROUTINE(wall_cancer_ball_joined) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: wall_cancer_ball_joined_wait(g); break;
    case 2u: wall_cancer_ball_joined_slide(g); break;
    default: break;
    }
}

ROUTINE(wall_cancer_ball_joined_wait) {
    uint16_t index = 0u;
    if ((near8(g, obj16(g, 0x3Eu) + 0x35u) >> 2) != 2u) {
        index = g->y;
    } else {
        wall_cancer_ball_set_slide_speed(g);
        start_anim(g, 6u);
        set_obj8(g, OBJ_STEP, 2u);
        index = g->y;
    }
    g->y = (uint8_t)index;
}

ROUTINE(wall_cancer_ball_joined_slide) {
    move_object(g);
    wall_cancer_ball_check_wall_end(g);
    if (!g->z) {
        set_obj8(g, OBJ_SUB_STATE, 6u);
        set_obj8(g, 0x37u, 0x30u);
    }
}

ROUTINE(wall_cancer_ball_blink_out) {
    if (obj8(g, 0x37u) == 0u) {
        set_obj8(g, OBJ_STATE, 4u);
        set_obj8(g, OBJ_SUB_STATE, 4u);
        return;
    }
    if ((int8_t)(obj8(g, 0x37u) - 0x20u) < 0) {
        if ((int8_t)(obj8(g, 0x37u) - 0x10u) >= 0) {
            if ((obj8(g, 0x37u) & 3u) == 0u) {
                draw_on_screen(g);
            }
        } else if ((obj8(g, 0x37u) & 7u) == 0u) {
            draw_on_screen(g);
        }
        add_obj8(g, 0x37u, -1);
        return;
    }
    if ((obj8(g, 0x37u) & 1u) != 0u) {
        add_obj8(g, 0x37u, -1);
        return;
    }
    draw_on_screen(g);
    add_obj8(g, 0x37u, -1);
}

ROUTINE(wall_cancer_ball_turn_off_wall) {
    uint8_t value = 0u;
    if ((obj16(g, OBJ_X_SPEED) & 0x8000u) != 0u) {
        value = rom8(g, WALL_CANCER_BALL_TURN_OFF_WALL_DATA + (uint8_t)(obj8(g, 0x35u) + 2u));
    } else {
        value = rom8(g, WALL_CANCER_BALL_TURN_OFF_WALL_DATA + obj8(g, 0x35u));
    }
    set_obj8(g, 0x38u, value);
    bool flag = false;
    if ((rom16(g, DIRECTION_X_SPEEDS + (uint8_t)(value << 2)) & 0x8000u) == 0u) {
        flag = false;
    } else {
        flag = true;
    }
    set_obj16(g, OBJ_X_SPEED, ((rom16(g, DIRECTION_X_SPEEDS + (uint8_t)(value << 2)) >> 1) | ((flag ? 1u : 0u) << 15)) + rom16(g, DIRECTION_X_SPEEDS + (uint8_t)(value << 2)));
    bool flag_2 = false;
    if ((rom16(g, DIRECTION_Y_SPEEDS + (uint8_t)(value << 2)) & 0x8000u) == 0u) {
        flag_2 = false;
    } else {
        flag_2 = true;
    }
    set_obj16(g, OBJ_Y_SPEED, ((rom16(g, DIRECTION_Y_SPEEDS + (uint8_t)(value << 2)) >> 1) | ((flag_2 ? 1u : 0u) << 15)) + rom16(g, DIRECTION_Y_SPEEDS + (uint8_t)(value << 2)));
}

ROUTINE(wall_cancer_ball_speed_up) {
    set_obj16(g, OBJ_X_SPEED, rom16(g, DIRECTION_X_SPEEDS + (uint8_t)(obj8(g, 0x38u) << 2)) + obj16(g, OBJ_X_SPEED));
    set_obj16(g, OBJ_Y_SPEED, rom16(g, DIRECTION_Y_SPEEDS + (uint8_t)(obj8(g, 0x38u) << 2)) + obj16(g, OBJ_Y_SPEED));
}

ROUTINE(wall_cancer_ball_set_slide_speed) {
    uint16_t value = 0u;
    if (obj8(g, 0x35u) != 0u) {
        value = 0x0300u;
    } else {
        value = 0xFD00u;
    }
    set_obj16(g, OBJ_Y_SPEED, value);
    set_obj16(g, OBJ_X_SPEED, 0u);
    g->a = value;
}

ROUTINE(wall_cancer_ball_check_wall_end) {
    uint8_t index = 0u;
    if (obj8(g, 0x35u) == 0u) {
        index = 9u;
    } else {
        index = 0xF7u;
    }
    set_obj8(g, OBJ_PROBE_Y, index);
    set_obj8(g, OBJ_PROBE_X, 0u);
    probe_terrain_long(g);
    uint8_t index_3 = 0u;
    if (((uint8_t)g->a & 0x7Fu) != 0u) {
        index_3 = (uint8_t)g->y;
    } else {
        uint8_t index_2 = 0u;
        if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
            index_2 = 0x0Bu;
        } else {
            index_2 = 0xF5u;
        }
        set_obj8(g, OBJ_PROBE_X, index_2);
        probe_terrain_long(g);
        if (((uint8_t)g->a & 0x7Fu) != 0u) {
            g->z = true;
            return;
        }
        index_3 = (uint8_t)g->y;
    }
    g->y = index_3;
    g->z = false;
}
