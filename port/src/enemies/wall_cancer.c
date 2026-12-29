#include "helpers.h"

ROUTINE(update_wall_cancer) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: wall_cancer_start(g); break;
    case 2u: wall_cancer_run(g); break;
    case 4u: wall_cancer_remove(g); break;
    case 6u: wall_cancer_caught(g); break;
    case 8u: wall_cancer_resume(g); break;
    case 0x0Au: wall_cancer_stunned(g); break;
    default: break;
    }
}

ROUTINE(wall_cancer_start) {
    init_object(g);
    set_obj8(g, OBJ_LAYER, 8u);
    if (obj8(g, OBJ_PARAM) != 0u) {
        set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) ^ 0x40u);
    }
    set_obj8(g, OBJ_GROUP, obj8(g, OBJ_ATTR));
    set_obj8(g, 0x34u, 0u);
    set_obj8(g, 0x36u, 0u);
    set_obj8(g, 0x37u, 4u);
    set_obj8(g, 0x38u, 6u);
    set_obj8(g, 0x35u, 1u);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)WALL_CANCER_START_DATA);
    g->a = (high_byte((uint16_t)WALL_CANCER_START_DATA) << 8) | 2u;
    set_anim(g);
}

ROUTINE(wall_cancer_caught) {
    if ((obj8(g, 0x33u) & 0x80u) == 0u) {
        add_obj8(g, OBJ_INVULNERABLE, -1);
        if (obj8(g, OBJ_INVULNERABLE) != 0u) {
            wall_cancer_run(g);
            return;
        }
    }
    check_far_off_screen(g);
    if (!g->c) {
        set_obj8(g, OBJ_VISIBLE, 1u);
    }
    run_gravity_well_catch(g);
}

ROUTINE(wall_cancer_resume) {
    set_obj8(g, OBJ_STATE, 2u);
    wall_cancer_run(g);
}

ROUTINE(wall_cancer_stunned) {
    run_enemy_stun(g);
}

ROUTINE(wall_cancer_run) {
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_GROUP));
    draw_on_screen(g);
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        set_obj8(g, OBJ_STATE, 4u);
        set_obj8(g, OBJ_SUB_STATE, 4u);
        return;
    }
    step_anim(g);
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: wall_cancer_walk(g); break;
    case 2u: wall_cancer_fire_two_balls(g); break;
    case 4u: wall_cancer_fire_joined_balls(g); break;
    case 6u: wall_cancer_answer_charge(g); break;
    default: break;
    }
    hurt_player_on_touch(g);
    take_shot_hits(g);
    if (!g->z) {
        if (g->n) {
            set_obj8(g, OBJ_STATE, 4u);
            set_obj8(g, OBJ_SUB_STATE, 0u);
            return;
        }
        set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xF1u);
    }
}

ROUTINE(wall_cancer_remove) {
    if (obj8(g, OBJ_SUB_STATE) != 0u) {
        remove_and_respawn(g);
        return;
    }
    add_obj8(g, OBJ_SUB_STATE, 1);
    wall_cancer_explode(g);
    wall_cancer_spawn_debris(g);
}

ROUTINE(wall_cancer_walk) {
    uint16_t second = g->y;
    wall_cancer_take_step(g);
    uint8_t index_2 = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        index_2 = second;
    } else if ((uint8_t)(obj8(g, OBJ_ANIM_TIMER) - 1u) != 0u) {
        index_2 = second;
    } else {
        wall_cancer_check_turn(g);
        uint8_t index = 0u;
        if (g->z) {
            index = (uint8_t)g->y;
        } else {
            wall_cancer_turn_back(g);
            index = (uint8_t)g->y;
        }
        if (ram8(g, WRAM_PLAYER_CHARGE_TIME) == 0u) {
            add_obj8(g, 0x37u, -1);
            if (obj8(g, 0x37u) != 0u) {
                index_2 = index;
            } else {
                set_obj8(g, 0x34u, 1u);
                set_obj8(g, 0x37u, 4u);
                start_anim(g, 0u);
                if ((obj8(g, 0x35u) & 2u) == 0u) {
                    set_obj8(g, OBJ_SUB_STATE, 4u);
                    index_2 = (uint8_t)g->y;
                } else {
                    set_obj8(g, OBJ_SUB_STATE, 2u);
                    index_2 = (uint8_t)g->y;
                }
            }
        } else {
            set_obj8(g, 0x34u, 0x30u);
            start_anim(g, 0u);
            set_obj8(g, OBJ_SUB_STATE, 6u);
            index_2 = (uint8_t)g->y;
        }
    }
    g->y = index_2;
}

ROUTINE(wall_cancer_fire_two_balls) {
    add_obj8(g, 0x34u, -1);
    uint8_t index = 0u;
    if (obj8(g, 0x34u) != 0u) {
        index = (uint8_t)g->y;
    } else {
        uint8_t value = 0u;
        if ((obj8(g, 0x35u) >> 2) == 0u) {
            set_a8(g, 0u);
            g->y = 0u;
            wall_cancer_spawn_ball(g);
            g->y = 4u;
            wall_cancer_spawn_ball(g);
            value = 3u;
        } else {
            if ((obj8(g, 0x35u) >> 2) != 1u) {
                set_obj8(g, 0x35u, obj8(g, 0x35u) & 3u);
                set_obj8(g, OBJ_SUB_STATE, 0u);
                wall_cancer_walk_again(g);
                return;
            }
            value = 0u;
        }
        start_anim(g, value);
        set_obj8(g, 0x34u, 0x30u);
        add_obj8(g, 0x35u, 4);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(wall_cancer_fire_joined_balls) {
    add_obj8(g, 0x34u, -1);
    uint8_t index = 0u;
    if (obj8(g, 0x34u) != 0u) {
        index = (uint8_t)g->y;
    } else {
        uint8_t value = 0u;
        if ((obj8(g, 0x35u) >> 2) == 0u) {
            g->y = 0u;
            wall_cancer_spawn_joined_ball(g);
            g->y = 1u;
            wall_cancer_spawn_joined_ball(g);
            play_sound_centred(g, 0x47u);
            value = 3u;
        } else {
            if ((obj8(g, 0x35u) >> 2) != 1u) {
                set_obj8(g, 0x35u, obj8(g, 0x35u) & 3u);
                wall_cancer_walk_again(g);
                set_obj8(g, OBJ_SUB_STATE, 0u);
                return;
            }
            value = 0u;
        }
        start_anim(g, value);
        set_obj8(g, 0x34u, 0x30u);
        add_obj8(g, 0x35u, 4);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(wall_cancer_answer_charge) {
    uint8_t index = 0u;
    uint8_t value = 0u;
    if ((int8_t)((obj8(g, 0x35u) >> 2) - 2u) >= 0 || ram8(g, WRAM_PLAYER_CHARGE_TIME) != 0u) {
        add_obj8(g, 0x34u, -1);
        if (obj8(g, 0x34u) != 0u) {
            index = (uint8_t)g->y;
        } else {
            if ((obj8(g, 0x35u) >> 2) == 0u) {
                set_a8(g, 2u);
                g->y = 0u;
                wall_cancer_spawn_ball(g);
                g->y = 4u;
                wall_cancer_spawn_ball(g);
                set_obj8(g, 0x34u, 0x30u);
                play_sound_centred(g, 0x47u);
                value = 3u;
            } else if ((obj8(g, 0x35u) >> 2) == 1u) {
                set_obj8(g, 0x34u, 0x5Au);
                value = 4u;
            } else {
                if ((obj8(g, 0x35u) >> 2) != 2u) {
                    set_obj8(g, 0x35u, obj8(g, 0x35u) & 3u);
                    set_obj8(g, OBJ_SUB_STATE, 0u);
                    wall_cancer_walk_again(g);
                    return;
                }
                set_obj8(g, 0x35u, obj8(g, 0x35u) | 8u);
                set_obj8(g, 0x35u, obj8(g, 0x35u) & 0xFBu);
                set_obj8(g, 0x34u, 0x30u);
                value = 0u;
            }
            start_anim(g, value);
            add_obj8(g, 0x35u, 4);
            index = (uint8_t)g->y;
        }
        g->y = index;
        return;
    }
    set_obj8(g, 0x35u, obj8(g, 0x35u) | 8u);
    set_obj8(g, 0x35u, obj8(g, 0x35u) & 0xFBu);
    set_obj8(g, 0x34u, 0x30u);
    value = 0u;
    start_anim(g, value);
    add_obj8(g, 0x35u, 4);
    index = (uint8_t)g->y;
    g->y = index;
}

ROUTINE(wall_cancer_take_step) {
    if ((obj8(g, 0x36u) & 1u) == 0u) {
        if ((obj8(g, OBJ_FRAME_FLAGS) & 0x0Fu) == 0u) {
            return;
        }
        set_obj8(g, 0x36u, obj8(g, 0x36u) | 1u);
        set_obj8(g, 0x36u, obj8(g, 0x36u) & 0xFDu);
        uint16_t value = 0u;
        if ((obj8(g, 0x35u) & 1u) != 0u) {
            value = obj8(g, OBJ_FRAME_FLAGS) & 0x0Fu;
        } else {
            value = (0u - (obj8(g, OBJ_FRAME_FLAGS) & 0x0Fu)) | 0xFF00u;
        }
        set_obj16(g, OBJ_Y, value + obj16(g, OBJ_Y));
    }
    if ((uint8_t)(obj8(g, OBJ_ANIM_TIMER) - 1u) == 0u) {
        set_obj8(g, 0x36u, 0u);
    }
}

ROUTINE(wall_cancer_walk_again) {
    uint8_t index = 0u;
    if ((obj8(g, 0x35u) & 1u) != 0u) {
        start_anim(g, 2u);
        index = (uint8_t)g->y;
    } else {
        start_anim(g, 1u);
        index = (uint8_t)g->y;
    }
    set_obj8(g, 0x35u, obj8(g, 0x35u) ^ 2u);
    g->y = index;
}

ROUTINE(wall_cancer_turn_back) {
    uint8_t value = 0u;
    if ((obj8(g, 0x35u) & 1u) != 0u) {
        value = 1u;
    } else {
        value = 2u;
    }
    start_anim(g, value);
    set_obj8(g, 0x35u, obj8(g, 0x35u) ^ 1u);
    set_obj8(g, 0x38u, 6u);
}

ROUTINE(wall_cancer_spawn_ball) {
    uint16_t result = g->a;
    uint16_t second = g->y;
    find_enemy_shot_slot(g);
    uint16_t value = 0u;
    if (!g->z) {
        value = g->a;
    } else {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 6u);
        set_near8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR));
        set_near8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
        set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
        set_near8(g, g->x + OBJ_STATE, 0u);
        set_near8(g, g->x + OBJ_PARAM, result);
        set_near8(g, g->x + 0x35u, (uint8_t)second >> 2);
        uint16_t index = 0u;
        if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
            index = second;
        } else {
            uint16_t value_2 = second + 8u;
            index = value_2;
        }
        set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X) + rom16(g, WALL_CANCER_SPAWN_BALL_DATA + index));
        set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y) + rom16(g, WALL_CANCER_SPAWN_BALL_DATA_2 + index));
        set_near16(g, g->x + 0x3Eu, g->dp);
        value = g->dp;
    }
    g->a = (high_byte(value) << 8) | (uint8_t)result;
}

ROUTINE(wall_cancer_spawn_joined_ball) {
    uint16_t second = g->y;
    find_enemy_shot_slot(g);
    uint16_t value = 0u;
    if (!g->z) {
        value = g->a;
    } else {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 6u);
        set_near8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR));
        set_near8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
        set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
        set_near8(g, g->x + OBJ_STATE, 0u);
        set_near8(g, g->x + OBJ_PARAM, 4u);
        set_near8(g, g->x + 0x35u, second);
        set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X));
        set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y));
        set_near16(g, g->x + 0x3Eu, g->dp);
        value = g->dp;
    }
    g->a = value;
}

ROUTINE(wall_cancer_spawn_debris) {
    set_ram8(g, 0u, obj8(g, OBJ_LAYER));
    set_ram8(g, 1u, 0x2Du);
    set_a8(g, 0u);
    spawn_own_debris(g);
    set_a8(g, 1u);
    spawn_own_debris(g);
    set_a8(g, 2u);
    spawn_own_debris(g);
    set_a8(g, 3u);
    spawn_own_debris(g);
}

ROUTINE(wall_cancer_explode) {
    uint16_t second = g->y;
    add_obj8(g, OBJ_SUB_STATE, 1);
    set_a8(g, 0x0Au);
    drop_random_item(g);
    spawn_explosion(g);
    play_sound_centred(g, 0x23u);
    g->y = (uint8_t)second;
}

ROUTINE(wall_cancer_check_turn) {
    wall_cancer_probe_ahead(g);
    uint8_t index = 0u;
    if (!g->z) {
        index = (uint8_t)g->y;
    } else {
        wall_cancer_probe_wall(g);
        if (g->z) {
            index = (uint8_t)g->y;
        } else {
            add_obj8(g, 0x38u, -1);
            if (obj8(g, 0x38u) != 0u) {
                g->z = true;
                return;
            }
            index = (uint8_t)g->y;
        }
    }
    g->y = index;
    g->z = false;
}

ROUTINE(wall_cancer_probe_ahead) {
    uint8_t index = 0u;
    if ((obj8(g, 0x35u) & 1u) != 0u) {
        index = 0x18u;
    } else {
        index = 0xE8u;
    }
    set_obj8(g, OBJ_PROBE_Y, index);
    set_obj8(g, OBJ_PROBE_X, 0u);
    probe_terrain_long(g);
    g->z = ((uint8_t)g->a & 0x7Fu) == 0u;
}

ROUTINE(wall_cancer_probe_wall) {
    uint8_t index = 0u;
    if (obj8(g, OBJ_PARAM) == 0u) {
        index = 0x0Au;
    } else {
        index = 0xF6u;
    }
    set_obj8(g, OBJ_PROBE_X, index);
    probe_terrain_long(g);
    g->z = ((uint8_t)g->a & 0x7Fu) == 0u;
}
