#include "helpers.h"

ROUTINE(update_hamma_hamma) {
    g->y = (uint8_t)g->y;
    switch (obj8(g, OBJ_STATE)) {
    case 0u: hamma_hamma_start(g); break;
    case 2u: hamma_hamma_run(g); break;
    case 4u: hamma_hamma_remove(g); break;
    case 6u: hamma_hamma_caught(g); break;
    case 8u: hamma_hamma_resume(g); break;
    case 0x0Au: hamma_hamma_stunned(g); break;
    default: break;
    }
}

ROUTINE(hamma_hamma_start) {
    init_object(g);
    set_obj8(g, OBJ_LAYER, 8u);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    object_face_player(g);
    set_obj8(g, OBJ_GROUP, obj8(g, OBJ_ATTR));
    switch ((uint8_t)((obj8(g, OBJ_PARAM) & 1u) << 1)) {
    case 0u: hamma_hamma_start_standing(g); break;
    case 2u: hamma_hamma_start_ambush(g); break;
    default: break;
    }
}

ROUTINE(hamma_hamma_start_standing) {
    set_obj8(g, 0x36u, 0u);
    set_obj8(g, 0x37u, 0u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)HAMMA_HAMMA_START_STANDING_DATA);
    g->a = (high_byte((uint16_t)HAMMA_HAMMA_START_STANDING_DATA) << 8) | 0u;
    set_anim(g);
    if (obj8(g, OBJ_PARAM) == 2u) {
        set_obj8(g, OBJ_WEAKNESS, 0x0Fu);
    }
}

ROUTINE(hamma_hamma_start_ambush) {
    set_obj8(g, OBJ_LAYER, 0x0Cu);
    set_obj8(g, OBJ_SUB_STATE, 6u);
    set_obj8(g, OBJ_INVULNERABLE, 1u);
    set_obj8(g, 0x35u, 0x90u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)HAMMA_HAMMA_START_STANDING_DATA);
    g->a = 0x0520u;
    force_walk_to_x(g);
    hamma_hamma_lock_camera(g);
}

ROUTINE(hamma_hamma_caught) {
    if ((obj8(g, 0x33u) & 0x80u) == 0u) {
        add_obj8(g, OBJ_INVULNERABLE, -1);
        if (obj8(g, OBJ_INVULNERABLE) != 0u) {
            hamma_hamma_run(g);
            return;
        }
    }
    run_gravity_well_catch(g);
}

ROUTINE(hamma_hamma_resume) {
    set_obj8(g, OBJ_STATE, 2u);
    hamma_hamma_run(g);
}

ROUTINE(hamma_hamma_stunned) {
    run_enemy_stun(g);
    if (obj8(g, OBJ_STATE) != 4u && obj8(g, OBJ_HEALTH) != 0u && (obj8(g, OBJ_HEALTH) & 0x80u) == 0u) {
        return;
    }
    if (obj8(g, OBJ_PARAM) != 2u) {
        set_obj8(g, OBJ_STATE, 4u);
        set_obj8(g, OBJ_SUB_STATE, 0u);
        return;
    }
    set_obj8(g, 0x35u, 0x40u);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 0x0Cu);
}

ROUTINE(hamma_hamma_run) {
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | obj8(g, OBJ_GROUP));
    draw_on_screen(g);
    if (obj8(g, OBJ_PARAM) == 1u) {
        hamma_hamma_check_above_screen(g);
        if (!g->z) {
            set_obj8(g, OBJ_STATE, 4u);
            set_obj8(g, OBJ_SUB_STATE, 4u);
            return;
        }
    } else if (obj8(g, OBJ_PARAM) != 2u) {
        hamma_hamma_check_player_far(g);
        if (!g->z) {
            set_obj8(g, OBJ_STATE, 4u);
            set_obj8(g, OBJ_SUB_STATE, 4u);
            return;
        }
    }
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: hamma_hamma_wait_for_player(g); break;
    case 2u: hamma_hamma_rest(g); break;
    case 4u: hamma_hamma_throw(g); break;
    case 6u: hamma_hamma_ambush_wait(g); break;
    case 8u: hamma_hamma_ambush_drop(g); break;
    case 0x0Au: hamma_hamma_break_floor(g); break;
    case 0x0Cu: hamma_hamma_explode_with_floor(g); break;
    default: break;
    }
    take_shot_hits(g);
    if (!g->z) {
        if (g->n) {
            if (obj8(g, OBJ_PARAM) != 2u) {
                set_obj8(g, OBJ_STATE, 4u);
                set_obj8(g, OBJ_SUB_STATE, 0u);
                return;
            }
            set_obj8(g, 0x35u, 0x40u);
            set_obj8(g, OBJ_STATE, 2u);
            set_obj8(g, OBJ_SUB_STATE, 0x0Cu);
            return;
        }
        set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xF1u);
    }
    uint8_t index = 0u;
    if (obj8(g, OBJ_SUB_STATE) == 4u) {
        index = (uint8_t)g->y;
    } else {
        set_obj16(g, OBJ_HITBOX, (uint16_t)HAMMA_HAMMA_RUN_DATA);
        uint8_t weakness = obj8(g, OBJ_WEAKNESS);
        set_obj8(g, OBJ_WEAKNESS, 0x0Du);
        take_shot_hits(g);
        set_obj16(g, OBJ_HITBOX, (uint16_t)HAMMA_HAMMA_START_STANDING_DATA);
        set_obj8(g, OBJ_WEAKNESS, weakness);
        index = (uint8_t)g->y;
    }
    g->y = index;
    hurt_player_on_touch(g);
    step_anim(g);
}

ROUTINE(hamma_hamma_remove) {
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
        if (obj8(g, OBJ_PARAM) == 2u) {
            remove_object(g);
            return;
        }
    }
    if (obj8(g, OBJ_PARAM) == 1u) {
        remove_object(g);
        return;
    }
    remove_and_respawn(g);
}

ROUTINE(hamma_hamma_wait_for_player) {
    uint16_t result = g->a;
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        uint8_t value_2 = 0u;
        uint8_t value_3 = 0u;
        if (obj8(g, 0x36u) == 0u) {
            uint16_t value = 0u;
            if (((uint16_t)(obj16(g, OBJ_X) - ram16(g, WRAM_PLAYER_X)) & 0x8000u) == 0u) {
                value = obj16(g, OBJ_X) - ram16(g, WRAM_PLAYER_X);
            } else {
                value = 0u - (obj16(g, OBJ_X) - ram16(g, WRAM_PLAYER_X));
            }
            if ((int16_t)(value - 0x0070u) >= 0) {
                index = (uint8_t)g->y;
                g->y = index;
                return;
            }
            value_2 = high_byte(value);
            value_3 = 1u;
        } else {
            if (obj8(g, 0x36u) != 1u) {
                start_anim(g, 3u);
                set_obj8(g, 0x35u, 0x30u);
                set_obj8(g, OBJ_SUB_STATE, 2u);
                return;
            }
            play_sound_centred(g, 0x31u);
            value_2 = high_byte(result);
            value_3 = 2u;
        }
        g->a = (value_2 << 8) | value_3;
        set_anim(g);
        add_obj8(g, 0x36u, 1);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(hamma_hamma_rest) {
    add_obj8(g, 0x35u, -1);
    uint8_t index = 0u;
    if (obj8(g, 0x35u) != 0u) {
        index = (uint8_t)g->y;
    } else {
        add_obj8(g, 0x35u, 1);
        uint16_t value = 0u;
        if (((uint16_t)(obj16(g, OBJ_X) - ram16(g, WRAM_PLAYER_X)) & 0x8000u) == 0u) {
            value = obj16(g, OBJ_X) - ram16(g, WRAM_PLAYER_X);
        } else {
            value = 0u - (obj16(g, OBJ_X) - ram16(g, WRAM_PLAYER_X));
        }
        if ((int16_t)(value - 0x00B0u) >= 0) {
            index = (uint8_t)g->y;
        } else {
            set_obj8(g, 0x36u, 0u);
            g->a = (high_byte(value) << 8) | 0x13u;
            set_anim(g);
            set_obj8(g, OBJ_SUB_STATE, 4u);
            index = (uint8_t)g->y;
        }
    }
    g->y = index;
}

ROUTINE(hamma_hamma_throw) {
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u) {
        uint8_t index_2 = 0u;
        uint16_t index_3 = 0u;
        if (obj8(g, 0x36u) != 0u) {
            if (obj8(g, 0x36u) == 1u) {
                hamma_hamma_throw_second_ball(g);
                if (!g->z) {
                    index_3 = g->y;
                } else {
                    index_2 = (uint8_t)g->y;
                    add_obj8(g, 0x36u, 1);
                    index_3 = index_2;
                }
            } else {
                if (obj8(g, 0x36u) != 2u) {
                    if (obj8(g, 0x36u) == 3u) {
                        if (near8(g, obj16(g, 0x3Cu)) != 0u && near8(g, obj16(g, 0x3Cu) + OBJ_STATE) != 4u) {
                            index_3 = g->y;
                        } else {
                            set_near8(g, obj16(g, 0x3Eu) + 0x36u, 1u);
                            start_anim(g, 8u);
                            index_2 = (uint8_t)g->y;
                            add_obj8(g, 0x36u, 1);
                            index_3 = index_2;
                        }
                    } else {
                        if (obj8(g, 0x36u) != 4u) {
                            start_anim(g, 3u);
                            set_obj8(g, 0x35u, 0x70u);
                            set_obj8(g, OBJ_SUB_STATE, 2u);
                            index = (uint8_t)g->y;
                            g->y = index;
                            return;
                        }
                        start_anim(g, 9u);
                        if (near8(g, obj16(g, 0x3Eu)) != 0u && near8(g, obj16(g, 0x3Eu) + OBJ_STATE) != 4u) {
                            index_3 = g->y;
                        } else {
                            start_anim(g, 0x0Au);
                            index_2 = (uint8_t)g->y;
                            add_obj8(g, 0x36u, 1);
                            index_3 = index_2;
                        }
                    }
                    g->y = (uint8_t)index_3;
                    return;
                }
                hamma_hamma_recall_first_ball(g);
                if (!g->z) {
                    index_3 = g->y;
                    g->y = (uint8_t)index_3;
                    return;
                }
                index_2 = (uint8_t)g->y;
                add_obj8(g, 0x36u, 1);
                index_3 = index_2;
            }
            g->y = (uint8_t)index_3;
            return;
        }
        set_obj8(g, 0x37u, 0u);
        hamma_hamma_spawn_ball(g);
        if (!g->z) {
            index_3 = g->y;
            g->y = (uint8_t)index_3;
            return;
        }
        play_sound_centred(g, 0x30u);
        set_obj8(g, 0x35u, 0x30u);
        start_anim(g, 4u);
        index_2 = (uint8_t)g->y;
        add_obj8(g, 0x36u, 1);
        index_3 = index_2;
        g->y = (uint8_t)index_3;
        return;
    }
    index = (uint8_t)g->y;
    g->y = index;
}

ROUTINE(hamma_hamma_ambush_wait) {
    uint8_t index = 0u;
    if ((int16_t)((0x0520u - ram16(g, WRAM_PLAYER_X)) - 2u) >= 0) {
        index = (uint8_t)g->y;
    } else {
        add_obj8(g, 0x35u, -1);
        if (obj8(g, 0x35u) != 0u) {
            index = (uint8_t)g->y;
        } else {
            init_object(g);
            set_obj8(g, OBJ_GROUP, obj8(g, OBJ_ATTR));
            set_obj8(g, OBJ_SUB_STATE, 8u);
            start_anim(g, 0u);
            uint16_t second = g->y;
            hamma_hamma_unlock_camera_y(g);
            set_obj8(g, OBJ_WEAKNESS, 0x0Du);
            set_obj8(g, OBJ_LAYER, 8u);
            set_obj8(g, OBJ_INVULNERABLE, 0u);
            set_obj16(g, OBJ_X, 0x05A0u);
            set_obj16(g, OBJ_Y, 0x0320u);
            set_obj16(g, OBJ_Y_SPEED, 0xFA80u);
            index = second;
        }
    }
    g->y = index;
}

ROUTINE(hamma_hamma_ambush_drop) {
    hamma_hamma_lock_camera_x(g);
    move_object(g);
    collide_terrain(g);
    uint8_t index = 0u;
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 4u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        set_a8(g, 0x10u);
        start_shake_y(g);
        set_obj8(g, OBJ_PROBE_Y, 0x1Au);
        set_obj8(g, OBJ_PROBE_X, 0u);
        probe_terrain_long(g);
        if ((uint8_t)g->a != 0x3Cu) {
            player_end_scene(g);
            set_obj8(g, OBJ_WEAKNESS, 2u);
            set_obj8(g, OBJ_SUB_STATE, 0u);
            return;
        }
        set_obj8(g, 0x35u, 1u);
        set_obj8(g, OBJ_SUB_STATE, 0x0Au);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(hamma_hamma_break_floor) {
    hamma_hamma_blast_floor(g);
    hamma_hamma_clear_ambush_floor(g);
    hamma_hamma_spawn_floor_debris(g);
    set_obj8(g, OBJ_SUB_STATE, 8u);
}

ROUTINE(hamma_hamma_explode_with_floor) {
    if (obj8(g, 0x35u) == 0u) {
        hamma_hamma_clear_floor_below(g);
        set_obj8(g, OBJ_STATE, 4u);
        set_obj8(g, OBJ_SUB_STATE, 0u);
        return;
    }
    uint8_t index = 0u;
    if ((obj8(g, 0x35u) & 0x0Fu) != 0u) {
        index = (uint8_t)g->y;
    } else {
        g->y = 0u;
        hamma_hamma_spawn_floor_blast(g);
        g->y = 1u;
        hamma_hamma_spawn_floor_blast(g);
        g->y = 2u;
        hamma_hamma_spawn_floor_blast(g);
        g->y = 3u;
        hamma_hamma_spawn_floor_blast(g);
        g->y = 4u;
        hamma_hamma_spawn_floor_blast(g);
        index = (uint8_t)g->y;
    }
    add_obj8(g, 0x35u, -1);
    g->y = index;
}

ROUTINE(hamma_hamma_spawn_ball) {
    uint16_t second = g->y;
    find_enemy_shot_slot(g);
    bool flag = false;
    uint16_t index_2 = 0u;
    uint16_t value = 0u;
    if (!g->z) {
        value = g->a;
        index_2 = second;
        flag = g->z;
    } else {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x15u);
        set_near8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
        set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
        set_near8(g, g->x + OBJ_PARAM, obj8(g, 0x37u));
        set_near8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR));
        uint16_t index = 0u;
        if ((near8(g, g->x + OBJ_ATTR) & 0x40u) == 0u) {
            index = (uint8_t)(obj8(g, 0x37u) << 2);
        } else {
            index = (uint8_t)((obj8(g, 0x37u) << 2) + 8u);
        }
        set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X) + rom16(g, HAMMA_HAMMA_SPAWN_BALL_DATA + index));
        set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y) + rom16(g, HAMMA_HAMMA_SPAWN_BALL_DATA_2 + index));
        set_near16(g, g->x + 0x3Eu, g->dp);
        if (obj8(g, 0x37u) != 0u) {
            set_obj16(g, 0x3Eu, g->x);
            value = 0u;
            index_2 = index;
            flag = true;
        } else {
            set_obj16(g, 0x3Cu, g->x);
            value = 0u;
            index_2 = index;
            flag = true;
        }
    }
    g->a = value;
    g->y = (uint8_t)index_2;
    g->z = flag;
}

ROUTINE(hamma_hamma_check_player_far) {
    uint16_t value = 0u;
    if (((uint16_t)(obj16(g, OBJ_X) - ram16(g, WRAM_PLAYER_X)) & 0x8000u) == 0u) {
        value = obj16(g, OBJ_X) - ram16(g, WRAM_PLAYER_X);
    } else {
        value = 0u - (obj16(g, OBJ_X) - ram16(g, WRAM_PLAYER_X));
    }
    uint16_t value_3 = 0u;
    if ((int16_t)(value - 0x0100u) >= 0) {
        value_3 = value;
    } else {
        uint16_t value_2 = 0u;
        if (((uint16_t)(obj16(g, OBJ_Y) - ram16(g, WRAM_PLAYER_Y)) & 0x8000u) == 0u) {
            value_2 = obj16(g, OBJ_Y) - ram16(g, WRAM_PLAYER_Y);
        } else {
            value_2 = 0u - (obj16(g, OBJ_Y) - ram16(g, WRAM_PLAYER_Y));
        }
        if ((int16_t)(value_2 - 0x0100u) < 0) {
            g->a = (high_byte(value_2) << 8) | 0u;
            g->z = true;
            return;
        }
        value_3 = value_2;
    }
    g->a = (high_byte(value_3) << 8) | 1u;
    g->z = false;
}

ROUTINE(hamma_hamma_check_above_screen) {
    if (((uint16_t)(ram16(g, WRAM_CAMERA_Y) - obj16(g, OBJ_Y)) & 0x8000u) == 0u) {
        g->a = (high_byte((uint16_t)(ram16(g, WRAM_CAMERA_Y) - obj16(g, OBJ_Y))) << 8) | 1u;
        g->z = false;
        return;
    }
    g->a = (high_byte((uint16_t)(ram16(g, WRAM_CAMERA_Y) - obj16(g, OBJ_Y))) << 8) | 0u;
    g->z = true;
}

ROUTINE(hamma_hamma_throw_second_ball) {
    start_anim(g, 5u);
    add_obj8(g, 0x35u, -1);
    uint8_t index = 0u;
    if (obj8(g, 0x35u) != 0u) {
        index = (uint8_t)g->y;
    } else if (near8(g, obj16(g, 0x3Cu) + OBJ_SUB_STATE) != 6u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, 0x35u, 0x30u);
        set_obj8(g, 0x37u, 1u);
        g->y = (uint8_t)g->y;
        hamma_hamma_spawn_ball(g);
        if (g->z) {
            play_sound_centred(g, 0x30u);
            start_anim(g, 6u);
            g->z = true;
            return;
        }
        set_obj8(g, 0x35u, 1u);
        index = (uint8_t)g->y;
    }
    g->y = index;
    g->z = false;
}

ROUTINE(hamma_hamma_recall_first_ball) {
    start_anim(g, 7u);
    add_obj8(g, 0x35u, -1);
    if (obj8(g, 0x35u) != 0u || near8(g, obj16(g, 0x3Eu) + OBJ_SUB_STATE) != 6u) {
        g->z = false;
        return;
    }
    set_near8(g, obj16(g, 0x3Cu) + 0x36u, 1u);
    g->z = true;
}

ROUTINE(hamma_hamma_clear_ambush_floor) {
    set_ram16(g, 0x002Cu, obj16(g, OBJ_X) - 0x0078u);
    set_ram16(g, 0x002Eu, obj16(g, OBJ_Y) + 0x0018u);
    set_a8(g, 0u);
    change_blocks_at(g);
}

ROUTINE(hamma_hamma_clear_floor_below) {
    set_ram16(g, 0x002Cu, obj16(g, OBJ_X) - 0x0018u);
    set_ram16(g, 0x002Eu, obj16(g, OBJ_Y) + 0x0018u);
    set_a8(g, 6u);
    change_blocks_at(g);
}

ROUTINE(hamma_hamma_blast_floor) {
    uint8_t index = 0u;
    while (rom16(g, HAMMA_HAMMA_BLAST_FLOOR_DATA + index) != 0u) {
        g->a = rom16(g, HAMMA_HAMMA_BLAST_FLOOR_DATA + index);
        spawn_blast_at_offset(g);
        index = index + 2u;
    }
}

ROUTINE(hamma_hamma_spawn_floor_debris) {
    uint8_t index = 0u;
    do {
        g->y = index;
        hamma_hamma_spawn_floor_debris_piece(g);
        index = index + 1u;
    } while (index != 0x10u);
    g->y = index;
}

ROUTINE(hamma_hamma_spawn_floor_debris_piece) {
    uint16_t second = g->y;
    find_effect_slot(g);
    if (g->z) {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x14u);
        set_near8(g, g->x + OBJ_TILE_BASE, 0xD0u);
        set_near8(g, g->x + OBJ_SPRITE_SET, 0x7Fu);
        set_near8(g, g->x + OBJ_ATTR, 0x2Du);
        uint8_t value = rom8(g, HAMMA_HAMMA_SPAWN_FLOOR_DEBRIS_PIECE_DATA + second) + 3u;
        set_near8(g, g->x + OBJ_PARAM, value);
        uint16_t value_3 = (high_byte(g->a) << 8) | (uint8_t)(second << 2);
        set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X) + rom16(g, HAMMA_HAMMA_SPAWN_FLOOR_DEBRIS_PIECE_DATA_2 + value_3));
        uint16_t value_2 = obj16(g, OBJ_Y) + rom16(g, HAMMA_HAMMA_SPAWN_FLOOR_DEBRIS_PIECE_DATA_3 + value_3);
        set_near16(g, g->x + OBJ_Y, value_2);
    }
}

ROUTINE(hamma_hamma_lock_camera) {
    set_ram16(g, WRAM_CAMERA_TARGET_MIN_X, 0x0500u);
    set_ram16(g, WRAM_CAMERA_TARGET_MAX_X, 0x0500u);
    set_ram16(g, WRAM_CAMERA_TARGET_MIN_Y, 0x0300u);
    set_ram16(g, WRAM_CAMERA_TARGET_MAX_Y, 0x0300u);
}

ROUTINE(hamma_hamma_unlock_camera_y) {
    set_ram16(g, WRAM_CAMERA_TARGET_MIN_Y, 0x0300u);
    set_ram16(g, WRAM_CAMERA_TARGET_MAX_Y, 0x0660u);
}

ROUTINE(hamma_hamma_lock_camera_x) {
    set_ram16(g, WRAM_CAMERA_TARGET_MIN_X, 0x0500u);
    set_ram16(g, WRAM_CAMERA_TARGET_MAX_X, 0x0500u);
}

ROUTINE(hamma_hamma_spawn_floor_blast) {
    uint16_t second = g->y;
    find_effect_slot(g);
    uint16_t slot = g->x;
    uint16_t index = 0u;
    if (!g->z) {
        index = second;
    } else {
        set_near8(g, slot, near8(g, slot) + 1u);
        set_near8(g, slot + OBJ_TYPE, 0x10u);
        set_near8(g, slot + OBJ_TILE_BASE, 0u);
        set_near8(g, slot + OBJ_SPRITE_SET, 8u);
        set_near8(g, slot + OBJ_ATTR, 0x34u);
        set_near8(g, slot + OBJ_STATE, 1u);
        random(g);
        set_near16(g, slot + OBJ_Y, ((ram8(g, WRAM_RANDOM_SEED + 1u) & 7u) + 0x0020u) + obj16(g, OBJ_Y));
        uint16_t value_3 = second << 1;
        uint8_t value_2 = value_3 & 0x0Fu;
        uint16_t value = obj16(g, OBJ_X) + rom16(g, HAMMA_HAMMA_SPAWN_FLOOR_BLAST_DATA + value_2);
        set_near16(g, slot + OBJ_X, value);
        uint16_t own_page = g->dp;
        g->dp = slot;
        g->a = (high_byte(slot) << 8) | 5u;
        set_anim(g);
        g->dp = own_page;
        index = g->y;
    }
    g->y = (uint8_t)index;
}
