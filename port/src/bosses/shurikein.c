#include "helpers.h"

ROUTINE(update_shurikein) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: shurikein_start(g); break;
    case 2u: shurikein_run(g); break;
    case 4u: shurikein_defeat(g); break;
    case 6u: shurikein_caught(g); break;
    case 8u: shurikein_resume(g); break;
    case 0x0Au: shurikein_stunned(g); break;
    default: break;
    }
}

ROUTINE(shurikein_caught) {
    if ((obj8(g, 0x33u) & 0x80u) == 0u) {
        add_obj8(g, OBJ_INVULNERABLE, -1);
        if (obj8(g, OBJ_INVULNERABLE) != 0u) {
            shurikein_run(g);
            return;
        }
    }
    run_gravity_well_catch(g);
}

ROUTINE(shurikein_resume) {
    set_obj8(g, OBJ_SUB_STATE, 2u);
    shurikein_run(g);
}

ROUTINE(shurikein_stunned) {
    run_enemy_stun_undrawn(g);
    if (obj8(g, OBJ_STATE) != 4u) {
        shurikein_run(g);
        return;
    }
    set_obj8(g, OBJ_STATE, 4u);
    set_ram8(g, 0x0890u, 0xF0u);
    hurt_player_on_touch(g);
    shurikein_blink(g);
    shurikein_turn_picture(g);
    shurikein_draw_picture(g);
    shurikein_place_picture(g);
}

ROUTINE(shurikein_unused_return) {
    (void)g;
}

ROUTINE(shurikein_start) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: shurikein_start_clear(g); break;
    case 2u: shurikein_start_place(g); break;
    case 4u: shurikein_start_load_picture(g); break;
    case 6u: shurikein_start_show(g); break;
    default: break;
    }
}

ROUTINE(shurikein_start_clear) {
    uint8_t index = 0x26u;
    do {
        set_ram16(g, WRAM_FADE_PALETTE + index, 0u);
        index = index - 2u;
    } while ((index & 0x80u) == 0u);
    set_obj8(g, OBJ_SUB_STATE, 2u);
}

ROUTINE(shurikein_start_place) {
    if ((ram8(g, WRAM_PLAYER_TERRAIN_TOUCH) & 4u) == 0u) {
        return;
    }
    set_obj8(g, OBJ_HITBOX, 0xE3u);
    set_obj8(g, OBJ_HITBOX + 1u, 0xCDu);
    set_ram8(g, 0x08A2u, obj8(g, OBJ_X));
    add_obj8(g, OBJ_Y, -8);
    set_ram8(g, 0x08A3u, obj8(g, OBJ_Y));
    set_ram8(g, WRAM_MAIN_LAYERS, 0x13u);
    set_obj8(g, OBJ_VISIBLE, 1u);
    set_obj8(g, OBJ_ATTR, 0u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    set_obj8(g, OBJ_HEALTH, 0x12u);
    set_ram8(g, 0x08A1u, 0x12u);
    set_ram8(g, WRAM_FADE_PALETTE + 4u, 9u);
    set_obj8(g, OBJ_DAMAGE, 3u);
    set_obj8(g, OBJ_WEAKNESS, 0x18u);
    set_ram16(g, WRAM_PALETTE + 2u, rom16(g, SHURIKEIN_START_PLACE_PALETTE));
    set_ram16(g, WRAM_PALETTE + 4u, rom16(g, SHURIKEIN_START_PLACE_PALETTE_2));
    set_ram16(g, WRAM_PALETTE + 6u, rom16(g, SHURIKEIN_START_PLACE_PALETTE_3));
    set_ram8(g, WRAM_MESSAGE_FLAGS + 2u, 0xFFu);
    set_ram8(g, WRAM_FADE_PALETTE + 2u, rom8(g, SHURIKEIN_START_PLACE_FADE_PALETTE));
    set_ram8(g, WRAM_FADE_PALETTE + 3u, rom8(g, SHURIKEIN_START_PLACE_FADE_PALETTE));
    g->y = 0x00A2u;
    queue_uploads_long(g);
    set_ram8(g, WRAM_BG_MODE, 9u);
    set_ram8(g, WRAM_BG3_MAP, 9u);
    set_ram8(g, WRAM_MAIN_LAYERS, 0x13u);
    set_obj8(g, 0x3Du, 0u);
    set_obj8(g, 0x3Eu, 0u);
    set_obj8(g, 0x3Fu, 0u);
    set_obj8(g, OBJ_LAYER, 0u);
    set_obj8(g, 0x3Cu, 1u);
    set_obj8(g, 0x3Au, 0x3Cu);
    set_obj8(g, OBJ_SUB_STATE, 4u);
}

ROUTINE(shurikein_start_load_picture) {
    add_obj8(g, 0x3Au, -1);
    uint8_t index = 0u;
    if (obj8(g, 0x3Au) != 0u) {
        index = (uint8_t)g->y;
    } else {
        g->y = 0x00A4u;
        queue_uploads_long(g);
        set_obj8(g, OBJ_SUB_STATE, 6u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(shurikein_start_show) {
    shurikein_draw_picture(g);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
}

ROUTINE(shurikein_run) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: shurikein_intro(g); break;
    case 2u: shurikein_spin_up(g); break;
    case 4u: shurikein_circle_room(g); break;
    case 6u: shurikein_floor_dash(g); break;
    case 8u: shurikein_bounce(g); break;
    default: break;
    }
    if (obj8(g, OBJ_INVULNERABLE) != 0u) {
        add_obj8(g, OBJ_INVULNERABLE, -1);
    }
    uint8_t index = 0u;
    uint8_t index_2 = 0u;
    if (obj8(g, OBJ_HEALTH) == 0u) {
        index = (uint8_t)g->y;
    } else {
        take_shot_hits(g);
        if (!g->n) {
            if (g->z) {
                index_2 = (uint8_t)g->y;
            } else {
                set_obj8(g, OBJ_WEAKNESS, 1u);
                set_ram8(g, WRAM_FADE_PALETTE + 15u, 0x3Cu);
                index_2 = (uint8_t)g->y;
            }
            g->y = index_2;
            hurt_player_on_touch(g);
            shurikein_blink(g);
            shurikein_turn_picture(g);
            shurikein_draw_picture(g);
            shurikein_place_picture(g);
            return;
        }
        index = (uint8_t)g->y;
    }
    set_obj8(g, OBJ_STATE, 4u);
    set_ram8(g, 0x0890u, 0xF0u);
    index_2 = index;
    g->y = index_2;
    hurt_player_on_touch(g);
    shurikein_blink(g);
    shurikein_turn_picture(g);
    shurikein_draw_picture(g);
    shurikein_place_picture(g);
}

ROUTINE(shurikein_intro) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: shurikein_intro_grow(g); break;
    case 2u: shurikein_intro_finish_turn(g); break;
    case 4u: shurikein_intro_wait(g); break;
    default: break;
    }
}

ROUTINE(shurikein_intro_grow) {
    set_obj8(g, 0x3Fu, (obj8(g, 0x3Fu) + 3u) & 0x7Fu);
    uint8_t value = 0u;
    if ((uint8_t)(ram8(g, WRAM_FADE_PALETTE) + 1u) < 0x30u) {
        value = ram8(g, WRAM_FADE_PALETTE) + 1u;
    } else {
        set_obj8(g, OBJ_STEP, 2u);
        value = 0x30u;
    }
    set_ram8(g, WRAM_FADE_PALETTE, value);
}

ROUTINE(shurikein_intro_finish_turn) {
    add_obj8(g, 0x3Fu, 3);
    if (obj8(g, 0x3Fu) >= 0x80u) {
        set_obj8(g, 0x3Fu, 0u);
        set_obj8(g, OBJ_STEP, 4u);
        set_obj8(g, 0x3Au, 0x78u);
    }
}

ROUTINE(shurikein_intro_wait) {
    add_obj8(g, 0x3Au, -1);
    if (obj8(g, 0x3Au) != 0u) {
        return;
    }
    player_end_scene_wait(g);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    set_obj8(g, OBJ_SUB_STATE, 2u);
    set_obj8(g, OBJ_STEP, 0u);
}

ROUTINE(shurikein_spin_up) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: shurikein_spin_up_begin(g); break;
    case 2u: shurikein_spin_up_faster(g); break;
    default: break;
    }
}

ROUTINE(shurikein_spin_up_begin) {
    uint8_t value = 0u;
    if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
        value = 1u;
    } else {
        value = 0xFFu;
    }
    set_ram8(g, WRAM_FADE_PALETTE + 13u, value);
    set_ram8(g, WRAM_FADE_PALETTE + 14u, value);
    set_ram8(g, 0x0891u, 3u);
    set_ram8(g, 0x0892u, 0x14u);
    set_obj8(g, OBJ_STEP, 2u);
}

ROUTINE(shurikein_spin_up_faster) {
    add_ram8(g, 0x0892u, -1);
    if (ram8(g, 0x0892u) == 0u) {
        set_ram8(g, WRAM_FADE_PALETTE + 13u, ram8(g, WRAM_FADE_PALETTE + 13u) + ram8(g, WRAM_FADE_PALETTE + 14u));
        set_ram8(g, 0x0892u, 0x14u);
        add_ram8(g, 0x0891u, -1);
        if (ram8(g, 0x0891u) == 0u) {
            set_obj8(g, OBJ_SUB_STATE, 6u);
            set_obj8(g, OBJ_STEP, 0u);
        }
    }
    set_ram8(g, WRAM_FADE_PALETTE + 10u, 1u);
}

ROUTINE(shurikein_circle_room) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: shurikein_circle_room_slow_spin(g); break;
    case 2u: shurikein_circle_room_speed_spin(g); break;
    case 4u: shurikein_circle_room_left(g); break;
    case 6u: shurikein_circle_room_up(g); break;
    case 8u: shurikein_circle_room_right(g); break;
    case 0x0Au: shurikein_circle_room_down(g); break;
    default: break;
    }
    set_ram8(g, WRAM_FADE_PALETTE + 10u, 1u);
}

ROUTINE(shurikein_circle_room_slow_spin) {
    set_ram8(g, WRAM_FADE_PALETTE + 10u, 1u);
    if (ram8(g, 0x0892u) != 0u) {
        add_ram8(g, 0x0892u, -1);
        return;
    }
    if (ram8(g, WRAM_FADE_PALETTE + 13u) == 1u) {
        set_obj8(g, OBJ_STEP, 2u);
        set_ram8(g, 0x0892u, 0x14u);
        return;
    }
    set_ram8(g, WRAM_FADE_PALETTE + 13u, ram8(g, WRAM_FADE_PALETTE + 13u) - ram8(g, WRAM_FADE_PALETTE + 14u));
    set_ram8(g, 0x0892u, 0x14u);
}

ROUTINE(shurikein_circle_room_speed_spin) {
    set_ram8(g, WRAM_FADE_PALETTE + 10u, 1u);
    if (ram8(g, 0x0892u) != 0u) {
        add_ram8(g, 0x0892u, -1);
        return;
    }
    if (ram8(g, WRAM_FADE_PALETTE + 13u) == 8u) {
        set_obj8(g, OBJ_STEP, 4u);
        return;
    }
    set_ram8(g, WRAM_FADE_PALETTE + 13u, ram8(g, WRAM_FADE_PALETTE + 13u) + ram8(g, WRAM_FADE_PALETTE + 14u));
    set_ram8(g, 0x0892u, 0x14u);
}

ROUTINE(shurikein_circle_room_left) {
    add_obj8(g, OBJ_X, -3);
    if (0x2Cu >= obj8(g, OBJ_X)) {
        set_obj8(g, OBJ_X, 0x2Cu);
        set_obj8(g, OBJ_STEP, 6u);
    }
}

ROUTINE(shurikein_circle_room_up) {
    add_obj8(g, OBJ_Y, -3);
    if (0x2Cu >= obj8(g, OBJ_Y)) {
        set_obj8(g, OBJ_Y, 0x2Cu);
        set_obj8(g, OBJ_STEP, 8u);
    }
}

ROUTINE(shurikein_circle_room_right) {
    add_obj8(g, OBJ_X, 3);
    if (0xD8u < obj8(g, OBJ_X)) {
        set_obj8(g, OBJ_X, 0xD8u);
        set_obj8(g, OBJ_STEP, 0x0Au);
    }
}

ROUTINE(shurikein_circle_room_down) {
    add_obj8(g, OBJ_Y, 3);
    if (0x98u < obj8(g, OBJ_Y)) {
        set_obj8(g, OBJ_Y, 0x98u);
        set_obj8(g, OBJ_STEP, 0u);
        set_obj8(g, OBJ_SUB_STATE, 8u);
    }
}

ROUTINE(shurikein_floor_dash) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: shurikein_floor_dash_begin(g); break;
    case 2u: shurikein_floor_dash_run(g); break;
    case 4u: shurikein_floor_dash_hop(g); break;
    default: break;
    }
    set_ram8(g, WRAM_FADE_PALETTE + 10u, 1u);
}

ROUTINE(shurikein_floor_dash_begin) {
    set_obj8(g, OBJ_X_SPEED + 1u, 0xFCu);
    set_obj8(g, OBJ_X_SPEED, 0u);
    set_obj8(g, OBJ_Y_SPEED, 0u);
    set_obj8(g, OBJ_Y_SPEED + 1u, 0u);
    set_obj8(g, OBJ_Y_ACCEL, 0u);
    set_obj8(g, OBJ_STEP, 2u);
    set_ram8(g, 0x08A1u, obj8(g, OBJ_HEALTH));
    shurikein_floor_dash_run(g);
}

ROUTINE(shurikein_floor_dash_run) {
    move_brake_both(g);
    collide_terrain(g);
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 3u) != 0u) {
        shurikein_turn_at_wall(g);
    }
    if (obj8(g, OBJ_HEALTH) != ram8(g, 0x08A1u)) {
        if ((obj8(g, OBJ_TERRAIN_TOUCH) & 4u) != 0u) {
            set_obj8(g, OBJ_Y_SPEED + 1u, 6u);
            set_obj8(g, OBJ_Y_SPEED, 0u);
            set_obj8(g, OBJ_Y_ACCEL, 0x40u);
            set_ram8(g, 0x08A1u, obj8(g, OBJ_HEALTH) & 0x7Fu);
            set_obj8(g, OBJ_FLOOR_SNAP_OFF, 1u);
            set_obj8(g, OBJ_STEP, 4u);
            return;
        }
        set_ram8(g, 0x08A1u, obj8(g, OBJ_HEALTH) & 0x7Fu);
    }
    if (ram8(g, 0x0898u) == 8u) {
        set_ram8(g, 0x0898u, 0u);
        set_obj8(g, OBJ_STEP, 0u);
        set_obj8(g, OBJ_SUB_STATE, 4u);
    }
}

ROUTINE(shurikein_floor_dash_hop) {
    move_brake_both(g);
    collide_terrain(g);
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 3u) != 0u && (obj8(g, OBJ_TERRAIN_TOUCH) & 4u) == 0u) {
        shurikein_turn_at_wall(g);
    }
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 4u) != 0u) {
        set_obj8(g, OBJ_Y_SPEED, 0u);
        set_obj8(g, OBJ_Y_SPEED + 1u, 0u);
        set_obj8(g, OBJ_Y_ACCEL, 0u);
        set_obj8(g, OBJ_STEP, 2u);
    }
}

ROUTINE(shurikein_turn_at_wall) {
    add_ram8(g, 0x0898u, 1);
    set_ram8(g, WRAM_FADE_PALETTE + 13u, 0u - ram8(g, WRAM_FADE_PALETTE + 13u));
    set_obj16(g, OBJ_X_SPEED, 0u - obj16(g, OBJ_X_SPEED));
}

ROUTINE(shurikein_bounce) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: shurikein_bounce_choose(g); break;
    case 2u: shurikein_bounce_spin_up(g); break;
    case 4u: shurikein_bounce_jump(g); break;
    case 6u: shurikein_bounce_fly(g); break;
    case 8u: shurikein_bounce_end(g); break;
    default: break;
    }
}

ROUTINE(shurikein_bounce_choose) {
    set_ram8(g, WRAM_FADE_PALETTE + 10u, 1u);
    if (ram8(g, 0x0892u) != 0u) {
        add_ram8(g, 0x0892u, -1);
        return;
    }
    if (ram8(g, WRAM_FADE_PALETTE + 13u) != 1u) {
        set_ram8(g, WRAM_FADE_PALETTE + 13u, ram8(g, WRAM_FADE_PALETTE + 13u) - ram8(g, WRAM_FADE_PALETTE + 14u));
        set_ram8(g, 0x0892u, 0x14u);
        return;
    }
    if ((obj8(g, 0x3Fu) & 0x1Fu) != 0u) {
        return;
    }
    if ((obj8(g, OBJ_HEALTH) & 0x1Fu) >= ram8(g, WRAM_FADE_PALETTE + 4u)) {
        set_obj8(g, OBJ_SUB_STATE, 2u);
        set_obj8(g, OBJ_STEP, 0u);
        return;
    }
    set_obj8(g, OBJ_STEP, 2u);
    set_obj8(g, 0x3Fu, 0u);
    set_ram8(g, WRAM_FADE_PALETTE + 10u, 0u);
    set_ram8(g, WRAM_FADE_PALETTE + 11u, 1u);
    set_ram8(g, WRAM_FADE_PALETTE + 14u, 1u);
    set_ram8(g, 0x0892u, 0x14u);
}

ROUTINE(shurikein_bounce_spin_up) {
    add_ram8(g, 0x0892u, -1);
    if (ram8(g, 0x0892u) == 0u) {
        set_ram8(g, 0x0892u, 0x14u);
        set_ram8(g, WRAM_FADE_PALETTE + 12u, ram8(g, WRAM_FADE_PALETTE + 12u) + ram8(g, WRAM_FADE_PALETTE + 14u));
        if (ram8(g, WRAM_FADE_PALETTE + 12u) == 8u) {
            set_obj8(g, OBJ_STEP, 4u);
            set_ram8(g, 0x089Fu, 0u);
            set_obj8(g, OBJ_X_SPEED + 1u, 0xFEu);
            set_obj8(g, OBJ_X_SPEED, 0u);
        }
    }
    set_ram8(g, WRAM_FADE_PALETTE + 9u, 1u);
}

ROUTINE(shurikein_bounce_jump) {
    set_ram8(g, WRAM_FADE_PALETTE + 9u, 1u);
    set_obj8(g, OBJ_Y_SPEED + 1u, rom8(g, SHURIKEIN_BOUNCE_JUMP_DATA + ram8(g, 0x089Fu)));
    set_obj8(g, OBJ_Y_SPEED, 0u);
    set_obj8(g, OBJ_Y_ACCEL, 0x40u);
    set_obj8(g, OBJ_STEP, 6u);
    shurikein_bounce_fly(g);
}

ROUTINE(shurikein_bounce_fly) {
    set_ram8(g, WRAM_FADE_PALETTE + 9u, 1u);
    move_brake_both(g);
    collide_terrain(g);
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 3u) != 0u && (obj8(g, OBJ_TERRAIN_TOUCH) & 4u) == 0u) {
        shurikein_turn_at_wall(g);
    }
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 4u) != 0u) {
        add_ram8(g, 0x089Fu, 1);
        if (ram8(g, 0x089Fu) == 8u) {
            set_obj8(g, OBJ_STEP, 8u);
            return;
        }
        set_obj8(g, OBJ_STEP, 4u);
    }
}

ROUTINE(shurikein_bounce_end) {
    set_ram8(g, WRAM_FADE_PALETTE + 9u, 1u);
    if (ram8(g, 0x0892u) != 0u) {
        add_ram8(g, 0x0892u, -1);
        return;
    }
    if (ram8(g, WRAM_FADE_PALETTE + 12u) != 1u) {
        set_ram8(g, WRAM_FADE_PALETTE + 12u, ram8(g, WRAM_FADE_PALETTE + 12u) - ram8(g, WRAM_FADE_PALETTE + 14u));
        set_ram8(g, 0x0892u, 0x14u);
        return;
    }
    if ((obj8(g, 0x3Eu) & 0x3Fu) != 0u) {
        return;
    }
    set_obj8(g, OBJ_SUB_STATE, 2u);
    set_obj8(g, OBJ_STEP, 0u);
    set_obj8(g, 0x3Eu, 0u);
    set_ram8(g, WRAM_FADE_PALETTE + 9u, 0u);
}

ROUTINE(shurikein_defeat) {
    show_layer_3_at_object(g);
    if ((ram8(g, WRAM_MAIN_LAYERS) & 4u) != 0u && (ram8(g, WRAM_TASK_FRAMES) & 2u) != 0u) {
        set_ram8(g, WRAM_MAIN_LAYERS, 0x13u);
    }
    set_ram16(g, 0u, 0xFFF0u);
    set_ram16(g, 2u, 0xFFF0u);
    set_ram16(g, 4u, 0x0020u);
    set_ram16(g, 6u, 0x0020u);
    set_ram16(g, 8u, 7u);
    spawn_random_explosions(g);
    add_ram8(g, 0x0890u, -1);
    if (ram8(g, 0x0890u) != 0u) {
        return;
    }
    set_ram8(g, WRAM_MAIN_LAYERS, 0x13u);
    set_a8(g, 1u);
    drop_random_item(g);
    set_ram8(g, WRAM_MESSAGE_FLAGS + 1u, ram8(g, WRAM_MESSAGE_FLAGS + 1u) & 0xFEu);
    set_ram8(g, WRAM_MESSAGE_FLAGS + 2u, 0u);
    remove_object(g);
}

ROUTINE(shurikein_turn_picture) {
    if (ram8(g, WRAM_FADE_PALETTE + 8u) != 0u) {
        add_ram8(g, WRAM_FADE_PALETTE + 8u, -1);
        set_obj8(g, 0x3Du, obj8(g, 0x3Du) + ram8(g, WRAM_FADE_PALETTE + 11u));
    }
    if (ram8(g, WRAM_FADE_PALETTE + 9u) != 0u) {
        add_ram8(g, WRAM_FADE_PALETTE + 9u, -1);
        set_obj8(g, 0x3Eu, obj8(g, 0x3Eu) + ram8(g, WRAM_FADE_PALETTE + 12u));
    }
    if (ram8(g, WRAM_FADE_PALETTE + 10u) != 0u) {
        add_ram8(g, WRAM_FADE_PALETTE + 10u, -1);
        set_obj8(g, 0x3Fu, obj8(g, 0x3Fu) + ram8(g, WRAM_FADE_PALETTE + 13u));
    }
}

ROUTINE(shurikein_draw_picture) {
    set_ram8(g, WRAM_PICTURE_DRAWING, 8u);
    set_ram8(g, WRAM_PICTURE_DRAWING + 1u, obj8(g, 0x3Du));
    set_ram8(g, WRAM_PICTURE_DRAWING + 2u, obj8(g, 0x3Eu));
    set_ram8(g, WRAM_PICTURE_DRAWING + 3u, obj8(g, 0x3Fu));
    set_ram8(g, WRAM_PICTURE_DRAWING + 4u, ram8(g, WRAM_FADE_PALETTE));
    set_ram8(g, WRAM_PICTURE_DRAWING + 5u, ram8(g, WRAM_FADE_PALETTE + 1u));
    set_ram8(g, WRAM_PICTURE_DRAWING + 6u, 0x10u);
    set_ram8(g, WRAM_PICTURE_DRAWING + 7u, ram8(g, WRAM_FADE_PALETTE + 3u));
    set_ram8(g, WRAM_BIG_UPLOAD_VRAM, 0u);
    set_ram8(g, WRAM_BIG_UPLOAD_VRAM + 1u, 0u);
    add_ram8(g, WRAM_PICTURE_QUEUE_SIZE, 8);
}

ROUTINE(shurikein_blink) {
    if (ram8(g, WRAM_FADE_PALETTE + 15u) == 0u) {
        set_obj8(g, OBJ_WEAKNESS, 0x18u);
        return;
    }
    add_ram8(g, WRAM_FADE_PALETTE + 15u, -1);
    set_ram16(g, WRAM_PALETTE + 2u, rom16(g, SHURIKEIN_START_PLACE_PALETTE + (uint8_t)((ram8(g, WRAM_FADE_PALETTE + 15u) & 2u) << 2)));
    set_ram16(g, WRAM_PALETTE + 4u, rom16(g, SHURIKEIN_START_PLACE_PALETTE_2 + (uint8_t)((ram8(g, WRAM_FADE_PALETTE + 15u) & 2u) << 2)));
    set_ram16(g, WRAM_PALETTE + 6u, rom16(g, SHURIKEIN_START_PLACE_PALETTE_3 + (uint8_t)((ram8(g, WRAM_FADE_PALETTE + 15u) & 2u) << 2)));
    set_ram8(g, WRAM_PALETTE_DIRTY, 1u);
}

ROUTINE(shurikein_place_picture) {
    if (obj8(g, 0x3Cu) == 0u) {
        set_ram8(g, WRAM_MAIN_LAYERS, 0x13u);
        return;
    }
    show_layer_3_at_object(g);
}
