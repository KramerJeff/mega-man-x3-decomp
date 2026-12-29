#include "helpers.h"

ROUTINE(update_tombort) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: tombort_start(g); break;
    case 2u: tombort_run(g); break;
    case 4u: tombort_remove(g); break;
    case 6u: tombort_caught(g); break;
    case 8u: tombort_resume(g); break;
    case 0x0Au: tombort_stunned(g); break;
    default: break;
    }
}

ROUTINE(tombort_start) {
    init_object(g);
    set_obj8(g, OBJ_LAYER, 2u);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_STEP, 0u);
    set_obj8(g, 0x38u, 0u);
    set_obj8(g, 0x35u, 0u);
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 1u);
    set_obj8(g, 0x36u, 0x60u);
    set_obj8(g, OBJ_SUB_STATE, 6u);
    set_obj8(g, 0x36u, 0x60u);
    start_anim(g, 1u);
    object_face_player(g);
    set_obj8(g, OBJ_GROUP, obj8(g, OBJ_ATTR));
    uint16_t value = 0u;
    if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
        value = 0xFE00u;
    } else {
        value = 0x0200u;
    }
    set_obj16(g, OBJ_X_SPEED, value);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)TOMBORT_START_DATA);
    set_obj8(g, OBJ_X_ACCEL, 0u);
    g->y = 0u;
    tombort_spawn_wings(g);
    uint8_t index = 0u;
    if (!g->z) {
        index = 0u;
    } else {
        set_obj16(g, 0x39u, obj16(g, 0x3Eu));
        g->y = 1u;
        tombort_spawn_wings(g);
        if (g->z) {
            set_obj16(g, 0x3Bu, obj16(g, 0x3Eu));
            return;
        }
        set_obj8(g, 0x3Eu, 0u);
        set_obj8(g, 0x3Fu, 0u);
        index = 1u;
    }
    remove_and_respawn(g);
    g->y = index;
}

ROUTINE(tombort_caught) {
    if ((obj8(g, 0x33u) & 0x80u) == 0u) {
        add_obj8(g, OBJ_INVULNERABLE, -1);
        if (obj8(g, OBJ_INVULNERABLE) != 0u) {
            tombort_run(g);
            return;
        }
    }
    check_far_off_screen(g);
    if (!g->c) {
        set_obj8(g, OBJ_VISIBLE, 1u);
    }
    run_gravity_well_catch(g);
}

ROUTINE(tombort_resume) {
    set_obj8(g, OBJ_STATE, 2u);
    tombort_run(g);
}

ROUTINE(tombort_stunned) {
    run_enemy_stun(g);
    set_obj8(g, OBJ_CONTACT, 0x80u);
    set_a8(g, 0x80u);
    push_player_out(g);
    if ((obj8(g, OBJ_CONTACT) & 1u) != 0u) {
        carry_player(g);
    }
}

ROUTINE(tombort_run) {
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | obj8(g, OBJ_GROUP));
    draw_on_screen(g);
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        set_obj8(g, OBJ_STATE, 4u);
        set_obj8(g, OBJ_SUB_STATE, 4u);
        return;
    }
    if (obj8(g, OBJ_SUB_STATE) != 0x0Au) {
        tombort_draw_wings(g);
    }
    set_obj8(g, OBJ_CONTACT, 0x80u);
    set_a8(g, 0x80u);
    push_player_out(g);
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: tombort_do_nothing(g); break;
    case 2u: tombort_fly(g); break;
    case 4u: tombort_fire(g); break;
    case 6u: tombort_turn(g); break;
    case 8u: tombort_do_nothing_2(g); break;
    case 0x0Au: tombort_fall(g); break;
    default: break;
    }
    if ((obj8(g, OBJ_CONTACT) & 1u) != 0u) {
        carry_player(g);
    }
    take_shot_hits(g);
    if (g->n) {
        set_obj8(g, OBJ_STATE, 4u);
        set_obj8(g, OBJ_SUB_STATE, 0u);
        return;
    }
    if (!g->z) {
        if (ram8(g, WRAM_HIT_SHOT_TYPE) == 0x0Au || ram8(g, WRAM_HIT_SHOT_TYPE) == 0x13u) {
            set_obj16(g, 0x3Eu, 0u);
            set_obj16(g, OBJ_Y_SPEED, 0u);
            set_obj16(g, OBJ_X_SPEED, 0u);
            set_obj8(g, OBJ_X_ACCEL, 0u);
            set_obj8(g, OBJ_Y_ACCEL, 0x40u);
            tombort_spawn_wing_scrap(g);
            tombort_spawn_wing_scrap(g);
            tombort_spawn_wing_scrap(g);
            tombort_spawn_wing_scrap(g);
            start_anim(g, 9u);
            set_obj8(g, OBJ_SUB_STATE, 0x0Au);
            set_obj8(g, OBJ_STEP, 0x0Au);
            return;
        }
        set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xF1u);
    }
    step_anim(g);
}

ROUTINE(tombort_remove) {
    set_obj8(g, 0x3Eu, 0u);
    set_obj8(g, 0x3Fu, 0u);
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
        if (obj8(g, OBJ_STEP) == 0u) {
            tombort_spawn_wing_scrap(g);
            tombort_spawn_wing_scrap(g);
            tombort_spawn_wing_scrap(g);
            tombort_spawn_wing_scrap(g);
        }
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

ROUTINE(tombort_do_nothing) {
    (void)g;
}

ROUTINE(tombort_fly) {
    if (ram8(g, WRAM_PLAYER_SHOT_COUNT) != obj8(g, 0x35u)) {
        if (((uint8_t)(ram8(g, WRAM_PLAYER_SHOT_COUNT) - obj8(g, 0x35u)) & 0x80u) == 0u) {
            set_obj8(g, 0x35u, ram8(g, WRAM_PLAYER_SHOT_COUNT));
            set_obj8(g, 0x37u, 2u);
            set_obj8(g, OBJ_SUB_STATE, 4u);
            start_anim(g, 4u);
            return;
        }
        set_obj8(g, 0x35u, ram8(g, WRAM_PLAYER_SHOT_COUNT));
    }
    move_object(g);
    add_obj8(g, 0x36u, -1);
    if (obj8(g, 0x36u) != 0u) {
        if (obj8(g, 0x38u) != 0u && ((uint8_t)((rom8(g, TOMBORT_FLY_DATA + obj8(g, OBJ_PARAM)) >> 1) - obj8(g, 0x36u)) & 0x80u) == 0u) {
            set_obj16(g, OBJ_Y_SPEED, obj16(g, OBJ_Y_SPEED) ^ 0xFFFFu);
            set_obj8(g, 0x38u, 0u);
        }
        return;
    }
    set_obj8(g, 0x36u, 0x60u);
    set_obj8(g, OBJ_SUB_STATE, 6u);
    start_anim(g, 1u);
}

ROUTINE(tombort_fire) {
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        if (obj8(g, 0x37u) == 0u) {
            start_anim(g, 9u);
            set_obj8(g, OBJ_SUB_STATE, 2u);
            return;
        }
        tombort_spawn_shot(g);
        add_obj8(g, 0x37u, -1);
        tombort_spawn_shot(g);
        add_obj8(g, 0x37u, -1);
        tombort_spawn_shot(g);
        start_anim(g, 0x0Fu);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(tombort_turn) {
    add_obj8(g, 0x36u, -1);
    uint8_t index = 0u;
    if (obj8(g, 0x36u) != 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) ^ 0x40u);
        set_obj8(g, OBJ_GROUP, obj8(g, OBJ_ATTR));
        set_obj16(g, OBJ_X_SPEED, 0u - obj16(g, OBJ_X_SPEED));
        set_obj16(g, OBJ_Y_SPEED, 0u);
        random(g);
        uint8_t value = 0u;
        if ((ram8(g, WRAM_RANDOM_SEED) & 1u) != 0u) {
            value = high_byte(g->a);
        } else {
            set_obj8(g, 0x38u, 1u);
            set_obj16(g, OBJ_Y_SPEED, 0xFE00u);
            value = 0xFEu;
        }
        set_obj8(g, 0x36u, rom8(g, TOMBORT_FLY_DATA + obj8(g, OBJ_PARAM)));
        set_obj8(g, OBJ_SUB_STATE, 2u);
        g->a = (value << 8) | 9u;
        set_anim(g);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(tombort_swoop_unused) {
    set_obj16(g, OBJ_Y_SPEED, 0x0300u);
    uint16_t value = 0u;
    if ((obj8(g, OBJ_ATTR) & 0x40u) != 0u) {
        value = 0x0070u;
    } else {
        value = 0xFF90u;
    }
    set_obj16(g, OBJ_X_ACCEL, value << 1);
    set_obj16(g, OBJ_SUB_STATE, 8u);
}

ROUTINE(tombort_do_nothing_2) {
    (void)g;
}

ROUTINE(tombort_fall) {
    move_brake_both_signed(g);
    collide_terrain(g);
    if (obj8(g, OBJ_TERRAIN_TOUCH) != 0u) {
        set_obj8(g, OBJ_STATE, 4u);
        set_obj8(g, OBJ_SUB_STATE, 0u);
    }
}

ROUTINE(tombort_spawn_shot) {
    find_enemy_shot_slot(g);
    uint16_t value = 0u;
    if (!g->z) {
        value = g->a;
    } else {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x0Fu);
        set_near8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
        set_near8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR));
        set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
        set_near8(g, g->x + OBJ_SUB_STATE, 0u);
        uint16_t index = 0u;
        if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
            index = obj8(g, 0x37u);
        } else {
            index = obj8(g, 0x37u) + 3u;
        }
        set_near8(g, g->x + OBJ_PARAM, rom8(g, TOMBORT_SPAWN_SHOT_PARAM + index));
        uint16_t index_2 = 0u;
        if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
            index_2 = 0u;
        } else {
            index_2 = 2u;
        }
        set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X) + rom16(g, TOMBORT_SPAWN_SHOT_DATA + index_2));
        set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y) + 0x000Cu);
        value = near16(g, g->x + OBJ_Y);
    }
    g->a = value;
}

ROUTINE(tombort_spawn_wings) {
    uint16_t second = g->y;
    find_effect_slot(g);
    bool flag = false;
    if (!g->z) {
        flag = g->z;
    } else {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x1Eu);
        set_near8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
        set_near8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR));
        set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
        set_near8(g, g->x + OBJ_LAYER, rom8(g, TOMBORT_SPAWN_WINGS_LAYER + second));
        set_near8(g, g->x + OBJ_Y_ACCEL, rom8(g, TOMBORT_SPAWN_WINGS_Y_ACCEL + second));
        set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X));
        set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y));
        set_near16(g, g->x + OBJ_X_SPEED + 1u, g->dp);
        set_obj16(g, 0x3Eu, g->x);
        flag = true;
    }
    g->y = (uint8_t)second;
    g->z = flag;
}

ROUTINE(tombort_spawn_wing_scrap) {
    uint16_t y = 0u;
    uint16_t second = g->y;
    find_enemy_shot_slot(g);
    uint16_t slot = g->x;
    uint8_t value = 0u;
    uint8_t value_2 = 0u;
    if (!g->z) {
        value = high_byte(g->a);
        value_2 = (uint8_t)g->a;
    } else {
        set_near8(g, slot, near8(g, slot) + 1u);
        set_near8(g, slot + OBJ_TYPE, 0x0Fu);
        set_near8(g, slot + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
        set_near8(g, slot + OBJ_ATTR, obj8(g, OBJ_ATTR));
        set_near8(g, slot + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
        set_near8(g, slot + OBJ_SUB_STATE, 4u);
        random(g);
        set_near8(g, slot + OBJ_PARAM, ram8(g, WRAM_RANDOM_SEED) & 3u);
        set_near16(g, slot + OBJ_X, obj16(g, OBJ_X));
        y = obj16(g, OBJ_Y);
        set_near16(g, slot + OBJ_Y, y);
        value = high_byte(y);
        value_2 = y;
    }
    g->a = (value << 8) | value_2;
    g->y = (uint8_t)second;
}

ROUTINE(tombort_probe_ahead_unused) {
    set_obj8(g, OBJ_PROBE_Y, 0u);
    set_obj8(g, OBJ_PROBE_X, 0xEBu);
    if ((obj16(g, OBJ_X_SPEED) & 0x8000u) == 0u) {
        set_obj8(g, OBJ_PROBE_X, 0x15u);
    }
    probe_terrain_long(g);
}

ROUTINE(tombort_draw_wings) {
    uint16_t second = g->y;
    set_near16(g, obj16(g, 0x39u) + OBJ_X, obj16(g, OBJ_X));
    set_near16(g, obj16(g, 0x39u) + OBJ_Y, obj16(g, OBJ_Y));
    set_near8(g, obj16(g, 0x39u) + OBJ_ATTR, obj8(g, OBJ_ATTR));
    uint16_t own_page = g->dp;
    g->dp = obj16(g, 0x39u);
    draw_on_screen(g);
    g->dp = own_page;
    set_near16(g, obj16(g, 0x3Bu) + OBJ_X, obj16(g, OBJ_X));
    set_near16(g, obj16(g, 0x3Bu) + OBJ_Y, obj16(g, OBJ_Y));
    set_near8(g, obj16(g, 0x3Bu) + OBJ_ATTR, obj8(g, OBJ_ATTR));
    uint16_t own_page_2 = g->dp;
    g->dp = obj16(g, 0x3Bu);
    draw_on_screen(g);
    g->dp = own_page_2;
    g->y = (uint8_t)second;
}
