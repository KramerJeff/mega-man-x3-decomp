#include "helpers.h"

ROUTINE(update_vile_shot) {
    switch (obj8(g, OBJ_PARAM)) {
    case 0u: vile_armour_punch_hit(g); break;
    case 2u: vile_flame_bomb(g); break;
    case 4u: vile_aimed_shot(g); break;
    case 6u: vile_capture_shot(g); break;
    default: break;
    }
}

ROUTINE(vile_armour_punch_hit) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: vile_armour_punch_hit_start(g); break;
    case 2u: vile_armour_punch_hit_run(g); break;
    case 4u: vile_shot_caught(g); break;
    case 6u: vile_shot_resume(g); break;
    case 8u: vile_shot_stunned(g); break;
    default: break;
    }
}

ROUTINE(vile_shot_caught) {
    if ((obj8(g, 0x33u) & 0x80u) == 0u) {
        add_obj8(g, OBJ_INVULNERABLE, -1);
        if (obj8(g, OBJ_INVULNERABLE) != 0u) {
            switch (obj8(g, OBJ_PARAM)) {
            case 0u: vile_armour_punch_hit_run(g); break;
            case 2u: vile_flame_bomb_run(g); break;
            case 4u: vile_aimed_shot_run(g); break;
            case 6u: vile_capture_shot_run(g); break;
            default: break;
            }
            return;
        }
    }
    run_gravity_well_catch(g);
}

ROUTINE(vile_shot_resume) {
    set_obj8(g, OBJ_STATE, 2u);
    switch (obj8(g, OBJ_PARAM)) {
    case 0u: vile_armour_punch_hit_run(g); break;
    case 2u: vile_flame_bomb_run(g); break;
    case 4u: vile_aimed_shot_run(g); break;
    case 6u: vile_capture_shot_run(g); break;
    default: break;
    }
}

ROUTINE(vile_shot_stunned) {
    run_enemy_stun_undrawn(g);
    switch (obj8(g, OBJ_PARAM)) {
    case 0u: vile_armour_punch_hit_run(g); break;
    case 2u: vile_flame_bomb_run(g); break;
    case 4u: vile_aimed_shot_run(g); break;
    case 6u: vile_capture_shot_run(g); break;
    default: break;
    }
}

ROUTINE(vile_armour_punch_hit_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_HITBOX, 0xEAu);
    set_obj8(g, OBJ_HITBOX + 1u, 0xF2u);
    set_obj8(g, OBJ_DAMAGE, 4u);
    set_obj8(g, OBJ_HEALTH, 4u);
    set_obj8(g, OBJ_WEAKNESS, 2u);
    set_obj8(g, 0x39u, 0x0Au);
    set_obj8(g, 0x3Au, 0u);
}

ROUTINE(vile_armour_punch_hit_run) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: vile_armour_punch_hit_check_wall(g); break;
    case 2u: vile_armour_punch_hit_let_player_slide(g); break;
    case 4u: vile_armour_punch_hit_hurt_player(g); break;
    default: break;
    }
}

ROUTINE(vile_armour_punch_hit_check_wall) {
    uint8_t index = 0u;
    if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
        index = 0xC4u;
    } else {
        index = 0x3Cu;
    }
    set_obj8(g, OBJ_PROBE_X, index);
    set_obj8(g, OBJ_PROBE_Y, 0u);
    probe_terrain_long(g);
    if (((uint8_t)g->a & 3u) == 0u) {
        vile_armour_punch_hit_hurt_player(g);
        return;
    }
    if ((ram8(g, WRAM_PLAYER_TERRAIN_TOUCH) & 3u) == 0u) {
        set_obj8(g, OBJ_SUB_STATE, 4u);
    } else {
        set_obj8(g, OBJ_SUB_STATE, 2u);
        player_enter_door(g);
    }
    set_a8(g, 8u);
    start_shake_x(g);
    vile_armour_punch_hit_hurt_player(g);
}

ROUTINE(vile_armour_punch_hit_hurt_player) {
    set_obj8(g, OBJ_VISIBLE, 0x81u);
    hurt_player_on_touch(g);
    take_shot_hits(g);
    set_obj8(g, OBJ_VISIBLE, 0u);
    add_obj8(g, 0x39u, -1);
    if (obj8(g, 0x39u) != 0u) {
        return;
    }
    remove_enemy(g);
}

ROUTINE(vile_armour_punch_hit_let_player_slide) {
    if (ram8(g, WRAM_PLAYER_Y) < 0x90u) {
        return;
    }
    set_obj8(g, OBJ_SUB_STATE, 4u);
    player_end_scene_wait(g);
    remove_enemy(g);
}

ROUTINE(vile_flame_bomb) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: vile_flame_bomb_start(g); break;
    case 2u: vile_flame_bomb_run(g); break;
    case 4u: vile_shot_remove(g); break;
    case 6u: vile_shot_caught(g); break;
    case 8u: vile_shot_resume(g); break;
    case 0x0Au: vile_shot_stunned(g); break;
    default: break;
    }
}

ROUTINE(vile_flame_bomb_start) {
    uint16_t value = 0u;
    if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
        value = 4u;
    } else {
        value = 0xFFFCu;
    }
    set_obj16(g, OBJ_X, value + near16(g, obj16(g, 0x3Cu) + OBJ_X));
    set_obj16(g, OBJ_Y, near16(g, obj16(g, 0x3Cu) + OBJ_Y) + 0x0010u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)VILE_FLAME_BOMB_START_DATA);
    set_obj16(g, OBJ_Y_SPEED, 0xFD00u);
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj8(g, OBJ_LAYER, 6u);
    set_obj8(g, OBJ_WEAKNESS, 2u);
    set_obj8(g, OBJ_DAMAGE, 4u);
    set_obj8(g, OBJ_HEALTH, 4u);
    set_obj8(g, OBJ_TILE_BASE, 0u);
    set_obj8(g, OBJ_STATE, 2u);
    g->a = 0xFD00u;
    set_anim(g);
}

ROUTINE(vile_flame_bomb_run) {
    if (ram8(g, WRAM_SCENE_VARS + 1u) == 4u) {
        set_obj8(g, OBJ_STATE, ram8(g, WRAM_SCENE_VARS + 1u));
        return;
    }
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: vile_flame_bomb_fall(g); break;
    case 2u: vile_flame_bomb_burst(g); break;
    case 4u: vile_flame_bomb_run_along_floor(g); break;
    case 6u: vile_flame_bomb_climb_wall(g); break;
    default: break;
    }
    hurt_player_on_touch(g);
    draw_on_screen(g);
    step_anim(g);
}

ROUTINE(vile_flame_bomb_fall) {
    move_object_y(g);
    collide_terrain(g);
    uint8_t index = 0u;
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 4u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        object_face_player(g);
        set_obj8(g, OBJ_Y_SPEED + 1u, 0u);
        set_obj8(g, OBJ_SUB_STATE, 2u);
        set_obj16(g, OBJ_Y, obj16(g, OBJ_Y) - 0x0012u);
        g->a = (high_byte(obj16(g, OBJ_Y)) << 8) | 1u;
        set_anim(g);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(vile_flame_bomb_burst) {
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        uint16_t value = 0u;
        if (ram8(g, WRAM_STAGE) != 9u) {
            value = 0x0400u;
        } else {
            value = 0x0200u;
        }
        set_obj16(g, OBJ_X_SPEED, value);
        set_obj16(g, 0x34u, obj16(g, OBJ_X));
        object_face_player(g);
        uint8_t value_2 = 0u;
        if ((obj8(g, OBJ_ATTR) & 0x40u) != 0u) {
            value_2 = high_byte(g->a);
        } else {
            set_obj16(g, OBJ_X_SPEED, 0u - obj16(g, OBJ_X_SPEED));
            value_2 = high_byte(obj16(g, OBJ_X_SPEED));
        }
        set_obj8(g, OBJ_SUB_STATE, 4u);
        set_obj8(g, OBJ_HITBOX, 0xFEu);
        set_obj8(g, OBJ_HITBOX + 1u, 0xF2u);
        g->a = (value_2 << 8) | 2u;
        set_anim(g);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(vile_flame_bomb_run_along_floor) {
    move_object_x(g);
    collide_terrain(g);
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 3u) == 0u) {
        uint16_t value_2 = 0u;
        if (((uint16_t)(obj16(g, OBJ_X) - obj16(g, 0x34u)) & 0x8000u) == 0u) {
            value_2 = obj16(g, OBJ_X) - obj16(g, 0x34u);
        } else {
            value_2 = 0u - (obj16(g, OBJ_X) - obj16(g, 0x34u));
        }
        uint8_t index = 0u;
        if ((int16_t)(value_2 - 0x0020u) < 0) {
            index = (uint8_t)g->y;
        } else {
            vile_flame_bomb_spawn_trail(g);
            index = (uint8_t)g->y;
        }
        g->y = index;
        return;
    }
    start_anim(g, 3u);
    set_obj8(g, OBJ_SUB_STATE, 6u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)VILE_FLAME_BOMB_RUN_ALONG_FLOOR_DATA);
    uint16_t value = 0u;
    if ((obj16(g, OBJ_X_SPEED) & 0x8000u) == 0u) {
        value = obj16(g, OBJ_X_SPEED);
    } else {
        value = 0u - obj16(g, OBJ_X_SPEED);
    }
    set_obj16(g, OBJ_Y_SPEED, value);
    set_obj16(g, OBJ_X_SPEED, 0u);
}

ROUTINE(vile_flame_bomb_spawn_trail) {
    find_effect_slot(g);
    if (g->z) {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x10u);
        set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
        set_near8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR));
        set_near8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
        set_near8(g, g->x + OBJ_STATE, 2u);
        set_near8(g, g->x + OBJ_SUB_STATE, 0u);
        set_near16(g, g->x + OBJ_X, obj16(g, 0x34u));
        set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y));
        set_obj16(g, 0x34u, obj16(g, OBJ_X));
        uint16_t own_page = g->dp;
        g->dp = g->x;
        g->a = (high_byte(g->x) << 8) | 4u;
        set_anim(g);
        g->dp = own_page;
    }
}

ROUTINE(vile_flame_bomb_climb_wall) {
    move_object_y(g);
    collide_terrain(g);
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 8u) != 0u) {
        set_obj8(g, OBJ_STATE, 4u);
    }
}

ROUTINE(vile_shot_remove) {
    remove_enemy(g);
}

ROUTINE(vile_aimed_shot) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: vile_aimed_shot_start(g); break;
    case 2u: vile_aimed_shot_run(g); break;
    case 4u: vile_shot_remove(g); break;
    case 6u: vile_shot_caught(g); break;
    case 8u: vile_shot_resume(g); break;
    case 0x0Au: vile_shot_stunned(g); break;
    default: break;
    }
}

ROUTINE(vile_aimed_shot_start) {
    uint16_t value = 0u;
    if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
        value = 8u;
    } else {
        value = 0xFFF8u;
    }
    set_obj16(g, OBJ_X, value + near16(g, obj16(g, 0x3Cu) + OBJ_X));
    set_obj16(g, OBJ_Y, near16(g, obj16(g, 0x3Cu) + OBJ_Y) - 8u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)VILE_FLAME_BOMB_START_DATA);
    set_obj8(g, OBJ_LAYER, 6u);
    set_obj8(g, OBJ_WEAKNESS, 2u);
    set_obj8(g, OBJ_DAMAGE, 2u);
    set_obj8(g, OBJ_HEALTH, 2u);
    set_obj8(g, OBJ_TILE_BASE, 0u);
    set_obj8(g, OBJ_STATE, 2u);
    direction_to_player(g);
    set_obj16(g, OBJ_X_SPEED, rom16(g, DIRECTION_X_SPEEDS + (uint8_t)((uint8_t)g->a << 2)) << 1);
    set_obj16(g, OBJ_Y_SPEED, rom16(g, DIRECTION_Y_SPEEDS + (uint8_t)((uint8_t)g->a << 2)) << 1);
    g->a = (high_byte(obj16(g, OBJ_Y_SPEED)) << 8) | 9u;
    set_anim(g);
}

ROUTINE(vile_aimed_shot_run) {
    if (ram8(g, WRAM_SCENE_VARS + 1u) == 4u) {
        set_obj8(g, OBJ_STATE, ram8(g, WRAM_SCENE_VARS + 1u));
    }
    move_object(g);
    hurt_player_on_touch(g);
    draw_on_screen(g);
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        set_obj8(g, OBJ_STATE, 4u);
    }
    step_anim(g);
}

ROUTINE(vile_capture_shot) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: vile_capture_shot_start(g); break;
    case 2u: vile_capture_shot_run(g); break;
    case 4u: vile_shot_remove(g); break;
    case 6u: vile_shot_caught(g); break;
    case 8u: vile_shot_resume(g); break;
    case 0x0Au: vile_shot_stunned(g); break;
    default: break;
    }
}

ROUTINE(vile_capture_shot_start) {
    if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
        g->x = obj16(g, 0x3Cu);
        vile_capture_shot_place_left(g);
    } else {
        g->x = obj16(g, 0x3Cu);
        vile_capture_shot_place_right(g);
    }
    set_obj8(g, OBJ_HITBOX, 0x12u);
    direction_to_player(g);
    set_obj8(g, 0x37u, (uint8_t)g->a);
    vile_capture_shot_set_slow_speed(g);
    set_obj8(g, OBJ_LAYER, 6u);
    set_obj8(g, OBJ_WEAKNESS, 2u);
    set_obj8(g, OBJ_DAMAGE, 0u);
    set_obj8(g, OBJ_HEALTH, 4u);
    set_obj8(g, OBJ_TILE_BASE, 0u);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, 0x3Eu, 0u);
    set_ram8(g, 0x1CD91u, 0u);
    start_anim(g, 5u);
}

ROUTINE(vile_capture_shot_run) {
    uint16_t value = 0u;
    if (obj16(g, 0x3Eu) != 0u) {
        value = near16(g, obj16(g, 0x3Eu) + OBJ_STATE);
    } else {
        value = near16(g, obj16(g, 0x3Cu) + OBJ_STATE);
    }
    if ((uint8_t)value == 4u) {
        set_obj8(g, OBJ_STATE, value);
        g->y = (uint8_t)g->y;
        return;
    }
    g->y = (uint8_t)g->y;
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: vile_capture_shot_fly_out(g); break;
    case 2u: vile_capture_shot_split(g); break;
    case 4u: vile_capture_piece_begin(g); break;
    case 6u: vile_capture_piece_fly(g); break;
    case 8u: vile_capture_piece_hold_player(g); break;
    default: break;
    }
    draw_on_screen(g);
}

ROUTINE(vile_capture_shot_fly_out) {
    step_anim(g);
    uint16_t second = g->y;
    move_object(g);
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        index = second;
    } else {
        set_obj8(g, OBJ_SUB_STATE, 2u);
        set_obj8(g, 0x36u, 0u);
        direction_to_player(g);
        uint8_t value = 0u;
        if ((int8_t)((uint8_t)g->a - 4u) >= 0) {
            value = (uint8_t)g->a - 4u;
        } else {
            value = (uint8_t)g->a + 0x1Cu;
        }
        set_obj8(g, 0x37u, value);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(vile_capture_shot_split) {
    if (obj8(g, 0x36u) != 0u) {
        if ((int8_t)(obj8(g, 0x36u) - 5u) >= 0) {
            set_obj8(g, OBJ_STATE, 4u);
            return;
        }
        uint8_t value = 0u;
        if (((uint8_t)(obj8(g, 0x37u) - 0x1Eu) & 0x80u) != 0u) {
            value = obj8(g, 0x37u) + 2u;
        } else {
            value = obj8(g, 0x37u) - 0x1Eu;
        }
        set_obj8(g, 0x37u, value);
    }
    vile_capture_shot_set_fast_speed(g);
    vile_capture_shot_spawn_piece(g);
    add_obj8(g, 0x36u, 1);
}

ROUTINE(vile_capture_piece_begin) {
    set_obj16(g, OBJ_HITBOX, (uint16_t)VILE_CAPTURE_PIECE_BEGIN_DATA);
    g->a = (high_byte((uint16_t)VILE_CAPTURE_PIECE_BEGIN_DATA) << 8) | 6u;
    set_anim(g);
    set_obj8(g, OBJ_WEAKNESS, 2u);
    set_obj8(g, OBJ_DAMAGE, 0u);
    set_obj8(g, OBJ_HEALTH, 4u);
    set_obj8(g, OBJ_TILE_BASE, 0u);
    set_obj8(g, OBJ_LAYER, 6u);
    set_obj8(g, OBJ_SUB_STATE, 6u);
}

ROUTINE(vile_capture_piece_fly) {
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        set_obj8(g, OBJ_STATE, 4u);
        return;
    }
    step_anim(g);
    uint16_t second = g->y;
    move_object(g);
    if (ram8(g, WRAM_SCENE_VARS + 1u) == 4u) {
        set_obj8(g, OBJ_STATE, ram8(g, WRAM_SCENE_VARS + 1u));
        return;
    }
    uint8_t index = 0u;
    if (ram8(g, WRAM_PLAYER_HEALTH) == 0u) {
        index = second;
    } else if ((ram8(g, WRAM_PLAYER_HEALTH) & 0x80u) != 0u) {
        index = second;
    } else if (ram8(g, WRAM_PLAYER_INVULNERABLE) != 0u) {
        index = second;
    } else {
        hurt_player_on_touch(g);
        if (g->z) {
            index = (uint8_t)g->y;
        } else if (ram8(g, 0x1CD91u) != 0u) {
            index = (uint8_t)g->y;
        } else {
            set_ram8(g, 0x1CD91u, 1u);
            player_enter_door(g);
            set_obj8(g, 0x3Au, 0x1Eu);
            set_obj8(g, 0x38u, 0u);
            set_obj8(g, OBJ_SUB_STATE, 8u);
            start_anim(g, 7u);
            index = (uint8_t)g->y;
        }
    }
    g->y = index;
}

ROUTINE(vile_capture_piece_hold_player) {
    uint8_t index = 0u;
    uint8_t index_2 = 0u;
    uint8_t index_3 = 0u;
    if (ram8(g, WRAM_SCENE_VARS + 1u) != 4u) {
        if (ram8(g, WRAM_PLAYER_HEALTH) == 0u) {
            index_2 = (uint8_t)g->y;
        } else if ((ram8(g, WRAM_PLAYER_HEALTH) & 0x80u) != 0u) {
            index_2 = (uint8_t)g->y;
        } else if (ram8(g, WRAM_PLAYER_INVULNERABLE) != 0u) {
            index_2 = (uint8_t)g->y;
        } else {
            set_obj16(g, OBJ_X, ram16(g, WRAM_PLAYER_X));
            set_obj16(g, OBJ_Y, ram16(g, WRAM_PLAYER_Y));
            step_anim(g);
            uint16_t second = g->y;
            vile_capture_piece_check_struggle(g);
            if (!g->c) {
                index_3 = second;
                g->y = index_3;
                return;
            }
            index = second;
            player_end_scene_wait(g);
            index_2 = index;
        }
        set_obj8(g, OBJ_STATE, 4u);
        index_3 = index_2;
        g->y = index_3;
        return;
    }
    index = (uint8_t)g->y;
    player_end_scene_wait(g);
    index_2 = index;
    set_obj8(g, OBJ_STATE, 4u);
    index_3 = index_2;
    g->y = index_3;
}

ROUTINE(vile_capture_shot_place_right) {
    set_obj16(g, OBJ_X, near16(g, g->x + OBJ_X) + 0x000Eu);
    set_obj16(g, OBJ_Y, near16(g, g->x + OBJ_Y) + 2u);
}

ROUTINE(vile_capture_shot_place_left) {
    set_obj16(g, OBJ_X, near16(g, g->x + OBJ_X) - 0x000Eu);
    set_obj16(g, OBJ_Y, near16(g, g->x + OBJ_Y) + 2u);
}

ROUTINE(vile_capture_shot_set_slow_speed) {
    set_obj16(g, OBJ_X_SPEED, rom16(g, DIRECTION_X_SPEEDS + (uint8_t)(obj8(g, 0x37u) << 2)));
    set_obj16(g, OBJ_Y_SPEED, rom16(g, DIRECTION_Y_SPEEDS + (uint8_t)(obj8(g, 0x37u) << 2)));
    g->a = rom16(g, DIRECTION_Y_SPEEDS + (uint8_t)(obj8(g, 0x37u) << 2));
}

ROUTINE(vile_capture_shot_set_fast_speed) {
    set_obj16(g, OBJ_X_SPEED, rom16(g, DIRECTION_X_SPEEDS + (uint8_t)(obj8(g, 0x37u) << 2)) << 1);
    set_obj16(g, OBJ_Y_SPEED, rom16(g, DIRECTION_Y_SPEEDS + (uint8_t)(obj8(g, 0x37u) << 2)) << 1);
}

ROUTINE(vile_capture_shot_spawn_piece) {
    uint16_t second = g->y;
    find_enemy_shot_slot(g);
    uint8_t index = 0u;
    if (!g->z) {
        index = second;
    } else {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x2Bu);
        set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
        set_near8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR));
        set_near8(g, g->x + OBJ_STATE, 2u);
        set_near8(g, g->x + OBJ_SUB_STATE, 4u);
        set_near8(g, g->x + OBJ_PARAM, 6u);
        set_near8(g, g->x + 0x37u, obj8(g, 0x37u));
        set_near16(g, g->x + 0x3Eu, obj16(g, 0x3Cu));
        set_near16(g, g->x + 0x3Cu, g->dp);
        set_near16(g, g->x + OBJ_X_SPEED, obj16(g, OBJ_X_SPEED));
        set_near16(g, g->x + OBJ_Y_SPEED, obj16(g, OBJ_Y_SPEED));
        set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X));
        set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y));
        index = second;
    }
    g->y = index;
}

ROUTINE(vile_capture_piece_check_struggle) {
    if ((ram8(g, WRAM_PAD1_PRESSED) | ram8(g, WRAM_PAD1_PRESSED + 1u)) != 0u) {
        add_obj8(g, 0x38u, 1);
    }
    add_obj8(g, 0x3Au, -1);
    if (obj8(g, 0x3Au) == 0u) {
        if ((int8_t)(obj8(g, 0x38u) - 8u) >= 0) {
            g->c = true;
            return;
        }
        set_obj8(g, 0x3Au, 0x1Eu);
        set_obj8(g, 0x38u, 0u);
    }
    g->c = false;
}
