#include "helpers.h"

ROUTINE(update_cross_shot) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: cross_shot_start(g); break;
    case 2u: cross_shot_run(g); break;
    case 4u:
    case 8u: cross_shot_hit(g); break;
    case 6u: cross_shot_pierce(g); break;
    case 0x0Au: cross_shot_remove(g); break;
    default: break;
    }
}

ROUTINE(cross_shot_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    add_ram8(g, WRAM_PLAYER_BIG_SHOT_COUNT, 1);
    set_obj8(g, OBJ_GROUP, 0xFFu);
    set_obj8(g, OBJ_LAYER, 0u);
    set_obj8(g, 0x37u, 0u);
    set_obj8(g, 0x3Cu, 0x14u);
    set_obj8(g, 0x38u, obj8(g, OBJ_TYPE) - 0x1Fu);
    set_obj8(g, OBJ_SUB_STATE, obj8(g, 0x38u) << 1);
    set_obj8(g, OBJ_TILE_BASE, rom8(g, CROSS_SHOT_START_DATA_7 + obj8(g, 0x38u)));
    set_obj8(g, OBJ_SPRITE_SET, rom8(g, CROSS_SHOT_START_DATA_8 + (uint8_t)(obj8(g, 0x38u) << 2)));
    set_obj8(g, OBJ_TILE_SET, rom8(g, CROSS_SHOT_START_DATA_10 + (uint8_t)(obj8(g, 0x38u) << 2)));
    set_obj8(g, OBJ_TILE_SET + 1u, rom8(g, CROSS_SHOT_START_DATA_10 + 1u + (uint8_t)(obj8(g, 0x38u) << 2)));
    start_anim(g, rom8(g, CROSS_SHOT_START_DATA_9 + (uint8_t)(obj8(g, 0x38u) << 2)));
    uint8_t index = 0u;
    if ((int8_t)(obj8(g, OBJ_PARAM) - 2u) >= 0) {
        index = (uint8_t)g->y;
    } else {
        load_frame_tiles(g);
        index = (uint8_t)g->y;
    }
    uint8_t value = obj8(g, OBJ_PARAM) << 3;
    set_a8(g, rom8(g, CROSS_SHOT_START_DATA_2 + value));
    negate_if_mirrored(g);
    set_obj8(g, OBJ_Y_ACCEL, (uint8_t)g->a);
    set_a8(g, rom8(g, CROSS_SHOT_START_DATA_3 + value));
    negate_if_mirrored(g);
    set_obj8(g, OBJ_X_ACCEL, (uint8_t)g->a);
    set_obj8(g, 0x3Bu, rom8(g, CROSS_SHOT_START_DATA_6 + value));
    set_obj8(g, OBJ_ATTR, (obj8(g, OBJ_ATTR) & 0x70u) | obj8(g, 0x3Bu));
    g->a = rom16(g, CROSS_SHOT_START_DATA_4 + value);
    negate_if_mirrored(g);
    set_obj16(g, OBJ_X_SPEED, g->a);
    set_obj16(g, OBJ_Y_SPEED, rom16(g, CROSS_SHOT_START_DATA_5 + value));
    set_obj16(g, OBJ_HITBOX, (obj8(g, 0x38u) << 2) + (uint16_t)CROSS_SHOT_START_DATA);
    uint8_t index_2 = 0u;
    if (obj8(g, OBJ_PARAM) == 0u) {
        index_2 = index;
    } else {
        set_obj16(g, 0x3Du, 0u);
        set_obj16(g, 0x3Eu, 0u);
        set_obj16(g, 0x39u, ((uint16_t)(((uint8_t)(obj8(g, OBJ_PARAM) - 1u) << 8) | 0u) >> 1) + 0xB800u);
        clear_shot_positions(g);
        cross_shot_spawn_side_trail(g);
        index_2 = (uint8_t)g->y;
    }
    g->y = index_2;
}

ROUTINE(cross_shot_pierce) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    set_a8(g, 2u);
    cross_shot_run(g);
}

ROUTINE(cross_shot_run) {
    uint8_t index = 0u;
    uint16_t value = 0u;
    if ((obj16(g, OBJ_GROUP) & 0x4000u) != 0u) {
        if (((uint16_t)(0x0800u - obj16(g, OBJ_X_SPEED)) & 0x8000u) == 0u) {
            move_brake_both_signed(g);
            step_anim(g);
            if ((int8_t)(obj8(g, OBJ_PARAM) - 2u) >= 0) {
                index = (uint8_t)g->y;
            } else {
                load_frame_tiles(g);
                index = (uint8_t)g->y;
            }
            draw_on_screen(g);
            g->y = index;
            switch (obj8(g, OBJ_SUB_STATE)) {
            case 0u: cross_shot_drop_trail(g); break;
            case 2u: cross_shot_record_trail(g); break;
            default: break;
            }
            if (obj8(g, OBJ_VISIBLE) == 0u) {
                set_obj8(g, OBJ_STATE, 0x0Au);
                set_obj8(g, OBJ_SUB_STATE, 0u);
                set_obj8(g, OBJ_INVULNERABLE, 0x0Au);
            }
            return;
        }
        value = 0x0800u;
    } else {
        if (((uint16_t)(0xF800u - obj16(g, OBJ_X_SPEED)) & 0x8000u) != 0u) {
            move_brake_both_signed(g);
            step_anim(g);
            if ((int8_t)(obj8(g, OBJ_PARAM) - 2u) >= 0) {
                index = (uint8_t)g->y;
            } else {
                load_frame_tiles(g);
                index = (uint8_t)g->y;
            }
            draw_on_screen(g);
            g->y = index;
            switch (obj8(g, OBJ_SUB_STATE)) {
            case 0u: cross_shot_drop_trail(g); break;
            case 2u: cross_shot_record_trail(g); break;
            default: break;
            }
            if (obj8(g, OBJ_VISIBLE) == 0u) {
                set_obj8(g, OBJ_STATE, 0x0Au);
                set_obj8(g, OBJ_SUB_STATE, 0u);
                set_obj8(g, OBJ_INVULNERABLE, 0x0Au);
            }
            return;
        }
        value = 0xF800u;
    }
    set_obj16(g, OBJ_X_SPEED, value);
    move_brake_both_signed(g);
    step_anim(g);
    if ((int8_t)(obj8(g, OBJ_PARAM) - 2u) >= 0) {
        index = (uint8_t)g->y;
    } else {
        load_frame_tiles(g);
        index = (uint8_t)g->y;
    }
    draw_on_screen(g);
    g->y = index;
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: cross_shot_drop_trail(g); break;
    case 2u: cross_shot_record_trail(g); break;
    default: break;
    }
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        set_obj8(g, OBJ_STATE, 0x0Au);
        set_obj8(g, OBJ_SUB_STATE, 0u);
        set_obj8(g, OBJ_INVULNERABLE, 0x0Au);
    }
}

ROUTINE(cross_shot_drop_trail) {
    if ((ram8(g, WRAM_TASK_FRAMES) & 3u) == 0u) {
        cross_shot_spawn_trail(g);
        add_obj8(g, 0x37u, 1);
    }
}

ROUTINE(cross_shot_record_trail) {
    record_shot_position(g);
}

ROUTINE(cross_shot_hit) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: cross_shot_hit_begin(g); break;
    case 2u: cross_shot_hit_burst(g); break;
    default: break;
    }
}

ROUTINE(cross_shot_hit_begin) {
    set_obj16(g, OBJ_X, obj16(g, 0x33u));
    set_obj16(g, OBJ_Y, obj16(g, 0x35u));
    add_obj8(g, OBJ_INVULNERABLE, 1);
    set_obj8(g, OBJ_SUB_STATE, 2u);
    draw_on_screen(g);
    cross_shot_set_hit_look(g);
    uint8_t index = 0u;
    if (obj8(g, OBJ_PARAM) == 0u) {
        index = (uint8_t)g->y;
    } else {
        end_shot_positions(g);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(cross_shot_hit_burst) {
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u) {
        set_obj8(g, OBJ_STATE, 0x0Au);
        set_obj8(g, OBJ_SUB_STATE, 0u);
    }
    draw_on_screen(g);
    step_anim(g);
    load_frame_tiles(g);
    uint8_t index = 0u;
    if (obj8(g, OBJ_PARAM) == 0u) {
        index = (uint8_t)g->y;
    } else {
        end_shot_positions(g);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(cross_shot_remove) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: cross_shot_remove_begin(g); break;
    case 2u: cross_shot_remove_wait(g); break;
    default: break;
    }
}

ROUTINE(cross_shot_remove_begin) {
    set_obj8(g, 0x37u, 0x0Au);
    add_obj8(g, OBJ_SUB_STATE, 1);
    add_obj8(g, OBJ_SUB_STATE, 1);
}

ROUTINE(cross_shot_remove_wait) {
    uint8_t index = 0u;
    if (obj8(g, OBJ_PARAM) == 0u) {
        index = (uint8_t)g->y;
    } else {
        end_shot_positions(g);
        index = (uint8_t)g->y;
    }
    add_obj8(g, 0x37u, -1);
    if (obj8(g, 0x37u) == 0u) {
        add_ram8(g, WRAM_PLAYER_BIG_SHOT_COUNT, -1);
        remove_enemy(g);
    }
    g->y = index;
}

ROUTINE(cross_shot_spawn_trail) {
    if ((int8_t)(ram8(g, WRAM_PLAYER_SHOT_TRAIL_COUNT) - 0x10u) < 0) {
        find_effect_slot(g);
        if (g->z) {
            set_near8(g, g->x, near8(g, g->x) + 1u);
            set_near8(g, g->x + OBJ_TYPE, 0x34u);
            set_near8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR));
            set_near8(g, g->x + OBJ_PARAM, obj8(g, 0x37u));
            set_near8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
            set_near8(g, g->x + OBJ_GROUP, 2u);
            set_near16(g, g->x + OBJ_SPAWN_FLAG, g->dp);
            set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X));
            set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y));
        }
    }
}

ROUTINE(cross_shot_spawn_side_trail) {
    uint16_t index = 1u;
    uint16_t index_2 = 0u;
    for (;;) {
        find_effect_slot(g);
        if (!g->z) {
            index_2 = index;
            break;
        }
        set_near8(g, g->x + OBJ_TYPE, 0x0Fu);
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR));
        set_near8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
        set_near8(g, g->x + OBJ_PARAM, index | 0x10u);
        set_near16(g, g->x + OBJ_SPAWN_FLAG, g->dp);
        set_near16(g, g->x + OBJ_X_SPEED, obj16(g, 0x39u));
        index = index - 1u;
        if ((index & 0x8000u) != 0u) {
            index_2 = index;
            break;
        }
    }
    g->y = (uint8_t)index_2;
}

ROUTINE(cross_shot_set_hit_look) {
    set_obj8(g, OBJ_SPRITE_SET, rom8(g, CROSS_SHOT_SET_HIT_LOOK_DATA + (uint8_t)(obj8(g, 0x38u) << 2)));
    set_obj8(g, OBJ_TILE_SET, rom8(g, CROSS_SHOT_SET_HIT_LOOK_DATA_3 + (uint8_t)(obj8(g, 0x38u) << 2)));
    set_obj8(g, OBJ_TILE_SET + 1u, rom8(g, CROSS_SHOT_SET_HIT_LOOK_DATA_4 + (uint8_t)(obj8(g, 0x38u) << 2)));
    start_anim(g, rom8(g, CROSS_SHOT_SET_HIT_LOOK_DATA_2 + (uint8_t)(obj8(g, 0x38u) << 2)));
    load_frame_tiles(g);
}
