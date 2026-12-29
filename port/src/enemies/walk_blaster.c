#include "helpers.h"

ROUTINE(update_walk_blaster) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: walk_blaster_start(g); break;
    case 2u: walk_blaster_run(g); break;
    case 4u: walk_blaster_remove(g); break;
    case 6u: walk_blaster_caught(g); break;
    case 8u: walk_blaster_resume(g); break;
    case 0x0Au: walk_blaster_stunned(g); break;
    default: break;
    }
}

ROUTINE(walk_blaster_start) {
    init_object(g);
    set_obj8(g, OBJ_LAYER, 6u);
    object_face_player(g);
    set_obj8(g, OBJ_GROUP, obj8(g, OBJ_ATTR));
    set_obj8(g, 0x37u, 0u);
    set_obj8(g, 0x3Bu, 0u);
    set_obj8(g, 0x36u, 3u);
    set_obj8(g, 0x38u, 6u);
    set_obj8(g, 0x3Cu, 0u);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    add_obj8(g, OBJ_Y, -10);
    set_obj16(g, OBJ_HITBOX, (uint16_t)WALK_BLASTER_START_DATA);
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj8(g, OBJ_Y_ACCEL, 0u);
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0u);
    set_obj8(g, 0x3Au, 1u);
    g->a = (high_byte((uint16_t)WALK_BLASTER_START_DATA) << 8) | 1u;
    set_anim(g);
}

ROUTINE(walk_blaster_caught) {
    if ((obj8(g, 0x33u) & 0x80u) == 0u) {
        add_obj8(g, OBJ_INVULNERABLE, -1);
        if (obj8(g, OBJ_INVULNERABLE) != 0u) {
            walk_blaster_run(g);
            return;
        }
    }
    run_gravity_well_catch(g);
}

ROUTINE(walk_blaster_resume) {
    set_obj8(g, OBJ_STATE, 2u);
    walk_blaster_run(g);
}

ROUTINE(walk_blaster_stunned) {
    run_enemy_stun(g);
}

ROUTINE(walk_blaster_run) {
    uint16_t second = g->y;
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | obj8(g, OBJ_GROUP));
    draw_on_screen(g);
    uint8_t index = 0u;
    if (obj8(g, OBJ_VISIBLE) != 0u) {
        step_anim(g);
        switch (obj8(g, OBJ_SUB_STATE)) {
        case 0u: walk_blaster_walk(g); break;
        case 2u: walk_blaster_attack(g); break;
        case 4u: walk_blaster_fall(g); break;
        default: break;
        }
        take_shot_hits(g);
        if (!g->z) {
            if (g->n) {
                set_obj8(g, OBJ_SUB_STATE, 0u);
                index = (uint8_t)g->y;
                set_obj8(g, OBJ_STATE, 4u);
                g->y = index;
                return;
            }
            set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xF1u);
        }
        hurt_player_on_touch(g);
        return;
    }
    set_obj8(g, OBJ_SUB_STATE, 2u);
    index = second;
    set_obj8(g, OBJ_STATE, 4u);
    g->y = index;
}

ROUTINE(walk_blaster_walk) {
    uint8_t index_2 = 0u;
    if (ram8(g, WRAM_PLAYER_SHOT_COUNT) != obj8(g, 0x3Bu)) {
        if (((uint8_t)(ram8(g, WRAM_PLAYER_SHOT_COUNT) - obj8(g, 0x3Bu)) & 0x80u) == 0u) {
            set_obj8(g, 0x3Bu, ram8(g, WRAM_PLAYER_SHOT_COUNT));
            walk_blaster_check_player_near(g);
            if (g->z) {
                set_obj8(g, 0x37u, 3u);
                start_anim(g, 3u);
                set_obj16(g, OBJ_HITBOX, (uint16_t)WALK_BLASTER_TURN_ROUND_DATA);
                index_2 = (uint8_t)g->y;
                set_obj8(g, OBJ_SUB_STATE, 2u);
                g->y = index_2;
                return;
            }
        } else {
            set_obj8(g, 0x3Bu, ram8(g, WRAM_PLAYER_SHOT_COUNT));
        }
    }
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u) {
        add_obj8(g, 0x38u, -1);
        if ((obj8(g, 0x38u) & 0x80u) != 0u) {
            add_obj8(g, 0x36u, -1);
            set_obj8(g, 0x37u, 0u);
            start_anim(g, 0x0Du);
            index_2 = (uint8_t)g->y;
            set_obj8(g, OBJ_SUB_STATE, 2u);
            g->y = index_2;
            return;
        }
    }
    if (obj8(g, OBJ_FRAME_FLAGS) != 0u) {
        walk_blaster_step_move(g);
        return;
    }
    if (obj8(g, 0x36u) != 0u) {
        walk_blaster_probe_wall(g);
        if (((uint8_t)g->a & 3u) == 0u) {
            walk_blaster_probe_floor_ahead(g);
            if (((uint8_t)g->a & 7u) != 0u) {
                walk_blaster_probe_floor_below(g);
                if (((uint8_t)g->a & 0x7Fu) != 0u) {
                    walk_blaster_turn_to_player(g);
                    set_obj8(g, OBJ_SUB_STATE, 0u);
                    set_obj8(g, 0x35u, 0u);
                    return;
                }
                start_anim(g, 0x0Fu);
                set_obj8(g, OBJ_Y_ACCEL, 0x40u);
                set_obj8(g, OBJ_SUB_STATE, 4u);
                return;
            }
        }
    }
    uint8_t index = 0u;
    if (obj8(g, 0x3Au) == 1u) {
        index = 0x0Eu;
    } else {
        index = 1u;
    }
    set_obj8(g, 0x3Au, index);
    start_anim(g, index);
    set_obj8(g, 0x36u, 3u);
}

ROUTINE(walk_blaster_turn_round) {
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) ^ 0x40u);
    set_obj8(g, OBJ_GROUP, obj8(g, OBJ_ATTR));
}

ROUTINE(walk_blaster_remove) {
    if (obj8(g, OBJ_SUB_STATE) == 0u) {
        set_ram8(g, 0u, 2u);
        set_ram8(g, 1u, 0x2Bu);
        set_a8(g, 0u);
        spawn_own_debris(g);
        set_a8(g, 1u);
        spawn_own_debris(g);
        set_a8(g, 2u);
        spawn_own_debris(g);
        set_a8(g, 3u);
        spawn_own_debris(g);
        spawn_explosion(g);
        uint8_t value = 0u;
        if (rom8(g, DROP_GROUP_OVERRIDES + ram8(g, WRAM_HIT_SHOT_TYPE)) == 0u) {
            value = 2u;
        } else if ((uint8_t)(rom8(g, DROP_GROUP_OVERRIDES + ram8(g, WRAM_HIT_SHOT_TYPE)) - 1u) == 0u) {
            value = 7u;
        } else {
            value = 8u;
        }
        set_a8(g, value);
        drop_random_item(g);
    }
    remove_and_respawn(g);
}

ROUTINE(walk_blaster_attack) {
    uint8_t index_2 = 0u;
    if (obj8(g, 0x3Cu) != 0u) {
        add_obj8(g, 0x3Cu, -1);
        index_2 = (uint8_t)g->y;
    } else {
        if (obj8(g, OBJ_FRAME_FLAGS) == 0x80u) {
            uint8_t value = 0u;
            uint8_t value_2 = 0u;
            if (obj8(g, 0x37u) == 0u) {
                value = high_byte(g->a);
                value_2 = 2u;
            } else if (obj8(g, 0x37u) == 1u) {
                walk_blaster_spawn_shot(g);
                value = high_byte(g->a);
                value_2 = 0x0Fu;
            } else if (obj8(g, 0x37u) == 2u) {
                set_obj16(g, OBJ_HITBOX, (uint16_t)WALK_BLASTER_TURN_ROUND_DATA);
                value = high_byte((uint16_t)WALK_BLASTER_TURN_ROUND_DATA);
                value_2 = 3u;
            } else if (obj8(g, 0x37u) == 3u) {
                set_a8(g, 0u);
                walk_blaster_spawn_dust(g);
                set_a8(g, 2u);
                walk_blaster_spawn_dust(g);
                value = high_byte(g->a);
                value_2 = 4u;
            } else if (obj8(g, 0x37u) == 4u) {
                set_obj8(g, 0x3Cu, 0x10u);
                walk_blaster_spawn_shot(g);
                value = high_byte(g->a);
                value_2 = 0x10u;
            } else if (obj8(g, 0x37u) == 5u) {
                if (ram8(g, WRAM_PLAYER_SHOT_COUNT) == 0u) {
                    value = high_byte(g->a);
                    value_2 = 5u;
                } else {
                    set_obj8(g, 0x37u, 3u);
                    value = high_byte(g->a);
                    value_2 = 4u;
                }
            } else {
                if (obj8(g, 0x37u) != 6u) {
                    uint8_t index = 0u;
                    if (obj8(g, 0x3Au) == 1u) {
                        index = 1u;
                    } else {
                        index = 0x0Eu;
                    }
                    set_obj8(g, 0x3Au, index);
                    start_anim(g, index);
                    set_obj8(g, 0x38u, 6u);
                    set_obj8(g, OBJ_SUB_STATE, 0u);
                    index_2 = (uint8_t)g->y;
                    g->y = index_2;
                    return;
                }
                set_obj16(g, OBJ_HITBOX, (uint16_t)WALK_BLASTER_START_DATA);
                value = high_byte((uint16_t)WALK_BLASTER_START_DATA);
                value_2 = 0u;
            }
            g->a = (value << 8) | value_2;
            set_anim(g);
            add_obj8(g, 0x37u, 1);
            return;
        }
        index_2 = (uint8_t)g->y;
    }
    g->y = index_2;
}

ROUTINE(walk_blaster_fall) {
    move_brake_both_signed(g);
    probe_terrain_long(g);
    if (((uint8_t)g->a & 0x7Fu) == 0u) {
        return;
    }
    set_obj8(g, OBJ_STATE, 4u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
}

ROUTINE(walk_blaster_step_move) {
    if (obj8(g, 0x35u) == 0u) {
        if ((obj8(g, OBJ_FRAME_FLAGS) & 0x0Fu) == 0u) {
            return;
        }
        add_obj8(g, 0x35u, 1);
        uint8_t value = 0u;
        if (obj8(g, 0x3Au) != 0x0Eu) {
            value = obj8(g, OBJ_ATTR);
        } else {
            value = obj8(g, OBJ_ATTR) ^ 0x40u;
        }
        uint16_t value_2 = 0u;
        if ((value & 0x40u) != 0u) {
            value_2 = obj8(g, OBJ_FRAME_FLAGS) & 0x0Fu;
        } else {
            value_2 = (0u - (obj8(g, OBJ_FRAME_FLAGS) & 0x0Fu)) | 0xFF00u;
        }
        set_obj16(g, OBJ_X, value_2 + obj16(g, OBJ_X));
    }
    if ((uint8_t)(obj8(g, OBJ_ANIM_TIMER) - 1u) == 0u) {
        set_obj8(g, 0x35u, 0u);
    }
}

ROUTINE(walk_blaster_probe_wall) {
    set_obj8(g, OBJ_PROBE_Y, 8u);
    uint8_t index = 0u;
    if (obj8(g, 0x3Au) == 0x0Eu) {
        if ((obj8(g, OBJ_ATTR) & 0x40u) != 0u) {
            index = 0xD0u;
        } else {
            index = 0x28u;
        }
    } else if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
        index = 0xD0u;
    } else {
        index = 0x28u;
    }
    set_obj8(g, OBJ_PROBE_X, index);
    probe_terrain_long(g);
}

ROUTINE(walk_blaster_probe_floor_ahead) {
    set_obj8(g, OBJ_PROBE_Y, 0x1Au);
    probe_terrain_long(g);
}

ROUTINE(walk_blaster_probe_floor_below) {
    set_obj8(g, OBJ_PROBE_X, 0u);
    probe_terrain_long(g);
}

ROUTINE(walk_blaster_turn_to_player) {
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR));
    object_face_player(g);
    if (obj8(g, OBJ_ATTR) == obj8(g, OBJ_GROUP)) {
        set_obj8(g, OBJ_GROUP, obj8(g, OBJ_ATTR));
        return;
    }
    set_obj8(g, OBJ_GROUP, obj8(g, OBJ_ATTR));
    set_obj8(g, 0x38u, 6u);
}

ROUTINE(walk_blaster_check_player_near) {
    uint16_t value = 0u;
    if (((uint16_t)(obj16(g, OBJ_X) - ram16(g, WRAM_PLAYER_X)) & 0x8000u) == 0u) {
        value = obj16(g, OBJ_X) - ram16(g, WRAM_PLAYER_X);
    } else {
        value = 0u - (obj16(g, OBJ_X) - ram16(g, WRAM_PLAYER_X));
    }
    if ((int16_t)(value - 0x0070u) >= 0) {
        g->a = (high_byte(value) << 8) | 1u;
        g->z = false;
        return;
    }
    g->a = (high_byte(value) << 8) | 0u;
    g->z = true;
}

ROUTINE(walk_blaster_spawn_shot) {
    find_enemy_shot_slot(g);
    uint8_t value = 0u;
    uint8_t value_2 = 0u;
    if (!g->z) {
        value = high_byte(g->a);
        value_2 = (uint8_t)g->a;
    } else {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x12u);
        set_near8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
        set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
        set_near8(g, g->x + OBJ_LAYER, 6u);
        set_near8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR));
        uint16_t index = 0u;
        if (obj8(g, 0x37u) == 1u) {
            index = 0u;
        } else {
            index = 8u;
        }
        uint16_t index_2 = 0u;
        if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
            index_2 = index;
        } else {
            index_2 = index + 4u;
        }
        set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X) + rom16(g, WALK_BLASTER_SPAWN_SHOT_DATA + (uint8_t)index_2));
        uint16_t value_3 = obj16(g, OBJ_Y) + rom16(g, WALK_BLASTER_SPAWN_SHOT_DATA_2 + (uint8_t)index_2);
        set_near16(g, g->x + OBJ_Y, value_3);
        play_sound_centred(g, 0x29u);
        value = high_byte(value_3);
        value_2 = (uint8_t)g->a;
    }
    g->a = (value << 8) | value_2;
}

ROUTINE(walk_blaster_spawn_dust) {
    uint16_t result = g->a;
    find_effect_slot(g);
    if (g->z) {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x10u);
        set_near8(g, g->x + OBJ_STATE, 1u);
        set_near8(g, g->x + OBJ_SUB_STATE, 0u);
        set_near8(g, g->x + OBJ_STEP, 0u);
        set_near8(g, g->x + OBJ_TILE_BASE, 0u);
        set_near8(g, g->x + OBJ_ATTR, 0x34u);
        set_near8(g, g->x + OBJ_SPRITE_SET, 0x17u);
        set_near8(g, g->x + OBJ_LAYER, 2u);
        uint16_t index = 0u;
        if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
            index = (uint8_t)result;
        } else {
            uint16_t value = (uint8_t)result + 4u;
            index = value;
        }
        set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X) + rom16(g, WALK_BLASTER_SPAWN_DUST_DATA + index));
        set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y) + 0x0016u);
        uint16_t own_page = g->dp;
        g->dp = g->x;
        g->a = (high_byte(g->x) << 8) | 0u;
        set_anim(g);
        g->dp = own_page;
    }
}
