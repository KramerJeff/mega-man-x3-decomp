#include "helpers.h"

ROUTINE(update_head_gunner_shot) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: head_gunner_shot_start(g); break;
    case 2u: head_gunner_shot_run(g); break;
    case 4u: head_gunner_shot_remove(g); break;
    case 6u: head_gunner_shot_caught(g); break;
    case 8u: head_gunner_shot_resume(g); break;
    case 0x0Au: head_gunner_shot_stunned(g); break;
    default: break;
    }
}

ROUTINE(head_gunner_shot_start) {
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj8(g, OBJ_DAMAGE, 1u);
    set_obj8(g, OBJ_HEALTH, 1u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    set_obj8(g, OBJ_WEAKNESS, 2u);
    set_obj8(g, 0x37u, 0u);
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 1u);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, 0x34u, 0x0Au);
    set_obj8(g, 0x39u, 5u);
    set_obj8(g, OBJ_X_ACCEL, 0u);
    set_obj8(g, 0x3Au, 0x30u);
    uint8_t value_2 = 0u;
    uint8_t value_3 = 0u;
    if (obj8(g, OBJ_PARAM) != 0u) {
        set_obj8(g, OBJ_Y_ACCEL, 0x5Au);
        set_obj16(g, OBJ_Y_SPEED, 0x0500u);
        set_obj16(g, OBJ_HITBOX, (uint16_t)HEAD_GUNNER_SHOT_START_DATA_2);
        set_obj8(g, OBJ_SUB_STATE, 2u);
        value_2 = high_byte((uint16_t)HEAD_GUNNER_SHOT_START_DATA_2);
        value_3 = 8u;
    } else {
        set_obj8(g, OBJ_Y_ACCEL, 0u);
        set_obj8(g, 0x35u, 0u);
        set_obj8(g, 0x36u, 0u);
        if (obj8(g, 0x38u) != 0u) {
            set_obj8(g, 0x36u, 1u);
        }
        uint16_t value = 0u;
        if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
            value = 0xFD90u - obj16(g, 0x35u);
        } else {
            value = obj16(g, 0x35u) + 0x0270u;
        }
        set_obj16(g, OBJ_X_SPEED, value);
        set_obj16(g, OBJ_HITBOX, (uint16_t)HEAD_GUNNER_SHOT_START_DATA);
        value_2 = high_byte((uint16_t)HEAD_GUNNER_SHOT_START_DATA);
        value_3 = 7u;
    }
    g->a = (value_2 << 8) | value_3;
    set_anim(g);
}

ROUTINE(head_gunner_shot_caught) {
    if ((obj8(g, 0x33u) & 0x80u) == 0u) {
        add_obj8(g, OBJ_INVULNERABLE, -1);
        if (obj8(g, OBJ_INVULNERABLE) != 0u) {
            head_gunner_shot_run(g);
            return;
        }
    }
    run_gravity_well_catch(g);
}

ROUTINE(head_gunner_shot_resume) {
    set_obj8(g, OBJ_STATE, 2u);
    head_gunner_shot_run(g);
}

ROUTINE(head_gunner_shot_stunned) {
    run_enemy_stun(g);
}

ROUTINE(head_gunner_shot_run) {
    uint16_t second = g->y;
    move_brake_both(g);
    draw_on_screen(g);
    uint8_t index_4 = 0u;
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        set_obj8(g, OBJ_SUB_STATE, 1u);
        index_4 = second;
    } else {
        collide_terrain(g);
        uint8_t index_3 = 0u;
        if ((obj8(g, OBJ_TERRAIN_TOUCH) & 7u) != 0u) {
            index_3 = (uint8_t)g->y;
        } else {
            uint8_t index_2 = 0u;
            if (obj8(g, OBJ_PARAM) != 0u) {
                index_2 = (uint8_t)g->y;
            } else {
                uint8_t index = 0u;
                if (obj8(g, 0x38u) == 0u) {
                    index = (uint8_t)g->y;
                } else {
                    add_obj8(g, 0x34u, -1);
                    if (obj8(g, 0x34u) != 0u) {
                        index = (uint8_t)g->y;
                    } else {
                        add_obj8(g, 0x34u, 1);
                        direction_to_player(g);
                        if ((uint8_t)g->a == 0u) {
                            index = (uint8_t)g->y;
                        } else if ((uint8_t)g->a == 0x10u) {
                            index = (uint8_t)g->y;
                        } else if (((obj16(g, OBJ_X_SPEED) ^ rom16(g, DIRECTION_X_SPEEDS + (uint8_t)((uint8_t)g->a << 2))) & 0x8000u) != 0u) {
                            index = (uint8_t)g->y;
                        } else if (obj8(g, 0x37u) != 0u && ((rom16(g, DIRECTION_Y_SPEEDS + (uint8_t)((uint8_t)g->a << 2)) ^ obj16(g, OBJ_Y_SPEED)) & 0x8000u) != 0u) {
                            index = (uint8_t)g->y;
                        } else {
                            add_obj16(g, 0x37u, 1);
                            set_obj16(g, OBJ_Y_SPEED, rom16(g, DIRECTION_Y_SPEEDS + (uint8_t)((uint8_t)g->a << 2)));
                            index = (uint8_t)g->y;
                        }
                    }
                }
                add_obj8(g, 0x39u, -1);
                if (obj8(g, 0x39u) != 0u) {
                    index_2 = index;
                } else {
                    g->y = index;
                    head_gunner_missile_spawn_smoke(g);
                    set_obj8(g, 0x39u, 5u);
                    index_2 = (uint8_t)g->y;
                }
            }
            g->y = index_2;
            take_shot_hits(g);
            if (g->n) {
                index_3 = (uint8_t)g->y;
            } else {
                hurt_player_on_touch(g);
                if (!g->z) {
                    index_3 = (uint8_t)g->y;
                } else {
                    step_anim(g);
                    add_obj8(g, 0x3Au, -1);
                    if (obj8(g, 0x3Au) != 0u) {
                        return;
                    }
                    index_3 = (uint8_t)g->y;
                }
            }
        }
        set_obj8(g, OBJ_SUB_STATE, 0u);
        index_4 = index_3;
    }
    set_obj8(g, OBJ_STATE, 4u);
    g->y = index_4;
}

ROUTINE(head_gunner_shot_remove) {
    if (obj8(g, OBJ_SUB_STATE) == 0u) {
        spawn_explosion(g);
    }
    remove_enemy(g);
}

ROUTINE(head_gunner_missile_spawn_smoke) {
    find_effect_slot(g);
    if (g->z) {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x10u);
        set_near8(g, g->x + OBJ_STATE, 1u);
        set_near8(g, g->x + OBJ_SUB_STATE, 0x10u);
        set_near8(g, g->x + OBJ_STEP, 0u);
        set_near8(g, g->x + OBJ_TILE_BASE, 0u);
        set_near8(g, g->x + OBJ_ATTR, 0x24u);
        set_near8(g, g->x + OBJ_SPRITE_SET, 0x17u);
        set_near8(g, g->x + OBJ_LAYER, 2u);
        uint16_t index = 0u;
        if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
            index = 0u;
        } else {
            index = 2u;
        }
        set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X) + rom16(g, HEAD_GUNNER_MISSILE_SPAWN_SMOKE_DATA + index));
        set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y));
        set_near16(g, g->x + OBJ_Y_SPEED, 0x0050u);
        set_near16(g, g->x + OBJ_X_SPEED, 0u);
        uint16_t own_page = g->dp;
        g->dp = g->x;
        g->a = (high_byte(g->x) << 8) | 0u;
        set_anim(g);
        g->dp = own_page;
    }
}
