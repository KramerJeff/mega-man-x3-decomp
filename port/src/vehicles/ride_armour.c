#include "helpers.h"

#define HAS_RIDER 0x40u
#define PUSHED_BACK 0x02u
#define ALREADY_FALLING 0x02u
#define HURT_BY_WATER 0x04u
#define FROM_AIR_PUNCH 0x10u
#define MISSILE_POSE 0x40u
#define KIND_HAWK 2u
#define FASTEST_FALL 0xFA80u
#define ARM_PAD_HELD 0x36u
#define ARM_PAD_PRESSED 0x3Au
#define ARM_HELD 0x37u
#define ARM_PRESSED 0x3Bu
#define ARM_FACING 0x33u
#define ARM_AIR_SPEED 0x34u
#define ARM_HEALTH OBJ_HEALTH
#define ARM_DUST OBJ_TILE_SET

enum {
    ARM_EMPTY = 0x00,
    ARM_STAND = 0x02,
    ARM_WALK = 0x04,
    ARM_PUNCH = 0x06,
    ARM_JUMP = 0x08,
    ARM_LAND = 0x0A,
    ARM_AIR_PUNCH = 0x0C,
    ARM_DASH = 0x0E,
    ARM_DASH_END = 0x10,
    ARM_DASH_PUNCH = 0x12,
    ARM_BOARD = 0x14,
    ARM_EJECT = 0x16,
    ARM_FALL = 0x18,
    ARM_DRILL = 0x1A
};

static bool is_facing_right(const Game *g) {
    return (obj8(g, ARM_FACING) & 0x40u) != 0u;
}

static void change_to(Game *g, uint8_t state) {
    set_a8(g, state);
    ride_armour_set_state(g);
}

static void rider_anim(Game *g, uint8_t number) {
    set_a8(g, number);
    ride_armour_set_rider_anim(g);
}

static void show_pose(Game *g, uint8_t number) {
    rider_anim(g, number);
    set_anim(g);
}

static bool enter_state(Game *g) {
    if (obj8(g, OBJ_STEP) != 0u) {
        return false;
    }
    add_obj8(g, OBJ_STEP, 1);
    return true;
}

ROUTINE(update_ride_armour) {
    set_obj16(g, ARM_PAD_HELD, ram16(g, WRAM_PLAYER_PAD_HELD));
    set_obj16(g, ARM_PAD_PRESSED, ram16(g, WRAM_PLAYER_PAD_PRESSED));
    set_obj16(g, OBJ_LAST_X, obj16(g, OBJ_X));
    set_obj16(g, OBJ_LAST_Y, obj16(g, OBJ_Y));
    switch (obj8(g, OBJ_STATE)) {
    case 0u: ride_armour_start(g); break;
    case 2u: ride_armour_run(g); break;
    case 4u: ride_armour_remove(g); break;
    default: break;
    }
    set_obj8(g, ARM_HEALTH, obj8(g, ARM_HEALTH) & 0x7Fu);
    set_obj8(g, OBJ_ATTR, (uint8_t)((obj8(g, OBJ_ATTR) & 0x3Fu) | obj8(g, ARM_FACING)));
}

ROUTINE(ride_armour_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SPRITE_SET, rom8(g, RIDE_ARMOUR_START_DATA_2 + obj8(g, 0x4Bu)));
    set_obj8(g, OBJ_INVULNERABLE, rom8(g, RIDE_ARMOUR_START_DATA_2 + obj8(g, 0x4Bu)));
    set_obj8(g, OBJ_TILE_BASE, ram8(g, 0x18225u));
    set_obj8(g, OBJ_HEALTH, 0x20u);
    uint8_t value = 0u;
    if (obj8(g, 0x4Bu) == 3u) {
        value = 2u;
    } else {
        value = 4u;
    }
    set_obj8(g, OBJ_LAYER, value);
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0u);
    set_obj8(g, OBJ_PARAM, 0u);
    set_obj8(g, 0x4Cu, 0u);
    set_obj8(g, 0x4Du, 0u);
    set_obj8(g, 0x49u, 0u);
    set_obj8(g, 0x48u, 0u);
    set_obj8(g, OBJ_GROUP, 0u);
    set_obj8(g, OBJ_SPAWN_FLAG, 0u);
    set_obj8(g, OBJ_SPAWN_FLAG + 1u, 0u);
    set_obj8(g, 0x4Fu, 0u);
    set_obj8(g, 0x47u, 0u);
    set_obj8(g, OBJ_TILE_SET + 1u, 0u);
    set_obj8(g, OBJ_DAMAGE, 0u);
    set_obj8(g, 0x3Eu, 0u);
    set_obj8(g, OBJ_FRAME_FLAGS, 0u);
    set_obj8(g, 0x4Au, 0u);
    set_obj8(g, OBJ_X_ACCEL, 0u);
    ride_armour_set_gravity(g);
    set_obj16(g, OBJ_HITBOX, (uint16_t)RIDE_ARMOUR_START_DATA);
}

ROUTINE(ride_armour_run) {
    uint16_t second_2 = g->y;
    ride_armour_check_far_away(g);
    if (g->c) {
        remove_object(g);
        return;
    }
    set_obj8(g, OBJ_ATTR, obj8(g, 0x33u) | 0x29u);
    if ((obj8(g, 0x4Cu) & 0x20u) != 0u) {
        if (obj8(g, OBJ_HEALTH) == 0u) {
            set_obj8(g, OBJ_PARAM, obj8(g, OBJ_PARAM) | 0x80u);
            set_ram8(g, WRAM_STAGE_FLAGS, ram8(g, WRAM_STAGE_FLAGS) | 4u);
            set_obj8(g, 0x47u, 0x1Eu);
            set_obj8(g, OBJ_TILE_SET + 1u, 0x1Eu);
            set_obj8(g, OBJ_DAMAGE, 0u);
        }
        spawn_ride_armour_hurt_effect(g);
        play_sound_centred(g, 0x0Du);
        set_obj8(g, OBJ_PARAM, obj8(g, OBJ_PARAM) | 2u);
        set_obj8(g, 0x40u, 2u);
        set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xF1u);
    }
    if (obj8(g, OBJ_DAMAGE) != 0u) {
        add_obj8(g, OBJ_DAMAGE, -1);
        if (obj8(g, OBJ_DAMAGE) == 0u && (obj8(g, OBJ_PARAM) & 0x40u) != 0u) {
            set_ram8(g, WRAM_PLAYER_VISIBLE, 1u);
            set_obj8(g, OBJ_INVULNERABLE, 0u);
        }
    }
    if ((obj8(g, OBJ_PARAM) & 0x41u) == 0x41u) {
        set_obj8(g, OBJ_PARAM, obj8(g, OBJ_PARAM) & 0xFEu);
        set_a8(g, 0x16u);
        ride_armour_set_state(g);
    }
    ride_armour_check_dash_tap(g);
    ride_armour_check_dash_button(g);
    ride_armour_read_fire_hold(g);
    uint8_t index = 0u;
    uint8_t value = 0u;
    if (obj8(g, 0x3Eu) != 0u) {
        value = obj8(g, 0x3Eu);
        index = second_2;
    } else {
        ride_armour_check_water(g);
        if (g->c) {
            ride_armour_hurt_by_water(g);
        }
        switch (obj8(g, OBJ_SUB_STATE)) {
        case 0u: ride_armour_empty(g); break;
        case 2u: ride_armour_stand(g); break;
        case 4u: ride_armour_walk(g); break;
        case 6u: ride_armour_punch(g); break;
        case 8u: ride_armour_jump(g); break;
        case 0x0Au: ride_armour_land(g); break;
        case 0x0Cu: ride_armour_air_punch(g); break;
        case 0x0Eu: ride_armour_dash(g); break;
        case 0x10u: ride_armour_dash_end(g); break;
        case 0x12u: ride_armour_dash_punch(g); break;
        case 0x14u: ride_armour_board(g); break;
        case 0x16u: ride_armour_eject(g); break;
        case 0x18u: ride_armour_fall(g); break;
        case 0x1Au: ride_armour_drill(g); break;
        case 0x1Cu: ride_armour_fire_missiles(g); break;
        case 0x1Eu: ride_armour_frog_shuffle(g); break;
        case 0x20u: ride_armour_frog_hop(g); break;
        case 0x22u: ride_armour_frog_jump(g); break;
        case 0x24u: ride_armour_frog_swim(g); break;
        case 0x26u: ride_armour_go_to(g); break;
        case 0x28u: ride_armour_scene_stand(g); break;
        case 0x2Au: ride_armour_delivered(g); break;
        case 0x2Cu: ride_armour_first_chimera(g); break;
        case 0x2Eu: ride_armour_test_rider_frames(g); break;
        default: break;
        }
        ride_armour_knockback(g);
        collide_terrain(g);
        uint16_t second = g->y;
        if ((obj8(g, OBJ_PARAM) & 0x40u) != 0u) {
            ride_armour_carry_rider(g);
        }
        ride_armour_blink_rider(g);
        ride_armour_count_to_blast(g);
        if ((obj8(g, OBJ_PARAM) & 4u) != 0u) {
            value = obj8(g, OBJ_PARAM);
            index = second;
        } else if ((obj8(g, OBJ_DAMAGE) & 1u) != 0u) {
            value = obj8(g, OBJ_DAMAGE) >> 1;
            index = second;
        } else {
            draw_near_screen(g);
            value = (uint8_t)g->a;
            index = second;
        }
    }
    set_a8(g, value);
    g->y = index;
    ride_armour_blast(g);
    if ((obj16(g, OBJ_TYPE) & 0x4000u) != 0u) {
        set_ram16(g, 0u, ram16(g, WRAM_CAMERA_MAX_X) + 0x0100u);
        if (((uint16_t)((obj16(g, OBJ_X) + 0x0010u) - ram16(g, 0u)) & 0x8000u) == 0u) {
            set_obj16(g, OBJ_X, ram16(g, WRAM_CAMERA_MAX_X) + 0x00F0u);
        }
        if (((uint16_t)((obj16(g, OBJ_X) - 0x0010u) - ram16(g, WRAM_CAMERA_MIN_X)) & 0x8000u) != 0u) {
            set_obj16(g, OBJ_X, ram16(g, WRAM_CAMERA_MIN_X) + 0x0010u);
        }
    }
    set_ram16(g, 0u, ram16(g, WRAM_CAMERA_MAX_Y) + 0x00E0u);
    if (((uint16_t)((obj16(g, OBJ_Y) - 0x0020u) - ram16(g, 0u)) & 0x8000u) == 0u) {
        set_obj16(g, OBJ_STATE, 4u);
    }
}

ROUTINE(ride_armour_test_rider_frames) {
    uint8_t index = 0u;
    if ((obj8(g, 0x3Bu) & 0x40u) != 0u) {
        add_obj8(g, 0x4Au, 1);
        uint8_t value = 0u;
        if ((int8_t)(obj8(g, 0x4Au) - 0x2Fu) < 0) {
            value = obj8(g, 0x4Au);
        } else {
            set_obj8(g, 0x4Au, 0u);
            value = 0u;
        }
        set_obj8(g, OBJ_FRAME, value);
        set_ram8(g, WRAM_PLAYER_FRAME, value | 0x80u);
        uint16_t own_page = g->dp;
        g->dp = 0x09D8u;
        load_frame_tiles(g);
        g->dp = own_page;
        index = (uint8_t)g->y;
    } else {
        if ((obj8(g, 0x3Bu) & 0x80u) == 0u) {
            if ((obj8(g, 0x3Bu) & 2u) != 0u) {
                add_ram16(g, WRAM_PLAYER_X, -1);
                return;
            }
            if ((obj8(g, 0x3Bu) & 1u) != 0u) {
                add_ram16(g, WRAM_PLAYER_X, 1);
                return;
            }
            if ((obj8(g, 0x3Bu) & 8u) != 0u) {
                add_ram16(g, WRAM_PLAYER_Y, -1);
                return;
            }
            if ((obj8(g, 0x3Bu) & 4u) == 0u) {
                return;
            }
            add_ram16(g, WRAM_PLAYER_Y, 1);
            return;
        }
        index = (uint8_t)g->y;
    }
    ride_armour_carry_rider(g);
    g->y = index;
}

ROUTINE(ride_armour_delivered) {
    uint8_t index = 0u;
    uint8_t value = 0u;
    if (obj8(g, OBJ_STEP) != 0u) {
        value = high_byte(g->a);
        index = (uint8_t)g->y;
    } else {
        add_obj8(g, OBJ_STEP, 1);
        ride_armour_mount_player(g);
        g->x = 0x0040u;
        g->y = rom8(g, RIDE_ARMOUR_DELIVERED_DATA_2 + obj8(g, 0x4Bu)) << 1;
        load_palette_set_at(g);
        set_obj16(g, OBJ_HITBOX, (uint16_t)RIDE_ARMOUR_DELIVERED_DATA);
        value = high_byte((uint16_t)RIDE_ARMOUR_DELIVERED_DATA);
        index = (uint8_t)g->y;
    }
    uint8_t index_2 = 0u;
    if ((uint8_t)(obj8(g, OBJ_STEP) - 1u) != 0u) {
        index_2 = index;
    } else {
        add_obj8(g, OBJ_STEP, 1);
        set_a8(g, 0u);
        ride_armour_set_rider_anim(g);
        g->a = (value << 8) | 0u;
        set_anim(g);
        index_2 = (uint8_t)g->y;
    }
    g->y = index_2;
}

ROUTINE(ride_armour_first_chimera) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: ride_armour_first_chimera_start(g); break;
    case 2u: ride_armour_first_chimera_wait(g); break;
    case 4u: ride_armour_first_chimera_free(g); break;
    default: break;
    }
}

ROUTINE(ride_armour_first_chimera_start) {
    set_obj8(g, 0x4Bu, 0u);
    add_obj8(g, OBJ_STEP, 1);
    add_obj8(g, OBJ_STEP, 1);
    set_obj8(g, OBJ_LAYER, 6u);
    set_obj8(g, OBJ_SPRITE_SET, rom8(g, RIDE_ARMOUR_START_DATA_2));
    start_anim(g, 0x1Au);
    ride_armour_first_chimera_wait(g);
}

ROUTINE(ride_armour_first_chimera_wait) {
    (void)g;
}

ROUTINE(ride_armour_first_chimera_free) {
    set_obj16(g, OBJ_HITBOX, (uint16_t)RIDE_ARMOUR_DELIVERED_DATA);
    set_ram8(g, WRAM_RIDE_ARMOURS_AND_CHIPS, ram8(g, WRAM_RIDE_ARMOURS_AND_CHIPS) | 1u);
    set_a8(g, 0x18u);
    ride_armour_set_state(g);
}

ROUTINE(ride_armour_empty) {
    uint16_t second = g->y;
    if (obj8(g, OBJ_STEP) == 0u) {
        add_obj8(g, OBJ_STEP, 1);
        set_obj16(g, OBJ_HITBOX, (uint16_t)RIDE_ARMOUR_START_DATA);
        g->a = (high_byte((uint16_t)RIDE_ARMOUR_START_DATA) << 8) | 9u;
        set_anim(g);
        return;
    }
    if (((obj8(g, OBJ_TERRAIN_TOUCH) | obj8(g, OBJ_CONTACT)) & 4u) == 0u) {
        set_a8(g, 0x18u);
        ride_armour_set_state(g);
        return;
    }
    uint8_t index = 0u;
    if ((obj8(g, OBJ_PARAM) & 0x80u) != 0u) {
        index = (uint8_t)g->y;
    } else if ((obj8(g, OBJ_PARAM) & 2u) != 0u) {
        index = (uint8_t)g->y;
    } else if (ram8(g, WRAM_PLAYER_CHARACTER) != 0u) {
        index = (uint8_t)g->y;
    } else if (ram8(g, WRAM_PLAYER_SUB_STATE) == 0x76u) {
        index = (uint8_t)g->y;
    } else if (ram8(g, WRAM_SCENE_RUNNING) != 0u) {
        index = (uint8_t)g->y;
    } else {
        g->x = 0x09D8u;
        check_overlap(g);
        if (!g->c) {
            index = second;
        } else if (ram8(g, WRAM_STAGE_END) != 0u) {
            index = second;
        } else if ((ram8(g, WRAM_PLAYER_HEALTH) & 0x7Fu) == 0u) {
            index = second;
        } else if (ram8(g, WRAM_PLAYER_CONTACT_IMMUNE) != 0u) {
            index = second;
        } else {
            set_obj8(g, OBJ_SUB_STATE, 0x14u);
            set_obj8(g, OBJ_STEP, 0u);
            set_obj16(g, OBJ_HITBOX, (uint16_t)RIDE_ARMOUR_DELIVERED_DATA);
            set_ram16(g, WRAM_PLAYER_SLOPE_PUSH, 0u);
            set_a8(g, 9u);
            ride_armour_set_rider_anim(g);
            ride_armour_mount_player(g);
            index = (uint8_t)g->y;
        }
    }
    g->y = index;
}

ROUTINE(ride_armour_stand) {
    uint8_t index = 0u;
    if (obj8(g, OBJ_STEP) != 0u) {
        index = (uint8_t)g->y;
    } else {
        add_obj8(g, OBJ_STEP, 1);
        set_obj8(g, 0x4Au, 0u);
        set_obj8(g, 0x34u, 0x30u);
        set_obj8(g, 0x35u, 1u);
        set_a8(g, 0u);
        ride_armour_set_rider_anim(g);
        set_anim(g);
        index = (uint8_t)g->y;
    }
    if ((obj8(g, 0x4Cu) & 4u) == 0u && obj8(g, 0x49u) == 4u) {
        set_a8(g, 0x1Au);
        g->y = index;
        ride_armour_set_state(g);
        return;
    }
    ride_armour_check_eject(g);
    if (!g->z) {
        set_a8(g, 0x16u);
        g->y = index;
        ride_armour_set_state(g);
        return;
    }
    if (((obj8(g, OBJ_TERRAIN_TOUCH) | obj8(g, OBJ_CONTACT)) & 4u) == 0u) {
        set_a8(g, 0x18u);
        g->y = index;
        ride_armour_set_state(g);
        return;
    }
    if ((obj8(g, OBJ_PARAM) & 2u) == 0u && (obj8(g, 0x4Cu) & 4u) == 0u) {
        ride_armour_read_facing(g);
        if (!g->z) {
            set_obj8(g, OBJ_STEP, 0u);
            if (obj8(g, 0x4Bu) == 3u) {
                set_obj8(g, OBJ_SUB_STATE, 0x1Eu);
                g->y = index;
                return;
            }
            set_obj8(g, OBJ_SUB_STATE, 4u);
            g->y = index;
            return;
        }
        if ((obj8(g, 0x3Bu) & 0x80u) != 0u) {
            set_obj8(g, OBJ_STEP, 0u);
            if (obj8(g, 0x4Bu) == 3u) {
                set_obj8(g, OBJ_SUB_STATE, 0x22u);
                g->y = index;
                return;
            }
            set_obj8(g, OBJ_SUB_STATE, 8u);
            g->y = index;
            return;
        }
        if ((obj8(g, 0x3Bu) & 0x40u) != 0u) {
            if ((obj8(g, 0x4Bu) & 2u) != 0u) {
                ride_armour_check_missile_limit(g);
                if (!g->c) {
                    set_obj8(g, OBJ_SUB_STATE, 0x1Cu);
                    set_obj8(g, OBJ_STEP, 0u);
                    ride_armour_spawn_missiles(g);
                    return;
                }
            } else {
                set_obj8(g, OBJ_SUB_STATE, 6u);
                set_obj8(g, OBJ_STEP, 0u);
            }
            g->y = index;
            return;
        }
    }
    g->y = index;
}

ROUTINE(ride_armour_walk) {
    uint8_t index = 0u;
    if (obj8(g, OBJ_STEP) != 0u) {
        index = (uint8_t)g->y;
    } else {
        add_obj8(g, OBJ_STEP, 1);
        set_obj8(g, 0x34u, 0x30u);
        set_obj8(g, 0x35u, 1u);
        set_a8(g, 1u);
        ride_armour_set_rider_anim(g);
        set_anim(g);
        index = (uint8_t)g->y;
    }
    if ((obj8(g, 0x4Cu) & 4u) == 0u && obj8(g, 0x49u) == 4u) {
        set_a8(g, 0x1Au);
        g->y = index;
        ride_armour_set_state(g);
        return;
    }
    ride_armour_check_eject(g);
    if (!g->z) {
        set_a8(g, 0x16u);
        g->y = index;
        ride_armour_set_state(g);
        return;
    }
    if (((obj8(g, OBJ_TERRAIN_TOUCH) | obj8(g, OBJ_CONTACT)) & 4u) == 0u) {
        set_a8(g, 0x18u);
        g->y = index;
        ride_armour_set_state(g);
        return;
    }
    if ((obj8(g, OBJ_PARAM) & 2u) == 0u && (obj8(g, 0x4Cu) & 4u) == 0u) {
        ride_armour_read_facing(g);
        if (g->z) {
            set_a8(g, 2u);
            g->y = index;
            ride_armour_set_state(g);
            return;
        }
        if ((obj8(g, 0x3Bu) & 0x80u) != 0u) {
            set_obj8(g, OBJ_STEP, 0u);
            if (obj8(g, 0x4Bu) == 3u) {
                set_obj8(g, OBJ_SUB_STATE, 0x22u);
                g->y = index;
                return;
            }
            set_obj8(g, OBJ_SUB_STATE, 8u);
            g->y = index;
            return;
        }
        if ((obj8(g, 0x3Bu) & 0x40u) != 0u) {
            if ((obj8(g, 0x4Bu) & 2u) != 0u) {
                ride_armour_check_missile_limit(g);
                if (!g->c) {
                    set_obj8(g, OBJ_SUB_STATE, 0x1Cu);
                    set_obj8(g, OBJ_STEP, 0u);
                    ride_armour_spawn_missiles(g);
                    return;
                }
            } else {
                set_obj8(g, OBJ_SUB_STATE, 6u);
                set_obj8(g, OBJ_STEP, 0u);
            }
            g->y = index;
            return;
        }
        ride_armour_set_walk_speed(g);
        move_object_x(g);
    }
    g->y = index;
    step_anim(g);
    if ((obj8(g, OBJ_FRAME_FLAGS) & 3u) != 0u) {
        play_sound_centred(g, (obj8(g, OBJ_FRAME_FLAGS) & 3u) + 0x31u);
    }
}

ROUTINE(ride_armour_frog_shuffle) {
    uint8_t index = 0u;
    if (obj8(g, OBJ_STEP) != 0u) {
        index = (uint8_t)g->y;
    } else {
        add_obj8(g, OBJ_STEP, 1);
        set_obj8(g, 0x34u, 0x40u);
        set_obj8(g, 0x35u, 0u);
        set_obj8(g, 0x4Au, 5u);
        set_a8(g, 0u);
        ride_armour_set_rider_anim(g);
        set_anim(g);
        index = (uint8_t)g->y;
    }
    ride_armour_check_eject(g);
    if (!g->z) {
        set_a8(g, 0x16u);
        g->y = index;
        ride_armour_set_state(g);
        return;
    }
    if (((obj8(g, OBJ_TERRAIN_TOUCH) | obj8(g, OBJ_CONTACT)) & 4u) == 0u) {
        set_a8(g, 0x18u);
        g->y = index;
        ride_armour_set_state(g);
        return;
    }
    if ((obj8(g, OBJ_PARAM) & 2u) == 0u) {
        ride_armour_read_facing(g);
        if (g->z) {
            set_a8(g, 2u);
            g->y = index;
            ride_armour_set_state(g);
            return;
        }
        if ((obj8(g, 0x3Bu) & 0x80u) != 0u) {
            set_obj8(g, OBJ_STEP, 0u);
            if (obj8(g, 0x4Bu) == 3u) {
                set_obj8(g, OBJ_SUB_STATE, 0x22u);
                g->y = index;
                return;
            }
            set_obj8(g, OBJ_SUB_STATE, 8u);
            g->y = index;
            return;
        }
        if ((obj8(g, 0x3Bu) & 0x40u) != 0u) {
            if ((obj8(g, 0x4Bu) & 2u) != 0u) {
                ride_armour_check_missile_limit(g);
                if (!g->c) {
                    set_obj8(g, OBJ_SUB_STATE, 0x1Cu);
                    set_obj8(g, OBJ_STEP, 0u);
                    ride_armour_spawn_missiles(g);
                    return;
                }
            } else {
                set_obj8(g, OBJ_SUB_STATE, 6u);
                set_obj8(g, OBJ_STEP, 0u);
            }
            g->y = index;
            return;
        }
        ride_armour_set_walk_speed(g);
        move_object_x(g);
        add_obj8(g, 0x4Au, -1);
        if (obj8(g, 0x4Au) == 0u) {
            set_a8(g, 0x20u);
            g->y = index;
            ride_armour_set_state(g);
            return;
        }
    }
    g->y = index;
    step_anim(g);
}

ROUTINE(ride_armour_punch) {
    uint8_t index = 0u;
    if (obj8(g, OBJ_STEP) != 0u) {
        index = (uint8_t)g->y;
    } else {
        add_obj8(g, OBJ_STEP, 1);
        set_a8(g, 0x19u);
        ride_armour_spawn_shot(g);
        set_ram8(g, WRAM_SHOT_FIRED, (uint8_t)g->a + 1u);
        set_a8(g, 2u);
        ride_armour_set_rider_anim(g);
        set_anim(g);
        index = (uint8_t)g->y;
    }
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        g->y = index;
        step_anim(g);
        return;
    }
    set_a8(g, 2u);
    g->y = index;
    ride_armour_set_state(g);
}

ROUTINE(ride_armour_fire_missiles) {
    uint8_t index = 0u;
    if (obj8(g, OBJ_STEP) != 0u) {
        index = (uint8_t)g->y;
    } else {
        add_obj8(g, OBJ_STEP, 1);
        set_ram8(g, WRAM_SHOT_FIRED, (uint8_t)g->a + 1u);
        set_a8(g, 0x10u);
        ride_armour_set_rider_anim(g);
        set_anim(g);
        index = (uint8_t)g->y;
    }
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        g->y = index;
        step_anim(g);
        return;
    }
    set_a8(g, 2u);
    g->y = index;
    ride_armour_set_state(g);
}

ROUTINE(ride_armour_frog_swim) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: ride_armour_frog_swim_begin(g); break;
    case 2u: ride_armour_frog_swim_stroke(g); break;
    default: break;
    }
}

ROUTINE(ride_armour_frog_swim_begin) {
    if ((obj8(g, 0x4Cu) & 1u) == 0u) {
        set_obj8(g, OBJ_SUB_STATE, 0x22u);
        set_a8(g, 0x22u);
        ride_armour_frog_jump(g);
        return;
    }
    set_obj8(g, OBJ_SUB_STATE, 0x24u);
    add_obj8(g, OBJ_STEP, 1);
    add_obj8(g, OBJ_STEP, 1);
    set_obj8(g, 0x48u, 5u);
    set_a8(g, 0x0Fu);
    ride_armour_set_rider_anim(g);
    set_anim(g);
    uint16_t value = 0u;
    if ((obj16(g, OBJ_TILE_SET + 1u) & 0x4000u) != 0u) {
        value = 0x0178u;
    } else {
        value = 0xFE88u;
    }
    set_obj16(g, OBJ_X_SPEED, value);
    set_obj16(g, OBJ_Y_SPEED, 0x0340u);
    set_obj8(g, 0x4Au, 0x10u);
    ride_armour_set_gravity(g);
    set_obj8(g, OBJ_X_ACCEL, 0u);
}

ROUTINE(ride_armour_frog_swim_stroke) {
    uint16_t second = g->y;
    uint8_t index = 0u;
    if ((obj8(g, 0x4Cu) & 0x40u) == 0u) {
        if ((obj8(g, 0x3Bu) & 0x40u) == 0u) {
            index = (uint8_t)g->y;
        } else {
            ride_armour_check_missile_limit(g);
            if (g->c) {
                index = second;
            } else {
                ride_armour_spawn_missiles(g);
                index = (uint8_t)g->y;
            }
        }
    } else {
        ride_armour_end_fire_pose(g);
        step_anim(g);
        index = (uint8_t)g->y;
    }
    ride_armour_check_eject(g);
    if (!g->z) {
        set_a8(g, 0x16u);
        g->y = index;
        ride_armour_set_state(g);
        return;
    }
    if ((obj8(g, OBJ_PARAM) & 2u) == 0u) {
        if (((obj8(g, OBJ_TERRAIN_TOUCH) | obj8(g, OBJ_CONTACT)) & 8u) != 0u) {
            set_obj8(g, OBJ_Y_SPEED, 0u);
            set_obj8(g, OBJ_Y_SPEED + 1u, 0u);
        } else if (((obj8(g, OBJ_TERRAIN_TOUCH) | obj8(g, OBJ_CONTACT)) & 4u) != 0u) {
            set_a8(g, 0x0Au);
            g->y = index;
            ride_armour_set_state(g);
            return;
        }
        if ((obj8(g, OBJ_Y_SPEED + 1u) & 0x80u) != 0u) {
            if ((obj8(g, 0x4Cu) & 1u) == 0u || obj8(g, 0x48u) == 0u) {
                set_a8(g, 0x18u);
                g->y = index;
                ride_armour_set_state(g);
                return;
            }
            if (obj8(g, 0x4Au) == 0u) {
                set_obj8(g, 0x48u, 0u);
            } else {
                add_obj8(g, 0x4Au, -1);
                if ((obj8(g, 0x3Au) & 0x80u) != 0u) {
                    add_obj8(g, 0x48u, -1);
                    uint16_t value = 0u;
                    if ((obj16(g, OBJ_TILE_SET + 1u) & 0x4000u) != 0u) {
                        value = 0x0178u;
                    } else {
                        value = 0xFE88u;
                    }
                    set_obj16(g, OBJ_X_SPEED, value);
                    set_obj16(g, OBJ_Y_SPEED, 0x0340u);
                    set_obj8(g, 0x4Au, 0x10u);
                    ride_armour_set_gravity(g);
                    set_obj8(g, OBJ_X_ACCEL, 0u);
                    g->y = index;
                    return;
                }
            }
        }
        move_brake_both(g);
    }
    g->y = index;
    step_anim(g);
}

ROUTINE(ride_armour_frog_hop) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: ride_armour_frog_hop_begin(g); break;
    case 2u: ride_armour_frog_crouch(g); break;
    case 4u: ride_armour_frog_air(g); break;
    default: break;
    }
}

ROUTINE(ride_armour_frog_hop_begin) {
    add_obj8(g, OBJ_STEP, 1);
    add_obj8(g, OBJ_STEP, 1);
    set_obj8(g, OBJ_X_ACCEL, 0u);
    ride_armour_set_gravity(g);
    uint16_t value = 0u;
    if ((obj8(g, 0x4Cu) & 1u) != 0u) {
        value = 0x0178u;
    } else if ((obj16(g, OBJ_TILE_SET + 1u) & 0x4000u) != 0u) {
        value = 0x0178u;
    } else {
        value = 0xFE88u;
    }
    set_obj16(g, OBJ_X_SPEED, value);
    set_obj16(g, 0x34u, value);
    set_obj16(g, OBJ_Y_SPEED, 0x0340u);
    set_obj8(g, 0x4Cu, obj8(g, 0x4Cu) & 0x7Fu);
    g->a = 0x0380u;
    spawn_ride_armour_hawk_jet(g);
    add_obj8(g, OBJ_FLOOR_SNAP_OFF, 1);
    play_sound_centred(g, 0x31u);
    set_a8(g, 3u);
    ride_armour_set_rider_anim(g);
    set_anim(g);
}

ROUTINE(ride_armour_frog_jump) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: ride_armour_frog_jump_begin(g); break;
    case 2u: ride_armour_frog_crouch(g); break;
    case 4u: ride_armour_frog_air(g); break;
    default: break;
    }
}

ROUTINE(ride_armour_frog_jump_begin) {
    add_obj8(g, OBJ_STEP, 1);
    add_obj8(g, OBJ_STEP, 1);
    set_obj8(g, OBJ_X_ACCEL, 0u);
    ride_armour_set_gravity(g);
    uint16_t value = 0u;
    if ((obj8(g, 0x4Cu) & 1u) != 0u) {
        value = 0x0130u;
    } else if ((obj16(g, OBJ_TILE_SET + 1u) & 0x4000u) != 0u) {
        value = 0x0130u;
    } else {
        value = 0xFED0u;
    }
    set_obj16(g, OBJ_X_SPEED, value);
    set_obj16(g, 0x34u, value);
    set_obj16(g, OBJ_Y_SPEED, 0x0553u);
    set_obj8(g, 0x4Cu, obj8(g, 0x4Cu) & 0x7Fu);
    g->a = 0x0580u;
    spawn_ride_armour_hawk_jet(g);
    add_obj8(g, OBJ_FLOOR_SNAP_OFF, 1);
    play_sound_centred(g, 0x31u);
    set_a8(g, 3u);
    ride_armour_set_rider_anim(g);
    set_anim(g);
}

ROUTINE(ride_armour_frog_crouch) {
    step_anim(g);
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x7Fu) == 0u) {
        return;
    }
    add_obj8(g, OBJ_STEP, 1);
    add_obj8(g, OBJ_STEP, 1);
    set_obj8(g, OBJ_TERRAIN_TOUCH, obj8(g, OBJ_TERRAIN_TOUCH) & 0xFBu);
    set_obj8(g, OBJ_CONTACT, obj8(g, OBJ_CONTACT) & 0xFBu);
    set_a8(g, 4u);
    ride_armour_frog_air(g);
}

ROUTINE(ride_armour_frog_air) {
    uint8_t index = 0u;
    if ((obj8(g, 0x4Cu) & 0x40u) == 0u) {
        if ((obj8(g, 0x3Bu) & 0x40u) != 0u) {
            if ((obj8(g, 0x4Bu) & 2u) != 0u) {
                ride_armour_check_missile_limit(g);
                if (!g->c) {
                    set_obj8(g, 0x4Cu, obj8(g, 0x4Cu) | 0x40u);
                    set_a8(g, 0x11u);
                    ride_armour_set_rider_anim(g);
                    set_anim(g);
                    ride_armour_spawn_missiles(g);
                    return;
                }
            } else {
                set_obj8(g, OBJ_SUB_STATE, 0x0Cu);
                set_obj8(g, OBJ_STEP, 0u);
            }
            return;
        }
        index = (uint8_t)g->y;
    } else {
        ride_armour_end_fire_pose(g);
        step_anim(g);
        index = (uint8_t)g->y;
    }
    ride_armour_check_eject(g);
    if (!g->z) {
        set_a8(g, 0x16u);
        g->y = index;
        ride_armour_set_state(g);
        return;
    }
    if ((obj8(g, OBJ_PARAM) & 2u) == 0u) {
        if ((obj8(g, 0x4Cu) & 1u) != 0u) {
            set_obj8(g, OBJ_X_SPEED, 0u);
            set_obj8(g, OBJ_X_SPEED + 1u, 0u);
            ride_armour_steer_air(g);
        }
        if (((obj8(g, OBJ_TERRAIN_TOUCH) | obj8(g, OBJ_CONTACT)) & 8u) != 0u) {
            set_obj8(g, OBJ_Y_SPEED, 0u);
            set_obj8(g, OBJ_Y_SPEED + 1u, 0u);
        } else if (((obj8(g, OBJ_TERRAIN_TOUCH) | obj8(g, OBJ_CONTACT)) & 4u) != 0u) {
            set_a8(g, 0x0Au);
            g->y = index;
            ride_armour_set_state(g);
            return;
        }
        if (((uint16_t)(0xFA80u - obj16(g, OBJ_Y_SPEED)) & 0x8000u) == 0u) {
            set_obj16(g, OBJ_Y_SPEED, 0xFA80u);
        }
        move_brake_both(g);
    }
    g->y = index;
}

ROUTINE(ride_armour_jump) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: ride_armour_jump_begin(g); break;
    case 2u: ride_armour_jump_crouch(g); break;
    case 4u: ride_armour_jump_rise(g); break;
    default: break;
    }
}

ROUTINE(ride_armour_jump_begin) {
    add_obj8(g, OBJ_STEP, 1);
    add_obj8(g, OBJ_STEP, 1);
    set_obj8(g, OBJ_X_ACCEL, 0u);
    ride_armour_set_gravity(g);
    if ((obj16(g, 0x4Bu) & 0x8000u) == 0u) {
        set_obj16(g, OBJ_X_SPEED, 0u);
    }
    set_obj16(g, OBJ_Y_SPEED, 0x0553u);
    set_obj8(g, 0x4Cu, obj8(g, 0x4Cu) & 0x7Fu);
    g->a = 0x0580u;
    spawn_ride_armour_hawk_jet(g);
    add_obj8(g, OBJ_FLOOR_SNAP_OFF, 1);
    play_sound_centred(g, 0x31u);
    set_a8(g, 3u);
    ride_armour_set_rider_anim(g);
    set_anim(g);
}

ROUTINE(ride_armour_jump_crouch) {
    step_anim(g);
    move_object_x(g);
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x7Fu) == 0u) {
        return;
    }
    add_obj8(g, OBJ_STEP, 1);
    add_obj8(g, OBJ_STEP, 1);
    ride_armour_jump_rise(g);
}

ROUTINE(ride_armour_jump_rise) {
    uint8_t index = 0u;
    if ((obj8(g, 0x4Cu) & 4u) != 0u) {
        index = (uint8_t)g->y;
    } else if ((obj8(g, 0x4Cu) & 0x40u) == 0u) {
        if ((obj8(g, 0x3Bu) & 0x40u) != 0u) {
            if ((obj8(g, 0x4Bu) & 2u) != 0u) {
                ride_armour_check_missile_limit(g);
                if (!g->c) {
                    set_obj8(g, 0x4Cu, obj8(g, 0x4Cu) | 0x40u);
                    set_a8(g, 0x11u);
                    ride_armour_set_rider_anim(g);
                    set_anim(g);
                    ride_armour_spawn_missiles(g);
                    return;
                }
            } else {
                set_obj8(g, OBJ_SUB_STATE, 0x0Cu);
                set_obj8(g, OBJ_STEP, 0u);
            }
            return;
        }
        index = (uint8_t)g->y;
    } else {
        ride_armour_end_fire_pose(g);
        step_anim(g);
        index = (uint8_t)g->y;
    }
    ride_armour_check_eject(g);
    if (!g->z) {
        set_a8(g, 0x16u);
        g->y = index;
        ride_armour_set_state(g);
        return;
    }
    if ((obj8(g, OBJ_PARAM) & 2u) == 0u && (obj8(g, 0x4Cu) & 4u) == 0u) {
        set_obj8(g, OBJ_X_SPEED, 0u);
        set_obj8(g, OBJ_X_SPEED + 1u, 0u);
        ride_armour_steer_air(g);
        if (((obj8(g, OBJ_TERRAIN_TOUCH) | obj8(g, OBJ_CONTACT)) & 8u) != 0u || ((obj8(g, OBJ_Y_SPEED + 1u) & 0x80u) != 0u || (obj8(g, 0x4Bu) == 2u && (obj8(g, 0x37u) & 0x80u) == 0u))) {
            set_obj8(g, 0x4Cu, obj8(g, 0x4Cu) | 2u);
            set_a8(g, 0x18u);
            g->y = index;
            ride_armour_set_state(g);
            return;
        }
        move_brake_both(g);
    }
    g->y = index;
}

ROUTINE(ride_armour_land) {
    uint8_t index = 0u;
    if (obj8(g, OBJ_STEP) != 0u) {
        index = (uint8_t)g->y;
    } else {
        add_obj8(g, OBJ_STEP, 1);
        set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0u);
        set_obj8(g, 0x34u, 0x30u);
        set_obj8(g, 0x35u, 1u);
        set_a8(g, 0x0Au);
        g->x = 2u;
        g->y = 1u;
        start_shake_y_with(g);
        if ((obj8(g, 0x4Cu) & 1u) == 0u) {
            spawn_ride_armour_landing_dust(g);
        }
        play_sound_centred(g, 0x32u);
        set_a8(g, 4u);
        ride_armour_set_rider_anim(g);
        set_anim(g);
        set_obj8(g, OBJ_TERRAIN_TOUCH, obj8(g, OBJ_TERRAIN_TOUCH) | 4u);
        index = (uint8_t)g->y;
    }
    ride_armour_check_eject(g);
    if (!g->z) {
        set_a8(g, 0x16u);
        g->y = index;
        ride_armour_set_state(g);
        return;
    }
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u) {
        set_a8(g, 2u);
        g->y = index;
        ride_armour_set_state(g);
        return;
    }
    if ((obj8(g, OBJ_PARAM) & 2u) == 0u && (obj8(g, 0x4Cu) & 4u) == 0u) {
        if (((obj8(g, OBJ_TERRAIN_TOUCH) | obj8(g, OBJ_CONTACT)) & 4u) == 0u) {
            set_a8(g, 0x18u);
            g->y = index;
            ride_armour_set_state(g);
            return;
        }
        if ((obj8(g, 0x3Bu) & 0x40u) != 0u) {
            if ((obj8(g, 0x4Bu) & 2u) != 0u) {
                ride_armour_check_missile_limit(g);
                if (!g->c) {
                    set_obj8(g, OBJ_SUB_STATE, 0x1Cu);
                    set_obj8(g, OBJ_STEP, 0u);
                    ride_armour_spawn_missiles(g);
                    return;
                }
            } else {
                set_obj8(g, OBJ_SUB_STATE, 6u);
                set_obj8(g, OBJ_STEP, 0u);
            }
            g->y = index;
            return;
        }
        ride_armour_read_facing(g);
        if (!g->z) {
            ride_armour_set_walk_speed(g);
            move_object_x(g);
        }
    }
    g->y = index;
    step_anim(g);
}

ROUTINE(ride_armour_air_punch) {
    uint8_t index = 0u;
    if (obj8(g, OBJ_STEP) != 0u) {
        index = (uint8_t)g->y;
    } else {
        add_obj8(g, OBJ_STEP, 1);
        set_a8(g, 0x19u);
        ride_armour_spawn_shot(g);
        set_ram8(g, WRAM_SHOT_FIRED, (uint8_t)g->a + 1u);
        set_a8(g, 5u);
        ride_armour_set_rider_anim(g);
        set_anim(g);
        index = (uint8_t)g->y;
    }
    if (((obj8(g, OBJ_TERRAIN_TOUCH) | obj8(g, OBJ_CONTACT)) & 4u) != 0u) {
        set_a8(g, 0x0Au);
        g->y = index;
        ride_armour_set_state(g);
        return;
    }
    if ((obj8(g, OBJ_PARAM) & 2u) == 0u) {
        set_obj8(g, OBJ_X_SPEED, 0u);
        set_obj8(g, OBJ_X_SPEED + 1u, 0u);
        ride_armour_steer_air_punch(g);
        if (((obj8(g, OBJ_TERRAIN_TOUCH) | obj8(g, OBJ_CONTACT)) & 8u) != 0u || ((obj8(g, OBJ_Y_SPEED + 1u) & 0x80u) == 0u && (obj8(g, 0x37u) & 0x80u) == 0u)) {
            set_obj8(g, OBJ_Y_SPEED, 0u);
            set_obj8(g, OBJ_Y_SPEED + 1u, 0u);
        }
        if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u) {
            set_obj8(g, 0x4Cu, obj8(g, 0x4Cu) | 0x10u);
            set_obj8(g, OBJ_SUB_STATE, 0x18u);
            set_obj8(g, OBJ_STEP, 0u);
            g->y = index;
            return;
        }
        if (((uint16_t)(0xFA80u - obj16(g, OBJ_Y_SPEED)) & 0x8000u) == 0u) {
            set_obj16(g, OBJ_Y_SPEED, 0xFA80u);
        }
        move_brake_both(g);
    }
    g->y = index;
    step_anim(g);
}

ROUTINE(ride_armour_end_fire_pose) {
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u) {
        set_obj8(g, 0x4Cu, obj8(g, 0x4Cu) & 0xBFu);
    }
}

ROUTINE(ride_armour_dash) {
    uint8_t index = 0u;
    if (obj8(g, OBJ_STEP) != 0u) {
        index = (uint8_t)g->y;
    } else {
        if (obj8(g, 0x4Bu) == 3u) {
            set_a8(g, obj8(g, 0x4Bu));
            ride_armour_frog_swim(g);
            return;
        }
        add_obj8(g, OBJ_STEP, 1);
        g->y = 0u;
        ride_armour_start_dash_speed(g);
        set_a8(g, 6u);
        ride_armour_set_rider_anim(g);
        set_anim(g);
        index = (uint8_t)g->y;
    }
    spawn_ride_armour_slide_dust(g);
    ride_armour_check_eject(g);
    if (!g->z) {
        set_a8(g, 0x16u);
        g->y = index;
        ride_armour_set_state(g);
        return;
    }
    uint8_t index_3 = 0u;
    if ((obj8(g, OBJ_PARAM) & 2u) != 0u) {
        index_3 = index;
    } else {
        if ((obj8(g, 0x4Cu) & 4u) == 0u) {
            if ((obj8(g, 0x3Bu) & 0x80u) != 0u) {
                set_obj8(g, 0x4Cu, obj8(g, 0x4Cu) | 0x80u);
                set_obj8(g, OBJ_STEP, 0u);
                if (obj8(g, 0x4Bu) == 3u) {
                    set_obj8(g, OBJ_SUB_STATE, 0x22u);
                    g->y = index;
                    return;
                }
                set_obj8(g, OBJ_SUB_STATE, 8u);
                g->y = index;
                return;
            }
            uint8_t index_2 = 0u;
            if ((obj8(g, 0x4Cu) & 0x40u) == 0u) {
                if ((obj8(g, 0x3Bu) & 0x40u) == 0u) {
                    index_2 = index;
                } else {
                    g->y = index;
                    ride_armour_dash_attack(g);
                    if (g->c) {
                        return;
                    }
                    index_2 = (uint8_t)g->y;
                }
            } else {
                ride_armour_end_fire_pose(g);
                index_2 = index;
            }
            if (((obj8(g, OBJ_TERRAIN_TOUCH) | obj8(g, OBJ_CONTACT)) & 4u) == 0u) {
                set_a8(g, 0x18u);
                g->y = index_2;
                ride_armour_set_state(g);
                return;
            }
            if (((obj8(g, OBJ_TERRAIN_TOUCH) | obj8(g, OBJ_CONTACT)) & 3u) == 0u) {
                ride_armour_check_dash_held(g);
                if (!g->z) {
                    move_object_x(g);
                    add_obj8(g, 0x4Fu, -1);
                    if ((obj8(g, 0x4Fu) & 0x80u) == 0u) {
                        index_3 = index_2;
                        g->y = index_3;
                        step_anim(g);
                        return;
                    }
                }
            }
            set_a8(g, 0x10u);
            g->y = index_2;
            ride_armour_set_state(g);
            return;
        }
        index_3 = index;
    }
    g->y = index_3;
    step_anim(g);
}

ROUTINE(ride_armour_dash_end) {
    uint8_t index = 0u;
    if (obj8(g, OBJ_STEP) != 0u) {
        index = (uint8_t)g->y;
    } else {
        add_obj8(g, OBJ_STEP, 1);
        set_obj8(g, 0x34u, 0x30u);
        set_obj8(g, 0x35u, 1u);
        set_a8(g, 7u);
        ride_armour_set_rider_anim(g);
        set_anim(g);
        index = (uint8_t)g->y;
    }
    ride_armour_check_eject(g);
    if (!g->z) {
        set_a8(g, 0x16u);
        g->y = index;
        ride_armour_set_state(g);
        return;
    }
    if ((obj8(g, OBJ_PARAM) & 2u) == 0u && (obj8(g, 0x4Cu) & 4u) == 0u) {
        if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u) {
            set_a8(g, 2u);
            g->y = index;
            ride_armour_set_state(g);
            return;
        }
        if ((obj8(g, 0x3Bu) & 0x80u) != 0u) {
            set_obj8(g, OBJ_STEP, 0u);
            if (obj8(g, 0x4Bu) == 3u) {
                set_obj8(g, OBJ_SUB_STATE, 0x22u);
                g->y = index;
                return;
            }
            set_obj8(g, OBJ_SUB_STATE, 8u);
            g->y = index;
            return;
        }
        if ((obj8(g, 0x3Bu) & 0x40u) != 0u) {
            if ((obj8(g, 0x4Bu) & 2u) != 0u) {
                ride_armour_check_missile_limit(g);
                if (!g->c) {
                    set_obj8(g, OBJ_SUB_STATE, 0x1Cu);
                    set_obj8(g, OBJ_STEP, 0u);
                    ride_armour_spawn_missiles(g);
                    return;
                }
            } else {
                set_obj8(g, OBJ_SUB_STATE, 6u);
                set_obj8(g, OBJ_STEP, 0u);
            }
            g->y = index;
            return;
        }
        if ((obj8(g, 0x37u) & 3u) != 0u) {
            set_obj8(g, OBJ_STEP, 0u);
            if (obj8(g, 0x4Bu) == 3u) {
                set_obj8(g, OBJ_SUB_STATE, 0x1Eu);
                g->y = index;
                return;
            }
            set_obj8(g, OBJ_SUB_STATE, 4u);
            g->y = index;
            return;
        }
    }
    g->y = index;
    step_anim(g);
}

ROUTINE(ride_armour_dash_punch) {
    uint8_t index = 0u;
    if (obj8(g, OBJ_STEP) != 0u) {
        index = (uint8_t)g->y;
    } else {
        add_obj8(g, OBJ_STEP, 1);
        set_a8(g, 0x19u);
        ride_armour_spawn_shot(g);
        set_ram8(g, WRAM_SHOT_FIRED, (uint8_t)g->a + 1u);
        set_a8(g, 8u);
        ride_armour_set_rider_anim(g);
        set_anim(g);
        index = (uint8_t)g->y;
    }
    add_obj8(g, 0x4Fu, -1);
    if (((obj8(g, OBJ_TERRAIN_TOUCH) | obj8(g, OBJ_CONTACT)) & 4u) == 0u) {
        set_a8(g, 0x18u);
        g->y = index;
        ride_armour_set_state(g);
        return;
    }
    if ((obj8(g, OBJ_PARAM) & 2u) == 0u && (obj8(g, 0x4Cu) & 4u) == 0u) {
        if (((obj8(g, OBJ_TERRAIN_TOUCH) | obj8(g, OBJ_CONTACT)) & 3u) != 0u || (obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u) {
            uint8_t index_2 = 0u;
            if ((obj8(g, 0x4Fu) & 0x80u) == 0u) {
                index_2 = 0x0Eu;
            } else {
                index_2 = 0x10u;
            }
            set_obj8(g, OBJ_SUB_STATE, index_2);
            g->y = index;
            return;
        }
        ride_armour_check_dash_held(g);
        if (!g->z) {
            move_object_x(g);
        }
    }
    g->y = index;
    step_anim(g);
}

ROUTINE(ride_armour_dash_punch_unused) {
    if (obj8(g, OBJ_STEP) == 0u) {
        add_obj8(g, OBJ_STEP, 1);
        set_a8(g, 0x19u);
        ride_armour_spawn_shot(g);
        set_ram8(g, WRAM_SHOT_FIRED, (uint8_t)g->a + 1u);
        set_a8(g, 0x12u);
        ride_armour_set_rider_anim(g);
        set_anim(g);
    }
    add_obj8(g, 0x4Fu, -1);
    if (((obj8(g, OBJ_TERRAIN_TOUCH) | obj8(g, OBJ_CONTACT)) & 4u) == 0u) {
        set_a8(g, 0x18u);
        ride_armour_set_state(g);
        return;
    }
    if ((obj8(g, OBJ_PARAM) & 2u) == 0u && (obj8(g, 0x4Cu) & 4u) == 0u) {
        if (((obj8(g, OBJ_TERRAIN_TOUCH) | obj8(g, OBJ_CONTACT)) & 3u) != 0u || (obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u) {
            uint8_t index = 0u;
            if ((obj8(g, 0x4Fu) & 0x80u) == 0u) {
                index = 0x0Eu;
            } else {
                index = 0x10u;
            }
            set_obj8(g, OBJ_SUB_STATE, index);
            return;
        }
        ride_armour_check_dash_held(g);
        if (!g->z) {
            move_object_x(g);
        }
    }
    step_anim(g);
}

ROUTINE(ride_armour_board) {
    uint8_t index = 0u;
    if (obj8(g, OBJ_STEP) != 0u) {
        index = (uint8_t)g->y;
    } else {
        add_obj8(g, OBJ_STEP, 1);
        set_a8(g, 9u);
        ride_armour_set_rider_anim(g);
        set_anim(g);
        index = (uint8_t)g->y;
    }
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        if ((obj8(g, OBJ_FRAME_FLAGS) & 1u) != 0u) {
            ride_armour_board_nothing(g);
        }
        g->y = index;
        step_anim(g);
        return;
    }
    if (obj8(g, OBJ_DAMAGE) == 0u) {
        set_obj8(g, OBJ_INVULNERABLE, 0u);
    }
    set_obj8(g, OBJ_SUB_STATE, 2u);
    set_obj8(g, OBJ_STEP, 0u);
    g->y = index;
}

ROUTINE(ride_armour_eject) {
    uint16_t second = g->y;
    uint8_t index_2 = 0u;
    if (obj8(g, OBJ_STEP) != 0u) {
        index_2 = (uint8_t)g->y;
    } else {
        add_obj8(g, OBJ_STEP, 1);
        add_obj8(g, OBJ_INVULNERABLE, 1);
        set_obj16(g, 0x41u, 0u);
        set_obj16(g, 0x43u, 0u);
        set_obj16(g, 0x45u, 0x0040u);
        uint8_t value = 0u;
        if ((obj8(g, OBJ_PARAM) & 2u) != 0u) {
            value = 0u;
        } else {
            set_obj16(g, OBJ_X_SPEED, 0u);
            set_obj16(g, OBJ_Y_SPEED, 0x01DCu);
            set_obj8(g, OBJ_X_ACCEL, 0u);
            ride_armour_set_gravity(g);
            value = 1u;
        }
        uint8_t index = 0u;
        uint8_t value_2 = 0u;
        if ((obj8(g, OBJ_PARAM) & 0x40u) == 0u) {
            value_2 = value;
            index = second;
        } else {
            if ((obj8(g, OBJ_PARAM) & 2u) == 0u) {
                set_obj16(g, OBJ_Y_SPEED, 0u);
                set_obj16(g, OBJ_Y_ACCEL, 0u);
            }
            ride_armour_dismount_player(g);
            value_2 = high_byte(g->a);
            index = (uint8_t)g->y;
        }
        if (((obj8(g, OBJ_TERRAIN_TOUCH) | obj8(g, OBJ_CONTACT)) & 4u) == 0u) {
            set_a8(g, 0x18u);
            g->y = index;
            ride_armour_set_state(g);
            return;
        }
        g->a = (value_2 << 8) | 0x0Au;
        set_anim(g);
        index_2 = (uint8_t)g->y;
    }
    if (((obj8(g, OBJ_TERRAIN_TOUCH) | obj8(g, OBJ_CONTACT)) & 4u) != 0u) {
        set_obj8(g, OBJ_Y_SPEED, 0u);
        set_obj8(g, OBJ_Y_SPEED + 1u, 0u);
    }
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u) {
        set_obj8(g, OBJ_SUB_STATE, 0u);
        set_obj8(g, OBJ_STEP, 0u);
    }
    if ((obj8(g, OBJ_PARAM) & 2u) == 0u) {
        move_brake_both(g);
    }
    g->y = index_2;
    step_anim(g);
}

static bool has_rider(const Game *g) {
    return (obj8(g, RIDE_FLAGS) & HAS_RIDER) != 0u;
}

static bool move_flag(const Game *g, uint8_t flag) {
    return (obj8(g, RIDE_MOVE_FLAGS) & flag) != 0u;
}

static void clear_move_flag(Game *g, uint8_t flag) {
    set_obj8(g, RIDE_MOVE_FLAGS, obj8(g, RIDE_MOVE_FLAGS) & (uint8_t)~flag);
}

static void start_fall(Game *g) {
    if (!move_flag(g, FROM_AIR_PUNCH)) {
        ride_armour_set_gravity(g);
        set_obj8(g, OBJ_X_ACCEL, 0u);
        set_obj16(g, OBJ_X_SPEED, 0u);
        set_obj16(g, OBJ_Y_SPEED, 0u);
        set_obj16(g, RIDE_SAVED_ACCEL, obj16(g, OBJ_Y_ACCEL));
    }
    clear_move_flag(g, FROM_AIR_PUNCH);
    set_obj8(g, RIDE_MOVE_TIMER, 0x28u);
    add_obj8(g, OBJ_FLOOR_SNAP_OFF, 1);
    if (has_rider(g)) {
        if (move_flag(g, ALREADY_FALLING)) {
            clear_move_flag(g, ALREADY_FALLING);
            return;
        }
        rider_anim(g, 0x1Au);
    }
    start_anim(g, 0x1Au);
}

static void land_from_fall(Game *g) {
    if (has_rider(g)) {
        change_to(g, ARM_LAND);
        return;
    }
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0u);
    set_a8(g, 0x0Au);
    g->x = 2u;
    g->y = 1u;
    start_shake_y_with(g);
    change_to(g, ARM_EJECT);
}

static void attack_in_air(Game *g) {
    if ((obj8(g, RIDE_KIND) & 2u) == 0u) {
        set_obj8(g, OBJ_SUB_STATE, ARM_AIR_PUNCH);
        set_obj8(g, OBJ_STEP, 0u);
        return;
    }
    ride_armour_check_missile_limit(g);
    if (!g->c) {
        set_obj8(g, RIDE_MOVE_FLAGS, obj8(g, RIDE_MOVE_FLAGS) | MISSILE_POSE);
        show_pose(g, 0x11u);
        ride_armour_spawn_missiles(g);
    }
}

static void hover(Game *g) {
    uint8_t frames_left = obj8(g, RIDE_MOVE_TIMER);
    if (obj8(g, RIDE_KIND) != KIND_HAWK || (obj8(g, ARM_HELD) & 0x80u) == 0u || frames_left == 0u) {
        return;
    }
    if ((frames_left & 3u) == 0u) {
        spawn_ride_armour_hawk_jet(g);
    }
    add_obj8(g, RIDE_MOVE_TIMER, -1);
    set_obj16(g, OBJ_Y_SPEED, 0x0100u);
}

static bool control_fall(Game *g) {
    if (move_flag(g, MISSILE_POSE)) {
        ride_armour_end_fire_pose(g);
        step_anim(g);
    } else if ((obj8(g, ARM_PRESSED) & 0x40u) != 0u) {
        attack_in_air(g);
        return false;
    }
    set_obj16(g, OBJ_X_SPEED, 0u);
    ride_armour_steer_air(g);
    hover(g);
    return true;
}

ROUTINE(ride_armour_fall) {
    if (enter_state(g)) {
        start_fall(g);
    }
    if (has_rider(g)) {
        ride_armour_check_eject(g);
        if (!g->z) {
            change_to(g, ARM_EJECT);
            return;
        }
    }
    if (((obj8(g, OBJ_TERRAIN_TOUCH) | obj8(g, OBJ_CONTACT)) & 4u) != 0u) {
        land_from_fall(g);
        return;
    }
    if ((obj8(g, RIDE_FLAGS) & PUSHED_BACK) != 0u) {
        return;
    }
    if (has_rider(g) && !move_flag(g, HURT_BY_WATER) && !control_fall(g)) {
        return;
    }
    if (((uint16_t)(FASTEST_FALL - obj16(g, OBJ_Y_SPEED)) & 0x8000u) == 0u) {
        set_obj16(g, OBJ_Y_SPEED, FASTEST_FALL);
    }
    move_brake_both(g);
}

ROUTINE(ride_armour_drill) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: ride_armour_drill_start(g); break;
    case 2u: ride_armour_drill_hold(g); break;
    case 4u:
    case 0x0Au: ride_armour_drill_lunge(g); break;
    case 6u: ride_armour_drill_end(g); break;
    case 8u: ride_armour_drill_dash(g); break;
    default: break;
    }
}

ROUTINE(ride_armour_drill_start) {
    set_obj8(g, OBJ_STEP, 2u);
    set_a8(g, 0x19u);
    ride_armour_spawn_shot(g);
    set_ram8(g, WRAM_SHOT_FIRED, (uint8_t)g->a + 1u);
    set_a8(g, 0x0Bu);
    ride_armour_set_rider_anim(g);
    set_anim(g);
    ride_armour_drill_hold(g);
}

ROUTINE(ride_armour_drill_hold) {
    uint16_t second = g->y;
    if ((ram8(g, WRAM_FRAME_COUNTER) & 0x0Fu) == 0u) {
        play_sound_centred(g, 0x35u);
    }
    ride_armour_check_eject(g);
    if (!g->z) {
        set_a8(g, 0x16u);
        ride_armour_set_state(g);
        return;
    }
    uint8_t index = 0u;
    uint8_t index_2 = 0u;
    if ((obj8(g, OBJ_PARAM) & 2u) != 0u) {
        index = second;
    } else {
        if ((obj8(g, 0x4Cu) & 4u) != 0u) {
            index_2 = second;
            g->y = index_2;
            return;
        }
        ride_armour_read_facing(g);
        if (((obj8(g, OBJ_TERRAIN_TOUCH) | obj8(g, OBJ_CONTACT)) & 4u) == 0u) {
            set_a8(g, 0x18u);
            ride_armour_set_state(g);
            return;
        }
        if ((obj8(g, OBJ_PARAM) & 0x10u) != 0u) {
            set_obj8(g, OBJ_STEP, 8u);
            g->y = 0u;
            ride_armour_start_dash_speed(g);
            set_obj8(g, OBJ_PARAM, obj8(g, OBJ_PARAM) & 0xEFu);
            set_a8(g, 0x0Cu);
            ride_armour_set_rider_anim(g);
            set_anim(g);
            return;
        }
        if (obj8(g, 0x49u) != 0u) {
            index = second;
        } else {
            set_obj8(g, OBJ_STEP, 4u);
            spawn_ride_armour_hawk_jet(g);
            g->y = 2u;
            ride_armour_start_dash_speed(g);
            set_a8(g, 0x0Du);
            ride_armour_set_rider_anim(g);
            set_anim(g);
            index = (uint8_t)g->y;
        }
    }
    g->y = index;
    step_anim(g);
    index_2 = (uint8_t)g->y;
    g->y = index_2;
}

ROUTINE(ride_armour_drill_lunge) {
    uint16_t second = g->y;
    uint8_t index = 0u;
    if ((obj8(g, OBJ_PARAM) & 2u) != 0u) {
        index = (uint8_t)g->y;
    } else {
        if ((obj8(g, OBJ_FRAME_FLAGS) & 0x40u) == 0u) {
            set_a8(g, 0x22u);
            ride_armour_spawn_shot(g);
        }
        add_obj8(g, 0x4Fu, -1);
        if (obj8(g, 0x4Fu) != 0u) {
            index = second;
        } else {
            set_obj8(g, OBJ_STEP, 6u);
            set_a8(g, 0x0Eu);
            ride_armour_set_rider_anim(g);
            set_anim(g);
            index = (uint8_t)g->y;
        }
    }
    g->y = index;
    step_anim(g);
}

ROUTINE(ride_armour_drill_end) {
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        step_anim(g);
        return;
    }
    set_a8(g, 2u);
    ride_armour_set_state(g);
}

ROUTINE(ride_armour_drill_dash) {
    uint16_t second = g->y;
    spawn_ride_armour_slide_dust(g);
    ride_armour_check_eject(g);
    if (!g->z) {
        set_a8(g, 0x16u);
        ride_armour_set_state(g);
        return;
    }
    uint8_t index = 0u;
    uint8_t index_2 = 0u;
    if ((obj8(g, OBJ_PARAM) & 2u) != 0u) {
        index = second;
    } else if ((obj8(g, 0x4Cu) & 4u) != 0u) {
        index = second;
    } else {
        if (((obj8(g, OBJ_TERRAIN_TOUCH) | obj8(g, OBJ_CONTACT)) & 4u) == 0u) {
            set_a8(g, 0x18u);
            ride_armour_set_state(g);
            return;
        }
        move_object_x(g);
        ride_armour_check_dash_held(g);
        if (!g->z) {
            add_obj8(g, 0x4Fu, -1);
            if (obj8(g, 0x4Fu) != 0u) {
                index = second;
                if (obj8(g, 0x49u) != 0u) {
                    index_2 = index;
                } else {
                    set_obj8(g, OBJ_STEP, 0x0Au);
                    spawn_ride_armour_hawk_jet(g);
                    g->y = 2u;
                    ride_armour_start_dash_speed(g);
                    set_a8(g, 0x0Du);
                    ride_armour_set_rider_anim(g);
                    set_anim(g);
                    index_2 = (uint8_t)g->y;
                }
                g->y = index_2;
                step_anim(g);
                return;
            }
        }
        set_obj8(g, OBJ_STEP, 2u);
        set_a8(g, 0x0Bu);
        ride_armour_set_rider_anim(g);
        set_anim(g);
        index = (uint8_t)g->y;
    }
    if (obj8(g, 0x49u) != 0u) {
        index_2 = index;
    } else {
        set_obj8(g, OBJ_STEP, 0x0Au);
        spawn_ride_armour_hawk_jet(g);
        g->y = 2u;
        ride_armour_start_dash_speed(g);
        set_a8(g, 0x0Du);
        ride_armour_set_rider_anim(g);
        set_anim(g);
        index_2 = (uint8_t)g->y;
    }
    g->y = index_2;
    step_anim(g);
}

ROUTINE(ride_armour_go_to) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: ride_armour_go_to_start(g); break;
    case 2u: ride_armour_go_to_fall(g); break;
    case 4u: ride_armour_go_to_land(g); break;
    case 6u: ride_armour_go_to_land_wait(g); break;
    case 8u: ride_armour_go_to_walk(g); break;
    case 0x0Au: ride_armour_go_to_frog_air(g); break;
    case 0x0Cu: ride_armour_go_to_frog_land(g); break;
    case 0x0Eu: ride_armour_go_to_frog_crouch(g); break;
    case 0x10u: ride_armour_go_to_frog_hop(g); break;
    case 0x12u: ride_armour_go_to_frog_arrive(g); break;
    default: break;
    }
}

ROUTINE(ride_armour_go_to_start) {
    uint16_t value = obj16(g, 0x3Cu);
    if (((uint16_t)(value - obj16(g, OBJ_X)) & 0x8000u) == 0u) {
        set_obj8(g, 0x33u, obj8(g, 0x33u) | 0x40u);
    } else {
        set_obj8(g, 0x33u, obj8(g, 0x33u) & 0xBFu);
    }
    set_obj8(g, 0x40u, 0u);
    if (obj8(g, 0x4Bu) == 3u) {
        if (((obj8(g, OBJ_TERRAIN_TOUCH) | obj8(g, OBJ_CONTACT)) & 4u) == 0u) {
            set_obj8(g, OBJ_STEP, 0x0Au);
            return;
        }
        set_obj8(g, OBJ_STEP, 0x10u);
        set_a8(g, 3u);
        ride_armour_set_rider_anim(g);
        g->a = (high_byte(value) << 8) | 3u;
        set_anim(g);
        return;
    }
    if (((obj8(g, OBJ_TERRAIN_TOUCH) | obj8(g, OBJ_CONTACT)) & 4u) != 0u) {
        set_obj8(g, OBJ_STEP, 8u);
        set_a8(g, 1u);
        ride_armour_set_rider_anim(g);
        g->a = (high_byte(value) << 8) | 1u;
        set_anim(g);
        ride_armour_set_walk_speed(g);
        return;
    }
    add_obj8(g, OBJ_STEP, 1);
    add_obj8(g, OBJ_STEP, 1);
    ride_armour_set_gravity(g);
    set_obj8(g, OBJ_X_ACCEL, 0u);
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    add_obj8(g, OBJ_FLOOR_SNAP_OFF, 1);
    set_a8(g, 0x1Au);
    ride_armour_set_rider_anim(g);
    g->a = (high_byte(value) << 8) | 0x1Au;
    set_anim(g);
    ride_armour_go_to_frog_air(g);
}

ROUTINE(ride_armour_go_to_frog_air) {
    ride_armour_check_at_target(g);
    if (g->c) {
        ride_armour_go_to_fall(g);
        return;
    }
    set_obj8(g, OBJ_X_SPEED, 0u);
    set_obj8(g, OBJ_X_SPEED + 1u, 0u);
    ride_armour_go_to_fall(g);
}

ROUTINE(ride_armour_go_to_fall) {
    if (((obj8(g, OBJ_TERRAIN_TOUCH) | obj8(g, OBJ_CONTACT)) & 4u) != 0u) {
        add_obj8(g, OBJ_STEP, 1);
        add_obj8(g, OBJ_STEP, 1);
        return;
    }
    if (((uint16_t)(0xFA80u - obj16(g, OBJ_Y_SPEED)) & 0x8000u) == 0u) {
        set_obj16(g, OBJ_Y_SPEED, 0xFA80u);
    }
    move_brake_both(g);
}

ROUTINE(ride_armour_go_to_frog_land) {
    ride_armour_check_at_target(g);
    if (g->c) {
        ride_armour_go_to_land(g);
        return;
    }
    set_obj8(g, OBJ_STEP, 0x12u);
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0u);
    set_a8(g, 0x0Au);
    g->x = 2u;
    g->y = 1u;
    start_shake_y_with(g);
    if ((obj8(g, 0x4Cu) & 1u) == 0u) {
        spawn_ride_armour_landing_dust(g);
    }
    play_sound_centred(g, 0x32u);
    set_a8(g, 4u);
    ride_armour_set_rider_anim(g);
    set_anim(g);
    set_obj8(g, OBJ_TERRAIN_TOUCH, obj8(g, OBJ_TERRAIN_TOUCH) | 4u);
    ride_armour_go_to_land_wait(g);
}

ROUTINE(ride_armour_go_to_land) {
    add_obj8(g, OBJ_STEP, 1);
    add_obj8(g, OBJ_STEP, 1);
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0u);
    set_a8(g, 0x0Au);
    g->x = 2u;
    g->y = 1u;
    start_shake_y_with(g);
    if ((obj8(g, 0x4Cu) & 1u) == 0u) {
        spawn_ride_armour_landing_dust(g);
    }
    play_sound_centred(g, 0x32u);
    set_a8(g, 4u);
    ride_armour_set_rider_anim(g);
    set_anim(g);
    set_obj8(g, OBJ_TERRAIN_TOUCH, obj8(g, OBJ_TERRAIN_TOUCH) | 4u);
    ride_armour_go_to_land_wait(g);
}

ROUTINE(ride_armour_go_to_land_wait) {
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        add_obj8(g, OBJ_STEP, 1);
        add_obj8(g, OBJ_STEP, 1);
        ride_armour_face_target(g);
        set_a8(g, 1u);
        ride_armour_set_rider_anim(g);
        set_anim(g);
        uint16_t second = g->y;
        ride_armour_set_walk_speed(g);
        index = second;
    }
    g->y = index;
    step_anim(g);
}

ROUTINE(ride_armour_go_to_walk) {
    uint16_t value = 0u;
    if (((uint16_t)(obj16(g, OBJ_X) - obj16(g, 0x3Cu)) & 0x8000u) == 0u) {
        value = obj16(g, OBJ_X) - obj16(g, 0x3Cu);
    } else {
        value = 0u - (obj16(g, OBJ_X) - obj16(g, 0x3Cu));
    }
    if (value >= 2u) {
        ride_armour_set_walk_speed(g);
        move_object_x(g);
        step_anim(g);
        if ((obj8(g, OBJ_FRAME_FLAGS) & 3u) != 0u) {
            play_sound_centred(g, (obj8(g, OBJ_FRAME_FLAGS) & 3u) + 0x31u);
        }
        return;
    }
    set_a8(g, 0u);
    ride_armour_set_rider_anim(g);
    g->a = (high_byte(value) << 8) | 0u;
    set_anim(g);
    set_a8(g, 0x28u);
    ride_armour_set_state(g);
}

ROUTINE(ride_armour_go_to_frog_crouch) {
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        add_obj8(g, OBJ_STEP, 1);
        add_obj8(g, OBJ_STEP, 1);
        ride_armour_face_target(g);
        set_a8(g, 3u);
        ride_armour_set_rider_anim(g);
        set_anim(g);
        index = (uint8_t)g->y;
    }
    g->y = index;
    step_anim(g);
}

ROUTINE(ride_armour_go_to_frog_hop) {
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u) {
        ride_armour_face_target(g);
        uint16_t value = 0u;
        if ((obj16(g, OBJ_TILE_SET + 1u) & 0x4000u) != 0u) {
            value = 0x0130u;
        } else {
            value = 0xFED0u;
        }
        set_obj16(g, OBJ_X_SPEED, value);
        set_obj16(g, OBJ_Y_SPEED, 0x0340u);
        set_obj16(g, OBJ_Y_ACCEL, 0x0040u);
        set_obj8(g, OBJ_STEP, 0x0Au);
        move_brake_both(g);
    }
    step_anim(g);
}

ROUTINE(ride_armour_go_to_frog_arrive) {
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        step_anim(g);
        return;
    }
    set_a8(g, 0u);
    ride_armour_set_rider_anim(g);
    set_anim(g);
    set_a8(g, 0x28u);
    ride_armour_set_state(g);
}

ROUTINE(ride_armour_face_target) {
    if (((uint16_t)(obj16(g, 0x3Cu) - obj16(g, OBJ_X)) & 0x8000u) == 0u) {
        set_obj8(g, 0x33u, obj8(g, 0x33u) | 0x40u);
    } else {
        set_obj8(g, 0x33u, obj8(g, 0x33u) & 0xBFu);
    }
    g->a = (obj8(g, 0x3Du) << 8) | 0x40u;
}

ROUTINE(ride_armour_check_at_target) {
    uint16_t value = 0u;
    if (((uint16_t)(obj16(g, OBJ_X) - obj16(g, 0x3Cu)) & 0x8000u) == 0u) {
        value = obj16(g, OBJ_X) - obj16(g, 0x3Cu);
    } else {
        value = 0u - (obj16(g, OBJ_X) - obj16(g, 0x3Cu));
    }
    g->a = value;
    g->c = value >= 2u;
}

ROUTINE(ride_armour_scene_stand) {
    uint8_t index = 0u;
    if (obj8(g, OBJ_STEP) != 0u) {
        index = (uint8_t)g->y;
    } else {
        add_obj8(g, OBJ_STEP, 1);
        set_a8(g, 0u);
        ride_armour_set_rider_anim(g);
        set_anim(g);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(ride_armour_remove) {
    remove_object(g);
}

ROUTINE(ride_armour_mount_player) {
    set_ram8(g, WRAM_PLAYER_FORCED_STATE, 0xACu);
    set_ram8(g, WRAM_PLAYER_SHOT_FLAGS, ram8(g, WRAM_PLAYER_SHOT_FLAGS) & 0xFEu);
    set_ram8(g, WRAM_PLAYER_SCENE_FLAGS, ram8(g, WRAM_PLAYER_SCENE_FLAGS) & 0x7Fu);
    set_ram8(g, WRAM_PLAYER_INVULNERABLE, 0x80u);
    set_ram8(g, WRAM_PLAYER_TERRAIN_OFF, 0x80u);
    set_ram8(g, WRAM_PLAYER_CHARGE_OFF, 0x80u);
    set_ram8(g, WRAM_PLAYER_CHARGE_STATE, 0u);
    set_ram8(g, WRAM_PLAYER_CHARGE_FLASH_LEVEL, 0u);
    set_ram8(g, WRAM_PLAYER_FIRST_SHOT_READY, 0u);
    set_ram8(g, WRAM_PLAYER_SECOND_SHOT_READY, 0u);
    set_ram8(g, WRAM_PLAYER_SABRE_READY, 0u);
    set_ram8(g, WRAM_PLAYER_BLINK_TIMER, 0u);
    set_ram8(g, WRAM_PLAYER_TERRAIN_TOUCH, 0u);
    set_ram8(g, WRAM_PLAYER_VISIBLE, 1u);
    play_sound_centred(g, 3u);
    uint8_t index = 0u;
    if ((ram8(g, WRAM_ARMOUR) & 1u) == 0u) {
        index = 0x6Au;
    } else {
        index = 0x6Bu;
    }
    set_ram8(g, WRAM_PLAYER_SPRITE_SET, index);
    set_ram8(g, 0x0AF8u, 0x6Cu);
    set_ram8(g, 0x0B18u, 0x6Cu);
    set_ram8(g, 0x0B38u, 0x6Cu);
    set_ram8(g, 0x0AE9u, 0u);
    set_ram8(g, 0x0B09u, 0u);
    set_ram8(g, 0x0B29u, 0u);
    load_weapon_palette_long(g);
    set_ram16(g, WRAM_PLAYER_TILE_SET, (uint16_t)X_RIDING_FRAME_TILES);
    set_ram16(g, WRAM_PLAYER_HITBOX, (uint16_t)RIDE_ARMOUR_MOUNT_PLAYER_PLAYER_HITBOX);
    set_obj8(g, OBJ_PARAM, obj8(g, OBJ_PARAM) | 0x40u);
    set_ram8(g, WRAM_HEALTH_BAR_STATE, 0x0Au);
    g->y = 0x005Eu;
    queue_uploads_long(g);
    g->y = (uint8_t)g->y;
    ride_armour_carry_rider(g);
}

ROUTINE(ride_armour_dismount_player_in_scene) {
    set_ram8(g, WRAM_PLAYER_INVULNERABLE, 0u);
    set_ram8(g, WRAM_PLAYER_TERRAIN_OFF, 0u);
    set_ram8(g, WRAM_PLAYER_CHARGE_OFF, 0u);
    set_obj8(g, OBJ_PARAM, obj8(g, OBJ_PARAM) & 0xBFu);
    g->a = obj16(g, 0x3Cu);
    force_walk_to_x_off_ride(g);
    set_ram8(g, WRAM_PLAYER_VISIBLE, 1u);
    set_ram8(g, 0x0AF8u, 0x5Du);
    set_ram8(g, 0x0B18u, 0x5Du);
    set_ram8(g, 0x0B38u, 0x5Du);
    set_ram8(g, 0x0AE9u, 0u);
    set_ram8(g, 0x0B09u, 0u);
    set_ram8(g, 0x0B29u, 0u);
    uint16_t value = 0u;
    if (obj16(g, 0x34u) == 0x0130u) {
        value = 0x0178u;
    } else {
        value = 0x0375u;
    }
    set_ram16(g, WRAM_PLAYER_RUN_SPEED, value);
    set_ram16(g, WRAM_PLAYER_X_SPEED, 0u);
    set_ram16(g, WRAM_PLAYER_Y_SPEED, 0x0553u);
    set_ram16(g, WRAM_PLAYER_HITBOX, (uint16_t)RIDE_ARMOUR_DISMOUNT_PLAYER_PLAYER_HITBOX);
    set_ram16(g, WRAM_PLAYER_TILE_SET, (uint16_t)X_MOVE_FRAME_TILES);
    uint8_t index = 0u;
    if ((ram8(g, WRAM_ARMOUR) & 1u) == 0u) {
        index = 0u;
    } else {
        index = 0x18u;
    }
    set_ram8(g, WRAM_PLAYER_SPRITE_SET, index);
    set_ram8(g, WRAM_PLAYER_X_ACCEL, 0u);
    set_ram8(g, WRAM_PLAYER_Y_ACCEL, 0x40u);
    set_obj8(g, OBJ_PARAM, obj8(g, OBJ_PARAM) & 0xBFu);
    set_ram8(g, WRAM_HEALTH_BAR_STATE, 0u);
    g->y = 0x005Au;
    queue_uploads_long(g);
    g->y = (uint8_t)g->y;
}

ROUTINE(ride_armour_dismount_player) {
    set_ram8(g, WRAM_PLAYER_FORCED_STATE, 0x86u);
    set_ram8(g, WRAM_PLAYER_SCENE_FLAGS, ram8(g, WRAM_PLAYER_SCENE_FLAGS) & 0x7Fu);
    set_ram8(g, WRAM_PLAYER_INVULNERABLE, 0u);
    set_ram8(g, WRAM_PLAYER_TERRAIN_OFF, 0u);
    set_ram8(g, WRAM_PLAYER_CHARGE_OFF, 0u);
    set_ram8(g, WRAM_PLAYER_VISIBLE, 1u);
    set_ram8(g, 0x0AF8u, 0x5Du);
    set_ram8(g, 0x0B18u, 0x5Du);
    set_ram8(g, 0x0B38u, 0x5Du);
    set_ram8(g, 0x0AE9u, 0u);
    set_ram8(g, 0x0B09u, 0u);
    set_ram8(g, 0x0B29u, 0u);
    uint16_t value = 0u;
    if (obj16(g, 0x34u) == 0x0130u) {
        value = 0x0178u;
    } else {
        value = 0x0375u;
    }
    set_ram16(g, WRAM_PLAYER_RUN_SPEED, value);
    set_ram16(g, WRAM_PLAYER_X_SPEED, 0u);
    set_ram16(g, WRAM_PLAYER_Y_SPEED, 0x0553u);
    set_ram16(g, WRAM_PLAYER_HITBOX, (uint16_t)RIDE_ARMOUR_DISMOUNT_PLAYER_PLAYER_HITBOX);
    set_ram16(g, WRAM_PLAYER_TILE_SET, (uint16_t)X_MOVE_FRAME_TILES);
    uint8_t index = 0u;
    if ((ram8(g, WRAM_ARMOUR) & 1u) == 0u) {
        index = 0u;
    } else {
        index = 0x18u;
    }
    set_ram8(g, WRAM_PLAYER_SPRITE_SET, index);
    set_ram8(g, WRAM_PLAYER_X_ACCEL, 0u);
    set_ram8(g, WRAM_PLAYER_Y_ACCEL, 0x40u);
    set_obj8(g, OBJ_PARAM, obj8(g, OBJ_PARAM) & 0xBFu);
    set_ram8(g, WRAM_HEALTH_BAR_STATE, 0u);
    g->y = 0x005Au;
    queue_uploads_long(g);
    g->y = (uint8_t)g->y;
}

ROUTINE(ride_armour_check_eject) {
    bool flag = false;
    if ((obj8(g, 0x37u) & 8u) == 0u) {
        flag = (obj8(g, 0x37u) & 8u) == 0u;
    } else {
        flag = (obj8(g, 0x3Bu) & 0x80u) == 0u;
    }
    g->z = flag;
}

ROUTINE(ride_armour_set_rider_anim) {
    if (obj8(g, 0x3Eu) == 0u) {
        set_ram8(g, WRAM_PLAYER_SCENE_ANIM, (uint8_t)g->a);
        set_ram8(g, WRAM_PLAYER_STEP, 0u);
    }
}

ROUTINE(ride_armour_set_state) {
    set_obj8(g, OBJ_SUB_STATE, (uint8_t)g->a);
    set_obj8(g, OBJ_STEP, 0u);
}

ROUTINE(ride_armour_dash_attack) {
    if ((obj8(g, 0x4Bu) & 2u) == 0u) {
        set_obj8(g, OBJ_SUB_STATE, 0x12u);
        set_obj8(g, OBJ_STEP, 0u);
        g->c = true;
        return;
    }
    ride_armour_check_missile_limit(g);
    if (g->c) {
        g->c = false;
        return;
    }
    set_a8(g, 0x12u);
    ride_armour_set_rider_anim(g);
    set_anim(g);
    ride_armour_spawn_missiles(g);
}

ROUTINE(ride_armour_check_missile_limit) {
    if ((int8_t)(obj8(g, 0x4Du) - 6u) < 0) {
        g->c = false;
        return;
    }
    g->c = true;
}

ROUTINE(ride_armour_spawn_missiles) {
    set_ram8(g, 0u, rom8(g, RIDE_ARMOUR_SPAWN_MISSILES_DATA + (uint8_t)(obj8(g, 0x4Bu) - 2u)));
    uint16_t index = 1u;
    uint16_t index_2 = 0u;
    for (;;) {
        find_shot_slot(g);
        if (!g->z) {
            index_2 = index;
            break;
        }
        add_obj8(g, 0x4Du, 1);
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, ram8(g, 0u));
        set_near8(g, g->x + OBJ_PARAM, index);
        set_near8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR) | 0x29u);
        index = index - 1u;
        if ((index & 0x8000u) != 0u) {
            index_2 = index;
            break;
        }
    }
    g->y = (uint8_t)index_2;
    g->c = false;
}

ROUTINE(ride_armour_set_walk_speed) {
    uint16_t value = 0u;
    if (obj8(g, 0x4Bu) == 3u) {
        value = 0x0040u;
    } else {
        value = 0x0130u;
    }
    uint16_t value_2 = 0u;
    if ((obj16(g, OBJ_TILE_SET + 1u) & 0x4000u) != 0u) {
        value_2 = value;
    } else {
        value_2 = 0u - value;
    }
    set_obj16(g, OBJ_X_SPEED, value_2);
    set_obj8(g, OBJ_X_ACCEL, 0u);
}

static void steer(Game *g, bool right) {
    uint16_t speed = obj16(g, ARM_AIR_SPEED);
    g->a = right ? speed : (uint16_t)(0u - speed);
    set_obj16(g, OBJ_X_SPEED, g->a);
}

ROUTINE(ride_armour_steer_air) {
    ride_armour_read_facing(g);
    if (!g->z) {
        steer(g, is_facing_right(g));
    }
}

ROUTINE(ride_armour_steer_air_punch) {
    uint8_t side = obj8(g, ARM_HELD) & 0x03u;
    set_a8(g, side);
    if (side != 0u) {
        g->x = side;
        steer(g, side == 1u);
    }
}

ROUTINE(ride_armour_read_facing) {
    if ((obj8(g, 0x37u) & 2u) != 0u) {
        set_obj8(g, 0x33u, obj8(g, 0x33u) & 0xBFu);
        g->z = false;
        return;
    }
    bool flag = false;
    if ((obj8(g, 0x37u) & 1u) == 0u) {
        flag = (obj8(g, 0x37u) & 1u) == 0u;
    } else {
        uint8_t value = obj8(g, 0x33u);
        set_obj8(g, 0x33u, value | 0x40u);
        flag = (value & 0x40u) == 0u;
    }
    g->z = flag;
}

ROUTINE(ride_armour_carry_rider) {
    set_ram16(g, WRAM_PLAYER_X, obj16(g, OBJ_X));
    uint16_t y = obj16(g, OBJ_Y);
    set_ram16(g, WRAM_PLAYER_Y, y);
    set_ram8(g, WRAM_PLAYER_FACING, obj8(g, 0x33u));
    g->a = (high_byte(y) << 8) | ram8(g, WRAM_PLAYER_FACING);
}

ROUTINE(ride_armour_check_dash_tap) {
    if ((obj8(g, 0x4Cu) & 4u) != 0u) {
        return;
    }
    if (obj8(g, 0x3Eu) != 0u || (obj8(g, OBJ_PARAM) & 2u) != 0u) {
        return;
    }
    if (obj8(g, OBJ_GROUP) == 0u) {
        if ((obj8(g, 0x3Bu) & 3u) != 0u) {
            set_obj8(g, OBJ_SPAWN_FLAG + 1u, obj8(g, 0x3Bu) & 3u);
            add_obj8(g, OBJ_GROUP, 1);
            set_obj8(g, OBJ_SPAWN_FLAG, 0x0Cu);
        }
        return;
    }
    if ((obj8(g, 0x3Bu) & obj8(g, OBJ_SPAWN_FLAG + 1u)) != 0u) {
        ride_armour_check_can_dash(g);
        if (g->z) {
            if (!g->v) {
                set_obj8(g, OBJ_PARAM, obj8(g, OBJ_PARAM) & 0xF7u);
                set_a8(g, 0x0Eu);
                ride_armour_set_state(g);
                return;
            }
            if (obj8(g, OBJ_STEP) == 2u) {
                set_obj8(g, OBJ_PARAM, obj8(g, OBJ_PARAM) & 0xF7u);
                set_obj8(g, OBJ_PARAM, obj8(g, OBJ_PARAM) | 0x10u);
            }
        }
    }
    add_obj8(g, OBJ_SPAWN_FLAG, -1);
    if (obj8(g, OBJ_SPAWN_FLAG) == 0u) {
        set_obj8(g, OBJ_GROUP, 0u);
    }
}

ROUTINE(ride_armour_check_can_dash) {
    bool flag = false;
    if (obj8(g, OBJ_SUB_STATE) == 2u) {
        flag = obj8(g, OBJ_SUB_STATE) == 2u;
    } else if (obj8(g, OBJ_SUB_STATE) == 4u) {
        flag = obj8(g, OBJ_SUB_STATE) == 4u;
    } else if (obj8(g, OBJ_SUB_STATE) == 0x0Au) {
        flag = obj8(g, OBJ_SUB_STATE) == 0x0Au;
    } else {
        if (obj8(g, OBJ_SUB_STATE) == 0x1Au) {
            g->z = obj8(g, OBJ_SUB_STATE) == 0x1Au;
            g->v = true;
            return;
        }
        flag = obj8(g, OBJ_SUB_STATE) == 0x1Au;
    }
    g->z = flag;
    g->v = false;
}

ROUTINE(ride_armour_check_dash_button) {
    if (obj8(g, 0x3Eu) != 0u || (obj8(g, OBJ_PARAM) & 2u) != 0u || (obj8(g, 0x4Cu) & 4u) != 0u) {
        return;
    }
    if ((obj8(g, 0x3Au) & 0x80u) != 0u) {
        ride_armour_check_can_dash(g);
        if (g->z) {
            if (!g->v) {
                set_obj8(g, OBJ_PARAM, obj8(g, OBJ_PARAM) | 8u);
                set_a8(g, 0x0Eu);
                ride_armour_set_state(g);
                return;
            }
            if (obj8(g, OBJ_STEP) == 2u) {
                set_obj8(g, OBJ_PARAM, obj8(g, OBJ_PARAM) | 8u);
                set_obj8(g, OBJ_PARAM, obj8(g, OBJ_PARAM) | 0x10u);
            }
        }
    }
}

ROUTINE(ride_armour_blink_rider) {
    if ((obj8(g, OBJ_PARAM) & 0x40u) != 0u) {
        uint8_t damage = obj8(g, OBJ_DAMAGE);
        if (damage != 0u) {
            set_ram8(g, WRAM_PLAYER_VISIBLE, 1u);
            if ((damage & 1u) != 0u) {
                set_ram8(g, WRAM_PLAYER_VISIBLE, 0u);
            }
        }
    }
}

ROUTINE(ride_armour_count_to_blast) {
    if ((obj8(g, OBJ_PARAM) & 0x80u) != 0u) {
        add_obj8(g, OBJ_TILE_SET + 1u, -1);
        if (obj8(g, OBJ_TILE_SET + 1u) == 0u) {
            set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xF1u);
            set_obj8(g, OBJ_TILE_SET + 1u, obj8(g, 0x47u));
            add_obj8(g, 0x47u, -1);
            if (obj8(g, 0x47u) == 0u) {
                set_obj8(g, 0x3Eu, 2u);
            }
        }
    }
}

ROUTINE(ride_armour_blast) {
    switch (obj8(g, 0x3Eu)) {
    case 0u: ride_armour_blast_none(g); break;
    case 2u: ride_armour_blast_start(g); break;
    case 4u: ride_armour_blast_burn(g); break;
    default: break;
    }
}

ROUTINE(ride_armour_blast_start) {
    set_obj8(g, 0x3Eu, 4u);
    set_obj8(g, OBJ_ATTR, obj8(g, 0x33u) | 0x29u);
    set_obj8(g, OBJ_DAMAGE, 0xFFu);
    uint8_t index_2 = 0u;
    uint8_t value = 0u;
    if ((obj8(g, OBJ_PARAM) & 0x40u) == 0u) {
        value = 0x0Du;
        index_2 = (uint8_t)g->y;
    } else {
        uint8_t index = 0u;
        if (obj8(g, OBJ_SUB_STATE) != 0x28u && obj8(g, OBJ_SUB_STATE) != 0x26u) {
            ride_armour_dismount_player(g);
            index = (uint8_t)g->y;
        } else {
            ride_armour_dismount_player_in_scene(g);
            index = (uint8_t)g->y;
        }
        value = 0u;
        index_2 = index;
    }
    set_obj8(g, OBJ_GROUP, value);
    set_obj8(g, OBJ_PARAM, obj8(g, OBJ_PARAM) | 4u);
    set_obj8(g, OBJ_VISIBLE, 0u);
    set_obj8(g, 0x4Fu, 0x1Eu);
    spawn_ride_armour_pieces(g);
    g->y = index_2;
    ride_armour_blast_none(g);
}

ROUTINE(ride_armour_blast_none) {
    (void)g;
}

ROUTINE(ride_armour_blast_burn) {
    add_obj8(g, 0x4Fu, -1);
    if (obj8(g, 0x4Fu) == 0u) {
        spawn_explosion(g);
        set_obj8(g, OBJ_STATE, 4u);
        set_a8(g, 4u);
        return;
    }
    uint16_t value = 0u;
    if ((obj16(g, OBJ_TILE_SET + 1u) & 0x4000u) == 0u) {
        value = obj8(g, OBJ_GROUP);
    } else {
        value = 0u - obj8(g, OBJ_GROUP);
    }
    set_ram16(g, 0u, value - 0x000Du);
    set_ram16(g, 2u, 0u);
    set_ram16(g, 4u, 0x001Fu);
    set_ram16(g, 6u, 0x001Fu);
    set_ram8(g, 8u, 7u);
    check_far_off_screen(g);
    if (!g->c) {
        spawn_random_explosions(g);
    }
}

ROUTINE(ride_armour_knockback) {
    if (obj8(g, OBJ_SUB_STATE) != 0x26u) {
        set_a8(g, obj8(g, OBJ_SUB_STATE));
        switch (obj8(g, 0x40u)) {
        case 0u: ride_armour_knockback_none(g); break;
        case 2u: ride_armour_knockback_start(g); break;
        case 4u: ride_armour_knockback_slide(g); break;
        default: break;
        }
        return;
    }
    set_obj8(g, 0x40u, 0u);
    set_obj8(g, OBJ_PARAM, obj8(g, OBJ_PARAM) & 0xFDu);
}

ROUTINE(ride_armour_knockback_start) {
    set_obj8(g, 0x40u, 4u);
    set_obj16(g, 0x41u, obj16(g, OBJ_X_SPEED));
    set_obj16(g, 0x43u, obj16(g, OBJ_Y_SPEED));
    set_obj16(g, 0x45u, obj16(g, OBJ_Y_ACCEL));
    set_obj16(g, OBJ_X_SPEED, obj16(g, 0x3Eu) & 0xFF00u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    ride_armour_set_gravity(g);
    set_obj8(g, OBJ_X_ACCEL, 0x40u);
    set_obj8(g, OBJ_TILE_SET, 0u);
    ride_armour_knockback_none(g);
}

ROUTINE(ride_armour_knockback_none) {
    (void)g;
}

ROUTINE(ride_armour_knockback_slide) {
    if ((obj8(g, 0x33u) & 0x40u) == 0u) {
        move_brake_both(g);
    } else {
        move_brake_y_speed_x(g);
    }
    uint16_t value = 0u;
    if ((obj16(g, OBJ_X_SPEED) & 0x8000u) == 0u) {
        value = obj16(g, OBJ_X_SPEED);
    } else {
        value = 0u - obj16(g, OBJ_X_SPEED);
    }
    if (value < 0x0040u) {
        set_obj8(g, OBJ_PARAM, obj8(g, OBJ_PARAM) & 0xFDu);
        set_obj8(g, 0x40u, 0u);
        set_obj16(g, OBJ_X_SPEED, obj16(g, 0x41u));
        set_obj16(g, OBJ_Y_ACCEL, obj16(g, 0x45u));
    }
    if (((obj8(g, OBJ_TERRAIN_TOUCH) | obj8(g, OBJ_CONTACT)) & 4u) != 0u) {
        set_obj8(g, OBJ_Y_SPEED, 0u);
        set_obj8(g, OBJ_Y_SPEED + 1u, 0u);
        spawn_ride_armour_slide_dust(g);
    }
}

ROUTINE(ride_armour_spawn_shot) {
    uint16_t second = g->y;
    set_ram8(g, 0u, (uint8_t)g->a);
    find_shot_slot(g);
    uint8_t value = 0u;
    if (!g->z) {
        value = (uint8_t)g->a;
    } else {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, ram8(g, 0u));
        set_near8(g, g->x + OBJ_PARAM, 0u);
        value = ram8(g, 0u);
    }
    set_a8(g, value);
    g->y = (uint8_t)second;
}

ROUTINE(ride_armour_check_far_away) {
    uint16_t value_2 = (obj16(g, OBJ_X) - ram16(g, WRAM_CAMERA_X)) + 0x0080u;
    bool flag = false;
    uint16_t value = 0u;
    if (value_2 >= 0x0200u) {
        value = value_2;
        flag = value_2 >= 0x0200u;
    } else {
        value = (obj16(g, OBJ_Y) - ram16(g, WRAM_CAMERA_Y)) + 0x0060u;
        flag = value >= 0x01A0u;
    }
    g->a = value;
    g->c = flag;
}

ROUTINE(ride_armour_check_dash_held) {
    if ((obj8(g, OBJ_PARAM) & 8u) == 0u) {
        uint8_t value = 0u;
        if ((obj8(g, 0x33u) & 0x40u) != 0u) {
            value = 1u;
        } else {
            value = 2u;
        }
        g->z = (obj8(g, 0x37u) & value) == 0u;
        return;
    }
    uint8_t value_2 = 0u;
    if ((obj8(g, 0x33u) & 0x40u) != 0u) {
        value_2 = 2u;
    } else {
        value_2 = 1u;
    }
    if ((obj8(g, 0x37u) & value_2) != 0u) {
        g->z = true;
        return;
    }
    g->z = (obj8(g, 0x36u) & 0x80u) == 0u;
}

ROUTINE(ride_armour_check_forward_held) {
    (void)g;
}

ROUTINE(spawn_ride_armour_pieces) {
    play_sound_here(g, 0x29u);
    set_ram8(g, 0u, obj8(g, OBJ_LAYER));
    set_ram8(g, 1u, obj8(g, OBJ_ATTR));
    set_a8(g, 0x13u);
    spawn_debris_piece(g);
    set_a8(g, 0x14u);
    spawn_debris_piece(g);
    set_a8(g, 0x15u);
    spawn_debris_piece(g);
    set_a8(g, 0x16u);
    spawn_debris_piece(g);
    set_a8(g, 0x17u);
    spawn_debris_piece(g);
    set_a8(g, 0x18u);
    spawn_debris_piece(g);
    set_a8(g, 0x19u);
    spawn_debris_piece(g);
}

ROUTINE(spawn_ride_armour_hurt_effect) {
    uint16_t second = g->y;
    set_ram8(g, 0u, 0u);
    find_effect_slot(g);
    uint8_t value = 0u;
    uint8_t value_2 = 0u;
    if (!g->z) {
        value = high_byte(g->a);
        value_2 = (uint8_t)g->a;
    } else {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x2Cu);
        set_near8(g, g->x + OBJ_PARAM, ram8(g, 0u));
        set_near8(g, g->x + OBJ_LAYER, obj8(g, OBJ_LAYER));
        set_near8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR) | obj8(g, 0x33u));
        set_near16(g, g->x + OBJ_SPAWN_FLAG, g->dp);
        value = high_byte(g->dp);
        value_2 = (uint8_t)g->dp;
    }
    g->a = (value << 8) | value_2;
    g->y = (uint8_t)second;
}

ROUTINE(spawn_ride_armour_hawk_jet) {
    uint16_t second = g->y;
    if (obj8(g, 0x4Bu) != 2u) {
        return;
    }
    set_ram8(g, 0u, 4u);
    find_effect_slot(g);
    uint8_t value = 0u;
    uint8_t value_2 = 0u;
    if (!g->z) {
        value = high_byte(g->a);
        value_2 = (uint8_t)g->a;
    } else {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x2Cu);
        set_near8(g, g->x + OBJ_PARAM, ram8(g, 0u));
        set_near8(g, g->x + OBJ_LAYER, obj8(g, OBJ_LAYER));
        set_near8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR) | obj8(g, 0x33u));
        set_near16(g, g->x + OBJ_SPAWN_FLAG, g->dp);
        value = high_byte(g->dp);
        value_2 = (uint8_t)g->dp;
    }
    g->a = (value << 8) | value_2;
    g->y = (uint8_t)second;
}

ROUTINE(ride_armour_board_nothing) {
    (void)g;
}

ROUTINE(spawn_ride_armour_step_spark) {
    find_effect_slot(g);
    if (g->z) {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x10u);
        set_near8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR) | obj8(g, 0x33u));
        set_near8(g, g->x + OBJ_PARAM, 0x13u);
        set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X));
        set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y));
    }
}

ROUTINE(spawn_ride_armour_landing_dust) {
    uint16_t index = 3u;
    uint16_t value = 0u;
    uint8_t value_2 = 0u;
    uint8_t value_3 = 0u;
    uint16_t value_4 = 0u;
    for (;;) {
        find_effect_slot(g);
        uint16_t slot = g->x;
        if (!g->z) {
            value_2 = high_byte(g->a);
            value_3 = (uint8_t)g->a;
            break;
        }
        set_near8(g, slot, near8(g, slot) + 1u);
        set_near8(g, slot + OBJ_TYPE, 9u);
        set_near8(g, slot + OBJ_PARAM, 0u);
        set_near16(g, slot + OBJ_Y, obj16(g, OBJ_Y) + 0x001Cu);
        random(g);
        uint16_t value_5 = ((uint8_t)g->a & 7u) + 8u;
        if (index == 1u) {
            value = value_5;
        } else {
            value_4 = 0u - value_5;
            value = value_4;
        }
        set_near16(g, slot + OBJ_X, value + obj16(g, OBJ_X));
        index = index - 1u;
        if ((index & 0x8000u) != 0u) {
            value_2 = high_byte(near16(g, slot + OBJ_X));
            value_3 = near16(g, slot + OBJ_X);
            break;
        }
    }
    g->a = (value_2 << 8) | value_3;
}

static void start_dust(Game *g, uint16_t slot) {
    add_ram8(g, slot + OBJ_ACTIVE, 1);
    set_ram8(g, slot + OBJ_TYPE, 0x09u);
    set_ram8(g, slot + OBJ_PARAM, 0u);
    set_ram16(g, slot + OBJ_Y, (uint16_t)(obj16(g, OBJ_Y) + 0x1Cu));
}

ROUTINE(spawn_ride_armour_slide_dust) {
    if (obj8(g, ARM_DUST) >= 4u || (ram8(g, WRAM_FRAME_COUNTER) & 0x03u) != 0u) {
        return;
    }
    find_effect_slot(g);
    if (g->z) {
        add_obj8(g, ARM_DUST, 1);
        start_dust(g, g->x);
        set_ram16(g, g->x + OBJ_X, obj16(g, OBJ_X));
    }
    g->x &= 0xFFu;
}

ROUTINE(ride_armour_read_fire_hold) {
    if ((obj8(g, OBJ_PARAM) & 2u) != 0u) {
        return;
    }
    switch (obj8(g, 0x49u)) {
    case 0u: ride_armour_fire_released(g); break;
    case 2u: ride_armour_fire_counting(g); break;
    case 4u: ride_armour_fire_held(g); break;
    default: break;
    }
}

ROUTINE(ride_armour_fire_released) {
    if (obj8(g, 0x4Bu) == 1u && (obj8(g, 0x37u) & 0x40u) != 0u) {
        set_obj8(g, 0x49u, 2u);
        set_obj8(g, 0x48u, 0x3Cu);
    }
}

ROUTINE(ride_armour_fire_counting) {
    if ((obj8(g, 0x37u) & 0x40u) == 0u) {
        set_obj8(g, 0x49u, 0u);
        return;
    }
    add_obj8(g, 0x48u, -1);
    if (obj8(g, 0x48u) == 0u) {
        set_obj8(g, 0x49u, 4u);
    }
}

ROUTINE(ride_armour_fire_held) {
    if ((obj8(g, 0x37u) & 0x40u) == 0u) {
        set_obj8(g, 0x49u, 0u);
    }
}

ROUTINE(ride_armour_start_dash_speed) {
    set_obj16(g, 0x34u, rom16(g, RIDE_ARMOUR_START_DASH_SPEED_DATA + g->y));
    uint16_t value = 0u;
    if ((obj16(g, OBJ_TILE_SET + 1u) & 0x4000u) != 0u) {
        value = rom16(g, RIDE_ARMOUR_START_DASH_SPEED_DATA + g->y);
    } else {
        value = 0u - rom16(g, RIDE_ARMOUR_START_DASH_SPEED_DATA + g->y);
    }
    set_obj16(g, OBJ_X_SPEED, value);
    set_obj8(g, OBJ_TILE_SET, 0u);
    set_obj8(g, 0x4Fu, rom8(g, RIDE_ARMOUR_START_DASH_SPEED_DATA_2 + ((uint8_t)g->y >> 1)));
    play_sound_centred(g, 0x30u);
    g->a = (high_byte(value) << 8) | (uint8_t)g->a;
}

ROUTINE(ride_armour_set_gravity) {
    set_obj8(g, OBJ_Y_ACCEL, rom8(g, RIDE_ARMOUR_SET_GRAVITY_DATA + (obj8(g, 0x4Cu) & 1u)));
    set_a8(g, rom8(g, RIDE_ARMOUR_SET_GRAVITY_DATA + (obj8(g, 0x4Cu) & 1u)));
    g->y = (uint8_t)g->y;
}

ROUTINE(ride_armour_check_water) {
    set_obj8(g, 0x4Cu, obj8(g, 0x4Cu) & 0xFEu);
    g->a = obj16(g, OBJ_Y) - 0x0010u;
    check_in_flood_water(g);
    uint8_t value = (((uint8_t)g->a << 1) | (g->c ? 1u : 0u)) & 1u;
    set_obj8(g, 0x4Cu, obj8(g, 0x4Cu) | value);
    set_a8(g, value);
}

ROUTINE(ride_armour_hurt_by_water) {
    uint8_t value_2 = 0u;
    if (obj8(g, 0x4Bu) == 3u) {
        value_2 = obj8(g, 0x4Bu);
    } else if ((obj8(g, OBJ_PARAM) & 0x80u) != 0u) {
        value_2 = obj8(g, 0x4Bu);
    } else {
        uint8_t value = 0u;
        if ((obj8(g, 0x4Cu) & 4u) != 0u) {
            if (obj8(g, 0x4Eu) == 0u) {
                value_2 = obj8(g, 0x4Eu);
            } else {
                add_obj8(g, 0x4Eu, -1);
                uint8_t value_3 = obj8(g, 0x4Eu) & 0x3Fu;
                if (value_3 != 0u) {
                    value_2 = value_3;
                } else {
                    if ((uint8_t)(obj8(g, OBJ_HEALTH) - 8u) != 0u && (int8_t)(obj8(g, OBJ_HEALTH) - 8u) >= 0) {
                        value = obj8(g, OBJ_HEALTH) - 8u;
                    } else {
                        set_obj8(g, 0x47u, 0x1Eu);
                        set_obj8(g, OBJ_TILE_SET + 1u, 0x1Eu);
                        set_obj8(g, OBJ_PARAM, obj8(g, OBJ_PARAM) | 0x80u);
                        set_ram8(g, WRAM_STAGE_FLAGS, ram8(g, WRAM_STAGE_FLAGS) | 4u);
                        value = 0u;
                    }
                    set_obj8(g, OBJ_HEALTH, value);
                    set_obj8(g, 0x4Cu, obj8(g, 0x4Cu) | 0x20u);
                    set_obj8(g, 0x3Fu, 0u);
                    spawn_ride_armour_hurt_effect(g);
                    value_2 = (uint8_t)g->a;
                }
            }
            set_a8(g, value_2);
            return;
        }
        set_obj8(g, 0x4Cu, obj8(g, 0x4Cu) | 4u);
        set_obj8(g, 0x4Eu, 0xFFu);
        if ((uint8_t)(obj8(g, OBJ_HEALTH) - 8u) != 0u && (int8_t)(obj8(g, OBJ_HEALTH) - 8u) >= 0) {
            value = obj8(g, OBJ_HEALTH) - 8u;
        } else {
            set_obj8(g, 0x47u, 0x1Eu);
            set_obj8(g, OBJ_TILE_SET + 1u, 0x1Eu);
            set_obj8(g, OBJ_PARAM, obj8(g, OBJ_PARAM) | 0x80u);
            set_ram8(g, WRAM_STAGE_FLAGS, ram8(g, WRAM_STAGE_FLAGS) | 4u);
            value = 0u;
        }
        set_obj8(g, OBJ_HEALTH, value);
        set_obj8(g, 0x4Cu, obj8(g, 0x4Cu) | 0x20u);
        set_obj8(g, 0x3Fu, 0u);
        spawn_ride_armour_hurt_effect(g);
        value_2 = (uint8_t)g->a;
    }
    set_a8(g, value_2);
}
