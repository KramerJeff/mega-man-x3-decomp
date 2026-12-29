#include "helpers.h"

ROUTINE(update_swivel_gun) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: swivel_gun_start(g); break;
    case 2u: swivel_gun_run(g); break;
    case 4u: swivel_gun_remove(g); break;
    case 6u: swivel_gun_caught(g); break;
    case 8u: swivel_gun_resume(g); break;
    case 0x0Au: swivel_gun_stunned(g); break;
    default: break;
    }
}

ROUTINE(swivel_gun_start) {
    init_object(g);
    set_obj8(g, OBJ_LAYER, 6u);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
    if ((obj8(g, OBJ_PARAM) & 0x80u) != 0u) {
        set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | 0x80u);
    }
    set_obj8(g, OBJ_GROUP, obj8(g, OBJ_ATTR));
    set_obj16(g, OBJ_HITBOX, (uint16_t)SWIVEL_GUN_START_DATA);
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj8(g, OBJ_X_ACCEL, 0u);
    set_obj8(g, OBJ_Y_ACCEL, 0u);
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0u);
    set_obj8(g, 0x38u, 1u);
    set_obj8(g, 0x35u, 0x10u);
    set_obj8(g, 0x34u, 0x1Eu);
    swivel_gun_spawn_sight(g);
    if (!g->z) {
        set_obj8(g, OBJ_STATE, 4u);
        set_obj8(g, OBJ_SUB_STATE, 4u);
        return;
    }
    start_anim(g, 1u);
}

ROUTINE(swivel_gun_caught) {
    set_obj8(g, OBJ_STATE, 2u);
    swivel_gun_run(g);
}

ROUTINE(swivel_gun_resume) {
    set_obj8(g, OBJ_STATE, 2u);
    swivel_gun_run(g);
}

ROUTINE(swivel_gun_stunned) {
    set_obj8(g, OBJ_STATE, 2u);
    swivel_gun_run(g);
}

ROUTINE(swivel_gun_unused_return) {
    (void)g;
}

ROUTINE(swivel_gun_run) {
    uint16_t second = g->y;
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | obj8(g, OBJ_GROUP));
    draw_on_screen(g);
    uint8_t index_2 = 0u;
    if (obj8(g, OBJ_VISIBLE) != 0u) {
        uint8_t index = 0u;
        if (obj8(g, OBJ_SUB_STATE) == 0x10u) {
            index = second;
        } else if (obj8(g, 0x38u) == 0u) {
            index = second;
        } else {
            swivel_gun_check_sees_player(g);
            if (!g->z) {
                swivel_gun_spawn_beam_end(g);
                play_sound_centred(g, 0x2Eu);
                set_obj8(g, 0x36u, 0u);
                set_obj8(g, OBJ_SUB_STATE, 0x10u);
                return;
            }
            index = (uint8_t)g->y;
        }
        g->y = index;
        switch (obj8(g, OBJ_SUB_STATE)) {
        case 0u: swivel_gun_rest_in_middle(g); break;
        case 2u: swivel_gun_swing_first_side(g); break;
        case 4u:
        case 0x0Au:
        case 0x12u: swivel_gun_pause(g); break;
        case 6u: swivel_gun_swing_back_from_first_side(g); break;
        case 8u: swivel_gun_swing_second_side(g); break;
        case 0x0Cu: swivel_gun_swing_back_from_second_side(g); break;
        case 0x0Eu: swivel_gun_shut_off(g); break;
        case 0x10u: swivel_gun_fire(g); break;
        default: break;
        }
        take_shot_hits(g);
        if (!g->z) {
            if (g->n) {
                set_obj8(g, OBJ_SUB_STATE, 0u);
                index_2 = (uint8_t)g->y;
                set_obj8(g, OBJ_STATE, 4u);
                g->y = index_2;
                return;
            }
            set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xF1u);
        }
        step_anim(g);
        hurt_player_on_touch(g);
        return;
    }
    set_obj8(g, OBJ_SUB_STATE, 2u);
    index_2 = second;
    set_obj8(g, OBJ_STATE, 4u);
    g->y = index_2;
}

ROUTINE(swivel_gun_remove) {
    remove_and_respawn(g);
}

ROUTINE(swivel_gun_rest_in_middle) {
    add_obj8(g, 0x34u, -1);
    if (obj8(g, 0x34u) == 0u) {
        set_obj8(g, 0x34u, 0x0Bu);
        set_obj8(g, OBJ_SUB_STATE, 2u);
    }
}

ROUTINE(swivel_gun_swing_first_side) {
    add_obj8(g, 0x34u, -1);
    if (obj8(g, 0x34u) == 0u) {
        add_obj8(g, 0x35u, 1);
        if (obj8(g, 0x35u) == 0x13u) {
            set_obj8(g, 0x35u, 0x12u);
            set_obj8(g, 0x34u, 0x3Cu);
            set_obj8(g, OBJ_SUB_STATE, 4u);
            set_obj8(g, OBJ_STEP, 6u);
            return;
        }
        set_obj8(g, 0x34u, 0x12u);
    }
}

ROUTINE(swivel_gun_swing_back_from_first_side) {
    add_obj8(g, 0x34u, -1);
    if (obj8(g, 0x34u) == 0u) {
        add_obj8(g, 0x35u, -1);
        if (obj8(g, 0x35u) == 0x0Fu) {
            set_obj8(g, 0x35u, 0x10u);
            set_obj8(g, OBJ_SUB_STATE, 8u);
        } else if (obj8(g, 0x35u) != 0x10u) {
            set_obj8(g, 0x34u, 0x0Cu);
            return;
        }
        set_obj8(g, 0x34u, 9u);
    }
}

ROUTINE(swivel_gun_swing_second_side) {
    add_obj8(g, 0x34u, -1);
    if (obj8(g, 0x34u) == 0u) {
        add_obj8(g, 0x35u, -1);
        if (obj8(g, 0x35u) == 0x0Du) {
            set_obj8(g, 0x35u, 0x0Eu);
            set_obj8(g, 0x34u, 0x3Cu);
            set_obj8(g, OBJ_SUB_STATE, 0x0Au);
            set_obj8(g, OBJ_STEP, 0x0Cu);
            return;
        }
        set_obj8(g, 0x34u, 0x12u);
    }
}

ROUTINE(swivel_gun_swing_back_from_second_side) {
    add_obj8(g, 0x34u, -1);
    if (obj8(g, 0x34u) == 0u) {
        add_obj8(g, 0x35u, 1);
        if (obj8(g, 0x35u) == 0x11u) {
            set_obj8(g, 0x35u, 0x10u);
            set_obj8(g, OBJ_SUB_STATE, 0x0Eu);
            set_obj8(g, 0x34u, 0x3Cu);
            return;
        }
        if (obj8(g, 0x35u) == 0x10u) {
            set_obj8(g, 0x34u, 9u);
            return;
        }
        set_obj8(g, 0x34u, 0x0Cu);
    }
}

ROUTINE(swivel_gun_shut_off) {
    add_obj8(g, 0x34u, -1);
    uint8_t index = 0u;
    if (obj8(g, 0x34u) != 0u) {
        index = (uint8_t)g->y;
    } else {
        start_anim(g, 0u);
        set_obj8(g, OBJ_SUB_STATE, 0x12u);
        set_obj8(g, OBJ_STEP, 0u);
        set_obj8(g, 0x38u, 0u);
        set_obj8(g, 0x34u, 0x60u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(swivel_gun_fire) {
    swivel_gun_spawn_beam_piece(g);
    add_obj8(g, 0x36u, 1);
    if (obj8(g, 0x36u) == rom8(g, SWIVEL_GUN_FIRE_DATA + (obj8(g, OBJ_PARAM) & 0x7Fu))) {
        start_anim(g, 0u);
        set_obj8(g, 0x38u, 0u);
        set_obj8(g, 0x35u, 0x10u);
        set_obj8(g, 0x34u, 0x96u);
        set_obj8(g, OBJ_SUB_STATE, 0x12u);
        set_obj8(g, OBJ_STEP, 0u);
    }
    swivel_gun_hurt_player_in_beam(g);
}

ROUTINE(swivel_gun_pause) {
    add_obj8(g, 0x34u, -1);
    uint8_t index = 0u;
    if (obj8(g, 0x34u) != 0u) {
        index = (uint8_t)g->y;
    } else {
        start_anim(g, 1u);
        set_obj8(g, 0x38u, 1u);
        set_obj8(g, OBJ_SUB_STATE, obj8(g, OBJ_STEP));
        if (obj8(g, OBJ_STEP) == 0u) {
            set_obj8(g, 0x34u, 0x1Eu);
            return;
        }
        if (obj8(g, OBJ_STEP) == 6u || obj8(g, OBJ_STEP) == 0x0Cu) {
            set_obj8(g, 0x34u, 0x0Bu);
            return;
        }
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(swivel_gun_spawn_sight) {
    uint16_t second = g->y;
    find_effect_slot(g);
    bool flag = false;
    uint8_t index_2 = 0u;
    uint8_t value = 0u;
    uint8_t value_2 = 0u;
    if (!g->z) {
        value = high_byte(g->a);
        value_2 = (uint8_t)g->a;
        index_2 = second;
        flag = g->z;
    } else {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x2Du);
        set_near8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
        set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
        set_near8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR));
        set_near8(g, g->x + OBJ_STEP, 0u);
        set_near8(g, g->x + OBJ_PARAM, obj8(g, OBJ_PARAM));
        uint16_t index = 0u;
        if ((near8(g, g->x + OBJ_PARAM) & 0x80u) == 0u) {
            index = 0u;
        } else {
            index = 2u;
        }
        set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X));
        set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y) + rom16(g, SWIVEL_GUN_SPAWN_SIGHT_DATA + (uint8_t)index));
        set_near16(g, g->x + OBJ_Y_ACCEL, g->dp);
        value = high_byte(g->dp);
        value_2 = 0u;
        index_2 = index;
        flag = true;
    }
    g->a = (value << 8) | value_2;
    g->y = index_2;
    g->z = flag;
}

ROUTINE(swivel_gun_spawn_beam_piece) {
    find_effect_slot(g);
    uint16_t value = 0u;
    if (!g->z) {
        value = g->a;
    } else {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x2Du);
        set_near8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
        set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
        set_near8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR));
        set_near8(g, g->x + OBJ_STEP, 2u);
        set_near8(g, g->x + OBJ_PARAM, obj8(g, OBJ_PARAM));
        set_near8(g, g->x + OBJ_X_SPEED + 1u, obj8(g, 0x35u));
        set_near8(g, g->x + OBJ_Y_SPEED, obj8(g, 0x36u));
        set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X));
        set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y));
        value = near16(g, g->x + OBJ_Y);
    }
    g->a = value;
}

ROUTINE(swivel_gun_spawn_beam_end) {
    uint16_t second = g->y;
    find_effect_slot(g);
    if (g->z) {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x2Du);
        set_near8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
        set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
        set_near8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR));
        set_near8(g, g->x + OBJ_STEP, 4u);
        set_near8(g, g->x + OBJ_PARAM, obj8(g, OBJ_PARAM));
        set_near8(g, g->x + OBJ_X_SPEED + 1u, obj8(g, 0x35u));
        set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X));
        set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y));
    }
    g->y = (uint8_t)second;
}

ROUTINE(swivel_gun_check_sees_player) {
    set_obj8(g, 0x37u, obj8(g, 0x35u));
    if ((obj8(g, OBJ_PARAM) & 0x80u) != 0u) {
        set_obj8(g, 0x37u, rom8(g, SWIVEL_GUN_CHECK_SEES_PLAYER_DATA + (uint8_t)(obj8(g, 0x35u) - 0x0Eu)));
    }
    direction_to_player(g);
    uint8_t index = 0u;
    if ((uint8_t)g->a == obj8(g, 0x37u)) {
        swivel_gun_check_player_in_range(g);
        if (g->z) {
            g->z = false;
            return;
        }
        index = (uint8_t)g->y;
    } else {
        index = (uint8_t)g->y;
    }
    g->y = index;
    g->z = true;
}

ROUTINE(swivel_gun_check_player_in_range) {
    uint8_t value_4 = obj8(g, OBJ_PARAM) & 0x7Fu;
    g->y = rom8(g, SWIVEL_GUN_CHECK_PLAYER_IN_RANGE_DATA + value_4);
    check_player_near_x(g);
    uint8_t index = 0u;
    uint8_t value_2 = 0u;
    if (g->c) {
        value_2 = high_byte(g->a);
        index = rom8(g, SWIVEL_GUN_CHECK_PLAYER_IN_RANGE_DATA + value_4);
    } else {
        uint8_t value_3 = rom8(g, SWIVEL_GUN_CHECK_PLAYER_IN_RANGE_DATA + value_4);
        g->y = value_3;
        check_player_near_y(g);
        if (!g->c) {
            uint16_t value = 0u;
            if ((obj8(g, OBJ_PARAM) & 0x80u) != 0u) {
                if (((uint16_t)(obj16(g, OBJ_Y) - ram16(g, WRAM_PLAYER_Y)) & 0x8000u) != 0u) {
                    value_2 = obj8(g, OBJ_Y + 1u);
                    index = value_3;
                    g->a = (value_2 << 8) | 1u;
                    g->y = index;
                    g->z = false;
                    return;
                }
                value = obj16(g, OBJ_Y);
            } else {
                if (((uint16_t)(obj16(g, OBJ_Y) - ram16(g, WRAM_PLAYER_Y)) & 0x8000u) == 0u) {
                    value_2 = obj8(g, OBJ_Y + 1u);
                    index = value_3;
                    g->a = (value_2 << 8) | 1u;
                    g->y = index;
                    g->z = false;
                    return;
                }
                value = obj16(g, OBJ_Y);
            }
            g->a = (high_byte(value) << 8) | 0u;
            g->z = true;
            return;
        }
        value_2 = high_byte(g->a);
        index = value_3;
    }
    g->a = (value_2 << 8) | 1u;
    g->y = index;
    g->z = false;
}

ROUTINE(swivel_gun_hurt_player_in_beam) {
    direction_to_player(g);
    set_obj8(g, 0x37u, (uint8_t)g->a);
    if ((obj8(g, OBJ_PARAM) & 0x80u) != 0u) {
        set_obj8(g, 0x37u, obj8(g, 0x37u) ^ 0x0Eu);
    }
    uint8_t index = 0u;
    if (obj8(g, 0x37u) != obj8(g, 0x35u)) {
        index = (uint8_t)g->y;
    } else {
        uint8_t value = 0u;
        if (((uint8_t)(obj8(g, 0x36u) - 2u) & 0x80u) == 0u) {
            value = obj8(g, 0x36u) - 2u;
        } else {
            value = 0u;
        }
        set_obj16(g, OBJ_HITBOX, rom16(g, SWIVEL_GUN_HURT_PLAYER_IN_BEAM_DATA + (uint8_t)(value << 1)));
        g->y = (uint8_t)(value << 1);
        hurt_player_on_touch(g);
        set_obj16(g, OBJ_HITBOX, (uint16_t)SWIVEL_GUN_START_DATA);
        index = (uint8_t)g->y;
    }
    g->y = index;
}
