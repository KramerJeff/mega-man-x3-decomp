#include "weapons/common.h"

ROUTINE(update_frog_torpedo) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: frog_torpedo_start(g); break;
    case 2u: frog_torpedo_run(g); break;
    case 4u: frog_torpedo_deflected(g); break;
    case 6u:
    case 8u: frog_torpedo_hit(g); break;
    default: break;
    }
}

ROUTINE(frog_torpedo_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SPRITE_SET, 0x3Du);
    set_obj8(g, OBJ_TILE_BASE, ram8(g, WRAM_RIDE_ARMOUR_FLAGS + 13u));
    set_obj8(g, OBJ_LAYER, 0u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    set_obj8(g, 0x3Du, 0x10u);
    uint8_t value = 0u;
    if ((obj8(g, OBJ_ATTR) & 0x40u) != 0u) {
        value = 0x22u;
    } else {
        value = 0x2Au;
    }
    set_obj8(g, OBJ_FRAME, value);
    set_obj8(g, 0x37u, 0u);
    set_obj16(g, 0x38u, 0x012Cu);
    set_obj16(g, OBJ_HITBOX, (uint16_t)FROG_TORPEDO_START_DATA);
    set_obj16(g, OBJ_Y, ram16(g, WRAM_VEHICLE_Y) - 2u);
    g->a = rom16(g, FROG_TORPEDO_START_DATA_2 + (uint8_t)(obj8(g, OBJ_PARAM) << 1));
    negate_if_mirrored(g);
    set_obj16(g, OBJ_X, g->a + ram16(g, WRAM_VEHICLE_X));
    g->a = 0xFC00u;
    negate_if_mirrored(g);
    set_obj16(g, OBJ_X_SPEED, g->a);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj16(g, OBJ_Y_ACCEL, 0u);
    play_sound_centred(g, 0x50u);
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xBFu);
    draw_on_screen(g);
}

ROUTINE(frog_torpedo_run) {
    uint16_t second = g->y;
    add_obj8(g, 0x37u, 1);
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        add_ram8(g, WRAM_RIDE_ARMOUR_MISSILE_COUNT, -1);
        remove_enemy(g);
        return;
    }
    if (obj8(g, 0x38u) != 0u) {
        add_obj8(g, 0x38u, -1);
    }
    g->a = obj16(g, OBJ_Y);
    check_in_flood_water(g);
    uint8_t index = 0u;
    if (!g->c) {
        frog_torpedo_nose_down(g);
        index = second;
    } else {
        frog_torpedo_steer(g);
        index = (uint8_t)g->y;
    }
    move_object(g);
    g->y = index;
    draw_on_screen(g);
}

ROUTINE(frog_torpedo_steer) {
    uint8_t index = 0u;
    uint8_t index_2 = 0u;
    uint8_t value = 0u;
    uint8_t value_2 = 0u;
    if (obj8(g, 0x38u) != 0u) {
        if (obj8(g, 0x3Du) == 0u) {
            if ((obj8(g, 0x37u) & 0x0Fu) != 0u) {
                index = (uint8_t)g->y;
            } else {
                frog_torpedo_find_target(g);
                if (!g->c) {
                    index_2 = (uint8_t)g->y;
                    g->y = index_2;
                    return;
                }
                frog_torpedo_aim_at_target(g);
                index = (uint8_t)g->y;
            }
            if ((obj8(g, 0x37u) & 3u) != 0u) {
                index_2 = index;
            } else {
                value_2 = (obj8(g, OBJ_FRAME) & 0x3Fu) - 0x1Eu;
                if (value_2 == obj8(g, 0x3Au)) {
                    value = value_2;
                } else if (((uint8_t)(value_2 - obj8(g, 0x3Au)) & 0x80u) == 0u) {
                    value = (obj8(g, OBJ_FRAME) & 0x3Fu) - 0x1Fu;
                } else {
                    value = (obj8(g, OBJ_FRAME) & 0x3Fu) - 0x1Du;
                }
                set_ram8(g, 0u, value & 0x0Fu);
                set_obj8(g, OBJ_FRAME, ram8(g, 0u) + 0x1Eu);
                set_obj16(g, OBJ_X_SPEED, rom16(g, DIRECTION_X_SPEEDS + (uint8_t)(ram8(g, 0u) << 3)));
                set_obj16(g, OBJ_Y_SPEED, rom16(g, DIRECTION_Y_SPEEDS + (uint8_t)(ram8(g, 0u) << 3)));
                index_2 = index;
            }
        } else {
            add_obj8(g, 0x3Du, -1);
            index_2 = (uint8_t)g->y;
        }
        g->y = index_2;
        return;
    }
    index = (uint8_t)g->y;
    if ((obj8(g, 0x37u) & 3u) != 0u) {
        index_2 = index;
    } else {
        value_2 = (obj8(g, OBJ_FRAME) & 0x3Fu) - 0x1Eu;
        if (value_2 == obj8(g, 0x3Au)) {
            value = value_2;
        } else if (((uint8_t)(value_2 - obj8(g, 0x3Au)) & 0x80u) == 0u) {
            value = (obj8(g, OBJ_FRAME) & 0x3Fu) - 0x1Fu;
        } else {
            value = (obj8(g, OBJ_FRAME) & 0x3Fu) - 0x1Du;
        }
        set_ram8(g, 0u, value & 0x0Fu);
        set_obj8(g, OBJ_FRAME, ram8(g, 0u) + 0x1Eu);
        set_obj16(g, OBJ_X_SPEED, rom16(g, DIRECTION_X_SPEEDS + (uint8_t)(ram8(g, 0u) << 3)));
        set_obj16(g, OBJ_Y_SPEED, rom16(g, DIRECTION_Y_SPEEDS + (uint8_t)(ram8(g, 0u) << 3)));
        index_2 = index;
    }
    g->y = index_2;
}

ROUTINE(frog_torpedo_nose_down) {
    if (obj8(g, 0x3Du) == 0u) {
        if ((obj8(g, 0x37u) & 7u) == 0u) {
            set_ram8(g, 0u, (obj8(g, OBJ_FRAME) & 0x3Fu) - 0x1Eu);
            if (ram8(g, 0u) != 8u) {
                uint8_t value = 0u;
                if ((obj8(g, OBJ_X_SPEED + 1u) & 0x80u) != 0u) {
                    add_ram8(g, 0u, -1);
                    value = ram8(g, 0u);
                } else {
                    add_ram8(g, 0u, 1);
                    value = ram8(g, 0u);
                }
                set_ram8(g, 0u, value & 0x0Fu);
                set_obj8(g, OBJ_FRAME, ram8(g, 0u) + 0x1Eu);
                set_obj16(g, OBJ_X_SPEED, rom16(g, DIRECTION_X_SPEEDS + (uint8_t)(ram8(g, 0u) << 3)));
                set_obj16(g, OBJ_Y_SPEED, rom16(g, DIRECTION_Y_SPEEDS + (uint8_t)(ram8(g, 0u) << 3)));
            }
        }
    } else {
        add_obj8(g, 0x3Du, -1);
    }
}

ROUTINE(frog_torpedo_deflected) {
    spawn_explosion(g);
    add_ram8(g, WRAM_RIDE_ARMOUR_MISSILE_COUNT, -1);
    remove_enemy(g);
}

ROUTINE(frog_torpedo_hit) {
    spawn_hit_spark(g);
    add_ram8(g, WRAM_RIDE_ARMOUR_MISSILE_COUNT, -1);
    remove_enemy(g);
}

ROUTINE(frog_torpedo_aim_at_target) {
    set_ram16(g, 0u, obj16(g, OBJ_X));
    set_ram16(g, 2u, obj16(g, OBJ_Y));
    set_ram16(g, 4u, near16(g, obj16(g, OBJ_SPAWN_FLAG) + OBJ_X));
    set_ram16(g, 6u, near16(g, obj16(g, OBJ_SPAWN_FLAG) + OBJ_Y));
    direction_between(g);
    set_obj8(g, 0x3Au, ((uint8_t)g->a & 0x1Fu) >> 1);
}

ROUTINE(frog_torpedo_find_target) {
    set_obj16(g, 0x3Bu, 0u);
    set_ram16(g, 0u, obj8(g, OBJ_TYPE));
    uint16_t index = 0x0D18u;
    for (;;) {
        if (near8(g, index) != 0u && near8(g, index + OBJ_VISIBLE) != 0u && near8(g, index + OBJ_STATE) == 2u && rom8(g, SHOT_DAMAGE_TABLE + (uint16_t)(rom16(g, SHOT_DAMAGE_TABLE + (uint16_t)(near8(g, index + OBJ_WEAKNESS) << 1)) + ram16(g, 0u))) != 0u) {
            set_ram16(g, 0x1B808u + obj16(g, 0x3Bu), index);
            add_obj16(g, 0x3Bu, 1);
            add_obj16(g, 0x3Bu, 1);
        }
        if ((uint16_t)(index + 0x0040u) >= 0x10D8u) {
            break;
        }
        index = index + 0x0040u;
    }
    if (obj16(g, 0x3Bu) == 0u) {
        g->y = index;
        g->c = false;
        return;
    }
    set_ram16(g, 0x10u, 0u);
    set_ram16(g, 0u, 0x7FFFu);
    set_ram16(g, 2u, 0x7FFFu);
    uint16_t index_2 = 0u;
    uint16_t index_3 = 0u;
    uint16_t index_4 = 0u;
    uint16_t value = 0u;
    uint16_t value_2 = 0u;
    uint16_t value_3 = 0u;
    uint16_t value_5 = 0u;
    for (;;) {
        uint16_t value_4 = near16(g, ram16(g, 0x1B808u + index_2) + OBJ_X) - obj16(g, OBJ_X);
        if ((value_4 & 0x8000u) == 0u) {
            value = value_4;
        } else {
            value_3 = 0u - value_4;
            value = value_3;
        }
        set_ram16(g, 4u, value);
        uint16_t value_6 = near16(g, ram16(g, 0x1B808u + index_2) + OBJ_Y) - obj16(g, OBJ_Y);
        if ((value_6 & 0x8000u) == 0u) {
            value_2 = value_6;
        } else {
            value_5 = 0u - value_6;
            value_2 = value_5;
        }
        set_ram16(g, 6u, value_2);
        if (((uint16_t)(ram16(g, 4u) - ram16(g, 0u)) & 0x8000u) != 0u) {
            index_4 = index_3;
        } else if (((uint16_t)(ram16(g, 6u) - ram16(g, 2u)) & 0x8000u) != 0u) {
            index_4 = index_3;
        } else {
            set_ram16(g, 2u, ram16(g, 6u));
            set_ram16(g, 0u, ram16(g, 4u));
            index_4 = ram16(g, 0x1B808u + index_2);
        }
        add_ram16(g, 0x10u, 1);
        add_ram16(g, 0x10u, 1);
        if (((uint16_t)(ram16(g, 0x10u) - obj16(g, 0x3Bu)) & 0x8000u) == 0u) {
            break;
        }
        index_2 = ram16(g, 0x10u);
        index_3 = index_4;
    }
    set_obj16(g, OBJ_SPAWN_FLAG, ram16(g, 0x1B808u + index_4));
    g->y = index_4;
    g->c = true;
}
