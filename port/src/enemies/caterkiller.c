#include "helpers.h"

ROUTINE(update_caterkiller) {
    g->y = (uint8_t)g->y;
    switch (obj8(g, OBJ_STATE)) {
    case 0u: caterkiller_start(g); break;
    case 2u: caterkiller_run(g); break;
    case 4u: caterkiller_remove(g); break;
    case 6u: caterkiller_caught(g); break;
    case 8u: caterkiller_resume(g); break;
    case 0x0Au: caterkiller_stunned(g); break;
    default: break;
    }
}

ROUTINE(caterkiller_start) {
    init_object(g);
    set_obj8(g, OBJ_LAYER, 6u);
    set_obj8(g, 0x38u, 0x20u);
    set_obj8(g, 0x37u, 0u);
    set_obj8(g, OBJ_X_ACCEL, 2u);
    if ((obj8(g, OBJ_PARAM) & 0x80u) != 0u) {
        set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | 0x40u);
    }
    set_obj8(g, OBJ_GROUP, obj8(g, OBJ_ATTR));
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    start_anim(g, 2u);
    set_obj16(g, OBJ_Y_SPEED, 0xFF40u);
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_Y_ACCEL, 0u);
    set_obj16(g, 0x3Bu, 0u);
    set_obj16(g, 0x39u, 0u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)CATERKILLER_START_DATA);
    caterkiller_spawn_base(g);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
}

ROUTINE(caterkiller_caught) {
    if ((obj8(g, 0x33u) & 0x80u) == 0u) {
        add_obj8(g, OBJ_INVULNERABLE, -1);
        if (obj8(g, OBJ_INVULNERABLE) != 0u) {
            caterkiller_run(g);
            return;
        }
    }
    run_gravity_well_catch(g);
}

ROUTINE(caterkiller_resume) {
    set_obj8(g, OBJ_STATE, 2u);
    caterkiller_run(g);
}

ROUTINE(caterkiller_stunned) {
    run_enemy_stun(g);
}

ROUTINE(caterkiller_run) {
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | obj8(g, OBJ_GROUP));
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: caterkiller_climb_down(g); break;
    case 2u: caterkiller_wait_for_spikes(g); break;
    case 4u: caterkiller_drop(g); break;
    case 6u: caterkiller_climb_up(g); break;
    case 8u: caterkiller_melt(g); break;
    default: break;
    }
    take_shot_hits(g);
    uint8_t index = 0u;
    if (g->z) {
        index = (uint8_t)g->y;
    } else if (g->n) {
        caterkiller_check_acid(g);
        if (!g->c) {
            set_obj8(g, OBJ_STATE, 4u);
            set_obj8(g, OBJ_SUB_STATE, 0u);
            return;
        }
        index = (uint8_t)g->y;
    } else {
        caterkiller_check_acid(g);
        if (g->c) {
            index = (uint8_t)g->y;
        } else {
            set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xF1u);
            index = (uint8_t)g->y;
        }
    }
    g->y = index;
    step_anim(g);
    hurt_player_on_touch(g);
    draw_on_screen(g);
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        set_obj8(g, OBJ_STATE, 4u);
        set_obj8(g, OBJ_SUB_STATE, 4u);
    }
}

ROUTINE(caterkiller_climb_down) {
    uint8_t index_2 = 0u;
    uint8_t value = 0u;
    uint8_t value_2 = 0u;
    if (obj8(g, 0x38u) == 0u) {
        move_object(g);
        g->y = 0x0040u;
        check_player_near_y(g);
        if (g->c) {
            set_obj8(g, OBJ_X_ACCEL, 0u);
            collide_terrain(g);
            uint8_t index = 0u;
            if ((obj8(g, OBJ_TERRAIN_TOUCH) & 4u) != 0u) {
                index = (uint8_t)g->y;
            } else {
                caterkiller_check_wall_below(g);
                if (!g->z) {
                    value = high_byte(g->a);
                    value_2 = (uint8_t)g->a;
                    index_2 = (uint8_t)g->y;
                    g->a = (value << 8) | value_2;
                    g->y = index_2;
                    return;
                }
                index = (uint8_t)g->y;
            }
            caterkiller_turn_back(g);
            value = high_byte(g->a);
            value_2 = (uint8_t)g->a;
            index_2 = index;
        } else {
            g->y = 0x0030u;
            check_player_near_x(g);
            if (g->c) {
                set_obj16(g, 0x39u, 0x0120u);
                caterkiller_spawn_spikes(g);
                set_obj8(g, OBJ_X_ACCEL, 2u);
                set_obj8(g, OBJ_SUB_STATE, 2u);
                value = high_byte(g->a);
                value_2 = 2u;
                index_2 = 0x30u;
            } else {
                uint16_t y_speed = obj16(g, OBJ_Y_SPEED);
                set_obj16(g, 0x3Bu, y_speed);
                set_obj16(g, OBJ_Y_SPEED, 0u);
                set_obj8(g, 0x38u, 0x28u);
                set_obj8(g, OBJ_Y_ACCEL, 5u);
                set_obj8(g, OBJ_X_ACCEL, 2u);
                set_obj8(g, OBJ_SUB_STATE, 4u);
                value = high_byte(y_speed);
                value_2 = 4u;
                index_2 = 0x30u;
            }
        }
    } else {
        set_obj8(g, OBJ_X_ACCEL, 2u);
        add_obj8(g, 0x38u, -1);
        value = high_byte(g->a);
        value_2 = 2u;
        index_2 = (uint8_t)g->y;
    }
    g->a = (value << 8) | value_2;
    g->y = index_2;
}

ROUTINE(caterkiller_wait_for_spikes) {
    add_obj16(g, 0x39u, -1);
    uint16_t value = 0u;
    if (obj16(g, 0x39u) != 0u) {
        value = g->a;
    } else {
        caterkiller_turn_back(g);
        value = g->a;
    }
    g->a = value;
}

ROUTINE(caterkiller_drop) {
    uint16_t second = g->y;
    uint8_t value_4 = obj8(g, 0x38u);
    uint8_t index_2 = 0u;
    uint8_t value_2 = 0u;
    uint8_t value_3 = 0u;
    if (value_4 != 0u) {
        add_obj8(g, 0x38u, -1);
        if (obj8(g, 0x38u) != 0u) {
            value_2 = high_byte(g->a);
            value_3 = value_4;
            index_2 = (uint8_t)g->y;
        } else if (obj8(g, 0x37u) == 0u) {
            value_2 = high_byte(g->a);
            value_3 = obj8(g, 0x37u);
            index_2 = (uint8_t)g->y;
        } else {
            set_obj16(g, OBJ_Y_SPEED, obj16(g, 0x3Bu));
            caterkiller_turn_back(g);
            value_2 = high_byte(g->a);
            value_3 = (uint8_t)g->a;
            index_2 = second;
        }
    } else {
        collide_terrain(g);
        uint8_t index = 0u;
        uint8_t value = 0u;
        if ((obj8(g, OBJ_TERRAIN_TOUCH) & 4u) != 0u) {
            value = high_byte(g->a);
            index = (uint8_t)g->y;
        } else {
            caterkiller_check_wall_below(g);
            uint16_t second_2 = g->y;
            if (g->z) {
                value = high_byte(g->a);
                index = (uint8_t)g->y;
            } else {
                move_fall(g);
                set_obj8(g, OBJ_X_ACCEL, 0u);
                if (obj16(g, OBJ_Y_SPEED) >= 0xFE80u) {
                    value_2 = obj8(g, OBJ_Y_SPEED + 1u);
                    value_3 = obj8(g, OBJ_Y_SPEED);
                    index_2 = second_2;
                    g->a = (value_2 << 8) | value_3;
                    g->y = index_2;
                    return;
                }
                value = obj8(g, OBJ_Y_SPEED + 1u);
                index = second_2;
            }
        }
        set_obj8(g, OBJ_X_ACCEL, 2u);
        add_obj8(g, 0x37u, 1);
        set_obj8(g, 0x38u, 0x28u);
        set_obj8(g, OBJ_Y_ACCEL, 0u);
        value_2 = value;
        value_3 = 0x28u;
        index_2 = index;
    }
    g->a = (value_2 << 8) | value_3;
    g->y = index_2;
}

ROUTINE(caterkiller_climb_up) {
    move_object(g);
    collide_terrain(g);
    uint8_t index = 0u;
    uint8_t index_2 = 0u;
    uint8_t value = 0u;
    uint8_t value_2 = 0u;
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 8u) != 0u) {
        index = (uint8_t)g->y;
    } else {
        caterkiller_check_wall_above(g);
        if (!g->z) {
            value = high_byte(g->a);
            value_2 = (uint8_t)g->a;
            index_2 = (uint8_t)g->y;
            g->a = (value << 8) | value_2;
            g->y = index_2;
            return;
        }
        index = (uint8_t)g->y;
    }
    set_obj16(g, OBJ_Y_SPEED, 0u - obj16(g, OBJ_Y_SPEED));
    set_obj8(g, 0x37u, 0u);
    set_obj8(g, OBJ_X_ACCEL, 2u);
    set_obj8(g, 0x38u, 0x10u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    value = high_byte(obj16(g, OBJ_Y_SPEED));
    value_2 = 0x10u;
    index_2 = index;
    g->a = (value << 8) | value_2;
    g->y = index_2;
}

ROUTINE(caterkiller_melt) {
    if (obj8(g, 0x38u) != 0u) {
        add_obj8(g, 0x38u, -1);
    } else {
        set_obj8(g, OBJ_HEALTH, 1u);
    }
}

ROUTINE(caterkiller_remove) {
    uint16_t second = g->y;
    if (obj8(g, OBJ_SUB_STATE) != 0u) {
        remove_and_respawn(g);
    } else {
        add_obj8(g, OBJ_SUB_STATE, 1);
        set_a8(g, 0x0Au);
        drop_random_item(g);
        set_ram8(g, 0u, 2u);
        set_ram8(g, 1u, 0x2Bu);
        set_a8(g, 6u);
        spawn_debris_piece(g);
        set_a8(g, 7u);
        spawn_debris_piece(g);
        set_a8(g, 8u);
        spawn_debris_piece(g);
        set_a8(g, 0x0Au);
        spawn_debris_piece(g);
        spawn_explosion(g);
    }
    g->y = (uint8_t)second;
}

ROUTINE(caterkiller_check_wall_above) {
    uint16_t y = obj16(g, OBJ_Y);
    set_obj16(g, OBJ_Y, y - 0x0020u);
    uint16_t x = obj16(g, OBJ_X);
    uint16_t value = 0u;
    if ((obj8(g, OBJ_PARAM) & 0x80u) != 0u) {
        value = obj16(g, OBJ_X) - 8u;
    } else {
        value = obj16(g, OBJ_X) + 8u;
    }
    set_obj16(g, OBJ_X, value);
    collide_terrain(g);
    set_obj16(g, OBJ_X, x);
    set_obj16(g, OBJ_Y, y);
    bool flag = false;
    uint8_t value_2 = 0u;
    if ((obj8(g, OBJ_PARAM) & 0x80u) != 0u) {
        value_2 = obj8(g, OBJ_TERRAIN_TOUCH);
        flag = (obj8(g, OBJ_TERRAIN_TOUCH) & 2u) == 0u;
    } else {
        value_2 = obj8(g, OBJ_TERRAIN_TOUCH);
        flag = (obj8(g, OBJ_TERRAIN_TOUCH) & 1u) == 0u;
    }
    g->a = (high_byte(y) << 8) | value_2;
    g->z = flag;
}

ROUTINE(caterkiller_check_wall_below) {
    uint16_t y = obj16(g, OBJ_Y);
    set_obj16(g, OBJ_Y, y + 0x0020u);
    uint16_t x = obj16(g, OBJ_X);
    uint16_t value = 0u;
    if ((obj8(g, OBJ_PARAM) & 0x80u) != 0u) {
        value = obj16(g, OBJ_X) - 8u;
    } else {
        value = obj16(g, OBJ_X) + 8u;
    }
    set_obj16(g, OBJ_X, value);
    collide_terrain(g);
    set_obj16(g, OBJ_X, x);
    set_obj16(g, OBJ_Y, y);
    bool flag = false;
    uint8_t value_2 = 0u;
    if ((obj8(g, OBJ_PARAM) & 0x80u) != 0u) {
        value_2 = obj8(g, OBJ_TERRAIN_TOUCH);
        flag = (obj8(g, OBJ_TERRAIN_TOUCH) & 2u) == 0u;
    } else {
        value_2 = obj8(g, OBJ_TERRAIN_TOUCH);
        flag = (obj8(g, OBJ_TERRAIN_TOUCH) & 1u) == 0u;
    }
    g->a = (high_byte(y) << 8) | value_2;
    g->z = flag;
}

ROUTINE(caterkiller_turn_back) {
    set_obj16(g, OBJ_Y_SPEED, 0u - obj16(g, OBJ_Y_SPEED));
    set_obj8(g, OBJ_X_ACCEL, 1u);
    set_obj8(g, OBJ_SUB_STATE, 6u);
    g->a = (high_byte(obj16(g, OBJ_Y_SPEED)) << 8) | 6u;
}

ROUTINE(caterkiller_check_acid) {
    if (obj8(g, OBJ_SUB_STATE) == 8u || (ram8(g, WRAM_HIT_SHOT_TYPE) != 7u && ram8(g, WRAM_HIT_SHOT_TYPE) != 0x10u && ram8(g, WRAM_HIT_SHOT_TYPE) != 0x18u)) {
        g->c = false;
        return;
    }
    start_anim(g, 0x0Bu);
    set_obj8(g, OBJ_HEALTH, 0x20u);
    set_obj8(g, 0x38u, 0x30u);
    set_obj8(g, OBJ_SUB_STATE, 8u);
    g->c = true;
}

ROUTINE(caterkiller_spawn_spikes) {
    set_ram8(g, 0u, 0u);
    caterkiller_spawn_spike(g);
    set_ram8(g, 0u, 1u);
    caterkiller_spawn_spike(g);
}

ROUTINE(caterkiller_spawn_spike) {
    find_enemy_shot_slot(g);
    uint8_t value = 0u;
    uint8_t value_2 = 0u;
    if (!g->z) {
        value = high_byte(g->a);
        value_2 = (uint8_t)g->a;
    } else {
        set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y));
        set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X));
        set_near16(g, g->x + 0x35u, g->dp);
        set_near8(g, g->x + OBJ_TYPE, 5u);
        set_near8(g, g->x, 1u);
        set_near8(g, g->x + OBJ_PARAM, ram8(g, 0u));
        set_near8(g, g->x + OBJ_STATE, 0u);
        set_near8(g, g->x + OBJ_SUB_STATE, 0u);
        set_near8(g, g->x + OBJ_STEP, 0u);
        set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
        set_near8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR));
        set_near8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
        value = high_byte(g->dp);
        value_2 = near8(g, g->x + OBJ_TILE_BASE);
    }
    g->a = (value << 8) | value_2;
}

ROUTINE(caterkiller_spawn_base) {
    find_effect_slot(g);
    if (g->z) {
        set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y));
        set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X));
        set_near16(g, g->x + OBJ_X_SPEED, g->dp);
        set_near8(g, g->x + OBJ_TYPE, 0x27u);
        set_near8(g, g->x, 1u);
        set_near8(g, g->x + OBJ_PARAM, obj8(g, OBJ_PARAM));
        set_near8(g, g->x + OBJ_STATE, 0u);
        set_near8(g, g->x + OBJ_SUB_STATE, 0u);
        set_near8(g, g->x + OBJ_STEP, 0u);
        set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
        set_near8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR));
        set_near8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
    }
}
