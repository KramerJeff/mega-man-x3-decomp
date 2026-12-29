#include "helpers.h"

ROUTINE(update_buffalo_ice_shot) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: buffalo_ice_shot_start(g); break;
    case 2u:
    case 6u:
    case 8u:
    case 0x0Au: buffalo_ice_shot_run(g); break;
    case 4u: buffalo_ice_shot_remove(g); break;
    default: break;
    }
}

ROUTINE(buffalo_ice_shot_start) {
    switch (obj8(g, 0x36u)) {
    case 0u: buffalo_ice_ball_start(g); break;
    case 2u: buffalo_ice_beam_start(g); break;
    default: break;
    }
}

ROUTINE(buffalo_ice_ball_start) {
    set_obj16(g, OBJ_HITBOX, (uint16_t)BUFFALO_ICE_BALL_START_DATA);
    set_obj16(g, OBJ_Y_SPEED, 0x0600u);
    uint16_t value_3 = (ram16(g, WRAM_PLAYER_X) - obj16(g, OBJ_X)) + obj16(g, OBJ_X_SPEED);
    set_ram16(g, 0u, value_3 << 1);
    uint16_t value_2 = value_3 << 2;
    uint16_t value = value_2 + ram16(g, 0u);
    set_obj16(g, OBJ_X_SPEED, value);
    set_obj8(g, OBJ_Y_ACCEL, 0x40u);
    set_obj8(g, OBJ_X_ACCEL, 0u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    set_obj8(g, OBJ_WEAKNESS, 2u);
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj8(g, OBJ_DAMAGE, 3u);
    set_obj8(g, OBJ_HEALTH, 6u);
    g->a = (high_byte(value) << 8) | 1u;
    set_anim(g);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
}

ROUTINE(buffalo_ice_beam_start) {
    buffalo_ice_beam_clear_window(g);
    set_obj16(g, OBJ_HITBOX, (uint16_t)BUFFALO_ICE_BEAM_START_DATA);
    set_obj16(g, OBJ_X_SPEED, obj16(g, OBJ_X));
    set_obj8(g, OBJ_ACTIVE, obj8(g, OBJ_ACTIVE) | 0x40u);
    set_obj8(g, OBJ_WEAKNESS, 2u);
    set_obj8(g, OBJ_GROUP, obj8(g, OBJ_ATTR));
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj8(g, OBJ_DAMAGE, 2u);
    set_obj8(g, OBJ_HEALTH, 9u);
    set_obj8(g, OBJ_STATE, 2u);
    buffalo_ice_beam_spawn_tip(g);
    start_anim(g, 0x0Cu);
}

ROUTINE(buffalo_ice_shot_run) {
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    switch (obj8(g, 0x36u)) {
    case 0u: buffalo_ice_ball_run(g); break;
    case 2u: buffalo_ice_beam_run(g); break;
    default: break;
    }
}

ROUTINE(buffalo_ice_ball_run) {
    if (ram8(g, WRAM_SCENE_VARS + 1u) != 4u) {
        switch (obj8(g, OBJ_SUB_STATE)) {
        case 0u: buffalo_ice_ball_fly(g); break;
        case 2u: buffalo_ice_ball_stand_as_block(g); break;
        default: break;
        }
        return;
    }
    set_obj8(g, OBJ_STATE, ram8(g, WRAM_SCENE_VARS + 1u));
    set_obj8(g, OBJ_SUB_STATE, 1u);
    buffalo_ice_shot_remove(g);
}

ROUTINE(buffalo_ice_ball_fly) {
    move_brake_both(g);
    collide_terrain(g);
    uint8_t index_4 = 0u;
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 7u) == 0u) {
        index_4 = (uint8_t)g->y;
    } else {
        uint8_t index_3 = 0u;
        if ((obj8(g, OBJ_TERRAIN_TOUCH) & 4u) != 0u) {
            add_obj16(g, OBJ_Y, 8);
            set_obj16(g, OBJ_HITBOX, (uint16_t)BUFFALO_ICE_BALL_FLY_DATA);
            set_obj8(g, 0x3Au, 5u);
            g->a = (high_byte((uint16_t)BUFFALO_ICE_BALL_FLY_DATA) << 8) | 5u;
            set_anim(g);
            index_3 = (uint8_t)g->y;
        } else {
            uint8_t index_2 = 0u;
            if ((obj8(g, OBJ_TERRAIN_TOUCH) & 2u) != 0u) {
                set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xBFu);
                index_2 = 2u;
            } else {
                set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | 0x40u);
                index_2 = 0u;
            }
            set_obj16(g, OBJ_X, rom16(g, BUFFALO_ICE_BALL_FLY_DATA_3 + index_2) + obj16(g, OBJ_X));
            set_obj16(g, OBJ_HITBOX, (uint16_t)BUFFALO_ICE_BALL_FLY_DATA_2);
            set_obj8(g, 0x3Au, 7u);
            g->a = (high_byte((uint16_t)BUFFALO_ICE_BALL_FLY_DATA_2) << 8) | 7u;
            set_anim(g);
            index_3 = (uint8_t)g->y;
        }
        set_obj8(g, 0x37u, 0u);
        set_obj8(g, OBJ_SUB_STATE, 2u);
        index_4 = index_3;
    }
    g->y = index_4;
    take_shot_hits(g);
    uint16_t second = g->y;
    uint8_t index = 0u;
    if (g->n) {
        set_obj8(g, OBJ_STATE, 4u);
        set_obj8(g, OBJ_SUB_STATE, 0u);
        set_ram8(g, 0u, 2u);
        set_ram8(g, 1u, 0x2Bu);
        set_a8(g, 0x0Fu);
        spawn_debris_piece(g);
        set_a8(g, 0x10u);
        spawn_debris_piece(g);
        set_a8(g, 0x11u);
        spawn_debris_piece(g);
        set_a8(g, 0x12u);
        spawn_debris_piece(g);
        set_a8(g, 0x0Eu);
        spawn_debris_piece(g);
        play_sound_centred(g, 0x2Cu);
        index = second;
    } else {
        hurt_player_on_touch(g);
        index = (uint8_t)g->y;
    }
    draw_on_screen(g);
    g->y = index;
    step_anim(g);
}

ROUTINE(buffalo_ice_ball_stand_as_block) {
    uint8_t index_2 = 0u;
    if (obj8(g, 0x37u) != 0u) {
        index_2 = (uint8_t)g->y;
    } else if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        index_2 = (uint8_t)g->y;
    } else {
        add_obj8(g, 0x37u, 1);
        start_anim(g, obj8(g, 0x3Au) + 1u);
        index_2 = (uint8_t)g->y;
    }
    g->x = obj16(g, 0x38u);
    check_overlap(g);
    uint8_t index = 0u;
    uint8_t index_3 = 0u;
    if (g->c) {
        index_3 = index_2;
    } else if (ram8(g, WRAM_CAMERA_SHAKE + 1u) != 0u) {
        index_3 = index_2;
    } else {
        g->y = index_2;
        take_shot_hits(g);
        if (!g->n) {
            hurt_player_on_touch(g);
            index = (uint8_t)g->y;
            draw_on_screen(g);
            g->y = index;
            step_anim(g);
            return;
        }
        index_3 = (uint8_t)g->y;
    }
    set_obj8(g, OBJ_STATE, 4u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_ram8(g, 0u, 2u);
    set_ram8(g, 1u, 0x2Bu);
    set_a8(g, 0x0Fu);
    spawn_debris_piece(g);
    set_a8(g, 0x10u);
    spawn_debris_piece(g);
    set_a8(g, 0x11u);
    spawn_debris_piece(g);
    set_a8(g, 0x12u);
    spawn_debris_piece(g);
    set_a8(g, 0x0Eu);
    spawn_debris_piece(g);
    play_sound_centred(g, 0x2Cu);
    index = index_3;
    draw_on_screen(g);
    g->y = index;
    step_anim(g);
}

ROUTINE(buffalo_ice_beam_run) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: buffalo_ice_beam_form(g); break;
    case 2u: buffalo_ice_beam_extend(g); break;
    case 4u: buffalo_ice_beam_stay_out(g); break;
    case 6u: buffalo_ice_beam_leave(g); break;
    default: break;
    }
    uint8_t index = 0u;
    if (obj8(g, OBJ_SUB_STATE) == 0u) {
        index = (uint8_t)g->y;
    } else {
        buffalo_ice_beam_build_window(g);
        buffalo_ice_beam_check_player(g);
        index = (uint8_t)g->y;
    }
    set_obj8(g, OBJ_HEALTH, 0x20u);
    g->y = index;
    take_shot_hits(g);
    draw_on_screen(g);
    step_anim(g);
}

ROUTINE(buffalo_ice_beam_form) {
    if (ram8(g, WRAM_SCENE_VARS + 1u) == 4u) {
        set_obj8(g, OBJ_STATE, ram8(g, WRAM_SCENE_VARS + 1u));
        set_obj8(g, OBJ_SUB_STATE, 0u);
        return;
    }
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, OBJ_SUB_STATE, 2u);
        uint16_t x = obj16(g, OBJ_X);
        set_obj16(g, OBJ_X_SPEED, x);
        play_sound_centred(g, 0x72u);
        g->a = (high_byte(x) << 8) | 0x0Du;
        set_anim(g);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(buffalo_ice_beam_extend) {
    if (ram8(g, WRAM_SCENE_VARS + 3u) != 2u) {
        set_obj8(g, OBJ_SUB_STATE, 6u);
        return;
    }
    uint8_t index = 0u;
    if (ram8(g, WRAM_STAGE) != 0x0Cu) {
        index = 0u;
    } else {
        index = 2u;
    }
    uint16_t value = 0u;
    if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
        value = 0xFFFCu;
    } else {
        value = 4u;
    }
    set_obj16(g, OBJ_X_SPEED, value + obj16(g, OBJ_X_SPEED));
    if (obj16(g, OBJ_X_SPEED) >= rom16(g, BUFFALO_ICE_BEAM_EXTEND_DATA + index) && obj16(g, OBJ_X_SPEED) < rom16(g, BUFFALO_ICE_BEAM_EXTEND_DATA_2 + index)) {
        return;
    }
    set_obj8(g, OBJ_SUB_STATE, 4u);
}

ROUTINE(buffalo_ice_beam_stay_out) {
    if (ram8(g, WRAM_SCENE_VARS + 3u) == 2u) {
        return;
    }
    set_obj8(g, OBJ_SUB_STATE, 6u);
}

ROUTINE(buffalo_ice_beam_leave) {
    uint8_t index = 0u;
    if (ram8(g, WRAM_STAGE) != 0x0Cu) {
        index = 0u;
    } else {
        index = 2u;
    }
    uint16_t value = 0u;
    if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
        value = 0xFFFCu;
    } else {
        value = 4u;
    }
    set_obj16(g, OBJ_X, value + obj16(g, OBJ_X));
    if (((uint16_t)(obj16(g, OBJ_X) - rom16(g, BUFFALO_ICE_BEAM_EXTEND_DATA + index)) & 0x8000u) == 0u && ((uint16_t)(obj16(g, OBJ_X) - rom16(g, BUFFALO_ICE_BEAM_EXTEND_DATA_2 + index)) & 0x8000u) != 0u) {
        return;
    }
    reg_write8(g, WH0, 0xFFu);
    reg_write8(g, WH1, 0u);
    set_ram8(g, 0x08EDu, 0u);
    set_ram8(g, 0x08F4u, 0u);
    set_obj8(g, OBJ_STATE, 4u);
}

ROUTINE(buffalo_ice_shot_remove) {
    uint8_t index = 0u;
    if (obj8(g, 0x36u) != 0u) {
        index = (uint8_t)g->y;
    } else {
        if (obj8(g, OBJ_SUB_STATE) != 0u) {
            spawn_explosion(g);
            remove_enemy(g);
            return;
        }
        set_near8(g, obj16(g, 0x38u) + 0x3Bu, near8(g, obj16(g, 0x38u) + 0x3Bu) - 1u);
        index = (uint8_t)g->y;
    }
    g->y = index;
    remove_enemy(g);
}

ROUTINE(buffalo_ice_beam_clear_window) {
    uint8_t index = obj8(g, OBJ_Y) - 0x18u;
    uint8_t index_2 = 0x30u;
    do {
        set_ram16(g, 0x1E100u + index, 0xFFFFu);
        set_ram16(g, 0x1E200u + index, 0u);
        index = index + 2u;
        index_2 = index_2 - 1u;
    } while (index_2 != 0u);
    set_ram8(g, 0x08EDu, 0u);
    set_ram8(g, 0x08F4u, 0u);
}

ROUTINE(buffalo_ice_beam_build_window) {
    uint8_t index = 0u;
    uint8_t index_2 = 0u;
    if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
        set_ram16(g, 2u, obj16(g, OBJ_X));
        set_ram16(g, 6u, obj16(g, OBJ_X));
        if (obj16(g, OBJ_X) >= ram16(g, WRAM_CAMERA_X)) {
            uint16_t value_2 = 0u;
            if ((int16_t)((obj16(g, OBJ_X) - ram16(g, WRAM_CAMERA_X)) - 0x00FFu) < 0) {
                value_2 = obj16(g, OBJ_X) - ram16(g, WRAM_CAMERA_X);
            } else {
                value_2 = 0x00FFu;
            }
            set_ram16(g, 2u, value_2);
            set_ram16(g, 4u, obj16(g, OBJ_X_SPEED));
            if (obj16(g, OBJ_X_SPEED) < ram16(g, WRAM_CAMERA_X)) {
                set_ram16(g, 0u, 0u);
            } else if ((int16_t)((obj16(g, OBJ_X_SPEED) - ram16(g, WRAM_CAMERA_X)) - 0x00FFu) >= 0) {
                set_ram16(g, 0u, 0xFFFFu);
                set_ram16(g, 2u, 0u);
            } else {
                set_ram16(g, 0u, obj16(g, OBJ_X_SPEED) - ram16(g, WRAM_CAMERA_X));
            }
            index = obj8(g, OBJ_Y) - 0x18u;
            index_2 = 0x30u;
            do {
                set_ram8(g, 0x1E100u + index, ram8(g, 0u));
                set_ram8(g, 0x1E200u + index, ram8(g, 2u));
                index = index + 1u;
                index_2 = index_2 - 1u;
            } while (index_2 != 0u);
            set_ram8(g, 0x08EDu, 1u);
            set_ram8(g, 0x08F4u, 1u);
            g->y = index_2;
            return;
        }
        set_ram16(g, 0u, 0xFFFFu);
        set_ram16(g, 2u, 0u);
        index = obj8(g, OBJ_Y) - 0x18u;
        index_2 = 0x30u;
        do {
            set_ram8(g, 0x1E100u + index, ram8(g, 0u));
            set_ram8(g, 0x1E200u + index, ram8(g, 2u));
            index = index + 1u;
            index_2 = index_2 - 1u;
        } while (index_2 != 0u);
        set_ram8(g, 0x08EDu, 1u);
        set_ram8(g, 0x08F4u, 1u);
        g->y = index_2;
        return;
    }
    set_ram16(g, 0u, obj16(g, OBJ_X));
    set_ram16(g, 4u, obj16(g, OBJ_X));
    set_ram16(g, 6u, obj16(g, OBJ_X_SPEED));
    if (obj16(g, OBJ_X_SPEED) >= ram16(g, WRAM_CAMERA_X)) {
        uint16_t value = 0u;
        if ((int16_t)((obj16(g, OBJ_X_SPEED) - ram16(g, WRAM_CAMERA_X)) - 0x00FFu) < 0) {
            value = obj16(g, OBJ_X_SPEED) - ram16(g, WRAM_CAMERA_X);
        } else {
            value = 0x00FFu;
        }
        set_ram16(g, 2u, value);
        if (ram16(g, 0u) < ram16(g, WRAM_CAMERA_X)) {
            set_ram16(g, 0u, 0u);
        } else if ((int16_t)((ram16(g, 0u) - ram16(g, WRAM_CAMERA_X)) - 0x00FFu) >= 0) {
            set_ram16(g, 0u, 0xFFFFu);
            set_ram16(g, 2u, 0u);
        } else {
            set_ram16(g, 0u, ram16(g, 0u) - ram16(g, WRAM_CAMERA_X));
        }
        index = obj8(g, OBJ_Y) - 0x18u;
        index_2 = 0x30u;
        do {
            set_ram8(g, 0x1E100u + index, ram8(g, 0u));
            set_ram8(g, 0x1E200u + index, ram8(g, 2u));
            index = index + 1u;
            index_2 = index_2 - 1u;
        } while (index_2 != 0u);
        set_ram8(g, 0x08EDu, 1u);
        set_ram8(g, 0x08F4u, 1u);
        g->y = index_2;
        return;
    }
    set_ram16(g, 0u, 0xFFFFu);
    set_ram16(g, 2u, 0u);
    index = obj8(g, OBJ_Y) - 0x18u;
    index_2 = 0x30u;
    do {
        set_ram8(g, 0x1E100u + index, ram8(g, 0u));
        set_ram8(g, 0x1E200u + index, ram8(g, 2u));
        index = index + 1u;
        index_2 = index_2 - 1u;
    } while (index_2 != 0u);
    set_ram8(g, 0x08EDu, 1u);
    set_ram8(g, 0x08F4u, 1u);
    g->y = index_2;
}

ROUTINE(buffalo_ice_beam_check_player) {
    uint8_t index = 0u;
    if (ram8(g, WRAM_PLAYER_BLINK_TIMER) != 0u) {
        index = (uint8_t)g->y;
    } else if (ram8(g, 0x1CD90u) != 0u) {
        index = (uint8_t)g->y;
    } else {
        g->y = 0x001Au;
        check_player_near_y(g);
        if (g->c) {
            index = 0x1Au;
        } else {
            if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
                add_ram16(g, 6u, -4);
            } else {
                add_ram16(g, 4u, 4);
            }
            if (((uint16_t)(ram16(g, WRAM_PLAYER_X) - ram16(g, 4u)) & 0x8000u) != 0u) {
                index = 0x1Au;
            } else if (((uint16_t)(ram16(g, WRAM_PLAYER_X) - ram16(g, 6u)) & 0x8000u) == 0u) {
                index = 0x1Au;
            } else {
                set_ram8(g, 0x1CD90u, 1u);
                buffalo_ice_beam_spawn_ice_block(g);
                index = 0x1Au;
            }
        }
    }
    g->y = index;
}

ROUTINE(buffalo_ice_beam_spawn_ice_block) {
    uint16_t second = g->y;
    find_effect_slot(g);
    if (g->z) {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x1Cu);
        set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
        set_near8(g, g->x + OBJ_LAYER, 2u);
        set_near8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR));
        set_near8(g, g->x + OBJ_TILE_BASE, 0u);
        set_near8(g, g->x + OBJ_PARAM, 4u);
        set_near16(g, g->x + OBJ_X_SPEED, g->dp);
    }
    g->y = (uint8_t)second;
}

ROUTINE(buffalo_ice_beam_spawn_tip) {
    find_effect_slot(g);
    uint16_t value = 0u;
    if (!g->z) {
        value = g->a;
    } else {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x1Cu);
        set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
        set_near8(g, g->x + OBJ_LAYER, obj8(g, OBJ_LAYER));
        set_near8(g, g->x + OBJ_TILE_BASE, 0u);
        set_near8(g, g->x + OBJ_PARAM, 2u);
        set_near16(g, g->x + OBJ_X_SPEED, g->dp);
        value = g->dp;
    }
    g->a = value;
}
