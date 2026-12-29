#include "helpers.h"

ROUTINE(update_meta_capsule_shot) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: meta_capsule_shot_start(g); break;
    case 2u: meta_capsule_shot_run(g); break;
    case 4u: meta_capsule_shot_remove(g); break;
    case 6u: meta_capsule_shot_caught(g); break;
    case 8u: meta_capsule_shot_resume(g); break;
    case 0x0Au: meta_capsule_shot_stunned(g); break;
    default: break;
    }
}

ROUTINE(meta_capsule_shot_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_X_ACCEL, 0u);
    set_obj8(g, OBJ_Y_ACCEL, 0u);
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0u);
    switch (obj8(g, OBJ_PARAM)) {
    case 0u: meta_capsule_shot_start_ball(g); break;
    default: break;
    }
}

ROUTINE(meta_capsule_shot_start_ball) {
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj8(g, OBJ_DAMAGE, 2u);
    set_obj8(g, OBJ_HEALTH, 3u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    set_obj8(g, OBJ_WEAKNESS, 1u);
    if (obj8(g, 0x38u) == 0u) {
        set_obj8(g, 0x37u, 0x1Eu);
        set_obj8(g, 0x34u, 0u);
        set_obj8(g, 0x38u, 0u);
        set_obj8(g, OBJ_SUB_STATE, 6u);
        set_obj8(g, OBJ_X_ACCEL, 0u);
        set_obj8(g, OBJ_Y_ACCEL, 0u);
    }
    set_obj16(g, OBJ_HITBOX, (uint16_t)META_CAPSULE_SHOT_START_BALL_DATA);
    g->a = (high_byte((uint16_t)META_CAPSULE_SHOT_START_BALL_DATA) << 8) | 7u;
    set_anim(g);
}

ROUTINE(meta_capsule_shot_caught) {
    if ((obj8(g, 0x33u) & 0x80u) == 0u) {
        add_obj8(g, OBJ_INVULNERABLE, -1);
        if (obj8(g, OBJ_INVULNERABLE) != 0u) {
            meta_capsule_shot_run(g);
            return;
        }
    }
    run_gravity_well_catch(g);
}

ROUTINE(meta_capsule_shot_resume) {
    set_obj8(g, OBJ_STATE, 2u);
    meta_capsule_shot_run(g);
}

ROUTINE(meta_capsule_shot_stunned) {
    run_enemy_stun(g);
}

ROUTINE(meta_capsule_shot_run) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: meta_capsule_shot_fly(g); break;
    case 2u: meta_capsule_shot_follow_floor(g); break;
    case 4u: meta_capsule_shot_follow_wall(g); break;
    case 6u: meta_capsule_shot_wait_and_aim(g); break;
    default: break;
    }
    step_anim(g);
    hurt_player_on_touch(g);
    meta_capsule_shot_count_down(g);
    if (obj8(g, 0x37u) != 0u) {
        meta_capsule_shot_end_at_screen_top(g);
        return;
    }
    set_obj8(g, OBJ_STATE, 4u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
}

ROUTINE(meta_capsule_shot_end) {
    set_obj8(g, OBJ_STATE, 4u);
    set_obj8(g, OBJ_SUB_STATE, 4u);
}

ROUTINE(meta_capsule_shot_remove) {
    remove_enemy(g);
}

ROUTINE(meta_capsule_shot_fly) {
    move_object(g);
    collide_terrain(g);
    uint8_t index = 0u;
    if (obj8(g, OBJ_TERRAIN_TOUCH) == 0u) {
        index = (uint8_t)g->y;
    } else {
        meta_capsule_shot_cling_on_contact(g);
        if (obj8(g, 0x38u) != 0u) {
            index = (uint8_t)g->y;
        } else {
            meta_capsule_shot_split(g);
            add_obj8(g, 0x38u, 1);
            index = (uint8_t)g->y;
        }
    }
    g->y = index;
}

ROUTINE(meta_capsule_shot_follow_floor) {
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        set_obj8(g, OBJ_STATE, 4u);
        set_obj8(g, OBJ_SUB_STATE, 4u);
        return;
    }
    move_object_x(g);
    collide_terrain(g);
    uint8_t index_3 = 0u;
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 3u) != 0u) {
        uint16_t value = 0u;
        if ((obj8(g, 0x34u) & 4u) != 0u) {
            value = 0x0200u;
        } else {
            value = 0xFE00u;
        }
        set_obj16(g, OBJ_Y_SPEED, value);
        if ((obj8(g, OBJ_TERRAIN_TOUCH) & 1u) != 0u) {
            set_obj8(g, 0x34u, obj8(g, 0x34u) | 1u);
            index_3 = (uint8_t)g->y;
        } else {
            set_obj8(g, 0x34u, obj8(g, 0x34u) | 2u);
            index_3 = (uint8_t)g->y;
        }
    } else {
        if ((obj8(g, 0x34u) & obj8(g, OBJ_TERRAIN_TOUCH)) != 0u) {
            return;
        }
        uint8_t index = 0u;
        if ((obj8(g, 0x34u) & 4u) == 0u) {
            meta_capsule_shot_probe_above(g);
            uint8_t index_2 = 0u;
            if (g->c) {
                index_2 = (uint8_t)g->y;
            } else {
                meta_capsule_shot_probe_above_other_end(g);
                if (!g->c) {
                    set_obj16(g, OBJ_Y_SPEED, 0x0200u);
                    index = (uint8_t)g->y;
                    if ((obj16(g, OBJ_X_SPEED) & 0x8000u) != 0u) {
                        set_obj8(g, 0x34u, obj8(g, 0x34u) | 1u);
                        index_3 = index;
                    } else {
                        set_obj8(g, 0x34u, obj8(g, 0x34u) | 2u);
                        index_3 = index;
                    }
                    set_obj8(g, 0x34u, obj8(g, 0x34u) & 0xF3u);
                    set_obj8(g, OBJ_SUB_STATE, 4u);
                    g->y = index_3;
                    return;
                }
                index_2 = (uint8_t)g->y;
            }
            g->y = index_2;
            return;
        }
        set_obj16(g, OBJ_Y_SPEED, 0xFE00u);
        index = (uint8_t)g->y;
        if ((obj16(g, OBJ_X_SPEED) & 0x8000u) != 0u) {
            set_obj8(g, 0x34u, obj8(g, 0x34u) | 1u);
            index_3 = index;
        } else {
            set_obj8(g, 0x34u, obj8(g, 0x34u) | 2u);
            index_3 = index;
        }
    }
    set_obj8(g, 0x34u, obj8(g, 0x34u) & 0xF3u);
    set_obj8(g, OBJ_SUB_STATE, 4u);
    g->y = index_3;
}

ROUTINE(meta_capsule_shot_follow_wall) {
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        set_obj8(g, OBJ_STATE, 4u);
        set_obj8(g, OBJ_SUB_STATE, 4u);
        return;
    }
    move_object_y(g);
    collide_terrain(g);
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 0x0Cu) != 0u) {
        uint16_t value_2 = 0u;
        if ((obj8(g, 0x34u) & 2u) != 0u) {
            value_2 = 0x0200u;
        } else {
            value_2 = 0xFE00u;
        }
        set_obj16(g, OBJ_X_SPEED, value_2);
        if ((obj16(g, OBJ_Y_SPEED) & 0x8000u) == 0u) {
            set_obj8(g, 0x34u, obj8(g, 0x34u) | 8u);
        } else {
            set_obj8(g, 0x34u, obj8(g, 0x34u) | 4u);
        }
        set_obj8(g, 0x34u, obj8(g, 0x34u) & 0xFCu);
        set_obj8(g, OBJ_SUB_STATE, 2u);
        return;
    }
    if ((obj8(g, 0x34u) & obj8(g, OBJ_TERRAIN_TOUCH)) != 0u) {
        return;
    }
    uint8_t index = 0u;
    if ((obj8(g, 0x34u) & 2u) != 0u) {
        meta_capsule_shot_probe_left_wall(g);
        if (g->c) {
            index = (uint8_t)g->y;
            g->y = index;
            return;
        }
    } else {
        meta_capsule_shot_probe_right_wall(g);
        if (g->c) {
            index = (uint8_t)g->y;
            g->y = index;
            return;
        }
    }
    meta_capsule_shot_probe_wall_other_end(g);
    if (g->c) {
        index = (uint8_t)g->y;
        g->y = index;
        return;
    }
    set_obj16(g, OBJ_Y_SPEED, 0u - obj16(g, OBJ_Y_SPEED));
    uint16_t value = 0u;
    if ((obj8(g, 0x34u) & 2u) != 0u) {
        value = 0xFE00u;
    } else {
        value = 0x0200u;
    }
    set_obj16(g, OBJ_X_SPEED, value);
    set_obj8(g, OBJ_SUB_STATE, 0u);
}

ROUTINE(meta_capsule_shot_wait_and_aim) {
    if (near8(g, obj16(g, 0x3Eu)) == 0u || near8(g, obj16(g, 0x3Eu) + OBJ_STATE) == 4u) {
        set_obj8(g, 0x37u, 0x30u);
        set_obj8(g, OBJ_STATE, 4u);
        set_obj8(g, OBJ_SUB_STATE, 4u);
        g->y = (uint8_t)g->y;
        return;
    }
    add_obj8(g, 0x37u, -1);
    uint8_t index = 0u;
    if (obj8(g, 0x37u) != 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, 0x37u, 0x78u);
        set_obj8(g, OBJ_SUB_STATE, 0u);
        direction_to_player(g);
        set_obj16(g, OBJ_X_SPEED, rom16(g, DIRECTION_X_SPEEDS + (uint8_t)((uint8_t)g->a << 2)));
        set_obj16(g, OBJ_Y_SPEED, rom16(g, DIRECTION_Y_SPEEDS + (uint8_t)((uint8_t)g->a << 2)));
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(meta_capsule_shot_split) {
    uint16_t second_2 = g->y;
    find_enemy_shot_slot(g);
    uint16_t index = 0u;
    if (!g->z) {
        index = second_2;
    } else {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x0Au);
        set_near8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
        set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
        set_near8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR));
        set_near8(g, g->x + OBJ_PARAM, 0u);
        set_near8(g, g->x + 0x37u, obj8(g, 0x37u));
        set_near8(g, g->x + OBJ_SUB_STATE, obj8(g, OBJ_SUB_STATE));
        set_near8(g, g->x + 0x38u, 1u);
        set_near8(g, g->x + 0x34u, obj8(g, 0x34u));
        set_near16(g, g->x + OBJ_LAST_X, obj16(g, OBJ_X));
        set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X));
        set_near16(g, g->x + OBJ_LAST_Y, obj16(g, OBJ_Y));
        set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y));
        set_near16(g, g->x + OBJ_Y_SPEED, 0u - obj16(g, OBJ_Y_SPEED));
        set_near16(g, g->x + OBJ_X_SPEED, 0u - obj16(g, OBJ_X_SPEED));
        uint16_t own_page = g->dp;
        g->dp = g->x;
        g->a = (high_byte(g->x) << 8) | 7u;
        set_anim(g);
        uint16_t second = g->y;
        draw_on_screen(g);
        g->dp = own_page;
        index = second;
    }
    g->y = (uint8_t)index;
}

ROUTINE(meta_capsule_shot_cling_on_contact) {
    set_obj8(g, 0x34u, 0u);
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 3u) == 0u) {
        if ((obj8(g, OBJ_TERRAIN_TOUCH) & 4u) == 0u) {
            set_obj16(g, OBJ_LAST_Y, obj16(g, OBJ_Y));
            add_obj16(g, OBJ_Y, -1);
            set_obj8(g, 0x34u, obj8(g, 0x34u) | 8u);
        } else {
            set_obj16(g, OBJ_LAST_Y, obj16(g, OBJ_Y));
            add_obj16(g, OBJ_Y, 1);
            set_obj8(g, 0x34u, obj8(g, 0x34u) | 4u);
        }
        collide_terrain(g);
        uint16_t value_2 = 0u;
        if ((obj16(g, OBJ_X_SPEED) & 0x8000u) != 0u) {
            value_2 = 0xFE00u;
        } else {
            value_2 = 0x0200u;
        }
        set_obj16(g, OBJ_X_SPEED, value_2);
        set_obj16(g, OBJ_Y_SPEED, 0u);
        set_obj8(g, OBJ_SUB_STATE, 2u);
        return;
    }
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 2u) == 0u) {
        set_obj16(g, OBJ_LAST_X, obj16(g, OBJ_X));
        add_obj16(g, OBJ_X, 1);
        set_obj8(g, 0x34u, obj8(g, 0x34u) | 1u);
    } else {
        set_obj16(g, OBJ_LAST_X, obj16(g, OBJ_X));
        add_obj16(g, OBJ_X, -1);
        set_obj8(g, 0x34u, obj8(g, 0x34u) | 2u);
    }
    collide_terrain(g);
    uint16_t value = 0u;
    if ((obj16(g, OBJ_Y_SPEED) & 0x8000u) != 0u) {
        value = 0xFE00u;
    } else {
        value = 0x0200u;
    }
    set_obj16(g, OBJ_Y_SPEED, value);
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj8(g, OBJ_SUB_STATE, 4u);
}

ROUTINE(meta_capsule_shot_probe_right_wall) {
    set_obj8(g, OBJ_PROBE_X, 0x0Eu);
    set_obj8(g, OBJ_PROBE_Y, 8u);
    probe_terrain_long(g);
    g->c = (uint8_t)g->a >= 0x33u;
}

ROUTINE(meta_capsule_shot_probe_left_wall) {
    set_obj8(g, OBJ_PROBE_X, 0xF2u);
    set_obj8(g, OBJ_PROBE_Y, 8u);
    probe_terrain_long(g);
    g->c = (uint8_t)g->a >= 0x33u;
}

ROUTINE(meta_capsule_shot_probe_wall_other_end) {
    set_obj8(g, OBJ_PROBE_Y, 0u - obj8(g, OBJ_PROBE_Y));
    probe_terrain_long(g);
    g->c = (uint8_t)g->a >= 0x33u;
}

ROUTINE(meta_capsule_shot_probe_above) {
    set_obj8(g, OBJ_PROBE_Y, 0xF2u);
    set_obj8(g, OBJ_PROBE_X, 8u);
    probe_terrain_long(g);
    g->c = (uint8_t)g->a >= 0x33u;
}

ROUTINE(meta_capsule_shot_probe_above_other_end) {
    set_obj8(g, OBJ_PROBE_X, (obj8(g, OBJ_PROBE_X) ^ 0xFFu) - 1u);
    probe_terrain_long(g);
    g->c = (uint8_t)g->a >= 0x33u;
}

ROUTINE(snap_x_to_block_centre_unused) {
    set_obj16(g, OBJ_X, ((obj16(g, OBJ_X) + 0x0010u) & 0xFFF0u) - 8u);
}

ROUTINE(meta_capsule_shot_count_down) {
    uint8_t index = 0u;
    uint8_t index_2 = 0u;
    if (obj8(g, OBJ_SUB_STATE) == 6u) {
        index = (uint8_t)g->y;
    } else {
        add_obj8(g, 0x37u, -1);
        uint8_t value_2 = obj8(g, 0x37u);
        if ((int8_t)(value_2 - 0x30u) < 0) {
            if ((int8_t)(value_2 - 0x20u) >= 0) {
                g->y = 0u;
                meta_capsule_shot_slow_down(g);
                if ((value_2 & 1u) != 0u) {
                    index_2 = 0u;
                } else {
                    index = 0u;
                    draw_on_screen(g);
                    index_2 = index;
                }
            } else {
                if ((int8_t)(value_2 - 0x10u) >= 0) {
                    g->y = 4u;
                    meta_capsule_shot_slow_down(g);
                    uint8_t value = value_2 & 3u;
                    if (value != 0u) {
                        index_2 = 4u;
                        g->y = index_2;
                        return;
                    }
                    index = 4u;
                } else {
                    g->y = 8u;
                    meta_capsule_shot_slow_down(g);
                    if ((value_2 & 7u) != 0u) {
                        index_2 = 8u;
                        g->y = index_2;
                        return;
                    }
                    index = 8u;
                }
                draw_on_screen(g);
                index_2 = index;
            }
            g->y = index_2;
            return;
        }
        index = (uint8_t)g->y;
    }
    draw_on_screen(g);
    index_2 = index;
    g->y = index_2;
}

ROUTINE(meta_capsule_shot_end_at_screen_top) {
    if ((int16_t)((obj16(g, OBJ_Y) - ram16(g, WRAM_CAMERA_Y)) - 8u) < 0) {
        set_obj8(g, OBJ_STATE, 4u);
        set_obj8(g, OBJ_SUB_STATE, 4u);
    }
}

ROUTINE(meta_capsule_shot_slow_down) {
    if (obj8(g, OBJ_SUB_STATE) != 0u) {
        uint16_t value = 0u;
        if ((obj16(g, OBJ_X_SPEED) & 0x8000u) != 0u) {
            value = rom16(g, META_CAPSULE_SHOT_SLOW_DOWN_DATA_2 + g->y);
        } else {
            value = rom16(g, META_CAPSULE_SHOT_SLOW_DOWN_DATA + g->y);
        }
        set_obj16(g, OBJ_X_SPEED, value);
        uint16_t value_2 = 0u;
        if ((obj16(g, OBJ_Y_SPEED) & 0x8000u) != 0u) {
            value_2 = rom16(g, META_CAPSULE_SHOT_SLOW_DOWN_DATA_2 + g->y);
        } else {
            value_2 = rom16(g, META_CAPSULE_SHOT_SLOW_DOWN_DATA + g->y);
        }
        set_obj16(g, OBJ_Y_SPEED, value_2);
    }
}
