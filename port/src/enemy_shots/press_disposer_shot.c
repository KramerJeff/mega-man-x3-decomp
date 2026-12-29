#include "helpers.h"

ROUTINE(update_press_disposer_shot) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: press_disposer_shot_start(g); break;
    case 2u: press_disposer_shot_run(g); break;
    case 4u: press_disposer_shot_remove(g); break;
    case 6u: press_disposer_shot_caught(g); break;
    case 8u: press_disposer_shot_resume(g); break;
    case 0x0Au: press_disposer_shot_stunned(g); break;
    default: break;
    }
}

ROUTINE(press_disposer_shot_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_STEP, 0u);
    set_obj8(g, OBJ_LAYER, 6u);
    set_obj8(g, OBJ_GROUP, obj8(g, OBJ_ATTR));
    set_obj8(g, 0x3Bu, 0u);
    switch (obj8(g, OBJ_PARAM)) {
    case 0u: press_disposer_acid_glob_start(g); break;
    case 2u: press_disposer_junk_start(g); break;
    case 4u: press_disposer_acid_flood_start(g); break;
    case 6u: press_disposer_junk_bullet_start(g); break;
    default: break;
    }
}

ROUTINE(press_disposer_acid_glob_start) {
    set_obj8(g, OBJ_DAMAGE, 2u);
    set_obj8(g, OBJ_HEALTH, 1u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    set_obj8(g, OBJ_WEAKNESS, 1u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)PRESS_DISPOSER_ACID_GLOB_START_DATA);
    press_disposer_acid_glob_aim(g);
    start_anim(g, 0x0Bu);
    set_obj8(g, OBJ_SUB_STATE, 0u);
}

ROUTINE(press_disposer_junk_start) {
    set_obj8(g, OBJ_DAMAGE, 4u);
    set_obj8(g, OBJ_HEALTH, 0x10u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    set_obj8(g, OBJ_ACTIVE, obj8(g, OBJ_ACTIVE) | 0x40u);
    set_obj8(g, OBJ_WEAKNESS, 3u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj8(g, OBJ_Y_ACCEL, 0x40u);
    set_obj8(g, OBJ_X_ACCEL, 0u);
    set_obj8(g, 0x37u, 0u);
    press_disposer_junk_pick_kind(g);
    set_obj8(g, OBJ_SUB_STATE, 2u);
}

ROUTINE(press_disposer_acid_flood_start) {
    set_obj8(g, OBJ_DAMAGE, 3u);
    set_obj8(g, OBJ_HEALTH, 3u);
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj8(g, OBJ_ACTIVE, obj8(g, OBJ_ACTIVE) | 0x40u);
    set_obj8(g, OBJ_WEAKNESS, 1u);
    set_ram8(g, WRAM_MAIN_LAYERS, 0x17u);
    set_ram8(g, WRAM_SUB_LAYERS, 0x13u);
    set_ram16(g, 0x1CD9Au, 0x0138u);
    set_ram16(g, WRAM_BG3_Y, 0x0138u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)PRESS_DISPOSER_ACID_FLOOD_START_DATA);
    g->a = (high_byte((uint16_t)PRESS_DISPOSER_ACID_FLOOD_START_DATA) << 8) | 0x0Fu;
    set_anim(g);
    press_disposer_acid_flood_spawn_nozzle(g);
    set_obj8(g, OBJ_SUB_STATE, 4u);
}

ROUTINE(press_disposer_junk_bullet_start) {
    set_obj8(g, OBJ_DAMAGE, 4u);
    set_obj8(g, OBJ_HEALTH, 1u);
    set_obj8(g, OBJ_INVULNERABLE, 1u);
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj8(g, OBJ_WEAKNESS, 1u);
    direction_to_player(g);
    set_obj16(g, OBJ_X_SPEED, (rom16(g, DIRECTION_X_SPEEDS + (uint8_t)((((uint8_t)g->a | 0x18u) & 0x1Bu) << 2)) << 1) + rom16(g, DIRECTION_X_SPEEDS + (uint8_t)((((uint8_t)g->a | 0x18u) & 0x1Bu) << 2)));
    set_obj16(g, OBJ_Y_SPEED, (rom16(g, DIRECTION_Y_SPEEDS + (uint8_t)((((uint8_t)g->a | 0x18u) & 0x1Bu) << 2)) << 1) + rom16(g, DIRECTION_Y_SPEEDS + (uint8_t)((((uint8_t)g->a | 0x18u) & 0x1Bu) << 2)));
    set_obj16(g, OBJ_HITBOX, (uint16_t)PRESS_DISPOSER_JUNK_BULLET_START_DATA);
    g->a = (high_byte((uint16_t)PRESS_DISPOSER_JUNK_BULLET_START_DATA) << 8) | 0x0Eu;
    set_anim(g);
    set_obj8(g, OBJ_SUB_STATE, 6u);
}

ROUTINE(press_disposer_shot_caught) {
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | obj8(g, OBJ_GROUP));
    if ((obj8(g, 0x33u) & 0x80u) == 0u) {
        add_obj8(g, OBJ_INVULNERABLE, -1);
        if (obj8(g, OBJ_INVULNERABLE) != 0u) {
            press_disposer_shot_run(g);
            return;
        }
    }
    check_far_off_screen(g);
    if (!g->c) {
        set_obj8(g, OBJ_VISIBLE, 1u);
    }
    run_gravity_well_catch(g);
}

ROUTINE(press_disposer_shot_resume) {
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | obj8(g, OBJ_GROUP));
    set_obj8(g, OBJ_STATE, 2u);
    press_disposer_shot_run(g);
}

ROUTINE(press_disposer_shot_stunned) {
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | obj8(g, OBJ_GROUP));
    run_enemy_stun(g);
}

ROUTINE(press_disposer_shot_run) {
    uint16_t second = g->y;
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | obj8(g, OBJ_GROUP));
    if (near8(g, ram16(g, 0x1CD98u)) != 0u && near8(g, ram16(g, 0x1CD98u) + OBJ_STATE) != 4u) {
        draw_on_screen(g);
        g->y = (uint8_t)second;
        switch (obj8(g, OBJ_SUB_STATE)) {
        case 0u: press_disposer_acid_glob_run(g); break;
        case 2u: press_disposer_junk_run(g); break;
        case 4u: press_disposer_acid_flood_run(g); break;
        case 6u: press_disposer_junk_bullet_fly(g); break;
        default: break;
        }
        return;
    }
    set_obj8(g, OBJ_STATE, 4u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    g->y = (uint8_t)g->y;
}

ROUTINE(press_disposer_shot_remove) {
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | obj8(g, OBJ_GROUP));
    if (obj8(g, OBJ_SUB_STATE) != 0u) {
        if (obj8(g, OBJ_PARAM) == 2u) {
            set_ram8(g, 0x1CD91u, 0u);
        }
    } else if (obj8(g, OBJ_PARAM) == 2u) {
        press_disposer_junk_break(g);
    }
    remove_enemy(g);
}

ROUTINE(press_disposer_acid_glob_run) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: press_disposer_acid_glob_fall(g); break;
    case 2u: press_disposer_acid_glob_puddle(g); break;
    default: break;
    }
    step_anim(g);
    hurt_player_on_touch(g);
}

ROUTINE(press_disposer_acid_glob_fall) {
    collide_terrain(g);
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 4u) != 0u) {
        set_obj8(g, 0x34u, 0x78u);
        set_obj8(g, OBJ_STEP, 2u);
        return;
    }
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 2u) != 0u) {
        set_obj16(g, OBJ_X_SPEED, 0u);
    }
    move_brake_both_signed(g);
}

ROUTINE(press_disposer_acid_glob_puddle) {
    collide_terrain(g);
    add_obj8(g, 0x34u, -1);
    if (obj8(g, 0x34u) == 0u) {
        set_obj8(g, OBJ_STATE, 4u);
        set_obj8(g, OBJ_SUB_STATE, 4u);
        return;
    }
    uint8_t index = 0u;
    if ((ram8(g, WRAM_FRAME_COUNTER) & 0x0Fu) != 0u) {
        index = (uint8_t)g->y;
    } else {
        set_ram8(g, 1u, 0u);
        set_ram8(g, 0u, 7u);
        press_disposer_shot_spawn_fume(g);
        press_disposer_shot_spawn_fume(g);
        press_disposer_shot_spawn_fume(g);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(press_disposer_junk_run) {
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | obj8(g, OBJ_GROUP));
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        set_obj8(g, OBJ_STATE, 4u);
        set_obj8(g, OBJ_SUB_STATE, 4u);
        set_obj8(g, 0x3Bu, 2u);
        return;
    }
    uint8_t index = 0u;
    if (obj8(g, 0x37u) != 0u) {
        index = (uint8_t)g->y;
    } else {
        switch (obj8(g, OBJ_STEP)) {
        case 0u: press_disposer_junk_fall(g); break;
        case 2u: press_disposer_junk_block(g); break;
        case 4u: press_disposer_junk_gun(g); break;
        default: break;
        }
        move_brake_both_signed(g);
        take_shot_hits(g);
        if (!g->n) {
            if (!g->z) {
                set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xF1u);
            }
            return;
        }
        index = (uint8_t)g->y;
    }
    press_disposer_junk_break(g);
    g->y = index;
}

ROUTINE(press_disposer_junk_fall) {
    press_disposer_junk_limit_speed(g);
    press_disposer_junk_splash_in_flood(g);
    collide_terrain(g);
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 4u) != 0u) {
        set_obj16(g, OBJ_Y_SPEED, 0u);
        set_obj8(g, OBJ_Y_ACCEL, 0u);
        set_obj8(g, OBJ_STEP, 2u);
        if ((obj8(g, 0x36u) & 0x80u) != 0u) {
            set_obj8(g, 0x34u, 0x3Cu);
            set_obj8(g, OBJ_STEP, 4u);
        }
    }
    hurt_player_on_touch(g);
}

ROUTINE(press_disposer_junk_block) {
    set_obj8(g, OBJ_CONTACT, 0x80u);
    set_a8(g, 0x80u);
    push_player_out(g);
    uint8_t index = 0u;
    if (ram8(g, 0x1CD97u) != 0u) {
        index = (uint8_t)g->y;
    } else {
        collide_terrain(g);
        index = (uint8_t)g->y;
    }
    press_disposer_junk_check_belt_end(g);
    if (!g->n) {
        press_disposer_junk_break(g);
        g->y = index;
        return;
    }
    g->y = index;
    press_disposer_junk_dissolve(g);
    if ((obj8(g, OBJ_CONTACT) & 1u) != 0u) {
        carry_player(g);
    }
}

ROUTINE(press_disposer_junk_gun) {
    press_disposer_junk_dissolve(g);
    uint8_t index_2 = 0u;
    if (ram8(g, 0x1CD97u) != 0u) {
        index_2 = (uint8_t)g->y;
    } else {
        collide_terrain(g);
        uint16_t second = g->y;
        press_disposer_junk_check_belt_end(g);
        if (!g->n) {
            press_disposer_junk_break(g);
            return;
        }
        uint8_t index = 0u;
        if ((obj8(g, 0x36u) & 0x7Fu) == 0u) {
            add_obj8(g, 0x34u, -1);
            if (obj8(g, 0x34u) != 0u) {
                index_2 = second;
                g->y = index_2;
                hurt_player_on_touch(g);
                step_anim(g);
                return;
            }
            start_anim(g, 5u);
            index = (uint8_t)g->y;
        } else {
            if ((obj8(g, 0x36u) & 0x7Fu) != 1u) {
                set_obj8(g, 0x36u, obj8(g, 0x36u) & 0x80u);
                set_obj8(g, 0x34u, 0x3Cu);
                return;
            }
            if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
                if (obj8(g, OBJ_FRAME_FLAGS) != 1u) {
                    index_2 = second;
                } else {
                    press_disposer_junk_spawn_bullet(g);
                    index_2 = second;
                }
                g->y = index_2;
                hurt_player_on_touch(g);
                step_anim(g);
                return;
            }
            start_anim(g, 4u);
            index = (uint8_t)g->y;
        }
        add_obj8(g, 0x36u, 1);
        index_2 = index;
    }
    g->y = index_2;
    hurt_player_on_touch(g);
    step_anim(g);
}

ROUTINE(press_disposer_acid_flood_run) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: press_disposer_acid_flood_open(g); break;
    case 2u: press_disposer_acid_flood_rise(g); break;
    case 4u: press_disposer_acid_flood_cover_floor(g); break;
    case 6u: press_disposer_acid_flood_stay(g); break;
    default: break;
    }
    hurt_player_on_touch(g);
    step_anim(g);
}

ROUTINE(press_disposer_acid_flood_open) {
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        start_anim(g, 0x10u);
        set_obj8(g, 0x34u, 0x60u);
        set_ram8(g, 0x08EDu, 1u);
        set_ram8(g, 0x08F4u, 1u);
        set_obj8(g, OBJ_STEP, 2u);
        g->y = 1u;
        press_disposer_shot_spawn_splash(g);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(press_disposer_acid_flood_rise) {
    uint16_t second = g->y;
    press_disposer_acid_flood_raise_layer(g);
    play_sound_centred(g, 0x42u);
    add_obj8(g, 0x34u, -1);
    uint8_t index = 0u;
    if (obj8(g, 0x34u) != 0u) {
        index = second;
    } else {
        start_anim(g, 0x11u);
        set_obj8(g, OBJ_STEP, 4u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(press_disposer_acid_flood_cover_floor) {
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u) {
        set_ram8(g, 0x1CD97u, 1u);
        set_obj8(g, OBJ_LAYER, 0x0Cu);
        set_obj16(g, OBJ_X, ram16(g, WRAM_CAMERA_X) + 0x0080u);
        set_obj16(g, OBJ_Y, ram16(g, WRAM_CAMERA_Y) + 0x00B8u);
        set_obj16(g, OBJ_HITBOX, (uint16_t)PRESS_DISPOSER_ACID_FLOOD_COVER_FLOOR_DATA);
        set_obj8(g, 0x3Bu, 2u);
        set_obj8(g, OBJ_STEP, 6u);
    }
}

ROUTINE(press_disposer_acid_flood_stay) {
    (void)g;
}

ROUTINE(press_disposer_junk_bullet_fly) {
    move_object(g);
    if (obj8(g, OBJ_VISIBLE) != 0u) {
        hurt_player_on_touch(g);
        draw_on_screen(g);
        return;
    }
    set_obj8(g, OBJ_STATE, 4u);
    set_obj8(g, OBJ_SUB_STATE, 4u);
    set_obj8(g, 0x3Bu, 2u);
}

ROUTINE(press_disposer_acid_glob_aim) {
    set_obj8(g, OBJ_Y_ACCEL, 0x40u);
    set_obj8(g, OBJ_X_ACCEL, 0u);
    set_obj16(g, OBJ_X_SPEED, 0u);
    uint16_t value_3 = (obj16(g, OBJ_X) - ram16(g, WRAM_PLAYER_X)) << 3;
    uint16_t value = 0u;
    if (((obj16(g, OBJ_X) - ram16(g, WRAM_PLAYER_X)) & 0x1000u) != 0u) {
        value = value_3;
    } else {
        uint16_t value_2 = 0u - value_3;
        value = value_2;
    }
    set_obj16(g, OBJ_X_SPEED, value);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    g->a = value;
}

ROUTINE(press_disposer_junk_limit_speed) {
    if ((int16_t)(obj16(g, OBJ_Y_SPEED) - 0x0300u) >= 0) {
        set_obj16(g, OBJ_Y_SPEED, 0xFD00u);
        set_obj8(g, OBJ_Y_ACCEL, 0u);
    }
}

ROUTINE(press_disposer_shot_spawn_fume) {
    find_effect_slot(g);
    uint16_t slot = g->x;
    if (g->z) {
        set_near8(g, slot, near8(g, slot) + 1u);
        set_near8(g, slot + OBJ_TYPE, 0x10u);
        set_near8(g, slot + OBJ_STATE, 1u);
        set_near8(g, slot + OBJ_SUB_STATE, 0x10u);
        set_near8(g, slot + OBJ_STEP, 0u);
        set_near8(g, slot + OBJ_TILE_BASE, 0u);
        set_near8(g, slot + OBJ_ATTR, 0x24u);
        set_near8(g, slot + OBJ_SPRITE_SET, 0x17u);
        set_near8(g, slot + OBJ_LAYER, 2u);
        random(g);
        set_near16(g, slot + OBJ_X, (((high_byte(g->a) << 8) | ram8(g, WRAM_RANDOM_SEED + 1u)) & ram16(g, 0u)) + obj16(g, OBJ_X));
        set_near16(g, slot + OBJ_Y, obj16(g, OBJ_Y));
        set_near16(g, slot + OBJ_Y_SPEED, 0x0100u);
        set_near16(g, slot + OBJ_X_SPEED, 0u);
        uint16_t own_page = g->dp;
        g->dp = slot;
        g->a = (high_byte(slot) << 8) | 0u;
        set_anim(g);
        g->dp = own_page;
    }
}

ROUTINE(press_disposer_shot_spawn_splash) {
    uint16_t second = g->y;
    find_effect_slot(g);
    uint16_t index = 0u;
    if (!g->z) {
        index = second;
    } else {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x2Fu);
        set_near8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
        set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
        set_near8(g, g->x + OBJ_ATTR, 0x3Bu);
        set_near8(g, g->x + OBJ_PARAM, second);
        set_near8(g, g->x + OBJ_X_ACCEL, rom8(g, PRESS_DISPOSER_SHOT_SPAWN_SPLASH_X_ACCEL + second));
        set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X) - rom16(g, PRESS_DISPOSER_SHOT_SPAWN_SPLASH_DATA + (uint16_t)(near8(g, g->x + OBJ_PARAM) << 1)));
        set_near16(g, g->x + OBJ_Y, ram16(g, WRAM_CAMERA_Y) + 0x00B0u);
        set_near16(g, g->x + OBJ_Y_SPEED, g->dp);
        play_sound_centred(g, 0x42u);
        index = (uint8_t)((uint8_t)second << 1);
    }
    g->y = (uint8_t)index;
}

ROUTINE(press_disposer_junk_spawn_bullet) {
    uint16_t second = g->y;
    find_enemy_shot_slot(g);
    uint16_t index = 0u;
    if (!g->z) {
        index = second;
    } else {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x1Bu);
        set_near8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
        set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
        set_near8(g, g->x + OBJ_ATTR, obj8(g, OBJ_GROUP));
        set_near8(g, g->x + OBJ_PARAM, 6u);
        set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X) - 8u);
        set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y));
        play_sound_centred(g, 0x2Eu);
        index = (uint8_t)second;
    }
    g->y = (uint8_t)index;
}

ROUTINE(press_disposer_junk_spawn_debris) {
    set_ram8(g, 0u, 2u);
    set_ram8(g, 1u, 0x2Bu);
    set_a8(g, 7u);
    spawn_debris_piece(g);
    set_a8(g, 8u);
    spawn_debris_piece(g);
    set_a8(g, 9u);
    spawn_debris_piece(g);
    set_a8(g, 0x0Au);
    spawn_debris_piece(g);
}

ROUTINE(press_disposer_junk_break) {
    set_ram8(g, 0x1CD91u, 0u);
    set_obj8(g, OBJ_STATE, 4u);
    set_obj8(g, OBJ_SUB_STATE, 4u);
    set_obj8(g, 0x3Bu, 2u);
    press_disposer_junk_spawn_debris(g);
}

ROUTINE(press_disposer_junk_pick_kind) {
    random(g);
    if (((uint8_t)g->a & 1u) == 0u) {
        set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xBFu);
        set_obj8(g, 0x36u, 0x80u);
        start_anim(g, 4u);
        set_obj16(g, OBJ_HITBOX, (uint16_t)PRESS_DISPOSER_JUNK_PICK_KIND_DATA_2);
        return;
    }
    random(g);
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | ((uint8_t)g->a & 0xC0u));
    set_obj8(g, 0x36u, 0u);
    start_anim(g, 6u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)PRESS_DISPOSER_JUNK_PICK_KIND_DATA);
}

ROUTINE(press_disposer_junk_check_belt_end) {
    g->a = obj16(g, OBJ_X) - ram16(g, WRAM_CAMERA_X);
    g->n = (int16_t)(g->a - 0x00E8u) < 0;
}

ROUTINE(press_disposer_junk_dissolve) {
    uint8_t index = 0u;
    if (ram8(g, 0x1CD97u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        add_obj16(g, OBJ_Y, 1);
        set_ram16(g, 0u, 0x000Fu);
        if ((ram8(g, WRAM_TASK_FRAMES) & 0x0Fu) != 0u) {
            index = (uint8_t)g->y;
        } else {
            press_disposer_shot_spawn_fume(g);
            press_disposer_shot_spawn_fume(g);
            press_disposer_shot_spawn_fume(g);
            index = (uint8_t)g->y;
        }
    }
    g->y = index;
}

ROUTINE(press_disposer_acid_flood_raise_layer) {
    uint16_t value = 0u;
    if ((int16_t)(ram16(g, 0x1CD9Au) - 0x0150u) >= 0) {
        value = ram16(g, 0x1CD9Au);
    } else {
        add_ram16(g, 0x1CD9Au, 1);
        set_ram16(g, WRAM_BG3_Y, ram16(g, 0x1CD9Au));
        value = ram16(g, 0x1CD9Au);
    }
    g->a = value;
}

ROUTINE(press_disposer_junk_splash_in_flood) {
    uint8_t index = 0u;
    if (ram8(g, 0x1CD97u) == 0u) {
        index = (uint8_t)g->y;
    } else if (((uint16_t)(obj8(g, OBJ_Y) - 0x00A8u) & 0x8000u) != 0u) {
        index = (uint8_t)g->y;
    } else {
        g->y = 0u;
        press_disposer_shot_spawn_splash(g);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(press_disposer_acid_flood_spawn_nozzle) {
    uint16_t second = g->y;
    find_effect_slot(g);
    if (g->z) {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x16u);
        set_near8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
        set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
        set_near8(g, g->x + OBJ_ATTR, obj8(g, OBJ_GROUP));
        set_near8(g, g->x + OBJ_PARAM, 0x14u);
        set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X));
        set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y) + 0x003Au);
        set_near16(g, g->x + OBJ_Y_ACCEL, g->dp);
    }
    g->y = (uint8_t)second;
}
