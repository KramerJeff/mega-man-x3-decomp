#include "helpers.h"

ROUTINE(update_latched_bomb) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: latched_bomb_start(g); break;
    case 2u: latched_bomb_run(g); break;
    case 4u:
    case 6u:
    case 8u: latched_bomb_end(g); break;
    case 0x0Au: parasitic_bomb_remove(g); break;
    default: break;
    }
}

ROUTINE(latched_bomb_start) {
    uint16_t second = g->y;
    add_obj8(g, OBJ_STATE, 1);
    add_obj8(g, OBJ_STATE, 1);
    find_shot_effect_slot(g);
    uint16_t index = 0u;
    uint16_t value = 0u;
    if (!g->z) {
        value = g->a;
        index = second;
    } else {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 3u);
        set_near8(g, g->x + OBJ_PARAM, obj8(g, OBJ_STEP));
        uint16_t value_2 = (high_byte(g->a) << 8) | ((uint8_t)(obj8(g, OBJ_STEP) - 2u) >> 1);
        set_obj8(g, 0x37u, rom8(g, LATCHED_BOMB_START_DATA + value_2));
        set_obj8(g, 0x3Eu, 0u);
        set_near16(g, g->x + OBJ_SPAWN_FLAG, g->dp);
        value = g->dp;
        index = value_2;
    }
    g->a = value;
    g->y = (uint8_t)index;
    latched_bomb_run(g);
}

ROUTINE(latched_bomb_run) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: latched_bomb_take_hold(g); break;
    case 2u: latched_bomb_carry_enemy(g); break;
    case 4u: latched_bomb_hold_enemy(g); break;
    case 6u: latched_bomb_push_enemy(g); break;
    default: break;
    }
}

ROUTINE(latched_bomb_take_hold) {
    step_anim(g);
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, OBJ_INVULNERABLE, 0u);
        set_obj8(g, OBJ_SUB_STATE, obj8(g, OBJ_STEP));
        set_obj8(g, OBJ_STEP, 0u);
        set_obj8(g, OBJ_X_ACCEL, 0u);
        set_obj8(g, OBJ_Y_ACCEL, 0u);
        set_obj8(g, OBJ_Y_SPEED, 0u);
        set_obj8(g, OBJ_Y_SPEED + 1u, 0u);
        if (obj8(g, OBJ_SUB_STATE) != 6u) {
            set_obj8(g, OBJ_X_SPEED, 0u);
            set_obj8(g, OBJ_X_SPEED + 1u, 0u);
        }
        start_anim(g, 2u);
        set_obj8(g, OBJ_HITBOX, 0x2Fu);
        set_obj8(g, OBJ_HITBOX + 1u, 0xB9u);
        index = (uint8_t)g->y;
    }
    if (obj8(g, OBJ_VISIBLE) != 0u) {
        g->y = index;
        draw_on_screen(g);
        return;
    }
    set_obj8(g, OBJ_STATE, 0x0Au);
    g->y = index;
}

ROUTINE(latched_bomb_carry_enemy) {
    add_obj8(g, 0x37u, 1);
    if (obj8(g, 0x37u) >= 0xB4u) {
        latched_bomb_end(g);
        return;
    }
    uint8_t index = 0u;
    uint8_t index_2 = 0u;
    if (obj8(g, OBJ_STEP) == 0u) {
        if ((obj8(g, 0x37u) & 3u) != 0u) {
            index_2 = (uint8_t)g->y;
            move_object(g);
            g->y = index_2;
            step_anim(g);
            index = (uint8_t)g->y;
        } else {
            latched_bomb_find_target(g);
            if (g->c) {
                set_obj16(g, 0x3Au, g->a);
                add_obj8(g, OBJ_STEP, 1);
                set_ram16(g, 0u, obj16(g, OBJ_X));
                set_ram16(g, 2u, obj16(g, OBJ_Y));
                set_ram16(g, 4u, near16(g, obj16(g, 0x3Au) + OBJ_X));
                set_ram16(g, 6u, near16(g, obj16(g, 0x3Au) + OBJ_Y));
                direction_between(g);
                set_obj16(g, OBJ_X_SPEED, rom16(g, DIRECTION_X_SPEEDS + (uint16_t)((uint8_t)g->a << 2)) << 1);
                set_obj16(g, OBJ_Y_SPEED, rom16(g, DIRECTION_Y_SPEEDS + (uint16_t)((uint8_t)g->a << 2)) << 1);
                index_2 = (uint8_t)g->y;
                move_object(g);
                g->y = index_2;
                step_anim(g);
                index = (uint8_t)g->y;
            } else {
                set_obj8(g, 0x3Eu, (obj8(g, 0x3Eu) + 1u) & 0x1Fu);
                uint16_t value_4 = rom16(g, SLOW_DIRECTION_X_SPEEDS + (uint8_t)(obj8(g, 0x3Eu) << 2)) >> 1;
                uint16_t value = 0u;
                if ((value_4 & 0x4000u) == 0u) {
                    value = value_4;
                } else {
                    uint16_t value_3 = value_4 | 0x8000u;
                    value = value_3;
                }
                set_obj16(g, OBJ_X_SPEED, value);
                uint16_t value_6 = rom16(g, SLOW_DIRECTION_Y_SPEEDS + (uint8_t)(obj8(g, 0x3Eu) << 2)) >> 1;
                uint16_t value_2 = 0u;
                if ((value_6 & 0x4000u) == 0u) {
                    value_2 = value_6;
                } else {
                    uint16_t value_5 = value_6 | 0x8000u;
                    value_2 = value_5;
                }
                set_obj16(g, OBJ_Y_SPEED, value_2);
                index = (uint8_t)g->y;
            }
        }
        if (obj8(g, OBJ_VISIBLE) != 0u) {
            g->y = index;
            draw_on_screen(g);
            return;
        }
        set_obj8(g, OBJ_STATE, 0x0Au);
        g->y = index;
        return;
    }
    if ((obj8(g, 0x37u) & 3u) != 0u) {
        index_2 = (uint8_t)g->y;
        move_object(g);
        g->y = index_2;
        step_anim(g);
        index = (uint8_t)g->y;
        if (obj8(g, OBJ_VISIBLE) != 0u) {
            g->y = index;
            draw_on_screen(g);
            return;
        }
        set_obj8(g, OBJ_STATE, 0x0Au);
        g->y = index;
        return;
    }
    set_ram16(g, 0u, obj16(g, OBJ_X));
    set_ram16(g, 2u, obj16(g, OBJ_Y));
    set_ram16(g, 4u, near16(g, obj16(g, 0x3Au) + OBJ_X));
    set_ram16(g, 6u, near16(g, obj16(g, 0x3Au) + OBJ_Y));
    direction_between(g);
    set_obj16(g, OBJ_X_SPEED, rom16(g, DIRECTION_X_SPEEDS + (uint16_t)((uint8_t)g->a << 2)) << 1);
    set_obj16(g, OBJ_Y_SPEED, rom16(g, DIRECTION_Y_SPEEDS + (uint16_t)((uint8_t)g->a << 2)) << 1);
    index_2 = (uint8_t)g->y;
    move_object(g);
    g->y = index_2;
    step_anim(g);
    index = (uint8_t)g->y;
    if (obj8(g, OBJ_VISIBLE) != 0u) {
        g->y = index;
        draw_on_screen(g);
        return;
    }
    set_obj8(g, OBJ_STATE, 0x0Au);
    g->y = index;
}

ROUTINE(latched_bomb_hold_enemy) {
    uint8_t index = 0u;
    if (obj8(g, OBJ_STEP) != 0u) {
        add_obj8(g, 0x37u, -1);
        if (obj8(g, 0x37u) == 0u) {
            latched_bomb_end(g);
            return;
        }
        step_anim(g);
        index = (uint8_t)g->y;
    } else {
        add_obj8(g, OBJ_STEP, 1);
        set_obj8(g, OBJ_HITBOX, 0x2Fu);
        set_obj8(g, OBJ_HITBOX + 1u, 0xB9u);
        step_anim(g);
        index = (uint8_t)g->y;
    }
    if (obj8(g, OBJ_VISIBLE) != 0u) {
        g->y = index;
        draw_on_screen(g);
        return;
    }
    set_obj8(g, OBJ_STATE, 0x0Au);
    g->y = index;
}

ROUTINE(latched_bomb_push_enemy) {
    if ((near8(g, obj16(g, 0x38u) + OBJ_HITBOX + 1u) & 0x80u) != 0u) {
        set_obj8(g, OBJ_HITBOX + 1u, near8(g, obj16(g, 0x38u) + OBJ_HITBOX + 1u));
        set_obj8(g, OBJ_HITBOX, near8(g, obj16(g, 0x38u) + OBJ_HITBOX));
    }
    add_obj8(g, 0x37u, -1);
    if (obj8(g, 0x37u) != 0u) {
        set_obj8(g, OBJ_Y_ACCEL, 0x20u);
        move_brake_both(g);
        collide_terrain(g);
        if ((obj8(g, OBJ_TERRAIN_TOUCH) & 3u) == 0u) {
            if ((obj8(g, OBJ_TERRAIN_TOUCH) & 4u) != 0u) {
                set_obj8(g, OBJ_Y_SPEED, 0u);
                set_obj8(g, OBJ_Y_SPEED + 1u, 0u);
            }
            set_obj8(g, OBJ_HITBOX, 0x2Fu);
            set_obj8(g, OBJ_HITBOX + 1u, 0xB9u);
            step_anim(g);
            if (obj8(g, OBJ_VISIBLE) != 0u) {
                g->y = (uint8_t)g->y;
                draw_on_screen(g);
                return;
            }
            set_obj8(g, OBJ_STATE, 0x0Au);
            g->y = (uint8_t)g->y;
            return;
        }
    }
    latched_bomb_end(g);
}

ROUTINE(latched_bomb_find_target) {
    set_obj16(g, 0x3Cu, 0u);
    set_ram16(g, 0u, obj8(g, OBJ_TYPE));
    uint16_t index = 0x0D18u;
    for (;;) {
        if (index != obj16(g, 0x38u) && near8(g, index) != 0u && near8(g, index + OBJ_VISIBLE) != 0u && near8(g, index + OBJ_STATE) == 2u && rom8(g, SHOT_DAMAGE_TABLE + (uint16_t)(rom16(g, SHOT_DAMAGE_TABLE + (uint16_t)(near8(g, index + OBJ_WEAKNESS) << 1)) + ram16(g, 0u))) != 0u) {
            set_ram16(g, 0x1B800u + obj16(g, 0x3Cu), index);
            add_obj16(g, 0x3Cu, 1);
            add_obj16(g, 0x3Cu, 1);
        }
        if ((uint16_t)(index + 0x0040u) >= 0x10D8u) {
            break;
        }
        index = index + 0x0040u;
    }
    if (obj16(g, 0x3Cu) == 0u) {
        g->a = obj16(g, 0x3Cu);
        g->y = index;
        g->c = false;
        return;
    }
    set_ram16(g, 0x10u, 0u);
    set_ram16(g, 0u, 0x7FFFu);
    set_ram16(g, 2u, 0x7FFFu);
    uint16_t index_2 = 0u;
    uint16_t index_3 = 0u;
    uint16_t index_4 = 0u;
    uint16_t value = 0u;
    uint16_t value_2 = 0u;
    uint16_t value_3 = 0u;
    uint16_t value_5 = 0u;
    for (;;) {
        uint16_t value_4 = near16(g, ram16(g, 0x1B800u + index_2) + OBJ_X) - obj16(g, OBJ_X);
        if ((value_4 & 0x8000u) == 0u) {
            value = value_4;
        } else {
            value_3 = 0u - value_4;
            value = value_3;
        }
        set_ram16(g, 4u, value);
        uint16_t value_6 = near16(g, ram16(g, 0x1B800u + index_2) + OBJ_Y) - obj16(g, OBJ_Y);
        if ((value_6 & 0x8000u) == 0u) {
            value_2 = value_6;
        } else {
            value_5 = 0u - value_6;
            value_2 = value_5;
        }
        set_ram16(g, 6u, value_2);
        if (((uint16_t)(ram16(g, 4u) - ram16(g, 0u)) & 0x8000u) != 0u) {
            index_4 = index_3;
        } else if (((uint16_t)(ram16(g, 6u) - ram16(g, 2u)) & 0x8000u) != 0u) {
            index_4 = index_3;
        } else {
            set_ram16(g, 2u, ram16(g, 6u));
            set_ram16(g, 0u, ram16(g, 4u));
            index_4 = ram16(g, 0x1B800u + index_2);
        }
        add_ram16(g, 0x10u, 1);
        add_ram16(g, 0x10u, 1);
        if (((uint16_t)(ram16(g, 0x10u) - obj16(g, 0x3Cu)) & 0x8000u) == 0u) {
            break;
        }
        index_2 = ram16(g, 0x10u);
        index_3 = index_4;
    }
    g->a = ram16(g, 0x1B800u + index_4);
    g->y = index_4;
    g->c = true;
}

ROUTINE(latched_bomb_end) {
    set_obj8(g, OBJ_STATE, 0x0Au);
    add_obj8(g, OBJ_INVULNERABLE, 1);
    set_obj8(g, OBJ_SUB_STATE, 0u);
}

ROUTINE(parasitic_bomb_remove) {
    if (obj8(g, OBJ_SUB_STATE) == 0u) {
        add_obj8(g, OBJ_SUB_STATE, 1);
        return;
    }
    add_ram8(g, WRAM_PLAYER_SHOT_COUNT, -1);
    add_ram8(g, WRAM_PLAYER_POD_COUNT, -1);
    remove_enemy(g);
}
