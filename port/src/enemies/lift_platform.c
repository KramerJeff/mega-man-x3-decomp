#include "helpers.h"

ROUTINE(update_lift_platform) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: lift_platform_start(g); break;
    case 2u: lift_platform_run(g); break;
    case 4u: lift_platform_remove(g); break;
    case 6u: lift_platform_ignore_catch(g); break;
    case 8u: lift_platform_resume(g); break;
    case 0x0Au: lift_platform_stunned(g); break;
    default: break;
    }
}

ROUTINE(lift_platform_start) {
    init_object(g);
    set_obj8(g, OBJ_LAYER, 6u);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 4u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj16(g, OBJ_X_SPEED, 0u);
    uint16_t value = 0u;
    if (ram8(g, WRAM_STAGE) != 1u) {
        value = (uint16_t)LIFT_PLATFORM_START_DATA;
    } else {
        value = (uint16_t)LIFT_PLATFORM_START_DATA_2;
    }
    set_obj16(g, OBJ_HITBOX, value);
    set_obj16(g, 0x37u, obj16(g, OBJ_Y));
    set_obj8(g, OBJ_X_ACCEL, 0u);
    set_obj8(g, OBJ_Y_ACCEL, 0u);
    set_obj8(g, 0x36u, 0u);
    if ((obj8(g, OBJ_PARAM) & 0x80u) != 0u) {
        set_obj8(g, 0x35u, 1u);
        g->a = (obj8(g, OBJ_Y + 1u) << 8) | 1u;
        set_anim(g);
        return;
    }
    set_obj8(g, 0x35u, 0u);
    g->a = (obj8(g, OBJ_Y + 1u) << 8) | 0u;
    set_anim(g);
}

ROUTINE(lift_platform_ignore_catch) {
    set_obj8(g, OBJ_STATE, 2u);
    lift_platform_run(g);
}

ROUTINE(lift_platform_resume) {
    set_obj8(g, OBJ_STATE, 2u);
    lift_platform_run(g);
}

ROUTINE(lift_platform_stunned) {
    run_enemy_stun(g);
}

ROUTINE(lift_platform_run) {
    draw_on_screen(g);
    check_far_off_screen(g);
    if (!g->c) {
        switch (obj8(g, OBJ_SUB_STATE)) {
        case 0u: lift_platform_rise(g); break;
        case 2u: lift_platform_descend(g); break;
        case 4u: lift_platform_wait_for_rider(g); break;
        default: break;
        }
        return;
    }
    set_obj8(g, OBJ_STATE, 4u);
    set_obj8(g, OBJ_SUB_STATE, 4u);
}

ROUTINE(lift_platform_die_unused) {
    set_obj8(g, OBJ_STATE, 4u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
}

ROUTINE(lift_platform_remove) {
    set_obj8(g, 0x3Eu, 0u);
    remove_and_respawn(g);
}

ROUTINE(lift_platform_wait_for_rider) {
    set_obj8(g, OBJ_CONTACT, 0x80u);
    set_a8(g, 0x80u);
    push_player_out(g);
    set_obj8(g, 0x39u, obj8(g, OBJ_CONTACT));
    set_obj8(g, OBJ_CONTACT, obj8(g, OBJ_CONTACT) & 0xFEu);
    push_vehicle_out(g);
    uint16_t second_2 = g->y;
    uint8_t index = 0u;
    uint16_t second = 0u;
    uint8_t value = 0u;
    uint8_t value_2 = 0u;
    if ((obj8(g, OBJ_PARAM) & 0x7Fu) == 4u) {
        if (obj8(g, 0x35u) == 0u) {
            add_obj8(g, 0x36u, -1);
        } else {
            lift_platform_count_weapons(g);
            if ((int8_t)((uint8_t)g->a - 2u) >= 0 && (uint8_t)g->a != 8u && (ram8(g, WRAM_RIVALS_BEATEN) & 0x30u) == 0u) {
                if (obj8(g, 0x36u) == 0u) {
                    if ((obj8(g, OBJ_CONTACT) & 1u) == 0u && (obj8(g, 0x39u) & 1u) == 0u) {
                        index = second_2;
                    } else {
                        set_obj8(g, OBJ_SUB_STATE, 0u);
                        set_obj16(g, OBJ_Y_SPEED, 0x00F0u);
                        if (obj8(g, 0x35u) == 0u) {
                            value = 2u;
                            value_2 = obj8(g, 0x35u);
                        } else {
                            set_obj8(g, OBJ_SUB_STATE, 2u);
                            set_obj16(g, OBJ_Y_SPEED, 0u - obj16(g, OBJ_Y_SPEED));
                            value = 3u;
                            value_2 = high_byte(obj16(g, OBJ_Y_SPEED));
                        }
                        g->a = (value_2 << 8) | value;
                        set_anim(g);
                        second = g->y;
                        lift_platform_spawn_jet(g);
                        index = second;
                    }
                    carry_player(g);
                    g->y = index;
                    carry_vehicle_and_collide(g);
                    return;
                }
                add_obj8(g, 0x36u, -1);
            }
        }
        return;
    }
    if (obj8(g, 0x36u) != 0u) {
        add_obj8(g, 0x36u, -1);
        return;
    }
    if ((obj8(g, OBJ_CONTACT) & 1u) == 0u && (obj8(g, 0x39u) & 1u) == 0u) {
        index = second_2;
    } else {
        set_obj8(g, OBJ_SUB_STATE, 0u);
        set_obj16(g, OBJ_Y_SPEED, 0x00F0u);
        if (obj8(g, 0x35u) == 0u) {
            value = 2u;
            value_2 = obj8(g, 0x35u);
        } else {
            set_obj8(g, OBJ_SUB_STATE, 2u);
            set_obj16(g, OBJ_Y_SPEED, 0u - obj16(g, OBJ_Y_SPEED));
            value = 3u;
            value_2 = high_byte(obj16(g, OBJ_Y_SPEED));
        }
        g->a = (value_2 << 8) | value;
        set_anim(g);
        second = g->y;
        lift_platform_spawn_jet(g);
        index = second;
    }
    carry_player(g);
    g->y = index;
    carry_vehicle_and_collide(g);
}

ROUTINE(lift_platform_rise) {
    uint8_t value = 0u;
    if ((obj8(g, OBJ_PARAM) & 0x80u) != 0u) {
        if (((uint16_t)(obj16(g, OBJ_Y) - obj16(g, 0x37u)) & 0x8000u) != 0u) {
            value = high_byte((uint16_t)(obj16(g, OBJ_Y) - obj16(g, 0x37u)));
            set_obj8(g, OBJ_CONTACT, 0x80u);
            g->a = (value << 8) | 0x80u;
            push_vehicle_out(g);
            set_obj8(g, 0x39u, obj8(g, OBJ_CONTACT));
            set_a8(g, obj8(g, OBJ_CONTACT));
            push_player_out(g);
            if ((obj8(g, OBJ_CONTACT) & 1u) != 0u || (obj8(g, 0x39u) & 1u) != 0u) {
                carry_player(g);
                carry_vehicle_and_collide(g);
            }
            set_obj8(g, 0x35u, 1u);
            set_obj8(g, 0x36u, 0x90u);
            start_anim(g, 1u);
            set_obj8(g, OBJ_SUB_STATE, 4u);
            set_obj16(g, 0x3Eu, 0u);
            return;
        }
    } else {
        uint16_t value_2 = (obj16(g, 0x37u) - obj16(g, OBJ_Y)) - rom16(g, LIFT_PLATFORM_RISE_DATA + (uint8_t)((obj8(g, OBJ_PARAM) & 0x7Fu) << 1));
        if ((value_2 & 0x8000u) == 0u) {
            value = high_byte(value_2);
            set_obj8(g, OBJ_CONTACT, 0x80u);
            g->a = (value << 8) | 0x80u;
            push_vehicle_out(g);
            set_obj8(g, 0x39u, obj8(g, OBJ_CONTACT));
            set_a8(g, obj8(g, OBJ_CONTACT));
            push_player_out(g);
            if ((obj8(g, OBJ_CONTACT) & 1u) != 0u || (obj8(g, 0x39u) & 1u) != 0u) {
                carry_player(g);
                carry_vehicle_and_collide(g);
            }
            set_obj8(g, 0x35u, 1u);
            set_obj8(g, 0x36u, 0x90u);
            start_anim(g, 1u);
            set_obj8(g, OBJ_SUB_STATE, 4u);
            set_obj16(g, 0x3Eu, 0u);
            return;
        }
    }
    set_obj8(g, OBJ_CONTACT, 0x80u);
    push_vehicle_out(g);
    set_obj8(g, 0x39u, obj8(g, OBJ_CONTACT));
    set_a8(g, obj8(g, OBJ_CONTACT));
    push_player_out(g);
    uint8_t index = 0u;
    if ((obj8(g, OBJ_CONTACT) & 1u) == 0u && (obj8(g, 0x39u) & 1u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        carry_player(g);
        carry_vehicle_and_collide(g);
        index = (uint8_t)g->y;
    }
    move_object(g);
    g->y = index;
}

ROUTINE(lift_platform_descend) {
    uint8_t value = 0u;
    uint8_t value_2 = 0u;
    if ((obj8(g, OBJ_PARAM) & 0x80u) != 0u) {
        uint16_t value_3 = (obj16(g, 0x37u) - obj16(g, OBJ_Y)) - rom16(g, LIFT_PLATFORM_RISE_DATA + (uint8_t)((obj8(g, OBJ_PARAM) & 0x7Fu) << 1));
        if ((value_3 & 0x8000u) != 0u) {
            value = high_byte(value_3);
            set_obj8(g, OBJ_CONTACT, 0x80u);
            g->a = (value << 8) | 0x80u;
            push_vehicle_out(g);
            set_obj8(g, 0x39u, obj8(g, OBJ_CONTACT));
            set_a8(g, obj8(g, OBJ_CONTACT));
            push_player_out(g);
            if ((obj8(g, OBJ_CONTACT) & 1u) != 0u || (obj8(g, 0x39u) & 1u) != 0u) {
                carry_player(g);
                carry_vehicle_and_collide(g);
            }
            set_obj8(g, 0x35u, 0u);
            set_obj8(g, 0x36u, 0x90u);
            if ((obj8(g, OBJ_PARAM) & 0x80u) != 0u) {
                value_2 = 1u;
            } else {
                value_2 = 0u;
            }
            start_anim(g, value_2);
            set_obj8(g, OBJ_SUB_STATE, 4u);
            set_obj16(g, 0x3Eu, 0u);
            return;
        }
    } else if (((uint16_t)(obj16(g, OBJ_Y) - obj16(g, 0x37u)) & 0x8000u) == 0u) {
        value = high_byte((uint16_t)(obj16(g, OBJ_Y) - obj16(g, 0x37u)));
        set_obj8(g, OBJ_CONTACT, 0x80u);
        g->a = (value << 8) | 0x80u;
        push_vehicle_out(g);
        set_obj8(g, 0x39u, obj8(g, OBJ_CONTACT));
        set_a8(g, obj8(g, OBJ_CONTACT));
        push_player_out(g);
        if ((obj8(g, OBJ_CONTACT) & 1u) != 0u || (obj8(g, 0x39u) & 1u) != 0u) {
            carry_player(g);
            carry_vehicle_and_collide(g);
        }
        set_obj8(g, 0x35u, 0u);
        set_obj8(g, 0x36u, 0x90u);
        if ((obj8(g, OBJ_PARAM) & 0x80u) != 0u) {
            value_2 = 1u;
        } else {
            value_2 = 0u;
        }
        start_anim(g, value_2);
        set_obj8(g, OBJ_SUB_STATE, 4u);
        set_obj16(g, 0x3Eu, 0u);
        return;
    }
    set_obj8(g, OBJ_CONTACT, 0x80u);
    push_vehicle_out(g);
    set_obj8(g, 0x39u, obj8(g, OBJ_CONTACT));
    set_a8(g, obj8(g, OBJ_CONTACT));
    push_player_out(g);
    uint16_t second = g->y;
    move_object(g);
    uint8_t index = 0u;
    if ((obj8(g, OBJ_CONTACT) & 1u) == 0u && (obj8(g, 0x39u) & 1u) == 0u) {
        index = second;
    } else {
        carry_player(g);
        carry_vehicle_and_collide(g);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(lift_platform_spawn_jet) {
    uint16_t second = g->y;
    find_effect_slot(g);
    if (g->z) {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x1Eu);
        set_near8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
        set_near8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR));
        set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
        set_near8(g, g->x + OBJ_LAYER, 4u);
        set_near8(g, g->x + OBJ_Y_ACCEL, (obj8(g, OBJ_SUB_STATE) >> 1) + 4u);
        set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X));
        set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y));
        set_near16(g, g->x + OBJ_X_SPEED + 1u, g->dp);
        set_obj16(g, 0x3Eu, g->x);
    }
    g->y = (uint8_t)second;
}

ROUTINE(lift_platform_count_weapons) {
    uint8_t value = 0u;
    uint8_t index = 0x0Eu;
    uint8_t index_2 = (uint8_t)g->y;
    uint8_t index_3 = 0u;
    uint8_t value_2 = 0u;
    for (;;) {
        if ((ram8(g, WRAM_WEAPON_ENERGY + index) & 0x40u) == 0u) {
            value_2 = value;
            index_3 = index_2;
        } else {
            value_2 = value + 1u;
            index_3 = index_2;
        }
        index = index - 2u;
        if ((index & 0x80u) != 0u) {
            break;
        }
        value = value_2;
        index_2 = index_3;
    }
    set_a8(g, value_2);
    g->y = index_3;
}
