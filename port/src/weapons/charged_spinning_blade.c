#include "helpers.h"

ROUTINE(update_charged_spinning_blade) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: charged_spinning_blade_start(g); break;
    case 2u: charged_spinning_blade_run(g); break;
    case 4u:
    case 8u: charged_spinning_blade_break_off(g); break;
    case 6u: charged_spinning_blade_pierce(g); break;
    case 0x0Au: charged_spinning_blade_remove(g); break;
    default: break;
    }
}

ROUTINE(charged_spinning_blade_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_GROUP, 0xFFu);
    set_obj8(g, OBJ_HEALTH, 0xFFu);
    set_obj8(g, OBJ_TILE_BASE, 0u);
    set_obj8(g, OBJ_LAYER, 0u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    add_ram8(g, WRAM_SHOTS_AFTER_ENEMIES, 1);
    set_obj8(g, OBJ_SPRITE_SET, 0x0Cu);
    set_obj8(g, OBJ_TILE_SET, 0xE4u);
    set_obj8(g, OBJ_TILE_SET + 1u, 0xE0u);
    set_obj8(g, 0x38u, 0u);
    set_obj8(g, 0x3Bu, 0u);
    set_obj8(g, 0x3Au, 0u);
    set_obj8(g, 0x39u, 0u);
    place_shot_at_x_muzzle(g);
    if (obj8(g, OBJ_PARAM) != 0u) {
        if (obj8(g, OBJ_PARAM) == 1u) {
            set_obj8(g, OBJ_SUB_STATE, 0x0Au);
            add_obj8(g, OBJ_INVULNERABLE, 1);
            add_ram8(g, WRAM_PLAYER_SHOT_COUNT, 1);
            add_ram8(g, WRAM_PLAYER_BIG_SHOT_COUNT, 1);
            start_anim(g, 7u);
            load_frame_tiles(g);
            draw_on_screen(g);
            return;
        }
        set_obj8(g, OBJ_SUB_STATE, 0x0Cu);
        add_obj8(g, OBJ_INVULNERABLE, 1);
        add_ram8(g, WRAM_PLAYER_SHOT_COUNT, 1);
        add_ram8(g, WRAM_PLAYER_BIG_SHOT_COUNT, 1);
        start_anim(g, 5u);
        load_frame_tiles(g);
        set_obj8(g, 0x38u, 2u);
        draw_on_screen(g);
        return;
    }
    set_obj8(g, OBJ_ATTR, (ram8(g, WRAM_PLAYER_ATTR) & 0x70u) | 6u);
    if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
        set_obj8(g, 0x39u, 0x30u);
    } else {
        set_obj8(g, 0x39u, 0x10u);
    }
    add_ram8(g, WRAM_PLAYER_BIG_SHOT_COUNT, 1);
    start_anim(g, 4u);
    load_frame_tiles(g);
    set_obj8(g, OBJ_X_ACCEL, 0xE0u);
    set_obj8(g, OBJ_Y_ACCEL, 0u);
    play_sound_centred(g, 0x3Fu);
    g->a = 0xF800u;
    negate_if_mirrored(g);
    set_obj16(g, OBJ_X_SPEED, g->a);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)CHARGED_SPINNING_BLADE_START_DATA);
    set_a8(g, 1u);
    charged_spinning_blade_spawn_cord(g);
    set_a8(g, 2u);
    charged_spinning_blade_spawn_cord(g);
    draw_on_screen(g);
}

ROUTINE(charged_spinning_blade_spawn_cord) {
    set_ram8(g, 1u, (uint8_t)g->a);
    find_shot_slot(g);
    if (!g->z) {
        return;
    }
    set_near8(g, g->x, 1u);
    set_near8(g, g->x + OBJ_TYPE, obj8(g, OBJ_TYPE));
    set_near8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR));
    set_near8(g, g->x + OBJ_PARAM, ram8(g, 1u));
    set_near16(g, g->x + OBJ_SPAWN_FLAG, g->dp);
}

ROUTINE(charged_spinning_blade_run) {
    uint16_t second = g->y;
    uint8_t index = 0u;
    if (obj8(g, OBJ_PARAM) == 0u) {
        index = (uint8_t)g->y;
    } else {
        place_shot_at_x_muzzle(g);
        if (g->c || near8(g, obj16(g, OBJ_SPAWN_FLAG) + OBJ_STATE) != 2u || near8(g, obj16(g, OBJ_SPAWN_FLAG) + OBJ_INVULNERABLE) != 0u) {
            set_obj8(g, OBJ_STATE, 0x0Au);
            return;
        }
        index = second;
    }
    add_obj8(g, 0x3Bu, 1);
    g->y = index;
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: charged_spinning_blade_extend(g); break;
    case 2u: charged_spinning_blade_hold(g); break;
    case 4u: charged_spinning_blade_swing(g); break;
    case 6u: charged_spinning_blade_pull_in(g); break;
    case 8u: charged_spinning_blade_fly_off(g); break;
    case 0x0Au: blade_cord_grip(g); break;
    case 0x0Cu: blade_cord_extend(g); break;
    case 0x0Eu: blade_cord_hold(g); break;
    case 0x10u: blade_cord_swing(g); break;
    case 0x12u: blade_cord_pull_in(g); break;
    default: break;
    }
}

ROUTINE(charged_spinning_blade_extend) {
    if ((obj8(g, 0x3Bu) & 1u) != 0u) {
        if ((int8_t)(obj8(g, 0x38u) - 0x0Au) < 0) {
            add_obj8(g, 0x38u, 1);
        } else {
            set_obj8(g, 0x3Cu, 0x78u);
            add_obj8(g, OBJ_SUB_STATE, 1);
            add_obj8(g, OBJ_SUB_STATE, 1);
        }
    }
    add_ram8(g, WRAM_PLAYER_SHOOT_POSE_TIMER, 1);
    place_shot_at_x_muzzle(g);
    if (!g->c) {
        uint16_t value = 0u;
        if ((obj16(g, OBJ_GROUP) & 0x4000u) != 0u) {
            value = obj8(g, 0x38u) << 3;
        } else {
            value = 0u - (obj8(g, 0x38u) << 3);
        }
        set_obj16(g, OBJ_X, value + obj16(g, OBJ_X));
        step_anim(g);
        load_frame_tiles(g);
        draw_on_screen(g);
        return;
    }
    set_obj8(g, OBJ_SUB_STATE, 8u);
    g->a = 0xF800u;
    negate_if_mirrored(g);
    set_obj16(g, OBJ_X_SPEED, g->a);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj16(g, OBJ_Y_ACCEL, 0x0040u);
    if (obj8(g, OBJ_VISIBLE) != 0u) {
        draw_on_screen(g);
        return;
    }
    set_obj8(g, OBJ_STATE, 0x0Au);
}

ROUTINE(charged_spinning_blade_hold) {
    add_ram8(g, WRAM_PLAYER_SHOOT_POSE_TIMER, 1);
    add_obj8(g, 0x3Cu, -1);
    if (obj8(g, 0x3Cu) == 0u) {
        set_obj8(g, 0x38u, 0x0Au);
        set_obj8(g, OBJ_SUB_STATE, 6u);
        draw_on_screen(g);
        return;
    }
    uint8_t player_pad_held = ram8(g, WRAM_PLAYER_PAD_HELD + 1u);
    if ((player_pad_held & 0x0Cu) != 0u) {
        set_obj8(g, 0x38u, 0x20u);
        if ((player_pad_held & 8u) != 0u) {
            if ((obj8(g, OBJ_ATTR) & 0x40u) != 0u) {
                set_obj8(g, OBJ_SUB_STATE, 4u);
                set_obj8(g, 0x3Au, 0xFEu);
                draw_on_screen(g);
                return;
            }
        } else if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
            set_obj8(g, OBJ_SUB_STATE, 4u);
            set_obj8(g, 0x3Au, 0xFEu);
            draw_on_screen(g);
            return;
        }
        set_obj8(g, OBJ_SUB_STATE, 4u);
        set_obj8(g, 0x3Au, 2u);
        draw_on_screen(g);
        return;
    }
    place_shot_at_x_muzzle(g);
    if (!g->c) {
        uint16_t value = 0u;
        if ((obj16(g, OBJ_GROUP) & 0x4000u) != 0u) {
            value = obj8(g, 0x38u) << 3;
        } else {
            value = 0u - (obj8(g, 0x38u) << 3);
        }
        set_obj16(g, OBJ_X, value + obj16(g, OBJ_X));
        step_anim(g);
        load_frame_tiles(g);
        draw_on_screen(g);
        return;
    }
    set_obj8(g, OBJ_SUB_STATE, 8u);
    g->a = 0xF800u;
    negate_if_mirrored(g);
    set_obj16(g, OBJ_X_SPEED, g->a);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj16(g, OBJ_Y_ACCEL, 0x0040u);
    if (obj8(g, OBJ_VISIBLE) != 0u) {
        draw_on_screen(g);
        return;
    }
    set_obj8(g, OBJ_STATE, 0x0Au);
}

ROUTINE(charged_spinning_blade_swing) {
    uint16_t second = g->y;
    add_ram8(g, WRAM_PLAYER_SHOOT_POSE_TIMER, 1);
    if ((obj8(g, 0x3Bu) & 1u) != 0u) {
        add_obj8(g, 0x38u, -1);
        if (obj8(g, 0x38u) == 0u) {
            add_obj8(g, OBJ_SUB_STATE, 1);
            add_obj8(g, OBJ_SUB_STATE, 1);
            set_obj8(g, 0x38u, 0x0Au);
        }
        set_obj8(g, 0x39u, (obj8(g, 0x39u) + obj8(g, 0x3Au)) & 0x3Fu);
    }
    place_shot_at_x_muzzle(g);
    uint8_t index = 0u;
    if (!g->c) {
        uint16_t value = 0u;
        if ((rom8(g, CHARGED_SPINNING_BLADE_SWING_DATA + obj8(g, 0x39u)) & 0x80u) == 0u) {
            value = rom8(g, CHARGED_SPINNING_BLADE_SWING_DATA + obj8(g, 0x39u));
        } else {
            value = rom8(g, CHARGED_SPINNING_BLADE_SWING_DATA + obj8(g, 0x39u)) | 0xFF00u;
        }
        set_obj16(g, OBJ_X, value + obj16(g, OBJ_X));
        uint16_t value_2 = 0u;
        if ((rom8(g, CHARGED_SPINNING_BLADE_SWING_DATA_2 + obj8(g, 0x39u)) & 0x80u) == 0u) {
            value_2 = rom8(g, CHARGED_SPINNING_BLADE_SWING_DATA_2 + obj8(g, 0x39u));
        } else {
            value_2 = rom8(g, CHARGED_SPINNING_BLADE_SWING_DATA_2 + obj8(g, 0x39u)) | 0xFF00u;
        }
        set_obj16(g, OBJ_Y, value_2 + obj16(g, OBJ_Y));
        index = obj8(g, 0x39u);
    } else {
        set_obj16(g, OBJ_X_SPEED, rom16(g, DIRECTION_X_SPEEDS + (uint8_t)(obj8(g, 0x39u) << 1)) << 1);
        set_obj16(g, OBJ_Y_SPEED, rom16(g, DIRECTION_Y_SPEEDS + (uint8_t)(obj8(g, 0x39u) << 1)) << 1);
        set_obj8(g, OBJ_SUB_STATE, 8u);
        index = second;
    }
    g->y = index;
    step_anim(g);
    load_frame_tiles(g);
    draw_on_screen(g);
}

ROUTINE(charged_spinning_blade_pull_in) {
    add_ram8(g, WRAM_PLAYER_SHOOT_POSE_TIMER, 1);
    if ((obj8(g, 0x3Bu) & 1u) != 0u) {
        if (obj8(g, 0x38u) != 0u) {
            add_obj8(g, 0x38u, -1);
        } else {
            set_obj8(g, OBJ_STATE, 0x0Au);
        }
    }
    place_shot_at_x_muzzle(g);
    if (!g->c) {
        uint16_t value = 0u;
        if ((obj16(g, OBJ_GROUP) & 0x4000u) != 0u) {
            value = obj8(g, 0x38u) << 3;
        } else {
            value = 0u - (obj8(g, 0x38u) << 3);
        }
        set_obj16(g, OBJ_X, value + obj16(g, OBJ_X));
        step_anim(g);
        load_frame_tiles(g);
        draw_on_screen(g);
        return;
    }
    set_obj8(g, OBJ_SUB_STATE, 8u);
    g->a = 0xF800u;
    negate_if_mirrored(g);
    set_obj16(g, OBJ_X_SPEED, g->a);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj16(g, OBJ_Y_ACCEL, 0x0040u);
    if (obj8(g, OBJ_VISIBLE) != 0u) {
        draw_on_screen(g);
        return;
    }
    set_obj8(g, OBJ_STATE, 0x0Au);
}

ROUTINE(charged_spinning_blade_fly_off) {
    move_brake_both(g);
    step_anim(g);
    load_frame_tiles(g);
    if (obj8(g, OBJ_VISIBLE) != 0u) {
        draw_on_screen(g);
        return;
    }
    set_obj8(g, OBJ_STATE, 0x0Au);
}

ROUTINE(blade_cord_grip) {
    step_anim(g);
    draw_on_screen(g);
}

ROUTINE(blade_cord_extend) {
    if (near8(g, obj16(g, OBJ_SPAWN_FLAG) + OBJ_SUB_STATE) != 0u) {
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_obj8(g, OBJ_SUB_STATE, 1);
        start_anim(g, 6u);
        load_frame_tiles(g);
        blade_cord_hold(g);
        return;
    }
    if ((int8_t)(near8(g, obj16(g, OBJ_SPAWN_FLAG) + 0x38u) - 2u) < 0) {
        return;
    }
    uint8_t value_2 = near8(g, obj16(g, OBJ_SPAWN_FLAG) + 0x38u) + 0x1Cu;
    if (value_2 != obj8(g, OBJ_FRAME)) {
        uint8_t value = value_2 | 0x80u;
        set_obj8(g, OBJ_FRAME, value);
        load_frame_tiles(g);
    }
    draw_on_screen(g);
}

ROUTINE(blade_cord_hold) {
    if (near8(g, obj16(g, OBJ_SPAWN_FLAG) + OBJ_SUB_STATE) == 2u) {
        draw_on_screen(g);
        return;
    }
    add_obj8(g, OBJ_SUB_STATE, 1);
    add_obj8(g, OBJ_SUB_STATE, 1);
    blade_cord_swing(g);
}

ROUTINE(blade_cord_swing) {
    if (near8(g, obj16(g, OBJ_SPAWN_FLAG) + OBJ_SUB_STATE) != 4u) {
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_obj8(g, OBJ_SUB_STATE, 1);
        blade_cord_pull_in(g);
        return;
    }
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xBFu);
    uint8_t value = ((near8(g, obj16(g, OBJ_SPAWN_FLAG) + 0x39u) >> 1) + 0x2Au) | 0x80u;
    if (value != 0u) {
        set_obj8(g, OBJ_FRAME, value);
        load_frame_tiles(g);
    }
    draw_on_screen(g);
}

ROUTINE(blade_cord_pull_in) {
    if (near8(g, obj16(g, OBJ_SPAWN_FLAG) + OBJ_SUB_STATE) != 6u) {
        set_obj8(g, OBJ_STATE, 0x0Au);
        set_obj8(g, OBJ_SUB_STATE, 0u);
        return;
    }
    set_obj8(g, OBJ_ATTR, near8(g, obj16(g, OBJ_SPAWN_FLAG) + OBJ_ATTR));
    if ((int8_t)(near8(g, obj16(g, OBJ_SPAWN_FLAG) + 0x38u) - 2u) < 0) {
        return;
    }
    uint8_t value_2 = near8(g, obj16(g, OBJ_SPAWN_FLAG) + 0x38u) + 0x1Cu;
    if (value_2 != obj8(g, OBJ_FRAME)) {
        uint8_t value = value_2 | 0x80u;
        set_obj8(g, OBJ_FRAME, value);
        load_frame_tiles(g);
    }
    draw_on_screen(g);
}

ROUTINE(charged_spinning_blade_pierce) {
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    set_obj8(g, OBJ_STATE, 2u);
    charged_spinning_blade_run(g);
}

ROUTINE(charged_spinning_blade_break_off) {
    set_obj8(g, OBJ_SUB_STATE, 8u);
    set_obj16(g, OBJ_Y_SPEED, 0x0800u);
    g->a = 0x0800u;
    negate_if_mirrored(g);
    set_obj16(g, OBJ_X_SPEED, g->a);
    charged_spinning_blade_spawn_sparks(g);
    charged_spinning_blade_run(g);
}

ROUTINE(charged_spinning_blade_spawn_sparks) {
    find_effect_slot(g);
    uint16_t value = 0u;
    if (!g->z) {
        value = g->a;
    } else {
        set_near8(g, g->x, 0x88u);
        set_near8(g, g->x + OBJ_TYPE, 0x10u);
        set_near8(g, g->x + OBJ_PARAM, 0x2Du);
        set_near8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR) ^ 0x40u);
        set_near8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
        set_near16(g, g->x + OBJ_X, obj16(g, 0x33u));
        set_near16(g, g->x + OBJ_Y, obj16(g, 0x35u));
        value = obj16(g, 0x35u);
    }
    g->a = value;
}

ROUTINE(charged_spinning_blade_remove) {
    add_ram8(g, WRAM_PLAYER_SHOT_COUNT, -1);
    add_ram8(g, WRAM_PLAYER_BIG_SHOT_COUNT, -1);
    add_ram8(g, WRAM_SHOTS_AFTER_ENEMIES, -1);
    remove_enemy(g);
}
