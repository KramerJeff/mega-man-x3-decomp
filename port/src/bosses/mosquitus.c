#include "helpers.h"

#define DRAIN_STARTED 0x36u
#define DRAIN_TIMER 0x39u
#define DRAINS_LEFT 0x3Au
#define POOL_COLOUR 0x3Du
#define POOL_SURFACE_Y (WRAM_BOSS_VARS + 66u)

ROUTINE(update_mosquitus) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: mosquitus_start(g); break;
    case 2u: mosquitus_run(g); break;
    case 4u: mosquitus_defeat(g); break;
    case 6u: mosquitus_caught(g); break;
    case 8u: mosquitus_resume(g); break;
    case 0x0Au: mosquitus_stunned(g); break;
    default: break;
    }
}

ROUTINE(mosquitus_caught) {
    if ((obj8(g, 0x33u) & 0x80u) == 0u) {
        add_obj8(g, OBJ_INVULNERABLE, -1);
        if (obj8(g, OBJ_INVULNERABLE) != 0u) {
            mosquitus_run(g);
            return;
        }
    }
    run_gravity_well_catch(g);
}

ROUTINE(mosquitus_resume) {
    set_obj8(g, OBJ_STATE, 2u);
    mosquitus_run(g);
}

ROUTINE(mosquitus_stunned) {
    run_enemy_stun_undrawn(g);
    if (obj8(g, OBJ_STATE) != 4u) {
        mosquitus_run(g);
        return;
    }
    set_obj8(g, OBJ_STATE, 4u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
    set_obj8(g, 0x3Bu, 0u);
    player_enter_door(g);
    set_ram8(g, WRAM_SCENE_VARS + 1u, obj8(g, OBJ_STATE));
    set_ram8(g, WRAM_SCENE_VARS + 2u, obj8(g, OBJ_SUB_STATE));
    set_ram8(g, WRAM_SCENE_VARS + 3u, obj8(g, OBJ_STEP));
    draw_on_screen(g);
    step_anim(g);
}

ROUTINE(mosquitus_start) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: mosquitus_start_set_up_pools(g); break;
    case 2u: mosquitus_start_set_up(g); break;
    case 4u: mosquitus_intro(g); break;
    default: break;
    }
}

ROUTINE(mosquitus_start_set_up_pools) {
    uint16_t second = g->y;
    if (ram8(g, WRAM_GAME_SUB_STEP + 6u) == 0u) {
        set_obj8(g, OBJ_SUB_STATE, 2u);
        uint8_t index = 0x0Eu;
        do {
            set_ram8(g, 0x1CDA0u + index, rom8(g, MOSQUITUS_START_SET_UP_POOLS_BOSS_VARS + index));
            index = index - 1u;
        } while ((index & 0x80u) == 0u);
        set_ram8(g, WRAM_MESSAGE_FLAGS + 1u, ram8(g, WRAM_MESSAGE_FLAGS + 1u) | 1u);
        set_ram8(g, 0x1CD94u, 8u);
        set_obj8(g, 0x39u, 0x1Eu);
        player_enter_door(g);
    }
    g->y = second;
}

ROUTINE(mosquitus_start_set_up) {
    if (obj8(g, 0x39u) != 0u) {
        add_obj8(g, 0x39u, -1);
        return;
    }
    init_object(g);
    set_ram8(g, WRAM_SCENE_VARS + 4u, obj8(g, OBJ_WEAKNESS));
    set_obj8(g, OBJ_DAMAGE, 8u);
    set_obj8(g, OBJ_HEALTH, 0x20u);
    set_obj8(g, 0x37u, 0u);
    set_obj8(g, OBJ_LAYER, 6u);
    set_obj8(g, 0x38u, 0x29u);
    set_obj8(g, OBJ_ATTR, 0x29u);
    set_obj16(g, OBJ_X, ram16(g, WRAM_CAMERA_X) + 0x0140u);
    set_obj16(g, OBJ_Y, ram16(g, WRAM_CAMERA_Y) + 0x0040u);
    set_obj16(g, OBJ_X_SPEED, 0xFD00u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)MOSQUITUS_START_SET_UP_DATA);
    mosquitus_spawn_rotor(g);
    set_obj8(g, OBJ_SUB_STATE, 4u);
    set_obj8(g, OBJ_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
    start_anim(g, 0u);
    step_anim(g);
}

ROUTINE(mosquitus_intro) {
    mosquitus_intro_fly_in(g);
    draw_on_screen(g);
    step_anim(g);
}

ROUTINE(mosquitus_intro_fly_in) {
    uint16_t second = g->y;
    move_object_x(g);
    if (((uint16_t)((ram16(g, WRAM_CAMERA_X) + 0x00C0u) - obj16(g, OBJ_X)) & 0x8000u) == 0u) {
        uint8_t index = 0u;
        do {
            set_ram16(g, 0x1CDC0u + index, ram16(g, 0x0480u + index));
            set_ram16(g, 0x1CAC0u + index, ram16(g, 0x0480u + index));
            index = index + 2u;
        } while (index != 0x20u);
        set_obj8(g, OBJ_STATE, 2u);
        set_obj8(g, OBJ_SUB_STATE, 0u);
        set_obj8(g, OBJ_STEP, 0u);
        set_obj8(g, 0x3Du, 0u);
        player_end_scene_wait(g);
        mosquitus_begin_hover(g);
    }
    g->y = second;
}

ROUTINE(mosquitus_run) {
    end_if_player_dead(g);
    blink_boss_after_hit(g);
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: mosquitus_hover(g); break;
    case 2u: mosquitus_swoop(g); break;
    case 4u: mosquitus_drain_player(g); break;
    case 6u: mosquitus_let_go(g); break;
    case 8u: mosquitus_climb(g); break;
    case 0x0Au: mosquitus_throw_ball(g); break;
    case 0x0Cu: mosquitus_drink_first_pool(g); break;
    case 0x0Eu: mosquitus_drink_second_pool(g); break;
    case 0x10u: mosquitus_catch_player_while_full(g); break;
    default: break;
    }
    take_shot_hits(g);
    uint16_t second = g->y;
    uint8_t index = 0u;
    if (!g->n) {
        if (!g->z) {
            play_sound_here(g, 0x21u);
            set_obj8(g, 0x37u, 0x3Cu);
            set_obj8(g, OBJ_WEAKNESS, 1u);
            set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xF1u);
            index = second;
        } else if (obj8(g, OBJ_HEALTH) == 0u) {
            set_obj8(g, OBJ_STATE, 4u);
            set_obj8(g, OBJ_SUB_STATE, 0u);
            set_obj8(g, OBJ_STEP, 0u);
            set_obj8(g, 0x3Bu, 0u);
            player_enter_door(g);
            index = second;
        } else {
            hurt_player_on_touch(g);
            index = (uint8_t)g->y;
        }
        set_ram8(g, WRAM_SCENE_VARS + 1u, obj8(g, OBJ_STATE));
        set_ram8(g, WRAM_SCENE_VARS + 2u, obj8(g, OBJ_SUB_STATE));
        set_ram8(g, WRAM_SCENE_VARS + 3u, obj8(g, OBJ_STEP));
        draw_on_screen(g);
        g->y = index;
        step_anim(g);
        return;
    }
    set_obj8(g, OBJ_STATE, 4u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
    set_obj8(g, 0x3Bu, 0u);
    player_enter_door(g);
    index = second;
    set_ram8(g, WRAM_SCENE_VARS + 1u, obj8(g, OBJ_STATE));
    set_ram8(g, WRAM_SCENE_VARS + 2u, obj8(g, OBJ_SUB_STATE));
    set_ram8(g, WRAM_SCENE_VARS + 3u, obj8(g, OBJ_STEP));
    draw_on_screen(g);
    g->y = index;
    step_anim(g);
}

ROUTINE(mosquitus_hover) {
    uint16_t second = g->y;
    move_object(g);
    mosquitus_update_hover_speed(g);
    uint8_t index = 0u;
    if ((obj8(g, 0x39u) | obj8(g, 0x3Au)) == 0u) {
        if (ram16(g, WRAM_PLAYER_Y) < obj16(g, OBJ_Y)) {
            direction_to_player(g);
            set_obj16(g, OBJ_X_SPEED, rom16(g, DIRECTION_X_SPEEDS + (uint8_t)((uint8_t)g->a << 2)));
            set_obj16(g, OBJ_Y_SPEED, rom16(g, DIRECTION_Y_SPEEDS + (uint8_t)((uint8_t)g->a << 2)));
            set_obj8(g, OBJ_SUB_STATE, 0x0Au);
            set_obj8(g, OBJ_STEP, 0u);
            return;
        }
        g->y = 0x0030u;
        check_player_near_x(g);
        if (!g->c) {
            object_face_player(g);
            direction_to_player(g);
            if ((((uint8_t)g->a + 8u) & 0x10u) != 0u) {
                set_obj16(g, OBJ_X_SPEED, rom16(g, DIRECTION_X_SPEEDS + (uint8_t)((uint8_t)g->a << 2)) << 1);
                set_obj16(g, OBJ_Y_SPEED, rom16(g, DIRECTION_Y_SPEEDS + (uint8_t)((uint8_t)g->a << 2)) << 1);
                set_obj8(g, OBJ_SUB_STATE, 2u);
            }
            g->y = (uint8_t)g->a;
            return;
        }
        index = 0x30u;
    } else {
        add_obj16(g, 0x39u, -1);
        index = second;
    }
    g->y = index;
}

ROUTINE(mosquitus_swoop) {
    uint16_t second = g->y;
    move_object(g);
    uint8_t index = 0u;
    if (ram8(g, WRAM_PLAYER_SUB_STATE) == 0x74u) {
        index = second;
    } else if (ram8(g, WRAM_PLAYER_BLINK_TIMER) != 0u) {
        index = second;
    } else {
        g->x = 0x09D8u;
        check_overlap(g);
        if (g->c) {
            set_obj8(g, OBJ_SUB_STATE, 4u);
            set_obj8(g, 0x39u, 0x1Eu);
            set_obj8(g, 0x3Au, 8u);
            set_obj8(g, OBJ_DAMAGE, 4u);
            set_obj8(g, 0x3Cu, 0x1Eu);
            set_obj8(g, 0x3Bu, 0u);
            set_obj8(g, 0x36u, 0u);
            player_held_by_boss(g);
            uint8_t index_3 = 0u;
            if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
                index_3 = 0u;
            } else {
                index_3 = 2u;
            }
            set_ram16(g, 0x1CD90u, ram16(g, WRAM_PLAYER_X) + rom16(g, MOSQUITUS_HOVER_SLOW_DOWN_DATA + index_3));
            set_ram16(g, 0x1CD92u, ram16(g, WRAM_PLAYER_Y));
            g->a = (ram8(g, WRAM_PLAYER_Y + 1u) << 8) | 1u;
            set_anim(g);
            return;
        }
        index = second;
    }
    g->y = index;
    collide_terrain(g);
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 3u) != 0u) {
        set_obj8(g, OBJ_X_SPEED, 0u);
        set_obj8(g, OBJ_X_SPEED + 1u, 0u);
    }
    uint8_t index_2 = 0u;
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 4u) != 0u) {
        mosquitus_find_pool(g);
        if (g->z) {
            set_obj8(g, OBJ_SUB_STATE, 8u);
            set_obj16(g, OBJ_Y_SPEED, 0x0200u);
            set_obj16(g, OBJ_X_SPEED, 0u);
            set_obj8(g, 0x36u, 0u);
            return;
        }
        uint8_t value = 0u;
        if (obj8(g, 0x3Du) == 0u) {
            set_obj8(g, 0x3Du, ram8(g, 0x1CD95u));
            value = 0x0Cu;
        } else {
            value = 0x0Eu;
        }
        set_obj8(g, OBJ_SUB_STATE, value);
        mosquitus_set_drink_palette(g);
        start_anim(g, 1u);
        index_2 = (uint8_t)g->y;
    } else {
        if (obj16(g, OBJ_Y) >= 0x07A0u) {
            set_obj8(g, OBJ_SUB_STATE, 8u);
            set_obj16(g, OBJ_Y_SPEED, 0x0200u);
            set_obj16(g, OBJ_X_SPEED, 0u);
            set_obj8(g, 0x36u, 0u);
            return;
        }
        index_2 = (uint8_t)g->y;
    }
    g->y = index_2;
}

static void show_drain(Game *g) {
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        return;
    }
    if (obj8(g, DRAIN_STARTED) != 0u) {
        start_anim(g, 0x0Cu);
        return;
    }
    set_obj8(g, DRAIN_STARTED, 1u);
    set_obj8(g, DRAIN_TIMER, 0x3Cu);
    start_anim(g, obj8(g, POOL_COLOUR) != 0u ? 0x0Du : 0x0Cu);
}

static bool drain_is_over(Game *g) {
    add_obj8(g, DRAIN_TIMER, -1);
    if (obj8(g, DRAIN_TIMER) == 0u) {
        set_obj8(g, DRAIN_TIMER, 0x5Au);
        add_obj8(g, DRAINS_LEFT, -1);
        if (obj8(g, DRAINS_LEFT) == 0u) {
            return true;
        }
        player_held_by_boss(g);
        damage_player(g);
        if ((ram8(g, WRAM_PLAYER_HEALTH) & 0x7Fu) == 0u) {
            return true;
        }
    }
    mosquitus_check_player_breaks_free(g);
    return g->c;
}

ROUTINE(mosquitus_drain_player) {
    show_drain(g);
    set_ram16(g, WRAM_PLAYER_X, obj16(g, OBJ_X));
    set_ram16(g, WRAM_PLAYER_Y, ram16(g, POOL_SURFACE_Y));
    if (obj8(g, POOL_COLOUR) != 0u) {
        set_obj8(g, OBJ_SUB_STATE, 0x10u);
        set_obj8(g, OBJ_STEP, 0u);
    } else if (drain_is_over(g)) {
        player_release_grab(g);
        set_obj8(g, OBJ_SUB_STATE, 6u);
        start_anim(g, 3u);
    }
}

ROUTINE(mosquitus_let_go) {
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        return;
    }
    start_anim(g, 0u);
    set_obj8(g, OBJ_SUB_STATE, 8u);
    set_obj16(g, OBJ_Y_SPEED, 0x0200u);
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj8(g, 0x36u, 0u);
}

ROUTINE(mosquitus_climb) {
    move_object_y(g);
    if ((int16_t)(obj16(g, OBJ_Y) - 0x0740u) >= 0) {
        return;
    }
    set_obj8(g, OBJ_SUB_STATE, 0u);
    mosquitus_begin_hover(g);
}

ROUTINE(mosquitus_throw_ball) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: mosquitus_throw_ball_approach(g); break;
    case 2u: mosquitus_throw_ball_launch(g); break;
    case 4u: mosquitus_throw_ball_wait(g); break;
    case 6u: mosquitus_throw_ball_end(g); break;
    default: break;
    }
}

ROUTINE(mosquitus_throw_ball_approach) {
    object_face_player(g);
    g->y = 0x00A0u;
    check_player_near_x(g);
    if (!g->c) {
        check_player_near_y(g);
        if (!g->c) {
            set_obj8(g, OBJ_STEP, 2u);
            set_obj8(g, 0x36u, 0u);
            start_anim(g, 4u);
            return;
        }
    }
    move_object(g);
    collide_terrain(g);
    if (obj8(g, OBJ_TERRAIN_TOUCH) != 0u) {
        set_obj8(g, OBJ_STEP, 6u);
        set_obj8(g, 0x36u, 6u);
    }
}

ROUTINE(mosquitus_throw_ball_launch) {
    uint8_t index = 0u;
    if (obj8(g, 0x36u) != 0u) {
        if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
            index = (uint8_t)g->y;
        } else {
            set_obj8(g, OBJ_STEP, 4u);
            start_anim(g, 5u);
            index = (uint8_t)g->y;
        }
    } else if ((obj8(g, OBJ_FRAME_FLAGS) & 0x40u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        mosquitus_spawn_ball(g);
        add_obj8(g, 0x36u, 1);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(mosquitus_throw_ball_wait) {
    uint8_t index = 0u;
    if ((obj8(g, 0x36u) & 0x80u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, OBJ_STEP, 6u);
        set_obj8(g, 0x36u, 0u);
        start_anim(g, 6u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(mosquitus_throw_ball_end) {
    uint8_t index = 0u;
    if (obj8(g, 0x36u) == 0u && (obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u) {
        add_obj8(g, 0x36u, 1);
        start_anim(g, 0u);
        index = (uint8_t)g->y;
    } else if (0x0740u < obj16(g, OBJ_Y)) {
        set_obj16(g, OBJ_Y, 0x0740u);
        if (obj8(g, 0x36u) != 0u) {
            set_obj8(g, OBJ_SUB_STATE, 0u);
            set_obj8(g, OBJ_STEP, 0u);
            set_obj8(g, 0x36u, 0u);
            mosquitus_begin_hover(g);
            return;
        }
        index = (uint8_t)g->y;
    } else {
        add_obj16(g, OBJ_Y, 1);
        add_obj16(g, OBJ_Y, 1);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(mosquitus_drink_first_pool) {
    if (obj8(g, OBJ_STEP) == 0u) {
        uint8_t index = 0u;
        if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
            index = (uint8_t)g->y;
        } else {
            set_obj8(g, OBJ_STEP, 2u);
            set_obj8(g, 0x39u, 4u);
            start_anim(g, 0x0Cu);
            index = (uint8_t)g->y;
        }
        g->y = index;
        return;
    }
    add_obj8(g, 0x39u, -1);
    uint8_t index_2 = 0u;
    if (obj8(g, 0x39u) != 0u) {
        index_2 = (uint8_t)g->y;
    } else {
        set_obj8(g, 0x39u, 4u);
        set_ram16(g, 8u, 0x0010u);
        g->x = 0x0180u;
        step_palette_to_target(g);
        if (g->c) {
            index_2 = (uint8_t)g->y;
        } else {
            set_obj8(g, OBJ_SUB_STATE, 6u);
            set_obj8(g, OBJ_STEP, 0u);
            start_anim(g, 3u);
            index_2 = (uint8_t)g->y;
        }
    }
    g->y = index_2;
}

ROUTINE(mosquitus_drink_second_pool) {
    if (obj8(g, OBJ_STEP) == 0u) {
        if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
            return;
        }
        set_obj8(g, OBJ_STEP, 2u);
        set_obj8(g, 0x39u, 4u);
        uint8_t index = 0u;
        uint16_t value = 0u;
        for (;;) {
            value = ram16(g, 0x1CDC0u + index);
            set_ram16(g, 0x1CAC0u + index, value);
            if ((uint8_t)(index + 2u) == 0x20u) {
                break;
            }
            index = index + 2u;
        }
        g->a = (high_byte(value) << 8) | 0x0Du;
        set_anim(g);
        return;
    }
    add_obj8(g, 0x39u, -1);
    uint8_t index_2 = 0u;
    if (obj8(g, 0x39u) != 0u) {
        index_2 = (uint8_t)g->y;
    } else {
        set_obj8(g, 0x39u, 4u);
        set_ram16(g, 8u, 0x0010u);
        g->x = 0x0180u;
        step_palette_to_target(g);
        if (g->c) {
            index_2 = (uint8_t)g->y;
        } else {
            if (ram8(g, 0x1CD95u) != obj8(g, 0x3Du)) {
                if ((uint8_t)(ram8(g, 0x1CD95u) + obj8(g, 0x3Du)) == 3u) {
                    mosquitus_spawn_low_spout(g);
                } else if ((uint8_t)(ram8(g, 0x1CD95u) + obj8(g, 0x3Du)) == 4u) {
                    mosquitus_spawn_tall_spout(g);
                } else {
                    mosquitus_spawn_sticky_spout(g);
                }
            }
            set_obj8(g, OBJ_SUB_STATE, 6u);
            set_obj8(g, OBJ_STEP, 0u);
            set_obj8(g, 0x3Du, 0u);
            start_anim(g, 3u);
            index_2 = (uint8_t)g->y;
        }
    }
    g->y = index_2;
}

ROUTINE(mosquitus_catch_player_while_full) {
    mosquitus_drink_second_pool(g);
    if (obj8(g, 0x3Du) == 0u) {
        player_release_grab(g);
    }
}

ROUTINE(mosquitus_defeat) {
    switch (obj8(g, 0x3Bu)) {
    case 0u: mosquitus_defeat_begin(g); break;
    case 2u: mosquitus_defeat_explode(g); break;
    case 4u: mosquitus_defeat_end(g); break;
    case 6u: mosquitus_defeat_remove(g); break;
    case 8u: mosquitus_defeat_hover_before_crash(g); break;
    case 0x0Au: mosquitus_defeat_crash_into_zero(g); break;
    default: break;
    }
}

ROUTINE(mosquitus_defeat_begin) {
    uint8_t index = 0u;
    if (ram8(g, WRAM_PLAYER_CHARACTER) == 0u) {
        set_ram8(g, WRAM_FIXED_RED, 0u);
        set_ram8(g, WRAM_FIXED_GREEN, 0u);
        set_ram8(g, WRAM_FIXED_BLUE, 0u);
        set_obj8(g, 0x3Bu, 2u);
        set_obj8(g, OBJ_PARAM, 2u);
        set_obj8(g, 0x39u, 0x1Eu);
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, 0x3Bu, 8u);
        start_anim(g, 0u);
        index = (uint8_t)g->y;
    }
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | obj8(g, 0x38u));
    g->y = index;
    draw_on_screen(g);
}

ROUTINE(mosquitus_defeat_explode) {
    if (obj8(g, 0x39u) != 0u) {
        add_obj8(g, 0x39u, -1);
        draw_on_screen(g);
        return;
    }
    boss_explode(g);
    if ((obj8(g, 0x34u) & 0x80u) == 0u) {
        return;
    }
    set_obj8(g, 0x3Bu, 4u);
    set_obj8(g, 0x39u, 0x3Cu);
}

ROUTINE(mosquitus_defeat_end) {
    add_obj8(g, 0x39u, -1);
    if (obj8(g, 0x39u) != 0u) {
        return;
    }
    g->x = 0x00A0u;
    g->y = 0x001Cu;
    load_palette_set_at(g);
    uint16_t slot = g->x;
    uint16_t second = g->y;
    set_obj8(g, 0x3Bu, 6u);
    set_ram8(g, WRAM_MESSAGE_FLAGS + 1u, ram8(g, WRAM_MESSAGE_FLAGS + 1u) & 0x7Fu);
    set_ram8(g, WRAM_FREEZE_PALETTE_SCRIPTS, 0u);
    if (ram8(g, WRAM_PLAYER_CHARACTER) != 0u) {
        g->y = (uint8_t)g->y;
        mosquitus_defeat_remove(g);
        return;
    }
    player_end_scene_wait(g);
    set_ram8(g, WRAM_MESSAGE_FLAGS + 1u, ram8(g, WRAM_MESSAGE_FLAGS + 1u) & 0x7Eu);
    set_a8(g, 0x17u);
    g->x = (uint8_t)slot;
    g->y = (uint8_t)second;
    sound_play_song_long(g);
    mosquitus_defeat_remove(g);
}

ROUTINE(mosquitus_defeat_remove) {
    remove_object(g);
}

ROUTINE(mosquitus_defeat_hover_before_crash) {
    trail_smoke_every_fourth_frame(g);
    uint16_t second = g->y;
    uint8_t index = 0u;
    uint16_t value = 0u;
    if ((int16_t)(obj16(g, OBJ_Y) - 0x0742u) >= 0) {
        random(g);
        value = 0u - ((uint8_t)g->a & 3u);
    } else {
        if ((int16_t)(obj16(g, OBJ_Y) - 0x073Eu) >= 0) {
            object_face_player(g);
            set_obj8(g, 0x3Bu, 0x0Au);
            mosquitus_aim_crash_at_player(g);
            index = (uint8_t)g->y;
            g->y = index;
            step_anim(g);
            draw_on_screen(g);
            return;
        }
        random(g);
        value = (uint8_t)g->a & 3u;
    }
    set_obj16(g, OBJ_Y, value + obj16(g, OBJ_Y));
    index = second;
    g->y = index;
    step_anim(g);
    draw_on_screen(g);
}

ROUTINE(mosquitus_defeat_crash_into_zero) {
    trail_smoke_every_fourth_frame(g);
    uint16_t second = g->y;
    move_object(g);
    uint8_t value_2 = obj8(g, 0x3Au);
    add_obj8(g, 0x3Au, 1);
    uint8_t value = value_2 & 3u;
    uint8_t index = 0u;
    if (value != 0u) {
        index = second;
    } else {
        random(g);
        set_ram8(g, 0u, (uint8_t)g->a);
        if (((uint8_t)g->a & 3u) != 0u) {
            mosquitus_aim_crash_at_player(g);
            index = (uint8_t)g->y;
        } else {
            set_a8(g, ram8(g, 0u) & 0x1Fu);
            mosquitus_set_crash_speed(g);
            index = second;
        }
    }
    g->y = index;
    collide_terrain(g);
    if (obj8(g, OBJ_TERRAIN_TOUCH) != 0u) {
        if ((obj8(g, OBJ_TERRAIN_TOUCH) & 3u) != 0u) {
            set_obj8(g, OBJ_X_SPEED, 0u);
            set_obj8(g, OBJ_X_SPEED + 1u, 0u);
        }
        if ((obj8(g, OBJ_TERRAIN_TOUCH) & 4u) != 0u) {
            set_ram8(g, WRAM_PLAYER_HEALTH, 1u);
            set_a8(g, 0x0Eu);
            start_zero_scene(g);
            set_ram8(g, WRAM_FIXED_RED, 0u);
            set_ram8(g, WRAM_FIXED_GREEN, 0u);
            set_ram8(g, WRAM_FIXED_BLUE, 0u);
            set_obj8(g, 0x3Bu, 2u);
            set_obj8(g, OBJ_PARAM, 2u);
            set_obj8(g, 0x39u, 0x1Eu);
            set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | obj8(g, 0x38u));
            draw_on_screen(g);
            return;
        }
    }
    step_anim(g);
    draw_on_screen(g);
}

ROUTINE(mosquitus_aim_crash_at_player) {
    direction_to_player(g);
    mosquitus_set_crash_speed(g);
}

ROUTINE(mosquitus_set_crash_speed) {
    uint16_t value = 0u;
    if ((rom16(g, DIRECTION_X_SPEEDS + (uint8_t)((uint8_t)g->a << 2)) & 0x8000u) == 0u) {
        uint16_t value_6 = rom16(g, DIRECTION_X_SPEEDS + (uint8_t)((uint8_t)g->a << 2)) >> 1;
        value = value_6;
    } else {
        uint16_t value_5 = (rom16(g, DIRECTION_X_SPEEDS + (uint8_t)((uint8_t)g->a << 2)) >> 1) | 0x8000u;
        value = value_5;
    }
    set_obj16(g, OBJ_X_SPEED, value);
    uint16_t value_2 = 0u;
    if ((rom16(g, DIRECTION_Y_SPEEDS + (uint8_t)((uint8_t)g->a << 2)) & 0x8000u) == 0u) {
        uint16_t value_4 = rom16(g, DIRECTION_Y_SPEEDS + (uint8_t)((uint8_t)g->a << 2)) >> 1;
        value_2 = value_4;
    } else {
        uint16_t value_3 = (rom16(g, DIRECTION_Y_SPEEDS + (uint8_t)((uint8_t)g->a << 2)) >> 1) | 0x8000u;
        value_2 = value_3;
    }
    set_obj16(g, OBJ_Y_SPEED, value_2);
}

ROUTINE(trail_smoke_every_fourth_frame_long) {
    trail_smoke_every_fourth_frame(g);
}

ROUTINE(trail_smoke_every_fourth_frame) {
    set_obj8(g, 0x39u, (obj8(g, 0x39u) + 1u) & 3u);
    uint8_t index = 0u;
    if (obj8(g, 0x39u) != 0u) {
        index = (uint8_t)g->y;
    } else {
        random(g);
        set_ram16(g, 0u, (uint8_t)g->a & 0x1Fu);
        random(g);
        set_ram16(g, 2u, (uint8_t)g->a & 0x1Fu);
        if ((ram8(g, 0u) & 1u) != 0u) {
            set_ram16(g, 0u, 0u - ram16(g, 0u));
        }
        if ((ram8(g, 2u) & 1u) != 0u) {
            set_ram16(g, 2u, 0u - ram16(g, 2u));
        }
        set_ram16(g, 4u, 0u);
        set_ram16(g, 6u, 0x00C0u);
        spawn_moving_smoke(g);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(mosquitus_begin_hover) {
    object_face_player(g);
    uint8_t value = 0u;
    if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
        value = 0xC0u;
    } else {
        value = 0x40u;
    }
    set_obj8(g, OBJ_X_ACCEL, value);
    set_obj8(g, OBJ_Y_ACCEL, 0x20u);
    set_obj8(g, 0x35u, 0u);
    random(g);
    set_obj16(g, 0x39u, rom16(g, MOSQUITUS_BEGIN_HOVER_DATA + (uint8_t)(((uint8_t)g->a & 3u) << 1)));
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
}

ROUTINE(mosquitus_update_hover_speed) {
    uint16_t value = 0u;
    if ((obj16(g, OBJ_Y_SPEED) & 0x8000u) == 0u) {
        value = obj16(g, OBJ_Y_SPEED);
    } else {
        value = 0u - obj16(g, OBJ_Y_SPEED);
    }
    if (value >= 0x0100u) {
        set_obj16(g, OBJ_Y_ACCEL, obj16(g, OBJ_Y_ACCEL) ^ 0x00C0u);
    }
    uint16_t value_2 = 0u;
    if ((obj8(g, OBJ_Y_ACCEL) & 0x80u) == 0u) {
        value_2 = obj8(g, OBJ_Y_ACCEL);
    } else {
        value_2 = obj8(g, OBJ_Y_ACCEL) | 0xFF00u;
    }
    set_obj16(g, OBJ_Y_SPEED, value_2 + obj16(g, OBJ_Y_SPEED));
    switch (obj8(g, 0x35u)) {
    case 0u: mosquitus_hover_speed_up(g); break;
    case 2u: mosquitus_hover_cruise(g); break;
    case 4u: mosquitus_hover_slow_down(g); break;
    default: break;
    }
}

ROUTINE(mosquitus_hover_speed_up) {
    uint16_t value = 0u;
    if ((obj16(g, OBJ_X_SPEED) & 0x8000u) == 0u) {
        value = obj16(g, OBJ_X_SPEED);
    } else {
        value = 0u - obj16(g, OBJ_X_SPEED);
    }
    if (value >= 0x0200u) {
        set_obj8(g, 0x35u, 2u);
        return;
    }
    uint16_t value_2 = 0u;
    if ((obj8(g, OBJ_X_ACCEL) & 0x80u) == 0u) {
        value_2 = obj8(g, OBJ_X_ACCEL);
    } else {
        value_2 = obj8(g, OBJ_X_ACCEL) | 0xFF00u;
    }
    set_obj16(g, OBJ_X_SPEED, value_2 + obj16(g, OBJ_X_SPEED));
}

ROUTINE(mosquitus_hover_cruise) {
    if ((obj16(g, OBJ_X_SPEED) & 0x8000u) == 0u) {
        if (obj16(g, OBJ_X) < 0x0BC0u) {
            return;
        }
    } else if (obj16(g, OBJ_X) >= 0x0A40u) {
        return;
    }
    set_obj16(g, OBJ_X_ACCEL, obj16(g, OBJ_X_ACCEL) ^ 0x0080u);
    set_obj8(g, 0x35u, 4u);
}

ROUTINE(mosquitus_hover_slow_down) {
    if (obj16(g, OBJ_X_SPEED) == 0u) {
        set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) ^ 0x40u);
        set_obj8(g, 0x35u, 0u);
        return;
    }
    uint16_t value = 0u;
    if ((obj8(g, OBJ_X_ACCEL) & 0x80u) == 0u) {
        value = obj8(g, OBJ_X_ACCEL);
    } else {
        value = obj8(g, OBJ_X_ACCEL) | 0xFF00u;
    }
    set_obj16(g, OBJ_X_SPEED, value + obj16(g, OBJ_X_SPEED));
}

ROUTINE(mosquitus_find_pool) {
    uint16_t value = 0u;
    if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
        value = 0xFFF0u;
    } else {
        value = 0x0010u;
    }
    uint16_t value_2 = (uint16_t)((value + obj16(g, OBJ_X)) - 0x0A10u) >> 5;
    set_ram8(g, 0x1CD96u, value_2);
    set_ram8(g, 0x1CD95u, ram8(g, 0x1CDA0u + (uint8_t)value_2));
    g->a = (high_byte(value_2) << 8) | ram8(g, 0x1CDA0u + (uint8_t)value_2);
    g->z = ram8(g, 0x1CDA0u + (uint8_t)value_2) == 0u;
}

ROUTINE(mosquitus_set_drink_palette) {
    uint16_t index = 6u;
    uint16_t index_2 = rom16(g, MOSQUITUS_SET_DRINK_PALETTE_DATA + (uint16_t)(((((high_byte(g->a) << 8) | obj8(g, 0x3Du)) - 1u) & 3u) << 1));
    uint16_t active = 0u;
    for (;;) {
        active = near16(g, index_2);
        set_ram16(g, 0x1CAC0u + index, active);
        index = index + 2u;
        if (index == 0x000Eu) {
            break;
        }
        index_2 = index_2 + 2u;
    }
    g->a = active;
}

ROUTINE(mosquitus_check_player_breaks_free) {
    if ((ram8(g, WRAM_PAD1_PRESSED) | ram8(g, WRAM_PAD1_PRESSED + 1u)) != 0u) {
        add_obj8(g, 0x3Bu, 1);
    }
    add_obj8(g, 0x3Cu, -1);
    if (obj8(g, 0x3Cu) == 0u) {
        if ((int8_t)(obj8(g, 0x3Bu) - 8u) >= 0) {
            g->c = true;
            return;
        }
        set_obj8(g, 0x3Cu, 0x1Eu);
        set_obj8(g, 0x3Bu, 0u);
    }
    g->c = false;
}

ROUTINE(mosquitus_spawn_rotor) {
    find_effect_slot(g);
    uint8_t value = 0u;
    uint8_t value_2 = 0u;
    if (!g->z) {
        value = high_byte(g->a);
        value_2 = (uint8_t)g->a;
    } else {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x26u);
        set_near8(g, g->x + OBJ_TILE_BASE, 0u);
        set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
        set_near16(g, g->x + OBJ_X_SPEED, g->dp);
        value = high_byte(g->dp);
        value_2 = (uint8_t)g->dp;
    }
    g->a = (value << 8) | value_2;
}

ROUTINE(mosquitus_spawn_ball) {
    uint16_t second = g->y;
    find_enemy_shot_slot(g);
    uint16_t index_2 = 0u;
    if (!g->z) {
        index_2 = second;
    } else {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x28u);
        set_near8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
        set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
        set_near8(g, g->x + 0x37u, 0u);
        set_near8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR) | obj8(g, 0x38u));
        uint16_t index = 0u;
        if ((near8(g, g->x + OBJ_ATTR) & 0x40u) == 0u) {
            index = 0u;
        } else {
            index = 2u;
        }
        set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X) + rom16(g, MOSQUITUS_SPAWN_BALL_DATA + index));
        set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y) + rom16(g, MOSQUITUS_SPAWN_BALL_DATA_2));
        set_near16(g, g->x + 0x38u, g->dp);
        index_2 = index;
    }
    g->y = (uint8_t)index_2;
}

ROUTINE(mosquitus_spawn_low_spout) {
    find_enemy_shot_slot(g);
    uint16_t slot = g->x;
    if (g->z) {
        mosquitus_init_spout(g);
        set_near8(g, slot + 0x37u, 2u);
    }
}

ROUTINE(mosquitus_spawn_tall_spout) {
    find_enemy_shot_slot(g);
    uint16_t slot = g->x;
    if (g->z) {
        mosquitus_init_spout(g);
        set_near8(g, slot + 0x37u, 4u);
    }
}

ROUTINE(mosquitus_spawn_sticky_spout) {
    find_enemy_shot_slot(g);
    uint16_t slot = g->x;
    if (g->z) {
        mosquitus_init_spout(g);
        set_near8(g, slot + 0x37u, 6u);
    }
}

ROUTINE(mosquitus_init_spout) {
    set_near8(g, g->x, near8(g, g->x) + 1u);
    set_near8(g, g->x + OBJ_TYPE, 0x28u);
    set_near8(g, g->x + OBJ_TILE_BASE, 0x70u);
    set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET) + 1u);
    set_near8(g, g->x + OBJ_PARAM, ram8(g, 0x1CD96u));
    set_near8(g, g->x + OBJ_ATTR, 0x2Bu);
    set_near16(g, g->x + 0x38u, g->dp);
    g->a = g->dp;
}
