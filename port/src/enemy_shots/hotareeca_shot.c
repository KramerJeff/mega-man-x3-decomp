#include "helpers.h"

ROUTINE(update_hotareeca_shot) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: hotareeca_shot_start(g); break;
    case 2u: hotareeca_shot_run(g); break;
    case 4u: hotareeca_shot_remove(g); break;
    case 6u: hotareeca_shot_caught(g); break;
    case 8u: hotareeca_shot_resume(g); break;
    case 0x0Au: hotareeca_shot_stunned(g); break;
    default: break;
    }
}

ROUTINE(hotareeca_shot_caught) {
    if ((obj8(g, 0x33u) & 0x80u) == 0u) {
        add_obj8(g, OBJ_INVULNERABLE, -1);
        if (obj8(g, OBJ_INVULNERABLE) != 0u) {
            hotareeca_shot_run(g);
            return;
        }
    }
    run_gravity_well_catch(g);
}

ROUTINE(hotareeca_shot_resume) {
    set_obj8(g, OBJ_STATE, 2u);
    hotareeca_shot_run(g);
}

ROUTINE(hotareeca_shot_stunned) {
    run_enemy_stun(g);
}

ROUTINE(hotareeca_shot_start) {
    add_ram8(g, 0x1CD90u, 1);
    switch (obj8(g, OBJ_PARAM)) {
    case 0u: hotareeca_lobbed_shot_start(g); break;
    case 2u: hotareeca_homing_shot_start(g); break;
    default: break;
    }
}

ROUTINE(hotareeca_lobbed_shot_start) {
    set_obj16(g, OBJ_Y, obj16(g, OBJ_Y) - 0x0038u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)HOTAREECA_LOBBED_SHOT_START_DATA);
    set_obj16(g, OBJ_Y_SPEED, 0x0200u);
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj8(g, OBJ_Y_ACCEL, 0x40u);
    set_obj8(g, OBJ_X_ACCEL, 0u);
    set_obj16(g, OBJ_X_SPEED, rom16(g, HOTAREECA_LOBBED_SHOT_START_DATA_2 + (uint8_t)(obj8(g, 0x37u) << 1)));
    set_obj16(g, OBJ_STATE, 2u);
    set_obj16(g, OBJ_WEAKNESS, 2u);
    set_obj16(g, OBJ_INVULNERABLE, 0u);
    set_obj16(g, OBJ_FLOOR_SNAP_OFF, 1u);
    set_obj16(g, OBJ_DAMAGE, 3u);
    set_obj16(g, OBJ_HEALTH, 2u);
    g->a = 0x000Du;
    set_anim(g);
}

ROUTINE(hotareeca_homing_shot_start) {
    set_obj8(g, 0x3Au, 0u);
    set_obj16(g, OBJ_Y, obj16(g, OBJ_Y) - 0x0038u);
    set_obj16(g, OBJ_X_SPEED, rom16(g, DIRECTION_X_SPEEDS + 0u));
    set_obj16(g, OBJ_Y_SPEED, rom16(g, DIRECTION_Y_SPEEDS + 0u));
    set_obj16(g, OBJ_HITBOX, (uint16_t)HOTAREECA_LOBBED_SHOT_START_DATA);
    set_obj8(g, 0x39u, 0x3Cu);
    set_obj8(g, 0x3Du, 2u);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_WEAKNESS, 2u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 1u);
    set_obj8(g, OBJ_DAMAGE, 2u);
    set_obj8(g, OBJ_HEALTH, 1u);
    g->a = (high_byte((uint16_t)HOTAREECA_LOBBED_SHOT_START_DATA) << 8) | 0x0Bu;
    set_anim(g);
}

ROUTINE(hotareeca_shot_run) {
    switch (obj8(g, OBJ_PARAM)) {
    case 0u: hotareeca_lobbed_shot_run(g); break;
    case 2u: hotareeca_homing_shot_run(g); break;
    default: break;
    }
}

ROUTINE(hotareeca_lobbed_shot_run) {
    uint8_t index = 0u;
    uint8_t index_2 = 0u;
    if (ram8(g, WRAM_SCENE_VARS + 1u) != 4u) {
        move_brake_both(g);
        hotareeca_lobbed_shot_float_down(g);
        collide_terrain(g);
        uint16_t second = g->y;
        if (obj8(g, OBJ_TERRAIN_TOUCH) != 0u) {
            index = (uint8_t)g->y;
        } else {
            draw_on_screen(g);
            if (obj8(g, OBJ_VISIBLE) == 0u) {
                index_2 = second;
                set_obj8(g, OBJ_STATE, 4u);
                g->y = index_2;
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
        }
    } else {
        index = (uint8_t)g->y;
    }
    spawn_explosion(g);
    index_2 = index;
    set_obj8(g, OBJ_STATE, 4u);
    g->y = index_2;
}

ROUTINE(hotareeca_homing_shot_run) {
    uint8_t index = 0u;
    if (ram8(g, WRAM_SCENE_VARS + 1u) != 4u) {
        switch (obj8(g, OBJ_SUB_STATE)) {
        case 0u: hotareeca_homing_shot_turn(g); break;
        case 2u: hotareeca_homing_shot_fly_on(g); break;
        default: break;
        }
        draw_on_screen(g);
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

ROUTINE(hotareeca_homing_shot_turn) {
    uint16_t second = g->y;
    move_object(g);
    add_obj8(g, 0x39u, -1);
    if ((obj8(g, 0x39u) & 0x80u) != 0u) {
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
            hotareeca_homing_shot_set_slow_speed(g);
        } else {
            hotareeca_homing_shot_set_fast_speed(g);
            set_obj8(g, 0x39u, 0u);
        }
        hotareeca_homing_shot_set_picture(g);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(hotareeca_homing_shot_fly_on) {
    hotareeca_homing_shot_set_fast_speed(g);
    move_object(g);
    collide_terrain(g);
    if (obj8(g, OBJ_TERRAIN_TOUCH) != 0u) {
        spawn_explosion(g);
        set_obj8(g, OBJ_STATE, 4u);
    }
}

ROUTINE(hotareeca_shot_remove) {
    add_ram8(g, 0x1CD90u, -1);
    remove_enemy(g);
}

ROUTINE(hotareeca_homing_shot_set_fast_speed) {
    hotareeca_homing_shot_get_direction_index(g);
    set_obj16(g, OBJ_X_SPEED, rom16(g, DIRECTION_X_SPEEDS + g->x) << 1);
    set_obj16(g, OBJ_Y_SPEED, rom16(g, DIRECTION_Y_SPEEDS + g->x) << 1);
    g->a = obj16(g, OBJ_Y_SPEED);
}

ROUTINE(hotareeca_homing_shot_set_slow_speed) {
    hotareeca_homing_shot_get_direction_index(g);
    set_obj16(g, OBJ_X_SPEED, rom16(g, DIRECTION_X_SPEEDS + g->x));
    set_obj16(g, OBJ_Y_SPEED, rom16(g, DIRECTION_Y_SPEEDS + g->x));
    g->a = rom16(g, DIRECTION_Y_SPEEDS + g->x);
}

ROUTINE(hotareeca_homing_shot_get_direction_index) {
    g->x = (uint8_t)(obj8(g, 0x3Au) << 2);
}

ROUTINE(hotareeca_homing_shot_set_picture) {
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
    start_anim(g, rom8(g, HOTAREECA_HOMING_SHOT_SET_PICTURE_DATA + ((obj8(g, 0x3Au) & 0x0Eu) >> 1)));
}

ROUTINE(hotareeca_lobbed_shot_float_down) {
    if ((int16_t)(obj16(g, OBJ_Y_SPEED) - 0xFEB0u) < 0) {
        set_obj8(g, OBJ_Y_ACCEL, 0u);
        if (obj16(g, OBJ_X_SPEED) != 0u) {
            uint16_t value = 0u;
            if ((obj16(g, OBJ_X_SPEED) & 0x8000u) != 0u) {
                value = 0x0010u;
            } else {
                value = 0xFFF0u;
            }
            set_obj16(g, OBJ_X_SPEED, value + obj16(g, OBJ_X_SPEED));
        }
    }
}
