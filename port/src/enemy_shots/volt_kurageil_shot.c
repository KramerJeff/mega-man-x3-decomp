#include "helpers.h"

ROUTINE(update_volt_kurageil_shot) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: volt_kurageil_shot_start(g); break;
    case 2u: volt_kurageil_shot_run(g); break;
    case 4u: volt_kurageil_shot_remove(g); break;
    case 6u: volt_kurageil_shot_caught(g); break;
    case 8u: volt_kurageil_shot_resume(g); break;
    case 0x0Au: volt_kurageil_shot_stunned(g); break;
    default: break;
    }
}

ROUTINE(volt_kurageil_shot_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_STEP, 0u);
    set_obj8(g, OBJ_LAYER, 2u);
    set_obj8(g, OBJ_GROUP, obj8(g, OBJ_ATTR));
    switch (obj8(g, OBJ_PARAM)) {
    case 0u: volt_kurageil_homing_shot_start(g); break;
    case 2u: volt_kurageil_spiral_shot_start(g); break;
    case 4u: volt_kurageil_flying_hand_start(g); break;
    default: break;
    }
}

ROUTINE(volt_kurageil_homing_shot_start) {
    set_obj8(g, OBJ_DAMAGE, 4u);
    set_obj8(g, OBJ_HEALTH, 1u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    set_obj16(g, OBJ_X, obj16(g, OBJ_X) + rom16(g, VOLT_KURAGEIL_HOMING_SHOT_START_DATA_2 + (uint8_t)(obj8(g, 0x3Au) << 1)));
    set_obj16(g, OBJ_Y, obj16(g, OBJ_Y) + rom16(g, VOLT_KURAGEIL_HOMING_SHOT_START_DATA_3 + (uint8_t)(obj8(g, 0x3Au) << 1)));
    set_obj16(g, OBJ_HITBOX, (uint16_t)VOLT_KURAGEIL_HOMING_SHOT_START_DATA);
    volt_kurageil_homing_shot_set_speed(g);
    volt_kurageil_homing_shot_set_picture(g);
    set_obj8(g, 0x35u, 0x70u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
}

ROUTINE(volt_kurageil_spiral_shot_start) {
    set_obj8(g, OBJ_DAMAGE, 8u);
    set_obj8(g, 0x35u, 0x30u);
    set_obj8(g, OBJ_SUB_STATE, 2u);
    set_obj8(g, OBJ_INVULNERABLE, 1u);
    start_anim(g, 6u);
    set_obj16(g, 0x36u, obj16(g, OBJ_X));
    set_obj16(g, OBJ_HITBOX, (uint16_t)VOLT_KURAGEIL_SPIRAL_SHOT_START_DATA);
}

ROUTINE(volt_kurageil_flying_hand_start) {
    start_anim(g, 1u);
    set_obj8(g, OBJ_WEAKNESS, 0x0Du);
    set_obj8(g, OBJ_DAMAGE, 6u);
    set_obj8(g, OBJ_HEALTH, 6u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    set_obj8(g, OBJ_ACTIVE, obj8(g, OBJ_ACTIVE) | 0x40u);
    direction_to_player(g);
    set_obj16(g, OBJ_X_SPEED, rom16(g, DIRECTION_X_SPEEDS + (uint8_t)((uint8_t)g->a << 2)) << 1);
    set_obj16(g, OBJ_Y_SPEED, rom16(g, DIRECTION_Y_SPEEDS + (uint8_t)((uint8_t)g->a << 2)) << 1);
    set_obj16(g, 0x36u, 0u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)VOLT_KURAGEIL_FLYING_HAND_START_DATA);
    set_obj8(g, OBJ_SUB_STATE, 4u);
}

ROUTINE(volt_kurageil_shot_caught) {
    if ((obj8(g, 0x33u) & 0x80u) == 0u) {
        add_obj8(g, OBJ_INVULNERABLE, -1);
        if (obj8(g, OBJ_INVULNERABLE) != 0u) {
            volt_kurageil_shot_run(g);
            return;
        }
    }
    check_far_off_screen(g);
    if (!g->c) {
        set_obj8(g, OBJ_VISIBLE, 1u);
    }
    run_gravity_well_catch(g);
}

ROUTINE(volt_kurageil_shot_resume) {
    set_obj8(g, OBJ_STATE, 2u);
    volt_kurageil_shot_run(g);
}

ROUTINE(volt_kurageil_shot_stunned) {
    run_enemy_stun(g);
}

ROUTINE(volt_kurageil_shot_run) {
    uint16_t second = g->y;
    if (near8(g, obj16(g, 0x3Eu)) != 0u && near8(g, obj16(g, 0x3Eu) + OBJ_STATE) != 4u) {
        draw_on_screen(g);
        g->y = (uint8_t)second;
        switch (obj8(g, OBJ_SUB_STATE)) {
        case 0u: volt_kurageil_homing_shot_fly(g); break;
        case 2u: volt_kurageil_spiral_shot_run(g); break;
        case 4u: volt_kurageil_flying_hand_run(g); break;
        default: break;
        }
        return;
    }
    set_obj8(g, OBJ_STATE, 4u);
    set_obj8(g, OBJ_SUB_STATE, 4u);
    g->y = (uint8_t)g->y;
}

ROUTINE(volt_kurageil_shot_remove) {
    if (obj8(g, OBJ_SUB_STATE) == 0u) {
        spawn_explosion(g);
    }
    remove_enemy(g);
}

ROUTINE(volt_kurageil_homing_shot_fly) {
    collide_terrain(g);
    uint16_t second = g->y;
    uint8_t index_3 = 0u;
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 0x7Fu) != 0u) {
        index_3 = (uint8_t)g->y;
    } else {
        move_object(g);
        uint8_t index_2 = 0u;
        if (obj8(g, 0x35u) == 0u) {
            index_2 = second;
        } else {
            uint8_t index = 0u;
            if ((ram8(g, WRAM_TASK_FRAMES) & 3u) != 0u) {
                index = second;
            } else {
                direction_to_player(g);
                if ((uint8_t)g->a == obj8(g, 0x34u)) {
                    index = (uint8_t)g->y;
                } else {
                    set_ram8(g, 0u, (uint8_t)g->a);
                    set_ram8(g, 2u, obj8(g, 0x34u));
                    turn_toward_direction(g);
                    set_obj8(g, 0x34u, (uint8_t)g->a);
                    set_obj16(g, OBJ_X_SPEED, rom16(g, DIRECTION_X_SPEEDS + (uint8_t)((uint8_t)g->a << 2)));
                    set_obj16(g, OBJ_Y_SPEED, rom16(g, DIRECTION_Y_SPEEDS + (uint8_t)((uint8_t)g->a << 2)));
                    g->a = (rom8(g, DIRECTION_Y_SPEEDS + 1u + (uint8_t)((uint8_t)g->a << 2)) << 8) | rom8(g, VOLT_KURAGEIL_HOMING_SHOT_FLY_DATA + ((obj8(g, 0x34u) & 0x1Eu) >> 1));
                    set_anim(g);
                    index = (uint8_t)g->y;
                }
            }
            add_obj8(g, 0x35u, -1);
            index_2 = index;
        }
        g->y = index_2;
        take_shot_hits(g);
        if (!g->z) {
            index_3 = (uint8_t)g->y;
        } else {
            hurt_player_on_touch(g);
            if (g->z) {
                return;
            }
            index_3 = (uint8_t)g->y;
        }
    }
    set_obj8(g, OBJ_STATE, 4u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    g->y = index_3;
}

ROUTINE(volt_kurageil_spiral_shot_run) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: volt_kurageil_spiral_shot_wait(g); break;
    case 2u: volt_kurageil_spiral_shot_fly(g); break;
    default: break;
    }
}

ROUTINE(volt_kurageil_spiral_shot_wait) {
    add_obj8(g, 0x35u, -1);
    if (obj8(g, 0x35u) == 0u) {
        volt_kurageil_spiral_shot_set_turn_speed(g);
        set_obj8(g, 0x35u, 0x20u);
        set_obj8(g, 0x39u, 1u);
        set_obj8(g, 0x3Bu, 1u);
        set_obj8(g, 0x3Au, ram8(g, 0x1CD91u));
        set_obj8(g, OBJ_STEP, 2u);
    }
}

ROUTINE(volt_kurageil_spiral_shot_fly) {
    volt_kurageil_spiral_shot_check_far(g);
    if (!g->z) {
        set_obj8(g, OBJ_STATE, 4u);
        set_obj8(g, OBJ_SUB_STATE, 4u);
        return;
    }
    volt_kurageil_spiral_shot_drift(g);
    move_object(g);
    add_obj8(g, 0x39u, -1);
    if (obj8(g, 0x39u) == 0u) {
        set_obj8(g, 0x34u, (obj8(g, 0x34u) + 1u) & 0x1Fu);
        volt_kurageil_spiral_shot_set_turn_speed(g);
        add_obj8(g, 0x35u, -1);
        if (obj8(g, 0x35u) == 0u) {
            set_obj8(g, 0x35u, 0x20u);
            if (obj8(g, 0x3Bu) != 0x7Fu) {
                add_obj8(g, 0x3Bu, 2);
            }
        }
        set_obj8(g, 0x39u, obj8(g, 0x3Bu));
    }
    hurt_player_on_touch(g);
}

ROUTINE(volt_kurageil_flying_hand_run) {
    move_object(g);
    switch (obj8(g, OBJ_STEP)) {
    case 0u: volt_kurageil_flying_hand_fly_out(g); break;
    case 2u: volt_kurageil_flying_hand_fly_back(g); break;
    case 4u: volt_kurageil_flying_hand_reattach(g); break;
    default: break;
    }
    hurt_player_on_touch(g);
    take_shot_hits(g);
    uint8_t index = 0u;
    if (obj8(g, OBJ_STEP) == 4u) {
        index = (uint8_t)g->y;
    } else {
        step_anim(g);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(volt_kurageil_flying_hand_fly_out) {
    collide_terrain(g);
    if (obj8(g, OBJ_TERRAIN_TOUCH) != 0u) {
        set_obj8(g, OBJ_STEP, 2u);
        set_obj16(g, OBJ_X_SPEED, 0u - obj16(g, OBJ_X_SPEED));
        set_obj16(g, OBJ_Y_SPEED, 0u - obj16(g, OBJ_Y_SPEED));
    }
    add_obj16(g, 0x36u, 1);
}

ROUTINE(volt_kurageil_flying_hand_fly_back) {
    add_obj16(g, 0x36u, -1);
    uint8_t index = 0u;
    if (obj16(g, 0x36u) != 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, OBJ_STEP, 4u);
        start_anim(g, 1u);
        set_obj8(g, 0x35u, 0x28u);
        uint16_t value = 0u;
        if ((obj8(g, OBJ_ATTR) & 0x40u) != 0u) {
            value = 0x00C0u;
        } else {
            value = 0xFF40u;
        }
        set_obj16(g, OBJ_X_SPEED, value);
        set_obj16(g, OBJ_Y_SPEED, 0xFFC0u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(volt_kurageil_flying_hand_reattach) {
    add_obj8(g, 0x35u, -1);
    if (obj8(g, 0x35u) == 0u) {
        set_obj8(g, OBJ_STATE, 4u);
        set_obj8(g, OBJ_SUB_STATE, 4u);
        set_obj8(g, OBJ_STEP, 0u);
        set_ram8(g, 0x1CD96u, 1u);
    }
}

ROUTINE(volt_kurageil_homing_shot_set_speed) {
    set_obj8(g, 0x34u, rom8(g, VOLT_KURAGEIL_HOMING_SHOT_SET_SPEED_DATA + obj8(g, 0x3Au)));
    set_obj16(g, OBJ_X_SPEED, rom16(g, DIRECTION_X_SPEEDS + (uint8_t)(rom8(g, VOLT_KURAGEIL_HOMING_SHOT_SET_SPEED_DATA + obj8(g, 0x3Au)) << 2)));
    set_obj16(g, OBJ_Y_SPEED, rom16(g, DIRECTION_Y_SPEEDS + (uint8_t)(rom8(g, VOLT_KURAGEIL_HOMING_SHOT_SET_SPEED_DATA + obj8(g, 0x3Au)) << 2)));
    g->a = rom16(g, DIRECTION_Y_SPEEDS + (uint8_t)(rom8(g, VOLT_KURAGEIL_HOMING_SHOT_SET_SPEED_DATA + obj8(g, 0x3Au)) << 2));
}

ROUTINE(volt_kurageil_spiral_shot_set_turn_speed) {
    bool flag = false;
    if ((rom16(g, DIRECTION_X_SPEEDS + (uint8_t)(obj8(g, 0x34u) << 2)) & 0x8000u) == 0u) {
        flag = false;
    } else {
        flag = true;
    }
    set_obj16(g, OBJ_X_SPEED, (rom16(g, DIRECTION_X_SPEEDS + (uint8_t)(obj8(g, 0x34u) << 2)) >> 1) | ((flag ? 1u : 0u) << 15));
    bool flag_2 = false;
    if ((rom16(g, DIRECTION_Y_SPEEDS + (uint8_t)(obj8(g, 0x34u) << 2)) & 0x8000u) == 0u) {
        flag_2 = false;
    } else {
        flag_2 = true;
    }
    set_obj16(g, OBJ_Y_SPEED, (rom16(g, DIRECTION_Y_SPEEDS + (uint8_t)(obj8(g, 0x34u) << 2)) >> 1) | ((flag_2 ? 1u : 0u) << 15));
}

ROUTINE(volt_kurageil_homing_shot_set_picture) {
    start_anim(g, rom8(g, VOLT_KURAGEIL_HOMING_SHOT_SET_PICTURE_DATA + obj8(g, 0x3Au)));
}

ROUTINE(volt_kurageil_spiral_shot_check_far) {
    uint16_t value = 0u;
    if (((uint16_t)(obj16(g, OBJ_X) - obj16(g, 0x36u)) & 0x8000u) == 0u) {
        value = obj16(g, OBJ_X) - obj16(g, 0x36u);
    } else {
        value = 0u - (obj16(g, OBJ_X) - obj16(g, 0x36u));
    }
    if ((int16_t)(value - 0x0180u) >= 0) {
        g->z = false;
        return;
    }
    g->z = true;
}

ROUTINE(volt_kurageil_spiral_shot_drift) {
    set_obj16(g, OBJ_X_SPEED, rom16(g, DIRECTION_X_SPEEDS + (uint8_t)(obj8(g, 0x3Au) << 2)));
    set_obj16(g, OBJ_Y_SPEED, rom16(g, DIRECTION_Y_SPEEDS + (uint8_t)(obj8(g, 0x3Au) << 2)));
    move_object(g);
    bool flag = false;
    if ((rom16(g, DIRECTION_X_SPEEDS + (uint8_t)(obj8(g, 0x34u) << 2)) & 0x8000u) == 0u) {
        flag = false;
    } else {
        flag = true;
    }
    set_obj16(g, OBJ_X_SPEED, (rom16(g, DIRECTION_X_SPEEDS + (uint8_t)(obj8(g, 0x34u) << 2)) >> 1) | ((flag ? 1u : 0u) << 15));
    bool flag_2 = false;
    if ((rom16(g, DIRECTION_Y_SPEEDS + (uint8_t)(obj8(g, 0x34u) << 2)) & 0x8000u) == 0u) {
        flag_2 = false;
    } else {
        flag_2 = true;
    }
    set_obj16(g, OBJ_Y_SPEED, (rom16(g, DIRECTION_Y_SPEEDS + (uint8_t)(obj8(g, 0x34u) << 2)) >> 1) | ((flag_2 ? 1u : 0u) << 15));
    g->y = (uint8_t)(obj8(g, 0x34u) << 2);
}
