#include "helpers.h"

ROUTINE(update_head_gunner) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: head_gunner_start(g); break;
    case 2u: head_gunner_run(g); break;
    case 4u: head_gunner_remove(g); break;
    case 6u: head_gunner_caught(g); break;
    case 8u: head_gunner_resume(g); break;
    case 0x0Au: head_gunner_stunned(g); break;
    default: break;
    }
}

ROUTINE(head_gunner_start) {
    init_object(g);
    set_obj8(g, OBJ_LAYER, 6u);
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0u);
    if ((obj8(g, OBJ_PARAM) & 0x7Fu) != 0u) {
        if ((obj8(g, OBJ_PARAM) & 0x7Fu) == 1u) {
            set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | 0x40u);
        } else {
            set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xBFu);
        }
    }
    set_obj8(g, OBJ_GROUP, obj8(g, OBJ_ATTR));
    set_obj8(g, 0x38u, 0u);
    if ((obj8(g, OBJ_PARAM) & 0x80u) != 0u || (ram8(g, WRAM_WEAPON_ENERGY + 2u) & 0x40u) == 0u) {
        add_obj8(g, OBJ_HEALTH, 6);
        add_obj8(g, OBJ_DAMAGE, 2);
        g->x = (high_byte(g->a) << 8) | (uint8_t)((obj8(g, OBJ_ATTR) & 0x0Eu) << 3);
        g->y = 0x01D2u;
        load_palette_set_at(g);
        set_obj8(g, 0x38u, 1u);
    }
    if ((obj8(g, OBJ_PARAM) & 0x7Fu) == 0u) {
        object_face_player(g);
    }
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    add_obj16(g, OBJ_Y, -8);
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj8(g, OBJ_X_ACCEL, 0u);
    set_obj8(g, OBJ_Y_ACCEL, 0u);
    set_obj8(g, 0x36u, 1u);
    set_obj8(g, 0x35u, 0x30u);
    set_obj8(g, 0x37u, 3u);
    g->a = (high_byte(obj16(g, OBJ_Y)) << 8) | 1u;
    set_anim(g);
}

ROUTINE(head_gunner_set_first_anim) {
    start_anim(g, 0u);
}

ROUTINE(head_gunner_caught) {
    if ((obj8(g, 0x33u) & 0x80u) == 0u) {
        add_obj8(g, OBJ_INVULNERABLE, -1);
        if (obj8(g, OBJ_INVULNERABLE) != 0u) {
            head_gunner_run(g);
            return;
        }
    }
    run_gravity_well_catch(g);
}

ROUTINE(head_gunner_resume) {
    set_obj8(g, OBJ_STATE, 2u);
    head_gunner_run(g);
}

ROUTINE(head_gunner_stunned) {
    run_enemy_stun(g);
}

ROUTINE(head_gunner_run) {
    uint16_t second = g->y;
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | obj8(g, OBJ_GROUP));
    draw_on_screen(g);
    check_far_off_screen(g);
    uint8_t index_4 = 0u;
    if (g->c) {
        set_obj8(g, OBJ_SUB_STATE, 2u);
        index_4 = second;
    } else {
        switch (obj8(g, OBJ_SUB_STATE)) {
        case 0u: head_gunner_fire_missiles(g); break;
        case 2u: head_gunner_fire_shells(g); break;
        default: break;
        }
        uint16_t value = 0u;
        if (obj8(g, 0x38u) == 0u) {
            value = (uint16_t)HEAD_GUNNER_RUN_DATA_2;
        } else {
            value = (uint16_t)HEAD_GUNNER_RUN_DATA;
        }
        set_obj16(g, OBJ_HITBOX, value);
        take_shot_hits(g);
        uint8_t index_3 = 0u;
        if (!g->n) {
            uint8_t index = 0u;
            uint8_t index_2 = 0u;
            if (!g->z) {
                index = (uint8_t)g->y;
            } else {
                set_obj16(g, OBJ_HITBOX, (uint16_t)HEAD_GUNNER_RUN_DATA_3);
                take_shot_hits(g);
                if (g->z) {
                    index_2 = (uint8_t)g->y;
                    g->y = index_2;
                    step_anim(g);
                    hurt_player_on_touch(g);
                    return;
                }
                if (g->n) {
                    index_3 = (uint8_t)g->y;
                    set_obj8(g, OBJ_SUB_STATE, 0u);
                    index_4 = index_3;
                    set_obj8(g, OBJ_STATE, 4u);
                    g->y = index_4;
                    return;
                }
                index = (uint8_t)g->y;
            }
            set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xF1u);
            index_2 = index;
            g->y = index_2;
            step_anim(g);
            hurt_player_on_touch(g);
            return;
        }
        index_3 = (uint8_t)g->y;
        set_obj8(g, OBJ_SUB_STATE, 0u);
        index_4 = index_3;
    }
    set_obj8(g, OBJ_STATE, 4u);
    g->y = index_4;
}

ROUTINE(head_gunner_remove) {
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
            value = 0u;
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

ROUTINE(head_gunner_fire_missiles) {
    uint16_t second = g->y;
    head_gunner_check_facing_player(g);
    if (g->z) {
        add_obj8(g, 0x35u, -1);
        if (obj8(g, 0x35u) == 0u) {
            set_obj8(g, 0x39u, 0u);
            uint8_t value = 0u;
            uint8_t value_2 = 0u;
            if (obj8(g, 0x36u) == 0u) {
                set_obj8(g, 0x36u, 1u);
                set_obj8(g, 0x35u, 0x60u);
                if (obj8(g, 0x38u) == 0u) {
                    value = 4u;
                    value_2 = obj8(g, 0x38u);
                } else {
                    set_obj8(g, 0x35u, 0x90u);
                    set_obj8(g, OBJ_SUB_STATE, 2u);
                    value = 5u;
                    value_2 = 4u;
                }
            } else {
                set_obj8(g, 0x36u, 0u);
                set_obj8(g, 0x35u, 0x30u);
                if (obj8(g, 0x38u) == 0u) {
                    value = 2u;
                    value_2 = obj8(g, 0x38u);
                } else {
                    set_obj8(g, 0x35u, 0x40u);
                    value = 3u;
                    value_2 = 2u;
                }
            }
            g->a = (value_2 << 8) | value;
            set_anim(g);
            return;
        }
    }
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u) {
        uint8_t value_3 = 0u;
        if (obj8(g, 0x38u) == 0u) {
            value_3 = 0u;
        } else {
            value_3 = 1u;
        }
        start_anim(g, value_3);
        return;
    }
    uint8_t index = 0u;
    if (obj8(g, OBJ_FRAME_FLAGS) != 1u) {
        index = second;
    } else if (obj8(g, 0x39u) != 0u) {
        index = second;
    } else {
        set_obj8(g, 0x39u, 1u);
        head_gunner_spawn_missile(g);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(head_gunner_fire_shells) {
    uint16_t second = g->y;
    head_gunner_check_facing_player(g);
    if (g->z) {
        add_obj8(g, 0x35u, -1);
        if (obj8(g, 0x35u) == 0u) {
            add_obj8(g, 0x37u, -1);
            if ((obj8(g, 0x37u) & 0x80u) != 0u) {
                set_obj8(g, OBJ_SUB_STATE, 0u);
                set_obj8(g, 0x39u, 0u);
                set_obj8(g, 0x37u, 3u);
                set_obj8(g, 0x35u, 0x40u);
                return;
            }
            start_anim(g, 6u);
            set_obj8(g, 0x35u, 0x30u);
            head_gunner_spawn_shell(g);
            head_gunner_spawn_smoke(g);
            return;
        }
    }
    uint8_t index = 0u;
    uint8_t value = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        value = obj8(g, OBJ_FRAME_FLAGS);
        index = second;
    } else {
        start_anim(g, 1u);
        value = (uint8_t)g->a;
        index = (uint8_t)g->y;
    }
    uint8_t index_2 = 0u;
    if (value != 1u) {
        index_2 = index;
    } else if (obj8(g, 0x39u) != 0u) {
        index_2 = index;
    } else {
        set_obj8(g, 0x39u, 1u);
        g->y = index;
        head_gunner_spawn_missile(g);
        index_2 = (uint8_t)g->y;
    }
    g->y = index_2;
}

ROUTINE(head_gunner_spawn_missile) {
    uint16_t second = g->y;
    find_enemy_shot_slot(g);
    uint16_t index_2 = 0u;
    if (!g->z) {
        index_2 = second;
    } else {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x0Bu);
        set_near8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
        set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
        set_near8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR));
        set_near8(g, g->x + 0x38u, obj8(g, 0x38u));
        set_near8(g, g->x + OBJ_PARAM, 0u);
        uint16_t value = (high_byte(g->a) << 8) | (uint8_t)(obj8(g, 0x36u) << 2);
        uint16_t index = 0u;
        if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
            index = value;
        } else {
            index = value + 8u;
        }
        set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X) + rom16(g, HEAD_GUNNER_SPAWN_MISSILE_DATA + index));
        set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y) + rom16(g, HEAD_GUNNER_SPAWN_MISSILE_DATA_2 + index));
        set_near16(g, g->x + OBJ_Y_SPEED, 0u);
        play_sound_centred(g, 0x13u);
        index_2 = (uint8_t)index;
    }
    g->y = (uint8_t)index_2;
}

ROUTINE(head_gunner_spawn_shell) {
    uint16_t second = g->y;
    find_enemy_shot_slot(g);
    uint16_t index_2 = 0u;
    if (!g->z) {
        index_2 = second;
    } else {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x0Bu);
        set_near8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
        set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
        set_near8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR));
        set_near8(g, g->x + 0x38u, 0u);
        set_near8(g, g->x + OBJ_PARAM, 1u);
        uint16_t index = 0u;
        if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
            index = 0u;
        } else {
            index = 4u;
        }
        set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y) + rom16(g, HEAD_GUNNER_SPAWN_SHELL_DATA_2 + index));
        set_near16(g, g->x + OBJ_X_SPEED, near16(g, g->x + OBJ_Y) - ram16(g, WRAM_PLAYER_Y));
        set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X) + rom16(g, HEAD_GUNNER_SPAWN_SHELL_DATA + index));
        uint16_t value_3 = ((near16(g, g->x + OBJ_X) - ram16(g, WRAM_PLAYER_X)) ^ 0xFFFFu) << 3;
        uint16_t value = 0u;
        if ((((near16(g, g->x + OBJ_X) - ram16(g, WRAM_PLAYER_X)) ^ 0xFFFFu) & 0x1000u) != 0u) {
            uint16_t value_2 = value_3 - near16(g, g->x + OBJ_X_SPEED);
            value = value_2;
        } else {
            value = value_3 + near16(g, g->x + OBJ_X_SPEED);
        }
        set_near16(g, g->x + OBJ_X_SPEED, value);
        play_sound_centred(g, 0x42u);
        index_2 = (uint8_t)index;
    }
    g->y = (uint8_t)index_2;
}

ROUTINE(head_gunner_check_facing_player) {
    uint8_t value = (high_byte((uint16_t)(obj16(g, OBJ_X) - ram16(g, WRAM_PLAYER_X)) >> 1) ^ obj8(g, OBJ_ATTR)) & 0x40u;
    g->a = ((uint8_t)((uint16_t)(obj16(g, OBJ_X) - ram16(g, WRAM_PLAYER_X)) >> 1) << 8) | value;
    g->z = value == 0u;
}

ROUTINE(head_gunner_spawn_smoke) {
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
        set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X));
        set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y) - 0x0011u);
        uint16_t own_page = g->dp;
        g->dp = g->x;
        g->a = (high_byte(g->x) << 8) | 0u;
        set_anim(g);
        g->dp = own_page;
    }
}
