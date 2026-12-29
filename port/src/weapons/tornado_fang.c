#include "helpers.h"

ROUTINE(update_tornado_fang) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: tornado_fang_start(g); break;
    case 2u: tornado_fang_run(g); break;
    case 4u: tornado_fang_deflected(g); break;
    case 6u:
    case 8u: tornado_fang_hit(g); break;
    case 0x0Au: tornado_fang_remove(g); break;
    default: break;
    }
}

ROUTINE(tornado_fang_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_STEP, 0u);
    set_obj8(g, OBJ_GROUP, 0xFFu);
    set_obj8(g, OBJ_HEALTH, 7u);
    set_obj8(g, OBJ_TILE_BASE, 0u);
    set_obj8(g, OBJ_LAYER, 2u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    set_obj8(g, OBJ_ATTR, ram8(g, WRAM_PLAYER_ATTR) | 6u);
    if (obj8(g, OBJ_PARAM) != 0x81u) {
        place_shot_at_muzzle_long(g);
        tornado_fang_check_second_press(g);
        if (obj8(g, OBJ_PARAM) != 0u) {
            tornado_fang_spawn_twin(g);
        } else {
            set_obj8(g, OBJ_ACTIVE, obj8(g, OBJ_ACTIVE) | 0x40u);
        }
    }
    set_obj8(g, 0x3Au, 0x3Cu);
    set_obj8(g, 0x37u, 0x3Cu);
    tornado_fang_next_move(g);
    set_obj8(g, OBJ_SPRITE_SET, 0x13u);
    start_anim(g, 0x0Du);
    set_obj8(g, OBJ_PROBE_X, 0u);
    set_obj8(g, OBJ_PROBE_Y, 0u);
    probe_terrain_long(g);
    uint16_t value = 0u;
    if ((uint8_t)g->a != 0x0Du && (uint8_t)g->a != 0x0Eu) {
        value = 0xFD00u;
    } else {
        value = 0xFC00u;
    }
    set_obj16(g, 0x3Eu, value);
    set_obj16(g, OBJ_HITBOX, (uint16_t)TORNADO_FANG_START_DATA_2);
    set_obj16(g, OBJ_TILE_SET, (uint16_t)TORNADO_FANG_START_DATA);
    draw_on_screen(g);
}

ROUTINE(tornado_fang_spawn_twin) {
    find_shot_slot(g);
    if (!g->z) {
        return;
    }
    add_ram8(g, WRAM_PLAYER_SHOT_COUNT, 1);
    set_near8(g, g->x, 1u);
    set_near8(g, g->x + OBJ_TYPE, obj8(g, OBJ_TYPE));
    set_near8(g, g->x + OBJ_PARAM, 0x81u);
    set_near8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR));
    set_near8(g, g->x + OBJ_STATE, 0u);
    set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X));
    set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y));
}

ROUTINE(tornado_fang_run) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: tornado_fang_launch(g); break;
    case 2u: tornado_fang_wait(g); break;
    case 4u: tornado_fang_fly(g); break;
    case 6u: tornado_fang_drill(g); break;
    case 8u: tornado_fang_drill_again(g); break;
    default: break;
    }
}

ROUTINE(tornado_fang_drill) {
    add_obj8(g, OBJ_INVULNERABLE, -1);
    if (obj8(g, OBJ_INVULNERABLE) != 0u) {
        tornado_fang_launch(g);
        return;
    }
    set_obj8(g, OBJ_SUB_STATE, 4u);
    set_a8(g, 0x20u);
    negate_if_mirrored(g);
    set_obj8(g, OBJ_X_ACCEL, (uint8_t)g->a);
    set_obj8(g, OBJ_Y_ACCEL, 0u);
    set_obj8(g, OBJ_X_SPEED, 0u);
    set_obj8(g, OBJ_X_SPEED + 1u, 0u);
    set_obj8(g, OBJ_Y_SPEED, 0u);
    set_obj8(g, OBJ_Y_SPEED + 1u, 0u);
    start_anim(g, 1u);
    play_sound_centred(g, 0x44u);
    if (obj8(g, 0x3Au) != 0u) {
        add_obj8(g, 0x3Au, -1);
        if (obj8(g, 0x3Au) == 0u) {
            set_obj8(g, OBJ_ACTIVE, obj8(g, OBJ_ACTIVE) & 0xBFu);
        }
    }
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        set_obj8(g, OBJ_STATE, 0x0Au);
        return;
    }
    step_anim(g);
    draw_on_screen(g);
}

ROUTINE(tornado_fang_drill_again) {
    add_obj8(g, OBJ_SUB_STATE, -1);
    add_obj8(g, OBJ_SUB_STATE, -1);
    set_obj8(g, OBJ_STEP, 0u);
    tornado_fang_next_move(g);
    tornado_fang_launch(g);
}

ROUTINE(tornado_fang_launch) {
    uint16_t second = g->y;
    add_obj8(g, 0x37u, -1);
    move_object(g);
    add_obj8(g, 0x3Bu, -1);
    uint8_t index = 0u;
    if (obj8(g, 0x3Bu) != 0u) {
        index = second;
    } else {
        add_obj8(g, OBJ_STEP, 1);
        tornado_fang_next_move(g);
        if (!g->c) {
            index = second;
        } else {
            add_obj8(g, OBJ_SUB_STATE, 1);
            add_obj8(g, OBJ_SUB_STATE, 1);
            start_anim(g, 0u);
            index = (uint8_t)g->y;
        }
    }
    if (obj8(g, 0x3Au) != 0u) {
        add_obj8(g, 0x3Au, -1);
        if (obj8(g, 0x3Au) == 0u) {
            set_obj8(g, OBJ_ACTIVE, obj8(g, OBJ_ACTIVE) & 0xBFu);
        }
    }
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        set_obj8(g, OBJ_STATE, 0x0Au);
        g->y = index;
        return;
    }
    g->y = index;
    step_anim(g);
    draw_on_screen(g);
}

ROUTINE(tornado_fang_wait) {
    add_obj8(g, 0x37u, -1);
    uint8_t index = 0u;
    if (obj8(g, 0x37u) != 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, OBJ_SUB_STATE, 4u);
        set_a8(g, 0x20u);
        negate_if_mirrored(g);
        set_obj8(g, OBJ_X_ACCEL, (uint8_t)g->a);
        set_obj8(g, OBJ_Y_ACCEL, 0u);
        set_obj8(g, OBJ_X_SPEED, 0u);
        set_obj8(g, OBJ_X_SPEED + 1u, 0u);
        set_obj8(g, OBJ_Y_SPEED, 0u);
        set_obj8(g, OBJ_Y_SPEED + 1u, 0u);
        start_anim(g, 1u);
        uint16_t second = g->y;
        play_sound_centred(g, 0x44u);
        index = second;
    }
    if (obj8(g, 0x3Au) != 0u) {
        add_obj8(g, 0x3Au, -1);
        if (obj8(g, 0x3Au) == 0u) {
            set_obj8(g, OBJ_ACTIVE, obj8(g, OBJ_ACTIVE) & 0xBFu);
        }
    }
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        set_obj8(g, OBJ_STATE, 0x0Au);
        g->y = index;
        return;
    }
    g->y = index;
    step_anim(g);
    draw_on_screen(g);
}

ROUTINE(tornado_fang_fly) {
    move_brake_both_signed(g);
    if ((obj16(g, OBJ_GROUP) & 0x4000u) != 0u) {
        if (((uint16_t)(obj16(g, 0x3Eu) - obj16(g, OBJ_X_SPEED)) & 0x8000u) == 0u) {
            set_obj16(g, OBJ_X_SPEED, obj16(g, 0x3Eu));
        }
    } else if (((uint16_t)(obj16(g, 0x3Eu) - obj16(g, OBJ_X_SPEED)) & 0x8000u) != 0u) {
        set_obj16(g, OBJ_X_SPEED, obj16(g, 0x3Eu));
    }
    if (obj8(g, 0x3Au) != 0u) {
        add_obj8(g, 0x3Au, -1);
        if (obj8(g, 0x3Au) == 0u) {
            set_obj8(g, OBJ_ACTIVE, obj8(g, OBJ_ACTIVE) & 0xBFu);
        }
    }
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        set_obj8(g, OBJ_STATE, 0x0Au);
        return;
    }
    step_anim(g);
    draw_on_screen(g);
}

ROUTINE(tornado_fang_check_second_press) {
    if ((int8_t)(ram8(g, WRAM_PLAYER_SHOT_COUNT) - 3u) < 0) {
        uint16_t index = 0u;
        uint16_t index_2 = 0u;
        if (g->dp == 0x1158u) {
            index = 0u;
            index_2 = 0x0040u;
        } else if (g->dp == 0x1118u) {
            index = 0u;
            index_2 = 0x0080u;
        } else {
            index = 0x0040u;
            index_2 = 0x0080u;
        }
        if ((ram8(g, 0x10D8u + index) & 0x40u) != 0u || (ram8(g, 0x10D8u + index_2) & 0x40u) != 0u) {
            set_obj8(g, OBJ_PARAM, 1u);
            return;
        }
    }
    set_obj8(g, OBJ_PARAM, 0u);
}

ROUTINE(tornado_fang_next_move) {
    uint16_t second = g->y;
    set_ram8(g, 0u, (obj8(g, OBJ_STEP) << 2) + obj8(g, OBJ_STEP));
    set_ram8(g, 1u, 0u);
    uint8_t value_2 = rom8(g, TORNADO_FANG_NEXT_MOVE_DATA + (obj8(g, OBJ_PARAM) & 3u)) + ram8(g, 0u);
    g->a = rom16(g, TORNADO_FANG_NEXT_MOVE_DATA_2 + value_2);
    negate_if_mirrored(g);
    set_obj16(g, OBJ_X_SPEED, g->a);
    uint16_t value = 0u;
    if ((obj16(g, OBJ_TYPE) & 0x8000u) == 0u) {
        value = rom16(g, TORNADO_FANG_NEXT_MOVE_DATA_3 + value_2);
    } else {
        value = 0u - rom16(g, TORNADO_FANG_NEXT_MOVE_DATA_3 + value_2);
    }
    set_obj16(g, OBJ_Y_SPEED, value);
    if (rom8(g, TORNADO_FANG_NEXT_MOVE_DATA + value_2) == 0u) {
        g->a = (high_byte(value) << 8) | rom8(g, TORNADO_FANG_NEXT_MOVE_DATA + value_2);
        g->y = (uint8_t)second;
        g->c = true;
        return;
    }
    set_obj8(g, 0x3Bu, rom8(g, TORNADO_FANG_NEXT_MOVE_DATA + value_2));
    g->a = (high_byte(value) << 8) | rom8(g, TORNADO_FANG_NEXT_MOVE_DATA + value_2);
    g->y = (uint8_t)second;
    g->c = false;
}

ROUTINE(tornado_fang_spawn_sparks) {
    find_effect_slot(g);
    uint8_t value = 0u;
    uint8_t value_2 = 0u;
    if (!g->z) {
        value = high_byte(g->a);
        value_2 = (uint8_t)g->a;
    } else {
        set_near8(g, g->x, 0x88u);
        set_near8(g, g->x + OBJ_TYPE, 0x10u);
        set_near8(g, g->x + OBJ_PARAM, 0x0Bu);
        set_near8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR) ^ 0x40u);
        set_near8(g, g->x + OBJ_STATE, 0u);
        set_near8(g, g->x + OBJ_SUB_STATE, 0u);
        set_near8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
        set_near16(g, g->x + OBJ_X, obj16(g, 0x33u));
        set_near16(g, g->x + OBJ_Y, obj16(g, 0x35u));
        play_sound_centred(g, 0x45u);
        value = 0u;
        value_2 = (uint8_t)g->a;
    }
    g->a = (value << 8) | value_2;
}

ROUTINE(tornado_fang_hit) {
    add_obj8(g, OBJ_HEALTH, -1);
    if (obj8(g, OBJ_HEALTH) == 0u) {
        set_obj8(g, OBJ_STATE, 0x0Au);
        spawn_explosion(g);
        return;
    }
    set_obj8(g, OBJ_INVULNERABLE, 0x10u);
    set_obj8(g, OBJ_PARAM, 2u);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 6u);
    set_obj8(g, OBJ_STEP, 0u);
    tornado_fang_next_move(g);
    start_anim(g, 2u);
    tornado_fang_spawn_sparks(g);
    tornado_fang_run(g);
}

ROUTINE(tornado_fang_deflected) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 4u);
    set_obj8(g, OBJ_STEP, 0u);
    start_anim(g, 3u);
    set_obj8(g, OBJ_X_ACCEL, 0u);
    set_obj8(g, OBJ_Y_ACCEL, 0x10u);
    uint16_t value = 0u;
    if (((obj16(g, OBJ_X_SPEED) >> 1) & 0x4000u) == 0u) {
        value = obj16(g, OBJ_X_SPEED) >> 1;
    } else {
        value = (obj16(g, OBJ_X_SPEED) >> 1) | 0x8000u;
    }
    set_obj16(g, OBJ_X_SPEED, value);
    set_obj16(g, OBJ_Y_SPEED, 0x0300u);
    g->a = 0x0300u;
    tornado_fang_run(g);
}

ROUTINE(tornado_fang_remove) {
    set_obj8(g, OBJ_PARAM, 0u);
    add_ram8(g, WRAM_PLAYER_SHOT_COUNT, -1);
    remove_enemy(g);
}
