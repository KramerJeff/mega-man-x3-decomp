#include "helpers.h"

ROUTINE(update_charged_acid_burst) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: charged_acid_burst_start(g); break;
    case 2u: charged_acid_burst_run(g); break;
    case 4u:
    case 6u:
    case 8u: charged_acid_burst_hit(g); break;
    case 0x0Au: charged_acid_burst_remove(g); break;
    default: break;
    }
}

ROUTINE(charged_acid_burst_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_TILE_BASE, 0u);
    set_obj8(g, OBJ_GROUP, 0xFFu);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    add_ram8(g, WRAM_PLAYER_BIG_SHOT_COUNT, 1);
    set_obj8(g, OBJ_LAYER, 0u);
    set_obj8(g, OBJ_SPRITE_SET, 5u);
    set_obj8(g, OBJ_TILE_SET, 0x72u);
    set_obj8(g, OBJ_TILE_SET + 1u, 0xDEu);
    claim_shot_buffer(g);
    set_obj8(g, 0x3Cu, (uint8_t)g->a);
    uint8_t index = 0u;
    if ((obj8(g, OBJ_PARAM) & 0x7Fu) == 0u) {
        set_obj8(g, 0x37u, 0u);
        set_obj8(g, 0x3Eu, 0u);
        place_shot_at_x_muzzle(g);
        set_obj8(g, 0x3Au, 0u);
        set_obj8(g, 0x3Bu, 0u);
        set_obj8(g, OBJ_ATTR, (ram8(g, WRAM_PLAYER_ATTR) & 0x70u) | 6u);
        set_obj8(g, 0x39u, 5u);
        g->a = obj16(g, OBJ_Y);
        check_in_flood_water(g);
        if (g->c) {
            set_obj8(g, OBJ_SUB_STATE, 6u);
            add_obj8(g, OBJ_INVULNERABLE, 1);
            set_obj8(g, 0x38u, 0x14u);
            set_obj8(g, 0x39u, 0x3Cu);
            charged_acid_burst_run(g);
            return;
        }
        start_anim(g, 0x0Cu);
        load_frame_tiles(g);
        uint16_t second = g->y;
        set_obj8(g, OBJ_X_ACCEL, 0u);
        set_obj8(g, OBJ_Y_ACCEL, 0x38u);
        set_obj16(g, OBJ_HITBOX, (uint16_t)CHARGED_ACID_BURST_START_DATA);
        uint8_t index_2 = 0u;
        if ((obj8(g, OBJ_PARAM) & 0x80u) != 0u) {
            g->a = 0xFE00u;
            negate_if_mirrored(g);
            set_obj16(g, OBJ_X_SPEED, g->a);
            set_obj16(g, OBJ_Y_SPEED, 0x0300u);
            add_ram8(g, WRAM_PLAYER_SHOT_COUNT, 1);
            index_2 = second;
        } else {
            g->a = 0xFF40u;
            negate_if_mirrored(g);
            set_obj16(g, OBJ_X_SPEED, g->a);
            set_obj16(g, OBJ_Y_SPEED, 0x0500u);
            g->y = 0x0080u;
            charged_acid_burst_spawn_part(g);
            index_2 = 0x80u;
        }
        index = index_2;
    } else {
        add_ram8(g, WRAM_PLAYER_SHOT_COUNT, 1);
        set_obj8(g, OBJ_SUB_STATE, 4u);
        add_obj8(g, 0x37u, 1);
        start_anim(g, obj8(g, OBJ_PARAM) & 0x7Fu);
        add_obj8(g, 0x3Eu, 1);
        set_obj16(g, OBJ_HITBOX, (uint16_t)CHARGED_ACID_BURST_START_DATA_2);
        index = (uint8_t)g->y;
    }
    draw_on_screen(g);
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        set_obj8(g, OBJ_STATE, 0x0Au);
    }
    g->y = index;
}

ROUTINE(charged_acid_burst_run) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: charged_acid_burst_leave_gun(g); break;
    case 2u: charged_acid_burst_bounce(g); break;
    case 4u: acid_burst_splash(g); break;
    case 6u: acid_burst_bubble_out(g); break;
    default: break;
    }
}

ROUTINE(charged_acid_burst_leave_gun) {
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        charged_acid_burst_bounce(g);
        return;
    }
    add_obj8(g, OBJ_SUB_STATE, 1);
    add_obj8(g, OBJ_SUB_STATE, 1);
    start_anim(g, 0u);
    charged_acid_burst_bounce(g);
}

ROUTINE(charged_acid_burst_bounce) {
    step_anim(g);
    load_frame_tiles(g);
    uint16_t second = g->y;
    move_brake_both(g);
    if (((uint8_t)(0xFBu - obj8(g, OBJ_Y_SPEED + 1u)) & 0x80u) == 0u) {
        set_obj8(g, OBJ_Y_SPEED + 1u, 0xFBu);
    }
    uint8_t index = 0u;
    uint8_t index_2 = 0u;
    uint8_t index_3 = 0u;
    uint8_t index_4 = 0u;
    uint8_t index_5 = 0u;
    uint8_t index_6 = 0u;
    if ((ram8(g, WRAM_FRAME_COUNTER) & (obj8(g, OBJ_PARAM) & 1u)) != 0u) {
        index_2 = second;
    } else {
        probe_terrain_long(g);
        if ((uint8_t)g->a == 0x0Eu) {
            acid_burst_snap_to_floor(g);
            set_obj8(g, OBJ_STATE, 0x0Au);
            set_obj16(g, OBJ_Y_SPEED, 0x0500u);
            index_3 = 2u;
            index_4 = 7u;
            g->a = 0xFF00u;
            negate_if_mirrored(g);
            set_obj16(g, OBJ_X_SPEED, g->a);
            index_5 = index_3;
            index_6 = index_4;
            set_obj8(g, 0x3Au, index_5);
            set_obj8(g, 0x3Bu, 0u);
            g->y = index_6;
            charged_acid_burst_spawn_part(g);
            play_sound_centred(g, 0x42u);
            index = index_6;
            draw_on_screen(g);
            if (obj8(g, OBJ_VISIBLE) == 0u) {
                set_obj8(g, OBJ_STATE, 0x0Au);
            }
            g->y = index;
            return;
        }
        index_2 = (uint8_t)g->y;
    }
    g->y = index_2;
    collide_terrain(g);
    if (obj8(g, OBJ_TERRAIN_TOUCH) != 0u) {
        add_obj8(g, 0x39u, -1);
        if (obj8(g, 0x39u) == 0u) {
            set_obj8(g, OBJ_STATE, 0x0Au);
        }
        if ((obj8(g, OBJ_TERRAIN_TOUCH) & 1u) == 0u && ((obj8(g, OBJ_TERRAIN_TOUCH) >> 1) & 1u) == 0u) {
            if (((obj8(g, OBJ_TERRAIN_TOUCH) >> 2) & 1u) != 0u) {
                set_obj16(g, OBJ_Y_SPEED, 0x0500u);
                index_3 = 2u;
                index_4 = 7u;
            } else {
                set_obj16(g, OBJ_Y_SPEED, 0xFB00u);
                index_3 = 1u;
                index_4 = 0x0Au;
            }
            g->a = 0xFF00u;
            negate_if_mirrored(g);
            set_obj16(g, OBJ_X_SPEED, g->a);
            index_5 = index_3;
            index_6 = index_4;
        } else {
            set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) ^ 0x40u);
            set_obj16(g, OBJ_X_SPEED, 0u - obj16(g, OBJ_X_SPEED));
            index_5 = 0u;
            index_6 = 0x0Bu;
        }
        set_obj8(g, 0x3Au, index_5);
        set_obj8(g, 0x3Bu, 0u);
        g->y = index_6;
        charged_acid_burst_spawn_part(g);
        play_sound_centred(g, 0x42u);
        index = index_6;
    } else {
        index = (uint8_t)g->y;
    }
    draw_on_screen(g);
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        set_obj8(g, OBJ_STATE, 0x0Au);
    }
    g->y = index;
}

ROUTINE(charged_acid_burst_hit) {
    if (obj8(g, 0x37u) != 0u) {
        set_obj8(g, OBJ_STATE, 2u);
        set_obj8(g, OBJ_SUB_STATE, 4u);
        acid_burst_run(g);
        return;
    }
    uint8_t index = 0u;
    if (obj8(g, 0x3Eu) != 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, 0x3Eu, 1u);
        start_anim(g, 6u);
        index = (uint8_t)g->y;
    }
    acid_burst_spawn_fumes(g);
    g->y = index;
    step_anim(g);
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u && obj8(g, OBJ_ANIM_TIMER) == 1u) {
        set_obj8(g, OBJ_STATE, 0x0Au);
    }
    draw_on_screen(g);
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        set_obj8(g, OBJ_STATE, 0x0Au);
    }
}

ROUTINE(charged_acid_burst_remove) {
    set_ram8(g, WRAM_SHOT_BUFFERS_USED, ram8(g, WRAM_SHOT_BUFFERS_USED) & (obj8(g, 0x3Cu) ^ 0xFFu));
    add_ram8(g, WRAM_PLAYER_SHOT_COUNT, -1);
    add_ram8(g, WRAM_PLAYER_BIG_SHOT_COUNT, -1);
    remove_enemy(g);
}

ROUTINE(charged_acid_burst_spawn_part) {
    uint16_t second = g->y;
    set_ram8(g, 0u, (uint8_t)g->y);
    find_shot_slot(g);
    if (g->z) {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, obj8(g, OBJ_TYPE));
        set_near8(g, g->x + OBJ_PARAM, ram8(g, 0u));
        set_near8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR));
        set_near16(g, g->x + 0x3Au, obj16(g, 0x3Au));
        set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X));
        set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y));
    }
    g->y = (uint8_t)second;
}

ROUTINE(acid_burst_spawn_fumes) {
    uint16_t second = g->y;
    if ((ram8(g, WRAM_FRAME_COUNTER) & 0x0Fu) == 0u) {
        set_obj8(g, 0x3Du, 3u);
        uint16_t value = obj16(g, 0x3Au);
        set_obj16(g, 0x3Au, obj8(g, 0x3Au) << 3);
        do {
            set_ram16(g, 0u, rom16(g, ACID_BURST_SPAWN_FUMES_DATA + obj16(g, 0x3Au)));
            set_ram16(g, 2u, rom16(g, ACID_BURST_SPAWN_DROPS_DATA_2 + obj16(g, 0x3Au)));
            acid_burst_spawn_fume(g);
            add_obj16(g, 0x3Au, 1);
            add_obj16(g, 0x3Au, 1);
            add_obj8(g, 0x3Du, -1);
        } while (obj8(g, 0x3Du) != 0u);
        set_obj16(g, 0x3Au, value);
    }
    g->y = second;
}

ROUTINE(acid_burst_spawn_fume) {
    find_effect_slot(g);
    uint16_t slot = g->x;
    if (g->z) {
        set_near8(g, slot, near8(g, slot) + 1u);
        set_near8(g, slot + OBJ_TYPE, 0x10u);
        set_near8(g, slot + OBJ_PARAM, 0x0Du);
        set_near8(g, slot + OBJ_SUB_STATE, 0x10u);
        set_near8(g, slot + OBJ_ATTR, obj8(g, OBJ_ATTR) & 0x70u);
        set_near8(g, slot + OBJ_TILE_BASE, 0u);
        set_near16(g, slot + OBJ_X, ram16(g, 0u) + obj16(g, OBJ_X));
        set_near16(g, slot + OBJ_Y, ram16(g, 2u) + obj16(g, OBJ_Y));
        set_near16(g, slot + OBJ_X_SPEED, 0u);
        random(g);
        set_near16(g, slot + OBJ_Y_SPEED, (uint8_t)g->a + 0x0100u);
    }
}
