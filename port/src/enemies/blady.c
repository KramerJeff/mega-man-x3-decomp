#include "helpers.h"

ROUTINE(update_blady) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: blady_start(g); break;
    case 2u: blady_run(g); break;
    case 4u: blady_remove(g); break;
    case 6u: blady_caught(g); break;
    case 8u: blady_resume(g); break;
    case 0x0Au: blady_stunned(g); break;
    default: break;
    }
}

ROUTINE(blady_start) {
    init_object(g);
    set_obj8(g, OBJ_LAYER, 6u);
    set_obj8(g, OBJ_HEALTH, 0x10u);
    set_obj8(g, OBJ_DAMAGE, 2u);
    set_obj8(g, OBJ_Y_ACCEL, 0u);
    set_obj8(g, OBJ_X_ACCEL, 0u);
    set_obj8(g, 0x35u, 0u);
    set_obj8(g, 0x37u, 0u);
    set_obj8(g, 0x36u, 0u);
    set_obj8(g, 0x3Au, 0u);
    object_face_player(g);
    set_obj8(g, OBJ_GROUP, obj8(g, OBJ_ATTR));
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    start_anim(g, 1u);
    set_obj16(g, 0x38u, 0x01E0u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)BLADY_START_DATA);
    set_obj16(g, OBJ_X_SPEED, 0xFF00u);
    set_obj16(g, 0x3Cu, 0xFF00u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    if ((obj8(g, OBJ_ATTR) & 0x40u) != 0u) {
        set_obj8(g, OBJ_X_SPEED + 1u, 1u);
        set_obj8(g, 0x3Du, 1u);
    }
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
}

ROUTINE(blady_caught) {
    if ((obj8(g, 0x33u) & 0x80u) == 0u) {
        add_obj8(g, OBJ_INVULNERABLE, -1);
        if (obj8(g, OBJ_INVULNERABLE) != 0u) {
            blady_run(g);
            return;
        }
    }
    run_gravity_well_catch(g);
}

ROUTINE(blady_resume) {
    set_obj8(g, OBJ_STATE, 2u);
    blady_run(g);
}

ROUTINE(blady_stunned) {
    run_enemy_stun(g);
}

ROUTINE(blady_run) {
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | obj8(g, OBJ_GROUP));
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: blady_roll(g); break;
    case 2u: blady_open_blades(g); break;
    default: break;
    }
    step_anim(g);
    take_shot_hits(g);
    if (!g->z) {
        if (g->n) {
            add_obj8(g, 0x37u, 1);
            set_obj8(g, OBJ_STATE, 4u);
            set_obj8(g, OBJ_SUB_STATE, 0u);
            return;
        }
        set_obj8(g, 0x36u, ram8(g, WRAM_HIT_SHOT_TYPE) | 0x80u);
        set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xF1u);
    }
    hurt_player_on_touch(g);
    draw_on_screen(g);
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        set_obj8(g, OBJ_STATE, 4u);
        add_obj8(g, OBJ_SUB_STATE, 1);
        set_obj8(g, 0x37u, 0u);
    }
}

ROUTINE(blady_roll) {
    uint16_t second = g->y;
    blady_approach_target_speed(g);
    move_brake_both(g);
    blady_count_down(g);
    uint8_t index = 0u;
    if (g->z) {
        index = second;
    } else {
        collide_terrain(g);
        if ((obj8(g, OBJ_TERRAIN_TOUCH) & 3u) == 0u) {
            if ((obj8(g, OBJ_TERRAIN_TOUCH) & 4u) != 0u) {
                set_obj8(g, OBJ_Y_ACCEL, 0u);
                set_obj8(g, OBJ_Y_SPEED, 0u);
                set_obj8(g, OBJ_Y_SPEED + 1u, 0u);
                set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0u);
            } else {
                set_obj8(g, OBJ_FLOOR_SNAP_OFF, 1u);
                set_obj8(g, OBJ_Y_ACCEL, 0x40u);
            }
            uint8_t index_2 = 0u;
            if ((obj8(g, 0x35u) & 0x80u) != 0u) {
                index_2 = (uint8_t)g->y;
            } else {
                if ((obj8(g, 0x35u) & 1u) == 0u) {
                    if ((obj8(g, 0x36u) & 0x80u) == 0u) {
                        index_2 = (uint8_t)g->y;
                    } else if ((obj8(g, 0x36u) & 0x7Fu) != 0u) {
                        index_2 = (uint8_t)g->y;
                    } else {
                        set_obj8(g, 0x35u, 1u);
                        if (obj8(g, OBJ_FLOOR_SNAP_OFF) != 0u) {
                            index_2 = (uint8_t)g->y;
                        } else {
                            set_obj8(g, OBJ_SUB_STATE, 2u);
                            play_sound_centred(g, 0x44u);
                            start_anim(g, 2u);
                            index_2 = (uint8_t)g->y;
                        }
                    }
                    g->y = index_2;
                    return;
                }
                set_obj8(g, 0x35u, 1u);
                if (obj8(g, OBJ_FLOOR_SNAP_OFF) != 0u) {
                    index_2 = (uint8_t)g->y;
                } else {
                    set_obj8(g, OBJ_SUB_STATE, 2u);
                    play_sound_centred(g, 0x44u);
                    start_anim(g, 2u);
                    index_2 = (uint8_t)g->y;
                }
            }
            g->y = index_2;
            return;
        }
        index = (uint8_t)g->y;
    }
    set_obj8(g, OBJ_STATE, 4u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, 0x37u, 0u);
    g->y = index;
}

ROUTINE(blady_open_blades) {
    uint8_t index_2 = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u) {
        set_obj8(g, 0x35u, obj8(g, 0x35u) | 0x80u);
        blady_spawn_dust(g);
        set_obj8(g, OBJ_SUB_STATE, 0u);
        set_obj8(g, 0x36u, 0u);
        start_anim(g, 4u);
        uint8_t index = 0u;
        if ((obj8(g, OBJ_GROUP) & 0x40u) == 0u) {
            index = 2u;
        } else {
            index = 6u;
        }
        set_obj16(g, 0x3Cu, rom16(g, BLADY_OPEN_BLADES_UNUSED_ENTRY_DATA_2 + index));
        set_obj16(g, OBJ_X_SPEED, 0u);
        set_obj16(g, OBJ_HITBOX, (uint16_t)BLADY_OPEN_BLADES_UNUSED_ENTRY_DATA);
        index_2 = (uint8_t)g->y;
    } else if ((obj8(g, OBJ_FRAME_FLAGS) & 0x20u) == 0u) {
        index_2 = (uint8_t)g->y;
    } else {
        add_obj16(g, OBJ_Y, -1);
        index_2 = (uint8_t)g->y;
    }
    g->y = index_2;
}

ROUTINE(blady_open_blades_unused_entry) {
    set_obj8(g, 0x35u, obj8(g, 0x35u) | 0x80u);
    blady_spawn_dust(g);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, 0x36u, 0u);
    start_anim(g, 4u);
    uint8_t index = 0u;
    if ((obj8(g, OBJ_GROUP) & 0x40u) == 0u) {
        index = 2u;
    } else {
        index = 6u;
    }
    set_obj16(g, 0x3Cu, rom16(g, BLADY_OPEN_BLADES_UNUSED_ENTRY_DATA_2 + index));
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)BLADY_OPEN_BLADES_UNUSED_ENTRY_DATA);
}

ROUTINE(blady_remove) {
    if (obj8(g, OBJ_SUB_STATE) != 0u) {
        remove_and_respawn(g);
        return;
    }
    add_obj8(g, OBJ_SUB_STATE, 1);
    spawn_explosion(g);
    blady_spawn_scraps(g);
    if (obj8(g, 0x37u) != 0u) {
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
    }
}

ROUTINE(blady_count_down) {
    bool flag = false;
    if (obj16(g, 0x38u) == 0u) {
        flag = obj16(g, 0x38u) == 0u;
    } else {
        add_obj16(g, 0x38u, -1);
        flag = obj16(g, 0x38u) == 0u;
    }
    g->z = flag;
}

ROUTINE(blady_spawn_scraps) {
    set_ram8(g, 0u, 2u);
    set_ram8(g, 1u, 0x2Bu);
    if (obj8(g, 0x35u) != 0u) {
        set_a8(g, 6u);
        spawn_debris_piece(g);
        set_a8(g, 9u);
        spawn_debris_piece(g);
    }
    set_a8(g, 8u);
    spawn_debris_piece(g);
    set_a8(g, 7u);
    spawn_debris_piece(g);
    set_ram8(g, 1u, 0x6Bu);
    set_a8(g, 8u);
    spawn_debris_piece(g);
    set_a8(g, 8u);
    spawn_debris_piece(g);
}

ROUTINE(blady_approach_target_speed) {
    if (obj16(g, OBJ_X_SPEED) == obj16(g, 0x3Cu)) {
        set_obj8(g, OBJ_X_ACCEL, 0u);
        return;
    }
    uint16_t value = 0u;
    if ((obj16(g, 0x3Cu) & 0x8000u) != 0u) {
        value = 0xFFE0u;
    } else {
        value = 0x0020u;
    }
    set_obj16(g, OBJ_X_SPEED, value + obj16(g, OBJ_X_SPEED));
}

ROUTINE(blady_spawn_dust) {
    find_effect_slot(g);
    uint8_t value = 0u;
    uint8_t value_2 = 0u;
    if (!g->z) {
        value = high_byte(g->a);
        value_2 = (uint8_t)g->a;
    } else {
        set_near16(g, g->x + OBJ_X_SPEED, g->dp);
        set_near8(g, g->x, 1u);
        set_near8(g, g->x + OBJ_TYPE, 1u);
        set_near8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR));
        set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
        set_near8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
        set_near8(g, g->x + OBJ_STATE, 0u);
        value = high_byte(g->dp);
        value_2 = near8(g, g->x + OBJ_TILE_BASE);
    }
    g->a = (value << 8) | value_2;
}
