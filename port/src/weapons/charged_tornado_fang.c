#include "helpers.h"

ROUTINE(update_charged_tornado_fang) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: charged_tornado_fang_start(g); break;
    case 2u: charged_tornado_fang_run(g); break;
    case 4u: charged_tornado_fang_deflected(g); break;
    case 6u:
    case 8u: charged_tornado_fang_go_on(g); break;
    case 0x0Au: charged_tornado_fang_remove(g); break;
    default: break;
    }
}

ROUTINE(charged_tornado_fang_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_GROUP, 0xFFu);
    set_obj8(g, OBJ_HEALTH, 0xFFu);
    set_obj8(g, OBJ_TILE_BASE, 0u);
    set_obj8(g, OBJ_LAYER, 0u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    set_obj8(g, 0x38u, 0u);
    set_obj8(g, 0x39u, 0u);
    set_obj8(g, OBJ_SPRITE_SET, 0x13u);
    set_obj8(g, 0x3Au, 0u);
    set_obj8(g, 0x3Bu, 0u);
    set_obj8(g, 0x37u, 0u);
    charged_tornado_fang_place_on_arm(g);
    charged_tornado_fang_cling_to_wall(g);
    set_obj8(g, OBJ_ATTR, (ram8(g, WRAM_PLAYER_ATTR) & 0x70u) | 6u);
    add_ram8(g, WRAM_PLAYER_BIG_SHOT_COUNT, 1);
    add_ram8(g, WRAM_SHOTS_AFTER_ENEMIES, 1);
    play_sound_centred(g, 0x44u);
    set_obj8(g, OBJ_HITBOX, 0xEEu);
    set_obj8(g, OBJ_HITBOX + 1u, 0xBAu);
    draw_on_screen(g);
}

ROUTINE(charged_tornado_fang_go_on) {
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    set_obj8(g, OBJ_STATE, 2u);
    charged_tornado_fang_run(g);
}

ROUTINE(charged_tornado_fang_run) {
    check_drill_released(g);
    if (!g->c) {
        add_obj8(g, 0x37u, 1);
        if ((obj8(g, 0x37u) & 0x3Fu) == 0u) {
            set_a8(g, 4u);
            spend_weapon_energy_long(g);
        }
        if (ram16(g, WRAM_PLAYER_TILE_SET) == (uint16_t)X_MOVE_FRAME_TILES) {
            if ((ram8(g, WRAM_PLAYER_FRAME) & 0x7Fu) == 0x2Du || (ram8(g, WRAM_PLAYER_FRAME) & 0x7Fu) == 0x2Eu) {
                set_ram8(g, WRAM_PLAYER_FRAME, ((ram8(g, WRAM_PLAYER_FRAME) & 0x7Fu) - 5u) | 0x80u);
            }
            charged_tornado_fang_place_on_arm(g);
            if (!g->c) {
                set_ram8(g, WRAM_PLAYER_SHOOT_POSE_TIMER, 0x10u);
                charged_tornado_fang_cling_to_wall(g);
                uint16_t second = g->y;
                charged_tornado_fang_set_hitbox(g);
                uint8_t index = 0u;
                if ((obj8(g, 0x37u) & 1u) != 0u) {
                    index = second;
                } else {
                    uint8_t value_4 = obj8(g, 0x3Au);
                    add_obj8(g, 0x3Au, 1);
                    uint8_t value_3 = value_4 & 3u;
                    uint8_t value_2 = value_3 + 0x29u;
                    uint8_t value = value_2 << 1;
                    g->y = value;
                    queue_uploads_long(g);
                    index = (uint8_t)g->y;
                }
                g->y = index;
                draw_on_screen(g);
                return;
            }
        }
    }
    set_obj8(g, OBJ_STATE, 0x0Au);
}

ROUTINE(charged_tornado_fang_deflected) {
    uint8_t index = 0u;
    if (obj8(g, OBJ_SUB_STATE) != 0u) {
        index = (uint8_t)g->y;
    } else {
        add_obj8(g, OBJ_SUB_STATE, 1);
        set_obj16(g, OBJ_Y_SPEED, 0x0300u);
        g->a = 0x0300u;
        negate_if_mirrored(g);
        set_obj16(g, OBJ_X_SPEED, g->a);
        set_obj16(g, OBJ_Y_ACCEL, 0x0040u);
        g->a = 0x000Eu;
        set_anim(g);
        index = (uint8_t)g->y;
    }
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        set_obj8(g, OBJ_STATE, 0x0Au);
        set_obj8(g, OBJ_SUB_STATE, 0u);
        g->y = index;
        return;
    }
    g->y = index;
    step_anim(g);
    move_brake_both(g);
    draw_on_screen(g);
}

ROUTINE(charged_tornado_fang_remove) {
    add_ram8(g, WRAM_PLAYER_SHOT_COUNT, -1);
    add_ram8(g, WRAM_PLAYER_BIG_SHOT_COUNT, -1);
    add_ram8(g, WRAM_PLAYER_DRILL_COUNT, -1);
    add_ram8(g, WRAM_SHOTS_AFTER_ENEMIES, -1);
    remove_enemy(g);
}

ROUTINE(charged_tornado_fang_place_on_arm) {
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xBFu);
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | (ram8(g, WRAM_PLAYER_ATTR) & 0x40u));
    uint8_t value_11 = rom8(g, CHARGED_TORNADO_FANG_PLACE_ON_ARM_DATA + (ram8(g, WRAM_PLAYER_FRAME) & 0x7Fu));
    bool flag = false;
    uint8_t value_4 = 0u;
    uint8_t value_5 = 0u;
    if (value_11 != 0u) {
        uint16_t value = 0u;
        if ((rom8(g, CHARGED_TORNADO_FANG_PLACE_ON_ARM_DATA_2 + value_11) & 0x80u) == 0u) {
            value = rom8(g, CHARGED_TORNADO_FANG_PLACE_ON_ARM_DATA_2 + value_11);
        } else {
            value = rom8(g, CHARGED_TORNADO_FANG_PLACE_ON_ARM_DATA_2 + value_11) | 0xFF00u;
        }
        set_obj16(g, OBJ_Y, value + ram16(g, WRAM_PLAYER_Y));
        uint8_t value_8 = rom8(g, CHARGED_TORNADO_FANG_PLACE_ON_ARM_DATA_3 + value_11);
        uint16_t value_2 = 0u;
        if ((value_8 & 0x80u) == 0u) {
            value_2 = value_8;
        } else {
            uint16_t value_6 = value_8 | 0xFF00u;
            value_2 = value_6;
        }
        uint16_t value_3 = 0u;
        if ((ram16(g, WRAM_PLAYER_FRAME_FLAGS + 1u) & 0x4000u) == 0u) {
            value_3 = value_2;
        } else {
            value_3 = 0u - value_2;
        }
        set_obj16(g, OBJ_X, value_3 + ram16(g, WRAM_PLAYER_X));
        uint8_t value_9 = rom8(g, CHARGED_TORNADO_FANG_PLACE_ON_ARM_DATA_4 + value_11) | 0x80u;
        set_obj8(g, OBJ_FRAME, value_9);
        value_4 = high_byte(obj16(g, OBJ_X));
        value_5 = value_9;
        flag = false;
    } else {
        value_4 = 0u;
        value_5 = value_11;
        flag = true;
    }
    g->a = (value_4 << 8) | value_5;
    g->y = (uint8_t)g->y;
    g->c = flag;
}

ROUTINE(charged_tornado_fang_cling_to_wall) {
    uint8_t index_2 = 0u;
    if ((obj8(g, OBJ_FRAME) & 0x7Fu) == 0x0Eu) {
        set_a8(g, 8u);
        negate_if_mirrored(g);
        set_obj8(g, OBJ_PROBE_X, (uint8_t)g->a);
        set_obj8(g, OBJ_PROBE_Y, 0xF0u);
        probe_terrain_long(g);
        uint8_t index = 0u;
        if ((int8_t)((uint8_t)g->a - 0x33u) >= 0) {
            index = (uint8_t)g->y;
        } else {
            charged_tornado_fang_check_solid_enemy(g);
            if (!g->c) {
                index_2 = (uint8_t)g->y;
                set_ram8(g, WRAM_PLAYER_SHOT_CONTROL, ram8(g, WRAM_PLAYER_SHOT_CONTROL) & 0xF7u);
                g->y = index_2;
                return;
            }
            index = (uint8_t)g->y;
        }
        add_ram8(g, WRAM_PLAYER_WALL_SLIDE_DELAY, 1);
        set_obj8(g, OBJ_FRAME, 0x8Fu);
        add_obj8(g, 0x3Bu, 1);
        if ((obj8(g, 0x3Bu) & 0x0Fu) == 0u) {
            charged_tornado_fang_spawn_sparks(g);
        }
        g->y = index;
        return;
    }
    index_2 = (uint8_t)g->y;
    set_ram8(g, WRAM_PLAYER_SHOT_CONTROL, ram8(g, WRAM_PLAYER_SHOT_CONTROL) & 0xF7u);
    g->y = index_2;
}

ROUTINE(charged_tornado_fang_check_solid_enemy) {
    set_obj16(g, OBJ_HITBOX, (uint16_t)CHARGED_TORNADO_FANG_CHECK_SOLID_ENEMY_DATA);
    uint16_t index = g->y;
    for (;;) {
        if (near8(g, 0x0D18u) != 0u && (near8(g, 0x0D18u + OBJ_CONTACT) & 0x80u) != 0u) {
            g->x = 0x0D18u;
            check_overlap(g);
            if (g->c) {
                break;
            }
        }
        if ((uint16_t)(index + 0x0040u) < 0x10D8u) {
            index = index + 0x0040u;
            continue;
        }
        g->y = (uint8_t)index;
        g->c = false;
        return;
    }
    g->y = (uint8_t)index;
    g->c = true;
}

ROUTINE(charged_tornado_fang_set_hitbox) {
    set_obj16(g, OBJ_HITBOX, (((obj8(g, OBJ_FRAME) & 0x7Fu) - 0x000Cu) << 2) + (uint16_t)CHARGED_TORNADO_FANG_START_DATA);
}

ROUTINE(charged_tornado_fang_spawn_sparks) {
    find_effect_slot(g);
    uint16_t slot = g->x;
    if (g->z) {
        set_near8(g, slot, 0x88u);
        set_near8(g, slot + OBJ_TYPE, 0x10u);
        set_near8(g, slot + OBJ_PARAM, 0x0Bu);
        set_near8(g, slot + OBJ_ATTR, (obj8(g, OBJ_ATTR) ^ 0x40u) | 0x30u);
        set_near8(g, slot + OBJ_STATE, 0u);
        set_near8(g, slot + OBJ_SUB_STATE, 0u);
        set_near8(g, slot + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
        g->a = 4u;
        negate_if_mirrored(g);
        set_near16(g, slot + OBJ_X, g->a + obj16(g, OBJ_X));
        set_near16(g, slot + OBJ_Y, obj16(g, OBJ_Y) - 4u);
        play_sound_centred(g, 0x45u);
    }
}
