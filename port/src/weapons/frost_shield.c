#include "weapons/common.h"

#define SHOT_SPEED_SIGN 0x3Eu
#define SHOT_LAST_FLAGS 0x37u
#define SHOT_IN_WATER 0x39u
#define SHOT_STEER_TIMER 0x3Au
#define SHOT_IS_DROPPING 0x3Bu
#define SHOT_SPEED_LIMIT 0x3Cu
#define PAD_DOWN 0x04u
#define PAD_UP 0x08u

ROUTINE(update_frost_shield) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0x00u: frost_shield_start(g); break;
    case 0x02u: frost_shield_run(g); break;
    case 0x04u:
    case 0x06u: frost_shield_drop(g); break;
    case 0x08u: frost_shield_hit(g); break;
    case 0x0Au: frost_shield_remove(g); break;
    default: break;
    }
}

ROUTINE(frost_shield_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_GROUP, 0xFFu);
    set_obj8(g, OBJ_TILE_BASE, 0u);
    set_obj8(g, OBJ_INVULNERABLE, 4u);
    set_obj8(g, OBJ_LAYER, 0u);
    set_obj8(g, 0x38u, 0xFFu);
    set_obj8(g, OBJ_ATTR, (ram8(g, WRAM_PLAYER_ATTR) & 0x70u) | 6u);
    place_shot_at_muzzle_long(g);
    set_a8(g, 0xF0u);
    negate_if_mirrored(g);
    set_obj8(g, OBJ_X_ACCEL, (uint8_t)g->a);
    set_obj8(g, 0x39u, 0u);
    set_obj8(g, 0x3Bu, 0u);
    set_obj8(g, OBJ_PROBE_X, 0u);
    set_obj8(g, OBJ_PROBE_Y, 0u);
    set_obj8(g, OBJ_Y_ACCEL, 0u);
    probe_terrain_long(g);
    if ((uint8_t)g->a == 0x0Du || (uint8_t)g->a == 0x0Eu) {
        set_obj8(g, 0x39u, 1u);
    }
    g->a = 0xFFF0u;
    negate_if_mirrored(g);
    set_obj16(g, OBJ_X_SPEED, g->a);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)FROST_SHIELD_START_DATA_2);
    set_obj16(g, OBJ_TILE_SET, (uint16_t)FROST_SHIELD_START_DATA);
    set_obj8(g, OBJ_SPRITE_SET, 0x10u);
    g->a = (high_byte((uint16_t)FROST_SHIELD_START_DATA) << 8) | (uint8_t)(obj8(g, 0x39u) << 1);
    set_anim(g);
    uint8_t index = 0u;
    if (ram8(g, WRAM_SHOT_BUFFERS_USED) != 0u) {
        index = (uint8_t)g->y;
    } else {
        add_ram8(g, WRAM_SHOT_BUFFERS_USED, 1);
        set_obj8(g, 0x38u, 1u);
        g->y = 0x0066u;
        queue_uploads_long(g);
        index = (uint8_t)g->y;
    }
    draw_on_screen(g);
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        set_obj8(g, OBJ_STATE, 0x0Au);
    }
    set_obj8(g, 0x37u, obj8(g, OBJ_FRAME_FLAGS));
    g->y = index;
}

ROUTINE(frost_shield_run) {
    uint8_t index = 0u;
    if ((obj8(g, 0x38u) & 0x80u) != 0u) {
        index = (uint8_t)g->y;
    } else {
        g->y = (uint8_t)((obj8(g, 0x38u) << 1) + 0x62u);
        queue_uploads_long(g);
        add_obj8(g, 0x38u, -1);
        if ((obj8(g, 0x38u) & 0x80u) == 0u) {
            index = (uint8_t)g->y;
        } else {
            set_obj8(g, OBJ_INVULNERABLE, 0u);
            index = (uint8_t)g->y;
        }
    }
    if (obj8(g, OBJ_INVULNERABLE) != 0u) {
        add_obj8(g, OBJ_INVULNERABLE, -1);
    }
    g->y = index;
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: frost_shield_grow(g); break;
    case 2u: frost_shield_fly(g); break;
    case 4u: frost_shield_fall(g); break;
    case 6u: frost_shield_land(g); break;
    case 8u: frost_shield_grow_spikes(g); break;
    case 0x0Au: frost_shield_spikes(g); break;
    case 0x0Cu: frost_shield_stuck_in_wall(g); break;
    default: break;
    }
}

ROUTINE(frost_shield_grow) {
    probe_terrain_long(g);
    uint8_t index = 0u;
    if ((uint8_t)g->a < 0x33u) {
        move_object_x(g);
        collide_terrain(g);
        if ((obj8(g, OBJ_TERRAIN_TOUCH) & 3u) == 0u) {
            step_anim(g);
            uint16_t second = g->y;
            frost_shield_play_grow_sound(g);
            if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u) {
                add_obj8(g, OBJ_SUB_STATE, 1);
                add_obj8(g, OBJ_SUB_STATE, 1);
                set_obj8(g, 0x3Au, 0u);
                uint8_t value = obj8(g, 0x39u);
                set_a8(g, rom8(g, FROST_SHIELD_GROW_DATA_2 + value));
                negate_if_mirrored(g);
                set_obj8(g, OBJ_X_ACCEL, (uint8_t)g->a);
                start_anim(g, rom8(g, FROST_SHIELD_GROW_DATA_3 + value));
                uint16_t second_3 = g->y;
                set_obj16(g, 0x3Eu, obj8(g, 0x39u) << 1);
                g->a = rom16(g, FROST_SHIELD_GROW_DATA_4 + obj16(g, 0x3Eu));
                negate_if_mirrored(g);
                set_obj16(g, 0x3Cu, g->a);
                set_obj16(g, OBJ_HITBOX, (((obj16(g, 0x3Eu) << 2) + obj16(g, 0x3Eu)) + (uint16_t)FROST_SHIELD_GROW_DATA) + (((uint32_t)(uint16_t)(obj16(g, 0x3Eu) << 2) + obj16(g, 0x3Eu) > 0xFFFFu) ? 1u : 0u));
                index = second_3;
            } else {
                index = second;
            }
            draw_on_screen(g);
            if (obj8(g, OBJ_VISIBLE) == 0u) {
                set_obj8(g, OBJ_STATE, 0x0Au);
            }
            set_obj8(g, 0x37u, obj8(g, OBJ_FRAME_FLAGS));
            g->y = index;
            return;
        }
    }
    set_obj8(g, OBJ_SUB_STATE, 0x0Cu);
    set_obj8(g, 0x3Au, 0x78u);
    start_anim(g, obj8(g, 0x39u) + 0x12u);
    uint16_t second_2 = g->y;
    g->a = 0xFE00u;
    negate_if_mirrored(g);
    set_obj16(g, OBJ_X_SPEED, g->a);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    index = second_2;
    draw_on_screen(g);
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        set_obj8(g, OBJ_STATE, 0x0Au);
    }
    set_obj8(g, 0x37u, obj8(g, OBJ_FRAME_FLAGS));
    g->y = index;
}

static void show_shield(Game *g) {
    draw_on_screen(g);
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        set_obj8(g, OBJ_STATE, 0x0Au);
    }
    set_obj8(g, SHOT_LAST_FLAGS, obj8(g, OBJ_FRAME_FLAGS));
}

static void steer_shield(Game *g) {
    int8_t climb = 0;
    add_obj8(g, SHOT_STEER_TIMER, 1);
    if (obj8(g, SHOT_STEER_TIMER) != 8u) {
        set_obj8(g, OBJ_Y_SPEED + 1u, 0u);
        return;
    }
    set_obj8(g, SHOT_STEER_TIMER, 0u);
    uint8_t buttons = ram8(g, WRAM_PLAYER_PAD_HELD + 1u);
    if ((buttons & PAD_UP) != 0u) {
        climb = 1;
    } else if ((buttons & PAD_DOWN) != 0u) {
        climb = -1;
    }
    set_obj8(g, OBJ_Y_SPEED + 1u, climb == 0 ? 0u : (uint8_t)(obj8(g, OBJ_Y_SPEED + 1u) + climb));
}

static void limit_shield_speed(Game *g) {
    uint16_t limit = obj16(g, SHOT_SPEED_LIMIT);
    bool limit_is_higher = ((uint16_t)(limit - obj16(g, OBJ_X_SPEED)) & 0x8000u) == 0u;
    if (limit_is_higher != faces_right(g)) {
        set_obj16(g, OBJ_X_SPEED, limit);
    }
}

static bool drop_off_wall(Game *g) {
    uint8_t in_water = obj8(g, SHOT_IN_WATER);
    set_obj8(g, OBJ_X_ACCEL, 0u);
    set_obj8(g, OBJ_Y_ACCEL, rom8(g, FROST_SHIELD_DROP_DATA + in_water));
    if (obj8(g, SHOT_IS_DROPPING) != 0u) {
        set_obj8(g, OBJ_STATE, 0x0Au);
        return false;
    }
    frost_shield_shatter(g);
    set_obj8(g, SHOT_IS_DROPPING, 2u);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 4u);
    start_anim(g, 5u);
    uint16_t bounce = 0u - obj16(g, OBJ_X_SPEED);
    set_obj16(g, SHOT_SPEED_SIGN, bounce & 0xC000u);
    set_obj16(g, OBJ_X_SPEED, (bounce >> 2) | (bounce & 0xC000u));
    set_obj16(g, OBJ_Y_SPEED, rom16(g, FROST_SHIELD_DROP_DATA_2 + in_water * 2u));
    set_obj16(g, SHOT_SPEED_LIMIT, rom16(g, FROST_SHIELD_DROP_DATA_3 + in_water * 2u));
    set_hitbox(g, FROST_SHIELD_START_DATA_2);
    return true;
}

ROUTINE(frost_shield_fly) {
    if (obj8(g, SHOT_IN_WATER) != 0u && (ram8(g, WRAM_FRAME_COUNTER) & 7u) == 0u) {
        frost_shield_spawn_bubble(g);
    }
    steer_shield(g);
    step_anim(g);
    move_brake_both_signed(g);
    limit_shield_speed(g);
    collide_terrain(g);
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 3u) != 0u && !drop_off_wall(g)) {
        return;
    }
    show_shield(g);
}

ROUTINE(frost_shield_drop) {
    set_obj8(g, OBJ_INVULNERABLE, 8u);
    set_obj8(g, OBJ_X_ACCEL, 0u);
    set_obj8(g, OBJ_Y_ACCEL, rom8(g, FROST_SHIELD_DROP_DATA + obj8(g, 0x39u)));
    if (obj8(g, 0x3Bu) != 0u) {
        set_obj8(g, OBJ_STATE, 0x0Au);
        return;
    }
    frost_shield_shatter(g);
    set_obj8(g, 0x3Bu, 2u);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 4u);
    start_anim(g, 5u);
    uint16_t second = g->y;
    set_obj16(g, OBJ_X_SPEED, 0u - obj16(g, OBJ_X_SPEED));
    set_obj16(g, 0x3Eu, obj16(g, OBJ_X_SPEED) & 0xC000u);
    set_obj16(g, OBJ_X_SPEED, (obj16(g, OBJ_X_SPEED) >> 2) | obj16(g, 0x3Eu));
    set_obj16(g, OBJ_Y_SPEED, rom16(g, FROST_SHIELD_DROP_DATA_2 + (uint16_t)(obj8(g, 0x39u) << 1)));
    set_obj16(g, 0x3Cu, rom16(g, FROST_SHIELD_DROP_DATA_3 + (uint16_t)(obj8(g, 0x39u) << 1)));
    set_obj16(g, OBJ_HITBOX, (uint16_t)FROST_SHIELD_START_DATA_2);
    draw_on_screen(g);
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        set_obj8(g, OBJ_STATE, 0x0Au);
    }
    set_obj8(g, 0x37u, obj8(g, OBJ_FRAME_FLAGS));
    g->y = (uint8_t)second;
}

ROUTINE(frost_shield_hit) {
    spawn_hit_spark(g);
    set_obj8(g, OBJ_INVULNERABLE, 8u);
    set_obj8(g, OBJ_STATE, 0x0Au);
}

ROUTINE(frost_shield_fall) {
    move_brake_both(g);
    if (((uint16_t)(obj16(g, 0x3Cu) - obj16(g, OBJ_Y_SPEED)) & 0x8000u) == 0u) {
        set_obj16(g, OBJ_Y_SPEED, obj16(g, 0x3Cu));
    }
    collide_terrain(g);
    uint16_t second = g->y;
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 4u) != 0u) {
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_obj8(g, OBJ_SUB_STATE, 1);
    }
    draw_on_screen(g);
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        set_obj8(g, OBJ_STATE, 0x0Au);
    }
    set_obj8(g, 0x37u, obj8(g, OBJ_FRAME_FLAGS));
    g->y = (uint8_t)second;
}

ROUTINE(frost_shield_land) {
    collide_terrain(g);
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 4u) == 0u) {
        set_obj8(g, OBJ_STATE, 0x0Au);
        frost_shield_shatter(g);
        return;
    }
    step_anim(g);
    uint16_t second = g->y;
    frost_shield_play_grow_sound(g);
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        index = second;
    } else {
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_obj8(g, OBJ_SUB_STATE, 1);
        set_obj8(g, 0x3Eu, obj8(g, 0x39u) << 1);
        start_anim(g, obj8(g, 0x3Eu) + 6u);
        index = (uint8_t)g->y;
    }
    draw_on_screen(g);
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        set_obj8(g, OBJ_STATE, 0x0Au);
    }
    set_obj8(g, 0x37u, obj8(g, OBJ_FRAME_FLAGS));
    g->y = index;
}

ROUTINE(frost_shield_grow_spikes) {
    collide_terrain(g);
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 4u) == 0u) {
        set_obj8(g, OBJ_STATE, 0x0Au);
        frost_shield_shatter(g);
        return;
    }
    step_anim(g);
    uint16_t second = g->y;
    frost_shield_play_grow_sound(g);
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u) {
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_obj8(g, OBJ_SUB_STATE, 1);
        set_obj8(g, 0x3Au, 0xF0u);
        set_ram16(g, 2u, (obj8(g, 0x39u) & 0x0Fu) << 1);
        set_obj16(g, OBJ_HITBOX, ((((obj8(g, 0x39u) & 0x0Fu) << 3) + ram16(g, 2u)) + (uint16_t)FROST_SHIELD_GROW_SPIKES_DATA) + (((uint32_t)(uint16_t)((obj8(g, 0x39u) & 0x0Fu) << 3) + ram16(g, 2u) > 0xFFFFu) ? 1u : 0u));
    }
    draw_on_screen(g);
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        set_obj8(g, OBJ_STATE, 0x0Au);
    }
    set_obj8(g, 0x37u, obj8(g, OBJ_FRAME_FLAGS));
    g->y = (uint8_t)second;
}

ROUTINE(frost_shield_spikes) {
    uint8_t index = 0u;
    if (obj8(g, 0x3Au) == 0u) {
        index = (uint8_t)g->y;
    } else {
        add_obj8(g, 0x3Au, -1);
        collide_terrain(g);
        uint16_t second = g->y;
        if ((obj8(g, OBJ_TERRAIN_TOUCH) & 4u) != 0u) {
            draw_on_screen(g);
            if (obj8(g, OBJ_VISIBLE) == 0u) {
                set_obj8(g, OBJ_STATE, 0x0Au);
            }
            set_obj8(g, 0x37u, obj8(g, OBJ_FRAME_FLAGS));
            g->y = (uint8_t)second;
            return;
        }
        index = (uint8_t)g->y;
    }
    set_obj8(g, OBJ_STATE, 0x0Au);
    frost_shield_shatter(g);
    g->y = index;
}

ROUTINE(frost_shield_stuck_in_wall) {
    add_obj8(g, 0x3Au, -1);
    if (obj8(g, 0x3Au) == 0u) {
        set_obj8(g, OBJ_STATE, 0x0Au);
        return;
    }
    set_obj16(g, OBJ_X_SPEED, 0u - obj16(g, OBJ_X_SPEED));
    move_object_x(g);
    step_anim(g);
    uint16_t second = g->y;
    draw_on_screen(g);
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        set_obj8(g, OBJ_STATE, 0x0Au);
    }
    set_obj8(g, 0x37u, obj8(g, OBJ_FRAME_FLAGS));
    g->y = (uint8_t)second;
}

ROUTINE(frost_shield_remove) {
    add_ram8(g, WRAM_PLAYER_SHOT_COUNT, -1);
    remove_enemy(g);
}

ROUTINE(frost_shield_shatter) {
    set_ram8(g, 0u, obj8(g, OBJ_LAYER));
    set_ram8(g, 1u, 0x2Bu);
    set_a8(g, 4u);
    spawn_shot_debris(g);
    spawn_shot_debris(g);
    spawn_shot_debris(g);
    spawn_shot_debris(g);
    play_sound_centred(g, rom8(g, FROST_SHIELD_SHATTER_DATA));
}

ROUTINE(frost_shield_spawn_bubble) {
    uint16_t second = g->y;
    find_effect_slot(g);
    uint16_t slot = g->x;
    uint16_t index = 0u;
    if (!g->z) {
        index = second;
    } else {
        set_near8(g, slot, near8(g, slot) + 1u);
        set_near8(g, slot + OBJ_TYPE, 0x0Cu);
        set_near8(g, slot + OBJ_PARAM, 0x42u);
        set_near8(g, slot + OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xF1u);
        set_a8(g, 0x10u);
        negate_if_mirrored(g);
        set_near8(g, slot + OBJ_X_ACCEL, (uint8_t)g->a);
        set_near8(g, slot + OBJ_Y_ACCEL, 0xF0u);
        g->a = 0x000Cu;
        negate_if_mirrored(g);
        set_near16(g, slot + OBJ_X, g->a + obj16(g, OBJ_X));
        set_near16(g, slot + OBJ_Y, obj16(g, OBJ_Y));
        random(g);
        uint16_t value = 0u;
        if ((obj16(g, OBJ_GROUP) & 0x4000u) == 0u) {
            value = ((uint8_t)g->a & 3u) + 7u;
        } else {
            value = ((uint8_t)g->a & 3u) + 0x0017u;
        }
        set_near16(g, slot + OBJ_X_SPEED, rom16(g, DIRECTION_X_SPEEDS + (uint16_t)(value << 2)) << 1);
        set_near16(g, slot + OBJ_Y_SPEED, rom16(g, SLOW_DIRECTION_Y_SPEEDS + (uint16_t)(value << 2)));
        index = slot;
    }
    g->y = index;
}

ROUTINE(frost_shield_play_grow_sound) {
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x7Fu) != 0u && obj8(g, OBJ_FRAME_FLAGS) != obj8(g, 0x37u) && (rom8(g, FROST_SHIELD_PLAY_GROW_SOUND_DATA + (uint8_t)((obj8(g, OBJ_FRAME_FLAGS) & 0x7Fu) - 1u)) & 0x80u) == 0u) {
        play_sound_centred(g, rom8(g, FROST_SHIELD_PLAY_GROW_SOUND_DATA + (uint8_t)((obj8(g, OBJ_FRAME_FLAGS) & 0x7Fu) - 1u)));
    }
}
