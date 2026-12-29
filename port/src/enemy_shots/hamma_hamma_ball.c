#include "helpers.h"

ROUTINE(update_hamma_hamma_ball) {
    g->y = (uint8_t)g->y;
    switch (obj8(g, OBJ_STATE)) {
    case 0u: hamma_hamma_ball_start(g); break;
    case 2u: hamma_hamma_ball_run(g); break;
    case 4u: hamma_hamma_ball_remove(g); break;
    case 6u: hamma_hamma_ball_ignore_catch(g); break;
    case 8u: hamma_hamma_ball_resume(g); break;
    case 0x0Au: hamma_hamma_ball_ignore_stun(g); break;
    default: break;
    }
}

ROUTINE(hamma_hamma_ball_start) {
    set_obj8(g, OBJ_DAMAGE, 2u);
    set_obj8(g, OBJ_HEALTH, 2u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    set_obj8(g, OBJ_WEAKNESS, 0x0Du);
    set_obj8(g, OBJ_ACTIVE, obj8(g, OBJ_ACTIVE) | 0x40u);
    set_obj16(g, 0x37u, obj16(g, OBJ_X));
    set_obj16(g, 0x39u, obj16(g, OBJ_Y));
    set_obj16(g, OBJ_HITBOX, (uint16_t)HAMMA_HAMMA_BALL_START_DATA);
    set_obj8(g, OBJ_Y_ACCEL, 0u);
    set_obj8(g, OBJ_X_ACCEL, 0u);
    set_obj8(g, 0x36u, 0u);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
    set_obj8(g, OBJ_LAYER, 4u);
    uint8_t value = 0u;
    if (obj8(g, OBJ_PARAM) == 0u) {
        value = 0x0Bu;
    } else {
        set_obj8(g, OBJ_LAYER, 6u);
        value = 0x0Cu;
    }
    g->a = (high_byte((uint16_t)HAMMA_HAMMA_BALL_START_DATA) << 8) | value;
    set_anim(g);
}

ROUTINE(hamma_hamma_ball_ignore_catch) {
    set_obj8(g, OBJ_STATE, 2u);
    hamma_hamma_ball_run(g);
}

ROUTINE(hamma_hamma_ball_resume) {
    set_obj8(g, OBJ_STATE, 2u);
    hamma_hamma_ball_run(g);
}

ROUTINE(hamma_hamma_ball_ignore_stun) {
    set_obj8(g, OBJ_STATE, 2u);
    hamma_hamma_ball_run(g);
}

ROUTINE(hamma_hamma_ball_run) {
    uint16_t second = g->y;
    uint8_t index = 0u;
    if (obj8(g, OBJ_SUB_STATE) != 8u) {
        if (near8(g, obj16(g, 0x3Eu)) != 0u) {
            if (near8(g, obj16(g, 0x3Eu) + OBJ_STATE) == 4u) {
                if (near8(g, obj16(g, 0x3Eu) + OBJ_SUB_STATE) != 0u) {
                    set_obj8(g, OBJ_STATE, 4u);
                    set_obj8(g, OBJ_SUB_STATE, 4u);
                    g->y = (uint8_t)g->y;
                    return;
                }
                set_obj8(g, OBJ_Y_ACCEL, 0x40u);
                set_obj8(g, OBJ_SUB_STATE, 8u);
            }
            draw_on_screen(g);
            g->y = (uint8_t)second;
            switch (obj8(g, OBJ_SUB_STATE)) {
            case 0u: hamma_hamma_ball_throw(g); break;
            case 2u: hamma_hamma_ball_fly_out(g); break;
            case 4u: hamma_hamma_ball_return(g); break;
            case 6u: hamma_hamma_ball_wait_for_recall(g); break;
            case 8u: hamma_hamma_ball_fall(g); break;
            default: break;
            }
            if (obj8(g, OBJ_SUB_STATE) == 8u) {
                index = (uint8_t)g->y;
            } else {
                take_shot_hits(g);
                hurt_player_on_touch(g);
                index = (uint8_t)g->y;
            }
            g->y = index;
            return;
        }
        set_obj8(g, OBJ_STATE, 4u);
        set_obj8(g, OBJ_SUB_STATE, 4u);
        g->y = (uint8_t)g->y;
        return;
    }
    draw_on_screen(g);
    g->y = (uint8_t)second;
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: hamma_hamma_ball_throw(g); break;
    case 2u: hamma_hamma_ball_fly_out(g); break;
    case 4u: hamma_hamma_ball_return(g); break;
    case 6u: hamma_hamma_ball_wait_for_recall(g); break;
    case 8u: hamma_hamma_ball_fall(g); break;
    default: break;
    }
    if (obj8(g, OBJ_SUB_STATE) == 8u) {
        index = (uint8_t)g->y;
    } else {
        take_shot_hits(g);
        hurt_player_on_touch(g);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(hamma_hamma_ball_remove) {
    remove_enemy(g);
}

ROUTINE(hamma_hamma_ball_throw) {
    hamma_hamma_ball_aim(g);
    set_obj16(g, OBJ_X_SPEED, rom16(g, DIRECTION_X_SPEEDS + (uint8_t)((uint8_t)g->a << 2)) << 1);
    set_obj16(g, OBJ_Y_SPEED, rom16(g, DIRECTION_Y_SPEEDS + (uint8_t)((uint8_t)g->a << 2)) << 1);
    g->y = 2u;
    hamma_hamma_ball_spawn_chain_link(g);
    uint8_t index = 0u;
    if (!g->z) {
        index = 2u;
    } else {
        g->y = 1u;
        hamma_hamma_ball_spawn_chain_link(g);
        if (!g->z) {
            index = 1u;
        } else {
            g->y = 0u;
            hamma_hamma_ball_spawn_chain_link(g);
            if (!g->z) {
                index = 0u;
            } else {
                g->y = 3u;
                hamma_hamma_ball_spawn_chain_link(g);
                if (g->z) {
                    set_obj8(g, OBJ_SUB_STATE, 2u);
                    return;
                }
                index = 3u;
            }
        }
    }
    set_obj8(g, OBJ_SUB_STATE, 6u);
    g->y = index;
}

ROUTINE(hamma_hamma_ball_fly_out) {
    move_object(g);
    add_obj8(g, 0x34u, -1);
    if (obj8(g, 0x34u) == 0u) {
        set_obj8(g, OBJ_SUB_STATE, 6u);
    }
}

ROUTINE(hamma_hamma_ball_return) {
    move_object(g);
    uint16_t value = 0u;
    if (((uint16_t)(obj16(g, OBJ_X) - obj16(g, 0x37u)) & 0x8000u) == 0u) {
        value = obj16(g, OBJ_X) - obj16(g, 0x37u);
    } else {
        value = 0u - (obj16(g, OBJ_X) - obj16(g, 0x37u));
    }
    if ((int16_t)(value - 3u) < 0) {
        uint16_t value_2 = 0u;
        if (((uint16_t)(obj16(g, OBJ_Y) - obj16(g, 0x39u)) & 0x8000u) == 0u) {
            value_2 = obj16(g, OBJ_Y) - obj16(g, 0x39u);
        } else {
            value_2 = 0u - (obj16(g, OBJ_Y) - obj16(g, 0x39u));
        }
        if ((int16_t)(value_2 - 3u) < 0) {
            set_obj8(g, OBJ_STATE, 4u);
            set_obj8(g, OBJ_SUB_STATE, 4u);
        }
    }
}

ROUTINE(hamma_hamma_ball_wait_for_recall) {
    if (obj8(g, 0x36u) != 0u) {
        bool flag = false;
        if (((uint16_t)(0u - obj16(g, OBJ_X_SPEED)) & 0x8000u) == 0u) {
            flag = false;
        } else {
            flag = true;
        }
        set_obj16(g, OBJ_X_SPEED, ((uint16_t)(0u - obj16(g, OBJ_X_SPEED)) >> 1) | ((flag ? 1u : 0u) << 15));
        bool flag_2 = false;
        if (((uint16_t)(0u - obj16(g, OBJ_Y_SPEED)) & 0x8000u) == 0u) {
            flag_2 = false;
        } else {
            flag_2 = true;
        }
        set_obj16(g, OBJ_Y_SPEED, ((uint16_t)(0u - obj16(g, OBJ_Y_SPEED)) >> 1) | ((flag_2 ? 1u : 0u) << 15));
        set_obj8(g, OBJ_SUB_STATE, 4u);
    }
}

ROUTINE(hamma_hamma_ball_fall) {
    if (obj8(g, OBJ_VISIBLE) != 0u) {
        move_brake_both_signed(g);
        return;
    }
    set_obj8(g, OBJ_STATE, 4u);
    set_obj8(g, OBJ_SUB_STATE, 4u);
}

ROUTINE(hamma_hamma_ball_aim) {
    direction_to_player(g);
    if (((((uint8_t)g->a << 2) ^ obj8(g, OBJ_ATTR)) & 0x40u) != 0u) {
        set_obj8(g, 0x34u, 0x18u);
        return;
    }
    set_obj8(g, 0x34u, 0x0Eu);
    set_a8(g, (((obj8(g, OBJ_ATTR) ^ 0x40u) & 0x40u) >> 2) + 8u);
}

ROUTINE(hamma_hamma_ball_spawn_chain_link) {
    uint16_t second = g->y;
    find_effect_slot(g);
    uint16_t slot = g->x;
    bool flag = false;
    if (!g->z) {
        flag = g->z;
    } else {
        set_near8(g, slot, near8(g, slot) + 1u);
        set_near8(g, slot + OBJ_TYPE, 0x24u);
        set_near8(g, slot + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
        set_near8(g, slot + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
        set_near8(g, slot + OBJ_ATTR, obj8(g, OBJ_ATTR));
        set_near8(g, slot + OBJ_PARAM, 0u);
        if (obj8(g, 0x34u) != 0x18u) {
            set_near8(g, slot + OBJ_PARAM, 0x80u);
        }
        set_near8(g, slot + OBJ_PARAM, obj8(g, OBJ_PARAM) + near8(g, slot + OBJ_PARAM));
        hamma_hamma_ball_set_link_speed(g);
        set_near16(g, slot + OBJ_X, obj16(g, OBJ_X));
        set_near16(g, slot + OBJ_Y, obj16(g, OBJ_Y));
        set_near16(g, slot + OBJ_Y_ACCEL, g->dp);
        flag = true;
    }
    g->y = (uint8_t)second;
    g->z = flag;
}

ROUTINE(hamma_hamma_ball_set_link_speed) {
    if ((uint8_t)g->y == 0u) {
        bool flag = false;
        if ((obj16(g, OBJ_X_SPEED) & 0x8000u) == 0u) {
            flag = false;
        } else {
            flag = true;
        }
        bool flag_2 = false;
        if ((((obj16(g, OBJ_X_SPEED) >> 1) | ((flag ? 1u : 0u) << 15)) & 0x8000u) == 0u) {
            flag_2 = false;
        } else {
            flag_2 = true;
        }
        set_near16(g, g->x + OBJ_X_SPEED, (((obj16(g, OBJ_X_SPEED) >> 1) | ((flag ? 1u : 0u) << 15)) >> 1) | ((flag_2 ? 1u : 0u) << 15));
        bool flag_3 = false;
        if ((obj16(g, OBJ_Y_SPEED) & 0x8000u) == 0u) {
            flag_3 = false;
        } else {
            flag_3 = true;
        }
        bool flag_4 = false;
        if ((((obj16(g, OBJ_Y_SPEED) >> 1) | ((flag_3 ? 1u : 0u) << 15)) & 0x8000u) == 0u) {
            flag_4 = false;
        } else {
            flag_4 = true;
        }
        set_near16(g, g->x + OBJ_Y_SPEED, (((obj16(g, OBJ_Y_SPEED) >> 1) | ((flag_3 ? 1u : 0u) << 15)) >> 1) | ((flag_4 ? 1u : 0u) << 15));
    } else if ((uint8_t)g->y == 1u) {
        bool flag_5 = false;
        if ((obj16(g, OBJ_X_SPEED) & 0x8000u) == 0u) {
            flag_5 = false;
        } else {
            flag_5 = true;
        }
        set_near16(g, g->x + OBJ_X_SPEED, (obj16(g, OBJ_X_SPEED) >> 1) | ((flag_5 ? 1u : 0u) << 15));
        bool flag_6 = false;
        if ((obj16(g, OBJ_Y_SPEED) & 0x8000u) == 0u) {
            flag_6 = false;
        } else {
            flag_6 = true;
        }
        set_near16(g, g->x + OBJ_Y_SPEED, (obj16(g, OBJ_Y_SPEED) >> 1) | ((flag_6 ? 1u : 0u) << 15));
    } else {
        if ((uint8_t)g->y != 2u) {
            set_near16(g, g->x + OBJ_X_SPEED, 0u);
            set_near16(g, g->x + OBJ_Y_SPEED, 0u);
            return;
        }
        bool flag_7 = false;
        if ((obj16(g, OBJ_X_SPEED) & 0x8000u) == 0u) {
            flag_7 = false;
        } else {
            flag_7 = true;
        }
        set_obj16(g, 0x3Bu, (obj16(g, OBJ_X_SPEED) >> 1) | ((flag_7 ? 1u : 0u) << 15));
        bool flag_8 = false;
        if ((obj16(g, 0x3Bu) & 0x8000u) == 0u) {
            flag_8 = false;
        } else {
            flag_8 = true;
        }
        set_near16(g, g->x + OBJ_X_SPEED, ((obj16(g, 0x3Bu) >> 1) | ((flag_8 ? 1u : 0u) << 15)) + obj16(g, 0x3Bu));
        bool flag_9 = false;
        if ((obj16(g, OBJ_Y_SPEED) & 0x8000u) == 0u) {
            flag_9 = false;
        } else {
            flag_9 = true;
        }
        set_obj16(g, 0x3Bu, (obj16(g, OBJ_Y_SPEED) >> 1) | ((flag_9 ? 1u : 0u) << 15));
        bool flag_10 = false;
        if ((obj16(g, 0x3Bu) & 0x8000u) == 0u) {
            flag_10 = false;
        } else {
            flag_10 = true;
        }
        set_near16(g, g->x + OBJ_Y_SPEED, ((obj16(g, 0x3Bu) >> 1) | ((flag_10 ? 1u : 0u) << 15)) + obj16(g, 0x3Bu));
    }
}
