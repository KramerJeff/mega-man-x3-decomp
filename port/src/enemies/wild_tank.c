#include "helpers.h"

ROUTINE(update_wild_tank) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: wild_tank_start(g); break;
    case 2u: wild_tank_run(g); break;
    case 4u: wild_tank_remove(g); break;
    case 6u: wild_tank_caught(g); break;
    case 8u: wild_tank_resume(g); break;
    case 0x0Au: wild_tank_stunned(g); break;
    default: break;
    }
}

ROUTINE(wild_tank_start) {
    init_object(g);
    set_obj8(g, 0x3Bu, obj8(g, OBJ_DAMAGE));
    set_obj8(g, 0x3Au, obj8(g, OBJ_WEAKNESS));
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
    object_face_player(g);
    set_obj8(g, OBJ_GROUP, obj8(g, OBJ_ATTR));
    set_obj8(g, 0x35u, 0u);
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0u);
    set_obj8(g, 0x39u, 0u);
    set_obj8(g, 0x3Cu, 0u);
    set_obj8(g, 0x36u, 3u);
    set_obj16(g, 0x37u, obj16(g, OBJ_X));
    set_obj16(g, OBJ_HITBOX, (uint16_t)WILD_TANK_START_DATA);
    g->a = (high_byte((uint16_t)WILD_TANK_START_DATA) << 8) | (uint8_t)(obj8(g, OBJ_PARAM) << 1);
    switch ((uint8_t)(obj8(g, OBJ_PARAM) << 1)) {
    case 0u: wild_tank_start_buried(g); break;
    case 2u: wild_tank_start_resting(g); break;
    default: break;
    }
}

ROUTINE(wild_tank_start_buried) {
    set_obj8(g, OBJ_WEAKNESS, 1u);
    set_obj8(g, OBJ_INVULNERABLE, 1u);
    set_obj8(g, OBJ_DAMAGE, 0u);
    set_obj8(g, OBJ_LAYER, 0x0Cu);
    set_obj8(g, OBJ_SUB_STATE, 0u);
}

ROUTINE(wild_tank_start_resting) {
    set_obj8(g, OBJ_LAYER, 6u);
    start_anim(g, 1u);
    set_obj8(g, 0x34u, 0x3Cu);
    set_obj8(g, OBJ_SUB_STATE, 2u);
}

ROUTINE(wild_tank_caught) {
    if ((obj8(g, 0x33u) & 0x80u) == 0u) {
        add_obj8(g, OBJ_INVULNERABLE, -1);
        if (obj8(g, OBJ_INVULNERABLE) != 0u) {
            wild_tank_run(g);
            return;
        }
    }
    run_gravity_well_catch(g);
}

ROUTINE(wild_tank_resume) {
    set_obj8(g, OBJ_STATE, 2u);
    wild_tank_run(g);
}

ROUTINE(wild_tank_stunned) {
    run_enemy_stun(g);
}

ROUTINE(wild_tank_run) {
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | obj8(g, OBJ_GROUP));
    draw_on_screen(g);
    if (obj8(g, OBJ_VISIBLE) == 0u && obj8(g, 0x3Cu) == 0u) {
        set_obj8(g, OBJ_STATE, 4u);
        set_obj8(g, OBJ_SUB_STATE, 4u);
        return;
    }
    step_anim(g);
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: wild_tank_buried(g); break;
    case 2u: wild_tank_rest(g); break;
    case 4u: wild_tank_drive(g); break;
    case 6u: wild_tank_attack(g); break;
    case 8u: wild_tank_charge(g); break;
    default: break;
    }
    hurt_player_on_touch(g);
    uint8_t index = 0u;
    if (obj8(g, 0x39u) != 0u) {
        add_obj8(g, OBJ_HEALTH, -3);
        if (obj8(g, OBJ_HEALTH) == 0u) {
            index = (uint8_t)g->y;
        } else if ((obj8(g, OBJ_HEALTH) & 0x80u) != 0u) {
            index = (uint8_t)g->y;
        } else {
            take_shot_hits(g);
            if (!g->n) {
                if (!g->z) {
                    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xF1u);
                }
                return;
            }
            index = (uint8_t)g->y;
        }
        set_obj8(g, OBJ_STATE, 4u);
        set_obj8(g, OBJ_SUB_STATE, 0u);
        g->y = index;
        return;
    }
    take_shot_hits(g);
    if (!g->n) {
        if (!g->z) {
            set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xF1u);
        }
        return;
    }
    index = (uint8_t)g->y;
    set_obj8(g, OBJ_STATE, 4u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    g->y = index;
}

ROUTINE(wild_tank_remove) {
    set_obj16(g, 0x3Eu, 0u);
    if (obj8(g, OBJ_SUB_STATE) == 0u) {
        set_ram8(g, 0u, 2u);
        set_ram8(g, 1u, 0x2Bu);
        set_a8(g, 0x0Du);
        spawn_debris_piece(g);
        set_a8(g, 0x0Eu);
        spawn_debris_piece(g);
        set_a8(g, 0x0Fu);
        spawn_debris_piece(g);
        set_a8(g, 0x10u);
        spawn_debris_piece(g);
        spawn_explosion(g);
        set_a8(g, 0u);
        drop_random_item(g);
    }
    remove_and_respawn(g);
}

ROUTINE(wild_tank_buried) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: wild_tank_buried_wait(g); break;
    case 2u: wild_tank_buried_rise(g); break;
    default: break;
    }
}

ROUTINE(wild_tank_buried_wait) {
    g->y = 0x0010u;
    check_player_near_x(g);
    uint8_t index = 0u;
    if (g->c) {
        index = 0x10u;
    } else {
        set_obj8(g, OBJ_WEAKNESS, obj8(g, 0x3Au));
        set_obj8(g, OBJ_INVULNERABLE, 0u);
        set_obj8(g, OBJ_DAMAGE, obj8(g, 0x3Bu));
        set_obj8(g, OBJ_LAYER, 6u);
        set_obj8(g, OBJ_STEP, 2u);
        set_obj16(g, OBJ_Y_SPEED, 0x0020u);
        g->a = 2u;
        set_anim(g);
        set_obj8(g, 0x34u, 0x50u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(wild_tank_buried_rise) {
    move_object_y(g);
    wild_tank_spawn_rise_dust(g);
    add_obj8(g, 0x34u, -1);
    uint8_t index = 0u;
    if (obj8(g, 0x34u) != 0u) {
        index = (uint8_t)g->y;
    } else {
        add_obj8(g, 0x34u, 1);
        if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
            index = (uint8_t)g->y;
        } else {
            if (obj8(g, 0x35u) != 0u) {
                set_obj16(g, OBJ_Y_SPEED, 0u);
                set_obj8(g, 0x35u, 0u);
                set_obj8(g, OBJ_SUB_STATE, 2u);
                set_obj8(g, OBJ_STEP, 0u);
                set_obj8(g, 0x34u, 0x3Cu);
                start_anim(g, 1u);
                return;
            }
            start_anim(g, 0x19u);
            add_obj8(g, 0x35u, 1);
            index = (uint8_t)g->y;
        }
    }
    g->y = index;
}

ROUTINE(wild_tank_rest) {
    add_obj8(g, 0x34u, -1);
    uint8_t index = 0u;
    if (obj8(g, 0x34u) != 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, OBJ_SUB_STATE, 4u);
        start_anim(g, 0u);
        uint16_t second = g->y;
        object_face_player(g);
        set_obj8(g, OBJ_GROUP, obj8(g, OBJ_ATTR));
        uint16_t value = 0u;
        if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
            value = 0xFF80u;
        } else {
            value = 0x0080u;
        }
        set_obj16(g, OBJ_X_SPEED, value);
        index = second;
    }
    g->y = index;
}

ROUTINE(wild_tank_drive) {
    move_object_x(g);
    wild_tank_check_blocked(g);
    if (!g->z) {
        set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) ^ 0x40u);
        set_obj8(g, OBJ_GROUP, obj8(g, OBJ_ATTR));
        set_obj16(g, OBJ_X_SPEED, 0u - obj16(g, OBJ_X_SPEED));
        return;
    }
    wild_tank_check_attack(g);
    if (g->z) {
        return;
    }
    set_obj8(g, 0x36u, 3u);
    set_obj8(g, 0x35u, 0u);
    set_obj8(g, OBJ_SUB_STATE, 6u);
    set_obj8(g, OBJ_STEP, 0u);
    object_face_player(g);
    set_obj8(g, OBJ_GROUP, obj8(g, OBJ_ATTR));
}

ROUTINE(wild_tank_attack) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: wild_tank_attack_aim(g); break;
    case 2u: wild_tank_attack_fire(g); break;
    case 4u: wild_tank_attack_end(g); break;
    default: break;
    }
}

ROUTINE(wild_tank_attack_aim) {
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        if (obj8(g, 0x35u) == 0u) {
            start_anim(g, 2u);
            set_obj8(g, 0x34u, 1u);
            add_obj8(g, 0x35u, 1);
            return;
        }
        add_obj8(g, 0x34u, -1);
        if (obj8(g, 0x34u) != 0u) {
            index = (uint8_t)g->y;
        } else {
            if (obj8(g, 0x36u) != 0u) {
                object_face_player(g);
                set_obj8(g, OBJ_GROUP, obj8(g, OBJ_ATTR));
                start_anim(g, 4u);
                set_obj8(g, OBJ_STEP, 2u);
                return;
            }
            start_anim(g, 5u);
            set_obj8(g, 0x35u, 0u);
            set_obj8(g, OBJ_STEP, 4u);
            index = (uint8_t)g->y;
        }
    }
    g->y = index;
}

ROUTINE(wild_tank_attack_fire) {
    uint8_t index = 0u;
    uint8_t value = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        value = obj8(g, OBJ_FRAME_FLAGS);
        index = (uint8_t)g->y;
    } else {
        add_obj8(g, 0x36u, -1);
        start_anim(g, 3u);
        set_obj8(g, 0x34u, 0x30u);
        set_obj8(g, OBJ_STEP, 0u);
        value = 0x30u;
        index = (uint8_t)g->y;
    }
    uint8_t index_2 = 0u;
    if (value != 1u) {
        index_2 = index;
    } else {
        g->y = index;
        wild_tank_spawn_mine(g);
        index_2 = (uint8_t)g->y;
    }
    g->y = index_2;
}

ROUTINE(wild_tank_attack_end) {
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        uint16_t value = 0u;
        if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
            value = 0xFE00u;
        } else {
            value = 0x0200u;
        }
        set_obj16(g, OBJ_X_SPEED, value);
        set_obj16(g, 0x3Eu, 0u);
        set_obj8(g, 0x34u, 0x46u);
        g->a = (high_byte(value) << 8) | 6u;
        set_anim(g);
        set_obj8(g, OBJ_SUB_STATE, 8u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(wild_tank_charge) {
    add_obj8(g, 0x34u, -1);
    uint8_t index = 0u;
    if (obj8(g, 0x34u) != 0u) {
        index = (uint8_t)g->y;
    } else {
        add_obj8(g, 0x34u, 1);
        wild_tank_check_blocked(g);
        if (!g->z) {
            set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) ^ 0x40u);
            set_obj8(g, OBJ_GROUP, obj8(g, OBJ_ATTR));
            set_obj8(g, OBJ_SUB_STATE, 2u);
            start_anim(g, 1u);
            set_obj8(g, 0x34u, 0x3Cu);
            return;
        }
        move_object_x(g);
        set_obj8(g, OBJ_CONTACT, 0x80u);
        platform_push_player(g);
        index = (uint8_t)g->y;
    }
    uint8_t index_2 = 0u;
    if ((ram8(g, WRAM_FRAME_COUNTER) & 0x0Fu) != 0u) {
        index_2 = index;
    } else {
        set_a8(g, 0u);
        wild_tank_spawn_dust(g);
        index_2 = (uint8_t)g->y;
    }
    g->y = index_2;
}

ROUTINE(wild_tank_spawn_mine) {
    uint16_t second = g->y;
    find_enemy_shot_slot(g);
    uint16_t index_2 = 0u;
    if (!g->z) {
        index_2 = second;
    } else {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x0Du);
        set_near8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
        set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
        set_near8(g, g->x + OBJ_PARAM, obj8(g, 0x36u));
        set_near8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR));
        uint16_t index = 0u;
        if ((near8(g, g->x + OBJ_ATTR) & 0x40u) == 0u) {
            index = 0u;
        } else {
            index = 4u;
        }
        set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X) + rom16(g, WILD_TANK_SPAWN_MINE_DATA + index));
        set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y) + rom16(g, WILD_TANK_SPAWN_MINE_DATA_2 + index));
        set_near16(g, g->x + 0x3Eu, g->dp);
        index_2 = index;
    }
    g->y = (uint8_t)index_2;
}

ROUTINE(wild_tank_spawn_dust) {
    uint16_t result = g->a;
    find_effect_slot(g);
    uint16_t index_2 = 0u;
    if (!g->z) {
        index_2 = (uint8_t)result;
    } else {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x10u);
        set_near8(g, g->x + OBJ_STATE, 1u);
        set_near8(g, g->x + OBJ_SUB_STATE, 0x10u);
        set_near8(g, g->x + OBJ_STEP, 0u);
        set_near8(g, g->x + OBJ_TILE_BASE, 0u);
        set_near8(g, g->x + OBJ_ATTR, 0x24u);
        set_near8(g, g->x + OBJ_SPRITE_SET, 0x17u);
        set_near8(g, g->x + OBJ_LAYER, 2u);
        uint16_t index = 0u;
        if ((uint8_t)result != 0u) {
            index = (uint8_t)result;
        } else if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
            index = (uint8_t)result;
        } else {
            index = (uint8_t)result + 2u;
        }
        set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X) + rom16(g, WILD_TANK_SPAWN_DUST_DATA + index));
        set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y) + 0x000Cu);
        set_near16(g, g->x + OBJ_Y_SPEED, 0x0050u);
        set_near16(g, g->x + OBJ_X_SPEED, 0u);
        uint16_t own_page = g->dp;
        g->dp = g->x;
        g->a = (high_byte(g->x) << 8) | 0u;
        set_anim(g);
        g->dp = own_page;
        index_2 = g->y;
    }
    g->y = (uint8_t)index_2;
}

ROUTINE(wild_tank_probe_wall) {
    set_obj8(g, OBJ_PROBE_Y, 5u);
    set_obj8(g, OBJ_PROBE_X, 0xECu);
    if ((obj16(g, OBJ_X_SPEED) & 0x8000u) == 0u) {
        set_obj8(g, OBJ_PROBE_X, 0x14u);
    }
    probe_terrain_long(g);
}

ROUTINE(wild_tank_probe_floor) {
    set_obj8(g, OBJ_PROBE_Y, 0x13u);
    set_obj8(g, OBJ_PROBE_X, 0xECu);
    if ((obj16(g, OBJ_X_SPEED) & 0x8000u) == 0u) {
        set_obj8(g, OBJ_PROBE_X, 0x14u);
    }
    probe_terrain_long(g);
}

ROUTINE(wild_tank_check_blocked) {
    wild_tank_probe_wall(g);
    uint8_t index = 0u;
    if (((uint8_t)g->a & 0x7Fu) != 0u) {
        index = (uint8_t)g->y;
    } else {
        wild_tank_probe_floor(g);
        if (((uint8_t)g->a & 0x7Fu) == 0u) {
            index = (uint8_t)g->y;
        } else if (((uint8_t)g->a & 0x7Fu) == 2u) {
            index = (uint8_t)g->y;
        } else {
            if (((uint8_t)g->a & 0x7Fu) != 1u) {
                g->z = true;
                return;
            }
            index = (uint8_t)g->y;
        }
    }
    g->y = index;
    g->z = false;
}

ROUTINE(wild_tank_check_attack) {
    if ((int8_t)(obj8(g, 0x3Cu) - 2u) < 0) {
        uint16_t value = 0u;
        if (((uint16_t)(obj16(g, OBJ_X) - ram16(g, WRAM_PLAYER_X)) & 0x8000u) == 0u) {
            value = obj16(g, OBJ_X) - ram16(g, WRAM_PLAYER_X);
        } else {
            value = 0u - (obj16(g, OBJ_X) - ram16(g, WRAM_PLAYER_X));
        }
        if ((int16_t)(value - 0x0040u) < 0) {
            g->z = false;
            return;
        }
    }
    g->z = true;
}

ROUTINE(wild_tank_spawn_rise_dust) {
    if ((ram8(g, WRAM_FRAME_COUNTER) & 0x0Fu) == 0u) {
        set_a8(g, 4u);
        wild_tank_spawn_dust(g);
        set_a8(g, 6u);
        wild_tank_spawn_dust(g);
        set_a8(g, 8u);
        wild_tank_spawn_dust(g);
        return;
    }
    uint8_t index = 0u;
    if ((ram8(g, WRAM_FRAME_COUNTER) & 0x0Fu) != 8u) {
        index = (uint8_t)g->y;
    } else {
        set_a8(g, 0x0Au);
        wild_tank_spawn_dust(g);
        set_a8(g, 0x0Cu);
        wild_tank_spawn_dust(g);
        set_a8(g, 0x0Eu);
        wild_tank_spawn_dust(g);
        set_a8(g, 0x10u);
        wild_tank_spawn_dust(g);
        index = (uint8_t)g->y;
    }
    g->y = index;
}
