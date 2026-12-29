#include "weapons/common.h"

ROUTINE(update_charged_frost_shield) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0x00u: charged_frost_shield_start(g); break;
    case 0x02u: charged_frost_shield_run(g); break;
    case 0x04u:
    case 0x08u: charged_frost_shield_hit(g); break;
    case 0x06u: charged_frost_shield_pierce(g); break;
    case 0x0Au: charged_frost_shield_remove(g); break;
    default: break;
    }
}

ROUTINE(charged_frost_shield_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_GROUP, 0xFFu);
    set_obj8(g, OBJ_TILE_BASE, 0u);
    add_obj8(g, OBJ_INVULNERABLE, 1);
    set_obj8(g, OBJ_LAYER, 0u);
    add_ram8(g, WRAM_PLAYER_BIG_SHOT_COUNT, 1);
    add_ram8(g, WRAM_SHOTS_AFTER_ENEMIES, 1);
    set_obj8(g, OBJ_ATTR, (ram8(g, WRAM_PLAYER_ATTR) & 0x70u) | 6u);
    place_shot_at_muzzle_long(g);
    set_obj8(g, 0x39u, 0u);
    set_obj8(g, OBJ_SPRITE_SET, 0x10u);
    set_obj8(g, OBJ_TILE_SET, 0x85u);
    set_obj8(g, OBJ_TILE_SET + 1u, 0xE4u);
    if ((obj8(g, OBJ_PARAM) & 0x80u) == 0u) {
        set_ram8(g, WRAM_SHOT_BUFFERS_USED, 0u);
        set_obj8(g, 0x3Au, 0x68u);
        set_obj8(g, 0x3Bu, 1u);
        start_anim(g, 0x0Au);
        load_frame_tiles(g);
        draw_on_screen(g);
        return;
    }
    g->a = 0xFF00u;
    negate_if_mirrored(g);
    set_obj16(g, OBJ_X_SPEED, g->a);
    set_obj16(g, OBJ_Y_SPEED, 0x0300u);
    set_obj16(g, OBJ_Y_ACCEL, 0x0020u);
    set_obj8(g, 0x3Au, 0xB4u);
    add_ram8(g, WRAM_PLAYER_SHOT_COUNT, 1);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    set_obj8(g, OBJ_SUB_STATE, 0x0Cu);
    set_obj8(g, OBJ_HITBOX, 0xD8u);
    set_obj8(g, OBJ_HITBOX + 1u, 0xBAu);
    g->a = 0x000Fu;
    set_anim(g);
    draw_on_screen(g);
}

ROUTINE(charged_frost_shield_run) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: charged_frost_shield_form(g); break;
    case 2u:
    case 6u: charged_frost_shield_grow(g); break;
    case 4u: charged_frost_shield_hold(g); break;
    case 8u: ice_raft_float_up(g); break;
    case 0x0Au: ice_raft_bob(g); break;
    case 0x0Cu: dropped_frost_shield_slide(g); break;
    default: break;
    }
}

ROUTINE(charged_frost_shield_form) {
    face_and_place_shot_at_muzzle(g);
    if (g->c) {
        set_obj8(g, OBJ_STATE, 0x0Au);
        set_obj8(g, OBJ_SUB_STATE, 0u);
        return;
    }
    add_ram8(g, WRAM_PLAYER_SHOOT_POSE_TIMER, 1);
    step_anim(g);
    load_frame_tiles(g);
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        index = (uint8_t)g->y;
    } else if (obj8(g, OBJ_ANIM_TIMER) != 1u) {
        index = (uint8_t)g->y;
    } else {
        g->a = obj16(g, OBJ_Y);
        check_in_flood_water(g);
        if (!g->c) {
            set_obj8(g, OBJ_SUB_STATE, 2u);
            set_obj8(g, OBJ_HITBOX, 0xCAu);
            set_obj8(g, OBJ_HITBOX + 1u, 0xBAu);
            start_anim(g, 0x0Cu);
            load_frame_tiles(g);
            draw_on_screen(g);
            return;
        }
        set_obj8(g, OBJ_X_SPEED, 0u);
        set_obj8(g, OBJ_X_SPEED + 1u, 0u);
        set_obj8(g, OBJ_Y_SPEED, 0u);
        set_obj8(g, OBJ_Y_SPEED + 1u, 0u);
        set_obj8(g, OBJ_Y_ACCEL, 0xF0u);
        set_obj8(g, OBJ_X_ACCEL, 0u);
        add_obj8(g, 0x39u, 1);
        set_obj8(g, OBJ_SUB_STATE, 6u);
        set_obj8(g, OBJ_HITBOX, 0xCEu);
        set_obj8(g, OBJ_HITBOX + 1u, 0xBAu);
        start_anim(g, 0x0Du);
        load_frame_tiles(g);
        index = (uint8_t)g->y;
    }
    g->y = index;
    draw_on_screen(g);
}

ROUTINE(charged_frost_shield_grow) {
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u) {
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_obj8(g, OBJ_SUB_STATE, 1);
        index = (uint8_t)g->y;
    } else {
        step_anim(g);
        load_frame_tiles(g);
        index = (uint8_t)g->y;
    }
    add_ram8(g, WRAM_PLAYER_SHOOT_POSE_TIMER, 1);
    face_and_place_shot_at_muzzle(g);
    if (!g->c) {
        g->y = index;
        draw_on_screen(g);
        return;
    }
    charged_frost_shield_shatter(g);
    set_obj8(g, OBJ_STATE, 0x0Au);
    set_obj8(g, OBJ_SUB_STATE, 0u);
}

ROUTINE(charged_frost_shield_hold) {
    add_obj16(g, 0x3Au, -1);
    if (obj16(g, 0x3Au) == 0u) {
        set_obj8(g, 0x3Au, 0xB4u);
        set_obj8(g, OBJ_INVULNERABLE, 0xB4u);
        set_obj8(g, OBJ_STATE, 0x0Au);
        set_obj8(g, OBJ_SUB_STATE, 0u);
        set_ram8(g, WRAM_PLAYER_SHOOT_POSE_TIMER, 0u);
        charged_frost_shield_shatter(g);
        charged_frost_shield_spawn_dropped(g);
        return;
    }
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    absorb_enemy_shot(g);
    add_ram8(g, WRAM_PLAYER_SHOOT_POSE_TIMER, 1);
    face_and_place_shot_at_muzzle(g);
    if (!g->c) {
        draw_on_screen(g);
        return;
    }
    charged_frost_shield_shatter(g);
    set_obj8(g, OBJ_STATE, 0x0Au);
    set_obj8(g, OBJ_SUB_STATE, 0u);
}

ROUTINE(ice_raft_float_up) {
    uint16_t second = g->y;
    set_obj8(g, OBJ_CONTACT, 0x80u);
    ice_raft_check_water_top(g);
    if (!g->z) {
        charged_frost_shield_shatter(g);
        set_obj8(g, OBJ_STATE, 0x0Au);
        set_obj8(g, OBJ_SUB_STATE, 0u);
        return;
    }
    uint16_t index = 0u;
    if (g->c) {
        if (((uint16_t)(0x0100u - obj16(g, OBJ_Y_SPEED)) & 0x8000u) != 0u) {
            set_obj16(g, OBJ_Y_SPEED, 0x0100u);
        }
        move_brake_both_signed(g);
        push_player_out(g);
        touch_player(g);
        index = g->y;
    } else {
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_obj8(g, OBJ_SUB_STATE, 1);
        set_obj8(g, 0x3Au, 0xF0u);
        index = second;
    }
    draw_on_screen(g);
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        set_obj8(g, OBJ_STATE, 0x0Au);
        set_obj8(g, OBJ_SUB_STATE, 0u);
    }
    set_obj8(g, 0x37u, obj8(g, OBJ_FRAME_FLAGS));
    g->y = (uint8_t)index;
}

ROUTINE(ice_raft_bob) {
    add_obj8(g, 0x3Au, -1);
    if (obj8(g, 0x3Au) == 0u) {
        charged_frost_shield_shatter(g);
        set_obj8(g, OBJ_STATE, 0x0Au);
        set_obj8(g, OBJ_SUB_STATE, 0u);
        return;
    }
    set_obj8(g, OBJ_CONTACT, 0x80u);
    set_obj16(g, OBJ_Y_SPEED, rom16(g, ICE_RAFT_BOB_DATA + (uint16_t)(((ram16(g, WRAM_FRAME_COUNTER) >> 5) & 3u) << 1)));
    move_object_y(g);
    uint16_t value = 0u;
    if ((obj16(g, OBJ_Y_SPEED) & 0x8000u) == 0u) {
        value = obj16(g, OBJ_Y_SPEED);
    } else {
        carry_player(g);
        value = g->a;
    }
    set_a8(g, value);
    push_player_out(g);
    touch_player(g);
    uint16_t second = g->y;
    draw_on_screen(g);
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        set_obj8(g, OBJ_STATE, 0x0Au);
        set_obj8(g, OBJ_SUB_STATE, 0u);
    }
    set_obj8(g, 0x37u, obj8(g, OBJ_FRAME_FLAGS));
    g->y = (uint8_t)second;
}

ROUTINE(dropped_frost_shield_slide) {
    if (((uint16_t)(0xF800u - obj16(g, OBJ_Y_SPEED)) & 0x8000u) == 0u) {
        set_obj16(g, OBJ_Y_SPEED, 0xF800u);
    }
    add_obj8(g, 0x3Au, -1);
    if (obj8(g, 0x3Au) != 0u) {
        move_brake_both(g);
        collide_terrain(g);
        uint16_t second = g->y;
        if ((obj8(g, OBJ_TERRAIN_TOUCH) & 3u) == 0u) {
            if ((obj8(g, OBJ_TERRAIN_TOUCH) & 4u) != 0u) {
                set_obj8(g, OBJ_Y_SPEED, 0u);
                set_obj8(g, OBJ_Y_SPEED + 1u, 0u);
                if ((ram8(g, WRAM_FRAME_COUNTER) & 7u) == 0u) {
                    set_a8(g, 0u);
                    dropped_frost_shield_spawn_dust(g);
                    g->a = 0xFD00u;
                    negate_if_mirrored(g);
                    set_obj16(g, OBJ_X_SPEED, g->a);
                }
            }
            draw_on_screen(g);
            if (obj8(g, OBJ_VISIBLE) == 0u) {
                set_obj8(g, OBJ_STATE, 0x0Au);
                set_obj8(g, OBJ_SUB_STATE, 0u);
            }
            set_obj8(g, 0x37u, obj8(g, OBJ_FRAME_FLAGS));
            g->y = (uint8_t)second;
            return;
        }
    }
    set_obj8(g, OBJ_STATE, 0x0Au);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_INVULNERABLE, 0x0Au);
    charged_frost_shield_shatter(g);
}

ROUTINE(charged_frost_shield_pierce) {
    set_obj8(g, OBJ_INVULNERABLE, 1u);
    if (obj8(g, OBJ_TYPE) == 0x21u) {
        charged_frost_shield_shatter(g);
        set_obj8(g, OBJ_STATE, 0x0Au);
        set_obj8(g, OBJ_SUB_STATE, 0u);
        return;
    }
    set_obj8(g, OBJ_SUB_STATE, rom8(g, CHARGED_FROST_SHIELD_PIERCE_DATA + obj8(g, 0x39u)));
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    g->y = obj8(g, 0x39u);
    charged_frost_shield_run(g);
}

ROUTINE(charged_frost_shield_hit) {
    spawn_hit_spark(g);
    set_obj8(g, OBJ_INVULNERABLE, 8u);
    set_obj8(g, OBJ_STATE, 0x0Au);
    set_obj8(g, OBJ_SUB_STATE, 0u);
}

ROUTINE(charged_frost_shield_remove) {
    if (obj8(g, OBJ_SUB_STATE) == 0u) {
        if (ram8(g, WRAM_PLAYER_SHOT_TRAIL_COUNT) == 0u) {
            add_obj8(g, OBJ_SUB_STATE, 1);
        }
        return;
    }
    add_ram8(g, WRAM_PLAYER_SHOT_COUNT, -1);
    add_ram8(g, WRAM_PLAYER_BIG_SHOT_COUNT, -1);
    add_ram8(g, WRAM_SHOTS_AFTER_ENEMIES, -1);
    remove_enemy(g);
}

ROUTINE(charged_frost_shield_spawn_dropped) {
    find_shot_slot(g);
    if (g->z) {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x21u);
        set_near8(g, g->x + OBJ_PARAM, 0x80u);
        set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X));
        set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y));
    }
}

ROUTINE(dropped_frost_shield_spawn_dust) {
    set_ram8(g, 0u, (uint8_t)g->a);
    find_effect_slot(g);
    if (g->z) {
        set_near8(g, g->x, 0x88u);
        set_near8(g, g->x + OBJ_TYPE, 0x10u);
        set_near8(g, g->x + OBJ_PARAM, ram8(g, 0u));
        set_near8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR));
        set_near8(g, g->x + OBJ_SUB_STATE, 0x12u);
        set_near8(g, g->x + OBJ_TILE_BASE, 0u);
        set_near16(g, g->x + OBJ_SPAWN_FLAG, g->dp);
        set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X));
        set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y));
    }
}

ROUTINE(charged_frost_shield_shatter) {
    set_ram8(g, 0u, obj8(g, OBJ_LAYER));
    set_ram8(g, 1u, 0x2Bu);
    uint8_t value = obj8(g, 0x39u);
    set_a8(g, rom8(g, CHARGED_FROST_SHIELD_SHATTER_DATA + value));
    spawn_shot_debris(g);
    spawn_shot_debris(g);
    spawn_shot_debris(g);
    spawn_shot_debris(g);
    play_sound_centred(g, 0x2Cu);
    g->y = value;
}

ROUTINE(charged_frost_shield_spawn_bubble_unused) {
    find_effect_slot(g);
    uint16_t slot = g->x;
    if (g->z) {
        set_near8(g, slot, near8(g, slot) + 1u);
        set_near8(g, slot + OBJ_TYPE, 0x0Cu);
        set_near8(g, slot + OBJ_PARAM, 0x42u);
        set_near8(g, slot + OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xF1u);
        set_near8(g, slot + OBJ_TILE_BASE, 0u);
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
    }
}

ROUTINE(ice_raft_check_water_top) {
    bool carry = g->c;
    g->a = obj16(g, OBJ_Y);
    check_in_flood_water(g);
    if (!g->c) {
        g->c = carry;
        g->z = false;
        return;
    }
    g->a = obj16(g, OBJ_Y) - 0x0010u;
    check_in_flood_water(g);
    if (g->c) {
        g->c = true;
        g->z = true;
        return;
    }
    g->c = false;
    g->z = true;
}
