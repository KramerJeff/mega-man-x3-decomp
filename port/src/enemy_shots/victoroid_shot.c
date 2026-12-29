#include "helpers.h"

ROUTINE(update_victoroid_shot) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: victoroid_shot_start(g); break;
    case 2u: victoroid_shot_run(g); break;
    case 4u: victoroid_shot_remove(g); break;
    case 6u: victoroid_shot_caught(g); break;
    case 8u: victoroid_shot_resume(g); break;
    case 0x0Au: victoroid_shot_stunned(g); break;
    default: break;
    }
}

ROUTINE(victoroid_shot_start) {
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
    set_obj8(g, OBJ_Y_ACCEL, 0u);
    set_obj8(g, OBJ_X_ACCEL, 0u);
    set_obj8(g, OBJ_GROUP, obj8(g, OBJ_ATTR));
    switch (obj8(g, OBJ_PARAM)) {
    case 0u: victoroid_bomb_start(g); break;
    case 2u: victoroid_fist_start(g); break;
    case 4u: victoroid_armour_start(g); break;
    default: break;
    }
}

ROUTINE(victoroid_bomb_start) {
    set_obj8(g, OBJ_DAMAGE, 6u);
    set_obj8(g, OBJ_HEALTH, 9u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    set_obj8(g, OBJ_WEAKNESS, 0x0Du);
    set_obj16(g, OBJ_Y_SPEED, 0x0400u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)VICTOROID_BOMB_START_DATA);
    set_obj8(g, OBJ_Y_ACCEL, 0x40u);
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 1u);
    g->a = (high_byte((uint16_t)VICTOROID_BOMB_START_DATA) << 8) | 0x1Au;
    set_anim(g);
}

ROUTINE(victoroid_fist_start) {
    set_obj8(g, OBJ_DAMAGE, 4u);
    set_obj8(g, OBJ_HEALTH, 4u);
    set_obj8(g, OBJ_INVULNERABLE, 4u);
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 1u);
    set_obj8(g, OBJ_WEAKNESS, 1u);
    uint16_t value_3 = 0u;
    if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
        uint8_t value_2 = 0u;
        if (obj8(g, 0x37u) == 0u) {
            value_2 = 0xFDu;
        } else {
            value_2 = 0xFCu;
        }
        value_3 = (value_2 << 8) | 0u;
    } else {
        uint8_t value = 0u;
        if (obj8(g, 0x37u) == 0u) {
            value = 3u;
        } else {
            value = 4u;
        }
        value_3 = (value << 8) | 0u;
    }
    set_obj16(g, OBJ_X_SPEED, value_3);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)VICTOROID_FIST_START_DATA);
    set_obj8(g, 0x36u, 0x60u);
    if (obj8(g, 0x37u) != 0u) {
        add_obj8(g, 0x36u, -16);
    }
    g->a = (high_byte((uint16_t)VICTOROID_FIST_START_DATA) << 8) | 0x19u;
    set_anim(g);
    set_obj8(g, OBJ_SUB_STATE, 2u);
}

ROUTINE(victoroid_armour_start) {
    set_obj8(g, OBJ_HEALTH, 0x0Au);
    set_obj8(g, OBJ_DAMAGE, 0x0Au);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0u);
    set_obj8(g, OBJ_ACTIVE, obj8(g, OBJ_ACTIVE) | 0x40u);
    set_obj8(g, 0x3Au, 0u);
    set_obj8(g, OBJ_WEAKNESS, 2u);
    set_obj8(g, OBJ_LAYER, 0x0Cu);
    set_obj16(g, OBJ_HITBOX, (uint16_t)VICTOROID_ARMOUR_START_DATA);
    set_obj8(g, OBJ_SUB_STATE, 4u);
}

ROUTINE(victoroid_shot_caught) {
    if ((obj8(g, 0x33u) & 0x80u) == 0u) {
        add_obj8(g, OBJ_INVULNERABLE, -1);
        if (obj8(g, OBJ_INVULNERABLE) != 0u) {
            victoroid_shot_run(g);
            return;
        }
    }
    run_gravity_well_catch(g);
}

ROUTINE(victoroid_shot_resume) {
    set_obj8(g, OBJ_STATE, 2u);
    victoroid_shot_run(g);
}

ROUTINE(victoroid_shot_stunned) {
    run_enemy_stun(g);
}

ROUTINE(victoroid_shot_run) {
    if (obj8(g, OBJ_SUB_STATE) != 2u) {
        draw_on_screen(g);
        check_far_off_screen(g);
        if (g->c) {
            set_obj8(g, OBJ_STATE, 4u);
            set_obj8(g, OBJ_SUB_STATE, 4u);
            return;
        }
    }
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: victoroid_bomb_fall(g); break;
    case 2u: victoroid_fist_fly(g); break;
    case 4u: victoroid_armour_run(g); break;
    default: break;
    }
}

ROUTINE(victoroid_shot_remove) {
    if (obj8(g, OBJ_SUB_STATE) == 0u) {
        if (obj8(g, OBJ_PARAM) == 4u) {
            set_obj8(g, OBJ_STATE, 2u);
            set_obj8(g, OBJ_STEP, 2u);
            set_obj8(g, OBJ_SUB_STATE, 4u);
            set_obj8(g, 0x35u, 0x60u);
            return;
        }
        spawn_explosion(g);
    }
    remove_enemy(g);
}

ROUTINE(victoroid_bomb_fall) {
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | obj8(g, OBJ_GROUP));
    move_brake_both_signed(g);
    collide_terrain(g);
    uint8_t index = 0u;
    if (obj8(g, OBJ_TERRAIN_TOUCH) != 0u) {
        index = (uint8_t)g->y;
    } else {
        hurt_player_on_touch(g);
        if (g->z) {
            take_shot_hits(g);
            if (!g->z) {
                if (g->n) {
                    index = (uint8_t)g->y;
                    set_obj8(g, OBJ_STATE, 4u);
                    set_obj8(g, OBJ_SUB_STATE, 0u);
                    g->y = index;
                    return;
                }
                set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xF1u);
            }
            return;
        }
        index = (uint8_t)g->y;
    }
    set_obj8(g, OBJ_STATE, 4u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    g->y = index;
}

ROUTINE(victoroid_fist_fly) {
    move_brake_both_signed(g);
    hurt_player_on_touch(g);
    step_anim(g);
    victoroid_fist_count_down(g);
}

ROUTINE(victoroid_armour_run) {
    set_obj8(g, 0x3Au, 0u);
    if (near8(g, obj16(g, 0x3Eu)) != 0u && near8(g, obj16(g, 0x3Eu) + OBJ_STATE) != 4u) {
        g->y = (uint8_t)g->y;
        switch (obj8(g, OBJ_STEP)) {
        case 0u: victoroid_armour_take_hits(g); break;
        case 2u: victoroid_armour_break(g); break;
        default: break;
        }
        return;
    }
    set_obj8(g, OBJ_STATE, 4u);
    set_obj8(g, OBJ_SUB_STATE, 4u);
    g->y = (uint8_t)g->y;
}

ROUTINE(victoroid_armour_take_hits) {
    take_shot_hits(g);
    if (!g->z) {
        if (g->n) {
            set_obj8(g, 0x35u, 0x60u);
            set_obj8(g, OBJ_STEP, 2u);
            return;
        }
        set_obj8(g, 0x3Au, 1u);
    }
}

ROUTINE(victoroid_armour_break) {
    uint16_t second = g->y;
    set_ram16(g, 0u, 0xFFF8u);
    set_ram16(g, 2u, 0xFFF0u);
    set_ram16(g, 4u, 0x0011u);
    set_ram16(g, 6u, 0x0011u);
    set_ram8(g, 8u, 7u);
    spawn_random_explosions(g);
    if ((obj8(g, 0x35u) & 0x1Fu) == 0x10u) {
        set_ram8(g, 0u, 2u);
        set_ram8(g, 1u, 0x2Bu);
        set_a8(g, 0x1Bu);
        spawn_debris_piece(g);
    }
    add_obj8(g, 0x35u, -1);
    uint8_t index = 0u;
    if (obj8(g, 0x35u) != 0u) {
        index = second;
    } else {
        set_obj8(g, OBJ_STATE, 4u);
        set_obj8(g, OBJ_SUB_STATE, 4u);
        set_near8(g, obj16(g, 0x3Eu) + OBJ_PARAM, 0u);
        set_near8(g, obj16(g, 0x3Eu) + OBJ_STATE, 0u);
        index = second;
    }
    g->y = index;
}

ROUTINE(victoroid_fist_count_down) {
    add_obj8(g, 0x36u, -1);
    if (obj8(g, 0x36u) == 0u) {
        set_obj8(g, OBJ_STATE, 4u);
        set_obj8(g, OBJ_SUB_STATE, 4u);
        return;
    }
    if ((int8_t)(obj8(g, 0x36u) - 0x30u) < 0) {
        if ((int8_t)(obj8(g, 0x36u) - 0x20u) >= 0) {
            if ((obj8(g, 0x36u) & 1u) == 0u) {
                draw_on_screen(g);
            }
        } else {
            if (((uint8_t)(obj8(g, 0x36u) - obj8(g, OBJ_GROUP)) & 0x80u) == 0u) {
                if ((obj8(g, 0x36u) & 3u) != 0u) {
                    return;
                }
            } else if ((obj8(g, 0x36u) & 7u) != 0u) {
                return;
            }
            draw_on_screen(g);
        }
        return;
    }
    draw_on_screen(g);
}
