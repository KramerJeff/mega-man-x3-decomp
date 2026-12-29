#include "weapons/chain.h"

ROUTINE(update_gravity_well) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0x00u: gravity_well_shot_start(g); break;
    case 0x02u: gravity_well_shot_run(g); break;
    case 0x04u:
    case 0x08u: gravity_well_shot_go_on(g); break;
    case 0x06u: gravity_well_shot_go_on(g); break;
    case 0x0Au: gravity_well_shot_remove(g); break;
    default: break;
    }
}

ROUTINE(gravity_well_shot_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_GROUP, 0xFFu);
    set_obj8(g, OBJ_HEALTH, 0xFFu);
    set_obj8(g, OBJ_TILE_BASE, 0u);
    set_obj8(g, OBJ_LAYER, 0u);
    set_ram8(g, WRAM_PLAYER_FLAGS, ram8(g, WRAM_PLAYER_FLAGS) & 0xF7u);
    set_obj8(g, OBJ_INVULNERABLE, 1u);
    set_obj8(g, OBJ_ATTR, (ram8(g, WRAM_PLAYER_ATTR) & 0x70u) | 6u);
    place_shot_at_muzzle_long(g);
    set_obj8(g, 0x39u, 0u);
    set_obj8(g, OBJ_PROBE_X, 0u);
    set_obj8(g, OBJ_PROBE_Y, 0u);
    set_a8(g, 0xE0u);
    negate_if_mirrored(g);
    set_obj8(g, OBJ_X_ACCEL, (uint8_t)g->a);
    set_obj8(g, OBJ_Y_ACCEL, 0u);
    g->a = 0xFC00u;
    negate_if_mirrored(g);
    set_obj16(g, OBJ_X_SPEED, g->a);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    g->a = 0xFF00u;
    negate_if_mirrored(g);
    set_obj16(g, 0x3Cu, g->a);
    g->a = 0xFFC0u;
    negate_if_mirrored(g);
    set_obj16(g, 0x37u, g->a + obj16(g, OBJ_X));
    set_obj16(g, OBJ_HITBOX, (uint16_t)GRAVITY_WELL_SHOT_START_DATA_2);
    set_obj16(g, OBJ_TILE_SET, (uint16_t)GRAVITY_WELL_SHOT_START_DATA);
    set_obj8(g, OBJ_SPRITE_SET, 0x0Fu);
    g->a = (high_byte((uint16_t)GRAVITY_WELL_SHOT_START_DATA) << 8) | 0u;
    set_anim(g);
    load_frame_tiles(g);
    draw_on_screen(g);
}

ROUTINE(gravity_well_shot_run) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: gravity_well_shot_fly_out(g); break;
    case 2u: gravity_well_shot_open(g); break;
    case 4u: gravity_well_shot_pull(g); break;
    case 6u: gravity_well_shot_close(g); break;
    case 8u: gravity_well_shot_come_back(g); break;
    default: break;
    }
}

ROUTINE(gravity_well_shot_fly_out) {
    step_anim(g);
    load_frame_tiles(g);
    move_brake_both_signed(g);
    uint16_t value = 0u;
    uint16_t value_2 = 0u;
    if ((obj8(g, OBJ_ATTR) & 0x40u) != 0u) {
        if (((uint16_t)(obj16(g, 0x3Cu) - obj16(g, OBJ_X_SPEED)) & 0x8000u) != 0u) {
            value_2 = ((obj16(g, OBJ_X) - obj16(g, 0x37u)) + 2u) + ((obj16(g, OBJ_X) >= obj16(g, 0x37u)) ? 1u : 0u);
            if ((value_2 & 0x8000u) != 0u || value_2 != 4u) {
                draw_on_screen(g);
                return;
            }
            add_obj16(g, OBJ_SUB_STATE, 1);
            add_obj16(g, OBJ_SUB_STATE, 1);
            g->a = 1u;
            set_anim(g);
            load_frame_tiles(g);
            play_sound_centred(g, 0x38u);
            draw_on_screen(g);
            return;
        }
        value = obj16(g, 0x3Cu);
    } else {
        if (((uint16_t)(obj16(g, 0x3Cu) - obj16(g, OBJ_X_SPEED)) & 0x8000u) == 0u) {
            value_2 = ((obj16(g, OBJ_X) - obj16(g, 0x37u)) + 2u) + ((obj16(g, OBJ_X) >= obj16(g, 0x37u)) ? 1u : 0u);
            if ((value_2 & 0x8000u) != 0u || value_2 != 4u) {
                draw_on_screen(g);
                return;
            }
            add_obj16(g, OBJ_SUB_STATE, 1);
            add_obj16(g, OBJ_SUB_STATE, 1);
            g->a = 1u;
            set_anim(g);
            load_frame_tiles(g);
            play_sound_centred(g, 0x38u);
            draw_on_screen(g);
            return;
        }
        value = obj16(g, 0x3Cu);
    }
    set_obj16(g, OBJ_X_SPEED, value);
    value_2 = ((obj16(g, OBJ_X) - obj16(g, 0x37u)) + 2u) + ((obj16(g, OBJ_X) >= obj16(g, 0x37u)) ? 1u : 0u);
    if ((value_2 & 0x8000u) != 0u || value_2 != 4u) {
        draw_on_screen(g);
        return;
    }
    add_obj16(g, OBJ_SUB_STATE, 1);
    add_obj16(g, OBJ_SUB_STATE, 1);
    g->a = 1u;
    set_anim(g);
    load_frame_tiles(g);
    play_sound_centred(g, 0x38u);
    draw_on_screen(g);
}

ROUTINE(gravity_well_shot_open) {
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u && obj8(g, OBJ_ANIM_TIMER) == 1u) {
        set_obj8(g, OBJ_INVULNERABLE, 0u);
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_obj8(g, OBJ_SUB_STATE, 1);
        set_obj8(g, 0x3Au, 0xB4u);
        start_anim(g, 2u);
        load_frame_tiles(g);
        set_obj16(g, OBJ_HITBOX, (uint16_t)GRAVITY_WELL_SHOT_OPEN_DATA);
        index = (uint8_t)g->y;
    } else {
        step_anim(g);
        load_frame_tiles(g);
        index = (uint8_t)g->y;
    }
    g->y = index;
    draw_on_screen(g);
}

ROUTINE(gravity_well_shot_pull) {
    uint8_t index = 0u;
    if (obj8(g, OBJ_VISIBLE) != 0u) {
        add_obj8(g, 0x3Au, -1);
        if (obj8(g, 0x3Au) != 0u) {
            set_ram8(g, 2u, 0x3Cu);
            gravity_well_catch_enemies(g);
            gravity_well_catch_enemy_shots(g);
            gravity_well_catch_effects(g);
            step_anim(g);
            load_frame_tiles(g);
            index = (uint8_t)g->y;
            g->y = index;
            draw_on_screen(g);
            return;
        }
    }
    add_obj8(g, OBJ_INVULNERABLE, 1);
    add_obj8(g, OBJ_SUB_STATE, 1);
    add_obj8(g, OBJ_SUB_STATE, 1);
    play_sound_centred(g, 0x39u);
    start_anim(g, 3u);
    load_frame_tiles(g);
    index = (uint8_t)g->y;
    g->y = index;
    draw_on_screen(g);
}

ROUTINE(gravity_well_shot_close) {
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u && obj8(g, OBJ_ANIM_TIMER) == 1u) {
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_obj8(g, OBJ_SUB_STATE, 1);
        start_anim(g, 0u);
        load_frame_tiles(g);
        gravity_well_shot_aim_at_player(g);
        set_obj16(g, OBJ_HITBOX, (uint16_t)GRAVITY_WELL_SHOT_START_DATA_2);
        index = (uint8_t)g->y;
    } else {
        step_anim(g);
        load_frame_tiles(g);
        index = (uint8_t)g->y;
    }
    g->y = index;
    draw_on_screen(g);
}

ROUTINE(gravity_well_shot_come_back) {
    g->x = 0x09D8u;
    check_overlap(g);
    if (g->c) {
        set_obj8(g, OBJ_STATE, 0x0Au);
        return;
    }
    if ((ram8(g, WRAM_FRAME_COUNTER) & 3u) == 0u) {
        gravity_well_shot_aim_at_player(g);
    }
    move_object(g);
    step_anim(g);
    load_frame_tiles(g);
    draw_on_screen(g);
}

ROUTINE(gravity_well_shot_aim_at_player) {
    direction_to_player(g);
    set_obj16(g, OBJ_X_SPEED, rom16(g, DIRECTION_X_SPEEDS + (uint8_t)((uint8_t)g->a << 2)) << 1);
    set_obj16(g, OBJ_Y_SPEED, rom16(g, DIRECTION_Y_SPEEDS + (uint8_t)((uint8_t)g->a << 2)) << 1);
}

ROUTINE(gravity_well_shot_go_on) {
    set_obj8(g, OBJ_STATE, 2u);
    gravity_well_shot_run(g);
}

ROUTINE(gravity_well_shot_remove) {
    add_ram8(g, WRAM_PLAYER_SHOT_COUNT, -1);
    remove_enemy(g);
}

ROUTINE(gravity_well_catch_enemies) {
    set_ram16(g, 0x10u, 0x0040u);
    set_ram16(g, 0x14u, 0x10D8u);
    uint16_t index = 0x0D18u;
    for (;;) {
        if (near8(g, index) != 0u && near8(g, index + OBJ_STATE) == 2u && near8(g, index + OBJ_INVULNERABLE) == 0u) {
            set_ram8(g, 0u, obj8(g, OBJ_TYPE));
            set_ram8(g, 1u, 0u);
            if (rom8(g, SHOT_DAMAGE_TABLE + (uint16_t)(rom16(g, SHOT_DAMAGE_TABLE + (uint16_t)(near8(g, index + OBJ_WEAKNESS) << 1)) + ram16(g, 0u))) != 0u) {
                set_near8(g, index + 0x33u, rom8(g, SHOT_DAMAGE_TABLE + (uint16_t)(rom16(g, SHOT_DAMAGE_TABLE + (uint16_t)(near8(g, index + OBJ_WEAKNESS) << 1)) + ram16(g, 0u))));
                set_near8(g, index + OBJ_INVULNERABLE, ram8(g, 2u));
                set_near8(g, index + OBJ_STATE, 6u);
            }
        }
        if ((uint16_t)(index + ram16(g, 0x10u)) >= ram16(g, 0x14u)) {
            break;
        }
        index = index + ram16(g, 0x10u);
    }
}

ROUTINE(gravity_well_catch_enemy_shots) {
    set_ram16(g, 0x10u, 0x0040u);
    set_ram16(g, 0x14u, 0x1518u);
    uint16_t index = 0x1318u;
    for (;;) {
        if (near8(g, index) != 0u && near8(g, index + OBJ_STATE) == 2u && near8(g, index + OBJ_INVULNERABLE) == 0u) {
            set_ram8(g, 0u, obj8(g, OBJ_TYPE));
            set_ram8(g, 1u, 0u);
            if (rom8(g, SHOT_DAMAGE_TABLE + (uint16_t)(rom16(g, SHOT_DAMAGE_TABLE + (uint16_t)(near8(g, index + OBJ_WEAKNESS) << 1)) + ram16(g, 0u))) != 0u) {
                set_near8(g, index + 0x33u, rom8(g, SHOT_DAMAGE_TABLE + (uint16_t)(rom16(g, SHOT_DAMAGE_TABLE + (uint16_t)(near8(g, index + OBJ_WEAKNESS) << 1)) + ram16(g, 0u))));
                set_near8(g, index + OBJ_INVULNERABLE, ram8(g, 2u));
                set_near8(g, index + OBJ_STATE, 6u);
            }
        }
        if ((uint16_t)(index + ram16(g, 0x10u)) >= ram16(g, 0x14u)) {
            break;
        }
        index = index + ram16(g, 0x10u);
    }
}

ROUTINE(gravity_well_catch_effects) {
    uint16_t index = 0x1818u;
    for (;;) {
        if (near8(g, index) != 0u && (near8(g, index) & 0x40u) != 0u && near8(g, index + OBJ_STATE) != 0u) {
            set_near8(g, index, near8(g, index) & 0x3Fu);
            set_near8(g, index + OBJ_GROUP, near8(g, index + OBJ_TYPE));
            set_near8(g, index + OBJ_TYPE, 7u);
            set_near8(g, index + OBJ_PARAM, obj8(g, OBJ_TYPE));
            set_near8(g, index + OBJ_STATE, 0u);
            set_near8(g, index + OBJ_SUB_STATE, 0u);
            set_near8(g, index + OBJ_STEP, 0u);
        }
        if ((uint16_t)(index + 0x0020u) >= 0x1D18u) {
            break;
        }
        index = index + 0x0020u;
    }
    g->y = (uint8_t)index;
}
