#include "player/common.h"

#define WEAPON_PARASITIC_BOMB 0x04u
#define WEAPON_TRIAD_THUNDER 0x06u
#define WEAPON_RAY_SPLASHER 0x0Au
#define WEAPON_TORNADO_FANG 0x10u
#define WEAPON_HYPER 0x12u
#define CONTROL_FREE_SHOTS 0x08u
#define CONTROL_NO_SHOOTING 0x20u
#define FLAG_HYPER_SOUND 0x40u
#define LEVEL_SABRE 0x20u
#define ACTION_SABRE 8u
#define SHOT_DASH 6u
#define SHOT_MUZZLE 0x3Cu
#define SPEED_RUN_DASH 0x0375u
#define TILE_WATER_SURFACE 0x0Eu

ROUTINE(check_forced_state) {
    uint8_t answer = obj8(g, PLAYER_SUB_STATE);
    if (answer == 0x58u) {
        g->c = obj8(g, PLAYER_FORCED_STATE) >= 0x8Cu;
        answer = obj8(g, PLAYER_FORCED_STATE) == 0x8Cu ? 1u : 0u;
        g->z = answer == 0u;
    } else {
        g->c = answer == 0x0Cu || answer >= 0x58u;
        g->z = answer == 0x0Cu;
    }
    set_a8(g, answer);
}

ROUTINE(player_to_stand) {
    set_obj8(g, PLAYER_DASHING, 0u);
    set_obj8(g, PLAYER_FLOOR_SNAP_OFF, 0u);
    set_obj8(g, PLAYER_SUB_STATE, 0u);
    set_obj8(g, PLAYER_STEP, 0u);
}

ROUTINE(player_to_walk) {
    set_obj8(g, PLAYER_DASHING, 0u);
    enter_state(g, 0x04u);
}

static void jump_from_walk(Game *g) {
    uint16_t speed = obj16(g, PLAYER_X_SPEED);
    if (speed & 0x8000u) {
        speed = (uint16_t)(0u - speed);
    }
    set_obj16(g, PLAYER_RUN_SPEED, speed);
    if (speed != 0x01C8u && speed != 0x0198u) {
        set_state_speed(g);
        return;
    }
    set_obj16(g, PLAYER_Y_SPEED, speed == 0x01C8u ? 0x0621u : 0x05C9u);
    set_obj8(g, PLAYER_Y_ACCEL, 0x40u);
}

ROUTINE(player_to_jump) {
    bool walking = obj8(g, PLAYER_SUB_STATE) == 0x04u;
    set_obj8(g, PLAYER_FLOOR_SNAP_OFF, 8u);
    enter_state(g, 0x06u);
    if (walking) {
        jump_from_walk(g);
    } else if (obj8(g, PLAYER_DASHING) != 0u) {
        set_obj16(g, PLAYER_RUN_SPEED, SPEED_RUN_DASH);
        set_state_speed(g);
    } else {
        set_state_speed(g);
        player_set_run_speed(g);
    }
}

ROUTINE(player_to_fall) {
    enter_state(g, 0x08u);
    set_obj8(g, PLAYER_FLOOR_SNAP_OFF, 8u);
}

ROUTINE(player_to_land) {
    set_obj8(g, PLAYER_DASHING, 0u);
    set_obj8(g, PLAYER_WALL_DASH_OFF, 0u);
    set_obj8(g, PLAYER_FLOOR_SNAP_OFF, 0u);
    enter_state(g, 0x0Au);
}

ROUTINE(player_to_hurt) {
    set_obj8(g, PLAYER_WALL_DASH_OFF, 0u);
    enter_state(g, 0x0Eu);
}

ROUTINE(player_to_wall_slide) {
    set_obj8(g, PLAYER_DASHING, 0u);
    set_obj8(g, PLAYER_FLOOR_SNAP_OFF, 0u);
    set_obj8(g, PLAYER_WALL_DASH_OFF, 0u);
    enter_state(g, 0x12u);
}

ROUTINE(player_to_first_shot) {
    enter_state(g, 0x4Au);
}

ROUTINE(player_to_air_first_shot) {
    enter_state(g, 0x4Eu);
}

ROUTINE(player_to_ladder_climb) {
    enter_state(g, 0x2Au);
}

static void answer_if_wall_is_clear(Game *g, bool may_dash) {
    if (may_dash) {
        check_wall_ahead(g);
        may_dash = !g->c;
    }
    set_a8(g, may_dash ? 0u : 1u);
    g->z = may_dash;
}

ROUTINE(check_can_dash) {
    uint8_t state = obj8(g, PLAYER_SUB_STATE);
    answer_if_wall_is_clear(g, state == 0x00u || state == 0x02u || state == 0x04u || state == 0x0Au);
}

ROUTINE(check_water_surface) {
    set_obj8(g, PLAYER_PROBE_X, 0u);
    set_obj8(g, PLAYER_PROBE_Y, 0x10u);
    probe_terrain_long(g);
    g->z = (uint8_t)g->a == TILE_WATER_SURFACE;
    if (!g->z) {
        set_obj8(g, PLAYER_PROBE_X, 0u);
        set_obj8(g, PLAYER_PROBE_Y, 0u);
        probe_terrain_long(g);
        g->z = (uint8_t)g->a == TILE_WATER_SURFACE;
    }
}

static bool may_not_shoot(Game *g) {
    uint8_t weapon = obj8(g, PLAYER_WEAPON);
    bool special = weapon != 0u && weapon != WEAPON_HYPER;
    set_a8(g, CONTROL_NO_SHOOTING);
    if ((obj8(g, PLAYER_SHOT_CONTROL) & CONTROL_NO_SHOOTING) != 0u) {
        return true;
    }
    if (special || obj8(g, PLAYER_SHOT_LEVEL) == 0u) {
        set_a8(g, obj8(g, PLAYER_SHOT_COUNT));
        if (obj8(g, PLAYER_SHOT_COUNT) >= obj8(g, PLAYER_SHOT_LIMIT)) {
            return true;
        }
    }
    set_a8(g, ram8(g, WRAM_SHOT_FIRED));
    if ((uint8_t)g->a != 0u) {
        return true;
    }
    if (special) {
        set_a8(g, obj8(g, PLAYER_SCENE_FLAGS));
        if ((g->a & 4u) != 0u) {
            return true;
        }
        set_a8(g, obj8(g, PLAYER_BIG_SHOT_COUNT));
        if ((uint8_t)g->a != 0u) {
            return true;
        }
    }
    if (obj8(g, PLAYER_SHOT_LEVEL) == LEVEL_SABRE) {
        set_obj8(g, PLAYER_NEXT_ACTION, ACTION_SABRE);
        set_a8(g, ACTION_SABRE);
        return true;
    }
    return false;
}

static void announce_shot(Game *g) {
    set_a8(g, (uint8_t)(g->a + 1u));
    set_ram8(g, WRAM_SHOT_FIRED, (uint8_t)g->a);
    play_shot_sound(g);
    if ((obj8(g, PLAYER_MOVE_FLAGS) & FLAG_HYPER_SOUND) != 0u) {
        clear_bits(g, PLAYER_MOVE_FLAGS, FLAG_HYPER_SOUND);
        play_sound_centred(g, 3u);
    }
}

static void take_shot_slot(Game *g) {
    add_obj8(g, PLAYER_SHOT_COUNT, 1);
    activate_slot(g);
    set_field8(g, g->x, OBJ_TILE_BASE, obj8(g, PLAYER_SHOT_LEVEL) != 0u ? obj8(g, PLAYER_SHOT_TILE_OFFSET) : 0u);
    set_field8(g, g->x, OBJ_PARAM, obj8(g, PLAYER_WEAPON) != 0u ? 0u : obj8(g, PLAYER_CHARACTER));
}

static uint8_t moving_pose(Game *g) {
    return (obj8(g, PLAYER_FRAME_FLAGS) & 0x0Fu) + ram8(g, 0x0000u);
}

static void show_moving_shot(Game *g) {
    uint16_t slot = g->x;
    set_obj8(g, PLAYER_SHOOT_POSE_TIMER, obj8(g, PLAYER_WEAPON) == WEAPON_RAY_SPLASHER ? 0x3Cu : 0x10u);
    set_obj8(g, PLAYER_SHOOT_POSE_OFFSET, 0u);
    set_ram8(g, 0x0001u, obj8(g, PLAYER_ANIM_TIMER));
    set_anim_here(g, moving_pose(g));
    g->x = slot;
    uint8_t muzzle = moving_pose(g) << 1;
    set_field8(g, slot, SHOT_MUZZLE, muzzle);
    set_ram8(g, WRAM_PLAYER_MUZZLE, muzzle);
    set_a8(g, ram8(g, 0x0001u));
    set_obj8(g, PLAYER_ANIM_TIMER, (uint8_t)g->a);
}

static void fire_while_moving(Game *g) {
    if (may_not_shoot(g)) {
        return;
    }
    find_shot_slot(g);
    if (!g->z) {
        return;
    }
    choose_shot(g);
    if (g->z) {
        return;
    }
    announce_shot(g);
    if (obj8(g, PLAYER_SHOT_BLOCKED) != 0u) {
        set_a8(g, obj8(g, PLAYER_SHOT_BLOCKED));
        return;
    }
    take_shot_slot(g);
    g->y = (uint16_t)((g->a & 0xFF00u) | ram8(g, WRAM_SHOT_FIRED));
    uint8_t reaction = rom8(g, SHOOT_WHILE_MOVING_DATA + g->y);
    set_a8(g, reaction);
    if (reaction == 1u) {
        show_moving_shot(g);
    } else if (reaction != 0u) {
        set_obj8(g, PLAYER_NEXT_ACTION, reaction);
    }
}

ROUTINE(shoot_while_moving) {
    set_ram8(g, 0x0000u, (uint8_t)g->a);
    fire_while_moving(g);
    set_obj8(g, PLAYER_SHOT_LEVEL, 0u);
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(shoot_standing) {
    uint16_t second = g->y;
    set_ram8(g, 0u, (uint8_t)g->a);
    uint8_t index = 0u;
    if ((obj8(g, PLAYER_SHOT_CONTROL) & 0x20u) == 0u) {
        if (obj8(g, PLAYER_SHOT_COUNT) >= obj8(g, PLAYER_SHOT_LIMIT)) {
            index = (uint8_t)g->x;
        } else {
            set_obj8(g, PLAYER_SHOT_LIMIT, rom8(g, APPLY_MENU_WEAPON_PLAYER_SHOT_LIMIT + (obj8(g, PLAYER_WEAPON) >> 1)));
            if (ram8(g, WRAM_SHOT_FIRED) == 0u) {
                uint8_t index_3 = 0u;
                uint8_t index_4 = 0u;
                if (obj8(g, PLAYER_WEAPON) != 0u && obj8(g, PLAYER_WEAPON) != 0x12u) {
                    if ((obj8(g, PLAYER_SCENE_FLAGS) & 4u) != 0u) {
                        index = obj8(g, PLAYER_WEAPON) >> 1;
                        set_obj8(g, PLAYER_SHOT_LEVEL, 0u);
                        g->x = index;
                        g->y = (uint8_t)g->y;
                        return;
                    }
                    if (obj8(g, PLAYER_BIG_SHOT_COUNT) != 0u) {
                        index_3 = obj8(g, PLAYER_WEAPON) >> 1;
                        index_4 = (uint8_t)g->y;
                        set_obj8(g, PLAYER_SHOT_LEVEL, 0u);
                        g->x = index_3;
                        g->y = index_4;
                        return;
                    }
                }
                if (obj8(g, PLAYER_SHOT_LEVEL) != 0x20u) {
                    find_shot_slot(g);
                    if (!g->z) {
                        index_3 = (uint8_t)g->x;
                        index_4 = second;
                    } else {
                        choose_shot(g);
                        uint16_t slot = g->x;
                        uint16_t result = g->a;
                        uint16_t second_2 = g->y;
                        if (g->z) {
                            index_3 = (uint8_t)g->x;
                            index_4 = (uint8_t)g->y;
                        } else {
                            set_ram8(g, WRAM_SHOT_FIRED, (uint8_t)g->a + 1u);
                            play_shot_sound(g);
                            if ((obj8(g, PLAYER_MOVE_FLAGS) & 0x40u) != 0u) {
                                set_obj8(g, PLAYER_MOVE_FLAGS, obj8(g, PLAYER_MOVE_FLAGS) & 0xBFu);
                                if (obj8(g, PLAYER_WEAPON) != 0x12u) {
                                    play_sound_centred(g, 3u);
                                }
                            }
                            if (obj8(g, PLAYER_SHOT_BLOCKED) != 0u) {
                                index_3 = slot;
                                index_4 = second_2;
                            } else {
                                add_obj8(g, PLAYER_SHOT_COUNT, 1);
                                set_near8(g, slot, near8(g, slot) + 1u);
                                set_near8(g, slot + OBJ_TILE_BASE, 0u);
                                if (obj8(g, PLAYER_SHOT_LEVEL) != 0u) {
                                    set_near8(g, slot + OBJ_TILE_BASE, obj8(g, PLAYER_SHOT_TILE_OFFSET));
                                }
                                uint16_t index_2 = 0u;
                                if (obj8(g, PLAYER_WEAPON) != 0u) {
                                    index_2 = 0u;
                                } else {
                                    index_2 = obj16(g, PLAYER_CHARACTER);
                                }
                                set_near8(g, slot + OBJ_PARAM, index_2);
                                uint16_t value_2 = (high_byte(result) << 8) | ram8(g, WRAM_SHOT_FIRED);
                                if (rom8(g, SHOOT_WHILE_MOVING_DATA + value_2) == 0u) {
                                    index_3 = slot;
                                    index_4 = ram8(g, WRAM_SHOT_FIRED);
                                } else if (rom8(g, SHOOT_WHILE_MOVING_DATA + value_2) < 2u) {
                                    uint8_t value = 0u;
                                    if (obj8(g, PLAYER_WEAPON) != 0x0Au) {
                                        value = 0x10u;
                                    } else {
                                        value = 0x3Cu;
                                    }
                                    set_obj8(g, PLAYER_SHOOT_POSE_TIMER, value);
                                    set_obj8(g, PLAYER_SHOOT_POSE_OFFSET, 0u);
                                    set_near8(g, slot + 0x3Cu, ram8(g, 0u) << 1);
                                    set_ram8(g, WRAM_PLAYER_MUZZLE, near8(g, slot + 0x3Cu));
                                    set_a8(g, ram8(g, 0u));
                                    player_set_anim(g);
                                    index_3 = (uint8_t)g->x;
                                    index_4 = (uint8_t)g->y;
                                } else {
                                    set_obj8(g, PLAYER_NEXT_ACTION, rom8(g, SHOOT_WHILE_MOVING_DATA + value_2));
                                    index_3 = slot;
                                    index_4 = ram8(g, WRAM_SHOT_FIRED);
                                }
                            }
                        }
                    }
                } else {
                    set_obj8(g, PLAYER_SHOT_LEVEL, 0u);
                    set_obj8(g, PLAYER_NEXT_ACTION, 8u);
                    index_3 = obj8(g, PLAYER_WEAPON) >> 1;
                    index_4 = (uint8_t)g->y;
                }
                set_obj8(g, PLAYER_SHOT_LEVEL, 0u);
                g->x = index_3;
                g->y = index_4;
                return;
            }
            index = obj8(g, PLAYER_WEAPON) >> 1;
        }
    } else {
        index = (uint8_t)g->x;
    }
    set_obj8(g, PLAYER_SHOT_LEVEL, 0u);
    g->x = index;
    g->y = (uint8_t)g->y;
}

static bool charged_shot_refused(Game *g) {
    uint8_t weapon = obj8(g, PLAYER_WEAPON);
    if (obj8(g, PLAYER_SHOT_LEVEL) <= 1u || weapon == 0u) {
        return false;
    }
    switch (weapon) {
    case WEAPON_PARASITIC_BOMB:
    case WEAPON_TORNADO_FANG: return true;
    case WEAPON_TRIAD_THUNDER:
    case WEAPON_HYPER: return obj8(g, PLAYER_JUMP_FROM_AIR) != 0u;
    default: return (obj8(g, PLAYER_SHOT_COUNT) | obj8(g, PLAYER_BIG_SHOT_COUNT) | obj8(g, PLAYER_SHOT_TRAIL_COUNT)) != 0u;
    }
}

static bool weapon_picks_shot(Game *g) {
    if ((obj8(g, PLAYER_SHOT_CONTROL) & CONTROL_FREE_SHOTS) == 0u) {
        set_a8(g, obj8(g, PLAYER_SHOT_LEVEL));
        spend_weapon_energy(g);
        if (g->c) {
            return false;
        }
    }
    if (obj8(g, PLAYER_WEAPON) == WEAPON_HYPER) {
        return true;
    }
    g->x = (uint16_t)((g->a & 0xFF00u) | (uint8_t)((obj8(g, PLAYER_WEAPON) >> 1) + ram8(g, 0x0004u)));
    uint8_t type = rom8(g, CHOOSE_SHOT_DATA + g->x);
    if ((type & 0x80u) != 0u) {
        set_a8(g, type);
        g->z = false;
        return false;
    }
    set_field8(g, g->y, OBJ_TYPE, type);
    return true;
}

ROUTINE(choose_shot) {
    if (charged_shot_refused(g)) {
        set_a8(g, 0u);
        g->z = true;
        return;
    }
    g->y = g->x;
    set_ram8(g, 0x0006u, obj8(g, PLAYER_CHARACTER) << 2);
    uint8_t row = (obj8(g, PLAYER_SHOT_LEVEL) >> 1) + ram8(g, 0x0006u);
    uint8_t type = rom8(g, CHOOSE_SHOT_TYPE + ((g->a & 0xFF00u) | row));
    if (type == 0u && obj8(g, PLAYER_DASHING) != 0u && obj8(g, PLAYER_DASH_SHOT_COUNT) == 0u) {
        type = SHOT_DASH;
    }
    set_field8(g, g->y, OBJ_TYPE, type);
    set_field8(g, g->y, OBJ_LAYER, 0u);
    if (obj8(g, PLAYER_WEAPON) != 0u && !weapon_picks_shot(g)) {
        return;
    }
    set_a8(g, field8(g, g->y, OBJ_TYPE));
    g->x = g->y;
    g->z = g->x == 0u;
}

ROUTINE(spend_weapon_energy_long) {
    spend_weapon_energy(g);
}

ROUTINE(spend_weapon_energy) {
    set_ram16(g, 6u, (uint8_t)g->a);
    uint16_t value_3 = 0u;
    if (ram8(g, WRAM_PLAYER_WEAPON) == 0u) {
        value_3 = (uint8_t)g->a;
    } else {
        set_ram16(g, 2u, rom16(g, SPEND_WEAPON_ENERGY_DATA + ram8(g, WRAM_PLAYER_WEAPON)));
        if ((ram8(g, WRAM_ARMOUR) & 5u) == 5u) {
            set_ram16(g, 2u, ram16(g, 2u) >> 1);
        }
        uint16_t value_5 = ram16(g, WRAM_SUB_TANKS + 2u + ram8(g, WRAM_PLAYER_WEAPON)) & 0x3FFFu;
        if (value_5 == 0u) {
            g->a = value_5;
            g->x = ram8(g, WRAM_PLAYER_WEAPON);
            g->c = true;
            g->z = true;
            return;
        }
        uint16_t value_4 = value_5 - ram16(g, 2u);
        uint16_t value = 0u;
        if ((value_4 & 0x8000u) == 0u) {
            value = value_4;
        } else {
            value = 0u;
        }
        set_ram16(g, WRAM_SUB_TANKS + 2u + ram8(g, WRAM_PLAYER_WEAPON), value | 0xC000u);
        set_ram16(g, 4u, 0u);
        if (ram8(g, 6u) != 4u) {
            value_3 = ram8(g, 6u);
        } else {
            set_ram16(g, 2u, rom16(g, SPEND_WEAPON_ENERGY_DATA_2 + ram8(g, WRAM_PLAYER_WEAPON)));
            if ((ram8(g, WRAM_ARMOUR) & 1u) != 0u) {
                set_ram16(g, 2u, ram16(g, 2u) >> 1);
            }
            uint16_t value_6 = (ram16(g, WRAM_SUB_TANKS + 2u + ram8(g, WRAM_PLAYER_WEAPON)) & 0x3FFFu) - ram16(g, 2u);
            uint16_t value_2 = 0u;
            if ((value_6 & 0x8000u) == 0u) {
                value_2 = value_6;
            } else {
                value_2 = 0u;
            }
            set_ram16(g, WRAM_SUB_TANKS + 2u + ram8(g, WRAM_PLAYER_WEAPON), value_2 | 0xC000u);
            set_ram16(g, 4u, 0x000Bu);
            value_3 = 0x000Bu;
        }
    }
    g->a = value_3;
    g->x = ram8(g, WRAM_PLAYER_WEAPON);
    g->c = false;
    g->z = g->y == 0u;
}

ROUTINE(step_anim_or_end_shot) {
    set_ram8(g, 0u, (uint8_t)g->a);
    uint8_t index = 0u;
    uint8_t index_2 = 0u;
    if ((obj8(g, PLAYER_SHOOT_POSE_TIMER) & 0x80u) != 0u) {
        index = (uint8_t)g->x;
        index_2 = (uint8_t)g->y;
    } else {
        add_obj8(g, PLAYER_SHOOT_POSE_TIMER, -1);
        if ((obj8(g, PLAYER_SHOOT_POSE_TIMER) & 0x80u) == 0u) {
            index = (uint8_t)g->x;
            index_2 = (uint8_t)g->y;
        } else {
            set_obj8(g, PLAYER_SHOOT_POSE_OFFSET, 0x50u);
            set_ram8(g, 1u, obj8(g, PLAYER_ANIM_TIMER));
            set_a8(g, (obj8(g, PLAYER_FRAME_FLAGS) & 0x0Fu) + ram8(g, 0u));
            player_set_anim(g);
            set_obj8(g, PLAYER_ANIM_TIMER, ram8(g, 1u));
            index = (uint8_t)g->x;
            index_2 = (uint8_t)g->y;
        }
    }
    g->x = index;
    g->y = index_2;
    player_step_anim(g);
}

ROUTINE(step_anim_or_set) {
    (void)g;
}

ROUTINE(read_facing) {
    if ((obj8(g, PLAYER_PAD_HELD + 1u) & 2u) != 0u) {
        set_obj8(g, PLAYER_FACING, 0u);
        g->z = (obj8(g, PLAYER_PAD_HELD + 1u) & 2u) == 0u;
        return;
    }
    bool flag = false;
    if ((obj8(g, PLAYER_PAD_HELD + 1u) & 1u) == 0u) {
        flag = (obj8(g, PLAYER_PAD_HELD + 1u) & 1u) == 0u;
    } else {
        set_obj8(g, PLAYER_FACING, 0x40u);
        flag = false;
    }
    g->z = flag;
}

ROUTINE(set_move_sprites) {
    if (obj8(g, PLAYER_CHARACTER) != 0u) {
        set_obj8(g, PLAYER_TILE_SET, rom8(g, SET_MOVE_SPRITES_TILE_SET_2));
        set_obj8(g, PLAYER_TILE_SET + 1u, rom8(g, SET_ACTION_SPRITES_TILE_SET - 1u));
        set_obj8(g, PLAYER_SPRITE_SET, 0x4Au);
        set_ram8(g, 0x0AE9u, 0xFFu);
        set_ram8(g, 0x0B09u, 0xFFu);
        set_ram8(g, 0x0B29u, 0xFFu);
        g->x = (uint8_t)g->x;
        g->y = (uint8_t)g->y;
        return;
    }
    set_obj8(g, PLAYER_TILE_SET, rom8(g, SET_MOVE_SPRITES_TILE_SET));
    set_obj8(g, PLAYER_TILE_SET + 1u, rom8(g, SET_MOVE_SPRITES_TILE_SET_2 - 1u));
    uint8_t index = 0u;
    if ((ram8(g, WRAM_ARMOUR) & 1u) == 0u) {
        index = 0u;
    } else {
        index = 0x18u;
    }
    set_obj8(g, PLAYER_SPRITE_SET, index);
    set_ram8(g, 0x0AF8u, 0x5Du);
    set_ram8(g, 0x0B18u, 0x5Du);
    set_ram8(g, 0x0B38u, 0x5Du);
    set_ram8(g, 0x0AE9u, 0u);
    set_ram8(g, 0x0B09u, 0u);
    set_ram8(g, 0x0B29u, 0u);
    g->x = index;
    g->y = (uint8_t)g->y;
}

ROUTINE(set_action_sprites) {
    if (obj8(g, PLAYER_CHARACTER) != 0u) {
        set_obj8(g, PLAYER_TILE_SET, rom8(g, SET_ACTION_SPRITES_TILE_SET_2));
        set_obj8(g, PLAYER_TILE_SET + 1u, rom8(g, LOAD_PLAYER_PALETTE_DATA - 1u));
        set_obj8(g, PLAYER_SPRITE_SET, 0x4Bu);
        set_ram8(g, 0x0AE9u, 0xFFu);
        set_ram8(g, 0x0B09u, 0xFFu);
        set_ram8(g, 0x0B29u, 0xFFu);
        return;
    }
    set_obj8(g, PLAYER_TILE_SET, rom8(g, SET_ACTION_SPRITES_TILE_SET));
    set_obj8(g, PLAYER_TILE_SET + 1u, rom8(g, SET_ACTION_SPRITES_TILE_SET_2 - 1u));
    uint8_t index = 0u;
    if ((ram8(g, WRAM_ARMOUR) & 1u) == 0u) {
        index = 0x33u;
    } else {
        index = 0x34u;
    }
    set_obj8(g, PLAYER_SPRITE_SET, index);
    set_ram8(g, 0x0AF8u, 0x35u);
    set_ram8(g, 0x0B18u, 0x35u);
    set_ram8(g, 0x0B38u, 0x35u);
    set_ram8(g, 0x0AE9u, 0u);
    set_ram8(g, 0x0B09u, 0u);
    set_ram8(g, 0x0B29u, 0u);
}

ROUTINE(show_shoot_pose) {
    play_sound_centred(g, 3u);
    if ((obj8(g, PLAYER_SHOOT_POSE_TIMER) & 0x80u) == 0u) {
        return;
    }
    set_obj8(g, PLAYER_SHOOT_POSE_TIMER, 0x10u);
    set_move_sprites(g);
    uint8_t anim = obj8(g, PLAYER_ANIM);
    uint8_t shoot_pose_offset = obj8(g, PLAYER_SHOOT_POSE_OFFSET);
    set_a8(g, anim - shoot_pose_offset);
    player_set_anim(g);
    set_obj8(g, PLAYER_SHOOT_POSE_OFFSET, 0u);
    g->c = anim >= shoot_pose_offset;
}

ROUTINE(player_to_gravity_well) {
    uint16_t slot = g->x;
    uint16_t second = g->y;
    set_a8(g, 0x6Eu);
    player_set_state(g);
    g->x = (uint8_t)slot;
    g->y = (uint8_t)second;
}

ROUTINE(player_to_ray_splasher) {
    uint16_t slot = g->x;
    uint16_t second = g->y;
    set_a8(g, 0x70u);
    player_set_state(g);
    g->x = (uint8_t)slot;
    g->y = (uint8_t)second;
}

ROUTINE(player_to_triad_thunder) {
    uint16_t slot = g->x;
    uint16_t second = g->y;
    set_a8(g, 0x72u);
    player_set_state(g);
    g->x = (uint8_t)slot;
    g->y = (uint8_t)second;
}

ROUTINE(light_capsule_show_item_map) {
    set_ram8(g, WRAM_MESSAGE_FLAGS + 1u, ram8(g, WRAM_MESSAGE_FLAGS + 1u) | 0x10u);
    uint16_t own_page = g->dp;
    g->dp = 0x09D8u;
    add_ram8(g, WRAM_WEAPON_SWITCH_OFF, 1);
    add_ram8(g, WRAM_PAUSE_OFF, 1);
    add_obj8(g, PLAYER_BIG_SHOT_COUNT, 1);
    player_finish_arrival(g);
    g->dp = own_page;
}

ROUTINE(player_finish_arrival) {
    uint8_t index = 0u;
    uint8_t index_2 = 0u;
    if ((ram8(g, WRAM_ARMOUR) & 1u) == 0u) {
        index = (uint8_t)g->x;
        index_2 = (uint8_t)g->y;
    } else if ((ram8(g, WRAM_STAGE_FLAGS) & 2u) != 0u) {
        index = (uint8_t)g->x;
        index_2 = (uint8_t)g->y;
    } else {
        g->x = (uint8_t)g->x;
        load_item_map(g);
        if (!g->c) {
            set_ram8(g, WRAM_STAGE_FLAGS, ram8(g, WRAM_STAGE_FLAGS) | 2u);
            set_a8(g, 0x78u);
            player_set_state(g);
            return;
        }
        index = (uint8_t)g->x;
        index_2 = (uint8_t)g->y;
    }
    if (ram8(g, WRAM_STAGE) != 0x0Bu || ram8(g, WRAM_SECTION_DATA) != 3u) {
        set_ram8(g, WRAM_WEAPON_SWITCH_OFF, 0u);
        set_ram8(g, WRAM_PAUSE_OFF, 0u);
        set_obj8(g, PLAYER_BIG_SHOT_COUNT, 0u);
    }
    g->x = index;
    g->y = index_2;
    player_to_stand(g);
}

ROUTINE(player_to_sabre) {
    set_a8(g, 0x5Cu);
    g->x = (uint8_t)g->x;
    g->y = (uint8_t)g->y;
    player_set_state(g);
}

ROUTINE(check_dash_tap) {
    if (ram8(g, WRAM_STAGE_END) != 0u) {
        return;
    }
    switch (obj8(g, PLAYER_DASH_TAP_STEP)) {
    case 0u: dash_tap_first(g); break;
    case 2u: dash_tap_second(g); break;
    default: break;
    }
}

ROUTINE(dash_tap_first) {
    if ((obj8(g, PLAYER_PAD_PRESSED + 1u) & 0x0Bu) != 0u) {
        uint8_t value = 0u;
        if ((obj8(g, PLAYER_PAD_PRESSED + 1u) & 0x0Bu) == 8u) {
            value = obj8(g, PLAYER_PAD_PRESSED + 1u) & 0x0Bu;
        } else {
            value = obj8(g, PLAYER_PAD_PRESSED + 1u) & 3u;
        }
        set_obj8(g, PLAYER_DASH_TAP_SIDE, value);
        set_obj8(g, PLAYER_DASH_TAP_STEP, 2u);
        set_obj8(g, PLAYER_DASH_TAP_TIMER, 0x0Cu);
    }
}

ROUTINE(dash_tap_second) {
    uint8_t index_3 = 0u;
    if ((obj8(g, PLAYER_PAD_PRESSED + 1u) & obj8(g, PLAYER_DASH_TAP_SIDE)) == 0u) {
        index_3 = (uint8_t)g->y;
    } else {
        uint8_t index_2 = 0u;
        uint16_t second = 0u;
        uint16_t second_2 = 0u;
        if (obj8(g, PLAYER_SUB_STATE) != 2u && obj8(g, PLAYER_SUB_STATE) != 8u) {
            index_2 = (uint8_t)g->y;
        } else {
            uint8_t index = 0u;
            if ((obj8(g, PLAYER_CONTACT) & 0x80u) != 0u) {
                index = (uint8_t)g->y;
            } else {
                check_walls(g);
                if (!g->c) {
                    index_2 = (uint8_t)g->y;
                    g->y = index_2;
                    check_can_dash(g);
                    second = g->y;
                    if (!g->z) {
                        check_can_air_dash(g);
                        second_2 = g->y;
                        if (g->z) {
                            read_facing(g);
                            set_obj8(g, PLAYER_SHOT_FLAGS, obj8(g, PLAYER_SHOT_FLAGS) & 0xBFu);
                            if ((obj8(g, PLAYER_DASH_TAP_SIDE) & 8u) != 0u) {
                                set_a8(g, 0x68u);
                                g->y = (uint8_t)second_2;
                                player_set_state(g);
                                return;
                            }
                            set_a8(g, 0x54u);
                            g->y = (uint8_t)second_2;
                            player_set_state(g);
                            return;
                        }
                        index_3 = (uint8_t)g->y;
                    } else {
                        if ((obj8(g, PLAYER_DASH_TAP_SIDE) & 3u) != 0u) {
                            read_facing(g);
                            set_obj8(g, PLAYER_SHOT_FLAGS, obj8(g, PLAYER_SHOT_FLAGS) & 0xBFu);
                            set_a8(g, 0x14u);
                            g->y = (uint8_t)second;
                            player_set_state(g);
                            return;
                        }
                        index_3 = (uint8_t)g->y;
                    }
                    add_obj8(g, PLAYER_DASH_TAP_TIMER, -1);
                    if (obj8(g, PLAYER_DASH_TAP_TIMER) == 0u) {
                        set_obj8(g, PLAYER_DASH_TAP_STEP, 0u);
                    }
                    g->y = index_3;
                    return;
                }
                index = (uint8_t)g->y;
            }
            set_obj8(g, PLAYER_WALL_DASH_TIMER, 0x0Au);
            index_2 = index;
        }
        g->y = index_2;
        check_can_dash(g);
        second = g->y;
        if (!g->z) {
            check_can_air_dash(g);
            second_2 = g->y;
            if (g->z) {
                read_facing(g);
                set_obj8(g, PLAYER_SHOT_FLAGS, obj8(g, PLAYER_SHOT_FLAGS) & 0xBFu);
                if ((obj8(g, PLAYER_DASH_TAP_SIDE) & 8u) != 0u) {
                    set_a8(g, 0x68u);
                    g->y = (uint8_t)second_2;
                    player_set_state(g);
                    return;
                }
                set_a8(g, 0x54u);
                g->y = (uint8_t)second_2;
                player_set_state(g);
                return;
            }
            index_3 = (uint8_t)g->y;
        } else {
            if ((obj8(g, PLAYER_DASH_TAP_SIDE) & 3u) != 0u) {
                read_facing(g);
                set_obj8(g, PLAYER_SHOT_FLAGS, obj8(g, PLAYER_SHOT_FLAGS) & 0xBFu);
                set_a8(g, 0x14u);
                g->y = (uint8_t)second;
                player_set_state(g);
                return;
            }
            index_3 = (uint8_t)g->y;
        }
    }
    add_obj8(g, PLAYER_DASH_TAP_TIMER, -1);
    if (obj8(g, PLAYER_DASH_TAP_TIMER) == 0u) {
        set_obj8(g, PLAYER_DASH_TAP_STEP, 0u);
    }
    g->y = index_3;
}

ROUTINE(check_can_air_dash) {
    uint8_t index = 0u;
    uint8_t value = 0u;
    if (obj8(g, PLAYER_CHARACTER) != 0u) {
        value = high_byte(g->a);
        index = (uint8_t)g->y;
    } else if ((ram8(g, WRAM_ARMOUR) & 8u) == 0u) {
        value = high_byte(g->a);
        index = (uint8_t)g->y;
    } else if (obj8(g, PLAYER_SUB_STATE) != 6u && obj8(g, PLAYER_SUB_STATE) != 8u) {
        value = high_byte(g->a);
        index = (uint8_t)g->y;
    } else {
        if (obj16(g, PLAYER_RUN_SPEED) == 0x0375u) {
            if ((ram8(g, WRAM_RIDE_ARMOURS_AND_CHIPS) & 0x80u) == 0u) {
                value = obj8(g, PLAYER_RUN_SPEED + 1u);
                index = (uint8_t)g->y;
            } else {
                uint8_t air_dash_ready = obj8(g, PLAYER_AIR_DASH_READY);
                set_obj8(g, PLAYER_AIR_DASH_READY, air_dash_ready & 0xFEu);
                if ((air_dash_ready & 1u) == 0u) {
                    value = obj8(g, PLAYER_RUN_SPEED + 1u);
                    index = (uint8_t)g->y;
                } else {
                    check_wall_ahead(g);
                    if (!g->c) {
                        g->z = true;
                        return;
                    }
                    value = high_byte(g->a);
                    index = (uint8_t)g->y;
                }
            }
            g->a = (value << 8) | 1u;
            g->y = index;
            g->z = false;
            return;
        }
        check_wall_ahead(g);
        if (!g->c) {
            g->z = true;
            return;
        }
        value = high_byte(g->a);
        index = (uint8_t)g->y;
    }
    g->a = (value << 8) | 1u;
    g->y = index;
    g->z = false;
}

ROUTINE(check_dash_button) {
    uint8_t index = 0u;
    if (ram8(g, WRAM_STAGE_END) != 0u) {
        index = (uint8_t)g->y;
    } else if ((obj8(g, PLAYER_PAD_PRESSED) & 0x80u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        uint8_t index_3 = 0u;
        if (obj8(g, PLAYER_SUB_STATE) != 2u && obj8(g, PLAYER_SUB_STATE) != 8u && obj8(g, PLAYER_SUB_STATE) != 0x10u && obj8(g, PLAYER_SUB_STATE) != 0x12u) {
            index_3 = (uint8_t)g->y;
        } else {
            uint8_t index_2 = 0u;
            if ((obj8(g, PLAYER_CONTACT) & 0x80u) != 0u) {
                index_2 = (uint8_t)g->y;
            } else {
                check_walls(g);
                if (!g->c) {
                    index_3 = (uint8_t)g->y;
                    g->y = index_3;
                    check_can_dash(g);
                    if (g->z) {
                        set_obj8(g, PLAYER_SHOT_FLAGS, obj8(g, PLAYER_SHOT_FLAGS) | 0x40u);
                        set_a8(g, 0x14u);
                        g->y = (uint8_t)g->y;
                        player_set_state(g);
                        return;
                    }
                    check_can_air_dash(g);
                    if (!g->z) {
                        index = (uint8_t)g->y;
                        g->y = index;
                        return;
                    }
                    set_obj8(g, PLAYER_SHOT_FLAGS, obj8(g, PLAYER_SHOT_FLAGS) | 0x40u);
                    if ((obj8(g, PLAYER_PAD_HELD + 1u) & 8u) != 0u) {
                        set_a8(g, 0x68u);
                        g->y = (uint8_t)g->y;
                        player_set_state(g);
                        return;
                    }
                    set_a8(g, 0x54u);
                    g->y = (uint8_t)g->y;
                    player_set_state(g);
                    return;
                }
                index_2 = (uint8_t)g->y;
            }
            set_obj8(g, PLAYER_WALL_DASH_TIMER, 0x0Au);
            index_3 = index_2;
        }
        g->y = index_3;
        check_can_dash(g);
        if (g->z) {
            set_obj8(g, PLAYER_SHOT_FLAGS, obj8(g, PLAYER_SHOT_FLAGS) | 0x40u);
            set_a8(g, 0x14u);
            g->y = (uint8_t)g->y;
            player_set_state(g);
            return;
        }
        check_can_air_dash(g);
        if (g->z) {
            set_obj8(g, PLAYER_SHOT_FLAGS, obj8(g, PLAYER_SHOT_FLAGS) | 0x40u);
            if ((obj8(g, PLAYER_PAD_HELD + 1u) & 8u) != 0u) {
                set_a8(g, 0x68u);
                g->y = (uint8_t)g->y;
                player_set_state(g);
                return;
            }
            set_a8(g, 0x54u);
            g->y = (uint8_t)g->y;
            player_set_state(g);
            return;
        }
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(heal_while_standing) {
    if (obj8(g, PLAYER_CHARACTER) != 0u || (ram8(g, WRAM_RIDE_ARMOURS_AND_CHIPS) & 0x10u) == 0u || (obj8(g, PLAYER_PAD_HELD) | obj8(g, PLAYER_PAD_HELD + 1u)) != 0u || obj8(g, PLAYER_SUB_STATE) != 0u) {
        set_obj8(g, PLAYER_HEAL_STARTED, 0u);
        set_obj8(g, PLAYER_HEAL_TIMER, 0u);
        set_obj8(g, PLAYER_HEAL_TIMER + 1u, 0u);
        return;
    }
    uint16_t value = 0u;
    if (obj8(g, PLAYER_HEAL_STARTED) != 0u) {
        value = (high_byte(g->a) << 8) | obj8(g, PLAYER_HEAL_STARTED);
    } else {
        add_obj8(g, PLAYER_HEAL_STARTED, 1);
        set_obj16(g, PLAYER_HEAL_TIMER, 0x0134u);
        value = 0x0134u;
    }
    add_obj16(g, PLAYER_HEAL_TIMER, -1);
    bool flag_2 = false;
    uint8_t index_5 = 0u;
    uint16_t value_2 = 0u;
    if (obj16(g, PLAYER_HEAL_TIMER) != 0u) {
        value_2 = value;
        flag_2 = g->c;
        index_5 = (uint8_t)g->y;
    } else {
        set_obj16(g, PLAYER_HEAL_TIMER, 0x00B4u);
        uint8_t value_3 = obj8(g, PLAYER_HEALTH) & 0x7Fu;
        bool flag = false;
        uint8_t index_4 = 0u;
        if (((uint8_t)(value_3 - ram8(g, WRAM_MAX_HEALTH)) & 0x80u) == 0u) {
            uint8_t index = 0u;
            uint8_t index_2 = (uint8_t)g->y;
            bool leaving = false;
            uint8_t index_3 = 0u;
            for (;;) {
                uint8_t sub_tanks = ram8(g, WRAM_SUB_TANKS + index);
                if ((sub_tanks & 0x80u) == 0u) {
                    index_3 = index_2;
                } else {
                    if (sub_tanks < 0x8Eu) {
                        add_ram8(g, WRAM_SUB_TANKS + index, 1);
                        flag = sub_tanks >= 0x8Eu;
                        index_4 = index_2;
                        leaving = true;
                        break;
                    }
                    index_3 = index_2;
                }
                if ((uint8_t)(index + 1u) < 4u) {
                    index = index + 1u;
                    index_2 = index_3;
                    continue;
                }
                value_2 = sub_tanks;
                flag_2 = (uint8_t)(index + 1u) >= 4u;
                index_5 = index_3;
                break;
            }
            if (!leaving) {
                g->a = value_2;
                g->y = index_5;
                g->c = flag_2;
                return;
            }
        } else {
            add_obj8(g, PLAYER_HEALTH, 1);
            flag = value_3 >= ram8(g, WRAM_MAX_HEALTH);
            index_4 = (uint8_t)g->y;
        }
        play_sound_centred(g, 0x16u);
        g->c = flag;
        spawn_heal_glow(g);
        value_2 = g->a;
        flag_2 = g->c;
        index_5 = index_4;
    }
    g->a = value_2;
    g->y = index_5;
    g->c = flag_2;
}
