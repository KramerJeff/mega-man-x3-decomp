#include "helpers.h"

ROUTINE(update_beetle_shot) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: beetle_shot_start(g); break;
    case 2u: beetle_shot_run(g); break;
    case 4u: beetle_shot_remove(g); break;
    case 6u: beetle_shot_caught(g); break;
    case 8u: beetle_shot_resume(g); break;
    case 0x0Au: beetle_shot_stunned(g); break;
    default: break;
    }
}

ROUTINE(beetle_shot_start) {
    switch (obj8(g, OBJ_PARAM)) {
    case 0u: beetle_toss_start(g); break;
    case 2u: beetle_gravity_ball_start(g); break;
    case 4u: beetle_black_hole_start(g); break;
    default: break;
    }
}

ROUTINE(beetle_shot_caught) {
    if ((obj8(g, 0x33u) & 0x80u) == 0u) {
        add_obj8(g, OBJ_INVULNERABLE, -1);
        if (obj8(g, OBJ_INVULNERABLE) != 0u) {
            beetle_shot_run(g);
            return;
        }
    }
    run_gravity_well_catch(g);
}

ROUTINE(beetle_shot_resume) {
    set_obj8(g, OBJ_STATE, 2u);
    beetle_shot_run(g);
}

ROUTINE(beetle_shot_stunned) {
    run_enemy_stun(g);
}

ROUTINE(beetle_shot_run) {
    switch (obj8(g, OBJ_PARAM)) {
    case 0u: beetle_toss_run(g); break;
    case 2u: beetle_gravity_ball_run(g); break;
    case 4u: beetle_black_hole_run(g); break;
    default: break;
    }
}

ROUTINE(beetle_shot_remove) {
    if (obj8(g, OBJ_STEP) != 0u) {
        spawn_explosion(g);
    }
    remove_enemy(g);
}

ROUTINE(beetle_toss_start) {
    set_obj16(g, OBJ_HITBOX, (uint16_t)BEETLE_TOSS_START_DATA);
    set_obj16(g, OBJ_Y_SPEED, 0x0600u);
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj8(g, OBJ_ACTIVE, obj8(g, OBJ_ACTIVE) | 0x40u);
    set_obj8(g, OBJ_DAMAGE, 6u);
    set_obj8(g, OBJ_Y_ACCEL, 0x10u);
    set_obj8(g, OBJ_STATE, 2u);
    player_held_by_boss(g);
}

ROUTINE(beetle_gravity_ball_start) {
    set_obj16(g, OBJ_HITBOX, (uint16_t)BEETLE_GRAVITY_BALL_START_DATA);
    set_obj8(g, OBJ_DAMAGE, 2u);
    set_obj8(g, OBJ_HEALTH, 2u);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, 0x35u, 0u);
    set_obj8(g, 0x37u, 0u);
    g->a = (high_byte((uint16_t)BEETLE_GRAVITY_BALL_START_DATA) << 8) | 0u;
    set_anim(g);
}

ROUTINE(beetle_black_hole_start) {
    set_obj16(g, OBJ_HITBOX, (uint16_t)BEETLE_BLACK_HOLE_START_DATA);
    set_obj8(g, OBJ_ACTIVE, obj8(g, OBJ_ACTIVE) | 0x40u);
    set_obj8(g, OBJ_DAMAGE, 8u);
    set_obj8(g, OBJ_HEALTH, 8u);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    g->a = (high_byte((uint16_t)BEETLE_BLACK_HOLE_START_DATA) << 8) | 3u;
    set_anim(g);
}

ROUTINE(beetle_toss_run) {
    move_brake_both(g);
    set_ram16(g, WRAM_PLAYER_X, obj16(g, OBJ_X));
    set_ram16(g, WRAM_PLAYER_Y, obj16(g, OBJ_Y));
    collide_terrain(g);
    uint8_t index = 0u;
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 8u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        player_release_grab(g);
        set_obj8(g, OBJ_STATE, 4u);
        set_obj8(g, OBJ_HEALTH, 1u);
        set_obj8(g, OBJ_VISIBLE, 0x81u);
        damage_player(g);
        set_obj8(g, OBJ_VISIBLE, 0u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(beetle_gravity_ball_run) {
    uint16_t second = g->y;
    move_object(g);
    uint8_t index = 0u;
    if (obj8(g, 0x35u) == 5u) {
        index = second;
    } else if (obj8(g, 0x36u) == 0u) {
        collide_terrain(g);
        uint16_t second_2 = g->y;
        if (obj8(g, OBJ_TERRAIN_TOUCH) == 0u) {
            index = (uint8_t)g->y;
        } else {
            set_a8(g, obj8(g, OBJ_TERRAIN_TOUCH));
            beetle_gravity_ball_bounce(g);
            set_obj8(g, 0x36u, 4u);
            play_sound_centred(g, 0x70u);
            add_obj8(g, 0x35u, 1);
            if (obj8(g, 0x37u) == 2u) {
                index = second_2;
            } else {
                add_obj8(g, 0x37u, 1);
                set_obj8(g, OBJ_HITBOX, rom8(g, BEETLE_GRAVITY_BALL_RUN_DATA + (uint8_t)(obj8(g, 0x37u) << 1)));
                set_obj8(g, OBJ_HITBOX + 1u, rom8(g, BEETLE_GRAVITY_BALL_RUN_DATA_2 + (uint8_t)(obj8(g, 0x37u) << 1)));
                set_obj8(g, OBJ_DAMAGE, obj8(g, OBJ_DAMAGE) << 1);
                start_anim(g, obj8(g, 0x37u));
                index = (uint8_t)g->y;
            }
        }
    } else {
        add_obj8(g, 0x36u, -1);
        index = second;
    }
    draw_on_screen(g);
    g->y = index;
    step_anim(g);
    hurt_player_on_touch(g);
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        set_obj8(g, OBJ_STATE, 4u);
        set_obj8(g, OBJ_STEP, 0u);
    } else if (ram8(g, WRAM_SCENE_VARS + 1u) == 4u) {
        set_obj8(g, OBJ_STATE, ram8(g, WRAM_SCENE_VARS + 1u));
        set_obj8(g, OBJ_STEP, 1u);
    }
}

ROUTINE(beetle_black_hole_run) {
    if (ram8(g, WRAM_SCENE_VARS + 1u) != 4u) {
        switch (obj8(g, OBJ_SUB_STATE)) {
        case 0u: beetle_black_hole_fly(g); break;
        case 2u: beetle_black_hole_pull(g); break;
        default: break;
        }
        draw_on_screen(g);
        step_anim(g);
        return;
    }
    set_obj8(g, OBJ_STATE, ram8(g, WRAM_SCENE_VARS + 1u));
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
    play_sound_centred(g, 0x72u);
}

ROUTINE(beetle_black_hole_fly) {
    move_object_y(g);
    collide_terrain(g);
    if (obj8(g, OBJ_TERRAIN_TOUCH) != 0u) {
        set_obj8(g, OBJ_SUB_STATE, 2u);
        set_obj16(g, OBJ_HITBOX, (uint16_t)BEETLE_BLACK_HOLE_FLY_DATA);
        set_ram16(g, 0x1CD92u, obj16(g, OBJ_X));
        set_ram16(g, 0x1CD94u, obj16(g, OBJ_Y));
        beetle_black_hole_spawn_picture(g);
    }
}

ROUTINE(beetle_black_hole_pull) {
    lift_player_in_air(g);
    hurt_player_on_touch(g);
}

ROUTINE(beetle_gravity_ball_bounce) {
    uint16_t value = 0u;
    if (((uint8_t)g->a & 0x0Cu) != 0u) {
        if (obj16(g, OBJ_X_SPEED) == 0u) {
            if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
                set_obj16(g, OBJ_X_SPEED, 0xFD00u);
            } else {
                set_obj16(g, OBJ_X_SPEED, 0x0300u);
            }
        }
        set_obj16(g, OBJ_Y_SPEED, 0u - obj16(g, OBJ_Y_SPEED));
        value = obj16(g, OBJ_Y_SPEED);
    } else {
        if (obj16(g, OBJ_Y_SPEED) == 0u) {
            set_obj16(g, OBJ_Y_SPEED, 0x0300u);
        }
        set_obj16(g, OBJ_X_SPEED, 0u - obj16(g, OBJ_X_SPEED));
        value = obj16(g, OBJ_X_SPEED);
    }
    g->a = value;
}

ROUTINE(beetle_black_hole_spawn_picture) {
    uint16_t second = g->y;
    find_effect_slot(g);
    if (g->z) {
        set_near8(g, g->x, 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x23u);
        set_near8(g, g->x + OBJ_PARAM, 0u);
        set_near8(g, g->x + OBJ_X, obj8(g, OBJ_X));
        set_near8(g, g->x + OBJ_Y, obj8(g, OBJ_Y));
        set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
        set_obj16(g, 0x3Au, g->x);
    }
    g->y = (uint8_t)second;
}
