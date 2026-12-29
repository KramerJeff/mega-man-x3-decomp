#include "helpers.h"

#define TORTOISE_TIMER 0x35u
#define TORTOISE_HOME_X 0x36u
#define TORTOISE_HOME_Y 0x38u
#define TORTOISE_NEXT_MOVE 0x3Au
#define HOME_REACH 0x20u

enum {
    MOVE_CHOOSE = 0x00,
    MOVE_REST = 0x02,
    MOVE_CHASE = 0x04,
    MOVE_GO_HOME = 0x06,
    MOVE_TURN = 0x08,
    MOVE_BURST = 0x0A
};

ROUTINE(update_mine_tortoise) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: mine_tortoise_start(g); break;
    case 2u: mine_tortoise_run(g); break;
    case 4u: mine_tortoise_remove(g); break;
    case 6u: mine_tortoise_caught(g); break;
    case 8u: mine_tortoise_resume(g); break;
    case 0x0Au: mine_tortoise_stunned(g); break;
    default: break;
    }
}

ROUTINE(mine_tortoise_start) {
    init_object(g);
    set_obj8(g, OBJ_GROUP, obj8(g, OBJ_ATTR));
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
    set_obj8(g, OBJ_X_ACCEL, 0xF0u);
    set_obj16(g, 0x36u, obj16(g, OBJ_X));
    set_obj16(g, 0x38u, obj16(g, OBJ_Y));
    set_obj16(g, OBJ_HITBOX, (uint16_t)MINE_TORTOISE_START_DATA);
}

ROUTINE(mine_tortoise_caught) {
    if ((obj8(g, 0x33u) & 0x80u) == 0u) {
        add_obj8(g, OBJ_INVULNERABLE, -1);
        if (obj8(g, OBJ_INVULNERABLE) != 0u) {
            mine_tortoise_run(g);
            return;
        }
    }
    run_gravity_well_catch(g);
}

ROUTINE(mine_tortoise_resume) {
    set_obj8(g, OBJ_STATE, 2u);
    mine_tortoise_run(g);
}

ROUTINE(mine_tortoise_stunned) {
    run_enemy_stun(g);
}

ROUTINE(mine_tortoise_run) {
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | (obj8(g, OBJ_GROUP) & 0x0Eu));
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: mine_tortoise_choose_move(g); break;
    case 2u: mine_tortoise_rest(g); break;
    case 4u: mine_tortoise_chase(g); break;
    case 6u: mine_tortoise_go_home(g); break;
    case 8u: mine_tortoise_turn(g); break;
    case 0x0Au: mine_tortoise_burst(g); break;
    case 0x0Cu: mine_tortoise_float_up(g); break;
    case 0x0Eu: mine_tortoise_bob_afloat(g); break;
    default: break;
    }
}

static void show_and_take_hits(Game *g) {
    draw_on_screen(g);
    check_far_off_screen(g);
    if (g->c) {
        add_obj8(g, OBJ_SUB_STATE, 1);
        set_obj8(g, OBJ_STATE, 4u);
        return;
    }
    mine_tortoise_check_hits(g);
    if (!g->c) {
        return;
    }
    mine_tortoise_check_open_water(g);
    if (g->c) {
        set_obj8(g, OBJ_SUB_STATE, 0u);
        set_obj8(g, OBJ_STATE, 4u);
        return;
    }
    set_obj8(g, OBJ_HEALTH, 0x10u);
    set_obj8(g, TORTOISE_TIMER, 0x1Eu);
    set_obj8(g, OBJ_SUB_STATE, MOVE_BURST);
    set_obj8(g, OBJ_WEAKNESS, 0x0Eu);
    start_anim(g, 3u);
}

static bool is_near(Game *g, uint32_t field, uint16_t target) {
    g->a = obj16(g, field);
    g->x = target;
    mine_tortoise_check_within(g);
    return g->c;
}

static void start_turn(Game *g) {
    set_obj8(g, OBJ_SUB_STATE, MOVE_TURN);
    start_anim(g, 2u);
}

static void turn_first(Game *g, uint8_t next_move) {
    set_obj8(g, TORTOISE_NEXT_MOVE, next_move);
    start_turn(g);
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u) {
        set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) ^ 0x40u);
        set_obj8(g, OBJ_SUB_STATE, next_move);
        start_anim(g, 1u);
    } else {
        mine_tortoise_sink_slowly(g);
    }
}

static void swim(Game *g) {
    if (obj8(g, OBJ_FRAME_FLAGS) != 0u) {
        move_brake_both_signed(g);
        mine_tortoise_spawn_trail(g);
    }
}

static bool is_home_across(Game *g) {
    uint8_t gap = obj8(g, TORTOISE_HOME_X) - obj8(g, OBJ_X);
    return (uint8_t)(gap + HOME_REACH / 2u) <= HOME_REACH;
}

static void end_stroke_home(Game *g) {
    add_obj8(g, TORTOISE_TIMER, -1);
    if (obj8(g, TORTOISE_TIMER) == 0u || is_home_across(g)) {
        set_obj8(g, OBJ_SUB_STATE, MOVE_CHOOSE);
        return;
    }
    mine_tortoise_aim_home(g);
    mine_tortoise_check_turn(g);
    if (g->c) {
        set_obj8(g, TORTOISE_NEXT_MOVE, obj8(g, OBJ_SUB_STATE));
        start_turn(g);
    }
}

static void head_home(Game *g) {
    mine_tortoise_aim_home(g);
    mine_tortoise_check_turn(g);
    set_obj8(g, TORTOISE_TIMER, 8u);
    if (g->c) {
        turn_first(g, MOVE_GO_HOME);
        return;
    }
    set_obj8(g, OBJ_SUB_STATE, MOVE_GO_HOME);
    start_anim(g, 1u);
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u) {
        end_stroke_home(g);
    } else {
        swim(g);
    }
}

static void head_for_player(Game *g) {
    mine_tortoise_aim_at_player(g);
    mine_tortoise_check_turn(g);
    if (g->c) {
        turn_first(g, MOVE_CHASE);
        return;
    }
    set_obj8(g, OBJ_SUB_STATE, MOVE_CHASE);
    start_anim(g, 1u);
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u) {
        set_obj8(g, OBJ_SUB_STATE, MOVE_CHOOSE);
    } else {
        swim(g);
    }
}

ROUTINE(mine_tortoise_choose_move) {
    set_ram16(g, 0x0000u, 0x00C0u);
    if (!is_near(g, OBJ_X, obj16(g, TORTOISE_HOME_X)) || !is_near(g, OBJ_Y, obj16(g, TORTOISE_HOME_Y))) {
        head_home(g);
    } else if (is_near(g, OBJ_X, ram16(g, WRAM_PLAYER_X)) && is_near(g, OBJ_Y, ram16(g, WRAM_PLAYER_Y))) {
        head_for_player(g);
    } else {
        set_obj8(g, OBJ_SUB_STATE, MOVE_REST);
        set_obj8(g, TORTOISE_TIMER, 0x5Au);
        start_anim(g, 0u);
        mine_tortoise_rest(g);
        return;
    }
    show_and_take_hits(g);
}

ROUTINE(mine_tortoise_rest) {
    uint16_t second = g->y;
    mine_tortoise_sink_slowly(g);
    add_obj8(g, 0x35u, -1);
    uint8_t index_2 = 0u;
    uint8_t index_3 = 0u;
    if (obj8(g, 0x35u) == 0u) {
        set_obj8(g, OBJ_SUB_STATE, 0u);
    } else {
        uint8_t index = 0u;
        if (obj8(g, 0x35u) == 0x52u) {
            index = 0u;
        } else if (obj8(g, 0x35u) == 0x3Cu) {
            index = 1u;
        } else {
            if (obj8(g, 0x35u) != 0x1Eu) {
                draw_on_screen(g);
                check_far_off_screen(g);
                if (!g->c) {
                    g->y = (uint8_t)second;
                    mine_tortoise_check_hits(g);
                    if (!g->c) {
                        index_2 = (uint8_t)g->y;
                    } else {
                        mine_tortoise_check_open_water(g);
                        if (g->c) {
                            set_obj8(g, OBJ_SUB_STATE, 0u);
                            index_3 = (uint8_t)g->y;
                            set_obj8(g, OBJ_STATE, 4u);
                            g->y = index_3;
                            return;
                        }
                        set_obj8(g, OBJ_HEALTH, 0x10u);
                        set_obj8(g, 0x35u, 0x1Eu);
                        set_obj8(g, OBJ_SUB_STATE, 0x0Au);
                        set_obj8(g, OBJ_WEAKNESS, 0x0Eu);
                        start_anim(g, 3u);
                        index_2 = (uint8_t)g->y;
                    }
                    g->y = index_2;
                    return;
                }
                add_obj8(g, OBJ_SUB_STATE, 1);
                index_3 = second;
                set_obj8(g, OBJ_STATE, 4u);
                g->y = index_3;
                return;
            }
            index = 2u;
        }
        set_ram8(g, 0u, 0u);
        g->x = (uint8_t)(index << 2);
        mine_tortoise_spawn_bubble(g);
    }
    draw_on_screen(g);
    check_far_off_screen(g);
    if (!g->c) {
        g->y = (uint8_t)second;
        mine_tortoise_check_hits(g);
        if (!g->c) {
            index_2 = (uint8_t)g->y;
        } else {
            mine_tortoise_check_open_water(g);
            if (g->c) {
                set_obj8(g, OBJ_SUB_STATE, 0u);
                index_3 = (uint8_t)g->y;
                set_obj8(g, OBJ_STATE, 4u);
                g->y = index_3;
                return;
            }
            set_obj8(g, OBJ_HEALTH, 0x10u);
            set_obj8(g, 0x35u, 0x1Eu);
            set_obj8(g, OBJ_SUB_STATE, 0x0Au);
            set_obj8(g, OBJ_WEAKNESS, 0x0Eu);
            start_anim(g, 3u);
            index_2 = (uint8_t)g->y;
        }
        g->y = index_2;
        return;
    }
    add_obj8(g, OBJ_SUB_STATE, 1);
    index_3 = second;
    set_obj8(g, OBJ_STATE, 4u);
    g->y = index_3;
}

ROUTINE(mine_tortoise_chase) {
    step_anim(g);
    uint16_t second = g->y;
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u) {
        set_obj8(g, OBJ_SUB_STATE, 0u);
        index = (uint8_t)g->y;
    } else if (obj8(g, OBJ_FRAME_FLAGS) == 0u) {
        index = (uint8_t)g->y;
    } else {
        move_brake_both_signed(g);
        g->y = (uint8_t)second;
        mine_tortoise_spawn_trail(g);
        index = (uint8_t)g->y;
    }
    draw_on_screen(g);
    check_far_off_screen(g);
    uint8_t index_3 = 0u;
    if (!g->c) {
        g->y = index;
        mine_tortoise_check_hits(g);
        uint8_t index_2 = 0u;
        if (!g->c) {
            index_2 = (uint8_t)g->y;
        } else {
            mine_tortoise_check_open_water(g);
            if (g->c) {
                set_obj8(g, OBJ_SUB_STATE, 0u);
                index_3 = (uint8_t)g->y;
                set_obj8(g, OBJ_STATE, 4u);
                g->y = index_3;
                return;
            }
            set_obj8(g, OBJ_HEALTH, 0x10u);
            set_obj8(g, 0x35u, 0x1Eu);
            set_obj8(g, OBJ_SUB_STATE, 0x0Au);
            set_obj8(g, OBJ_WEAKNESS, 0x0Eu);
            start_anim(g, 3u);
            index_2 = (uint8_t)g->y;
        }
        g->y = index_2;
        return;
    }
    add_obj8(g, OBJ_SUB_STATE, 1);
    index_3 = index;
    set_obj8(g, OBJ_STATE, 4u);
    g->y = index_3;
}

ROUTINE(mine_tortoise_go_home) {
    step_anim(g);
    uint16_t second = g->y;
    uint8_t index = 0u;
    uint8_t index_2 = 0u;
    uint8_t index_3 = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u) {
        add_obj8(g, 0x35u, -1);
        if (obj8(g, 0x35u) != 0u) {
            set_ram16(g, 0u, 0x0020u);
            uint8_t distance = (uint8_t)(obj8(g, 0x36u) - obj8(g, OBJ_X) + 0x10u);
            g->x = obj8(g, 0x36u);
            if (distance > 0x20u) {
                mine_tortoise_aim_home(g);
                mine_tortoise_check_turn(g);
                if (!g->c) {
                    index = (uint8_t)g->y;
                } else {
                    set_obj8(g, 0x3Au, obj8(g, OBJ_SUB_STATE));
                    set_obj8(g, OBJ_SUB_STATE, 8u);
                    start_anim(g, 2u);
                    index = (uint8_t)g->y;
                }
                draw_on_screen(g);
                check_far_off_screen(g);
                if (!g->c) {
                    g->y = index;
                    mine_tortoise_check_hits(g);
                    if (!g->c) {
                        index_2 = (uint8_t)g->y;
                    } else {
                        mine_tortoise_check_open_water(g);
                        if (g->c) {
                            set_obj8(g, OBJ_SUB_STATE, 0u);
                            index_3 = (uint8_t)g->y;
                            set_obj8(g, OBJ_STATE, 4u);
                            g->y = index_3;
                            return;
                        }
                        set_obj8(g, OBJ_HEALTH, 0x10u);
                        set_obj8(g, 0x35u, 0x1Eu);
                        set_obj8(g, OBJ_SUB_STATE, 0x0Au);
                        set_obj8(g, OBJ_WEAKNESS, 0x0Eu);
                        start_anim(g, 3u);
                        index_2 = (uint8_t)g->y;
                    }
                    g->y = index_2;
                    return;
                }
                add_obj8(g, OBJ_SUB_STATE, 1);
                index_3 = index;
                set_obj8(g, OBJ_STATE, 4u);
                g->y = index_3;
                return;
            }
        }
        set_obj8(g, OBJ_SUB_STATE, 0u);
        index = second;
    } else if (obj8(g, OBJ_FRAME_FLAGS) == 0u) {
        index = (uint8_t)g->y;
    } else {
        move_brake_both_signed(g);
        g->y = (uint8_t)second;
        mine_tortoise_spawn_trail(g);
        index = (uint8_t)g->y;
    }
    draw_on_screen(g);
    check_far_off_screen(g);
    if (!g->c) {
        g->y = index;
        mine_tortoise_check_hits(g);
        if (!g->c) {
            index_2 = (uint8_t)g->y;
        } else {
            mine_tortoise_check_open_water(g);
            if (g->c) {
                set_obj8(g, OBJ_SUB_STATE, 0u);
                index_3 = (uint8_t)g->y;
                set_obj8(g, OBJ_STATE, 4u);
                g->y = index_3;
                return;
            }
            set_obj8(g, OBJ_HEALTH, 0x10u);
            set_obj8(g, 0x35u, 0x1Eu);
            set_obj8(g, OBJ_SUB_STATE, 0x0Au);
            set_obj8(g, OBJ_WEAKNESS, 0x0Eu);
            start_anim(g, 3u);
            index_2 = (uint8_t)g->y;
        }
        g->y = index_2;
        return;
    }
    add_obj8(g, OBJ_SUB_STATE, 1);
    index_3 = index;
    set_obj8(g, OBJ_STATE, 4u);
    g->y = index_3;
}

ROUTINE(mine_tortoise_turn) {
    step_anim(g);
    uint16_t second = g->y;
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u) {
        set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) ^ 0x40u);
        set_obj8(g, OBJ_SUB_STATE, obj8(g, 0x3Au));
        start_anim(g, 1u);
        index = (uint8_t)g->y;
    } else {
        mine_tortoise_sink_slowly(g);
        index = second;
    }
    draw_on_screen(g);
    check_far_off_screen(g);
    uint8_t index_3 = 0u;
    if (!g->c) {
        g->y = index;
        mine_tortoise_check_hits(g);
        uint8_t index_2 = 0u;
        if (!g->c) {
            index_2 = (uint8_t)g->y;
        } else {
            mine_tortoise_check_open_water(g);
            if (g->c) {
                set_obj8(g, OBJ_SUB_STATE, 0u);
                index_3 = (uint8_t)g->y;
                set_obj8(g, OBJ_STATE, 4u);
                g->y = index_3;
                return;
            }
            set_obj8(g, OBJ_HEALTH, 0x10u);
            set_obj8(g, 0x35u, 0x1Eu);
            set_obj8(g, OBJ_SUB_STATE, 0x0Au);
            set_obj8(g, OBJ_WEAKNESS, 0x0Eu);
            start_anim(g, 3u);
            index_2 = (uint8_t)g->y;
        }
        g->y = index_2;
        return;
    }
    add_obj8(g, OBJ_SUB_STATE, 1);
    index_3 = index;
    set_obj8(g, OBJ_STATE, 4u);
    g->y = index_3;
}

ROUTINE(mine_tortoise_check_open_water) {
    set_obj8(g, OBJ_PROBE_X, rom8(g, MINE_TORTOISE_CHECK_OPEN_WATER_DATA));
    set_obj8(g, OBJ_PROBE_Y, 0u - rom8(g, MINE_TORTOISE_CHECK_OPEN_WATER_DATA_2));
    probe_terrain_long(g);
    uint8_t index = 0u;
    if ((uint8_t)g->a >= 0x33u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, OBJ_PROBE_X, 0u - obj8(g, OBJ_PROBE_X));
        probe_terrain_long(g);
        if ((uint8_t)g->a < 0x33u) {
            g->c = false;
            return;
        }
        index = (uint8_t)g->y;
    }
    g->y = index;
    g->c = true;
}

ROUTINE(mine_tortoise_burst) {
    add_obj8(g, OBJ_SUB_STATE, 1);
    add_obj8(g, OBJ_SUB_STATE, 1);
    set_obj8(g, 0x3Cu, 0u);
    spawn_explosion(g);
    play_sound_here(g, 0x23u);
    set_obj8(g, OBJ_X_ACCEL, 0u);
    set_obj8(g, OBJ_Y_ACCEL, 0xF0u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)MINE_TORTOISE_BURST_DATA);
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    draw_on_screen(g);
    if (obj8(g, 0x35u) == 0u) {
        mine_tortoise_check_hits(g);
        if (g->c) {
            set_obj8(g, OBJ_SUB_STATE, 0u);
            set_obj8(g, OBJ_STATE, 4u);
        }
    } else {
        add_obj8(g, 0x35u, -1);
    }
}

ROUTINE(mine_tortoise_float_up) {
    step_anim(g);
    move_brake_both_signed(g);
    collide_terrain(g);
    if (obj8(g, OBJ_TERRAIN_TOUCH) != 0u) {
        set_obj8(g, OBJ_SUB_STATE, 0u);
        set_obj8(g, OBJ_STATE, 4u);
        return;
    }
    if (obj8(g, 0x3Cu) == 0u) {
        g->a = obj16(g, OBJ_Y) - 4u;
        check_in_flood_water(g);
        if (!g->c) {
            mine_tortoise_spawn_splash(g);
        }
    }
    g->a = obj16(g, OBJ_Y) + 4u;
    check_in_flood_water(g);
    if (!g->c) {
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_obj8(g, OBJ_SUB_STATE, 1);
        set_obj8(g, 0x3Du, 0u);
        start_anim(g, 4u);
    } else if (((uint16_t)(0x0100u - obj16(g, OBJ_Y_SPEED)) & 0x8000u) != 0u) {
        set_obj16(g, OBJ_Y_SPEED, 0x0100u);
    }
    draw_on_screen(g);
    if (obj8(g, 0x35u) == 0u) {
        mine_tortoise_check_hits(g);
        if (g->c) {
            set_obj8(g, OBJ_SUB_STATE, 0u);
            set_obj8(g, OBJ_STATE, 4u);
        }
    } else {
        add_obj8(g, 0x35u, -1);
    }
}

ROUTINE(mine_tortoise_bob_afloat) {
    add_obj8(g, 0x3Du, 1);
    set_obj16(g, OBJ_Y_SPEED, rom16(g, MINE_TORTOISE_BOB_AFLOAT_DATA + (uint16_t)(((obj16(g, 0x3Du) >> 5) & 3u) << 1)));
    move_object_y(g);
    step_anim(g);
    draw_on_screen(g);
    if (obj8(g, 0x35u) == 0u) {
        mine_tortoise_check_hits(g);
        if (g->c) {
            set_obj8(g, OBJ_SUB_STATE, 0u);
            set_obj8(g, OBJ_STATE, 4u);
        }
    } else {
        add_obj8(g, 0x35u, -1);
    }
}

ROUTINE(mine_tortoise_aim_home) {
    set_ram16(g, 0u, obj16(g, OBJ_X));
    set_ram16(g, 2u, obj16(g, OBJ_Y));
    set_ram16(g, 4u, obj16(g, 0x36u));
    set_ram16(g, 6u, obj16(g, 0x38u));
    direction_between(g);
    uint16_t value_3 = ((uint8_t)g->a & 0x1Fu) << 2;
    set_obj16(g, OBJ_X_SPEED, rom16(g, DIRECTION_X_SPEEDS + value_3));
    uint16_t value_2 = rom16(g, DIRECTION_Y_SPEEDS + value_3);
    set_obj16(g, OBJ_Y_SPEED, value_2);
    uint8_t value = 0u;
    if ((value_2 & 0x8000u) != 0u) {
        value = 0xF4u;
    } else {
        value = 0x0Cu;
    }
    set_obj8(g, OBJ_Y_ACCEL, value);
    set_obj8(g, 0x3Cu, 2u);
    set_obj8(g, 0x3Bu, (uint8_t)g->a & 0x1Fu);
    g->a = (high_byte(value_2) << 8) | obj8(g, 0x3Bu);
}

ROUTINE(mine_tortoise_aim_at_player) {
    direction_to_player(g);
    uint16_t value_3 = ((uint8_t)g->a & 0x1Fu) << 2;
    set_obj16(g, OBJ_X_SPEED, rom16(g, DIRECTION_X_SPEEDS + value_3));
    uint16_t value_2 = rom16(g, DIRECTION_Y_SPEEDS + value_3);
    set_obj16(g, OBJ_Y_SPEED, value_2);
    uint8_t value = 0u;
    if ((value_2 & 0x8000u) != 0u) {
        value = 0xF4u;
    } else {
        value = 0x0Cu;
    }
    set_obj8(g, OBJ_Y_ACCEL, value);
    set_obj8(g, 0x3Cu, 2u);
    set_obj8(g, 0x3Bu, (uint8_t)g->a & 0x1Fu);
    g->a = (high_byte(value_2) << 8) | obj8(g, 0x3Bu);
}

ROUTINE(mine_tortoise_check_turn) {
    set_ram8(g, 0u, 0u);
    if ((int8_t)(((uint8_t)g->a & 0x1Fu) - 0x10u) < 0) {
        set_obj8(g, OBJ_X_ACCEL, 0x0Cu);
        if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
            add_ram8(g, 0u, 1);
        }
    } else {
        set_obj8(g, OBJ_X_ACCEL, 0xF4u);
        if ((obj8(g, OBJ_ATTR) & 0x40u) != 0u) {
            add_ram8(g, 0u, 1);
        }
    }
    if ((int8_t)(((uint8_t)g->a & 0x0Fu) - 2u) < 0 || ((uint8_t)(((uint8_t)g->a & 0x0Fu) - 0x10u) & 0x80u) == 0u) {
        set_obj8(g, OBJ_X_ACCEL, 0u);
    }
    if (ram8(g, 0u) != 0u) {
        g->y = (uint8_t)g->a;
        g->c = true;
        return;
    }
    g->y = (uint8_t)g->a;
    g->c = false;
}

ROUTINE(mine_tortoise_sink_slowly) {
    uint16_t y_sub = obj16(g, OBJ_Y_SUB);
    set_obj16(g, OBJ_Y_SUB, y_sub + 0x0020u);
    uint16_t value = obj16(g, OBJ_Y + 1u) + ((y_sub >= 0xFFE0u) ? 1u : 0u);
    set_obj8(g, OBJ_Y + 1u, value);
}

ROUTINE(mine_tortoise_check_within) {
    set_ram16(g, 2u, g->a);
    set_ram16(g, 4u, ram16(g, 0u) >> 1);
    uint16_t value = (g->x - ram16(g, 2u)) + ram16(g, 4u);
    if ((value & 0x8000u) == 0u && (value == ram16(g, 0u) || value < ram16(g, 0u))) {
        g->a = value;
        g->c = true;
        return;
    }
    g->a = value;
    g->c = false;
}

ROUTINE(mine_tortoise_check_hits) {
    hurt_player_on_touch(g);
    take_shot_hits(g);
    if (!g->z && !g->v) {
        if (g->n) {
            g->c = true;
            return;
        }
        set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xF1u);
    }
    g->c = false;
}

ROUTINE(mine_tortoise_spawn_scraps) {
    set_ram8(g, 0u, obj8(g, OBJ_LAYER));
    set_ram8(g, 1u, 0x2Bu);
    set_a8(g, 5u);
    spawn_debris_piece(g);
    spawn_debris_piece(g);
    set_a8(g, 6u);
    spawn_debris_piece(g);
    spawn_debris_piece(g);
}

ROUTINE(mine_tortoise_spawn_splash) {
    set_ram16(g, 0u, 0u);
    set_ram16(g, 2u, obj16(g, OBJ_X));
    set_ram16(g, 4u, (obj16(g, OBJ_Y) + 8u) & 0xFFF0u);
    g->c = obj16(g, OBJ_Y) >= 0xFFF8u;
    mine_tortoise_spawn_water_effect(g);
    if (!g->c) {
        play_sound_centred(g, 0x14u);
        add_obj16(g, 0x3Cu, 1);
    }
}

ROUTINE(mine_tortoise_spawn_trail) {
    uint16_t second = g->y;
    uint8_t index = 0u;
    if (obj8(g, 0x3Cu) == 0u) {
        index = (uint8_t)g->y;
    } else if ((ram8(g, WRAM_FRAME_COUNTER) & 1u) != 0u) {
        index = (uint8_t)g->y;
    } else {
        add_obj8(g, 0x3Cu, -1);
        set_ram8(g, 0u, 0x40u);
        g->x = 8u;
        mine_tortoise_spawn_bubble(g);
        if (g->c) {
            index = second;
        } else {
            set_near8(g, ram16(g, 0u) + OBJ_X_ACCEL, 0u - obj8(g, OBJ_X_ACCEL));
            set_near8(g, ram16(g, 0u) + OBJ_Y_ACCEL, 0xF0u);
            set_near16(g, ram16(g, 0u) + OBJ_X_SPEED, rom16(g, DIRECTION_X_SPEEDS + (uint8_t)(((obj8(g, 0x3Bu) + 0x10u) & 0x1Fu) << 2)));
            set_near16(g, ram16(g, 0u) + OBJ_Y_SPEED, rom16(g, DIRECTION_Y_SPEEDS + (uint8_t)(((obj8(g, 0x3Bu) + 0x10u) & 0x1Fu) << 2)));
            index = ram8(g, 0u);
        }
    }
    g->y = index;
}

ROUTINE(mine_tortoise_spawn_bubble) {
    uint16_t slot = g->x;
    uint16_t second = g->y;
    g->a = rom16(g, MINE_TORTOISE_SPAWN_BUBBLE_DATA + slot);
    negate_if_mirrored(g);
    set_ram16(g, 2u, g->a + obj16(g, OBJ_X));
    uint16_t value = rom16(g, MINE_TORTOISE_SPAWN_BUBBLE_DATA_2 + slot) + obj16(g, OBJ_Y);
    set_ram16(g, 4u, value);
    set_ram16(g, 0u, ram16(g, 0u) | 2u);
    find_effect_slot(g);
    if (g->z) {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x0Cu);
        set_near8(g, g->x + OBJ_PARAM, ram8(g, 0u));
        set_near16(g, g->x + OBJ_X, ram16(g, 2u));
        set_near16(g, g->x + OBJ_Y, ram16(g, 4u));
        set_ram16(g, 0u, g->x);
    }
    g->y = (uint8_t)second;
    g->c = false;
}

ROUTINE(mine_tortoise_spawn_water_effect) {
    uint16_t second = g->y;
    find_effect_slot(g);
    if (g->z) {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x0Cu);
        set_near8(g, g->x + OBJ_PARAM, ram8(g, 0u));
        set_near16(g, g->x + OBJ_X, ram16(g, 2u));
        set_near16(g, g->x + OBJ_Y, ram16(g, 4u));
        set_ram16(g, 0u, g->x);
    }
    g->y = (uint8_t)second;
    g->c = false;
}

ROUTINE(mine_tortoise_spawn_failed_unused) {
    g->c = true;
}

ROUTINE(mine_tortoise_explode) {
    uint16_t second = g->y;
    add_obj8(g, OBJ_SUB_STATE, 1);
    set_a8(g, 2u);
    drop_random_item(g);
    spawn_explosion(g);
    play_sound_here(g, 0x23u);
    g->y = (uint8_t)second;
}

ROUTINE(mine_tortoise_remove) {
    if (obj8(g, OBJ_SUB_STATE) != 0u) {
        remove_and_respawn(g);
        return;
    }
    add_obj8(g, OBJ_SUB_STATE, 1);
    mine_tortoise_explode(g);
    mine_tortoise_spawn_scraps(g);
}
