#include "helpers.h"

ROUTINE(update_mosquitus_shot) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: mosquitus_shot_start(g); break;
    case 2u:
    case 6u:
    case 8u:
    case 0x0Au: mosquitus_shot_run(g); break;
    case 4u: mosquitus_shot_remove(g); break;
    default: break;
    }
}

ROUTINE(mosquitus_shot_start) {
    switch (obj8(g, 0x37u)) {
    case 0u: mosquitus_spiked_ball_start(g); break;
    case 2u: mosquitus_low_spout_start(g); break;
    case 4u: mosquitus_tall_spout_start(g); break;
    case 6u: mosquitus_sticky_spout_start(g); break;
    default: break;
    }
}

ROUTINE(mosquitus_spiked_ball_start) {
    uint8_t value = 0u;
    if (ram8(g, 0x1CD94u) == 2u) {
        value = ram8(g, 0x1CD94u);
    } else {
        add_ram8(g, 0x1CD94u, -1);
        value = ram8(g, 0x1CD94u);
    }
    set_obj8(g, 0x3Au, value);
    set_obj8(g, 0x3Bu, value);
    uint8_t value_2 = 0u;
    if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
        value_2 = 0x14u;
    } else {
        value_2 = 0x0Cu;
    }
    set_obj8(g, 0x3Cu, value_2);
    set_obj16(g, OBJ_HITBOX, (uint16_t)MOSQUITUS_SPIKED_BALL_START_DATA);
    set_obj16(g, OBJ_X_SPEED, rom16(g, DIRECTION_X_SPEEDS + (uint8_t)(value_2 << 2)) << 1);
    set_obj16(g, OBJ_Y_SPEED, rom16(g, DIRECTION_Y_SPEEDS + (uint8_t)(value_2 << 2)) << 1);
    set_obj8(g, OBJ_ACTIVE, obj8(g, OBJ_ACTIVE) | 0x40u);
    set_obj8(g, OBJ_LAYER, 6u);
    set_obj8(g, OBJ_DAMAGE, 8u);
    set_obj8(g, OBJ_HEALTH, 8u);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, 0x36u, 0u);
    g->a = (high_byte(obj16(g, OBJ_Y_SPEED)) << 8) | 8u;
    set_anim(g);
}

ROUTINE(mosquitus_low_spout_start) {
    mosquitus_set_up_spout(g);
    set_obj8(g, OBJ_DAMAGE, 4u);
    set_obj8(g, OBJ_HEALTH, 4u);
}

ROUTINE(mosquitus_tall_spout_start) {
    mosquitus_set_up_spout(g);
    set_obj8(g, OBJ_DAMAGE, 4u);
    set_obj8(g, OBJ_HEALTH, 4u);
}

ROUTINE(mosquitus_sticky_spout_start) {
    mosquitus_set_up_spout(g);
    set_obj8(g, OBJ_Y, 0xB2u);
    set_obj8(g, OBJ_DAMAGE, 4u);
    set_obj8(g, OBJ_HEALTH, 4u);
}

ROUTINE(mosquitus_set_up_spout) {
    set_obj8(g, 0x36u, ram8(g, 0x1CD95u));
    set_ram8(g, 0x1CDA0u + obj8(g, OBJ_PARAM), 0u);
    set_obj16(g, OBJ_X, rom16(g, MOSQUITUS_SET_UP_SPOUT_DATA_2 + (uint8_t)(obj8(g, OBJ_PARAM) << 1)));
    set_obj16(g, OBJ_Y, 0x07B0u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)MOSQUITUS_SET_UP_SPOUT_DATA);
    set_obj8(g, OBJ_ACTIVE, obj8(g, OBJ_ACTIVE) | 0x40u);
    set_obj8(g, OBJ_LAYER, 2u);
    set_obj8(g, 0x3Au, 0x1Eu);
    set_obj8(g, 0x3Bu, 0x0Au);
    set_obj8(g, OBJ_STATE, 2u);
}

ROUTINE(mosquitus_shot_run) {
    switch (obj8(g, 0x37u)) {
    case 0u: mosquitus_spiked_ball_run(g); break;
    case 2u: mosquitus_low_spout_run(g); break;
    case 4u: mosquitus_tall_spout_run(g); break;
    case 6u: mosquitus_sticky_spout_run(g); break;
    case 8u: mosquitus_sticky_drop_run(g); break;
    default: break;
    }
}

ROUTINE(mosquitus_spiked_ball_run) {
    if (ram8(g, WRAM_SCENE_VARS + 1u) == 4u) {
        set_obj8(g, OBJ_STATE, ram8(g, WRAM_SCENE_VARS + 1u));
        spawn_explosion(g);
        return;
    }
    g->x = obj8(g, OBJ_STEP);
    switch (obj8(g, OBJ_STEP)) {
    case 0u: mosquitus_spiked_ball_chase(g); break;
    case 2u: mosquitus_spiked_ball_return(g); break;
    default: break;
    }
    hurt_player_on_touch(g);
    draw_on_screen(g);
    step_anim(g);
}

ROUTINE(mosquitus_spiked_ball_chase) {
    add_obj8(g, 0x36u, -1);
    if (obj8(g, 0x36u) != 0u) {
        move_object(g);
        collide_terrain(g);
        uint16_t second = g->y;
        if (obj8(g, OBJ_TERRAIN_TOUCH) == 0u) {
            check_overlap_in_first_page(g);
            if (!g->c) {
                add_obj8(g, 0x3Au, -1);
                uint8_t index = 0u;
                if (obj8(g, 0x3Au) != 0u) {
                    index = second;
                } else {
                    mosquitus_spiked_ball_turn_to_player(g);
                    index = (uint8_t)g->y;
                }
                g->y = index;
                return;
            }
        }
    }
    mosquitus_spiked_ball_aim_home(g);
    set_obj8(g, 0x3Au, 8u);
    set_obj8(g, OBJ_STEP, 2u);
}

ROUTINE(mosquitus_spiked_ball_return) {
    add_obj8(g, 0x3Au, -1);
    uint8_t index = 0u;
    if (obj8(g, 0x3Au) != 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, 0x3Au, 8u);
        mosquitus_spiked_ball_aim_home(g);
        index = (uint8_t)g->y;
    }
    move_object(g);
    uint16_t value = obj16(g, 0x38u);
    g->x = value;
    check_overlap(g);
    if (g->c) {
        set_near8(g, value + 0x36u, near8(g, value + 0x36u) | 0x80u);
        set_obj8(g, OBJ_STATE, 4u);
    }
    g->y = index;
}

ROUTINE(mosquitus_low_spout_run) {
    if (ram8(g, WRAM_SCENE_VARS + 1u) == 4u) {
        set_obj8(g, OBJ_STATE, ram8(g, WRAM_SCENE_VARS + 1u));
        return;
    }
    if (obj8(g, OBJ_SUB_STATE) == 0u) {
        add_obj8(g, 0x3Au, -1);
        if (obj8(g, 0x3Au) != 0u) {
            return;
        }
        add_obj8(g, OBJ_SUB_STATE, 1);
        start_anim(g, 0u);
        return;
    }
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u) {
        add_obj8(g, 0x3Bu, -1);
        if (obj8(g, 0x3Bu) == 0u) {
            set_ram8(g, 0x1CDA0u + obj8(g, OBJ_PARAM), obj8(g, 0x36u));
            set_obj8(g, OBJ_STATE, 4u);
            return;
        }
        set_obj8(g, 0x3Au, 0x1Eu);
        set_obj8(g, OBJ_SUB_STATE, 0u);
    }
    draw_on_screen(g);
    hurt_player_on_touch(g);
    step_anim(g);
}

ROUTINE(mosquitus_tall_spout_run) {
    uint8_t index = 0u;
    if (ram8(g, WRAM_SCENE_VARS + 1u) != 4u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, OBJ_STATE, ram8(g, WRAM_SCENE_VARS + 1u));
        set_obj8(g, 0x3Bu, 0u);
        start_anim(g, 4u);
        index = (uint8_t)g->y;
    }
    g->y = index;
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: mosquitus_tall_spout_wait(g); break;
    case 2u: mosquitus_tall_spout_rise_and_hold(g); break;
    case 4u: mosquitus_tall_spout_sink(g); break;
    default: break;
    }
    uint8_t index_2 = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x0Fu) == 0u) {
        index_2 = (uint8_t)g->y;
    } else {
        set_obj16(g, OBJ_HITBOX, rom16(g, MOSQUITUS_TALL_SPOUT_RUN_DATA + (obj8(g, OBJ_FRAME_FLAGS) & 0x0Fu)));
        hurt_player_on_touch(g);
        index_2 = (uint8_t)g->y;
    }
    g->y = index_2;
}

ROUTINE(mosquitus_tall_spout_wait) {
    add_obj8(g, 0x3Au, -1);
    uint8_t index = 0u;
    if (obj8(g, 0x3Au) != 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, OBJ_SUB_STATE, 2u);
        set_obj8(g, 0x3Au, 0x78u);
        set_obj8(g, 0x36u, 0u);
        start_anim(g, 1u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(mosquitus_tall_spout_rise_and_hold) {
    uint8_t index = 0u;
    if (obj8(g, 0x36u) != 0u) {
        add_obj8(g, 0x3Au, -1);
        if (obj8(g, 0x3Au) != 0u) {
            index = (uint8_t)g->y;
        } else {
            add_obj8(g, 0x3Bu, -1);
            set_obj8(g, OBJ_SUB_STATE, 4u);
            start_anim(g, 8u);
            index = (uint8_t)g->y;
        }
    } else if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        add_obj8(g, 0x36u, 1);
        start_anim(g, 7u);
        index = (uint8_t)g->y;
    }
    draw_on_screen(g);
    g->y = index;
    step_anim(g);
}

ROUTINE(mosquitus_tall_spout_sink) {
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u) {
        if (obj8(g, 0x3Bu) != 0u) {
            set_obj8(g, 0x3Au, 0x1Eu);
            set_obj8(g, OBJ_SUB_STATE, 0u);
            return;
        }
        set_ram8(g, 0x1CDA0u + obj8(g, OBJ_PARAM), obj8(g, 0x36u));
        set_obj8(g, OBJ_STATE, 4u);
    }
    draw_on_screen(g);
    step_anim(g);
}

ROUTINE(mosquitus_sticky_spout_run) {
    uint8_t index = 0u;
    if (ram8(g, WRAM_SCENE_VARS + 1u) != 4u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, OBJ_STATE, ram8(g, WRAM_SCENE_VARS + 1u));
        start_anim(g, 4u);
        index = (uint8_t)g->y;
    }
    g->y = index;
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: mosquitus_sticky_spout_begin(g); break;
    case 2u: mosquitus_sticky_spout_flow(g); break;
    case 4u: mosquitus_sticky_spout_end(g); break;
    default: break;
    }
    hurt_player_on_touch(g);
    draw_on_screen(g);
    step_anim(g);
}

ROUTINE(mosquitus_sticky_spout_begin) {
    set_obj16(g, 0x3Au, 0x0190u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)MOSQUITUS_STICKY_SPOUT_BEGIN_DATA);
    set_obj8(g, OBJ_SUB_STATE, 2u);
    g->a = (high_byte((uint16_t)MOSQUITUS_STICKY_SPOUT_BEGIN_DATA) << 8) | 2u;
    set_anim(g);
}

ROUTINE(mosquitus_sticky_spout_flow) {
    uint16_t second = g->y;
    add_obj16(g, 0x3Au, -1);
    if (obj8(g, 0x3Au) == 0u) {
        set_obj8(g, 0x3Cu, 3u);
        mosquitus_sticky_spout_spawn_drops(g);
    }
    uint8_t index = 0u;
    if ((obj8(g, 0x3Au) | obj8(g, 0x3Bu)) != 0u) {
        index = second;
    } else {
        set_obj8(g, OBJ_SUB_STATE, 4u);
        start_anim(g, 4u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(mosquitus_sticky_spout_end) {
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u) {
        set_ram8(g, 0x1CDA0u + obj8(g, OBJ_PARAM), obj8(g, 0x36u));
        set_obj8(g, OBJ_STATE, 4u);
    }
}

ROUTINE(mosquitus_sticky_drop_run) {
    if (ram8(g, WRAM_SCENE_VARS + 1u) == 4u) {
        set_obj8(g, OBJ_STATE, ram8(g, WRAM_SCENE_VARS + 1u));
        return;
    }
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: mosquitus_sticky_drop_begin(g); break;
    case 2u: mosquitus_sticky_drop_fall(g); break;
    case 4u: mosquitus_sticky_drop_wait_on_floor(g); break;
    case 6u: mosquitus_sticky_drop_hold_player(g); break;
    case 8u: mosquitus_sticky_drop_end(g); break;
    default: break;
    }
    draw_on_screen(g);
    step_anim(g);
}

ROUTINE(mosquitus_sticky_drop_begin) {
    set_obj8(g, OBJ_X_SPEED + 1u, rom8(g, MOSQUITUS_STICKY_DROP_BEGIN_DATA + obj8(g, OBJ_PARAM)));
    set_obj8(g, OBJ_Y_SPEED + 1u, rom8(g, MOSQUITUS_STICKY_DROP_BEGIN_DATA_2 + obj8(g, OBJ_PARAM)));
    random(g);
    set_obj8(g, OBJ_X_SPEED, (uint8_t)g->a);
    set_obj8(g, OBJ_Y_SPEED, (uint8_t)g->a);
    set_obj8(g, OBJ_Y_ACCEL, 0x40u);
    set_obj8(g, OBJ_SUB_STATE, 2u);
    set_obj8(g, OBJ_DAMAGE, 2u);
    set_obj8(g, OBJ_HEALTH, 2u);
    start_anim(g, 3u);
}

ROUTINE(mosquitus_sticky_drop_fall) {
    move_brake_both(g);
    collide_terrain(g);
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 3u) != 0u) {
        set_obj8(g, OBJ_X_SPEED, 0u);
        set_obj8(g, OBJ_X_SPEED + 1u, 0u);
    }
    uint8_t index = 0u;
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 4u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, OBJ_SUB_STATE, 4u);
        set_obj8(g, OBJ_HITBOX, 0x64u);
        set_obj8(g, OBJ_HITBOX + 1u, 0xF0u);
        add_obj8(g, OBJ_Y, 8);
        set_obj8(g, 0x3Au, 0xB4u);
        set_obj8(g, 0x3Cu, 0x1Eu);
        set_obj8(g, 0x3Bu, 0u);
        set_obj8(g, OBJ_DAMAGE, 0u);
        set_obj8(g, 0x3Du, 0u);
        start_anim(g, 5u);
        index = (uint8_t)g->y;
    }
    g->y = index;
    hurt_player_on_touch(g);
}

ROUTINE(mosquitus_sticky_drop_wait_on_floor) {
    add_obj8(g, 0x3Au, -1);
    if (obj8(g, 0x3Au) == 0u) {
        set_obj8(g, OBJ_SUB_STATE, 8u);
        start_anim(g, 6u);
        return;
    }
    hurt_player_on_touch(g);
    if (g->z || (ram8(g, WRAM_PLAYER_TERRAIN_TOUCH) & 4u) == 0u) {
        hurt_player_on_touch(g);
        return;
    }
    set_obj8(g, OBJ_SUB_STATE, 6u);
    set_ram16(g, 0x1CD90u, ram16(g, WRAM_PLAYER_X));
    set_ram16(g, 0x1CD92u, ram16(g, WRAM_PLAYER_Y));
}

ROUTINE(mosquitus_sticky_drop_hold_player) {
    add_obj8(g, 0x3Au, -1);
    if (obj8(g, 0x3Au) != 0u) {
        mosquitus_sticky_drop_check_struggle(g);
        if (!g->c) {
            set_ram16(g, WRAM_PLAYER_X, ram16(g, 0x1CD90u));
            set_ram16(g, WRAM_PLAYER_Y, ram16(g, 0x1CD92u));
            return;
        }
    }
    set_obj8(g, OBJ_SUB_STATE, 8u);
    start_anim(g, 6u);
}

ROUTINE(mosquitus_sticky_drop_end) {
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u) {
        set_obj8(g, OBJ_STATE, 4u);
    }
}

ROUTINE(mosquitus_shot_remove) {
    remove_enemy(g);
}

ROUTINE(mosquitus_spiked_ball_turn_to_player) {
    set_obj8(g, 0x3Au, obj8(g, 0x3Bu));
    direction_to_player(g);
    if ((uint8_t)g->a != obj8(g, 0x3Cu)) {
        set_ram8(g, 0u, (uint8_t)g->a);
        set_ram8(g, 2u, obj8(g, 0x3Cu));
        turn_toward_direction(g);
        set_obj8(g, 0x3Cu, (uint8_t)g->a);
        set_obj16(g, OBJ_X_SPEED, rom16(g, DIRECTION_X_SPEEDS + (uint8_t)((uint8_t)g->a << 2)) << 1);
        set_obj16(g, OBJ_Y_SPEED, rom16(g, DIRECTION_Y_SPEEDS + (uint8_t)((uint8_t)g->a << 2)) << 1);
    } else {
        set_obj8(g, 0x3Au, obj8(g, 0x3Bu) << 1);
    }
}

ROUTINE(mosquitus_spiked_ball_aim_home) {
    set_ram16(g, 0u, obj16(g, OBJ_X));
    set_ram16(g, 2u, obj16(g, OBJ_Y));
    set_ram16(g, 4u, near16(g, obj16(g, 0x38u) + OBJ_X));
    set_ram16(g, 6u, near16(g, obj16(g, 0x38u) + OBJ_Y));
    direction_between(g);
    set_obj16(g, OBJ_X_SPEED, rom16(g, DIRECTION_X_SPEEDS + (uint8_t)((uint8_t)g->a << 2)) << 1);
    set_obj16(g, OBJ_Y_SPEED, rom16(g, DIRECTION_Y_SPEEDS + (uint8_t)((uint8_t)g->a << 2)) << 1);
    g->y = (uint8_t)g->y;
}

ROUTINE(mosquitus_sticky_drop_check_struggle) {
    if ((ram8(g, WRAM_PAD1_PRESSED + 1u) & 0x0Fu) != 0u) {
        add_obj8(g, 0x3Bu, 1);
    }
    add_obj8(g, 0x3Cu, -1);
    if (obj8(g, 0x3Cu) == 0u) {
        if ((int8_t)(obj8(g, 0x3Bu) - 8u) >= 0) {
            g->c = true;
            return;
        }
        set_obj8(g, 0x3Cu, 0x1Eu);
        set_obj8(g, 0x3Bu, 0u);
    }
    g->c = false;
}

ROUTINE(mosquitus_sticky_spout_spawn_drops) {
    uint8_t index = (uint8_t)g->y;
    uint16_t index_2 = 0u;
    uint8_t value = 0u;
    uint8_t value_2 = 0u;
    for (;;) {
        find_enemy_shot_slot(g);
        if (!g->z) {
            value = high_byte(g->a);
            value_2 = (uint8_t)g->a;
            index_2 = index;
        } else {
            set_near8(g, g->x, near8(g, g->x) + 1u);
            set_near8(g, g->x + OBJ_TYPE, 0x28u);
            set_near8(g, g->x + OBJ_STATE, 2u);
            set_near8(g, g->x + OBJ_LAYER, 4u);
            set_near8(g, g->x + 0x37u, 8u);
            set_near8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
            set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
            set_near8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR));
            set_near8(g, g->x + OBJ_PARAM, obj8(g, 0x3Cu));
            set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X));
            set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y) - 0x000Au);
            set_near16(g, g->x + OBJ_HITBOX, (uint16_t)MOSQUITUS_STICKY_SPOUT_SPAWN_DROPS_HITBOX);
            value = high_byte((uint16_t)MOSQUITUS_STICKY_SPOUT_SPAWN_DROPS_HITBOX);
            value_2 = (uint8_t)MOSQUITUS_STICKY_SPOUT_SPAWN_DROPS_HITBOX;
            index_2 = index;
        }
        add_obj8(g, 0x3Cu, -1);
        if ((obj8(g, 0x3Cu) & 0x80u) != 0u) {
            break;
        }
        index = index_2;
    }
    g->a = (value << 8) | value_2;
    g->y = (uint8_t)index_2;
}
