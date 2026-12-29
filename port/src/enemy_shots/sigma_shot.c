#include "enemy_shots/common.h"

ROUTINE(update_sigma_shot) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: sigma_shot_start(g); break;
    case 2u: sigma_shot_run(g); break;
    case 4u: sigma_shot_remove(g); break;
    case 6u: sigma_shot_caught(g); break;
    case 8u: sigma_shot_resume(g); break;
    case 0x0Au: sigma_shot_stunned(g); break;
    default: break;
    }
}

ROUTINE(sigma_shot_caught) {
    if ((obj8(g, 0x33u) & 0x80u) == 0u) {
        add_obj8(g, OBJ_INVULNERABLE, -1);
        if (obj8(g, OBJ_INVULNERABLE) != 0u) {
            sigma_shot_run(g);
            return;
        }
    }
    run_gravity_well_catch(g);
}

ROUTINE(sigma_shot_resume) {
    set_obj8(g, OBJ_STATE, 2u);
    sigma_shot_run(g);
}

ROUTINE(sigma_shot_stunned) {
    run_enemy_stun(g);
    if (obj8(g, OBJ_STATE) != 4u) {
        return;
    }
    spawn_explosion(g);
}

ROUTINE(sigma_shot_start) {
    switch (obj8(g, OBJ_PARAM)) {
    case 0u: sigma_shield_start(g); break;
    case 2u: sigma_fireball_start(g); break;
    case 4u: sigma_leap_shot_start(g); break;
    case 6u: kaiser_sigma_drifting_shot_start(g); break;
    case 8u: kaiser_sigma_missile_start(g); break;
    default: break;
    }
}

ROUTINE(sigma_shield_start) {
    set_obj8(g, OBJ_ACTIVE, obj8(g, OBJ_ACTIVE) | 0x40u);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_HITBOX, 0xDFu);
    set_obj8(g, OBJ_HITBOX + 1u, 0xF0u);
    set_obj8(g, OBJ_DAMAGE, 8u);
    set_obj8(g, OBJ_HEALTH, 8u);
    set_obj8(g, OBJ_WEAKNESS, 0x0Du);
    set_obj8(g, 0x36u, 0u);
    set_obj8(g, 0x3Du, 0u);
    set_obj8(g, 0x34u, 0u);
    start_anim(g, 0x0Fu);
}

ROUTINE(sigma_fireball_start) {
    uint16_t value = 0u;
    if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
        value = 0xFFDCu;
    } else {
        value = 0x0024u;
    }
    set_obj16(g, OBJ_X, value + obj16(g, OBJ_X));
    set_obj16(g, OBJ_Y, obj16(g, OBJ_Y) - 8u);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_DAMAGE, 8u);
    set_obj8(g, OBJ_HEALTH, 8u);
    set_obj8(g, OBJ_WEAKNESS, 2u);
    set_obj8(g, OBJ_HITBOX, 0xE3u);
    set_obj8(g, OBJ_HITBOX + 1u, 0xF0u);
    g->a = (high_byte(obj16(g, OBJ_Y)) << 8) | 0x0Au;
    set_anim(g);
}

ROUTINE(sigma_leap_shot_start) {
    set_obj8(g, 0x3Cu, near8(g, obj16(g, 0x38u) + 0x3Cu));
    uint8_t value_2 = (obj8(g, 0x3Cu) - 1u) << 1;
    uint8_t index = 0u;
    if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
        index = value_2;
    } else {
        index = value_2 + 6u;
    }
    set_obj16(g, OBJ_X, rom16(g, SIGMA_LEAP_SHOT_START_DATA_3 + index) + obj16(g, OBJ_X));
    set_obj16(g, OBJ_Y, rom16(g, SIGMA_LEAP_SHOT_START_DATA_4 + index) + obj16(g, OBJ_Y));
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj8(g, OBJ_DAMAGE, 1u);
    set_obj8(g, OBJ_HEALTH, 1u);
    set_obj8(g, OBJ_WEAKNESS, 2u);
    uint8_t value = 0u;
    if (obj8(g, 0x3Cu) != 1u) {
        set_obj8(g, OBJ_HITBOX, 1u);
        set_obj8(g, OBJ_HITBOX + 1u, 0xF1u);
        if (obj8(g, 0x3Cu) == 3u) {
            set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) ^ 0x40u);
        }
        value = 0x0Cu;
    } else {
        set_obj8(g, OBJ_HITBOX, 0xF7u);
        set_obj8(g, OBJ_HITBOX + 1u, 0xF0u);
        value = 0x0Bu;
    }
    g->a = (high_byte(obj16(g, OBJ_Y)) << 8) | value;
    set_anim(g);
}

ROUTINE(kaiser_sigma_drifting_shot_start) {
    set_obj8(g, OBJ_X, rom8(g, KAISER_SIGMA_DRIFTING_SHOT_START_DATA_2 + (uint8_t)(obj8(g, 0x37u) << 1)) + obj8(g, OBJ_X));
    set_obj8(g, OBJ_Y, rom8(g, KAISER_SIGMA_DRIFTING_SHOT_START_DATA_3 + (uint8_t)(obj8(g, 0x37u) << 1)) + obj8(g, OBJ_Y));
    set_obj16(g, OBJ_HITBOX, (uint16_t)KAISER_SIGMA_DRIFTING_SHOT_START_DATA);
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    uint8_t value = 0u;
    if ((obj8(g, 0x37u) & 2u) == 0u) {
        value = 0xFEu;
    } else {
        value = 2u;
    }
    set_obj8(g, OBJ_X_SPEED + 1u, value);
    set_obj8(g, 0x3Du, 1u);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_WEAKNESS, 2u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    set_obj8(g, OBJ_DAMAGE, 8u);
    set_obj8(g, OBJ_HEALTH, 1u);
    g->a = (high_byte((uint16_t)KAISER_SIGMA_DRIFTING_SHOT_START_DATA) << 8) | 0x11u;
    set_anim(g);
}

ROUTINE(kaiser_sigma_missile_start) {
    set_obj8(g, OBJ_X, rom8(g, KAISER_SIGMA_MISSILE_START_DATA + (uint8_t)(obj8(g, 0x37u) << 1)) + obj8(g, OBJ_X));
    set_obj8(g, OBJ_Y, rom8(g, KAISER_SIGMA_MISSILE_START_DATA_2 + (uint8_t)(obj8(g, 0x37u) << 1)) + obj8(g, OBJ_Y));
    set_obj8(g, 0x3Au, rom8(g, KAISER_SIGMA_MISSILE_START_DATA_3 + obj8(g, 0x37u)));
    set_obj16(g, OBJ_X_SPEED, rom16(g, DIRECTION_X_SPEEDS + (uint8_t)(rom8(g, KAISER_SIGMA_MISSILE_START_DATA_3 + obj8(g, 0x37u)) << 2)));
    set_obj16(g, OBJ_Y_SPEED, rom16(g, DIRECTION_Y_SPEEDS + (uint8_t)(rom8(g, KAISER_SIGMA_MISSILE_START_DATA_3 + obj8(g, 0x37u)) << 2)));
    set_obj16(g, OBJ_HITBOX, (uint16_t)KAISER_SIGMA_DRIFTING_SHOT_START_DATA);
    set_obj8(g, 0x36u, 0x3Cu);
    set_obj8(g, 0x3Du, 2u);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_WEAKNESS, 2u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    set_obj8(g, OBJ_DAMAGE, 0x0Eu);
    set_obj8(g, OBJ_HEALTH, 0x0Eu);
    g->a = (high_byte((uint16_t)KAISER_SIGMA_DRIFTING_SHOT_START_DATA) << 8) | 0x12u;
    set_anim(g);
}

ROUTINE(sigma_shot_run) {
    switch (obj8(g, OBJ_PARAM)) {
    case 0u: sigma_shield_run(g); break;
    case 2u: sigma_fireball_run(g); break;
    case 4u: sigma_leap_shot_run(g); break;
    case 6u: kaiser_sigma_drifting_shot_run(g); break;
    case 8u: kaiser_sigma_missile_run(g); break;
    default: break;
    }
}

ROUTINE(sigma_shield_run) {
    if (ram8(g, WRAM_SCENE_VARS + 1u) == 4u) {
        set_obj8(g, OBJ_STATE, ram8(g, WRAM_SCENE_VARS + 1u));
        return;
    }
    set_obj8(g, OBJ_DAMAGE, 8u);
    set_obj8(g, OBJ_HEALTH, 8u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: sigma_shield_hold(g); break;
    case 2u: sigma_shield_fly(g); break;
    default: break;
    }
    draw_on_screen(g);
    take_shot_hits(g);
    hurt_player_on_touch(g);
    step_anim(g);
}

ROUTINE(sigma_shield_hold) {
    uint16_t value_2 = obj16(g, 0x38u);
    set_ram8(g, WRAM_SCENE_VARS + 5u, near8(g, value_2 + OBJ_X));
    set_obj8(g, OBJ_X + 1u, near8(g, value_2 + OBJ_X + 1u));
    set_ram8(g, WRAM_SCENE_VARS + 6u, near8(g, value_2 + OBJ_Y));
    set_obj8(g, OBJ_Y + 1u, near8(g, value_2 + OBJ_Y + 1u));
    g->x = value_2;
    sigma_shield_follow_hand(g);
    uint16_t index = 0u;
    if (ram8(g, WRAM_SCENE_VARS + 2u) != 6u) {
        index = g->y;
    } else if ((near8(g, value_2 + OBJ_FRAME_FLAGS) & 0x40u) == 0u) {
        index = g->y;
    } else {
        set_ram8(g, 0x1CD91u, 1u);
        uint8_t value = near8(g, value_2 + OBJ_ATTR) | 0x2Bu;
        set_obj8(g, OBJ_ATTR, value);
        set_obj8(g, OBJ_SUB_STATE, 2u);
        if (obj8(g, 0x34u) == 0u && (int8_t)(near8(g, value_2 + OBJ_HEALTH) - 8u) < 0) {
            set_obj8(g, 0x34u, 1u);
        }
        start_anim(g, obj8(g, 0x34u) + 0x11u);
        index = g->y;
    }
    g->y = (uint8_t)index;
}

ROUTINE(sigma_shield_fly) {
    if (obj8(g, 0x34u) != 0u) {
        if (rom8(g, SIGMA_SHIELD_FLY_DATA_3 + obj8(g, 0x36u)) == 0u) {
            set_ram8(g, 0x1CD91u, 0u);
            set_obj8(g, OBJ_SUB_STATE, 0u);
            set_obj8(g, 0x36u, 0u);
            start_anim(g, obj8(g, 0x34u) + 0x0Fu);
            sigma_shield_hold(g);
            return;
        }
        set_ram8(g, 2u, rom8(g, SIGMA_SHIELD_FLY_DATA_3 + obj8(g, 0x36u)));
        set_ram8(g, 4u, rom8(g, SIGMA_SHIELD_FLY_DATA_4 + obj8(g, 0x36u)));
    } else {
        if (rom8(g, SIGMA_SHIELD_FLY_DATA + obj8(g, 0x36u)) == 0u) {
            set_ram8(g, 0x1CD91u, 0u);
            set_obj8(g, OBJ_SUB_STATE, 0u);
            set_obj8(g, 0x36u, 0u);
            start_anim(g, obj8(g, 0x34u) + 0x0Fu);
            sigma_shield_hold(g);
            return;
        }
        set_ram8(g, 2u, rom8(g, SIGMA_SHIELD_FLY_DATA + obj8(g, 0x36u)));
        set_ram8(g, 4u, rom8(g, SIGMA_SHIELD_FLY_DATA_2 + obj8(g, 0x36u)));
    }
    add_obj8(g, 0x36u, 1);
    if ((obj8(g, OBJ_ATTR) & 0x40u) != 0u) {
        set_ram8(g, 2u, 0u - ram8(g, 2u));
    }
    set_obj8(g, OBJ_X, ram8(g, 2u) + ram8(g, WRAM_SCENE_VARS + 5u));
    set_obj8(g, OBJ_Y, ram8(g, 4u) + ram8(g, WRAM_SCENE_VARS + 6u));
}

ROUTINE(sigma_shield_follow_hand) {
    set_ram8(g, 1u, 0u);
    set_ram8(g, 0u, near8(g, g->x + OBJ_FRAME_FLAGS) & 0x3Fu);
    set_obj8(g, OBJ_LAYER, rom8(g, SIGMA_SHIELD_FOLLOW_HAND_DATA_3 + ram16(g, 0u)));
    set_ram8(g, 0u, ram8(g, 0u) << 1);
    set_ram8(g, 2u, rom8(g, SIGMA_SHIELD_FOLLOW_HAND_DATA + ram16(g, 0u)));
    set_ram8(g, 4u, rom8(g, SIGMA_SHIELD_FOLLOW_HAND_DATA_2 + ram16(g, 0u)));
    set_obj8(g, OBJ_ATTR, near8(g, g->x + OBJ_ATTR) + 2u);
    if ((obj8(g, OBJ_ATTR) & 0x40u) != 0u) {
        set_ram8(g, 2u, 0u - ram8(g, 2u));
    }
    set_obj8(g, OBJ_X, ram8(g, 2u) + near8(g, g->x + OBJ_X));
    set_obj8(g, OBJ_Y, ram8(g, 4u) + near8(g, g->x + OBJ_Y));
    g->y = ram16(g, 0u);
}

ROUTINE(sigma_fireball_run) {
    if (ram8(g, WRAM_SCENE_VARS + 1u) == 4u) {
        set_obj8(g, OBJ_STATE, ram8(g, WRAM_SCENE_VARS + 1u));
        return;
    }
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: sigma_fireball_begin(g); break;
    case 2u: sigma_fireball_fly(g); break;
    case 4u: sigma_fireball_change_height(g); break;
    case 6u: sigma_fireball_rise_at_wall(g); break;
    default: break;
    }
    hurt_player_on_touch(g);
    draw_on_screen(g);
    step_anim(g);
}

ROUTINE(sigma_fireball_begin) {
    uint16_t value = 0u;
    if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
        value = 0xFC00u;
    } else {
        value = 0x0400u;
    }
    set_obj16(g, OBJ_X_SPEED, value);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj16(g, 0x34u, obj16(g, OBJ_X));
    set_obj16(g, 0x3Eu, obj16(g, OBJ_Y));
    set_obj8(g, OBJ_SUB_STATE, 2u);
}

ROUTINE(sigma_fireball_fly) {
    move_object_x(g);
    collide_terrain(g);
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 3u) == 0u) {
        if (obj8(g, 0x37u) != 0u && obj8(g, 0x37u) != 3u) {
            uint16_t value = 0u;
            if (((uint16_t)(obj16(g, 0x34u) - obj16(g, OBJ_X)) & 0x8000u) == 0u) {
                value = obj16(g, 0x34u) - obj16(g, OBJ_X);
            } else {
                value = 0u - (obj16(g, 0x34u) - obj16(g, OBJ_X));
            }
            if ((int16_t)(value - 0x0010u) >= 0) {
                set_obj8(g, OBJ_SUB_STATE, 4u);
                set_obj16(g, OBJ_Y_SPEED, rom16(g, SIGMA_FIREBALL_FLY_DATA_2 + (uint8_t)(obj8(g, 0x37u) << 1)));
                set_obj16(g, 0x3Eu, obj16(g, OBJ_Y));
            }
        }
        return;
    }
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 2u) != 0u) {
        set_obj8(g, OBJ_X, rom8(g, SIGMA_FIREBALL_FLY_DATA_3));
    } else {
        set_obj8(g, OBJ_X, rom8(g, SIGMA_FIREBALL_FLY_DATA_4));
    }
    set_obj16(g, OBJ_Y_SPEED, 0x0400u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)SIGMA_FIREBALL_FLY_DATA);
    g->a = (high_byte((uint16_t)SIGMA_FIREBALL_FLY_DATA) << 8) | 0x0Eu;
    set_anim(g);
    set_obj8(g, OBJ_SUB_STATE, 6u);
}

ROUTINE(sigma_fireball_change_height) {
    move_object(g);
    uint16_t value = 0u;
    if (((uint16_t)(obj16(g, 0x3Eu) - obj16(g, OBJ_Y)) & 0x8000u) == 0u) {
        value = obj16(g, 0x3Eu) - obj16(g, OBJ_Y);
    } else {
        value = 0u - (obj16(g, 0x3Eu) - obj16(g, OBJ_Y));
    }
    if ((int16_t)(value - 0x0018u) >= 0) {
        set_obj8(g, 0x37u, 0u);
        set_obj8(g, OBJ_SUB_STATE, 2u);
        set_obj16(g, OBJ_Y_SPEED, 0u);
    }
}

ROUTINE(sigma_fireball_rise_at_wall) {
    move_object_y(g);
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        set_obj8(g, OBJ_STATE, 4u);
    }
}

ROUTINE(sigma_leap_shot_run) {
    if (ram8(g, WRAM_SCENE_VARS + 1u) == 4u) {
        set_obj8(g, OBJ_STATE, ram8(g, WRAM_SCENE_VARS + 1u));
        return;
    }
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: sigma_leap_shot_begin(g); break;
    case 2u: sigma_leap_shot_fly_down(g); break;
    case 4u: sigma_leap_shot_land(g); break;
    case 6u: sigma_leap_shot_run_along_floor(g); break;
    case 8u: sigma_leap_shot_hit_wall(g); break;
    case 0x0Au: sigma_leap_shot_rise_at_wall(g); break;
    default: break;
    }
    hurt_player_on_touch(g);
    draw_on_screen(g);
    step_anim(g);
}

ROUTINE(sigma_leap_shot_begin) {
    set_obj16(g, OBJ_Y_SPEED, 0xFC00u);
    set_obj16(g, OBJ_X_SPEED, 0u);
    if (obj8(g, 0x3Cu) != 1u) {
        if ((obj8(g, OBJ_ATTR) & 0x40u) != 0u) {
            set_obj16(g, OBJ_X_SPEED, 0x0400u);
        } else {
            set_obj16(g, OBJ_X_SPEED, 0xFC00u);
        }
    }
    set_obj8(g, OBJ_SUB_STATE, 2u);
}

ROUTINE(sigma_leap_shot_fly_down) {
    move_object(g);
    collide_terrain(g);
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 3u) != 0u) {
        if ((obj8(g, OBJ_TERRAIN_TOUCH) & 2u) != 0u) {
            set_obj8(g, OBJ_X, rom8(g, SIGMA_FIREBALL_FLY_DATA_3));
        } else {
            set_obj8(g, OBJ_X, rom8(g, SIGMA_FIREBALL_FLY_DATA_4));
        }
        set_obj8(g, OBJ_SUB_STATE, 8u);
        return;
    }
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 4u) != 0u) {
        if (obj8(g, 0x3Cu) != 1u) {
            uint16_t value = 0u;
            if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
                value = 0xFC00u;
            } else {
                value = 0x0400u;
            }
            set_obj16(g, OBJ_X_SPEED, value);
            set_obj16(g, OBJ_Y_SPEED, 0u);
            set_obj8(g, OBJ_SUB_STATE, 4u);
            return;
        }
        set_obj16(g, OBJ_X_SPEED, 0x0400u);
        set_obj16(g, OBJ_Y_SPEED, 0u);
        if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
            set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | 0x40u);
        }
        sigma_leap_shot_spawn_floor_shot(g);
        set_obj16(g, OBJ_X_SPEED, 0xFC00u);
        if ((obj8(g, OBJ_ATTR) & 0x40u) != 0u) {
            set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xBFu);
        }
        sigma_leap_shot_spawn_floor_shot(g);
        set_obj8(g, OBJ_STATE, 4u);
    }
}

ROUTINE(sigma_leap_shot_land) {
    set_obj16(g, OBJ_HITBOX, (uint16_t)SIGMA_LEAP_SHOT_LAND_DATA);
    set_obj8(g, OBJ_Y, rom8(g, SIGMA_LEAP_SHOT_LAND_DATA_2));
    set_obj8(g, OBJ_WEAKNESS, 2u);
    set_obj8(g, OBJ_SUB_STATE, 6u);
    g->a = (high_byte((uint16_t)SIGMA_LEAP_SHOT_LAND_DATA) << 8) | 0x0Du;
    set_anim(g);
}

ROUTINE(sigma_leap_shot_run_along_floor) {
    move_object_x(g);
    collide_terrain(g);
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 3u) != 0u) {
        if ((obj8(g, OBJ_TERRAIN_TOUCH) & 2u) != 0u) {
            set_obj8(g, OBJ_X, rom8(g, SIGMA_FIREBALL_FLY_DATA_3));
        } else {
            set_obj8(g, OBJ_X, rom8(g, SIGMA_FIREBALL_FLY_DATA_4));
        }
        set_obj8(g, OBJ_SUB_STATE, 8u);
    }
}

ROUTINE(sigma_leap_shot_hit_wall) {
    set_obj16(g, OBJ_Y_SPEED, 0x0400u);
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)SIGMA_FIREBALL_FLY_DATA);
    set_obj8(g, OBJ_SUB_STATE, 0x0Au);
    g->a = (high_byte((uint16_t)SIGMA_FIREBALL_FLY_DATA) << 8) | 0x0Eu;
    set_anim(g);
}

ROUTINE(sigma_leap_shot_rise_at_wall) {
    move_object_y(g);
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        set_obj8(g, OBJ_STATE, 4u);
    }
}

ROUTINE(kaiser_sigma_drifting_shot_run) {
    uint8_t index = 0u;
    uint8_t index_2 = 0u;
    if (ram8(g, WRAM_SCENE_VARS + 1u) != 4u) {
        kaiser_sigma_drifting_shot_move(g);
        uint16_t second = g->y;
        draw_on_screen(g);
        if (obj8(g, OBJ_VISIBLE) == 0u) {
            index_2 = second;
            set_obj8(g, OBJ_STATE, 4u);
            g->y = index_2;
            return;
        }
        kaiser_sigma_shot_check_in_beam(g);
        if (g->c) {
            index = second;
        } else {
            take_shot_hits(g);
            if (g->n) {
                index = (uint8_t)g->y;
            } else {
                hurt_player_on_touch(g);
                if (g->z) {
                    step_anim(g);
                    return;
                }
                index = (uint8_t)g->y;
            }
        }
    } else {
        index = (uint8_t)g->y;
    }
    spawn_explosion(g);
    index_2 = index;
    set_obj8(g, OBJ_STATE, 4u);
    g->y = index_2;
}

ROUTINE(kaiser_sigma_drifting_shot_move) {
    uint16_t second = g->y;
    move_object(g);
    uint8_t index = 0u;
    if (obj8(g, 0x3Du) == 0u) {
        index = second;
    } else {
        collide_terrain(g);
        if (obj8(g, OBJ_TERRAIN_TOUCH) == 0u) {
            index = (uint8_t)g->y;
        } else {
            add_obj8(g, 0x3Du, -1);
            direction_to_player(g);
            set_obj16(g, OBJ_X_SPEED, rom16(g, DIRECTION_X_SPEEDS + (uint8_t)((uint8_t)g->a << 2)));
            set_obj16(g, OBJ_Y_SPEED, rom16(g, DIRECTION_Y_SPEEDS + (uint8_t)((uint8_t)g->a << 2)));
            index = (uint8_t)g->y;
        }
    }
    g->y = index;
}

ROUTINE(kaiser_sigma_missile_run) {
    uint8_t index = 0u;
    if (ram8(g, WRAM_SCENE_VARS + 1u) != 4u) {
        switch (obj8(g, OBJ_SUB_STATE)) {
        case 0u: kaiser_sigma_missile_turn(g); break;
        case 2u: kaiser_sigma_missile_fly_on(g); break;
        default: break;
        }
        draw_on_screen(g);
        kaiser_sigma_shot_check_in_beam(g);
        if (g->c) {
            spawn_explosion(g);
            set_obj8(g, OBJ_STATE, 4u);
            return;
        }
        take_shot_hits(g);
        if (g->n) {
            index = (uint8_t)g->y;
        } else {
            hurt_player_on_touch(g);
            if (g->z) {
                step_anim(g);
                return;
            }
            index = (uint8_t)g->y;
        }
    } else {
        index = (uint8_t)g->y;
    }
    spawn_explosion(g);
    set_obj8(g, OBJ_STATE, 4u);
    g->y = index;
}

ROUTINE(kaiser_sigma_missile_turn) {
    uint16_t second = g->y;
    move_object(g);
    add_obj8(g, 0x36u, -1);
    if ((obj8(g, 0x36u) & 0x80u) != 0u) {
        set_obj8(g, OBJ_SUB_STATE, 2u);
        return;
    }
    add_obj8(g, 0x3Du, -1);
    uint8_t index = 0u;
    if (obj8(g, 0x3Du) != 0u) {
        index = second;
    } else {
        set_obj8(g, 0x3Du, 2u);
        direction_to_player(g);
        if ((uint8_t)g->a != obj8(g, 0x3Au)) {
            set_ram8(g, 0u, (uint8_t)g->a);
            set_ram8(g, 2u, obj8(g, 0x3Au));
            turn_toward_direction(g);
            set_obj8(g, 0x3Au, (uint8_t)g->a);
            kaiser_sigma_missile_set_slow_speed(g);
        } else {
            kaiser_sigma_missile_set_fast_speed(g);
            set_obj8(g, 0x36u, 0u);
        }
        kaiser_sigma_missile_set_picture(g);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(kaiser_sigma_missile_fly_on) {
    kaiser_sigma_missile_set_fast_speed(g);
    move_object(g);
    collide_terrain(g);
    if (obj8(g, OBJ_TERRAIN_TOUCH) != 0u) {
        spawn_explosion(g);
        set_obj8(g, OBJ_STATE, 4u);
    }
}

ROUTINE(sigma_shot_remove) {
    remove_enemy(g);
}

ROUTINE(kaiser_sigma_shot_check_in_beam) {
    if (ram8(g, WRAM_SCENE_VARS + 5u) != 0u && ram8(g, 0x1E000u + obj8(g, OBJ_Y)) < obj8(g, OBJ_X) && ram8(g, 0x1E100u + obj8(g, OBJ_Y)) >= obj8(g, OBJ_X)) {
        g->c = true;
        return;
    }
    g->c = false;
}

ROUTINE(sigma_leap_shot_spawn_floor_shot) {
    uint16_t second = g->y;
    find_enemy_shot_slot(g);
    if (g->z) {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x2Cu);
        set_near8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR));
        set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
        set_near8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
        set_near8(g, g->x + OBJ_PARAM, obj8(g, OBJ_PARAM));
        set_near8(g, g->x + OBJ_STATE, 2u);
        set_near8(g, g->x + OBJ_SUB_STATE, 4u);
        set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X));
        set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y));
        set_near16(g, g->x + OBJ_X_SPEED, obj16(g, OBJ_X_SPEED));
        set_near16(g, g->x + OBJ_Y_SPEED, obj16(g, OBJ_Y_SPEED));
        set_near16(g, g->x + 0x38u, g->dp);
    }
    g->y = (uint8_t)second;
}

ROUTINE(kaiser_sigma_missile_set_fast_speed) {
    kaiser_sigma_missile_get_direction_index(g);
    set_obj16(g, OBJ_X_SPEED, rom16(g, DIRECTION_X_SPEEDS + g->x) << 1);
    set_obj16(g, OBJ_Y_SPEED, rom16(g, DIRECTION_Y_SPEEDS + g->x) << 1);
    g->a = obj16(g, OBJ_Y_SPEED);
}

ROUTINE(kaiser_sigma_missile_set_slow_speed) {
    kaiser_sigma_missile_get_direction_index(g);
    set_obj16(g, OBJ_X_SPEED, rom16(g, DIRECTION_X_SPEEDS + g->x));
    set_obj16(g, OBJ_Y_SPEED, rom16(g, DIRECTION_Y_SPEEDS + g->x));
    g->a = rom16(g, DIRECTION_Y_SPEEDS + g->x);
}

ROUTINE(kaiser_sigma_missile_get_direction_index) {
    g->x = (uint8_t)(obj8(g, 0x3Au) << 2);
}

ROUTINE(kaiser_sigma_missile_set_picture) {
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xBFu);
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0x7Fu);
    if ((obj8(g, 0x3Au) & 0xFEu) != 0u && (int8_t)((obj8(g, 0x3Au) & 0xFEu) - 0x17u) < 0) {
        if ((int8_t)((obj8(g, 0x3Au) & 0xFEu) - 0x10u) < 0) {
            if ((int8_t)((obj8(g, 0x3Au) & 0xFEu) - 0x0Au) < 0) {
                set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | 0x40u);
            } else {
                set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | 0x40u);
                set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | 0x80u);
            }
        } else {
            set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | 0x80u);
        }
    }
    start_anim(g, rom8(g, KAISER_SIGMA_MISSILE_SET_PICTURE_DATA + ((obj8(g, 0x3Au) & 0x0Eu) >> 1)));
}
