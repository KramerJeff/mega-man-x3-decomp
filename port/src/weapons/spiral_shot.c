#include "weapons/common.h"

#define OBJ_WEAVE 0x37u
#define OBJ_WEAVE_TIMER 0x38u
#define OBJ_RECORD 0x39u
#define OBJ_RECORD_PLACE 0x3Du
#define RECORD_BANK 0x10000u
#define RECORD_END 0xFFFFu

static uint32_t record_at(const Game *g, uint8_t place) {
    return RECORD_BANK + obj16(g, OBJ_RECORD) + place;
}

ROUTINE(update_spiral_shot) {
    if (obj8(g, OBJ_PARAM) == 0u) {
        switch (obj8(g, OBJ_STATE)) {
        case 0u: spiral_shot_start(g); break;
        case 2u: spiral_shot_run(g); break;
        case 4u:
        case 8u: spiral_shot_burst(g); break;
        case 6u: spiral_shot_pierce(g); break;
        case 0x0Au: spiral_shot_remove(g); break;
        default: break;
        }
        return;
    }
    switch (obj8(g, OBJ_STATE)) {
    case 0u: spiral_shot_side_start(g); break;
    case 2u: spiral_shot_side_fly(g); break;
    case 4u: spiral_shot_side_burst(g); break;
    case 6u: spiral_shot_side_pierce(g); break;
    case 8u: spiral_shot_hit(g); break;
    case 0x0Au: spiral_shot_side_remove(g); break;
    default: break;
    }
}

ROUTINE(spiral_shot_start) {
    set_a8(g, 0u);
    spend_weapon_energy_long(g);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_GROUP, 0xFFu);
    add_ram8(g, WRAM_PLAYER_BIG_SHOT_COUNT, 1);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    set_obj8(g, 0x38u, 0x10u);
    set_obj8(g, OBJ_LAYER, 0x0Cu);
    set_obj8(g, OBJ_ATTR, (ram8(g, WRAM_PLAYER_ATTR) & 0x70u) | 6u);
    place_shot_at_muzzle_long(g);
    uint16_t value = 0u;
    if ((obj16(g, OBJ_GROUP) & 0x4000u) != 0u) {
        value = 0x0080u;
    } else {
        value = 0xFF80u;
    }
    set_obj16(g, OBJ_X_SPEED, value);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj16(g, OBJ_Y_ACCEL, 0x0800u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)SPIRAL_SHOT_START_DATA_2);
    set_obj16(g, OBJ_TILE_SET, (uint16_t)SPIRAL_SHOT_START_DATA);
    uint16_t index = 3u;
    uint16_t index_2 = 0u;
    for (;;) {
        find_shot_slot(g);
        if (!g->z) {
            index_2 = index;
            break;
        }
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x1Du);
        set_near8(g, g->x + OBJ_PARAM, index);
        set_near8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR));
        set_near8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
        set_near16(g, g->x + OBJ_SPAWN_FLAG, g->dp);
        set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X));
        set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y));
        index = index - 1u;
        if (index == 0u) {
            index_2 = index;
            break;
        }
    }
    set_obj8(g, OBJ_SPRITE_SET, 0x3Au);
    g->y = (uint8_t)index_2;
    draw_on_screen(g);
}

ROUTINE(spiral_shot_pierce) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    spiral_shot_run(g);
}

ROUTINE(spiral_shot_run) {
    if (obj8(g, OBJ_SUB_STATE) != 0u) {
        uint8_t index_2 = 0u;
        if (obj8(g, OBJ_VISIBLE) != 0u && (obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
            uint8_t index = 0u;
            if (obj8(g, OBJ_FRAME_FLAGS) == 0u) {
                index = (uint8_t)g->y;
            } else if (obj8(g, OBJ_STEP) != 0u) {
                index = (uint8_t)g->y;
            } else {
                add_obj8(g, OBJ_STEP, 1);
                spawn_cross_shots(g);
                index = (uint8_t)g->y;
            }
            g->y = index;
            step_anim(g);
            index_2 = (uint8_t)g->y;
        } else {
            set_obj8(g, OBJ_STATE, 0x0Au);
            index_2 = (uint8_t)g->y;
        }
        g->y = index_2;
        draw_on_screen(g);
        return;
    }
    spiral_shot_check_meets_big_shot(g);
    if (g->c) {
        add_obj8(g, OBJ_SUB_STATE, 1);
        set_obj8(g, OBJ_LAYER, 2u);
        set_obj8(g, OBJ_TILE_BASE, 0u);
        add_obj8(g, OBJ_INVULNERABLE, 1);
        set_obj8(g, OBJ_SPRITE_SET, 0x54u);
        set_obj8(g, OBJ_TILE_SET, 0x2Du);
        set_obj8(g, OBJ_TILE_SET + 1u, 0xDDu);
        start_anim(g, 0u);
        load_frame_tiles(g);
        draw_on_screen(g);
        return;
    }
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        set_obj8(g, OBJ_STATE, 0x0Au);
        return;
    }
    if (obj8(g, 0x38u) != 0u) {
        add_obj8(g, 0x38u, -1);
        if (obj8(g, 0x38u) == 0u) {
            set_obj8(g, OBJ_X_ACCEL, 0x40u);
        }
    }
    if ((obj8(g, OBJ_ATTR) & 0x40u) != 0u) {
        move_brake_y_speed_x(g);
        if (((uint16_t)(0x0500u - obj16(g, OBJ_X_SPEED)) & 0x8000u) != 0u) {
            set_obj16(g, OBJ_X_SPEED, 0x0500u);
        }
    } else {
        move_brake_both(g);
        if (((uint16_t)(0xFB00u - obj16(g, OBJ_X_SPEED)) & 0x8000u) == 0u) {
            set_obj16(g, OBJ_X_SPEED, 0xFB00u);
        }
    }
    draw_on_screen(g);
}

ROUTINE(spiral_shot_burst) {
    uint8_t index = 0u;
    if (obj8(g, OBJ_SUB_STATE) != 0u) {
        index = (uint8_t)g->y;
    } else {
        add_obj8(g, OBJ_SUB_STATE, 1);
        set_obj8(g, OBJ_LAYER, 2u);
        start_anim(g, 2u);
        index = (uint8_t)g->y;
    }
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u) {
        set_obj8(g, OBJ_STATE, 0x0Au);
    }
    g->y = index;
    step_anim(g);
    load_frame_tiles(g);
    draw_on_screen(g);
}

ROUTINE(spiral_shot_hit) {
    set_obj8(g, OBJ_STATE, 0x0Au);
    spawn_hit_spark(g);
}

ROUTINE(spiral_shot_remove) {
    add_ram8(g, WRAM_PLAYER_SHOT_COUNT, -1);
    add_ram8(g, WRAM_PLAYER_BIG_SHOT_COUNT, -1);
    remove_enemy(g);
}

ROUTINE(spiral_shot_side_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_GROUP, 0xFFu);
    add_ram8(g, WRAM_PLAYER_SHOT_COUNT, 1);
    add_ram8(g, WRAM_PLAYER_BIG_SHOT_COUNT, 1);
    add_obj8(g, OBJ_INVULNERABLE, 1);
    set_obj8(g, 0x37u, rom8(g, SPIRAL_SHOT_SIDE_START_DATA_4 + obj8(g, OBJ_PARAM)));
    set_obj8(g, 0x38u, 1u);
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xF1u);
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | rom8(g, SPIRAL_SHOT_SIDE_START_DATA_5 + obj8(g, OBJ_PARAM)));
    uint16_t value = 0u;
    if ((rom8(g, SPIRAL_SHOT_SIDE_START_DATA_2 + (uint8_t)((obj8(g, OBJ_PARAM) - 1u) << 1)) & 0x80u) == 0u) {
        value = rom8(g, SPIRAL_SHOT_SIDE_START_DATA_2 + (uint8_t)((obj8(g, OBJ_PARAM) - 1u) << 1));
    } else {
        value = rom8(g, SPIRAL_SHOT_SIDE_START_DATA_2 + (uint8_t)((obj8(g, OBJ_PARAM) - 1u) << 1)) | 0xFF00u;
    }
    set_obj16(g, OBJ_X, value + obj16(g, OBJ_X));
    uint16_t value_2 = 0u;
    if ((rom8(g, SPIRAL_SHOT_SIDE_START_DATA_3 + (uint8_t)((obj8(g, OBJ_PARAM) - 1u) << 1)) & 0x80u) == 0u) {
        value_2 = rom8(g, SPIRAL_SHOT_SIDE_START_DATA_3 + (uint8_t)((obj8(g, OBJ_PARAM) - 1u) << 1));
    } else {
        value_2 = rom8(g, SPIRAL_SHOT_SIDE_START_DATA_3 + (uint8_t)((obj8(g, OBJ_PARAM) - 1u) << 1)) | 0xFF00u;
    }
    set_obj16(g, OBJ_Y, value_2 + obj16(g, OBJ_Y));
    set_obj16(g, OBJ_HITBOX, (uint16_t)SPIRAL_SHOT_SIDE_START_DATA);
    set_obj16(g, OBJ_TILE_SET, (uint16_t)SPIRAL_SHOT_START_DATA);
    set_obj16(g, 0x39u, (((uint8_t)(obj8(g, OBJ_PARAM) - 1u) << 8) | high_byte((uint16_t)(obj8(g, OBJ_PARAM) - 1u))) + 0xB800u);
    spiral_shot_side_clear_record(g);
    spiral_shot_side_spawn_trail(g);
    set_obj8(g, 0x3Du, 0u);
    spiral_shot_side_next_speed(g);
    set_obj8(g, OBJ_SPRITE_SET, 0x3Au);
    start_anim(g, 3u);
    uint8_t index = 0u;
    if (obj8(g, OBJ_PARAM) != 1u) {
        index = (uint8_t)g->y;
    } else {
        load_frame_tiles(g);
        index = (uint8_t)g->y;
    }
    g->y = index;
    draw_on_screen(g);
}

ROUTINE(spiral_shot_side_pierce) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    spiral_shot_side_fly(g);
}

ROUTINE(spiral_shot_side_fly) {
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        set_obj8(g, OBJ_STATE, 0x0Au);
        set_obj8(g, OBJ_SUB_STATE, 0u);
        return;
    }
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: spiral_shot_side_follow_main(g); break;
    case 2u: spiral_shot_side_straight(g); break;
    default: break;
    }
    spiral_shot_side_record(g);
    draw_on_screen(g);
}

ROUTINE(spiral_shot_side_follow_main) {
    spiral_shot_side_check_main(g);
    if (g->z) {
        spiral_shot_side_next_speed(g);
        move_object(g);
        set_obj16(g, OBJ_X, (near16(g, obj16(g, OBJ_SPAWN_FLAG) + OBJ_X) - near16(g, obj16(g, OBJ_SPAWN_FLAG) + OBJ_LAST_X)) + obj16(g, OBJ_X));
        return;
    }
    if (!g->c || obj8(g, OBJ_PARAM) == 1u) {
        set_obj8(g, OBJ_STATE, 0x0Au);
        set_obj8(g, OBJ_SUB_STATE, 0u);
        return;
    }
    set_obj8(g, OBJ_SUB_STATE, 2u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    uint8_t value = obj8(g, OBJ_PARAM) - 2u;
    set_a8(g, 0x20u);
    negate_if_mirrored(g);
    set_obj8(g, OBJ_X_ACCEL, (uint8_t)g->a);
    set_obj8(g, OBJ_Y_ACCEL, rom8(g, SPIRAL_SHOT_SIDE_FOLLOW_MAIN_DATA + value));
    set_obj16(g, OBJ_X, near16(g, obj16(g, OBJ_SPAWN_FLAG) + OBJ_X));
    set_obj16(g, OBJ_Y, near16(g, obj16(g, OBJ_SPAWN_FLAG) + OBJ_Y));
    g->a = 0x0200u;
    negate_if_mirrored(g);
    set_obj16(g, OBJ_X_SPEED, g->a);
    set_obj16(g, OBJ_Y_SPEED, 0u);
}

ROUTINE(spiral_shot_side_clear_record) {
    for (uint32_t block = 0u; block < 0x100u; block += 8u) {
        uint32_t at = RECORD_BANK + obj16(g, OBJ_RECORD) + block;
        set_ram16(g, at + 6u, 0u);
        set_ram16(g, at + 4u, 0u);
        set_ram16(g, at + 2u, 0x7F00u);
        set_ram16(g, at, 0x7F00u);
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(spiral_shot_side_next_speed) {
    add_obj8(g, OBJ_WEAVE_TIMER, -1);
    if (obj8(g, OBJ_WEAVE_TIMER) != 0u) {
        return;
    }
    g->x = obj8(g, OBJ_WEAVE);
    if (rom8(g, SPIRAL_SHOT_SIDE_NEXT_SPEED_DATA + g->x) == 0u) {
        set_obj8(g, OBJ_WEAVE, 0u);
        g->x = 0u;
    }
    set_obj8(g, OBJ_WEAVE_TIMER, rom8(g, SPIRAL_SHOT_SIDE_NEXT_SPEED_DATA + g->x));
    set_obj8(g, OBJ_LAYER, rom8(g, SPIRAL_SHOT_SIDE_NEXT_SPEED_DATA_2 + g->x));
    set_obj16(g, OBJ_X_SPEED, rom16(g, SPIRAL_SHOT_SIDE_NEXT_SPEED_DATA_3 + g->x));
    set_obj16(g, OBJ_Y_SPEED, rom16(g, SPIRAL_SHOT_SIDE_NEXT_SPEED_DATA_4 + g->x));
    set_obj8(g, OBJ_WEAVE, (uint8_t)(obj8(g, OBJ_WEAVE) + 6u));
}

ROUTINE(spiral_shot_side_straight) {
    move_brake_both_signed(g);
}

ROUTINE(spiral_shot_side_burst) {
    if (obj8(g, OBJ_SUB_STATE) == 0u) {
        add_obj8(g, OBJ_SUB_STATE, 1);
        start_anim(g, 5u);
    }
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u) {
        set_obj8(g, OBJ_STATE, 0x0Au);
        set_obj8(g, OBJ_SUB_STATE, 0u);
    }
    step_anim(g);
    spiral_shot_side_record(g);
    draw_on_screen(g);
}

ROUTINE(spiral_shot_side_remove) {
    g->x = obj8(g, OBJ_SUB_STATE);
    if (g->x == 0u) {
        add_obj8(g, OBJ_SUB_STATE, 1);
        set_obj8(g, OBJ_WEAVE_TIMER, 0x1Eu);
        g->y = obj8(g, OBJ_RECORD_PLACE);
        set_ram16(g, record_at(g, (uint8_t)g->y), RECORD_END);
        return;
    }
    set_obj8(g, OBJ_RECORD_PLACE, (uint8_t)(obj8(g, OBJ_RECORD_PLACE) + 8u));
    add_obj8(g, OBJ_WEAVE_TIMER, -1);
    if (obj8(g, OBJ_WEAVE_TIMER) != 0u) {
        return;
    }
    add_ram8(g, WRAM_PLAYER_SHOT_COUNT, -1);
    add_ram8(g, WRAM_PLAYER_BIG_SHOT_COUNT, -1);
    remove_enemy(g);
}

ROUTINE(spiral_shot_side_check_main) {
    if (near8(g, obj16(g, OBJ_SPAWN_FLAG)) != 0u && near8(g, obj16(g, OBJ_SPAWN_FLAG) + OBJ_TYPE) == obj8(g, OBJ_TYPE)) {
        if (near8(g, obj16(g, OBJ_SPAWN_FLAG) + OBJ_STATE) == 4u || near8(g, obj16(g, OBJ_SPAWN_FLAG) + OBJ_STATE) == 8u) {
            g->c = true;
            g->z = false;
            return;
        }
        if (near8(g, obj16(g, OBJ_SPAWN_FLAG) + OBJ_SUB_STATE) == 0u) {
            g->c = false;
            g->z = true;
            return;
        }
    }
    g->c = false;
    g->z = false;
}

ROUTINE(spiral_shot_check_meets_big_shot) {
    uint16_t second = g->y;
    uint16_t index = 0x10D8u;
    uint16_t value = 0u;
    uint16_t value_2 = 0u;
    for (;;) {
        if (near8(g, index) == 0u || near8(g, index + OBJ_TYPE) != 3u) {
            if (((uint16_t)(index + 0xED28u) & 0x8000u) == 0u) {
                value_2 = index + 0x0040u;
                break;
            }
            index = index + 0x0040u;
            continue;
        }
        if (near8(g, index + OBJ_STATE) != 2u && near8(g, index + OBJ_STATE) != 6u) {
            value_2 = near8(g, index + OBJ_STATE);
            break;
        }
        if (near8(g, index + OBJ_SUB_STATE) != 2u) {
            value_2 = near8(g, index + OBJ_SUB_STATE);
            break;
        }
        g->a = near8(g, index + OBJ_SUB_STATE);
        g->x = index;
        check_overlap(g);
        if (!g->c) {
            value_2 = g->a;
            break;
        }
        set_obj16(g, OBJ_X, near16(g, index + OBJ_X));
        set_obj16(g, OBJ_Y, near16(g, index + OBJ_Y));
        if ((near16(g, index + OBJ_GROUP) & 0x4000u) == 0u) {
            set_near16(g, index + OBJ_X, ram16(g, WRAM_CAMERA_X) + 0x0180u);
            value = near16(g, index + OBJ_X);
        } else {
            set_near16(g, index + OBJ_X, ram16(g, WRAM_CAMERA_X) - 0x0080u);
            value = near16(g, index + OBJ_X);
        }
        g->a = value;
        g->y = (uint8_t)second;
        g->c = true;
        return;
    }
    g->a = value_2;
    g->y = (uint8_t)second;
    g->c = false;
}

ROUTINE(spawn_cross_shots) {
    uint16_t index = 4u;
    uint16_t index_2 = 0u;
    for (;;) {
        find_shot_slot(g);
        if (!g->z) {
            index_2 = index;
            break;
        }
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, rom8(g, SPAWN_CROSS_SHOTS_TYPE + index));
        set_near8(g, g->x + OBJ_PARAM, index);
        set_near8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR));
        set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X));
        set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y));
        index = index - 1u;
        if ((index & 0x8000u) != 0u) {
            index_2 = index;
            break;
        }
    }
    g->y = (uint8_t)index_2;
}

ROUTINE(spiral_shot_side_record) {
    g->db = 0x7Fu;
    uint8_t value_2 = obj8(g, 0x3Du);
    set_mem16(g, 0x7F0000u + (uint32_t)obj16(g, 0x39u) + value_2, obj16(g, OBJ_X));
    uint8_t value = value_2 + 2u;
    set_mem16(g, 0x7F0000u + (uint32_t)obj16(g, 0x39u) + value, obj16(g, OBJ_Y));
    set_mem8(g, 0x7F0000u + (uint32_t)obj16(g, 0x39u) + (uint8_t)(value_2 + 4u), obj8(g, OBJ_LAYER));
    g->db = 6u;
    set_obj8(g, 0x3Du, value_2 + 8u);
    g->y = (uint8_t)(value_2 + 4u);
}

ROUTINE(spiral_shot_side_spawn_trail) {
    uint16_t index = 1u;
    uint8_t value = 0u;
    uint8_t value_2 = 0u;
    for (;;) {
        find_effect_slot(g);
        if (!g->z) {
            value = high_byte(g->a);
            value_2 = (uint8_t)g->a;
            break;
        }
        set_near8(g, g->x, 0x88u);
        set_near8(g, g->x + OBJ_TYPE, 0x32u);
        set_near8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR));
        set_near8(g, g->x + OBJ_PARAM, index);
        set_near8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
        set_near16(g, g->x + OBJ_SPAWN_FLAG, g->dp);
        set_near16(g, g->x + OBJ_X_SPEED, obj16(g, 0x39u));
        index = index - 1u;
        if ((index & 0x8000u) != 0u) {
            value = obj8(g, 0x3Au);
            value_2 = obj8(g, 0x39u);
            break;
        }
    }
    g->a = (value << 8) | value_2;
}
