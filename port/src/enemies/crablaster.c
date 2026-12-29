#include "helpers.h"

ROUTINE(update_crablaster) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: crablaster_start(g); break;
    case 2u: crablaster_run(g); break;
    case 4u: crablaster_remove(g); break;
    case 6u: crablaster_caught(g); break;
    case 8u: crablaster_resume(g); break;
    case 0x0Au: crablaster_stunned(g); break;
    default: break;
    }
}

ROUTINE(crablaster_start) {
    init_object(g);
    set_obj8(g, OBJ_LAYER, 6u);
    object_face_player(g);
    set_obj8(g, OBJ_GROUP, (obj8(g, OBJ_PARAM) & 0x80u) | obj8(g, OBJ_ATTR));
    set_obj8(g, OBJ_SUB_STATE, 4u);
    set_obj8(g, 0x35u, 0u);
    set_obj8(g, 0x3Au, 0u);
    set_obj8(g, 0x3Bu, 0u);
    set_obj8(g, 0x39u, 0u);
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0u);
    set_obj8(g, 0x37u, 0x30u);
    set_obj8(g, 0x38u, 0u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)CRABLASTER_START_DATA);
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj8(g, OBJ_Y_ACCEL, 0u);
    g->a = (high_byte((uint16_t)CRABLASTER_START_DATA) << 8) | 0u;
    set_anim(g);
}

ROUTINE(crablaster_caught) {
    if ((obj8(g, 0x33u) & 0x80u) == 0u) {
        add_obj8(g, OBJ_INVULNERABLE, -1);
        if (obj8(g, OBJ_INVULNERABLE) != 0u) {
            crablaster_run(g);
            return;
        }
    }
    run_gravity_well_catch(g);
}

ROUTINE(crablaster_resume) {
    set_obj8(g, OBJ_STATE, 2u);
    crablaster_run(g);
}

ROUTINE(crablaster_stunned) {
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | obj8(g, OBJ_GROUP));
    run_enemy_stun(g);
    if (obj8(g, 0x3Au) == 0u) {
        if (obj8(g, OBJ_HEALTH) == 0u || (obj8(g, OBJ_HEALTH) & 0x80u) != 0u) {
            set_obj8(g, OBJ_SUB_STATE, 0u);
            set_obj8(g, OBJ_STATE, 4u);
            return;
        }
        if ((int8_t)(obj8(g, OBJ_HEALTH) - 5u) < 0) {
            set_obj8(g, OBJ_INVULNERABLE, 0u);
            set_obj8(g, OBJ_STATE, 2u);
            set_obj8(g, OBJ_SUB_STATE, 8u);
        }
    }
}

ROUTINE(crablaster_run) {
    uint16_t second = g->y;
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | obj8(g, OBJ_GROUP));
    draw_on_screen(g);
    uint8_t index_2 = 0u;
    if (obj8(g, OBJ_VISIBLE) != 0u) {
        step_anim(g);
        switch (obj8(g, OBJ_SUB_STATE)) {
        case 0u: crablaster_step(g); break;
        case 2u: crablaster_check_path(g); break;
        case 4u: crablaster_fire(g); break;
        case 6u: crablaster_raise_barrier(g); break;
        case 8u: crablaster_lose_guns(g); break;
        default: break;
        }
        uint8_t index = 0u;
        if (obj8(g, 0x3Bu) != 0u) {
            index = (uint8_t)g->y;
        } else {
            take_shot_hits(g);
            if (g->z) {
                index = (uint8_t)g->y;
            } else {
                if (g->n) {
                    set_obj8(g, OBJ_SUB_STATE, 0u);
                    index_2 = (uint8_t)g->y;
                    set_obj8(g, OBJ_STATE, 4u);
                    g->y = index_2;
                    return;
                }
                if (obj8(g, 0x3Au) == 0u && (int8_t)((obj8(g, OBJ_HEALTH) & 0x7Fu) - 5u) < 0) {
                    set_obj8(g, OBJ_SUB_STATE, 8u);
                    return;
                }
                set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xF1u);
                index = (uint8_t)g->y;
            }
        }
        g->y = index;
        hurt_player_on_touch(g);
        return;
    }
    set_obj8(g, OBJ_SUB_STATE, 2u);
    index_2 = second;
    set_obj8(g, OBJ_STATE, 4u);
    g->y = index_2;
}

ROUTINE(crablaster_step) {
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u) {
        set_obj8(g, 0x36u, 9u);
        add_obj8(g, 0x39u, 1);
        set_obj8(g, OBJ_SUB_STATE, 2u);
        uint8_t value = 0u;
        if (obj8(g, 0x3Au) != 0u) {
            value = 1u;
        } else {
            value = 0u;
        }
        start_anim(g, value);
        return;
    }
    if (obj8(g, 0x35u) == 0u) {
        if ((obj8(g, OBJ_FRAME_FLAGS) & 0x0Fu) == 0u) {
            return;
        }
        add_obj8(g, 0x35u, 1);
        uint16_t value_2 = 0u;
        if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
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

ROUTINE(crablaster_check_path) {
    uint16_t second = g->y;
    add_obj8(g, 0x36u, -1);
    uint8_t index = 0u;
    if (obj8(g, 0x36u) == 0u) {
        crablaster_check_seven_steps(g);
        uint8_t index_2 = 0u;
        if (!g->z) {
            index_2 = second;
        } else {
            crablaster_probe_ahead(g);
            if (((uint8_t)g->a & 3u) != 0u) {
                index_2 = (uint8_t)g->y;
            } else {
                crablaster_probe_footing(g);
                if (((uint8_t)g->a & 7u) != 0u) {
                    set_obj8(g, OBJ_SUB_STATE, 0u);
                    set_obj8(g, 0x35u, 0u);
                    uint8_t value = 0u;
                    if (obj8(g, 0x3Au) != 0u) {
                        value = 0x0Du;
                    } else {
                        value = 2u;
                    }
                    start_anim(g, value);
                    index = (uint8_t)g->y;
                    g->y = index;
                    return;
                }
                index_2 = (uint8_t)g->y;
            }
        }
        set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) ^ 0x40u);
        set_obj8(g, OBJ_GROUP, obj8(g, OBJ_ATTR));
        set_obj8(g, 0x39u, 0u);
        set_obj8(g, 0x37u, 1u);
        uint8_t value_2 = 0u;
        if (obj8(g, 0x3Au) == 0u) {
            value_2 = 4u;
        } else {
            value_2 = 6u;
        }
        set_obj8(g, OBJ_SUB_STATE, value_2);
        g->y = index_2;
        return;
    }
    index = (uint8_t)g->y;
    g->y = index;
}

ROUTINE(crablaster_remove) {
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | obj8(g, OBJ_GROUP));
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
            value = 5u;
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

ROUTINE(crablaster_fire) {
    add_obj8(g, 0x37u, -1);
    if (obj8(g, 0x37u) == 0u) {
        if (obj8(g, 0x38u) == 0u) {
            set_obj8(g, 0x37u, 0x30u);
            set_obj8(g, 0x38u, 0u);
            crablaster_spawn_shot(g);
            add_obj8(g, 0x38u, 1);
            crablaster_spawn_shot(g);
            set_obj8(g, 0x38u, 1u);
            return;
        }
        set_obj8(g, 0x38u, 0u);
        set_obj8(g, OBJ_SUB_STATE, 0u);
    }
}

ROUTINE(crablaster_raise_barrier) {
    uint16_t second = g->y;
    add_obj8(g, 0x37u, -1);
    if (obj8(g, 0x37u) == 0u) {
        if (obj8(g, 0x38u) == 1u) {
            crablaster_spawn_barrier(g);
            set_obj8(g, 0x3Bu, 1u);
            set_obj8(g, 0x37u, 0x1Du);
            set_obj8(g, 0x38u, 4u);
            g->y = (uint8_t)second;
            return;
        }
        uint8_t value = 0u;
        uint8_t value_2 = 0u;
        if (obj8(g, 0x38u) == 2u) {
            value = 0x90u;
            value_2 = 3u;
        } else if (obj8(g, 0x38u) == 3u) {
            value = 0x1Du;
            value_2 = 4u;
        } else {
            if (obj8(g, 0x38u) != 4u) {
                set_obj8(g, 0x38u, 1u);
                set_obj8(g, 0x37u, 0x1Du);
                g->y = (uint8_t)g->y;
                return;
            }
            set_obj8(g, 0x36u, 1u);
            set_obj8(g, OBJ_SUB_STATE, 0u);
            value = 0u;
            value_2 = 2u;
        }
        set_obj8(g, 0x38u, value_2);
        set_obj8(g, 0x37u, value);
    }
    g->y = (uint8_t)g->y;
}

ROUTINE(crablaster_lose_guns) {
    set_ram8(g, 0u, 2u);
    set_ram8(g, 1u, 0x2Bu);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 6u);
    set_obj8(g, 0x38u, 0u);
    start_anim(g, 1u);
    set_obj8(g, 0x37u, 4u);
    set_obj8(g, 0x3Au, 1u);
    set_a8(g, 4u);
    spawn_debris_piece(g);
    set_a8(g, 5u);
    spawn_debris_piece(g);
    set_a8(g, 6u);
    spawn_debris_piece(g);
    set_a8(g, 7u);
    spawn_debris_piece(g);
}

ROUTINE(crablaster_probe_ahead) {
    uint8_t index = 0u;
    if ((obj8(g, OBJ_ATTR) & 0x80u) == 0u) {
        index = 9u;
    } else {
        index = 0xF7u;
    }
    set_obj8(g, OBJ_PROBE_Y, index);
    uint8_t index_2 = 0u;
    if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
        index_2 = 0x18u;
    } else {
        index_2 = 0xE8u;
    }
    set_obj8(g, OBJ_PROBE_X, index_2);
    probe_terrain_long(g);
}

ROUTINE(crablaster_probe_footing) {
    uint8_t index = 0u;
    if ((obj8(g, OBJ_ATTR) & 0x80u) == 0u) {
        index = 0x11u;
    } else {
        index = 0xEFu;
    }
    set_obj8(g, OBJ_PROBE_Y, index);
    probe_terrain_long(g);
}

ROUTINE(crablaster_check_seven_steps) {
    if (obj8(g, 0x39u) != 7u) {
        g->z = true;
        return;
    }
    g->z = false;
}

ROUTINE(crablaster_spawn_shot) {
    uint16_t second = g->y;
    find_enemy_shot_slot(g);
    uint16_t index = 0u;
    if (!g->z) {
        index = second;
    } else {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 9u);
        set_near8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
        set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
        set_near8(g, g->x + OBJ_LAYER, 6u);
        set_near8(g, g->x + OBJ_ATTR, obj8(g, OBJ_GROUP));
        set_near8(g, g->x + OBJ_PARAM, 0u);
        uint8_t value = 0u;
        if ((obj8(g, OBJ_GROUP) & 0x80u) == 0u) {
            value = obj8(g, 0x38u);
        } else {
            value = obj8(g, 0x38u) + 2u;
        }
        set_near8(g, g->x + 0x38u, value);
        uint16_t value_3 = (high_byte(g->a) << 8) | (uint8_t)(value << 2);
        set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X) + rom16(g, CRABLASTER_SPAWN_SHOT_DATA + value_3));
        uint16_t value_2 = obj16(g, OBJ_Y) + rom16(g, CRABLASTER_SPAWN_SHOT_DATA_2 + value_3);
        set_near16(g, g->x + OBJ_Y, value_2);
        play_sound_centred(g, 0x38u);
        index = (uint8_t)(value << 2);
    }
    g->y = (uint8_t)index;
}

ROUTINE(crablaster_spawn_barrier) {
    uint16_t second = g->y;
    find_enemy_shot_slot(g);
    if (g->z) {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 9u);
        set_near8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
        set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
        set_near8(g, g->x + OBJ_LAYER, 4u);
        set_near8(g, g->x + OBJ_ATTR, obj8(g, OBJ_GROUP));
        set_near8(g, g->x + OBJ_PARAM, 1u);
        set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X));
        set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y));
        set_near16(g, g->x + 0x3Eu, g->dp);
    }
    g->y = (uint8_t)second;
}
