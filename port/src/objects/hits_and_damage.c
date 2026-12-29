#include "helpers.h"

static bool can_be_hit(Game *g) {
    uint8_t health = obj8(g, OBJ_HEALTH) & 0x7Fu;
    set_obj8(g, OBJ_HEALTH, health);
    set_a8(g, health);
    if (health == 0u) {
        return false;
    }
    if (obj8(g, OBJ_INVULNERABLE) != 0u) {
        set_a8(g, obj8(g, OBJ_INVULNERABLE));
        return false;
    }
    set_a8(g, obj8(g, OBJ_VISIBLE));
    return (uint8_t)g->a != 0u;
}

ROUTINE(hurt_player_on_touch) {
    uint16_t second = g->y;
    if (obj8(g, OBJ_HEALTH) == 0u) {
        set_a8(g, 0u);
        g->y = (uint8_t)g->y;
        g->z = true;
        g->n = false;
        return;
    }
    if (obj8(g, OBJ_VISIBLE) != 0u && ram8(g, WRAM_SCENE_RUNNING) == 0u) {
        uint16_t x = 0u;
        if (ram8(g, WRAM_PLAYER_HURT_OFF) == 0u && ram8(g, WRAM_PLAYER_CONTACT_IMMUNE) == 0u) {
            g->x = 0x09D8u;
            check_overlap(g);
            if (g->c) {
                damage_player(g);
                return;
            }
        } else if (ram8(g, WRAM_VEHICLE_ACTIVE) != 0u && ram8(g, WRAM_VEHICLE_INVULNERABLE) == 0u) {
            g->x = 0x0CC8u;
            check_overlap(g);
            if (g->c) {
                if ((obj8(g, OBJ_DAMAGE) & 0x80u) != 0u) {
                    set_a8(g, obj8(g, OBJ_DAMAGE));
                    g->y = (uint8_t)second;
                    g->z = obj8(g, OBJ_DAMAGE) == 0u;
                    g->n = true;
                    return;
                }
                add_ram8(g, WRAM_VEHICLE_INVULNERABLE, 1);
                set_ram8(g, WRAM_RIDE_ARMOUR_HURT_TIMER, 0x79u);
                x = obj16(g, OBJ_X);
                if (x < ram16(g, WRAM_VEHICLE_X)) {
                    set_ram8(g, WRAM_VEHICLE_INVULNERABLE + 3u, ram8(g, WRAM_VEHICLE_INVULNERABLE + 3u) & 0xBFu);
                } else {
                    set_ram8(g, WRAM_VEHICLE_INVULNERABLE + 3u, ram8(g, WRAM_VEHICLE_INVULNERABLE + 3u) | 0x40u);
                }
                uint8_t value = 0u;
                if (obj8(g, OBJ_DAMAGE) < 8u) {
                    value = obj8(g, OBJ_DAMAGE);
                } else {
                    value = 7u;
                }
                uint8_t value_2 = 0u;
                if ((ram8(g, WRAM_VEHICLE_INVULNERABLE + 3u) & 0x40u) == 0u) {
                    value_2 = value;
                } else {
                    value_2 = 0u - value;
                }
                set_ram8(g, WRAM_VEHICLE_INVULNERABLE + 15u, value_2);
                set_ram8(g, WRAM_VEHICLE_HEALTH, (ram8(g, WRAM_VEHICLE_HEALTH) & 0x7Fu) - obj8(g, OBJ_DAMAGE));
                if ((ram8(g, WRAM_VEHICLE_HEALTH) & 0x80u) != 0u) {
                    set_ram8(g, WRAM_VEHICLE_HEALTH, 0u);
                }
                set_ram8(g, WRAM_RIDE_ARMOUR_MOVE_FLAGS, ram8(g, WRAM_RIDE_ARMOUR_MOVE_FLAGS) | 0x20u);
                set_a8(g, 1u);
                g->y = (uint8_t)x;
                g->z = false;
                g->n = false;
                return;
            }
        }
    }
    set_a8(g, 0u);
    g->y = (uint8_t)second;
    g->z = true;
    g->n = false;
}

ROUTINE(take_shot_hits) {
    uint16_t second = g->y;
    set_obj8(g, OBJ_HEALTH, obj8(g, OBJ_HEALTH) & 0x7Fu);
    bool flag_2 = false;
    uint16_t value_2 = 0u;
    if (obj8(g, OBJ_HEALTH) == 0u) {
        value_2 = (high_byte(g->a) << 8) | obj8(g, OBJ_HEALTH);
        flag_2 = false;
    } else if (obj8(g, OBJ_INVULNERABLE) != 0u) {
        value_2 = (high_byte(g->a) << 8) | obj8(g, OBJ_INVULNERABLE);
        flag_2 = false;
    } else if (obj8(g, OBJ_VISIBLE) == 0u) {
        value_2 = (high_byte(g->a) << 8) | obj8(g, OBJ_VISIBLE);
        flag_2 = false;
    } else {
        uint8_t value = high_byte(g->a);
        bool flag = false;
        uint16_t index = 0x10D8u;
        bool leaving = false;
        bool flag_3 = false;
        bool flag_4 = false;
        uint16_t index_2 = 0u;
        uint8_t value_10 = 0u;
        uint8_t value_11 = 0u;
        uint8_t value_12 = 0u;
        uint8_t value_3 = 0u;
        uint8_t value_4 = 0u;
        uint8_t value_5 = 0u;
        uint16_t value_6 = 0u;
        uint16_t value_7 = 0u;
        uint16_t value_8 = 0u;
        uint8_t value_9 = 0u;
        for (;;) {
            if (near8(g, index) != 0u && near8(g, index + OBJ_INVULNERABLE) == 0u) {
                if (near8(g, index + OBJ_TYPE) != 0x12u) {
                    if (near8(g, index + OBJ_TYPE) == 0x0Cu) {
                        break;
                    }
                    if (near8(g, index + OBJ_TYPE) == 0x15u) {
                        value_2 = (value << 8) | near8(g, index + OBJ_TYPE);
                        flag_2 = flag;
                        leaving = true;
                        break;
                    }
                } else if (obj8(g, OBJ_FLOOR_SNAP_OFF) != 0u) {
                    if ((uint16_t)(index + 0x0040u) < 0x1318u) {
                        value = high_byte((uint16_t)(index + 0x0040u));
                        flag = (((index ^ (index + 0x0040u)) & ((index + 0x0040u) ^ 0x0040u)) & 0x8000u) != 0u;
                        index = index + 0x0040u;
                        continue;
                    }
                    value_2 = index + 0x0040u;
                    flag_2 = (((index ^ value_2) & (value_2 ^ 0x0040u)) & 0x8000u) != 0u;
                    leaving = true;
                    break;
                }
                g->x = index;
                check_overlap(g);
                if (g->c) {
                    set_obj8(g, 0x33u, 0u);
                    set_ram16(g, WRAM_HIT_SHOT, index);
                    set_ram16(g, 0u, near8(g, index + OBJ_TYPE));
                    value_7 = ram16(g, 0u);
                    value_8 = obj8(g, OBJ_WEAKNESS) << 1;
                    value_6 = rom16(g, SHOT_DAMAGE_TABLE + value_8) + value_7;
                    set_ram8(g, 5u, 0u);
                    set_ram8(g, WRAM_HIT_SHOT_TYPE, ram8(g, 0u));
                    set_ram8(g, 4u, 1u);
                    if ((rom8(g, SHOT_DAMAGE_TABLE + value_6) & 0x80u) == 0u) {
                        if (rom8(g, SHOT_DAMAGE_TABLE + value_6) == 0u) {
                            set_ram8(g, 4u, 0u);
                        }
                        if (ram8(g, WRAM_HIT_SHOT_TYPE) == 0x19u || ram8(g, WRAM_HIT_SHOT_TYPE) == 0x1Au) {
                            play_sound_here(g, 0x34u);
                        }
                        value_10 = obj8(g, OBJ_HEALTH) & 0x7Fu;
                        value_9 = value_10 - rom8(g, SHOT_DAMAGE_TABLE + value_6);
                        if ((value_9 & 0x80u) == 0u && value_9 != 0u) {
                            set_obj8(g, OBJ_HEALTH, value_9);
                            play_sound_here(g, 0x20u);
                            set_near8(g, index + OBJ_STATE, 8u);
                            set_near8(g, index + OBJ_SUB_STATE, 0u);
                            set_near8(g, index + OBJ_STEP, 0u);
                            set_near8(g, index + OBJ_INVULNERABLE, near8(g, index + OBJ_INVULNERABLE) + 1u);
                            if (near8(g, index + OBJ_TYPE) == 4u) {
                                set_obj8(g, 0x33u, rom8(g, SHOT_DAMAGE_TABLE + (uint16_t)(value_6 + 1u)));
                                set_obj8(g, OBJ_INVULNERABLE, 0x44u);
                            } else {
                                if (near8(g, index + OBJ_TYPE) != 0x17u && near8(g, index + OBJ_TYPE) != 0x0Eu) {
                                    value_3 = 0u;
                                    set_obj8(g, OBJ_HEALTH, obj8(g, OBJ_HEALTH) | 0x80u);
                                    value_4 = value_3;
                                    flag_3 = (((value_10 ^ value_9) & ((rom8(g, SHOT_DAMAGE_TABLE + value_6) ^ 0xFFu) ^ value_9)) & 0x80u) != 0u;
                                    index_2 = index;
                                    set_ram8(g, WRAM_HIT_SIDE, 0u);
                                    if (near16(g, index_2 + OBJ_X_SPEED) == 0u) {
                                        if (near16(g, index_2 + OBJ_X) < obj16(g, OBJ_X)) {
                                            value_11 = ram8(g, 5u);
                                            value_12 = ram8(g, 4u);
                                            g->a = (value_4 << 8) | value_11;
                                            g->x = index_2;
                                            find_hit_point(g);
                                            set_near16(g, index_2 + 0x33u, ram16(g, 0u));
                                            set_near16(g, index_2 + 0x35u, ram16(g, 2u));
                                            if (value_11 == 0u) {
                                                flag_4 = flag_3;
                                            } else {
                                                flag_4 = true;
                                            }
                                            g->a = (ram8(g, 3u) << 8) | value_12;
                                            g->y = (uint8_t)g->y;
                                            g->z = value_12 == 0u;
                                            g->n = (value_12 & 0x80u) != 0u;
                                            g->v = flag_4;
                                            return;
                                        }
                                    } else if ((near16(g, index_2 + OBJ_X_SPEED) & 0x8000u) == 0u) {
                                        value_11 = ram8(g, 5u);
                                        value_12 = ram8(g, 4u);
                                        g->a = (value_4 << 8) | value_11;
                                        g->x = index_2;
                                        find_hit_point(g);
                                        set_near16(g, index_2 + 0x33u, ram16(g, 0u));
                                        set_near16(g, index_2 + 0x35u, ram16(g, 2u));
                                        if (value_11 == 0u) {
                                            flag_4 = flag_3;
                                        } else {
                                            flag_4 = true;
                                        }
                                        g->a = (ram8(g, 3u) << 8) | value_12;
                                        g->y = (uint8_t)g->y;
                                        g->z = value_12 == 0u;
                                        g->n = (value_12 & 0x80u) != 0u;
                                        g->v = flag_4;
                                        return;
                                    }
                                    set_ram8(g, WRAM_HIT_SIDE, 0x40u);
                                    value_11 = ram8(g, 5u);
                                    value_12 = ram8(g, 4u);
                                    g->a = (value_4 << 8) | value_11;
                                    g->x = index_2;
                                    find_hit_point(g);
                                    set_near16(g, index_2 + 0x33u, ram16(g, 0u));
                                    set_near16(g, index_2 + 0x35u, ram16(g, 2u));
                                    if (value_11 == 0u) {
                                        flag_4 = flag_3;
                                    } else {
                                        flag_4 = true;
                                    }
                                    g->a = (ram8(g, 3u) << 8) | value_12;
                                    g->y = (uint8_t)g->y;
                                    g->z = value_12 == 0u;
                                    g->n = (value_12 & 0x80u) != 0u;
                                    g->v = flag_4;
                                    return;
                                }
                                if (obj8(g, OBJ_INVULNERABLE) == 0u) {
                                    set_obj8(g, OBJ_INVULNERABLE, 0x10u);
                                }
                            }
                            set_obj8(g, OBJ_STATE, 0x0Au);
                            set_near16(g, index + 0x38u, g->dp);
                            value_3 = high_byte(g->dp);
                        } else {
                            set_obj8(g, OBJ_HEALTH, 0u);
                            set_near8(g, index + OBJ_STATE, 6u);
                            set_ram8(g, 4u, 0xFFu);
                            value_3 = 0u;
                        }
                        set_obj8(g, OBJ_HEALTH, obj8(g, OBJ_HEALTH) | 0x80u);
                        value_4 = value_3;
                        flag_3 = (((value_10 ^ value_9) & ((rom8(g, SHOT_DAMAGE_TABLE + value_6) ^ 0xFFu) ^ value_9)) & 0x80u) != 0u;
                        index_2 = index;
                    } else {
                        set_ram16(g, 0u, index);
                        value_5 = rom8(g, SHOT_DAMAGE_TABLE + value_6) & 0x7Fu;
                        g->a = value_5;
                        g->x = value_5;
                        switch (value_5) {
                        case 0u: shot_reflected(g); break;
                        case 2u:
                        case 4u:
                        case 6u: shot_latches_on(g); break;
                        default: break;
                        }
                        value_4 = high_byte(g->a);
                        flag_3 = (((rom16(g, SHOT_DAMAGE_TABLE + value_8) ^ value_6) & (value_7 ^ value_6)) & 0x8000u) != 0u;
                        index_2 = ram16(g, 0u);
                    }
                    set_ram8(g, WRAM_HIT_SIDE, 0u);
                    if (near16(g, index_2 + OBJ_X_SPEED) == 0u) {
                        if (near16(g, index_2 + OBJ_X) < obj16(g, OBJ_X)) {
                            value_11 = ram8(g, 5u);
                            value_12 = ram8(g, 4u);
                            g->a = (value_4 << 8) | value_11;
                            g->x = index_2;
                            find_hit_point(g);
                            set_near16(g, index_2 + 0x33u, ram16(g, 0u));
                            set_near16(g, index_2 + 0x35u, ram16(g, 2u));
                            if (value_11 == 0u) {
                                flag_4 = flag_3;
                            } else {
                                flag_4 = true;
                            }
                            g->a = (ram8(g, 3u) << 8) | value_12;
                            g->y = (uint8_t)g->y;
                            g->z = value_12 == 0u;
                            g->n = (value_12 & 0x80u) != 0u;
                            g->v = flag_4;
                            return;
                        }
                    } else if ((near16(g, index_2 + OBJ_X_SPEED) & 0x8000u) == 0u) {
                        value_11 = ram8(g, 5u);
                        value_12 = ram8(g, 4u);
                        g->a = (value_4 << 8) | value_11;
                        g->x = index_2;
                        find_hit_point(g);
                        set_near16(g, index_2 + 0x33u, ram16(g, 0u));
                        set_near16(g, index_2 + 0x35u, ram16(g, 2u));
                        if (value_11 == 0u) {
                            flag_4 = flag_3;
                        } else {
                            flag_4 = true;
                        }
                        g->a = (ram8(g, 3u) << 8) | value_12;
                        g->y = (uint8_t)g->y;
                        g->z = value_12 == 0u;
                        g->n = (value_12 & 0x80u) != 0u;
                        g->v = flag_4;
                        return;
                    }
                    set_ram8(g, WRAM_HIT_SIDE, 0x40u);
                    value_11 = ram8(g, 5u);
                    value_12 = ram8(g, 4u);
                    g->a = (value_4 << 8) | value_11;
                    g->x = index_2;
                    find_hit_point(g);
                    set_near16(g, index_2 + 0x33u, ram16(g, 0u));
                    set_near16(g, index_2 + 0x35u, ram16(g, 2u));
                    if (value_11 == 0u) {
                        flag_4 = flag_3;
                    } else {
                        flag_4 = true;
                    }
                    g->a = (ram8(g, 3u) << 8) | value_12;
                    g->y = (uint8_t)g->y;
                    g->z = value_12 == 0u;
                    g->n = (value_12 & 0x80u) != 0u;
                    g->v = flag_4;
                    return;
                }
            }
            if ((uint16_t)(index + 0x0040u) < 0x1318u) {
                value = high_byte((uint16_t)(index + 0x0040u));
                flag = (((index ^ (index + 0x0040u)) & ((index + 0x0040u) ^ 0x0040u)) & 0x8000u) != 0u;
                index = index + 0x0040u;
                continue;
            }
            value_2 = index + 0x0040u;
            flag_2 = (((index ^ value_2) & (value_2 ^ 0x0040u)) & 0x8000u) != 0u;
            leaving = true;
            break;
        }
        if (!leaving) {
            value_2 = (value << 8) | near8(g, index + OBJ_TYPE);
            flag_2 = flag;
        }
    }
    g->a = (high_byte(value_2) << 8) | 0u;
    g->y = (uint8_t)second;
    g->z = true;
    g->n = false;
    g->v = flag_2;
}

ROUTINE(touch_enemies) {
    if (can_be_hit(g)) {
        for (uint16_t enemy = 0x0D18u; enemy < 0x10D8u; enemy = (uint16_t)(enemy + 0x40u)) {
            g->x = enemy;
            set_ram16(g, 0u, g->dp);
            if (enemy != g->dp && ram8(g, enemy) != 0u && ram8(g, (uint16_t)(enemy + OBJ_INVULNERABLE)) == 0u) {
                check_overlap(g);
                if (g->c) {
                    uint8_t type = ram8(g, (uint16_t)(enemy + OBJ_TYPE));
                    set_a8(g, type);
                    g->z = type == 0u;
                    set_ram16(g, 0u, enemy);
                    g->x &= 0xFFu;
                    g->y &= 0xFFu;
                    return;
                }
            }
            g->a = (uint16_t)(enemy + 0x40u);
        }
    }
    g->z = true;
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(absorb_enemy_shot) {
    uint16_t second = g->y;
    if (obj8(g, OBJ_INVULNERABLE) == 0u && obj8(g, OBJ_VISIBLE) != 0u) {
        uint16_t index = 0x1318u;
        do {
            if (near8(g, index) != 0u && (near8(g, index) & 0x40u) == 0u) {
                g->x = index;
                check_overlap(g);
                if (g->c) {
                    if (near8(g, index + OBJ_WEAKNESS) == 0u) {
                        g->y = (uint8_t)second;
                        return;
                    }
                    if (near8(g, index + OBJ_WEAKNESS) != 0x0Du) {
                        set_near16(g, index, 0u);
                        set_near16(g, index + OBJ_SUB_STATE, 0u);
                        set_near16(g, index + OBJ_VISIBLE, 0u);
                        set_near16(g, index + OBJ_CONTACT, 0u);
                        g->y = (uint8_t)second;
                        return;
                    }
                }
            }
            index = index + 0x0040u;
        } while (index < 0x1518u);
    }
    g->y = (uint8_t)second;
}

static void overlap(Game *g, uint16_t width) {
    if ((obj16(g, OBJ_HITBOX) & width) == 0u) {
        g->c = false;
        return;
    }
    if ((near16(g, g->x + OBJ_HITBOX) & width) == 0u) {
        g->c = false;
        return;
    }
    set_ram16(g, 4u, near16(g, g->x + OBJ_X));
    set_ram16(g, 6u, near16(g, g->x + OBJ_Y));
    set_ram16(g, 0x0Cu, obj16(g, OBJ_X));
    set_ram16(g, 0x0Eu, obj16(g, OBJ_Y));
    set_ram8(g, 8u, near8(g, g->x + OBJ_ATTR));
    set_ram8(g, 9u, obj8(g, OBJ_ATTR));
    uint16_t hitbox = (obj16(g, OBJ_HITBOX) & width);
    uint16_t own_page = g->dp;
    g->dp = 0u;
    set_ram8(g, 0u, near8(g, hitbox + OBJ_SUB_STATE) + near8(g, (near16(g, g->x + OBJ_HITBOX) & width) + OBJ_SUB_STATE));
    set_ram8(g, 1u, 0u);
    set_ram8(g, 2u, near8(g, hitbox + OBJ_STEP) + near8(g, (near16(g, g->x + OBJ_HITBOX) & width) + OBJ_STEP));
    set_ram8(g, 3u, 0u);
    uint16_t value = 0u;
    if ((near8(g, (near16(g, g->x + OBJ_HITBOX) & width)) & 0x80u) == 0u) {
        value = near8(g, (near16(g, g->x + OBJ_HITBOX) & width));
    } else {
        value = near8(g, (near16(g, g->x + OBJ_HITBOX) & width)) | 0xFF00u;
    }
    uint16_t value_2 = 0u;
    if ((ram16(g, 7u) & 0x4000u) == 0u) {
        value_2 = value;
    } else {
        value_2 = 0u - value;
    }
    set_ram16(g, 0x0Au, value_2);
    set_ram16(g, 0x10u, 0u);
    uint16_t value_3 = 0u;
    if ((near8(g, hitbox) & 0x80u) == 0u) {
        value_3 = near8(g, hitbox);
    } else {
        value_3 = near8(g, hitbox) | 0xFF00u;
    }
    uint16_t value_4 = 0u;
    if ((ram16(g, 8u) & 0x4000u) == 0u) {
        value_4 = value_3;
    } else {
        value_4 = 0u - value_3;
    }
    uint16_t value_57 = ((value_4 + ram16(g, 0x0Cu)) - ram16(g, 4u)) - ram16(g, 0x0Au);
    uint16_t value_5 = 0u;
    if ((value_57 & 0x8000u) == 0u) {
        value_5 = value_57;
    } else {
        add_ram16(g, 0x10u, -1);
        uint16_t value_56 = 0u - value_57;
        value_5 = value_56;
    }
    set_ram16(g, 4u, value_5);
    uint16_t value_50 = ram16(g, 0u);
    uint16_t value_51 = ram16(g, 4u);
    set_ram16(g, 4u, (value_50 - value_51) + 1u);
    uint16_t value_6 = 0u;
    if ((ram16(g, 0x0Fu) & 0x8000u) != 0u) {
        value_6 = ram16(g, 4u);
    } else {
        value_6 = 0u - ram16(g, 4u);
    }
    set_ram16(g, 0u, value_6);
    bool flag = false;
    bool flag_2 = false;
    uint16_t value_43 = 0u;
    uint8_t value_44 = 0u;
    uint8_t value_45 = 0u;
    uint8_t value_46 = 0u;
    uint8_t value_47 = 0u;
    uint8_t value_48 = 0u;
    uint8_t value_49 = 0u;
    if (value_50 < value_51) {
        value_43 = value_6;
        flag = value_50 >= value_51;
        flag_2 = (ram16(g, 0x0Fu) & 0x4000u) != 0u;
        value_44 = high_byte(g->y);
        value_45 = (uint8_t)g->y;
        value_46 = high_byte(g->x);
        value_47 = (uint8_t)g->x;
        value_48 = high_byte(own_page);
        value_49 = own_page;
    } else {
        uint16_t value_7 = 0u;
        if ((near8(g, (near16(g, g->x + OBJ_HITBOX) & width) + OBJ_STATE) & 0x80u) == 0u) {
            value_7 = near8(g, (near16(g, g->x + OBJ_HITBOX) & width) + OBJ_STATE);
        } else {
            value_7 = near8(g, (near16(g, g->x + OBJ_HITBOX) & width) + OBJ_STATE) | 0xFF00u;
        }
        uint16_t index = 0u;
        uint8_t value_10 = 0u;
        uint8_t value_11 = 0u;
        uint8_t value_12 = 0u;
        uint8_t value_13 = 0u;
        uint8_t value_14 = 0u;
        uint16_t value_8 = 0u;
        uint8_t value_9 = 0u;
        if ((ram16(g, 7u) & 0x8000u) == 0u) {
            value_8 = value_7;
            index = hitbox;
            value_9 = high_byte(g->y);
            value_10 = (uint8_t)g->y;
            value_11 = high_byte(g->x);
            value_12 = (uint8_t)g->x;
            value_13 = high_byte(own_page);
            value_14 = own_page;
        } else {
            value_8 = 0u - value_7;
            index = hitbox;
            value_9 = high_byte(g->y);
            value_10 = (uint8_t)g->y;
            value_11 = high_byte(g->x);
            value_12 = (uint8_t)g->x;
            value_13 = high_byte(own_page);
            value_14 = own_page;
        }
        set_ram16(g, 0x0Au, value_8);
        set_ram16(g, 0x10u, 0u);
        uint16_t value_15 = 0u;
        uint8_t value_16 = 0u;
        uint8_t value_17 = 0u;
        uint8_t value_18 = 0u;
        uint8_t value_19 = 0u;
        uint8_t value_20 = 0u;
        uint8_t value_21 = 0u;
        if ((near8(g, index + OBJ_STATE) & 0x80u) == 0u) {
            value_15 = near8(g, index + OBJ_STATE);
            value_16 = value_9;
            value_17 = value_10;
            value_18 = value_11;
            value_19 = value_12;
            value_20 = value_13;
            value_21 = value_14;
        } else {
            value_15 = near8(g, index + OBJ_STATE) | 0xFF00u;
            value_16 = value_9;
            value_17 = value_10;
            value_18 = value_11;
            value_19 = value_12;
            value_20 = value_13;
            value_21 = value_14;
        }
        uint16_t value_22 = 0u;
        uint8_t value_23 = 0u;
        uint8_t value_24 = 0u;
        uint8_t value_25 = 0u;
        uint8_t value_26 = 0u;
        uint8_t value_27 = 0u;
        uint8_t value_28 = 0u;
        if ((ram16(g, 8u) & 0x8000u) == 0u) {
            value_22 = value_15;
            value_23 = value_16;
            value_24 = value_17;
            value_25 = value_18;
            value_26 = value_19;
            value_27 = value_20;
            value_28 = value_21;
        } else {
            value_22 = 0u - value_15;
            value_23 = value_16;
            value_24 = value_17;
            value_25 = value_18;
            value_26 = value_19;
            value_27 = value_20;
            value_28 = value_21;
        }
        uint16_t value_53 = ((value_22 + ram16(g, 0x0Eu)) - ram16(g, 6u)) - ram16(g, 0x0Au);
        uint16_t value_29 = 0u;
        uint8_t value_30 = 0u;
        uint8_t value_31 = 0u;
        uint8_t value_32 = 0u;
        uint8_t value_33 = 0u;
        uint8_t value_34 = 0u;
        uint8_t value_35 = 0u;
        if ((value_53 & 0x8000u) == 0u) {
            value_29 = value_53;
            value_30 = value_23;
            value_31 = value_24;
            value_32 = value_25;
            value_33 = value_26;
            value_34 = value_27;
            value_35 = value_28;
        } else {
            add_ram16(g, 0x10u, -1);
            uint16_t value_52 = 0u - value_53;
            value_29 = value_52;
            value_30 = value_23;
            value_31 = value_24;
            value_32 = value_25;
            value_33 = value_26;
            value_34 = value_27;
            value_35 = value_28;
        }
        set_ram16(g, 6u, value_29);
        uint16_t value_54 = ram16(g, 2u);
        uint16_t value_55 = ram16(g, 6u);
        set_ram16(g, 6u, (value_54 - value_55) + 1u);
        uint16_t value_36 = 0u;
        uint8_t value_37 = 0u;
        uint8_t value_38 = 0u;
        uint8_t value_39 = 0u;
        uint8_t value_40 = 0u;
        uint8_t value_41 = 0u;
        uint8_t value_42 = 0u;
        if ((ram16(g, 0x0Fu) & 0x8000u) != 0u) {
            value_36 = ram16(g, 6u);
            value_37 = value_30;
            value_38 = value_31;
            value_39 = value_32;
            value_40 = value_33;
            value_41 = value_34;
            value_42 = value_35;
        } else {
            value_36 = 0u - ram16(g, 6u);
            value_37 = value_30;
            value_38 = value_31;
            value_39 = value_32;
            value_40 = value_33;
            value_41 = value_34;
            value_42 = value_35;
        }
        set_ram16(g, 2u, value_36);
        value_43 = value_36;
        flag = value_54 >= value_55;
        flag_2 = (ram16(g, 0x0Fu) & 0x4000u) != 0u;
        value_44 = value_37;
        value_45 = value_38;
        value_46 = value_39;
        value_47 = value_40;
        value_48 = value_41;
        value_49 = value_42;
    }
    g->dp = (value_48 << 8) | value_49;
    g->a = value_43;
    g->x = (value_46 << 8) | value_47;
    g->y = (value_44 << 8) | value_45;
    g->c = flag;
    g->v = flag_2;
}

ROUTINE(check_overlap) {
    overlap(g, 0xFFFFu);
}

void check_overlap_in_first_page(Game *g) {
    overlap(g, 0xFFu);
}

ROUTINE(damage_player) {
    if (obj8(g, OBJ_DAMAGE) == 0u || (obj8(g, OBJ_DAMAGE) & 0x80u) != 0u) {
        set_a8(g, 1u);
        g->y = (uint8_t)g->y;
        g->z = false;
        g->n = false;
        return;
    }
    add_ram8(g, WRAM_PLAYER_INVULNERABLE, 1);
    add_ram8(g, WRAM_PLAYER_HURT_OFF, 1);
    set_ram8(g, 0u, obj8(g, OBJ_DAMAGE));
    set_ram8(g, 1u, 0u);
    uint16_t value_2 = 0u;
    if (ram8(g, WRAM_PLAYER_CHARACTER) != 0u) {
        value_2 = (high_byte(g->a) << 8) | ram8(g, WRAM_PLAYER_CHARACTER);
    } else if ((ram8(g, WRAM_RIDE_ARMOURS_AND_CHIPS) & 0x20u) == 0u) {
        value_2 = (high_byte(g->a) << 8) | ram8(g, WRAM_RIDE_ARMOURS_AND_CHIPS);
    } else if ((ram8(g, WRAM_PLAYER_SHOT_CONTROL) & 0x80u) != 0u) {
        value_2 = (high_byte(g->a) << 8) | ram8(g, WRAM_PLAYER_SHOT_CONTROL);
    } else if ((ram16(g, WRAM_HYPER_ENERGY) & 0x3FFFu) >= 0x1C00u) {
        value_2 = ram16(g, WRAM_HYPER_ENERGY) & 0x3FFFu;
    } else {
        add_ram16(g, 1u, 1);
        set_ram16(g, WRAM_HYPER_ENERGY, ram16(g, WRAM_HYPER_ENERGY) & 0x3FFFu);
        uint16_t value_5 = (obj8(g, OBJ_DAMAGE) << 6) + ram16(g, WRAM_HYPER_ENERGY);
        uint16_t value = 0u;
        if (value_5 < 0x1C00u) {
            value = value_5;
        } else {
            add_ram16(g, 1u, -1);
            add_ram16(g, 1u, -1);
            play_sound_centred(g, 0x18u);
            set_ram8(g, WRAM_PLAYER_SHOT_CONTROL, ram8(g, WRAM_PLAYER_SHOT_CONTROL) | 2u);
            value = 0x1C00u;
        }
        set_ram16(g, WRAM_HYPER_ENERGY, value | 0xC000u);
        value_2 = ram16(g, WRAM_HYPER_ENERGY);
    }
    armour_reduce_damage(g);
    uint8_t value_4 = 0u;
    uint16_t x = 0u;
    if ((ram8(g, 1u) & 0x80u) == 0u) {
        uint8_t value_3 = 0u;
        if (ram8(g, 1u) == 0u) {
            if (ram8(g, WRAM_PLAYER_SUB_STATE) == 0x0Cu) {
                set_ram8(g, WRAM_PLAYER_HEALTH, (ram8(g, WRAM_PLAYER_HEALTH) & 0x7Fu) - ram8(g, 0u));
                if (ram8(g, WRAM_PLAYER_HEALTH) != 0u && (ram8(g, WRAM_PLAYER_HEALTH) & 0x80u) == 0u) {
                    set_ram8(g, WRAM_PLAYER_FORCED_STATE, 0x8Eu);
                    set_ram8(g, WRAM_PLAYER_SCENE_FLAGS, ram8(g, WRAM_PLAYER_SCENE_FLAGS) & 0x7Fu);
                } else {
                    set_ram8(g, WRAM_PLAYER_HEALTH, 0u);
                    set_ram8(g, WRAM_PLAYER_FORCED_STATE, 0x8Cu);
                    set_ram8(g, WRAM_PLAYER_SCENE_FLAGS, ram8(g, WRAM_PLAYER_SCENE_FLAGS) & 0x7Fu);
                }
                set_ram8(g, WRAM_PLAYER_HEALTH, ram8(g, WRAM_PLAYER_HEALTH) | 0x80u);
                x = obj16(g, OBJ_X);
                if (x < ram16(g, WRAM_PLAYER_X)) {
                    value_4 = 0u;
                } else {
                    value_4 = 0x40u;
                }
                set_ram8(g, WRAM_PLAYER_FACING, value_4);
                g->a = (high_byte(value_2) << 8) | 1u;
                g->y = (uint8_t)x;
                g->z = false;
                g->n = false;
                return;
            }
            value_3 = 0x0Du;
        } else {
            value_3 = 0x0Eu;
        }
        play_sound_centred(g, value_3);
    }
    set_ram8(g, WRAM_PLAYER_HEALTH, (ram8(g, WRAM_PLAYER_HEALTH) & 0x7Fu) - ram8(g, 0u));
    if (ram8(g, WRAM_PLAYER_HEALTH) != 0u && (ram8(g, WRAM_PLAYER_HEALTH) & 0x80u) == 0u) {
        set_ram8(g, WRAM_PLAYER_FORCED_STATE, 0x8Eu);
        set_ram8(g, WRAM_PLAYER_SCENE_FLAGS, ram8(g, WRAM_PLAYER_SCENE_FLAGS) & 0x7Fu);
    } else {
        set_ram8(g, WRAM_PLAYER_HEALTH, 0u);
        set_ram8(g, WRAM_PLAYER_FORCED_STATE, 0x8Cu);
        set_ram8(g, WRAM_PLAYER_SCENE_FLAGS, ram8(g, WRAM_PLAYER_SCENE_FLAGS) & 0x7Fu);
    }
    set_ram8(g, WRAM_PLAYER_HEALTH, ram8(g, WRAM_PLAYER_HEALTH) | 0x80u);
    x = obj16(g, OBJ_X);
    if (x < ram16(g, WRAM_PLAYER_X)) {
        value_4 = 0u;
    } else {
        value_4 = 0x40u;
    }
    set_ram8(g, WRAM_PLAYER_FACING, value_4);
    g->a = (high_byte(value_2) << 8) | 1u;
    g->y = (uint8_t)x;
    g->z = false;
    g->n = false;
}

ROUTINE(armour_reduce_damage) {
    if (ram8(g, WRAM_PLAYER_CHARACTER) == 0u && (ram8(g, WRAM_ARMOUR) & 4u) != 0u) {
        set_ram8(g, 0u, ram8(g, 0u) >> 1);
        if ((ram8(g, WRAM_PLAYER_FLAGS) & 0xC0u) != 0xC0u) {
            if ((ram8(g, WRAM_PLAYER_FLAGS) & 0x30u) != 0x30u) {
                if ((ram8(g, WRAM_RIDE_ARMOURS_AND_CHIPS) & 0x40u) != 0u) {
                    set_ram8(g, WRAM_PLAYER_FLAGS, ram8(g, WRAM_PLAYER_FLAGS) | 0x20u);
                } else {
                    set_ram8(g, WRAM_PLAYER_FLAGS, ram8(g, WRAM_PLAYER_FLAGS) | 0x80u);
                }
            } else {
                add_ram8(g, 0u, -1);
                add_ram8(g, 0u, -1);
            }
        } else {
            add_ram8(g, 0u, -1);
            set_ram8(g, WRAM_PLAYER_FLAGS, ram8(g, WRAM_PLAYER_FLAGS) & 0x7Fu);
        }
        if (ram8(g, 0u) == 0u || (ram8(g, 0u) & 0x80u) != 0u) {
            set_ram8(g, 0u, 1u);
        }
    }
}

ROUTINE(shot_reflected) {
    set_near8(g, ram16(g, 0u) + OBJ_STATE, 4u);
    set_near8(g, ram16(g, 0u) + OBJ_SUB_STATE, 0u);
    if (near8(g, ram16(g, 0u) + OBJ_TYPE) != 0x12u) {
        set_near8(g, ram16(g, 0u) + OBJ_INVULNERABLE, near8(g, ram16(g, 0u) + OBJ_INVULNERABLE) + 1u);
        play_sound_here(g, 0x2Au);
    }
    set_ram8(g, 4u, 0u);
    add_ram8(g, 5u, 1);
}

ROUTINE(shot_latches_on) {
    set_near8(g, ram16(g, 0u) + OBJ_STATE, 6u);
    set_near8(g, ram16(g, 0u) + OBJ_SUB_STATE, 0xFFu);
    set_near8(g, ram16(g, 0u) + OBJ_STEP, (uint8_t)g->x);
    set_obj8(g, OBJ_STATE, 0x0Au);
    set_obj16(g, 0x33u, (high_byte(g->a) << 8) | 0x0Au);
    set_obj16(g, 0x33u, ram16(g, 0u));
    set_near16(g, ram16(g, 0u) + 0x38u, g->dp);
    set_ram8(g, 4u, 0u);
    g->a = g->dp;
}
