#include "helpers.h"

ROUTINE(update_triad_thunder) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: triad_thunder_start(g); break;
    case 2u: triad_thunder_run(g); break;
    case 4u:
    case 8u: triad_thunder_hit(g); break;
    case 6u: triad_thunder_pierce(g); break;
    case 0x0Au: triad_thunder_remove(g); break;
    default: break;
    }
}

ROUTINE(triad_thunder_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_GROUP, 0xFFu);
    set_obj8(g, OBJ_HEALTH, 0xFFu);
    set_obj8(g, OBJ_TILE_BASE, 0u);
    set_obj8(g, OBJ_LAYER, 0u);
    add_obj8(g, OBJ_INVULNERABLE, 1);
    set_obj8(g, 0x3Au, 0x80u);
    set_obj8(g, 0x37u, 0u);
    set_obj8(g, 0x3Fu, 0u);
    set_obj8(g, OBJ_ATTR, (ram8(g, WRAM_PLAYER_ATTR) & 0x30u) | 6u);
    if (obj8(g, OBJ_PARAM) == 0u) {
        set_ram8(g, 0u, obj8(g, OBJ_TYPE));
        set_a8(g, 1u);
        triad_thunder_spawn_part(g);
        set_a8(g, 2u);
        triad_thunder_spawn_part(g);
        play_sound_centred(g, 0x3Cu);
        g->y = 0x0038u;
        queue_uploads_long(g);
    }
    set_obj8(g, OBJ_SPRITE_SET, 0x0Bu);
    start_anim(g, 0u);
    set_obj8(g, 0x38u, 8u);
    set_obj16(g, OBJ_X_SPEED, rom16(g, TRIAD_THUNDER_START_DATA_3 + (uint8_t)(obj8(g, OBJ_PARAM) << 2)));
    set_obj16(g, OBJ_Y_SPEED, rom16(g, TRIAD_THUNDER_START_DATA_4 + (uint8_t)(obj8(g, OBJ_PARAM) << 2)));
    set_obj16(g, OBJ_X, ram16(g, WRAM_PLAYER_X));
    set_obj16(g, OBJ_Y, ram16(g, WRAM_PLAYER_Y) - 8u);
    set_obj16(g, 0x3Bu, ram16(g, WRAM_PLAYER_X));
    set_obj16(g, 0x3Du, ram16(g, WRAM_PLAYER_Y));
    set_obj16(g, OBJ_HITBOX, (uint16_t)TRIAD_THUNDER_START_DATA_2);
    set_obj16(g, OBJ_TILE_SET, (uint16_t)TRIAD_THUNDER_START_DATA);
    draw_on_screen(g);
}

ROUTINE(triad_thunder_spawn_part) {
    set_ram8(g, 1u, (uint8_t)g->a);
    find_shot_slot(g);
    if (!g->z) {
        return;
    }
    add_ram8(g, WRAM_PLAYER_SHOT_COUNT, 1);
    set_near8(g, g->x, 0x48u);
    set_near8(g, g->x + OBJ_TYPE, ram8(g, 0u));
    set_near8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR));
    set_near8(g, g->x + OBJ_PARAM, ram8(g, 1u));
    set_near8(g, g->x + OBJ_STATE, 0u);
}

ROUTINE(triad_thunder_run) {
    if (ram8(g, WRAM_PLAYER_SUB_STATE) != 0x2Cu) {
        switch (obj8(g, OBJ_SUB_STATE)) {
        case 0u: triad_thunder_spread(g); break;
        case 2u: triad_thunder_charge(g); break;
        case 4u: triad_thunder_link(g); break;
        case 6u: triad_thunder_fall_away(g); break;
        default: break;
        }
        return;
    }
    set_obj8(g, OBJ_STATE, 0x0Au);
}

ROUTINE(triad_thunder_spread) {
    step_anim(g);
    move_object(g);
    triad_thunder_follow_player(g);
    add_obj8(g, 0x38u, -1);
    if (obj8(g, 0x38u) != 0u) {
        draw_on_screen(g);
        return;
    }
    add_obj8(g, OBJ_SUB_STATE, 1);
    add_obj8(g, OBJ_SUB_STATE, 1);
    set_obj8(g, 0x39u, obj8(g, OBJ_SUB_STATE));
    set_obj8(g, 0x38u, 0x1Eu);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    start_anim(g, 1u);
    draw_on_screen(g);
}

ROUTINE(triad_thunder_charge) {
    triad_thunder_count_presses(g);
    triad_thunder_follow_player(g);
    check_triad_thunder_ready(g);
    if (!g->c) {
        step_anim(g);
        add_obj8(g, 0x38u, -1);
        if (obj8(g, 0x38u) != 0u) {
            draw_on_screen(g);
            return;
        }
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_obj8(g, OBJ_SUB_STATE, 1);
        set_obj8(g, 0x39u, obj8(g, OBJ_SUB_STATE));
        set_obj8(g, 0x38u, 0x26u);
        set_obj8(g, 0x3Au, obj8(g, 0x3Au) & 0xBFu);
        set_ram8(g, 0u, 0x1Bu);
        set_a8(g, obj8(g, OBJ_PARAM));
        triad_thunder_spawn_part(g);
        draw_on_screen(g);
        return;
    }
    set_obj8(g, 0x3Au, 0u);
    set_ram8(g, 0u, 0x1Bu);
    set_a8(g, obj8(g, OBJ_PARAM) | 0x10u);
    triad_thunder_spawn_part(g);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 6u);
    set_obj8(g, 0x39u, 6u);
    random(g);
    set_obj8(g, 0x38u, ((uint8_t)g->a & 7u) + 0x0Au);
    add_obj8(g, OBJ_INVULNERABLE, 1);
    start_anim(g, 2u);
    set_obj8(g, OBJ_X_ACCEL, 0u);
    set_obj8(g, OBJ_Y_ACCEL, 0x20u);
    set_obj8(g, OBJ_X_SPEED, 0u);
    set_obj8(g, OBJ_X_SPEED + 1u, 0u);
    set_obj8(g, OBJ_Y_SPEED, 0u);
    set_obj8(g, OBJ_Y_SPEED + 1u, 0u);
    draw_on_screen(g);
}

ROUTINE(triad_thunder_link) {
    triad_thunder_count_presses(g);
    triad_thunder_follow_player(g);
    check_triad_thunder_ready(g);
    if (g->c) {
        set_obj8(g, 0x3Au, 0u);
    } else {
        step_anim(g);
        add_obj8(g, 0x38u, -1);
        if (obj8(g, 0x38u) != 0u) {
            draw_on_screen(g);
            return;
        }
        if (obj8(g, OBJ_PARAM) != 0u) {
            if (ram8(g, 0x10DAu) == 0u) {
                triad_thunder_turn_over(g);
                draw_on_screen(g);
                return;
            }
        } else {
            triad_thunder_check_repeat(g);
            if (!g->c) {
                draw_on_screen(g);
                return;
            }
        }
    }
    set_ram8(g, 0u, 0x1Bu);
    set_a8(g, obj8(g, OBJ_PARAM) | 0x10u);
    triad_thunder_spawn_part(g);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 6u);
    set_obj8(g, 0x39u, 6u);
    random(g);
    set_obj8(g, 0x38u, ((uint8_t)g->a & 7u) + 0x0Au);
    add_obj8(g, OBJ_INVULNERABLE, 1);
    start_anim(g, 2u);
    set_obj8(g, OBJ_X_ACCEL, 0u);
    set_obj8(g, OBJ_Y_ACCEL, 0x20u);
    set_obj8(g, OBJ_X_SPEED, 0u);
    set_obj8(g, OBJ_X_SPEED + 1u, 0u);
    set_obj8(g, OBJ_Y_SPEED, 0u);
    set_obj8(g, OBJ_Y_SPEED + 1u, 0u);
    draw_on_screen(g);
}

ROUTINE(triad_thunder_fall_away) {
    if (obj8(g, 0x38u) != 0u) {
        add_obj8(g, 0x38u, -1);
        triad_thunder_follow_player(g);
        draw_on_screen(g);
        return;
    }
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        set_obj8(g, OBJ_STATE, 0x0Au);
        return;
    }
    if (((uint16_t)(0xFC00u - obj16(g, OBJ_Y_SPEED)) & 0x8000u) == 0u) {
        set_obj16(g, OBJ_Y_SPEED, 0xFC00u);
    }
    move_brake_both(g);
    draw_on_screen(g);
}

ROUTINE(triad_thunder_count_presses) {
    if ((ram8(g, WRAM_PLAYER_HEALTH) & 0x7Fu) == 0u || ram8(g, WRAM_PLAYER_SUB_STATE) == 0x1Eu || ram8(g, WRAM_PLAYER_SUB_STATE) == 0x18u) {
        set_obj8(g, 0x37u, 0u);
        set_obj8(g, 0x3Au, obj8(g, 0x3Au) & 0xBFu);
        return;
    }
    if ((ram8(g, WRAM_PLAYER_PAD_PRESSED + 1u) & 0x40u) != 0u && (obj8(g, 0x37u) & 0x80u) == 0u) {
        add_obj8(g, 0x37u, 1);
        if ((int8_t)(obj8(g, 0x37u) - 4u) >= 0) {
            set_obj8(g, 0x3Au, obj8(g, 0x3Au) | 0x40u);
        }
    }
}

ROUTINE(triad_thunder_check_repeat) {
    if ((ram8(g, WRAM_PLAYER_HEALTH) & 0x7Fu) != 0u && ram8(g, WRAM_PLAYER_SUB_STATE) != 0x1Eu && ram8(g, WRAM_PLAYER_SUB_STATE) != 0x18u) {
        set_obj8(g, 0x37u, 0u);
        if ((int8_t)(obj8(g, 0x3Fu) - 3u) < 0) {
            if ((int8_t)(obj8(g, 0x3Fu) - 2u) >= 0) {
                set_obj8(g, 0x37u, 0x80u);
            }
            if ((obj8(g, 0x3Au) & 0x40u) != 0u) {
                set_a8(g, 0u);
                g->c = obj8(g, 0x3Fu) >= 2u;
                spend_weapon_energy_long(g);
                if (!g->c) {
                    add_obj8(g, 0x3Fu, 1);
                    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) ^ 0x80u);
                    add_obj8(g, OBJ_INVULNERABLE, 1);
                    set_obj8(g, OBJ_SUB_STATE, 0u);
                    set_obj8(g, 0x38u, 0x10u);
                    start_anim(g, 0u);
                    uint16_t value = obj8(g, OBJ_PARAM) << 2;
                    g->a = rom16(g, TRIAD_THUNDER_TURN_OVER_DATA + value);
                    negate_if_upside_down(g);
                    set_obj16(g, OBJ_X_SPEED, g->a);
                    g->a = rom16(g, TRIAD_THUNDER_TURN_OVER_DATA_2 + value);
                    negate_if_upside_down(g);
                    set_obj16(g, OBJ_Y_SPEED, g->a);
                    g->c = false;
                    return;
                }
            }
        }
    }
    set_obj8(g, 0x3Au, obj8(g, 0x3Au) & 0xBFu);
    g->c = true;
}

ROUTINE(triad_thunder_turn_over) {
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) ^ 0x80u);
    add_obj8(g, OBJ_INVULNERABLE, 1);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, 0x38u, 0x10u);
    start_anim(g, 0u);
    uint16_t value = obj8(g, OBJ_PARAM) << 2;
    g->a = rom16(g, TRIAD_THUNDER_TURN_OVER_DATA + value);
    negate_if_upside_down(g);
    set_obj16(g, OBJ_X_SPEED, g->a);
    g->a = rom16(g, TRIAD_THUNDER_TURN_OVER_DATA_2 + value);
    negate_if_upside_down(g);
    set_obj16(g, OBJ_Y_SPEED, g->a);
}

ROUTINE(check_triad_thunder_ready) {
    if ((ram8(g, 0x1112u) & 0x80u) != 0u && (ram8(g, 0x1152u) & 0x80u) != 0u && (ram8(g, 0x1192u) & 0x80u) != 0u) {
        g->c = false;
        return;
    }
    g->c = true;
}

ROUTINE(triad_thunder_follow_player) {
    set_obj16(g, OBJ_X, (ram16(g, WRAM_PLAYER_X) - obj16(g, 0x3Bu)) + obj16(g, OBJ_X));
    set_obj16(g, OBJ_Y, (ram16(g, WRAM_PLAYER_Y) - obj16(g, 0x3Du)) + obj16(g, OBJ_Y));
    set_obj16(g, 0x3Bu, ram16(g, WRAM_PLAYER_X));
    set_obj16(g, 0x3Du, ram16(g, WRAM_PLAYER_Y));
    g->a = obj16(g, 0x3Du);
}

ROUTINE(triad_thunder_pierce) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, obj8(g, 0x39u));
    triad_thunder_run(g);
}

ROUTINE(triad_thunder_hit) {
    set_obj8(g, 0x3Au, 0u);
    set_ram8(g, 0u, 0x1Bu);
    set_a8(g, obj8(g, OBJ_PARAM) | 0x10u);
    triad_thunder_spawn_part(g);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 6u);
    set_obj8(g, 0x39u, 6u);
    random(g);
    set_obj8(g, 0x38u, ((uint8_t)g->a & 7u) + 0x0Au);
    add_obj8(g, OBJ_INVULNERABLE, 1);
    start_anim(g, 2u);
    set_obj8(g, OBJ_X_ACCEL, 0u);
    set_obj8(g, OBJ_Y_ACCEL, 0x20u);
    set_obj8(g, OBJ_X_SPEED, 0u);
    set_obj8(g, OBJ_X_SPEED + 1u, 0u);
    set_obj8(g, OBJ_Y_SPEED, 0u);
    set_obj8(g, OBJ_Y_SPEED + 1u, 0u);
    draw_on_screen(g);
}
