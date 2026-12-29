#include "helpers.h"

ROUTINE(update_meta_capsule) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: meta_capsule_start(g); break;
    case 2u: meta_capsule_run(g); break;
    case 4u: meta_capsule_remove(g); break;
    case 6u: meta_capsule_ignore_catch(g); break;
    case 8u: meta_capsule_resume(g); break;
    case 0x0Au: meta_capsule_stunned(g); break;
    default: break;
    }
}

ROUTINE(meta_capsule_start) {
    init_object(g);
    set_obj8(g, 0x39u, obj8(g, OBJ_WEAKNESS));
    set_obj8(g, OBJ_WEAKNESS, 0x0Du);
    set_obj8(g, OBJ_LAYER, 6u);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, 0x3Bu, 0u);
    if ((obj8(g, OBJ_PARAM) & 1u) != 0u) {
        set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | 0x80u);
    }
    set_obj8(g, OBJ_GROUP, obj8(g, OBJ_ATTR));
    set_obj16(g, OBJ_HITBOX, (uint16_t)META_CAPSULE_START_DATA);
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj8(g, OBJ_X_ACCEL, 0u);
    set_obj8(g, OBJ_Y_ACCEL, 0u);
    set_obj8(g, 0x35u, 0u);
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0u);
    meta_capsule_spawn_dome(g);
    start_anim(g, 9u);
    uint8_t index = 0u;
    if ((obj8(g, OBJ_PARAM) & 2u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, OBJ_SUB_STATE, 2u);
        start_anim(g, 1u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(meta_capsule_ignore_catch) {
    set_obj8(g, OBJ_STATE, 2u);
    meta_capsule_run(g);
}

ROUTINE(meta_capsule_resume) {
    set_obj8(g, OBJ_STATE, 2u);
    meta_capsule_run(g);
}

ROUTINE(meta_capsule_stunned) {
    run_enemy_stun(g);
}

ROUTINE(meta_capsule_run) {
    uint16_t second = g->y;
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | obj8(g, OBJ_GROUP));
    draw_on_screen(g);
    uint8_t index_2 = 0u;
    if (obj8(g, OBJ_VISIBLE) != 0u) {
        switch (obj8(g, OBJ_SUB_STATE)) {
        case 0u: meta_capsule_wait_for_player(g); break;
        case 2u: meta_capsule_come_out(g); break;
        case 4u: meta_capsule_attack(g); break;
        case 6u: meta_capsule_rest(g); break;
        case 8u: meta_capsule_go_back_in(g); break;
        default: break;
        }
        uint8_t index = 0u;
        if (obj8(g, OBJ_SUB_STATE) == 0u) {
            index = (uint8_t)g->y;
        } else {
            if (obj8(g, 0x35u) != 0u) {
                set_obj8(g, OBJ_WEAKNESS, obj8(g, 0x39u));
            } else {
                set_obj8(g, OBJ_WEAKNESS, 0x0Du);
            }
            take_shot_hits(g);
            if (!g->z) {
                if (g->n) {
                    set_obj8(g, OBJ_SUB_STATE, 0u);
                    index_2 = (uint8_t)g->y;
                    set_obj8(g, OBJ_STATE, 4u);
                    g->y = index_2;
                    return;
                }
                set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xF1u);
            }
            step_anim(g);
            hurt_player_on_touch(g);
            index = (uint8_t)g->y;
        }
        g->y = index;
        return;
    }
    set_obj8(g, OBJ_SUB_STATE, 2u);
    index_2 = second;
    set_obj8(g, OBJ_STATE, 4u);
    g->y = index_2;
}

ROUTINE(meta_capsule_remove) {
    set_obj16(g, 0x3Bu, 2u);
    set_obj16(g, 0x3Eu, 0u);
    if (obj8(g, OBJ_SUB_STATE) == 0u) {
        set_ram8(g, 0u, 2u);
        set_ram8(g, 1u, 0x2Bu);
        g->a = 0u;
        spawn_own_debris(g);
        set_a8(g, 1u);
        spawn_own_debris(g);
        set_a8(g, 2u);
        spawn_own_debris(g);
        set_a8(g, 2u);
        spawn_own_debris(g);
        set_a8(g, 2u);
        spawn_own_debris(g);
        set_a8(g, 3u);
        spawn_own_debris(g);
        set_a8(g, 3u);
        spawn_own_debris(g);
        spawn_explosion(g);
        uint8_t value = 0u;
        if (rom8(g, DROP_GROUP_OVERRIDES + ram8(g, WRAM_HIT_SHOT_TYPE)) == 0u) {
            value = 3u;
        } else if ((uint8_t)(rom8(g, DROP_GROUP_OVERRIDES + ram8(g, WRAM_HIT_SHOT_TYPE)) - 1u) == 0u) {
            value = 7u;
        } else {
            value = 8u;
        }
        set_a8(g, value);
        drop_random_item(g);
    }
    if ((obj8(g, OBJ_PARAM) & 2u) == 0u) {
        remove_and_respawn(g);
        return;
    }
    set_ram8(g, WRAM_SCENE_VARS + 1u, ram8(g, WRAM_SCENE_VARS + 1u) & 0xFBu);
    remove_object(g);
}

ROUTINE(meta_capsule_wait_for_player) {
    uint16_t value = 0u;
    if (((uint16_t)(obj16(g, OBJ_X) - ram16(g, WRAM_PLAYER_X)) & 0x8000u) == 0u) {
        value = obj16(g, OBJ_X) - ram16(g, WRAM_PLAYER_X);
    } else {
        value = 0u - (obj16(g, OBJ_X) - ram16(g, WRAM_PLAYER_X));
    }
    uint8_t index = 0u;
    if ((int16_t)(value - 0x0070u) >= 0) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, OBJ_SUB_STATE, 2u);
        g->a = (high_byte(value) << 8) | 1u;
        set_anim(g);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(meta_capsule_come_out) {
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        start_anim(g, 2u);
        uint16_t second = g->y;
        meta_capsule_pick_rest_time(g);
        set_obj8(g, 0x3Bu, 2u);
        set_obj8(g, OBJ_SUB_STATE, 4u);
        index = second;
    }
    g->y = index;
}

ROUTINE(meta_capsule_attack) {
    uint8_t index_2 = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        index_2 = (uint8_t)g->y;
    } else {
        uint8_t index = 0u;
        if (obj8(g, 0x35u) == 0u) {
            start_anim(g, 3u);
            index = (uint8_t)g->y;
        } else if (obj8(g, 0x35u) == 1u) {
            start_anim(g, 6u);
            meta_capsule_spawn_shot(g);
            set_obj8(g, 0x37u, 0x30u);
            index = (uint8_t)g->y;
        } else {
            if (obj8(g, 0x35u) != 2u) {
                start_anim(g, 2u);
                meta_capsule_pick_rest_time(g);
                set_obj8(g, 0x35u, 0u);
                set_obj8(g, OBJ_SUB_STATE, 6u);
                return;
            }
            start_anim(g, 4u);
            add_obj8(g, 0x37u, -1);
            if (obj8(g, 0x37u) != 0u) {
                index_2 = (uint8_t)g->y;
                g->y = index_2;
                return;
            }
            start_anim(g, 5u);
            index = (uint8_t)g->y;
        }
        add_obj8(g, 0x35u, 1);
        index_2 = index;
    }
    g->y = index_2;
}

ROUTINE(meta_capsule_rest) {
    if ((obj8(g, OBJ_PARAM) & 2u) == 0u) {
        add_obj8(g, 0x37u, -1);
        if (obj8(g, 0x37u) == 0u) {
            set_obj8(g, OBJ_SUB_STATE, 4u);
        }
        return;
    }
    start_anim(g, 0x0Du);
    set_obj8(g, 0x3Bu, 0u);
    meta_capsule_spawn_dome(g);
    set_obj8(g, OBJ_SUB_STATE, 8u);
}

ROUTINE(meta_capsule_go_back_in) {
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u) {
        set_obj8(g, 0x3Bu, 2u);
        set_obj8(g, OBJ_STATE, 4u);
        set_obj8(g, OBJ_SUB_STATE, 4u);
    }
}

ROUTINE(meta_capsule_spawn_shot) {
    uint16_t second = g->y;
    find_enemy_shot_slot(g);
    uint16_t index_2 = 0u;
    if (!g->z) {
        index_2 = second;
    } else {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x0Au);
        set_near8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
        set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
        set_near8(g, g->x + OBJ_PARAM, 0u);
        set_near8(g, g->x + 0x36u, 0u);
        set_near8(g, g->x + 0x38u, 0u);
        set_near8(g, g->x + OBJ_SUB_STATE, 0u);
        set_near8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR));
        uint16_t index = 0u;
        if ((near8(g, g->x + OBJ_ATTR) & 0x80u) != 0u) {
            index = 0u;
        } else {
            index = 2u;
        }
        set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X));
        set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y) + rom16(g, META_CAPSULE_SPAWN_SHOT_DATA + (uint8_t)index));
        set_near16(g, g->x + 0x3Eu, g->dp);
        play_sound_centred(g, 0x2Fu);
        index_2 = (uint8_t)index;
    }
    g->y = (uint8_t)index_2;
}

ROUTINE(meta_capsule_spawn_dome) {
    uint16_t second = g->y;
    find_effect_slot(g);
    uint16_t index = 0u;
    uint16_t value = 0u;
    if (!g->z) {
        value = g->a;
        index = second;
    } else {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x16u);
        set_near8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
        set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
        set_near8(g, g->x + OBJ_ATTR, obj8(g, OBJ_GROUP));
        set_near8(g, g->x + OBJ_PARAM, 8u);
        uint16_t value_3 = (high_byte(g->a) << 8) | (uint8_t)((obj8(g, OBJ_PARAM) & 1u) << 1);
        set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X));
        uint16_t value_2 = obj16(g, OBJ_Y) + rom16(g, META_CAPSULE_SPAWN_DOME_DATA + value_3);
        set_near16(g, g->x + OBJ_Y, value_2);
        set_near16(g, g->x + OBJ_Y_ACCEL, g->dp);
        value = g->dp;
        index = value_3;
    }
    g->a = value;
    g->y = (uint8_t)index;
}

ROUTINE(meta_capsule_pick_rest_time) {
    random(g);
    uint8_t value = 0u;
    if ((ram8(g, WRAM_RANDOM_SEED) & 1u) == 0u) {
        value = 0xF0u;
    } else {
        value = 0xB0u;
    }
    set_obj8(g, 0x37u, value);
}
