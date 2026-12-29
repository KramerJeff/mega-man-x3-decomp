#include "helpers.h"

ROUTINE(update_notor_banger) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: notor_banger_start(g); break;
    case 2u: notor_banger_run(g); break;
    case 4u: notor_banger_remove(g); break;
    case 6u: notor_banger_caught(g); break;
    case 8u: notor_banger_resume(g); break;
    case 0x0Au: notor_banger_stunned(g); break;
    default: break;
    }
}

ROUTINE(notor_banger_start) {
    init_object(g);
    set_obj8(g, OBJ_LAYER, 8u);
    set_obj8(g, 0x3Bu, ram8(g, WRAM_SECTION_DATA));
    set_obj8(g, OBJ_X_ACCEL, 0u);
    set_obj8(g, OBJ_Y_ACCEL, 0u);
    object_face_player(g);
    set_obj8(g, OBJ_GROUP, obj8(g, OBJ_ATTR));
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    set_obj8(g, 0x38u, 0u);
    set_obj8(g, 0x35u, 0x1Eu);
    set_obj16(g, OBJ_HITBOX, (uint16_t)NOTOR_BANGER_START_DATA);
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 2u);
    g->a = (high_byte((uint16_t)NOTOR_BANGER_START_DATA) << 8) | 0u;
    set_anim(g);
}

ROUTINE(notor_banger_caught) {
    if ((obj8(g, 0x33u) & 0x80u) == 0u) {
        add_obj8(g, OBJ_INVULNERABLE, -1);
        if (obj8(g, OBJ_INVULNERABLE) != 0u) {
            notor_banger_run(g);
            return;
        }
    }
    run_gravity_well_catch(g);
}

ROUTINE(notor_banger_resume) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    notor_banger_run(g);
}

ROUTINE(notor_banger_stunned) {
    run_enemy_stun(g);
}

ROUTINE(notor_banger_run) {
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | obj8(g, OBJ_GROUP));
    draw_on_screen(g);
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        if ((obj8(g, OBJ_PARAM) & 0x80u) != 0u && ram8(g, WRAM_SECTION_DATA) == obj8(g, 0x3Bu)) {
            return;
        }
        set_obj8(g, OBJ_STATE, 4u);
        set_obj8(g, OBJ_SUB_STATE, 2u);
        return;
    }
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: notor_banger_wait(g); break;
    case 2u: notor_banger_aim(g); break;
    case 4u: notor_banger_fire(g); break;
    case 6u: notor_banger_lower_cannon(g); break;
    case 8u: notor_banger_jump(g); break;
    default: break;
    }
    take_shot_hits(g);
    if (!g->z) {
        if (g->n) {
            set_obj8(g, OBJ_STATE, 4u);
            set_obj8(g, OBJ_SUB_STATE, 0u);
            return;
        }
        set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xF1u);
    }
    hurt_player_on_touch(g);
    step_anim(g);
}

ROUTINE(notor_banger_wait) {
    uint16_t second = g->y;
    object_face_player(g);
    set_obj8(g, OBJ_GROUP, obj8(g, OBJ_ATTR));
    add_obj8(g, 0x35u, -1);
    uint8_t index = 0u;
    if (obj8(g, 0x35u) != 0u) {
        index = second;
    } else {
        set_obj8(g, OBJ_SUB_STATE, obj8(g, OBJ_STEP));
        set_obj8(g, OBJ_STEP, 0u);
        set_obj8(g, 0x36u, 0u);
        g->y = 0x0040u;
        check_player_near_x(g);
        if (!g->c) {
            set_obj8(g, 0x36u, 1u);
        }
        start_anim(g, obj8(g, 0x36u) + 1u);
        index = (uint8_t)g->y;
    }
    g->y = index;
    collide_terrain(g);
    uint8_t index_2 = 0u;
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 4u) != 0u) {
        index_2 = (uint8_t)g->y;
    } else {
        set_obj8(g, OBJ_Y_ACCEL, 0x40u);
        set_obj8(g, OBJ_X_SPEED, 0u);
        set_obj8(g, OBJ_Y_SPEED + 1u, 0u);
        set_obj8(g, OBJ_X_SPEED, 0u);
        set_obj8(g, OBJ_Y_SPEED + 1u, 0u);
        set_obj8(g, OBJ_SUB_STATE, 8u);
        set_obj8(g, OBJ_STEP, 4u);
        start_anim(g, 6u);
        index_2 = (uint8_t)g->y;
    }
    g->y = index_2;
}

ROUTINE(notor_banger_aim) {
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, OBJ_SUB_STATE, 4u);
        set_obj8(g, 0x35u, 0u);
        set_obj8(g, 0x37u, 3u);
        start_anim(g, obj8(g, 0x36u) + 8u);
        index = (uint8_t)g->y;
    }
    g->y = index;
    collide_terrain(g);
    uint8_t index_2 = 0u;
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 4u) != 0u) {
        index_2 = (uint8_t)g->y;
    } else {
        set_obj8(g, OBJ_Y_ACCEL, 0x40u);
        set_obj8(g, OBJ_X_SPEED, 0u);
        set_obj8(g, OBJ_Y_SPEED + 1u, 0u);
        set_obj8(g, OBJ_X_SPEED, 0u);
        set_obj8(g, OBJ_Y_SPEED + 1u, 0u);
        set_obj8(g, OBJ_SUB_STATE, 8u);
        set_obj8(g, OBJ_STEP, 4u);
        start_anim(g, 6u);
        index_2 = (uint8_t)g->y;
    }
    g->y = index_2;
}

ROUTINE(notor_banger_fire) {
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u) {
        if (obj8(g, 0x37u) == 0u) {
            set_obj8(g, 0x38u, 0u);
            set_obj8(g, OBJ_SUB_STATE, 6u);
            start_anim(g, obj8(g, 0x36u) + 3u);
            index = (uint8_t)g->y;
        } else if (obj8(g, 0x38u) == 0u) {
            index = (uint8_t)g->y;
        } else {
            set_obj8(g, 0x38u, 0u);
            add_obj8(g, 0x37u, -1);
            index = (uint8_t)g->y;
        }
    } else if ((obj8(g, OBJ_FRAME_FLAGS) & 0x40u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        if (obj8(g, 0x38u) == 0u) {
            add_obj8(g, 0x38u, 1);
            play_sound_centred(g, 0x58u);
            notor_banger_spawn_smoke(g);
            uint16_t second = g->y;
            find_enemy_shot_slot(g);
            uint16_t index_3 = 0u;
            if (!g->z) {
                index_3 = second;
            } else {
                set_near8(g, g->x, near8(g, g->x) + 1u);
                set_near8(g, g->x + OBJ_TYPE, 2u);
                set_ram8(g, 1u, 0u);
                set_near8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
                set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
                set_near8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR));
                set_near8(g, g->x + OBJ_LAYER, 6u);
                set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X) + rom16(g, NOTOR_BANGER_BALL_X_OFFSETS + obj16(g, 0x39u)));
                set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y) + rom16(g, NOTOR_BANGER_BALL_Y_OFFSETS + obj16(g, 0x39u)));
                set_near16(g, g->x + OBJ_Y_ACCEL, obj16(g, 0x39u));
                index_3 = obj16(g, 0x39u);
            }
            g->y = (uint8_t)index_3;
            return;
        }
        index = (uint8_t)g->y;
    }
    g->y = index;
    collide_terrain(g);
    uint8_t index_2 = 0u;
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 4u) != 0u) {
        index_2 = (uint8_t)g->y;
    } else {
        set_obj8(g, OBJ_Y_ACCEL, 0x40u);
        set_obj8(g, OBJ_X_SPEED, 0u);
        set_obj8(g, OBJ_Y_SPEED + 1u, 0u);
        set_obj8(g, OBJ_X_SPEED, 0u);
        set_obj8(g, OBJ_Y_SPEED + 1u, 0u);
        set_obj8(g, OBJ_SUB_STATE, 8u);
        set_obj8(g, OBJ_STEP, 4u);
        start_anim(g, 6u);
        index_2 = (uint8_t)g->y;
    }
    g->y = index_2;
}

ROUTINE(notor_banger_lower_cannon) {
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        index = (uint8_t)g->y;
    } else if ((obj8(g, OBJ_PARAM) & 1u) == 0u) {
        set_obj8(g, 0x35u, 0x5Au);
        set_obj8(g, OBJ_SUB_STATE, 0u);
        set_obj8(g, OBJ_STEP, 2u);
        start_anim(g, 0u);
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, OBJ_SUB_STATE, 8u);
        set_obj8(g, OBJ_STEP, 0u);
        index = (uint8_t)g->y;
    }
    g->y = index;
    collide_terrain(g);
    uint8_t index_2 = 0u;
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 4u) != 0u) {
        index_2 = (uint8_t)g->y;
    } else {
        set_obj8(g, OBJ_Y_ACCEL, 0x40u);
        set_obj8(g, OBJ_X_SPEED, 0u);
        set_obj8(g, OBJ_Y_SPEED + 1u, 0u);
        set_obj8(g, OBJ_X_SPEED, 0u);
        set_obj8(g, OBJ_Y_SPEED + 1u, 0u);
        set_obj8(g, OBJ_SUB_STATE, 8u);
        set_obj8(g, OBJ_STEP, 4u);
        start_anim(g, 6u);
        index_2 = (uint8_t)g->y;
    }
    g->y = index_2;
}

ROUTINE(notor_banger_jump) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: notor_banger_jump_begin(g); break;
    case 2u: notor_banger_jump_leap(g); break;
    case 4u: notor_banger_jump_move(g); break;
    case 6u: notor_banger_jump_land(g); break;
    default: break;
    }
}

ROUTINE(notor_banger_jump_begin) {
    object_face_player(g);
    set_obj8(g, OBJ_GROUP, obj8(g, OBJ_ATTR));
    if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
        set_obj16(g, OBJ_X_SPEED, 0xFE00u);
    } else {
        set_obj16(g, OBJ_X_SPEED, 0x0200u);
    }
    set_obj16(g, OBJ_Y_SPEED, 0x0400u);
    set_obj8(g, OBJ_Y_ACCEL, 0x40u);
    set_obj8(g, OBJ_STEP, 2u);
    g->a = 0x0405u;
    set_anim(g);
}

ROUTINE(notor_banger_jump_leap) {
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        notor_banger_jump_move(g);
        return;
    }
    set_obj8(g, OBJ_STEP, 4u);
    start_anim(g, 6u);
}

ROUTINE(notor_banger_jump_move) {
    move_brake_both(g);
    collide_terrain(g);
    uint8_t index = 0u;
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 4u) != 0u) {
        set_obj16(g, OBJ_X_SPEED, 0u);
        set_obj16(g, OBJ_Y_SPEED, 0u);
        set_obj16(g, OBJ_Y_ACCEL, 0u);
        set_obj8(g, OBJ_STEP, 6u);
        start_anim(g, 7u);
        index = (uint8_t)g->y;
    } else if ((obj8(g, OBJ_TERRAIN_TOUCH) & 8u) != 0u) {
        set_obj8(g, OBJ_Y_SPEED, 0u);
        set_obj8(g, OBJ_Y_SPEED + 1u, 0u);
        index = (uint8_t)g->y;
    } else if ((obj8(g, OBJ_TERRAIN_TOUCH) & 3u) != 0u) {
        set_obj8(g, OBJ_X_SPEED, 0u);
        set_obj8(g, OBJ_X_SPEED + 1u, 0u);
        index = (uint8_t)g->y;
    } else {
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(notor_banger_jump_land) {
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, 0x35u, 0x1Eu);
        set_obj8(g, OBJ_SUB_STATE, 0u);
        set_obj8(g, OBJ_STEP, 2u);
        start_anim(g, 0u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(notor_banger_remove) {
    if (obj8(g, OBJ_SUB_STATE) != 0u) {
        remove_and_respawn(g);
        return;
    }
    add_obj8(g, OBJ_SUB_STATE, 1);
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
    set_ram8(g, 0u, 2u);
    set_ram8(g, 1u, 0x2Bu);
    set_a8(g, 0x0Cu);
    spawn_debris_piece(g);
    set_a8(g, 0x0Du);
    spawn_debris_piece(g);
    set_a8(g, 0x0Eu);
    spawn_debris_piece(g);
    set_a8(g, 0x0Fu);
    spawn_debris_piece(g);
    spawn_explosion(g);
}

ROUTINE(notor_banger_unused_return) {
    (void)g;
}

ROUTINE(notor_banger_spawn_smoke) {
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
            index = 0u;
        } else {
            index = 2u;
        }
        uint16_t index_2 = 0u;
        if (obj8(g, 0x36u) == 0u) {
            index_2 = index;
        } else {
            index_2 = index + 1u;
        }
        set_obj16(g, 0x39u, index_2 << 2);
        set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X) + rom16(g, NOTOR_BANGER_BALL_X_OFFSETS + obj16(g, 0x39u)));
        set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y) + rom16(g, NOTOR_BANGER_BALL_Y_OFFSETS + obj16(g, 0x39u)));
        uint16_t own_page = g->dp;
        g->dp = g->x;
        g->a = (high_byte(g->x) << 8) | 0u;
        set_anim(g);
        g->dp = own_page;
    }
}
