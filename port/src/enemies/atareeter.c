#include "helpers.h"

ROUTINE(update_atareeter) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: atareeter_start(g); break;
    case 2u: atareeter_run(g); break;
    case 4u: atareeter_remove(g); break;
    case 6u: atareeter_caught(g); break;
    case 8u: atareeter_resume(g); break;
    case 0x0Au: atareeter_stunned(g); break;
    default: break;
    }
}

ROUTINE(atareeter_start) {
    init_object(g);
    set_obj8(g, OBJ_LAYER, 6u);
    object_face_player(g);
    set_obj8(g, OBJ_GROUP, obj8(g, OBJ_ATTR));
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
    set_obj8(g, OBJ_Y_ACCEL, 0u);
    set_obj8(g, OBJ_X_ACCEL, 0u);
    set_obj8(g, 0x35u, 1u);
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0u);
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)ATAREETER_START_DATA);
    set_obj8(g, 0x36u, 0x10u);
    g->a = (high_byte((uint16_t)ATAREETER_START_DATA) << 8) | 0u;
    set_anim(g);
}

ROUTINE(atareeter_caught) {
    if ((obj8(g, 0x33u) & 0x80u) == 0u) {
        add_obj8(g, OBJ_INVULNERABLE, -1);
        if (obj8(g, OBJ_INVULNERABLE) != 0u) {
            atareeter_run(g);
            return;
        }
    }
    run_gravity_well_catch(g);
}

ROUTINE(atareeter_resume) {
    set_obj8(g, OBJ_STATE, 2u);
    atareeter_run(g);
}

ROUTINE(atareeter_stunned) {
    run_enemy_stun(g);
}

ROUTINE(atareeter_run) {
    uint16_t second = g->y;
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | obj8(g, OBJ_GROUP));
    move_object(g);
    draw_on_screen(g);
    uint8_t index = 0u;
    if (obj8(g, OBJ_VISIBLE) != 0u) {
        step_anim(g);
        switch (obj8(g, OBJ_SUB_STATE)) {
        case 0u: atareeter_wait(g); break;
        case 2u: atareeter_wake(g); break;
        case 4u: atareeter_walk(g); break;
        case 6u: atareeter_stop(g); break;
        case 8u: atareeter_do_nothing(g); break;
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
            if (ram8(g, WRAM_HIT_SHOT_TYPE) == 9u) {
                set_obj8(g, 0x35u, 0u);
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

ROUTINE(atareeter_remove) {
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
        set_a8(g, 0u);
        drop_random_item(g);
    }
    remove_and_respawn(g);
}

ROUTINE(atareeter_wait) {
    add_obj8(g, 0x36u, -1);
    uint8_t index = 0u;
    if (obj8(g, 0x36u) != 0u) {
        index = (uint8_t)g->y;
    } else {
        start_anim(g, 1u);
        set_obj8(g, OBJ_SUB_STATE, 2u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(atareeter_wake) {
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        uint16_t value = 0u;
        if ((obj8(g, OBJ_ATTR) & 0x40u) != 0u) {
            value = 0x0020u;
        } else {
            value = 0xFFE0u;
        }
        set_obj16(g, OBJ_X_SPEED, value);
        g->a = (high_byte(value) << 8) | 3u;
        set_anim(g);
        set_obj8(g, OBJ_SUB_STATE, 4u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(atareeter_walk) {
    if ((ram8(g, WRAM_TASK_FRAMES) & 7u) == 0u) {
        g->y = 0u;
        atareeter_spawn_dust(g);
        g->y = 1u;
        atareeter_spawn_dust(g);
    }
    if (obj8(g, 0x35u) != 0u) {
        atareeter_probe_floor_below(g);
        if (((uint8_t)g->a & 0x7Fu) != 0u && ((uint8_t)g->a & 0x7Fu) != 0x3Fu) {
            atareeter_eat_floor(g);
        }
    }
    atareeter_probe_wall(g);
    if (((uint8_t)g->a & 0x7Fu) == 0u) {
        atareeter_probe_floor_ahead(g);
        if (((uint8_t)g->a & 0x7Fu) != 0u && ((uint8_t)g->a & 0x7Fu) != 4u && ((uint8_t)g->a & 0x7Fu) != 3u) {
            return;
        }
    }
    start_anim(g, 4u);
    set_obj8(g, OBJ_X_SPEED, 0u);
    set_obj8(g, OBJ_X_SPEED + 1u, 0u);
    set_obj8(g, OBJ_SUB_STATE, 6u);
}

ROUTINE(atareeter_stop) {
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        start_anim(g, 0u);
        set_obj8(g, OBJ_SUB_STATE, 8u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(atareeter_do_nothing) {
    (void)g;
}

ROUTINE(atareeter_probe_wall) {
    uint8_t value = 0u;
    if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
        value = 0xEBu;
    } else {
        value = 0x15u;
    }
    set_obj8(g, OBJ_PROBE_X, value);
    set_obj8(g, OBJ_PROBE_Y, 0xFBu);
    probe_terrain_long(g);
}

ROUTINE(atareeter_probe_floor_ahead) {
    uint8_t value = 0u;
    if ((obj8(g, OBJ_ATTR) & 0x40u) != 0u) {
        value = 0x16u;
    } else {
        value = 0xEAu;
    }
    set_obj8(g, OBJ_PROBE_X, value);
    set_obj8(g, OBJ_PROBE_Y, 2u);
    probe_terrain_long(g);
}

ROUTINE(atareeter_eat_floor) {
    set_ram16(g, 0u, obj16(g, OBJ_X));
    set_ram16(g, 2u, obj16(g, OBJ_Y) + 8u);
    get_block_long(g);
    if (g->a == 0x0015u || g->a == 0x0016u || g->a == 0x0018u || g->a == 0x0019u) {
        set_ram16(g, 0x002Cu, obj16(g, OBJ_X));
        set_ram16(g, 0x002Eu, obj16(g, OBJ_Y) + 8u);
        set_a8(g, 1u);
        change_blocks_at(g);
        set_ram8(g, 0u, 2u);
        set_ram8(g, 1u, 0x2Bu);
        random(g);
        set_a8(g, rom8(g, ATAREETER_EAT_FLOOR_DATA + (ram8(g, WRAM_RANDOM_SEED) & 3u)));
        spawn_debris_piece(g);
        random(g);
        set_a8(g, rom8(g, ATAREETER_EAT_FLOOR_DATA + (ram8(g, WRAM_RANDOM_SEED) & 3u)));
        spawn_debris_piece(g);
        random(g);
        set_a8(g, rom8(g, ATAREETER_EAT_FLOOR_DATA + (ram8(g, WRAM_RANDOM_SEED) & 3u)));
        spawn_debris_piece(g);
    }
}

ROUTINE(atareeter_probe_floor_below) {
    set_obj8(g, OBJ_PROBE_X, 0u);
    set_obj8(g, OBJ_PROBE_Y, 8u);
    probe_terrain_long(g);
}

ROUTINE(atareeter_spawn_dust) {
    uint16_t second = g->y;
    find_effect_slot(g);
    if (g->z) {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x10u);
        set_near8(g, g->x + OBJ_STATE, 1u);
        set_near8(g, g->x + OBJ_SUB_STATE, 0x10u);
        set_near8(g, g->x + OBJ_STEP, 0u);
        set_near8(g, g->x + OBJ_TILE_BASE, 0u);
        set_near8(g, g->x + OBJ_ATTR, 0x24u);
        set_near8(g, g->x + OBJ_SPRITE_SET, 0x17u);
        set_near8(g, g->x + OBJ_LAYER, 2u);
        uint8_t value_3 = second << 1;
        uint16_t index = 0u;
        if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
            index = (high_byte(g->a) << 8) | value_3;
        } else {
            uint8_t value_2 = value_3 + 4u;
            uint16_t value = (high_byte(g->a) << 8) | value_2;
            index = value;
        }
        set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X) + rom16(g, ATAREETER_SPAWN_DUST_DATA + index));
        set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y) + 4u);
        set_near16(g, g->x + OBJ_Y_SPEED, 0x0040u);
        set_near16(g, g->x + OBJ_X_SPEED, 0u);
        uint16_t own_page = g->dp;
        g->dp = g->x;
        g->a = (high_byte(g->x) << 8) | 0u;
        set_anim(g);
        g->dp = own_page;
    }
}
