#include "helpers.h"

ROUTINE(update_charged_parasitic_bomb) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: charged_parasitic_bomb_start(g); break;
    case 2u: charged_parasitic_bomb_run(g); break;
    case 4u: charged_parasitic_bomb_deflected(g); break;
    case 6u:
    case 8u: charged_parasitic_bomb_hit(g); break;
    case 0x0Au: charged_parasitic_bomb_remove(g); break;
    default: break;
    }
}

ROUTINE(charged_parasitic_bomb_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_GROUP, 0xFFu);
    set_obj8(g, OBJ_TILE_BASE, 0u);
    set_obj8(g, OBJ_LAYER, 0u);
    set_obj8(g, 0x3Eu, 0u);
    add_obj8(g, OBJ_INVULNERABLE, 1);
    set_obj8(g, OBJ_ATTR, (ram8(g, WRAM_PLAYER_ATTR) & 0x70u) | 6u);
    set_obj8(g, OBJ_SPRITE_SET, 6u);
    set_obj8(g, OBJ_TILE_SET, 0xDCu);
    set_obj8(g, OBJ_TILE_SET + 1u, 0xDFu);
    uint8_t index_3 = 0u;
    if ((obj8(g, OBJ_PARAM) & 0x80u) != 0u) {
        add_ram8(g, WRAM_PLAYER_SHOT_COUNT, 1);
        add_ram8(g, WRAM_PLAYER_BIG_SHOT_COUNT, 1);
        add_ram8(g, WRAM_PLAYER_POD_COUNT, 1);
        set_obj8(g, OBJ_SUB_STATE, 0x0Cu);
        set_obj8(g, 0x38u, 0u);
        start_anim(g, 0x0Cu);
        place_shot_at_muzzle_long(g);
        uint16_t second = g->y;
        set_obj8(g, 0x37u, 0x0Au);
        set_a8(g, 0xF0u);
        negate_if_mirrored(g);
        set_obj8(g, OBJ_X_ACCEL, (uint8_t)g->a);
        set_obj8(g, OBJ_Y_ACCEL, 0u);
        g->a = 0xFD00u;
        negate_if_mirrored(g);
        set_obj16(g, OBJ_X_SPEED, g->a);
        set_obj16(g, OBJ_Y_SPEED, 0u);
        set_obj16(g, OBJ_HITBOX, (uint16_t)CHARGED_PARASITIC_BOMB_START_DATA_2);
        index_3 = second;
    } else {
        start_anim(g, 8u);
        uint8_t index = 0u;
        if ((obj8(g, OBJ_PARAM) & 0x40u) != 0u) {
            index = (uint8_t)g->y;
        } else {
            claim_shot_buffer(g);
            set_obj8(g, 0x38u, (uint8_t)g->a);
            set_obj8(g, 0x38u, obj8(g, 0x38u) | ((uint8_t)g->a << 4));
            index = (uint8_t)g->y;
        }
        uint8_t index_2 = 0u;
        if ((obj8(g, OBJ_PARAM) & 0x0Fu) != 0u) {
            index_2 = index;
        } else {
            g->y = index;
            load_frame_tiles(g);
            if ((obj8(g, OBJ_PARAM) & 0x40u) != 0u) {
                index_2 = (uint8_t)g->y;
            } else {
                set_ram8(g, WRAM_SHOT_BUFFERS_USED, ram8(g, WRAM_SHOT_BUFFERS_USED) | 0x10u);
                index_2 = (uint8_t)g->y;
            }
        }
        set_obj8(g, OBJ_PARAM, obj8(g, OBJ_PARAM) | 0x40u);
        uint8_t value = (obj8(g, OBJ_PARAM) & 0x0Fu) << 1;
        set_ram8(g, 0x1B800u + value, 0u);
        set_ram8(g, 0x1B801u + value, 0u);
        set_obj8(g, OBJ_HITBOX, 0x5Au);
        set_obj8(g, OBJ_HITBOX + 1u, 0xBAu);
        bomb_sight_place_at_player(g);
        index_3 = index_2;
    }
    g->y = index_3;
    draw_on_screen(g);
}

ROUTINE(charged_parasitic_bomb_run) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: bomb_sight_wait_for_target(g); break;
    case 2u: bomb_sight_fly_to_target(g); break;
    case 4u: bomb_sight_lock_on(g); break;
    case 6u: bomb_sight_fire(g); break;
    case 8u: bomb_sight_wait_for_bomb(g); break;
    case 0x0Au: bomb_sight_restart(g); break;
    case 0x0Cu: homing_bomb_slow_down(g); break;
    case 0x0Eu: homing_bomb_chase(g); break;
    default: break;
    }
}

ROUTINE(bomb_sight_wait_for_target) {
    uint16_t second = g->y;
    check_held_weapon_ended(g);
    if (g->c) {
        set_obj8(g, OBJ_STATE, 0x0Au);
        set_obj8(g, OBJ_SUB_STATE, 0u);
        return;
    }
    uint8_t index = 0u;
    if ((ram8(g, WRAM_SHOT_BUFFERS_USED) & (obj8(g, 0x38u) & 0xF0u)) == 0u) {
        index = second;
    } else {
        bomb_sight_find_target(g);
        if (!g->c) {
            index = (uint8_t)g->y;
        } else {
            add_obj8(g, OBJ_SUB_STATE, 1);
            add_obj8(g, OBJ_SUB_STATE, 1);
            set_obj8(g, 0x37u, 4u);
            bomb_aim_at_target(g);
            index = (uint8_t)g->y;
        }
    }
    bomb_sight_place_at_player(g);
    g->y = index;
    step_anim(g);
    draw_on_screen(g);
}

ROUTINE(bomb_sight_fly_to_target) {
    check_held_weapon_ended(g);
    if (obj8(g, 0x37u) != 0u) {
        add_obj8(g, 0x37u, -1);
        if (obj8(g, 0x37u) == 0u) {
            set_ram8(g, WRAM_SHOT_BUFFERS_USED, ram8(g, WRAM_SHOT_BUFFERS_USED) & ((obj8(g, 0x38u) & 0xF0u) ^ 0xFFu));
            uint8_t value = 0u;
            if ((obj8(g, 0x38u) & 0x80u) == 0u) {
                value = (obj8(g, 0x38u) & 0xF0u) << 1;
            } else {
                value = 0x10u;
            }
            set_ram8(g, WRAM_SHOT_BUFFERS_USED, ram8(g, WRAM_SHOT_BUFFERS_USED) | value);
        }
    }
    uint16_t value_7 = near16(g, obj16(g, OBJ_SPAWN_FLAG) + OBJ_X) - obj16(g, OBJ_X);
    uint16_t value_2 = 0u;
    if ((value_7 & 0x8000u) == 0u) {
        value_2 = value_7;
    } else {
        uint16_t value_6 = 0u - value_7;
        value_2 = value_6;
    }
    uint16_t index_2 = 0u;
    uint16_t y = 0u;
    if ((int16_t)(value_2 - 5u) >= 0) {
        uint16_t value_5 = near16(g, obj16(g, OBJ_SPAWN_FLAG) + OBJ_Y) - obj16(g, OBJ_Y);
        uint16_t value_3 = 0u;
        if ((value_5 & 0x8000u) == 0u) {
            value_3 = value_5;
        } else {
            uint16_t value_4 = 0u - value_5;
            value_3 = value_4;
        }
        if ((int16_t)(value_3 - 5u) >= 0) {
            step_anim(g);
            uint16_t index = 0u;
            if ((ram8(g, WRAM_FRAME_COUNTER) & 3u) != 0u) {
                index = g->y;
            } else {
                bomb_aim_at_target(g);
                index = g->y;
            }
            move_object(g);
            index_2 = index;
            if (obj8(g, OBJ_VISIBLE) != 0u) {
                g->y = (uint8_t)index_2;
                draw_on_screen(g);
                return;
            }
            set_obj8(g, 0x37u, 0x0Au);
            set_obj8(g, OBJ_SUB_STATE, 0x0Au);
            g->y = (uint8_t)index_2;
            return;
        }
    }
    set_obj16(g, OBJ_X, near16(g, obj16(g, OBJ_SPAWN_FLAG) + OBJ_X));
    y = near16(g, obj16(g, OBJ_SPAWN_FLAG) + OBJ_Y);
    set_obj16(g, OBJ_Y, y);
    set_obj8(g, 0x37u, 0x10u);
    add_obj8(g, OBJ_SUB_STATE, 1);
    add_obj8(g, OBJ_SUB_STATE, 1);
    g->a = (high_byte(y) << 8) | 0x0Au;
    set_anim(g);
    index_2 = g->y;
    if (obj8(g, OBJ_VISIBLE) != 0u) {
        g->y = (uint8_t)index_2;
        draw_on_screen(g);
        return;
    }
    set_obj8(g, 0x37u, 0x0Au);
    set_obj8(g, OBJ_SUB_STATE, 0x0Au);
    g->y = (uint8_t)index_2;
}

ROUTINE(bomb_sight_lock_on) {
    check_held_weapon_ended(g);
    uint8_t value = obj8(g, 0x37u);
    if (value != 0u) {
        add_obj8(g, 0x37u, -1);
        if (obj8(g, 0x37u) != 0u) {
            bomb_sight_stay_on_target(g);
            step_anim(g);
            if (obj8(g, OBJ_VISIBLE) != 0u) {
                g->y = (uint8_t)g->y;
                draw_on_screen(g);
                return;
            }
            set_obj8(g, 0x37u, 0x0Au);
            set_obj8(g, OBJ_SUB_STATE, 0x0Au);
            g->y = (uint8_t)g->y;
            return;
        }
    }
    set_a8(g, value);
    force_shoot_pose(g);
    if (!g->c) {
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_obj8(g, OBJ_SUB_STATE, 1);
    }
    bomb_sight_stay_on_target(g);
    step_anim(g);
    if (obj8(g, OBJ_VISIBLE) != 0u) {
        g->y = (uint8_t)g->y;
        draw_on_screen(g);
        return;
    }
    set_obj8(g, 0x37u, 0x0Au);
    set_obj8(g, OBJ_SUB_STATE, 0x0Au);
    g->y = (uint8_t)g->y;
}

ROUTINE(bomb_sight_fire) {
    check_held_weapon_ended(g);
    if ((int8_t)(ram8(g, WRAM_PLAYER_ANIM) - 0x49u) < 0) {
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_obj8(g, OBJ_SUB_STATE, 1);
        bomb_sight_spawn_bomb(g);
        set_a8(g, 4u);
        spend_weapon_energy_long(g);
    } else {
        set_obj8(g, OBJ_SUB_STATE, 4u);
    }
    bomb_sight_stay_on_target(g);
    step_anim(g);
    if (obj8(g, OBJ_VISIBLE) != 0u) {
        g->y = (uint8_t)g->y;
        draw_on_screen(g);
        return;
    }
    set_obj8(g, 0x37u, 0x0Au);
    set_obj8(g, OBJ_SUB_STATE, 0x0Au);
    g->y = (uint8_t)g->y;
}

ROUTINE(bomb_sight_wait_for_bomb) {
    check_held_weapon_ended(g);
    if (near8(g, obj16(g, 0x39u) + OBJ_STATE) != 0u && near8(g, obj16(g, 0x39u) + OBJ_STATE) != 2u) {
        set_obj8(g, 0x37u, 0x1Eu);
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_obj8(g, OBJ_SUB_STATE, 1);
        return;
    }
    bomb_sight_stay_on_target(g);
    step_anim(g);
    draw_on_screen(g);
}

ROUTINE(bomb_sight_restart) {
    if (obj8(g, 0x3Eu) == 0u) {
        check_held_weapon_ended(g);
        add_obj8(g, 0x37u, -1);
        if (obj8(g, 0x37u) != 0u) {
            return;
        }
        check_held_weapon_ended(g);
        if (!g->c) {
            set_obj8(g, OBJ_STATE, 0u);
            set_obj8(g, OBJ_SUB_STATE, 0u);
            return;
        }
    }
    set_obj8(g, OBJ_STATE, 0x0Au);
    set_obj8(g, OBJ_SUB_STATE, 0u);
}

ROUTINE(homing_bomb_slow_down) {
    uint16_t second = g->y;
    add_obj8(g, 0x37u, -1);
    uint8_t index = 0u;
    if (obj8(g, 0x37u) != 0u) {
        move_brake_both_signed(g);
        index = second;
    } else {
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_obj8(g, OBJ_SUB_STATE, 1);
        set_obj8(g, 0x37u, 0x78u);
        bomb_aim_at_target(g);
        index = (uint8_t)g->y;
    }
    g->y = index;
    step_anim(g);
    if (obj8(g, OBJ_VISIBLE) != 0u) {
        g->y = (uint8_t)g->y;
        draw_on_screen(g);
        return;
    }
    set_obj8(g, OBJ_STATE, 0x0Au);
    g->y = (uint8_t)g->y;
}

ROUTINE(homing_bomb_chase) {
    if (obj8(g, OBJ_INVULNERABLE) == 0u) {
        add_obj8(g, 0x37u, -1);
        if (obj8(g, 0x37u) == 0u) {
            spawn_explosion(g);
            set_obj8(g, OBJ_STATE, 0x0Au);
            return;
        }
    }
    if (near8(g, obj16(g, OBJ_SPAWN_FLAG) + OBJ_SUB_STATE) == 8u && near8(g, obj16(g, OBJ_SPAWN_FLAG) + OBJ_VISIBLE) != 0u) {
        g->x = obj16(g, OBJ_SPAWN_FLAG);
        check_overlap(g);
        if (g->c) {
            set_obj8(g, OBJ_INVULNERABLE, 0u);
        }
        if ((ram8(g, WRAM_FRAME_COUNTER) & 3u) == 0u) {
            bomb_aim_at_target(g);
        }
    }
    if ((obj8(g, OBJ_X_SPEED + 1u) & 0x80u) != 0u) {
        set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xBFu);
    } else {
        set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | 0x40u);
    }
    move_object(g);
    step_anim(g);
    if (obj8(g, OBJ_VISIBLE) != 0u) {
        g->y = (uint8_t)g->y;
        draw_on_screen(g);
        return;
    }
    set_obj8(g, OBJ_STATE, 0x0Au);
    g->y = (uint8_t)g->y;
}

ROUTINE(charged_parasitic_bomb_deflected) {
    uint16_t second = g->y;
    if (obj8(g, OBJ_SUB_STATE) == 0u) {
        set_obj8(g, OBJ_FRAME, 0x27u);
        set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | 0x80u);
        add_obj8(g, OBJ_SUB_STATE, 1);
        set_obj8(g, OBJ_X_SPEED, 0u);
        set_obj8(g, OBJ_X_SPEED + 1u, 0u);
        set_obj8(g, OBJ_Y_SPEED, 0u);
        set_obj8(g, OBJ_Y_SPEED + 1u, 0u);
        set_obj8(g, OBJ_X_ACCEL, 0u);
        set_obj8(g, OBJ_Y_ACCEL, 0x20u);
    }
    move_brake_both(g);
    if (obj8(g, OBJ_VISIBLE) != 0u) {
        g->y = (uint8_t)second;
        draw_on_screen(g);
        return;
    }
    set_obj8(g, OBJ_STATE, 0x0Au);
    g->y = (uint8_t)second;
}

ROUTINE(charged_parasitic_bomb_hit) {
    spawn_hit_spark(g);
    set_obj8(g, OBJ_STATE, 0x0Au);
}

ROUTINE(charged_parasitic_bomb_remove) {
    add_ram8(g, WRAM_PLAYER_SHOT_COUNT, -1);
    add_ram8(g, WRAM_PLAYER_BIG_SHOT_COUNT, -1);
    add_ram8(g, WRAM_PLAYER_POD_COUNT, -1);
    set_ram8(g, WRAM_SHOT_BUFFERS_USED, ram8(g, WRAM_SHOT_BUFFERS_USED) & (obj8(g, 0x38u) ^ 0xFFu));
    remove_enemy(g);
}

ROUTINE(check_drill_released) {
    if (ram8(g, WRAM_PLAYER_SUB_STATE) != 0x68u && ram8(g, WRAM_PLAYER_SUB_STATE) != 0x6Au) {
        check_held_weapon_ended(g);
        return;
    }
    add_obj8(g, 0x3Eu, 1);
    g->c = true;
}

ROUTINE(check_held_weapon_ended) {
    if (((ram8(g, WRAM_SUB_TANKS + 3u + ram8(g, WRAM_PLAYER_WEAPON)) & 0x3Fu) | ram8(g, WRAM_SUB_TANKS + 2u + ram8(g, WRAM_PLAYER_WEAPON))) != 0u && ram8(g, WRAM_PLAYER_SUB_STATE) != 0x2Cu && ram8(g, WRAM_PLAYER_SUB_STATE) != 0x1Eu && (ram8(g, WRAM_PLAYER_PAD_HELD + 1u) & 0x40u) != 0u) {
        g->c = false;
        return;
    }
    add_obj8(g, 0x3Eu, 1);
    g->c = true;
}

ROUTINE(bomb_sight_stay_on_target) {
    if (near8(g, obj16(g, OBJ_SPAWN_FLAG) + OBJ_STATE) != 2u) {
        set_obj8(g, 0x37u, 0x0Au);
        set_obj8(g, OBJ_SUB_STATE, 0x0Au);
    } else {
        set_obj16(g, OBJ_X, near16(g, obj16(g, OBJ_SPAWN_FLAG) + OBJ_X));
        set_obj16(g, OBJ_Y, near16(g, obj16(g, OBJ_SPAWN_FLAG) + OBJ_Y));
    }
}

ROUTINE(bomb_sight_place_at_player) {
    set_obj16(g, OBJ_X, rom16(g, BOMB_SIGHT_PLACE_AT_PLAYER_DATA + (uint8_t)((obj8(g, OBJ_PARAM) & 0x0Fu) << 2)) + ram16(g, WRAM_PLAYER_X));
    set_obj16(g, OBJ_Y, rom16(g, BOMB_SIGHT_PLACE_AT_PLAYER_DATA_2 + (uint8_t)((obj8(g, OBJ_PARAM) & 0x0Fu) << 2)) + ram16(g, WRAM_PLAYER_Y));
}

ROUTINE(bomb_aim_at_target) {
    set_ram16(g, 0u, obj16(g, OBJ_X));
    set_ram16(g, 2u, obj16(g, OBJ_Y));
    set_ram16(g, 4u, near16(g, obj16(g, OBJ_SPAWN_FLAG) + OBJ_X));
    set_ram16(g, 6u, near16(g, obj16(g, OBJ_SPAWN_FLAG) + OBJ_Y));
    direction_between(g);
    set_obj16(g, OBJ_X_SPEED, rom16(g, DIRECTION_X_SPEEDS + (uint16_t)((uint8_t)g->a << 2)) << 1);
    set_obj16(g, OBJ_Y_SPEED, rom16(g, DIRECTION_Y_SPEEDS + (uint16_t)((uint8_t)g->a << 2)) << 1);
}

ROUTINE(bomb_sight_spawn_bomb) {
    uint16_t second = g->y;
    find_shot_slot(g);
    if (g->z) {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, obj8(g, OBJ_TYPE));
        set_near8(g, g->x + OBJ_PARAM, obj8(g, OBJ_PARAM) | 0x80u);
        set_near8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR));
        set_near16(g, g->x + OBJ_SPAWN_FLAG, g->dp);
        set_obj16(g, 0x39u, g->x);
    }
    g->y = (uint8_t)second;
}

ROUTINE(bomb_sight_find_target) {
    set_obj16(g, 0x3Cu, 0u);
    set_ram16(g, 0u, obj8(g, OBJ_TYPE));
    uint16_t index = 0x0D18u;
    bool leaving = false;
    do {
        set_ram16(g, 2u, index);
        uint16_t index_2 = 8u;
        leaving = false;
        for (;;) {
            if (((uint16_t)(index_2 - 2u) & 0x8000u) != 0u) {
                if (near8(g, index) != 0u && near8(g, index + OBJ_VISIBLE) != 0u && near8(g, index + OBJ_STATE) == 2u && near8(g, index + OBJ_INVULNERABLE) == 0u && rom8(g, SHOT_DAMAGE_TABLE + (uint16_t)(rom16(g, SHOT_DAMAGE_TABLE + (uint16_t)(near8(g, index + OBJ_WEAKNESS) << 1)) + ram16(g, 0u))) != 0u) {
                    set_ram16(g, 0x1B808u + obj16(g, 0x3Cu), index);
                    add_obj16(g, 0x3Cu, 1);
                    add_obj16(g, 0x3Cu, 1);
                }
            } else {
                index_2 = index_2 - 2u;
                if (ram16(g, 0x1B800u + index_2) == 0u || ram16(g, 0x1B800u + index_2) != ram16(g, 2u)) {
                    continue;
                }
            }
            if ((uint16_t)(index + 0x0040u) >= 0x10D8u) {
                leaving = true;
                break;
            }
            index = index + 0x0040u;
            break;
        }
    } while (!leaving);
    if (obj16(g, 0x3Cu) == 0u) {
        g->y = index;
        g->c = false;
        return;
    }
    set_ram16(g, 0x10u, 0u);
    set_ram16(g, 0u, 0x7FFFu);
    set_ram16(g, 2u, 0x7FFFu);
    uint16_t index_3 = 0u;
    uint16_t index_4 = 0u;
    uint16_t index_5 = 0u;
    uint16_t value = 0u;
    uint16_t value_2 = 0u;
    uint16_t value_3 = 0u;
    uint16_t value_5 = 0u;
    for (;;) {
        uint16_t value_4 = near16(g, ram16(g, 0x1B808u + index_3) + OBJ_X) - obj16(g, OBJ_X);
        if ((value_4 & 0x8000u) == 0u) {
            value = value_4;
        } else {
            value_3 = 0u - value_4;
            value = value_3;
        }
        set_ram16(g, 4u, value);
        uint16_t value_6 = near16(g, ram16(g, 0x1B808u + index_3) + OBJ_Y) - obj16(g, OBJ_Y);
        if ((value_6 & 0x8000u) == 0u) {
            value_2 = value_6;
        } else {
            value_5 = 0u - value_6;
            value_2 = value_5;
        }
        set_ram16(g, 6u, value_2);
        if (((uint16_t)(ram16(g, 4u) - ram16(g, 0u)) & 0x8000u) != 0u) {
            index_5 = index_4;
        } else if (((uint16_t)(ram16(g, 6u) - ram16(g, 2u)) & 0x8000u) != 0u) {
            index_5 = index_4;
        } else {
            set_ram16(g, 2u, ram16(g, 6u));
            set_ram16(g, 0u, ram16(g, 4u));
            index_5 = ram16(g, 0x1B808u + index_3);
        }
        add_ram16(g, 0x10u, 1);
        add_ram16(g, 0x10u, 1);
        if (((uint16_t)(ram16(g, 0x10u) - obj16(g, 0x3Cu)) & 0x8000u) == 0u) {
            break;
        }
        index_3 = ram16(g, 0x10u);
        index_4 = index_5;
    }
    set_obj16(g, OBJ_SPAWN_FLAG, ram16(g, 0x1B808u + index_5));
    set_ram16(g, 0x1B800u + (uint16_t)((obj8(g, OBJ_PARAM) & 0x0Fu) << 1), obj16(g, OBJ_SPAWN_FLAG));
    g->y = index_5;
    g->c = true;
}

ROUTINE(check_keep_holding_charge) {
    uint16_t second = g->y;
    bool flag = false;
    if ((ram8(g, WRAM_PLAYER_PAD_HELD + 1u) & 0x40u) == 0u) {
        flag = g->c;
    } else if (ram8(g, WRAM_PLAYER_SUB_STATE) == 0x16u) {
        flag = ram8(g, WRAM_PLAYER_SUB_STATE) >= 0x16u;
    } else if (ram8(g, WRAM_PLAYER_SUB_STATE) == 0x0Eu) {
        flag = ram8(g, WRAM_PLAYER_SUB_STATE) >= 0x0Eu;
    } else if (ram8(g, WRAM_PLAYER_SUB_STATE) == 0x0Cu) {
        flag = ram8(g, WRAM_PLAYER_SUB_STATE) >= 0x0Cu;
    } else if (ram8(g, WRAM_PLAYER_SUB_STATE) == 0x1Au) {
        flag = ram8(g, WRAM_PLAYER_SUB_STATE) >= 0x1Au;
    } else if (ram8(g, WRAM_PLAYER_SUB_STATE) == 0x1Cu) {
        flag = ram8(g, WRAM_PLAYER_SUB_STATE) >= 0x1Cu;
    } else if (ram8(g, WRAM_PLAYER_SUB_STATE) == 0x1Eu) {
        flag = ram8(g, WRAM_PLAYER_SUB_STATE) >= 0x1Eu;
    } else if (ram8(g, WRAM_PLAYER_SUB_STATE) == 0x24u) {
        flag = ram8(g, WRAM_PLAYER_SUB_STATE) >= 0x24u;
    } else if (ram8(g, WRAM_PLAYER_SUB_STATE) == 0x2Cu) {
        flag = ram8(g, WRAM_PLAYER_SUB_STATE) >= 0x2Cu;
    } else {
        if (ram8(g, WRAM_PLAYER_SUB_STATE) != 0x30u) {
            g->c = ram8(g, WRAM_PLAYER_SUB_STATE) >= 0x3Au;
            g->z = ram8(g, WRAM_PLAYER_SUB_STATE) == 0x3Au;
            return;
        }
        flag = ram8(g, WRAM_PLAYER_SUB_STATE) >= 0x30u;
    }
    drop_charge(g);
    g->y = (uint8_t)second;
    g->c = flag;
    g->z = true;
}

ROUTINE(drop_charge) {
    set_ram8(g, WRAM_PLAYER_CHARGE_STATE, 0u);
    set_ram8(g, WRAM_PLAYER_CHARGE_FLASH_TIMER, 0u);
    set_ram8(g, WRAM_PLAYER_CHARGE_FLASH_LEVEL, 0u);
    set_ram8(g, WRAM_PLAYER_SECOND_SHOT_READY, 0u);
    play_sound_centred(g, 3u);
}

ROUTINE(check_keep_holding_charge_long) {
    check_keep_holding_charge(g);
}
