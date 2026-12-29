#include "helpers.h"

ROUTINE(update_drill_waying) {
    g->y = (uint8_t)g->y;
    switch (obj8(g, OBJ_STATE)) {
    case 0u: drill_waying_start(g); break;
    case 2u: drill_waying_run(g); break;
    case 4u: drill_waying_remove(g); break;
    case 6u: drill_waying_ignore_catch(g); break;
    case 8u: drill_waying_resume(g); break;
    case 0x0Au: drill_waying_stunned(g); break;
    default: break;
    }
}

ROUTINE(drill_waying_start) {
    init_object(g);
    set_obj8(g, OBJ_LAYER, 6u);
    set_obj8(g, 0x35u, 0x28u);
    set_obj8(g, 0x37u, 0u);
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0u);
    set_obj8(g, OBJ_Y_ACCEL, 0u);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    start_anim(g, 0u);
    object_face_player(g);
    set_obj8(g, OBJ_GROUP, obj8(g, OBJ_ATTR));
    uint16_t value = 0u;
    if ((obj8(g, OBJ_ATTR) & 0x40u) != 0u) {
        value = 0x0120u;
    } else {
        value = 0xFEE0u;
    }
    set_obj16(g, OBJ_X_SPEED, value);
    set_obj16(g, OBJ_HITBOX, (uint16_t)DRILL_WAYING_START_DATA);
}

ROUTINE(drill_waying_ignore_catch) {
    set_obj8(g, OBJ_STATE, 2u);
    drill_waying_run(g);
}

ROUTINE(drill_waying_resume) {
    set_obj8(g, OBJ_STATE, 2u);
    drill_waying_run(g);
}

ROUTINE(drill_waying_stunned) {
    run_enemy_stun(g);
}

ROUTINE(drill_waying_run) {
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | obj8(g, OBJ_GROUP));
    draw_on_screen(g);
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        set_obj8(g, OBJ_STATE, 4u);
        set_obj8(g, OBJ_SUB_STATE, 4u);
        return;
    }
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: drill_waying_patrol(g); break;
    case 2u: drill_waying_lob_bomb(g); break;
    case 4u: drill_waying_launch_drills(g); break;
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

ROUTINE(drill_waying_patrol) {
    drill_waying_look_for_player(g);
    uint8_t index_2 = 0u;
    if (obj8(g, OBJ_SUB_STATE) != 0u) {
        index_2 = (uint8_t)g->y;
    } else {
        set_a8(g, 4u);
        drill_waying_probe_ahead(g);
        uint8_t index = 0u;
        if (((uint8_t)g->a & 3u) != 0u) {
            index = (uint8_t)g->y;
        } else {
            set_a8(g, 0x12u);
            drill_waying_probe_ahead(g);
            uint16_t second = g->y;
            if (((uint8_t)g->a & 3u) == 0u) {
                index = (uint8_t)g->y;
            } else {
                move_object_x(g);
                add_obj8(g, 0x35u, -1);
                if (obj8(g, 0x35u) != 0u) {
                    index_2 = second;
                    g->y = index_2;
                    return;
                }
                index = second;
            }
        }
        set_obj16(g, OBJ_X_SPEED, 0u - obj16(g, OBJ_X_SPEED));
        set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) ^ 0x40u);
        set_obj8(g, OBJ_GROUP, obj8(g, OBJ_ATTR));
        set_obj8(g, 0x35u, 0x28u - obj8(g, 0x35u));
        index_2 = index;
    }
    g->y = index_2;
}

ROUTINE(drill_waying_lob_bomb) {
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        start_anim(g, 0x0Cu);
        add_obj8(g, 0x36u, -1);
        if (obj8(g, 0x36u) != 0u) {
            index = (uint8_t)g->y;
        } else {
            if (obj8(g, 0x37u) == 0u) {
                drill_waying_spawn_smoke(g);
                drill_waying_spawn_bomb(g);
                set_obj8(g, 0x36u, 0x30u);
                start_anim(g, 0x0Bu);
                set_obj8(g, 0x37u, 1u);
                return;
            }
            set_obj8(g, OBJ_SUB_STATE, 0u);
            start_anim(g, 0u);
            set_obj8(g, 0x37u, 0u);
            index = (uint8_t)g->y;
        }
    }
    g->y = index;
}

ROUTINE(drill_waying_launch_drills) {
    uint8_t index_2 = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        index_2 = (uint8_t)g->y;
    } else {
        uint8_t index = 0u;
        if (obj8(g, 0x37u) != 0u) {
            if (obj8(g, 0x37u) == 1u) {
                add_obj8(g, 0x36u, -1);
                if (obj8(g, 0x36u) != 0u) {
                    index_2 = (uint8_t)g->y;
                } else {
                    set_obj8(g, 0x36u, 0x20u);
                    start_anim(g, 9u);
                    index = (uint8_t)g->y;
                    add_obj8(g, 0x37u, 1);
                    index_2 = index;
                }
            } else {
                if (obj8(g, 0x37u) != 2u) {
                    if (obj8(g, 0x37u) == 3u) {
                        add_obj8(g, 0x36u, -1);
                        if (obj8(g, 0x36u) != 0u) {
                            index_2 = (uint8_t)g->y;
                        } else {
                            set_obj8(g, 0x36u, 0x20u);
                            start_anim(g, 0x0Au);
                            index = (uint8_t)g->y;
                            add_obj8(g, 0x37u, 1);
                            index_2 = index;
                        }
                    } else {
                        start_anim(g, 0x0Cu);
                        add_obj8(g, 0x36u, -1);
                        if (obj8(g, 0x36u) != 0u) {
                            index_2 = (uint8_t)g->y;
                        } else {
                            set_obj8(g, OBJ_SUB_STATE, 0u);
                            set_obj8(g, 0x37u, 0u);
                            start_anim(g, 0u);
                            index_2 = (uint8_t)g->y;
                        }
                    }
                    g->y = index_2;
                    return;
                }
                start_anim(g, 0x0Cu);
                add_obj8(g, 0x36u, -1);
                if (obj8(g, 0x36u) != 0u) {
                    index_2 = (uint8_t)g->y;
                    g->y = index_2;
                    return;
                }
                drill_waying_spawn_drill(g);
                set_obj8(g, 0x36u, 0x20u);
                start_anim(g, 0x0Eu);
                index = (uint8_t)g->y;
                add_obj8(g, 0x37u, 1);
                index_2 = index;
            }
            g->y = index_2;
            return;
        }
        drill_waying_spawn_drill(g);
        set_obj8(g, 0x36u, 0x20u);
        start_anim(g, 0x0Du);
        index = (uint8_t)g->y;
        add_obj8(g, 0x37u, 1);
        index_2 = index;
    }
    g->y = index_2;
}

ROUTINE(drill_waying_remove) {
    uint8_t index = 0u;
    if (obj8(g, OBJ_SUB_STATE) != 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | obj8(g, OBJ_GROUP));
        set_ram8(g, 0u, 2u);
        set_ram8(g, 1u, 0x2Bu);
        set_obj8(g, 0x37u, 0u);
        drill_waying_spawn_drill(g);
        set_obj8(g, 0x37u, 2u);
        drill_waying_spawn_drill(g);
        uint16_t second = g->y;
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
            value = 4u;
        } else if ((uint8_t)(rom8(g, DROP_GROUP_OVERRIDES + ram8(g, WRAM_HIT_SHOT_TYPE)) - 1u) == 0u) {
            value = 7u;
        } else {
            value = 8u;
        }
        set_a8(g, value);
        drop_random_item(g);
        index = second;
    }
    remove_and_respawn(g);
    g->y = index;
}

ROUTINE(drill_waying_look_for_player) {
    g->y = 0x0010u;
    check_player_near_y(g);
    if (g->c) {
        return;
    }
    random(g);
    if (((uint8_t)g->a & 1u) == 0u) {
        set_obj8(g, OBJ_SUB_STATE, 4u);
    } else {
        set_obj8(g, OBJ_SUB_STATE, 2u);
    }
    set_obj8(g, 0x36u, 1u);
    start_anim(g, 0x0Cu);
    object_face_player(g);
    if (((obj8(g, OBJ_ATTR) ^ obj8(g, OBJ_GROUP)) & 0x40u) != 0u) {
        set_obj8(g, OBJ_GROUP, obj8(g, OBJ_ATTR));
        set_obj16(g, OBJ_X_SPEED, 0u - obj16(g, OBJ_X_SPEED));
        set_obj8(g, 0x35u, 0x28u - obj8(g, 0x35u));
    }
}

ROUTINE(drill_waying_probe_ahead) {
    set_obj8(g, OBJ_PROBE_Y, (uint8_t)g->a);
    set_obj8(g, OBJ_PROBE_X, 0xE8u);
    if ((obj8(g, OBJ_ATTR) & 0x40u) != 0u) {
        set_obj8(g, OBJ_PROBE_X, 0x18u);
    }
    probe_terrain_long(g);
}

ROUTINE(drill_waying_spawn_drill) {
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
        set_near8(g, g->x + OBJ_TYPE, 7u);
        set_near8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
        set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
        set_near8(g, g->x + OBJ_ATTR, obj8(g, OBJ_GROUP));
        set_near8(g, g->x + OBJ_PARAM, 0u);
        uint16_t value_4 = (high_byte(g->a) << 8) | (uint8_t)(obj8(g, 0x37u) << 1);
        uint16_t index = 0u;
        if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
            index = value_4;
        } else {
            index = (uint8_t)(value_4 + 8u);
        }
        set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X) + rom16(g, DRILL_WAYING_SPAWN_DRILL_DATA + index));
        uint16_t value_3 = obj16(g, OBJ_Y) + rom16(g, DRILL_WAYING_SPAWN_DRILL_DATA_2 + index);
        set_near16(g, g->x + OBJ_Y, value_3);
        play_sound_centred(g, 0x13u);
        value = high_byte(value_3);
        value_2 = (uint8_t)g->a;
        index_2 = (uint8_t)index;
    }
    g->a = (value << 8) | value_2;
    g->y = (uint8_t)index_2;
}

ROUTINE(drill_waying_spawn_bomb) {
    find_enemy_shot_slot(g);
    if (!g->z) {
        return;
    }
    set_near8(g, g->x, near8(g, g->x) + 1u);
    set_near8(g, g->x + OBJ_TYPE, 7u);
    set_near8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
    set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
    set_near8(g, g->x + OBJ_ATTR, obj8(g, OBJ_GROUP));
    set_near8(g, g->x + OBJ_PARAM, 2u);
    uint16_t index = 0u;
    if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
        index = 0u;
    } else {
        index = 4u;
    }
    set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X) + rom16(g, DRILL_WAYING_SPAWN_BOMB_DATA + index));
    uint16_t value_2 = near16(g, g->x + OBJ_X) - ram16(g, WRAM_PLAYER_X);
    uint16_t value = 0u;
    if ((value_2 & 0x8000u) != 0u) {
        if (value_2 >= 0xFFB0u) {
            value = value_2;
        } else {
            value = 0xFFB0u;
        }
    } else if (value_2 < 0x0040u) {
        value = value_2;
    } else {
        value = 0x0040u;
    }
    set_near16(g, g->x + OBJ_X_SPEED, (value ^ 0xFFFFu) << 3);
    uint16_t value_3 = obj16(g, OBJ_Y) + rom16(g, DRILL_WAYING_SPAWN_BOMB_DATA_2 + index);
    set_near16(g, g->x + OBJ_Y, value_3);
    play_sound_centred(g, 0x42u);
    g->a = (high_byte(value_3) << 8) | (uint8_t)g->a;
}

ROUTINE(drill_waying_spawn_smoke) {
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
            index = 4u;
        }
        set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X) + rom16(g, DRILL_WAYING_SPAWN_BOMB_DATA + index));
        set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y) + rom16(g, DRILL_WAYING_SPAWN_BOMB_DATA_2 + index));
        uint16_t own_page = g->dp;
        g->dp = g->x;
        g->a = (high_byte(g->x) << 8) | 0u;
        set_anim(g);
        g->dp = own_page;
    }
}
