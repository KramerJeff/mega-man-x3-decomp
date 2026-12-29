#include "helpers.h"

ROUTINE(update_powered_lift_debris) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: powered_lift_debris_start(g); break;
    case 2u: powered_lift_debris_run(g); break;
    case 4u: powered_lift_debris_remove(g); break;
    case 6u: powered_lift_debris_caught(g); break;
    case 8u: powered_lift_debris_end_after_hit(g); break;
    case 0x0Au: powered_lift_debris_stunned(g); break;
    default: break;
    }
}

ROUTINE(powered_lift_debris_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_STEP, 0u);
    switch ((uint8_t)(obj8(g, OBJ_PARAM) << 1)) {
    case 0u: powered_lift_debris_maker_start(g); break;
    case 2u: powered_lift_debris_piece_start(g); break;
    default: break;
    }
}

ROUTINE(powered_lift_debris_maker_start) {
    set_obj8(g, 0x34u, 1u);
    set_obj8(g, OBJ_ACTIVE, obj8(g, OBJ_ACTIVE) | 0x40u);
    set_obj8(g, OBJ_WEAKNESS, 1u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
}

ROUTINE(powered_lift_debris_piece_start) {
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj8(g, OBJ_HEALTH, 3u);
    set_obj8(g, OBJ_DAMAGE, 1u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    set_obj8(g, OBJ_WEAKNESS, 3u);
    set_obj16(g, OBJ_Y_SPEED, 0xFC00u);
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)POWERED_LIFT_DEBRIS_PIECE_START_DATA);
    set_obj8(g, OBJ_X_ACCEL, 0u);
    set_obj8(g, OBJ_Y_ACCEL, 0u);
    set_obj8(g, OBJ_SUB_STATE, 2u);
    powered_lift_debris_pick_picture(g);
}

ROUTINE(powered_lift_debris_caught) {
    if (obj8(g, OBJ_PARAM) == 0u) {
        set_obj8(g, OBJ_STATE, 2u);
        powered_lift_debris_run(g);
        return;
    }
    if ((obj8(g, 0x33u) & 0x80u) == 0u) {
        add_obj8(g, OBJ_INVULNERABLE, -1);
        if (obj8(g, OBJ_INVULNERABLE) != 0u) {
            powered_lift_debris_run(g);
            return;
        }
    }
    run_gravity_well_catch(g);
}

ROUTINE(powered_lift_debris_end_after_hit) {
    set_obj8(g, OBJ_STATE, 4u);
    powered_lift_debris_run(g);
}

ROUTINE(powered_lift_debris_stunned) {
    run_enemy_stun(g);
}

ROUTINE(powered_lift_debris_run) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: powered_lift_debris_maker_run(g); break;
    case 2u: powered_lift_debris_piece_fall(g); break;
    default: break;
    }
}

ROUTINE(powered_lift_debris_remove) {
    if (obj8(g, OBJ_SUB_STATE) == 0u) {
        set_ram8(g, 0u, 2u);
        set_ram8(g, 1u, 0x2Du);
        set_a8(g, 2u);
        spawn_debris_piece(g);
        set_a8(g, 3u);
        spawn_debris_piece(g);
        set_a8(g, 6u);
        spawn_debris_piece(g);
        set_a8(g, 7u);
        spawn_debris_piece(g);
        if (obj8(g, OBJ_STEP) != 0u) {
            spawn_explosion(g);
        }
    }
    remove_enemy(g);
}

ROUTINE(powered_lift_debris_maker_run) {
    add_obj8(g, 0x34u, -1);
    uint8_t index = 0u;
    if (obj8(g, 0x34u) != 0u) {
        index = (uint8_t)g->y;
    } else {
        powered_lift_debris_check_player_in_shaft(g);
        if (g->z) {
            powered_lift_debris_spawn_piece(g);
            powered_lift_debris_pick_wait(g);
            return;
        }
        add_obj8(g, 0x34u, 1);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(powered_lift_debris_piece_fall) {
    draw_on_screen(g);
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        set_obj8(g, OBJ_STATE, 4u);
        set_obj8(g, OBJ_SUB_STATE, 4u);
        return;
    }
    move_object(g);
    hurt_player_on_touch(g);
    uint8_t index = 0u;
    uint8_t index_2 = 0u;
    uint8_t index_3 = 0u;
    if (g->z) {
        take_shot_hits(g);
        uint16_t second = g->y;
        if (!g->z) {
            set_obj8(g, OBJ_STEP, 1u);
            index_2 = (uint8_t)g->y;
            set_obj8(g, OBJ_STATE, 4u);
            set_obj8(g, OBJ_SUB_STATE, 0u);
            index_3 = index_2;
        } else {
            powered_lift_debris_check_hits_lift(g);
            if (!g->z) {
                index = second;
            } else {
                collide_terrain(g);
                if (((uint8_t)g->a & 0x7Fu) == 0u) {
                    index_3 = (uint8_t)g->y;
                    g->y = index_3;
                    return;
                }
                index = (uint8_t)g->y;
            }
            set_obj8(g, OBJ_STEP, 0u);
            index_2 = index;
            set_obj8(g, OBJ_STATE, 4u);
            set_obj8(g, OBJ_SUB_STATE, 0u);
            index_3 = index_2;
        }
        g->y = index_3;
        return;
    }
    index = (uint8_t)g->y;
    set_obj8(g, OBJ_STEP, 0u);
    index_2 = index;
    set_obj8(g, OBJ_STATE, 4u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    index_3 = index_2;
    g->y = index_3;
}

ROUTINE(powered_lift_debris_spawn_piece) {
    uint16_t second = g->y;
    find_enemy_shot_slot(g);
    uint16_t slot = g->x;
    if (g->z) {
        set_near8(g, slot, near8(g, slot) + 1u);
        set_near8(g, slot + OBJ_TYPE, 0x16u);
        set_near8(g, slot + OBJ_TILE_BASE, 0u);
        set_near8(g, slot + OBJ_SPRITE_SET, 0x7Fu);
        set_near8(g, slot + OBJ_ATTR, 0x29u);
        set_near8(g, slot + OBJ_GROUP, 0x29u);
        set_near8(g, slot + OBJ_PARAM, 1u);
        powered_lift_debris_pick_x(g);
        set_near16(g, slot + OBJ_X, g->a);
        set_near16(g, slot + OBJ_Y, ram16(g, WRAM_PLAYER_Y) - 0x0080u);
        set_near16(g, slot + 0x3Eu, obj16(g, 0x3Eu));
    }
    g->y = (uint8_t)second;
}

ROUTINE(powered_lift_debris_pick_wait) {
    random(g);
    set_obj8(g, 0x34u, rom8(g, POWERED_LIFT_DEBRIS_PICK_WAIT_DATA + (ram8(g, WRAM_RANDOM_SEED + 1u) & 3u)));
}

ROUTINE(powered_lift_debris_pick_picture) {
    random(g);
    start_anim(g, rom8(g, POWERED_LIFT_DEBRIS_PICK_PICTURE_DATA + (ram8(g, WRAM_RANDOM_SEED + 1u) & 7u)));
}

ROUTINE(powered_lift_debris_check_player_in_shaft) {
    g->y = 0x0050u;
    check_player_near_x(g);
    if (!g->c && (int16_t)((obj16(g, OBJ_Y) - ram16(g, WRAM_PLAYER_Y)) - 0x0060u) >= 0 && (int16_t)((obj16(g, OBJ_Y) - ram16(g, WRAM_PLAYER_Y)) - 0x02A0u) < 0) {
        g->z = true;
        return;
    }
    g->z = false;
}

ROUTINE(powered_lift_debris_pick_x) {
    random(g);
    g->a = ram16(g, WRAM_CAMERA_X) + rom16(g, POWERED_LIFT_DEBRIS_PICK_X_DATA + (uint8_t)(((uint8_t)g->a & 7u) << 1));
}

ROUTINE(powered_lift_debris_check_hits_lift) {
    uint16_t value_6 = near16(g, obj16(g, 0x3Eu) + OBJ_X) - obj16(g, OBJ_X);
    uint16_t value = 0u;
    if ((value_6 & 0x8000u) == 0u) {
        value = value_6;
    } else {
        uint16_t value_5 = 0u - value_6;
        value = value_5;
    }
    if ((int16_t)(value - 0x0030u) < 0) {
        uint16_t value_4 = (near16(g, obj16(g, 0x3Eu) + OBJ_Y) - 0x0030u) - obj16(g, OBJ_Y);
        uint16_t value_2 = 0u;
        if ((value_4 & 0x8000u) == 0u) {
            value_2 = value_4;
        } else {
            uint16_t value_3 = 0u - value_4;
            value_2 = value_3;
        }
        if ((int16_t)(value_2 - 3u) < 0) {
            g->y = (uint8_t)g->y;
            g->z = false;
            return;
        }
    }
    g->y = (uint8_t)g->y;
    g->z = true;
}
