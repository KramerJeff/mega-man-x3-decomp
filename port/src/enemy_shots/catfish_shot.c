#include "helpers.h"

ROUTINE(update_catfish_shot) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: catfish_shot_start(g); break;
    case 2u: catfish_shot_run(g); break;
    case 4u: catfish_shot_remove(g); break;
    case 6u: catfish_shot_caught(g); break;
    case 8u: catfish_shot_resume(g); break;
    case 0x0Au: catfish_shot_stunned(g); break;
    default: break;
    }
}

ROUTINE(catfish_shot_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
    switch (obj8(g, OBJ_PARAM)) {
    case 0u: catfish_running_spark_start(g); break;
    case 2u: catfish_first_net_ball_start(g); break;
    case 4u: catfish_second_net_ball_start(g); break;
    case 6u: catfish_shock_start(g); break;
    case 8u: catfish_thrown_spark_start(g); break;
    case 0x0Au: catfish_guard_start(g); break;
    default: break;
    }
}

ROUTINE(catfish_running_spark_start) {
    g->x = 0u;
    g->y = 0u;
    catfish_init_flying_shot(g);
    start_anim(g, 0u);
}

ROUTINE(catfish_first_net_ball_start) {
    g->x = 2u;
    g->y = 4u;
    catfish_init_flying_shot(g);
    set_obj8(g, OBJ_ACTIVE, obj8(g, OBJ_ACTIVE) | 0x40u);
    start_anim(g, 1u);
}

ROUTINE(catfish_second_net_ball_start) {
    g->x = 4u;
    g->y = 8u;
    catfish_init_flying_shot(g);
    set_obj8(g, OBJ_ACTIVE, obj8(g, OBJ_ACTIVE) | 0x40u);
    start_anim(g, 3u);
}

ROUTINE(catfish_init_flying_shot) {
    uint8_t index = 0u;
    uint8_t value = 0u;
    if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
        value = 0xFDu;
        index = (uint8_t)g->y;
    } else {
        value = 3u;
        index = (uint8_t)g->y + 2u;
    }
    set_obj8(g, OBJ_X_SPEED + 1u, value);
    set_obj8(g, OBJ_X_SPEED, 0u);
    set_obj8(g, OBJ_Y_SPEED + 1u, 0u);
    set_obj8(g, OBJ_Y_SPEED, 0u);
    set_obj8(g, 0x3Bu, 0u);
    if (obj8(g, 0x3Au) != 0u) {
        if ((obj8(g, 0x3Au) & 1u) == 0u) {
            set_obj8(g, OBJ_Y_SPEED + 1u, 0xFFu);
        } else {
            set_obj8(g, OBJ_Y_SPEED + 1u, 1u);
        }
    }
    set_obj16(g, OBJ_X, obj16(g, OBJ_X) + rom16(g, CATFISH_INIT_FLYING_SHOT_DATA_2 + index));
    set_obj16(g, OBJ_Y, obj16(g, OBJ_Y) + rom16(g, CATFISH_INIT_FLYING_SHOT_DATA_3 + g->x));
    set_obj16(g, OBJ_HITBOX, (uint16_t)CATFISH_INIT_FLYING_SHOT_DATA);
    set_obj8(g, OBJ_DAMAGE, 2u);
    set_obj8(g, OBJ_HEALTH, 2u);
    set_obj8(g, OBJ_STEP, 2u);
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj8(g, 0x38u, 0x28u);
    g->a = (high_byte((uint16_t)CATFISH_INIT_FLYING_SHOT_DATA) << 8) | 0x28u;
}

ROUTINE(catfish_shock_start) {
    uint8_t index = 0u;
    if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
        index = obj8(g, 0x3Au) << 2;
    } else {
        index = (obj8(g, 0x3Au) << 2) + 2u;
    }
    set_obj16(g, OBJ_X, obj16(g, OBJ_X) + rom16(g, CATFISH_SHOCK_START_DATA_2 + index));
    add_obj16(g, OBJ_Y, -16);
    set_obj16(g, OBJ_HITBOX, (uint16_t)CATFISH_SHOCK_START_DATA);
    set_obj8(g, OBJ_DAMAGE, 6u);
    set_obj8(g, OBJ_HEALTH, 6u);
    set_obj8(g, OBJ_LAYER, 6u);
    g->a = (high_byte((uint16_t)CATFISH_SHOCK_START_DATA) << 8) | 4u;
    set_anim(g);
}

ROUTINE(catfish_thrown_spark_start) {
    random(g);
    add_obj16(g, OBJ_Y, -24);
    set_obj16(g, OBJ_HITBOX, (uint16_t)CATFISH_INIT_FLYING_SHOT_DATA);
    set_obj8(g, OBJ_X_SPEED + 1u, rom8(g, CATFISH_THROWN_SPARK_START_DATA + (uint8_t)(((uint8_t)g->a & 7u) << 1)));
    set_obj8(g, OBJ_Y_SPEED + 1u, rom8(g, CATFISH_THROWN_SPARK_START_DATA_2 + (uint8_t)(((uint8_t)g->a & 7u) << 1)));
    random(g);
    set_obj8(g, OBJ_X_SPEED, (uint8_t)g->a);
    random(g);
    set_obj8(g, OBJ_Y_SPEED, (uint8_t)g->a);
    set_obj8(g, OBJ_Y_ACCEL, 0x40u);
    set_obj8(g, OBJ_DAMAGE, 2u);
    set_obj8(g, OBJ_HEALTH, 2u);
    set_obj8(g, OBJ_LAYER, 6u);
    start_anim(g, 0x0Bu);
}

ROUTINE(catfish_guard_start) {
    set_obj8(g, OBJ_ACTIVE, obj8(g, OBJ_ACTIVE) | 0x40u);
    set_obj8(g, OBJ_DAMAGE, 4u);
    set_obj8(g, OBJ_HEALTH, 0x20u);
    set_obj8(g, OBJ_HITBOX, 1u);
    set_obj8(g, OBJ_HITBOX + 1u, 0xF0u);
    set_obj8(g, OBJ_LAYER, 6u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    start_anim(g, 8u);
}

ROUTINE(catfish_shot_caught) {
    if ((obj8(g, 0x33u) & 0x80u) == 0u) {
        add_obj8(g, OBJ_INVULNERABLE, -1);
        if (obj8(g, OBJ_INVULNERABLE) != 0u) {
            catfish_shot_run(g);
            return;
        }
    }
    run_gravity_well_catch(g);
}

ROUTINE(catfish_shot_resume) {
    set_obj8(g, OBJ_STATE, 2u);
    catfish_shot_run(g);
}

ROUTINE(catfish_shot_stunned) {
    run_enemy_stun_undrawn(g);
    catfish_shot_run(g);
}

ROUTINE(catfish_shot_run) {
    if (ram8(g, WRAM_SCENE_VARS + 1u) != 4u) {
        if (ram8(g, WRAM_SCENE_VARS + 2u) != 0x0Au || obj8(g, OBJ_PARAM) == 0u) {
            switch (obj8(g, OBJ_PARAM)) {
            case 0u: catfish_running_spark_run(g); break;
            case 2u: catfish_first_net_ball_run(g); break;
            case 4u: catfish_second_net_ball_run(g); break;
            case 6u: catfish_shock_run(g); break;
            case 8u: catfish_thrown_spark_run(g); break;
            case 0x0Au: catfish_guard_run(g); break;
            default: break;
            }
            draw_on_screen(g);
            hurt_player_on_touch(g);
            step_anim(g);
            return;
        }
        if (obj8(g, OBJ_PARAM) == 2u) {
            spawn_explosion(g);
        }
    }
    set_obj8(g, OBJ_STATE, 4u);
}

ROUTINE(catfish_running_spark_run) {
    uint8_t index = 0u;
    if (obj8(g, 0x3Bu) != 0u) {
        move_object_y(g);
        collide_terrain(g);
        if ((obj8(g, OBJ_TERRAIN_TOUCH) & 8u) == 0u) {
            index = (uint8_t)g->y;
        } else {
            set_obj8(g, OBJ_STATE, 4u);
            index = (uint8_t)g->y;
        }
    } else {
        move_object_x(g);
        collide_terrain(g);
        if ((obj8(g, OBJ_TERRAIN_TOUCH) & 3u) == 0u) {
            index = (uint8_t)g->y;
        } else {
            set_obj8(g, 0x3Bu, 1u);
            set_obj8(g, OBJ_Y_SPEED + 1u, 3u);
            set_obj8(g, OBJ_Y_SPEED, 0u);
            index = (uint8_t)g->y;
        }
    }
    g->y = index;
}

ROUTINE(catfish_first_net_ball_run) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: catfish_net_ball_fly(g); break;
    case 2u: catfish_first_net_ball_wait_for_pull(g); break;
    case 4u: catfish_first_net_ball_return(g); break;
    default: break;
    }
}

ROUTINE(catfish_net_ball_fly) {
    move_object(g);
    collide_terrain(g);
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 7u) == 0u) {
        if (obj8(g, 0x38u) != 0u) {
            add_obj8(g, 0x38u, -1);
            if (obj8(g, 0x38u) == 0u) {
                set_obj8(g, OBJ_Y_SPEED + 1u, 0u);
            }
        }
        return;
    }
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 3u) == 0u) {
        set_obj8(g, OBJ_Y_SPEED + 1u, 0u);
        return;
    }
    set_near8(g, obj16(g, 0x3Eu) + 0x3Cu, near8(g, obj16(g, 0x3Eu) + 0x3Cu) | 1u);
    set_obj8(g, OBJ_SUB_STATE, 2u);
    g->y = (uint8_t)g->y;
}

ROUTINE(catfish_first_net_ball_wait_for_pull) {
    uint8_t index = 0u;
    if (ram8(g, WRAM_SCENE_VARS + 3u) != 0x0Au) {
        index = (uint8_t)g->y;
    } else {
        set_obj16(g, OBJ_X_SPEED, 0u - obj16(g, OBJ_X_SPEED));
        set_obj8(g, 0x38u, 0x0Au);
        set_obj8(g, OBJ_SUB_STATE, 4u);
        g->a = (high_byte(obj16(g, OBJ_X_SPEED)) << 8) | 2u;
        set_anim(g);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(catfish_first_net_ball_return) {
    if (obj8(g, 0x38u) != 0u) {
        add_obj8(g, 0x38u, -1);
        return;
    }
    move_object_x(g);
    uint16_t value = obj16(g, 0x3Eu);
    g->x = value;
    close_in_on_object(g);
    if (!g->c) {
        set_near8(g, value + 0x3Cu, near8(g, value + 0x3Cu) | 4u);
        set_obj8(g, OBJ_STATE, 4u);
    }
    g->y = (uint8_t)g->y;
}

ROUTINE(catfish_second_net_ball_run) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: catfish_net_ball_fly(g); break;
    case 2u: catfish_second_net_ball_join(g); break;
    default: break;
    }
}

ROUTINE(catfish_second_net_ball_join) {
    set_near8(g, obj16(g, 0x3Eu) + 0x3Cu, near8(g, obj16(g, 0x3Eu) + 0x3Cu) | 2u);
    set_obj8(g, OBJ_STATE, 4u);
}

ROUTINE(catfish_shock_run) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: catfish_shock_wait(g); break;
    case 2u: catfish_shock_rise(g); break;
    default: break;
    }
}

ROUTINE(catfish_shock_wait) {
    if ((near8(g, obj16(g, 0x3Eu) + OBJ_FRAME_FLAGS) & 0x40u) != 0u) {
        set_obj8(g, OBJ_SUB_STATE, 2u);
        set_obj8(g, OBJ_Y_SPEED + 1u, 3u);
        set_obj8(g, OBJ_Y_SPEED, 0u);
        start_anim(g, 5u);
    }
}

ROUTINE(catfish_shock_rise) {
    move_object_y(g);
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        set_obj8(g, OBJ_STATE, 4u);
    }
}

ROUTINE(catfish_guard_run) {
    uint16_t value = 0u;
    if ((obj8(g, 0x3Au) & 1u) == 0u) {
        value = 0xFFD8u;
    } else {
        value = 0x0028u;
    }
    set_obj16(g, OBJ_X, value + near16(g, obj16(g, 0x3Eu) + OBJ_X));
    uint16_t y = near16(g, obj16(g, 0x3Eu) + OBJ_Y);
    set_obj16(g, OBJ_Y, y);
    set_obj8(g, OBJ_ATTR, 0x2Bu);
    uint8_t index_2 = 0u;
    if (ram8(g, WRAM_SCENE_VARS + 2u) == 0u) {
        index_2 = (uint8_t)g->y;
    } else {
        uint8_t index = 0u;
        if (obj8(g, OBJ_SUB_STATE) != 0u) {
            index = (uint8_t)g->y;
        } else if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
            index = (uint8_t)g->y;
        } else {
            add_obj8(g, OBJ_SUB_STATE, 1);
            g->a = (high_byte(y) << 8) | 9u;
            set_anim(g);
            index = (uint8_t)g->y;
        }
        g->y = index;
        take_shot_hits(g);
        if (!g->n) {
            return;
        }
        index_2 = (uint8_t)g->y;
    }
    set_obj8(g, OBJ_STATE, 4u);
    g->y = index_2;
}

ROUTINE(catfish_thrown_spark_run) {
    if (ram8(g, WRAM_SCENE_VARS + 1u) == 4u) {
        set_obj8(g, OBJ_STATE, ram8(g, WRAM_SCENE_VARS + 1u));
        return;
    }
    move_brake_both(g);
    hurt_player_on_touch(g);
    draw_on_screen(g);
    step_anim(g);
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        set_obj8(g, OBJ_STATE, 4u);
    }
}

ROUTINE(catfish_shot_remove) {
    remove_enemy(g);
}

ROUTINE(close_in_on_object) {
    uint8_t value_7 = obj8(g, OBJ_Y) - near8(g, g->x + OBJ_Y);
    uint16_t value_5 = (high_byte(g->a) << 8) | value_7;
    uint8_t value = 0u;
    if (obj8(g, OBJ_Y) >= near8(g, g->x + OBJ_Y)) {
        value = value_7;
    } else {
        uint8_t value_6 = 0u - value_7;
        value = value_6;
    }
    if (value >= 4u) {
        if ((value_7 & 0x80u) == 0u) {
            add_obj8(g, OBJ_Y, -1);
        } else {
            add_obj8(g, OBJ_Y, 1);
        }
    }
    uint8_t value_4 = obj8(g, OBJ_X) - near8(g, g->x + OBJ_X);
    uint8_t value_2 = 0u;
    if (obj8(g, OBJ_X) >= near8(g, g->x + OBJ_X)) {
        value_2 = value_4;
    } else {
        uint8_t value_3 = 0u - value_4;
        value_2 = value_3;
    }
    g->y = value_5;
    g->c = value_2 >= 8u;
}
