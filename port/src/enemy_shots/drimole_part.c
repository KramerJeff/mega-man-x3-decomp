#include "helpers.h"

ROUTINE(update_drimole_part) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: drimole_part_start(g); break;
    case 2u: drimole_part_run(g); break;
    case 4u: drimole_part_remove(g); break;
    case 6u: drimole_part_caught(g); break;
    case 8u: drimole_part_resume(g); break;
    case 0x0Au: drimole_part_skip_stun(g); break;
    default: break;
    }
}

ROUTINE(drimole_part_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_STEP, 0u);
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0u);
    set_obj8(g, OBJ_ACTIVE, obj8(g, OBJ_ACTIVE) | 0x40u);
    set_obj8(g, OBJ_GROUP, obj8(g, OBJ_ATTR));
    set_obj8(g, OBJ_X_ACCEL, 0u);
    set_obj8(g, OBJ_Y_ACCEL, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj16(g, OBJ_X_SPEED, 0u);
    switch (obj8(g, OBJ_PARAM)) {
    case 0u: drimole_body_start(g); break;
    case 2u: drimole_drill_start(g); break;
    case 4u: drimole_pillar_start(g); break;
    default: break;
    }
}

ROUTINE(drimole_body_start) {
    set_obj8(g, OBJ_LAYER, 6u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    set_obj8(g, OBJ_WEAKNESS, 2u);
    set_obj8(g, 0x39u, 0u);
    set_obj16(g, OBJ_Y, obj16(g, OBJ_Y) - 5u);
    set_obj16(g, 0x37u, obj16(g, OBJ_Y));
    set_obj16(g, OBJ_HITBOX, (uint16_t)DRIMOLE_BODY_START_DATA);
    g->a = (high_byte((uint16_t)DRIMOLE_BODY_START_DATA) << 8) | 1u;
    set_anim(g);
    set_obj8(g, OBJ_SUB_STATE, 0u);
}

ROUTINE(drimole_drill_start) {
    set_obj8(g, OBJ_LAYER, 8u);
    set_obj8(g, OBJ_INVULNERABLE, 1u);
    set_obj8(g, OBJ_WEAKNESS, 0x0Du);
    set_obj16(g, OBJ_HITBOX, (uint16_t)DRIMOLE_DRILL_START_DATA);
    set_obj16(g, 0x37u, 4u);
    g->a = 3u;
    set_anim(g);
    set_obj8(g, OBJ_SUB_STATE, 2u);
    set_obj8(g, 0x35u, 8u);
}

ROUTINE(drimole_pillar_start) {
    set_obj8(g, OBJ_LAYER, 8u);
    set_obj8(g, OBJ_INVULNERABLE, 1u);
    set_obj8(g, OBJ_WEAKNESS, 0x0Du);
    set_obj8(g, 0x39u, 0u);
    set_obj16(g, 0x37u, obj16(g, OBJ_Y));
    set_obj16(g, OBJ_HITBOX, rom16(g, DRIMOLE_PILLAR_START_DATA));
    g->a = (rom8(g, DRIMOLE_PILLAR_START_DATA + 1u) << 8) | 6u;
    set_anim(g);
    set_obj8(g, OBJ_SUB_STATE, 4u);
}

ROUTINE(drimole_part_caught) {
    if ((obj8(g, 0x33u) & 0x80u) == 0u) {
        add_obj8(g, OBJ_INVULNERABLE, -1);
        if (obj8(g, OBJ_INVULNERABLE) != 0u) {
            drimole_part_run(g);
            return;
        }
    }
    run_gravity_well_catch(g);
}

ROUTINE(drimole_part_resume) {
    set_obj8(g, OBJ_STATE, 2u);
    drimole_part_run(g);
}

ROUTINE(drimole_part_skip_stun) {
    if (obj8(g, OBJ_HEALTH) != 0u) {
        set_obj8(g, OBJ_INVULNERABLE, 0u);
        drimole_part_run(g);
        return;
    }
    set_obj8(g, 0x35u, 0x60u);
    set_obj8(g, OBJ_STATE, 4u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
}

ROUTINE(drimole_part_run) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: drimole_body_run(g); break;
    case 2u: drimole_drill_run(g); break;
    case 4u: drimole_pillar_run(g); break;
    default: break;
    }
}

ROUTINE(drimole_part_remove) {
    uint16_t second = g->y;
    uint8_t index = 0u;
    uint8_t index_2 = 0u;
    if (obj8(g, OBJ_SUB_STATE) != 0u) {
        index = (uint8_t)g->y;
    } else {
        drimole_part_blink_with_owner(g);
        set_obj8(g, OBJ_ATTR, near8(g, obj16(g, 0x3Cu) + OBJ_ATTR));
        if (near8(g, obj16(g, 0x3Cu) + 0x3Bu) != 2u) {
            index_2 = second;
            g->y = index_2;
            return;
        }
        index = second;
    }
    remove_enemy(g);
    index_2 = index;
    g->y = index_2;
}

ROUTINE(drimole_body_run) {
    set_a8(g, 0x40u);
    draw_within_margin(g);
    switch (obj8(g, OBJ_STEP)) {
    case 0u: drimole_body_spawn_parts(g); break;
    case 2u: drimole_body_wait_for_drill(g); break;
    case 4u: drimole_body_wait_for_drill_end(g); break;
    case 6u: drimole_body_drop(g); break;
    case 8u: drimole_body_landed(g); break;
    default: break;
    }
    hurt_player_on_touch(g);
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | obj8(g, OBJ_GROUP));
    object_face_player(g);
    set_obj8(g, OBJ_GROUP, obj8(g, OBJ_ATTR));
    take_shot_hits(g);
    if (!g->z) {
        if (g->n) {
            set_obj8(g, 0x35u, 0x60u);
            set_obj8(g, OBJ_STATE, 4u);
            set_obj8(g, OBJ_SUB_STATE, 0u);
            return;
        }
        set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xF1u);
    }
}

ROUTINE(drimole_body_spawn_parts) {
    uint16_t second = g->y;
    if (near8(g, obj16(g, 0x3Eu) + OBJ_SUB_STATE) != 0u) {
        drimole_body_spawn_drill(g);
        drimole_body_spawn_pillar(g);
        set_obj8(g, OBJ_STEP, 2u);
    }
    g->y = (uint8_t)second;
}

ROUTINE(drimole_body_wait_for_drill) {
    if ((uint16_t)(near16(g, obj16(g, 0x3Eu) + OBJ_Y) + 0x0010u) == obj16(g, OBJ_Y)) {
        set_obj8(g, OBJ_STEP, 4u);
    }
    g->y = (uint8_t)g->y;
}

ROUTINE(drimole_body_wait_for_drill_end) {
    if (near8(g, obj16(g, 0x3Eu) + OBJ_STEP) == 8u) {
        set_obj8(g, 0x39u, 1u);
    }
    if (near8(g, obj16(g, 0x3Eu) + OBJ_STATE) != 4u) {
        g->y = (uint8_t)g->y;
        return;
    }
    set_obj16(g, OBJ_Y_SPEED, 0xFFA0u);
    set_obj8(g, 0x35u, 0x30u);
    g->a = 0xFF07u;
    set_anim(g);
    set_obj8(g, OBJ_STEP, 6u);
}

ROUTINE(drimole_body_drop) {
    add_obj8(g, 0x35u, -1);
    uint8_t index = 0u;
    if (obj8(g, 0x35u) != 0u) {
        index = (uint8_t)g->y;
    } else {
        add_obj8(g, 0x35u, 1);
        move_brake_both_signed(g);
        step_anim(g);
        if (((uint16_t)(obj16(g, OBJ_Y) - obj16(g, 0x37u)) & 0x8000u) != 0u) {
            index = (uint8_t)g->y;
        } else {
            set_obj16(g, OBJ_Y, obj16(g, 0x37u));
            g->a = 1u;
            set_anim(g);
            set_obj16(g, OBJ_STEP, 8u);
            index = (uint8_t)g->y;
        }
    }
    g->y = index;
}

ROUTINE(drimole_body_landed) {
    (void)g;
}

ROUTINE(drimole_drill_run) {
    set_a8(g, 0x40u);
    draw_within_margin(g);
    if (obj8(g, OBJ_STEP) != 6u) {
        step_anim(g);
    }
    switch (obj8(g, OBJ_STEP)) {
    case 0u: drimole_drill_extend(g); break;
    case 2u: drimole_drill_start_motor(g); break;
    case 4u: drimole_drill_climb(g); break;
    case 6u: drimole_drill_pause(g); break;
    case 8u: drimole_drill_shake(g); break;
    default: break;
    }
    if (near8(g, obj16(g, 0x3Eu) + OBJ_STATE) != 4u) {
        set_obj8(g, OBJ_ATTR, near8(g, obj16(g, 0x3Eu) + OBJ_ATTR));
        g->y = (uint8_t)g->y;
        return;
    }
    set_obj8(g, OBJ_STATE, 4u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    g->y = (uint8_t)g->y;
}

ROUTINE(drimole_drill_extend) {
    drimole_drill_check_body_destroyed(g);
    if (g->z && obj8(g, OBJ_FRAME_FLAGS) != 0u) {
        add_obj16(g, OBJ_Y, -2);
        add_obj8(g, 0x35u, -1);
        if (obj8(g, 0x35u) == 0u) {
            set_obj8(g, OBJ_STEP, 2u);
        }
    }
}

ROUTINE(drimole_drill_start_motor) {
    drimole_drill_check_body_destroyed(g);
    if (g->z) {
        drimole_drill_spawn_puff(g);
        set_obj8(g, 0x35u, 1u);
        set_obj8(g, OBJ_STEP, 6u);
        set_obj8(g, 0x36u, 4u);
        set_obj8(g, OBJ_PROBE_Y, 0xF9u);
        set_obj8(g, OBJ_PROBE_X, 0u);
    }
}

ROUTINE(drimole_drill_climb) {
    drimole_drill_check_body_destroyed(g);
    uint16_t second_2 = g->y;
    uint8_t index = 0u;
    if (!g->z) {
        index = (uint8_t)g->y;
    } else {
        set_obj16(g, OBJ_Y, obj16(g, OBJ_Y) - obj16(g, 0x37u));
        drimole_drill_pull_body(g);
        add_obj8(g, 0x35u, -1);
        if (obj8(g, 0x35u) == 0u) {
            set_obj16(g, 0x37u, obj16(g, OBJ_Y));
            set_obj16(g, OBJ_Y, obj16(g, OBJ_Y) & 0xFFFDu);
            set_obj8(g, 0x35u, 0x30u);
            set_obj8(g, OBJ_STEP, 8u);
            return;
        }
        if (obj8(g, 0x36u) != 0u) {
            index = second_2;
        } else {
            add_obj8(g, 0x35u, 1);
            probe_terrain_long(g);
            uint16_t second = g->y;
            if (((uint8_t)g->a & 0x7Fu) == 0u) {
                index = (uint8_t)g->y;
            } else {
                drimole_drill_spawn_roof_dust(g);
                set_obj8(g, 0x37u, 0u);
                set_obj8(g, 0x37u, 2u);
                add_obj8(g, 0x36u, 1);
                index = second;
            }
        }
    }
    g->y = index;
}

ROUTINE(drimole_drill_pause) {
    drimole_drill_check_body_destroyed(g);
    if (g->z) {
        add_obj8(g, 0x35u, -1);
        if (obj8(g, 0x35u) == 0u) {
            set_obj8(g, OBJ_STEP, obj8(g, 0x36u));
            if (obj8(g, 0x36u) == 4u) {
                set_obj8(g, 0x35u, 7u);
            }
            set_obj8(g, 0x36u, 0u);
        }
    }
}

ROUTINE(drimole_drill_shake) {
    drimole_drill_check_body_destroyed(g);
    if (g->z) {
        add_obj8(g, 0x35u, -1);
        if (obj8(g, 0x35u) != 0u) {
            set_obj8(g, OBJ_Y, obj8(g, OBJ_Y) ^ 2u);
            play_sound_centred(g, 0x45u);
            drimole_drill_pull_body(g);
            return;
        }
        set_obj8(g, OBJ_STATE, 4u);
        set_obj8(g, OBJ_SUB_STATE, 4u);
    }
}

ROUTINE(drimole_pillar_run) {
    uint8_t index = 0u;
    if (obj8(g, OBJ_STEP) == 6u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, OBJ_CONTACT, 0x80u);
        platform_push_player(g);
        touch_player(g);
        push_vehicle_out(g);
        index = (uint8_t)g->y;
    }
    g->y = index;
    switch (obj8(g, OBJ_STEP)) {
    case 0u: drimole_pillar_wait_for_climb(g); break;
    case 2u: drimole_pillar_hold(g); break;
    case 4u: drimole_pillar_grow(g); break;
    case 6u: drimole_pillar_explode(g); break;
    default: break;
    }
    uint8_t index_2 = 0u;
    if (obj8(g, OBJ_STATE) == 4u) {
        index_2 = (uint8_t)g->y;
    } else {
        if (near8(g, obj16(g, 0x3Eu) + OBJ_STATE) == 4u) {
            set_obj8(g, OBJ_STEP, 6u);
            set_obj8(g, 0x35u, 0x30u);
        }
        set_obj8(g, OBJ_ATTR, near8(g, obj16(g, 0x3Eu) + OBJ_ATTR));
        index_2 = (uint8_t)g->y;
    }
    g->y = index_2;
}

ROUTINE(drimole_pillar_wait_for_climb) {
    uint16_t second = g->y;
    set_a8(g, 0x40u);
    draw_within_margin(g);
    uint16_t index = 0u;
    if ((uint16_t)(near16(g, obj16(g, 0x3Eu) + OBJ_Y) - 0x003Bu) == obj16(g, OBJ_Y)) {
        index = second;
    } else {
        set_obj8(g, 0x35u, 3u);
        set_obj8(g, OBJ_STEP, 4u);
        step_anim(g);
        index = g->y;
    }
    g->y = (uint8_t)index;
}

ROUTINE(drimole_pillar_hold) {
    set_a8(g, 0x40u);
    draw_within_margin(g);
}

ROUTINE(drimole_pillar_grow) {
    set_a8(g, 0x40u);
    draw_within_margin(g);
    step_anim(g);
    add_obj8(g, 0x35u, -1);
    uint8_t index = 0u;
    if (obj8(g, 0x35u) != 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, 0x35u, 4u);
        if (obj8(g, 0x39u) == 0x0Bu) {
            index = (uint8_t)g->y;
        } else {
            uint8_t value = obj8(g, 0x39u) << 1;
            add_obj8(g, 0x39u, 1);
            set_obj16(g, OBJ_HITBOX, rom16(g, DRIMOLE_PILLAR_START_DATA + value));
            index = value;
        }
    }
    if (near8(g, obj16(g, 0x3Eu) + 0x39u) != 0u) {
        add_obj8(g, 0x39u, -1);
        set_obj8(g, OBJ_STEP, 2u);
    }
    g->y = index;
}

ROUTINE(drimole_pillar_explode) {
    uint8_t value = obj8(g, 0x39u) << 1;
    set_ram16(g, 0u, 0u);
    set_ram16(g, 2u, rom16(g, DRIMOLE_PILLAR_EXPLODE_DATA + value));
    set_ram16(g, 4u, 0x0010u);
    set_ram16(g, 6u, (rom16(g, DRIMOLE_PILLAR_EXPLODE_DATA_2 + value) >> 1) + rom16(g, DRIMOLE_PILLAR_EXPLODE_DATA_2 + value));
    set_ram8(g, 8u, 7u);
    spawn_random_explosions(g);
    drimole_part_blink_with_owner(g);
    if (near8(g, obj16(g, 0x3Cu) + 0x3Bu) == 2u) {
        set_obj8(g, OBJ_STATE, 4u);
        set_obj8(g, OBJ_SUB_STATE, 4u);
    }
    g->y = value;
}

ROUTINE(drimole_body_spawn_drill) {
    uint16_t second = g->y;
    find_enemy_shot_slot(g);
    if (g->z) {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x14u);
        set_near8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
        set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
        set_near8(g, g->x + OBJ_ATTR, obj8(g, OBJ_GROUP));
        set_near8(g, g->x + OBJ_PARAM, 2u);
        set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X));
        set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y));
        set_near16(g, g->x + 0x3Cu, obj16(g, 0x3Cu));
        set_near16(g, g->x + 0x3Eu, g->dp);
        set_obj16(g, 0x3Eu, g->x);
    }
    g->y = (uint8_t)second;
}

ROUTINE(drimole_body_spawn_pillar) {
    uint16_t second = g->y;
    find_enemy_shot_slot(g);
    if (g->z) {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x14u);
        set_near8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
        set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
        set_near8(g, g->x + OBJ_ATTR, obj8(g, OBJ_GROUP));
        set_near8(g, g->x + OBJ_PARAM, 4u);
        set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X));
        set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y) - 0x003Bu);
        set_near16(g, g->x + 0x3Cu, obj16(g, 0x3Cu));
        set_near16(g, g->x + 0x3Eu, g->dp);
    }
    g->y = (uint8_t)second;
}

ROUTINE(drimole_drill_spawn_roof_dust) {
    uint16_t second = g->y;
    find_effect_slot(g);
    uint8_t index = 0u;
    if (!g->z) {
        index = second;
    } else {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x16u);
        set_near8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
        set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
        set_near8(g, g->x + OBJ_ATTR, obj8(g, OBJ_GROUP));
        set_near8(g, g->x + OBJ_PARAM, 8u);
        set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X));
        set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y) - 0x000Cu);
        set_near16(g, g->x + OBJ_Y_ACCEL, obj16(g, 0x3Cu));
        index = second;
    }
    g->y = index;
}

ROUTINE(drimole_drill_spawn_puff) {
    uint16_t second = g->y;
    find_effect_slot(g);
    uint16_t index = 0u;
    if (!g->z) {
        index = second;
    } else {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x21u);
        set_near8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
        set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
        set_near8(g, g->x + OBJ_ATTR, obj8(g, OBJ_GROUP));
        set_near8(g, g->x + OBJ_Y_ACCEL, 5u);
        set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X));
        set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y) + 0x0014u);
        set_near16(g, g->x + OBJ_Y_SPEED, 0u);
        play_sound_centred(g, 0x13u);
        index = (uint8_t)second;
    }
    g->y = (uint8_t)index;
}

ROUTINE(drimole_drill_pull_body) {
    set_near16(g, obj16(g, 0x3Eu) + OBJ_Y, obj16(g, OBJ_Y) + 0x0010u);
    g->y = (uint8_t)g->y;
}

ROUTINE(drimole_drill_check_body_destroyed) {
    uint16_t index = 0u;
    if (near8(g, obj16(g, 0x3Eu) + OBJ_STATE) != 4u) {
        index = 0u;
    } else {
        set_obj8(g, OBJ_STATE, near8(g, obj16(g, 0x3Eu) + OBJ_STATE));
        set_obj8(g, OBJ_SUB_STATE, obj8(g, OBJ_STATE));
        set_obj8(g, 0x35u, 0x30u);
        index = 1u;
    }
    g->y = (uint8_t)index;
    g->z = (uint8_t)index == 0u;
}

ROUTINE(drimole_part_blink_with_owner) {
    uint16_t second = g->y;
    if (near8(g, obj16(g, 0x3Cu) + 0x3Bu) != 1u) {
        g->y = (uint8_t)g->y;
        return;
    }
    set_a8(g, 0x40u);
    draw_within_margin(g);
    g->y = (uint8_t)second;
}
