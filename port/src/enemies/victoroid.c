#include "helpers.h"

ROUTINE(update_victoroid) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: victoroid_start(g); break;
    case 2u: victoroid_run(g); break;
    case 4u: victoroid_remove(g); break;
    case 6u: victoroid_caught(g); break;
    case 8u: victoroid_resume(g); break;
    case 0x0Au: victoroid_stunned(g); break;
    default: break;
    }
}

ROUTINE(victoroid_start) {
    init_object(g);
    set_obj8(g, OBJ_LAYER, 6u);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 6u);
    set_obj8(g, 0x39u, 0u);
    set_obj8(g, 0x37u, 0u);
    set_obj8(g, 0x35u, 0u);
    object_face_player(g);
    set_obj8(g, OBJ_GROUP, obj8(g, OBJ_ATTR));
    set_obj8(g, 0x36u, 0x30u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)VICTOROID_START_DATA);
    if (obj8(g, OBJ_PARAM) != 0u) {
        g->x = (uint8_t)((obj8(g, OBJ_ATTR) & 0x0Eu) << 3);
        g->y = 0x01D0u;
        load_palette_set_at(g);
        victoroid_spawn_armour(g);
    }
    set_a8(g, 0u);
    victoroid_pick_kind_anim(g);
    set_anim(g);
}

ROUTINE(victoroid_caught) {
    if ((obj8(g, 0x33u) & 0x80u) == 0u) {
        add_obj8(g, OBJ_INVULNERABLE, -1);
        if (obj8(g, OBJ_INVULNERABLE) != 0u) {
            victoroid_run(g);
            return;
        }
    }
    run_gravity_well_catch(g);
}

ROUTINE(victoroid_resume) {
    set_obj8(g, OBJ_STATE, 2u);
    victoroid_run(g);
}

ROUTINE(victoroid_stunned) {
    run_enemy_stun(g);
    if (obj8(g, OBJ_STATE) == 4u) {
        set_obj8(g, 0x36u, 0x40u);
        set_obj8(g, OBJ_SUB_STATE, 0u);
    }
}

ROUTINE(victoroid_run) {
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | obj8(g, OBJ_GROUP));
    object_face_player(g);
    set_obj8(g, OBJ_GROUP, obj8(g, OBJ_ATTR));
    draw_on_screen(g);
    check_far_off_screen(g);
    if (g->c) {
        set_obj8(g, OBJ_STATE, 4u);
        set_obj8(g, OBJ_SUB_STATE, 4u);
        return;
    }
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: victoroid_fist_attack(g); break;
    case 2u: victoroid_lob_bombs(g); break;
    case 4u: victoroid_jump(g); break;
    case 6u: victoroid_choose(g); break;
    default: break;
    }
    uint8_t index = 0u;
    uint8_t index_2 = 0u;
    if (obj8(g, OBJ_PARAM) == 0u) {
        take_shot_hits(g);
        if (g->n) {
            set_obj8(g, 0x36u, 0x40u);
            set_obj8(g, OBJ_STATE, 4u);
            set_obj8(g, OBJ_SUB_STATE, 0u);
            return;
        }
        if (g->z) {
            index_2 = (uint8_t)g->y;
            g->y = index_2;
            hurt_player_on_touch(g);
            step_anim(g);
            return;
        }
        index = (uint8_t)g->y;
    } else {
        if (near8(g, obj16(g, 0x3Eu) + 0x3Au) == 0u) {
            index_2 = (uint8_t)g->y;
            g->y = index_2;
            hurt_player_on_touch(g);
            step_anim(g);
            return;
        }
        index = (uint8_t)g->y;
    }
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xF1u);
    index_2 = index;
    g->y = index_2;
    hurt_player_on_touch(g);
    step_anim(g);
}

ROUTINE(victoroid_remove) {
    if (obj8(g, OBJ_SUB_STATE) == 0u) {
        set_ram16(g, 0u, 0xFFF0u);
        set_ram16(g, 2u, 0xFFF0u);
        set_ram16(g, 4u, 0x0023u);
        set_ram16(g, 6u, 0x0023u);
        set_ram16(g, 8u, 0x000Fu);
        spawn_random_explosions(g);
        if (obj8(g, 0x36u) != 0u) {
            if ((int8_t)(obj8(g, 0x36u) - 0x20u) < 0) {
                if ((int8_t)(obj8(g, 0x36u) - 0x10u) >= 0) {
                    if ((obj8(g, 0x36u) & 3u) == 0u) {
                        draw_on_screen(g);
                    }
                } else if ((obj8(g, 0x36u) & 7u) == 0u) {
                    draw_on_screen(g);
                }
                add_obj8(g, 0x36u, -1);
                return;
            }
            if ((obj8(g, 0x36u) & 1u) != 0u) {
                add_obj8(g, 0x36u, -1);
                return;
            }
            draw_on_screen(g);
            add_obj8(g, 0x36u, -1);
            return;
        }
        set_obj8(g, OBJ_STATE, 4u);
        set_obj8(g, OBJ_SUB_STATE, 4u);
        uint8_t value = 0u;
        if (rom8(g, DROP_GROUP_OVERRIDES + ram8(g, WRAM_HIT_SHOT_TYPE)) == 0u) {
            value = 4u;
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

ROUTINE(victoroid_fist_attack) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: victoroid_fist_attack_wait(g); break;
    case 2u: victoroid_fist_attack_fire(g); break;
    default: break;
    }
}

ROUTINE(victoroid_fist_attack_wait) {
    add_obj8(g, 0x36u, -1);
    uint8_t index = 0u;
    if (obj8(g, 0x36u) != 0u) {
        index = (uint8_t)g->y;
    } else if (obj8(g, 0x38u) != 0u) {
        uint8_t value = 0u;
        if (obj8(g, 0x35u) == 0u) {
            value = 1u;
        } else {
            value = 5u;
        }
        set_a8(g, value);
        victoroid_pick_kind_anim(g);
        set_anim(g);
        set_obj8(g, 0x39u, 1u);
        set_obj8(g, OBJ_STEP, 2u);
        set_obj8(g, 0x37u, 0u);
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, OBJ_SUB_STATE, 6u);
        set_obj8(g, 0x36u, 0x30u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(victoroid_fist_attack_fire) {
    uint8_t index = 0u;
    if (obj8(g, OBJ_FRAME_FLAGS) == 0u) {
        index = (uint8_t)g->y;
    } else {
        if (obj8(g, OBJ_FRAME_FLAGS) == 1u) {
            victoroid_fire_fist(g);
            return;
        }
        uint8_t value = 0u;
        if (obj8(g, 0x37u) == 0u) {
            if (obj8(g, 0x35u) == 0u) {
                value = 2u;
            } else {
                value = 6u;
            }
        } else if (obj8(g, 0x37u) == 1u) {
            if (obj8(g, 0x35u) == 0u) {
                value = 3u;
            } else {
                value = 7u;
            }
        } else {
            if (obj8(g, 0x37u) != 2u) {
                add_obj8(g, 0x38u, -1);
                set_obj8(g, 0x35u, obj8(g, 0x35u) ^ 1u);
                set_obj8(g, 0x36u, 0x10u);
                if (obj8(g, OBJ_PARAM) == 0u) {
                    set_obj8(g, 0x36u, 0x40u);
                }
                set_a8(g, 0u);
                victoroid_pick_kind_anim(g);
                set_anim(g);
                set_obj8(g, OBJ_STEP, 0u);
                return;
            }
            if (obj8(g, 0x35u) == 0u) {
                value = 4u;
            } else {
                value = 8u;
            }
        }
        set_a8(g, value);
        victoroid_pick_kind_anim(g);
        set_anim(g);
        add_obj8(g, 0x37u, 1);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(victoroid_lob_bombs) {
    uint8_t index = 0u;
    if (obj8(g, OBJ_FRAME_FLAGS) == 0u) {
        index = (uint8_t)g->y;
    } else if (obj8(g, OBJ_FRAME_FLAGS) != 1u) {
        start_anim(g, 0x0Fu);
        add_obj8(g, 0x36u, -1);
        if (obj8(g, 0x36u) != 0u) {
            if (ram8(g, WRAM_PLAYER_FLOOR_SNAP_OFF) == 0u) {
                index = (uint8_t)g->y;
            } else if (obj8(g, 0x3Au) != 0u) {
                index = (uint8_t)g->y;
            } else {
                uint8_t value = obj8(g, 0x35u);
                set_obj8(g, 0x35u, 2u);
                victoroid_fire_fist(g);
                set_obj8(g, 0x35u, value);
                set_obj8(g, 0x3Au, 1u);
                index = (uint8_t)g->y;
            }
        } else {
            set_obj8(g, 0x36u, 0x10u);
            set_obj8(g, 0x3Au, 0u);
            start_anim(g, 0x18u);
            index = (uint8_t)g->y;
        }
    } else {
        victoroid_spawn_bomb(g);
        add_obj8(g, 0x38u, -1);
        if (obj8(g, 0x38u) != 0u) {
            index = (uint8_t)g->y;
        } else {
            set_obj8(g, 0x39u, 0u);
            set_obj8(g, OBJ_SUB_STATE, 6u);
            set_obj8(g, 0x36u, 0x30u);
            start_anim(g, 0x0Fu);
            index = (uint8_t)g->y;
        }
    }
    g->y = index;
}

ROUTINE(victoroid_jump) {
    uint16_t second = g->y;
    move_brake_both_signed(g);
    uint16_t result = g->a;
    uint8_t index = 0u;
    uint8_t value = 0u;
    uint8_t value_2 = 0u;
    if (obj8(g, 0x37u) != 0u) {
        if (obj8(g, 0x37u) == 1u) {
            if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
                index = second;
            } else {
                value = high_byte(result);
                value_2 = 0x0Bu;
                g->a = (value << 8) | value_2;
                set_anim(g);
                add_obj8(g, 0x37u, 1);
                index = (uint8_t)g->y;
            }
        } else {
            if (obj8(g, 0x37u) != 2u) {
                if (obj8(g, 0x37u) == 3u) {
                    collide_terrain(g);
                    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 4u) == 0u) {
                        index = (uint8_t)g->y;
                    } else {
                        set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0u);
                        if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
                            index = (uint8_t)g->y;
                        } else {
                            value = high_byte(g->a);
                            value_2 = 0x0Du;
                            g->a = (value << 8) | value_2;
                            set_anim(g);
                            add_obj8(g, 0x37u, 1);
                            index = (uint8_t)g->y;
                        }
                    }
                } else if (obj8(g, 0x37u) == 4u) {
                    victoroid_stop(g);
                    value = high_byte(result);
                    value_2 = 0x0Eu;
                    g->a = (value << 8) | value_2;
                    set_anim(g);
                    add_obj8(g, 0x37u, 1);
                    index = (uint8_t)g->y;
                } else {
                    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u) {
                        start_anim(g, 0u);
                        set_obj8(g, 0x38u, 3u);
                        set_obj8(g, OBJ_SUB_STATE, 0u);
                        set_obj8(g, OBJ_STEP, 0u);
                        return;
                    }
                    index = second;
                }
                g->y = index;
                return;
            }
            if ((obj16(g, OBJ_Y_SPEED) & 0x8000u) == 0u) {
                index = second;
                g->y = index;
                return;
            }
            value = obj8(g, OBJ_Y_SPEED + 1u);
            value_2 = 0x0Cu;
            g->a = (value << 8) | value_2;
            set_anim(g);
            add_obj8(g, 0x37u, 1);
            index = (uint8_t)g->y;
        }
        g->y = index;
        return;
    }
    set_obj16(g, OBJ_Y_SPEED, 0x0640u);
    set_obj8(g, OBJ_Y_ACCEL, 0x40u);
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 1u);
    value = 6u;
    value_2 = 0x0Au;
    g->a = (value << 8) | value_2;
    set_anim(g);
    add_obj8(g, 0x37u, 1);
    index = (uint8_t)g->y;
    g->y = index;
}

ROUTINE(victoroid_choose) {
    add_obj8(g, 0x36u, -1);
    if (obj8(g, 0x36u) != 0u) {
        uint8_t index = 0u;
        if (obj8(g, OBJ_PARAM) != 0u) {
            index = (uint8_t)g->y;
        } else if (ram8(g, WRAM_PLAYER_BIG_SHOT_COUNT) == 0u) {
            index = (uint8_t)g->y;
        } else {
            set_obj8(g, OBJ_SUB_STATE, 4u);
            start_anim(g, 9u);
            uint16_t second = g->y;
            victoroid_stop(g);
            set_obj8(g, 0x37u, 0u);
            index = second;
        }
        g->y = index;
        return;
    }
    if (obj8(g, OBJ_PARAM) == 0u || obj8(g, 0x39u) == 0u) {
        set_obj8(g, 0x38u, 3u);
        set_obj8(g, 0x36u, 1u);
        set_obj8(g, OBJ_SUB_STATE, 0u);
        set_obj8(g, OBJ_STEP, 0u);
        return;
    }
    set_obj8(g, 0x38u, 4u);
    set_obj8(g, 0x36u, 0x10u);
    set_obj8(g, 0x37u, 0u);
    start_anim(g, 0x18u);
    set_obj8(g, OBJ_SUB_STATE, 2u);
}

ROUTINE(victoroid_spawn_bomb) {
    uint16_t second = g->y;
    find_enemy_shot_slot(g);
    uint16_t index_2 = 0u;
    uint8_t value = 0u;
    uint8_t value_2 = 0u;
    if (!g->z) {
        value = high_byte(g->a);
        value_2 = (uint8_t)g->a;
        index_2 = second;
    } else {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x0Eu);
        set_near8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
        set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
        set_near8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR));
        set_near8(g, g->x + OBJ_PARAM, 0u);
        uint16_t value_4 = (high_byte(g->a) << 8) | (uint8_t)((obj8(g, 0x38u) & 1u) << 2);
        uint16_t index = 0u;
        if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
            index = value_4;
        } else {
            index = (high_byte(g->a) << 8) | (uint8_t)(((obj8(g, 0x38u) & 1u) << 2) + 8u);
        }
        set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X) + rom16(g, VICTOROID_SPAWN_BOMB_DATA + index));
        set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y) + rom16(g, VICTOROID_SPAWN_BOMB_DATA_2 + index));
        uint16_t value_3 = (0u - (obj16(g, OBJ_X) - ram16(g, WRAM_PLAYER_X))) << 3;
        set_near16(g, g->x + OBJ_X_SPEED, value_3);
        play_sound_centred(g, 0x42u);
        value = high_byte(value_3);
        value_2 = (uint8_t)g->a;
        index_2 = (uint8_t)index;
    }
    g->a = (value << 8) | value_2;
    g->y = index_2;
}

ROUTINE(victoroid_fire_fist) {
    uint16_t second = g->y;
    find_enemy_shot_slot(g);
    uint16_t index_2 = 0u;
    if (!g->z) {
        index_2 = second;
    } else {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x0Eu);
        set_near8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
        set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
        set_near8(g, g->x + OBJ_PARAM, 2u);
        set_near8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR));
        set_near8(g, g->x + 0x37u, obj8(g, OBJ_PARAM));
        uint16_t index = 0u;
        if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
            index = (high_byte(g->a) << 8) | (uint8_t)(obj8(g, 0x35u) << 2);
        } else {
            index = (high_byte(g->a) << 8) | (uint8_t)((obj8(g, 0x35u) << 2) + 0x0Cu);
        }
        set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X) + rom16(g, VICTOROID_FIRE_FIST_DATA + index));
        set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y) + rom16(g, VICTOROID_FIRE_FIST_DATA_2 + index));
        play_sound_centred(g, 0x2Eu);
        index_2 = (uint8_t)index;
    }
    g->y = index_2;
}

ROUTINE(victoroid_spawn_armour) {
    find_enemy_shot_slot(g);
    if (g->z) {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x0Eu);
        set_near8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
        set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
        set_near8(g, g->x + OBJ_PARAM, 4u);
        set_near8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR));
        set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X));
        set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y));
        set_near16(g, g->x + 0x3Eu, g->dp);
        set_obj16(g, 0x3Eu, g->x);
    }
}

ROUTINE(victoroid_pick_kind_anim) {
    uint8_t value = 0u;
    if (obj8(g, OBJ_PARAM) == 0u) {
        value = (uint8_t)g->a;
    } else {
        value = (uint8_t)g->a + 0x0Fu;
    }
    g->a = (obj8(g, OBJ_PARAM) << 8) | value;
}

ROUTINE(victoroid_stop) {
    set_obj8(g, OBJ_X_ACCEL, 0u);
    set_obj8(g, OBJ_Y_ACCEL, 0u);
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
}
