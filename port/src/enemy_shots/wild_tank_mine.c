#include "helpers.h"

ROUTINE(update_wild_tank_mine) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: wild_tank_mine_start(g); break;
    case 2u: wild_tank_mine_run(g); break;
    case 4u: wild_tank_mine_remove(g); break;
    case 6u: wild_tank_mine_caught(g); break;
    case 8u: wild_tank_mine_resume(g); break;
    case 0x0Au: wild_tank_mine_stunned(g); break;
    default: break;
    }
}

ROUTINE(wild_tank_mine_start) {
    set_near8(g, obj16(g, 0x3Eu) + 0x3Cu, near8(g, obj16(g, 0x3Eu) + 0x3Cu) + 1u);
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj8(g, OBJ_WEAKNESS, 7u);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_STEP, 0u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0u);
    set_obj8(g, OBJ_GROUP, obj8(g, OBJ_ATTR));
    set_obj8(g, OBJ_DAMAGE, 2u);
    set_obj8(g, OBJ_HEALTH, 4u);
    set_obj8(g, OBJ_Y_ACCEL, 0x40u);
    set_obj8(g, OBJ_X_ACCEL, 0u);
    set_obj8(g, 0x35u, 0u);
    set_obj8(g, 0x39u, 0u);
    set_obj8(g, 0x3Au, 0xFFu);
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 1u);
    uint16_t value = 0u;
    if ((obj8(g, OBJ_ATTR) & 0x40u) != 0u) {
        value = rom16(g, WILD_TANK_MINE_START_DATA_2 + (uint8_t)((obj8(g, OBJ_PARAM) - 1u) << 1));
    } else {
        value = rom16(g, WILD_TANK_MINE_START_DATA_2 + (uint8_t)((obj8(g, OBJ_PARAM) - 1u) << 1)) ^ 0xFFFFu;
    }
    set_obj16(g, OBJ_X_SPEED, value);
    set_obj16(g, OBJ_Y_SPEED, 0x0500u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)WILD_TANK_MINE_START_DATA);
    g->a = (high_byte((uint16_t)WILD_TANK_MINE_START_DATA) << 8) | 7u;
    set_anim(g);
}

ROUTINE(wild_tank_mine_caught) {
    if ((obj8(g, 0x33u) & 0x80u) == 0u) {
        add_obj8(g, OBJ_INVULNERABLE, -1);
        if (obj8(g, OBJ_INVULNERABLE) != 0u) {
            wild_tank_mine_run(g);
            return;
        }
    }
    run_gravity_well_catch(g);
}

ROUTINE(wild_tank_mine_resume) {
    set_obj8(g, OBJ_STATE, 2u);
    wild_tank_mine_run(g);
}

ROUTINE(wild_tank_mine_stunned) {
    run_enemy_stun(g);
}

ROUTINE(wild_tank_mine_remove) {
    uint16_t second = g->y;
    set_near8(g, obj16(g, 0x3Eu) + 0x3Cu, near8(g, obj16(g, 0x3Eu) + 0x3Cu) - 1u);
    if (obj8(g, OBJ_SUB_STATE) == 0u) {
        set_ram8(g, 0u, 2u);
        set_ram8(g, 1u, 0x2Du);
        set_a8(g, 0x0Bu);
        spawn_debris_piece(g);
        set_a8(g, 0x0Cu);
        spawn_debris_piece(g);
        spawn_explosion(g);
    }
    remove_enemy(g);
    g->y = (uint8_t)second;
}

ROUTINE(wild_tank_mine_run) {
    uint16_t second = g->y;
    uint8_t index = 0u;
    uint8_t index_2 = 0u;
    if (near8(g, obj16(g, 0x3Eu) + OBJ_STATE) != 4u) {
        set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | obj8(g, OBJ_GROUP));
        move_brake_both_signed(g);
        draw_on_screen(g);
        if (obj8(g, OBJ_VISIBLE) == 0u) {
            set_obj8(g, OBJ_SUB_STATE, 1u);
            index_2 = second;
            set_obj8(g, OBJ_STATE, 4u);
            g->y = index_2;
            return;
        }
        g->y = (uint8_t)second;
        switch (obj8(g, OBJ_STEP)) {
        case 0u: wild_tank_mine_fall(g); break;
        case 2u: wild_tank_mine_electrify(g); break;
        case 4u: wild_tank_mine_wait_for_tank(g); break;
        case 6u: wild_tank_mine_blink_and_explode(g); break;
        default: break;
        }
        take_shot_hits(g);
        if (!g->z) {
            if (g->n) {
                index = (uint8_t)g->y;
                set_obj8(g, OBJ_SUB_STATE, 0u);
                index_2 = index;
                set_obj8(g, OBJ_STATE, 4u);
                g->y = index_2;
                return;
            }
            if (ram8(g, WRAM_HIT_SHOT_TYPE) != 0x1Bu && ram8(g, WRAM_HIT_SHOT_TYPE) != 9u && ram8(g, WRAM_HIT_SHOT_TYPE) != 0x0Fu && ram8(g, WRAM_HIT_SHOT_TYPE) != 0x12u) {
                set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xF1u);
            } else if (obj8(g, OBJ_STEP) == 4u) {
                set_obj8(g, OBJ_STEP, 2u);
                return;
            }
        }
        hurt_player_on_touch(g);
        step_anim(g);
        return;
    }
    index = (uint8_t)g->y;
    set_obj8(g, OBJ_SUB_STATE, 0u);
    index_2 = index;
    set_obj8(g, OBJ_STATE, 4u);
    g->y = index_2;
}

ROUTINE(wild_tank_mine_fall) {
    collide_terrain(g);
    uint8_t value = 0u;
    uint8_t value_2 = 0u;
    if (obj8(g, OBJ_TERRAIN_TOUCH) == 0u) {
        if ((int16_t)(obj16(g, OBJ_Y_SPEED) - 0x0180u) >= 0) {
            return;
        }
        if ((int16_t)(obj16(g, OBJ_Y_SPEED) - 0xFE80u) >= 0) {
            set_obj8(g, OBJ_HITBOX, 0x85u);
            set_obj8(g, OBJ_HITBOX + 1u, 0xD2u);
            value = obj8(g, OBJ_Y_SPEED + 1u);
            value_2 = 8u;
        } else if ((int16_t)(obj16(g, OBJ_Y_SPEED) - 0xFB00u) < 0) {
            set_obj8(g, OBJ_HITBOX, 0x67u);
            set_obj8(g, OBJ_HITBOX + 1u, 0xD2u);
            value = obj8(g, OBJ_Y_SPEED + 1u);
            value_2 = 9u;
        } else {
            if (obj8(g, 0x35u) == 0u) {
                set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) ^ 0x40u);
                set_obj8(g, OBJ_GROUP, obj8(g, OBJ_ATTR));
                add_obj8(g, 0x35u, 1);
            }
            set_obj8(g, OBJ_HITBOX, 0x5Du);
            set_obj8(g, OBJ_HITBOX + 1u, 0xD2u);
            value = obj8(g, OBJ_Y_SPEED + 1u);
            value_2 = 7u;
        }
    } else {
        if ((obj8(g, OBJ_TERRAIN_TOUCH) & 4u) == 0u) {
            set_obj8(g, OBJ_STATE, 4u);
            set_obj8(g, OBJ_SUB_STATE, 0u);
            return;
        }
        set_obj16(g, OBJ_Y_SPEED, 0u);
        set_obj16(g, OBJ_X_SPEED, 0u);
        add_obj16(g, OBJ_Y, 8);
        set_obj16(g, OBJ_HITBOX, (uint16_t)WILD_TANK_MINE_FALL_DATA_2);
        set_obj8(g, OBJ_Y_ACCEL, 0u);
        set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0u);
        set_obj8(g, OBJ_STEP, 4u);
        value = high_byte((uint16_t)WILD_TANK_MINE_FALL_DATA_2);
        value_2 = 0x11u;
    }
    g->a = (value << 8) | value_2;
    set_anim(g);
}

ROUTINE(wild_tank_mine_electrify) {
    set_obj8(g, 0x39u, obj8(g, 0x39u) | 1u);
    set_obj8(g, OBJ_HITBOX, 0x71u);
    set_obj8(g, OBJ_HITBOX + 1u, 0xD2u);
    start_anim(g, 0x0Au);
    set_obj8(g, OBJ_STEP, 4u);
}

ROUTINE(wild_tank_mine_wait_for_tank) {
    if (near8(g, obj16(g, 0x3Eu) + 0x36u) == 0u) {
        if (obj8(g, 0x3Au) == 0xFFu) {
            set_obj8(g, 0x3Au, 0x7Fu);
        }
        add_obj8(g, 0x3Au, -1);
        if (obj8(g, 0x3Au) == 0u) {
            set_obj8(g, OBJ_STEP, 6u);
            set_obj8(g, 0x3Au, 0x10u);
            g->y = (uint8_t)g->y;
            return;
        }
    }
    set_obj16(g, OBJ_HITBOX, (uint16_t)WILD_TANK_MINE_FALL_DATA);
    uint16_t value_6 = near16(g, obj16(g, 0x3Eu) + OBJ_X) - obj16(g, OBJ_X);
    uint16_t value = 0u;
    if ((value_6 & 0x8000u) == 0u) {
        value = value_6;
    } else {
        uint16_t value_5 = 0u - value_6;
        value = value_5;
    }
    if ((value & 0xFFF0u) == 0u) {
        uint16_t value_4 = near16(g, obj16(g, 0x3Eu) + OBJ_Y) - obj16(g, OBJ_Y);
        uint16_t value_2 = 0u;
        if ((value_4 & 0x8000u) == 0u) {
            value_2 = value_4;
        } else {
            uint16_t value_3 = 0u - value_4;
            value_2 = value_3;
        }
        if ((value_2 & 0xFFF0u) == 0u) {
            set_near8(g, obj16(g, 0x3Eu) + 0x39u, obj8(g, 0x39u));
            set_obj8(g, OBJ_STATE, 4u);
            set_obj8(g, OBJ_SUB_STATE, 0u);
            g->y = (uint8_t)g->y;
            return;
        }
    }
    g->y = (uint8_t)g->y;
}

ROUTINE(wild_tank_mine_blink_and_explode) {
    add_obj8(g, 0x3Au, -1);
    if (obj8(g, 0x3Au) != 0u) {
        if ((obj8(g, 0x3Au) & 1u) == 0u) {
            set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xF1u);
        }
        return;
    }
    set_obj8(g, OBJ_STATE, 4u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
}
