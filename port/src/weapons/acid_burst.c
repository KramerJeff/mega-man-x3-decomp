#include "weapons/common.h"

ROUTINE(update_acid_burst) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0x00u: acid_burst_start(g); break;
    case 0x02u: acid_burst_run(g); break;
    case 0x04u: acid_burst_hit(g); break;
    case 0x06u: acid_burst_hit(g); break;
    case 0x08u: acid_burst_hit(g); break;
    case 0x0Au: acid_burst_remove(g); break;
    default: break;
    }
}

ROUTINE(acid_burst_start) {
    set_obj8(g, OBJ_STATE, 2u);
    claim_shot_buffer(g);
    set_obj8(g, 0x3Cu, (uint8_t)g->a);
    if (!g->z) {
        set_obj8(g, OBJ_TILE_BASE, 2u);
    } else {
        set_obj8(g, OBJ_TILE_BASE, 0u);
    }
    set_obj8(g, OBJ_GROUP, 0xFFu);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    set_obj8(g, OBJ_LAYER, 0u);
    set_obj8(g, 0x37u, 0u);
    set_obj8(g, 0x3Eu, 0u);
    set_obj8(g, OBJ_ATTR, (ram8(g, WRAM_PLAYER_ATTR) & 0x70u) | 6u);
    place_shot_at_x_muzzle(g);
    g->a = obj16(g, OBJ_Y);
    check_in_flood_water(g);
    if (g->c) {
        set_obj8(g, OBJ_SUB_STATE, 4u);
        add_obj8(g, OBJ_INVULNERABLE, 1);
        set_obj8(g, 0x38u, 0x14u);
        set_obj8(g, 0x39u, 0x3Cu);
        acid_burst_run(g);
        return;
    }
    uint8_t index = 0u;
    uint16_t value = 0u;
    if ((ram8(g, WRAM_PLAYER_PAD_HELD + 1u) & 0x0Fu) != 0u) {
        if ((ram8(g, WRAM_PLAYER_PAD_HELD + 1u) & 8u) == 0u) {
            if ((ram8(g, WRAM_PLAYER_PAD_HELD + 1u) & 4u) == 0u) {
                index = 0u;
            } else {
                index = 8u;
            }
        } else {
            index = 4u;
        }
        if ((obj16(g, OBJ_GROUP) & 0x4000u) != 0u) {
            value = rom16(g, ACID_BURST_THROW_DATA_3 + index);
        } else {
            value = 0u - rom16(g, ACID_BURST_THROW_DATA_3 + index);
        }
        set_obj16(g, OBJ_X_SPEED, value);
        set_obj16(g, OBJ_Y_SPEED, rom16(g, ACID_BURST_THROW_DATA_4 + index));
        set_obj16(g, OBJ_Y_ACCEL, 0x0020u);
        set_obj16(g, OBJ_HITBOX, (uint16_t)ACID_BURST_THROW_DATA_2);
        set_obj16(g, OBJ_TILE_SET, (uint16_t)ACID_BURST_THROW_DATA);
        set_obj8(g, OBJ_SPRITE_SET, 5u);
        g->a = (high_byte((uint16_t)ACID_BURST_THROW_DATA) << 8) | 2u;
        set_anim(g);
        load_frame_tiles(g);
        draw_on_screen(g);
        if (obj8(g, OBJ_VISIBLE) == 0u) {
            set_obj8(g, OBJ_STATE, 0x0Au);
        }
        return;
    }
    index = 0u;
    if ((obj16(g, OBJ_GROUP) & 0x4000u) != 0u) {
        value = rom16(g, ACID_BURST_THROW_DATA_3 + index);
    } else {
        value = 0u - rom16(g, ACID_BURST_THROW_DATA_3 + index);
    }
    set_obj16(g, OBJ_X_SPEED, value);
    set_obj16(g, OBJ_Y_SPEED, rom16(g, ACID_BURST_THROW_DATA_4 + index));
    set_obj16(g, OBJ_Y_ACCEL, 0x0020u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)ACID_BURST_THROW_DATA_2);
    set_obj16(g, OBJ_TILE_SET, (uint16_t)ACID_BURST_THROW_DATA);
    set_obj8(g, OBJ_SPRITE_SET, 5u);
    g->a = (high_byte((uint16_t)ACID_BURST_THROW_DATA) << 8) | 2u;
    set_anim(g);
    load_frame_tiles(g);
    draw_on_screen(g);
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        set_obj8(g, OBJ_STATE, 0x0Au);
    }
}

ROUTINE(acid_burst_throw) {
    uint16_t value = 0u;
    if ((obj16(g, OBJ_GROUP) & 0x4000u) != 0u) {
        value = rom16(g, ACID_BURST_THROW_DATA_3 + 0x000Cu);
    } else {
        value = 0u - rom16(g, ACID_BURST_THROW_DATA_3 + 0x000Cu);
    }
    set_obj16(g, OBJ_X_SPEED, value);
    set_obj16(g, OBJ_Y_SPEED, rom16(g, ACID_BURST_THROW_DATA_4 + 0x000Cu));
    set_obj16(g, OBJ_Y_ACCEL, 0x0020u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)ACID_BURST_THROW_DATA_2);
    set_obj16(g, OBJ_TILE_SET, (uint16_t)ACID_BURST_THROW_DATA);
    set_obj8(g, OBJ_SPRITE_SET, 5u);
    g->a = (high_byte((uint16_t)ACID_BURST_THROW_DATA) << 8) | 2u;
    set_anim(g);
    load_frame_tiles(g);
    draw_on_screen(g);
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        set_obj8(g, OBJ_STATE, 0x0Au);
    }
}

ROUTINE(acid_burst_run) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: acid_burst_fly(g); break;
    case 2u: acid_burst_splash(g); break;
    case 4u: acid_burst_bubble_out(g); break;
    default: break;
    }
}

ROUTINE(acid_burst_fly) {
    move_brake_both(g);
    if (((uint8_t)(0xFAu - obj8(g, OBJ_Y_SPEED + 1u)) & 0x80u) == 0u) {
        set_obj8(g, OBJ_Y_SPEED + 1u, 0xFAu);
    }
    set_obj8(g, OBJ_PROBE_Y, 0u);
    probe_terrain_long(g);
    uint8_t index = 0u;
    uint8_t index_2 = 0u;
    uint16_t second = 0u;
    uint8_t value = 0u;
    if ((uint8_t)g->a != 0x0Eu) {
        collide_terrain(g);
        if (obj8(g, OBJ_TERRAIN_TOUCH) != 0u) {
            if ((obj8(g, OBJ_TERRAIN_TOUCH) & 1u) == 0u && ((obj8(g, OBJ_TERRAIN_TOUCH) >> 1) & 1u) == 0u) {
                if (((obj8(g, OBJ_TERRAIN_TOUCH) >> 2) & 1u) != 0u) {
                    value = 7u;
                    index = 2u;
                } else {
                    value = 0x0Au;
                    index = 1u;
                }
            } else {
                set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) ^ 0x40u);
                value = 0x0Bu;
                index = 0u;
            }
            set_obj8(g, 0x3Au, index);
            set_obj8(g, 0x3Bu, 0u);
            start_anim(g, value);
            second = g->y;
            set_obj8(g, OBJ_INVULNERABLE, 1u);
            set_obj8(g, 0x37u, 1u);
            play_sound_centred(g, 0x42u);
            add_obj8(g, OBJ_SUB_STATE, 1);
            add_obj8(g, OBJ_SUB_STATE, 1);
            index_2 = second;
        } else {
            step_anim(g);
            load_frame_tiles(g);
            index_2 = (uint8_t)g->y;
        }
        draw_on_screen(g);
        if (obj8(g, OBJ_VISIBLE) == 0u) {
            set_obj8(g, OBJ_STATE, 0x0Au);
        }
        g->y = index_2;
        return;
    }
    acid_burst_snap_to_floor(g);
    value = 7u;
    index = 2u;
    set_obj8(g, 0x3Au, index);
    set_obj8(g, 0x3Bu, 0u);
    start_anim(g, value);
    second = g->y;
    set_obj8(g, OBJ_INVULNERABLE, 1u);
    set_obj8(g, 0x37u, 1u);
    play_sound_centred(g, 0x42u);
    add_obj8(g, OBJ_SUB_STATE, 1);
    add_obj8(g, OBJ_SUB_STATE, 1);
    index_2 = second;
    draw_on_screen(g);
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        set_obj8(g, OBJ_STATE, 0x0Au);
    }
    g->y = index_2;
}

ROUTINE(acid_burst_bubble_out) {
    if (obj8(g, 0x39u) == 0u) {
        set_obj8(g, OBJ_STATE, 0x0Au);
        return;
    }
    add_obj8(g, 0x39u, -1);
    acid_burst_spawn_bubbles(g);
}

ROUTINE(acid_burst_hit) {
    if (obj8(g, 0x37u) != 0u) {
        set_obj8(g, OBJ_STATE, 2u);
        acid_burst_run(g);
        return;
    }
    uint8_t index = 0u;
    if (obj8(g, 0x3Eu) != 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, 0x3Eu, 1u);
        set_obj8(g, 0x3Au, 2u);
        set_obj8(g, 0x3Bu, 0u);
        start_anim(g, 6u);
        index = (uint8_t)g->y;
    }
    acid_burst_spawn_fumes(g);
    g->y = index;
    step_anim(g);
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u && obj8(g, OBJ_ANIM_TIMER) == 1u) {
        set_obj8(g, OBJ_STATE, 0x0Au);
    }
    draw_on_screen(g);
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        set_obj8(g, OBJ_STATE, 0x0Au);
    }
}

ROUTINE(acid_burst_splash) {
    uint8_t index_2 = 0u;
    if ((obj8(g, 0x37u) & 0x80u) != 0u) {
        index_2 = (uint8_t)g->y;
    } else if (obj8(g, OBJ_FRAME_FLAGS) == 0u) {
        index_2 = (uint8_t)g->y;
    } else if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u) {
        index_2 = (uint8_t)g->y;
    } else {
        uint8_t index = 0u;
        if (obj8(g, OBJ_PARAM) != 0u) {
            index = (uint8_t)g->y;
        } else {
            acid_burst_spawn_drops(g);
            index = (uint8_t)g->y;
        }
        set_obj8(g, 0x37u, 0xFFu);
        index_2 = index;
    }
    acid_burst_spawn_fumes(g);
    g->y = index_2;
    step_anim(g);
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u && obj8(g, OBJ_ANIM_TIMER) == 1u) {
        set_obj8(g, OBJ_STATE, 0x0Au);
    }
    draw_on_screen(g);
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        set_obj8(g, OBJ_STATE, 0x0Au);
    }
}

ROUTINE(acid_burst_remove) {
    set_ram8(g, WRAM_SHOT_BUFFERS_USED, ram8(g, WRAM_SHOT_BUFFERS_USED) & (obj8(g, 0x3Cu) ^ 0xFFu));
    acid_drop_remove(g);
}

ROUTINE(acid_drop_remove) {
    add_ram8(g, WRAM_PLAYER_SHOT_COUNT, -1);
    remove_enemy(g);
}

ROUTINE(acid_burst_spawn_drops) {
    set_obj8(g, 0x3Du, 4u);
    uint16_t value = obj16(g, 0x3Au);
    set_obj16(g, 0x3Au, value << 3);
    uint16_t index = g->y;
    uint16_t index_2 = 0u;
    for (;;) {
        find_shot_slot(g);
        if (!g->z) {
            index_2 = index;
            break;
        }
        add_ram8(g, WRAM_PLAYER_SHOT_COUNT, 1);
        set_near8(g, g->x, 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x18u);
        set_near8(g, g->x + OBJ_INVULNERABLE, 0x0Au);
        set_near8(g, g->x + 0x39u, 0x0Au);
        set_near8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR));
        set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X) + rom16(g, ACID_BURST_SPAWN_DROPS_DATA + obj16(g, 0x3Au)));
        set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y) + rom16(g, ACID_BURST_SPAWN_DROPS_DATA_2 + obj16(g, 0x3Au)));
        set_near16(g, g->x + OBJ_X_SPEED, rom16(g, ACID_BURST_SPAWN_DROPS_X_SPEED + obj16(g, 0x3Au)));
        set_near16(g, g->x + OBJ_Y_SPEED, rom16(g, ACID_BURST_SPAWN_DROPS_Y_SPEED + obj16(g, 0x3Au)));
        add_obj16(g, 0x3Au, 1);
        add_obj16(g, 0x3Au, 1);
        add_obj8(g, 0x3Du, -1);
        if (obj8(g, 0x3Du) != 0u) {
            index = g->x;
            continue;
        }
        index_2 = g->x;
        break;
    }
    set_obj16(g, 0x3Au, value);
    g->y = index_2;
}

ROUTINE(acid_burst_snap_to_floor) {
    set_ram16(g, 0u, rom8(g, ACID_BURST_SNAP_TO_FLOOR_DATA));
    set_obj16(g, OBJ_Y, ((obj16(g, OBJ_Y) + ram16(g, 0u)) & 0xFFF0u) - ram16(g, 0u));
    g->a = obj16(g, OBJ_Y);
}

ROUTINE(acid_burst_spawn_bubbles) {
    uint16_t index_2 = 0u;
    if (obj8(g, 0x38u) == 0u) {
        index_2 = g->y;
    } else {
        add_obj8(g, 0x38u, -1);
        if ((obj8(g, 0x38u) & 3u) != 0u) {
            index_2 = g->y;
        } else {
            uint16_t index = 3u;
            for (;;) {
                find_effect_slot(g);
                uint16_t slot = g->x;
                if (!g->z) {
                    index_2 = index;
                    break;
                }
                set_near8(g, slot, near8(g, slot) + 1u);
                set_near8(g, slot + OBJ_TYPE, 0x0Cu);
                set_near8(g, slot + OBJ_PARAM, 0x22u);
                set_near8(g, slot + OBJ_ATTR, obj8(g, OBJ_ATTR) & 0x0Eu);
                random(g);
                set_near16(g, slot + OBJ_X, (((uint8_t)g->a & 0x0Fu) + obj16(g, OBJ_X)) - 8u);
                random(g);
                set_near16(g, slot + OBJ_Y, ((uint8_t)g->a & 7u) + obj16(g, OBJ_Y));
                index = index - 1u;
                if (index == 0u) {
                    index_2 = index;
                    break;
                }
            }
        }
    }
    g->y = (uint8_t)index_2;
}
