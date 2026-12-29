#include "helpers.h"

ROUTINE(update_vile) {
    switch (obj8(g, OBJ_PARAM)) {
    case 0u: vile_riding(g); break;
    case 2u: vile_on_foot(g); break;
    default: break;
    }
}

ROUTINE(vile_riding) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: vile_riding_start(g); break;
    case 2u: vile_riding_run(g); break;
    case 4u: vile_jump_off(g); break;
    case 6u: vile_riding_caught(g); break;
    case 8u: vile_riding_resume(g); break;
    case 0x0Au: vile_riding_stunned(g); break;
    default: break;
    }
}

ROUTINE(vile_riding_caught) {
    uint8_t index = 0u;
    if ((obj8(g, 0x33u) & 0x80u) == 0u) {
        add_obj8(g, OBJ_INVULNERABLE, -1);
        if (obj8(g, OBJ_INVULNERABLE) != 0u) {
            index = (uint8_t)g->y;
            g->y = index;
            vile_riding_run(g);
            return;
        }
    }
    run_gravity_well_catch(g);
    index = (uint8_t)g->y;
    g->y = index;
    vile_riding_run(g);
}

ROUTINE(vile_riding_resume) {
    set_obj8(g, OBJ_STATE, 2u);
    vile_riding_run(g);
}

ROUTINE(vile_riding_stunned) {
    run_enemy_stun_undrawn(g);
    vile_riding_run(g);
}

ROUTINE(vile_riding_start) {
    set_obj8(g, OBJ_LAYER, 6u);
    set_obj8(g, OBJ_DAMAGE, 4u);
    set_obj8(g, OBJ_SPRITE_SET, 0x75u);
    set_obj8(g, OBJ_TILE_BASE, 0x80u);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_WEAKNESS, 1u);
    set_obj8(g, OBJ_ATTR, 0x29u);
    set_obj8(g, 0x38u, 0x29u);
    object_face_player(g);
    set_obj8(g, 0x34u, 0xFFu);
    set_obj8(g, OBJ_HITBOX, 0xBBu);
    set_obj8(g, OBJ_HITBOX + 1u, 0xEDu);
    vile_riding_run(g);
}

ROUTINE(vile_riding_run) {
    set_obj16(g, OBJ_X, near16(g, obj16(g, 0x3Cu) + OBJ_X));
    uint16_t y = near16(g, obj16(g, 0x3Cu) + OBJ_Y);
    set_obj16(g, OBJ_Y, y);
    uint8_t value_3 = near8(g, obj16(g, 0x3Cu) + OBJ_ATTR) & 0xF9u;
    uint8_t value = 0u;
    if ((near8(g, obj16(g, 0x3Cu) + OBJ_ATTR) & 8u) == 0u) {
        value = value_3;
    } else {
        uint8_t value_2 = value_3 | obj8(g, 0x38u);
        value = value_2;
    }
    set_obj8(g, OBJ_ATTR, value);
    uint8_t index = 0u;
    if (near8(g, obj16(g, 0x3Cu) + OBJ_STATE) != 4u) {
        if (near8(g, obj16(g, 0x3Cu) + 0x36u) == obj8(g, 0x34u)) {
            index = (uint8_t)g->y;
        } else {
            set_obj8(g, 0x34u, near8(g, obj16(g, 0x3Cu) + 0x36u));
            g->a = (high_byte(y) << 8) | near8(g, obj16(g, 0x3Cu) + 0x36u);
            set_anim(g);
            index = (uint8_t)g->y;
        }
    } else {
        set_obj8(g, OBJ_STATE, near8(g, obj16(g, 0x3Cu) + OBJ_STATE));
        set_obj8(g, OBJ_SUB_STATE, 0u);
        add_ram8(g, WRAM_WEAPON_SWITCH_OFF, 1);
        add_ram8(g, WRAM_PAUSE_OFF, 1);
        clear_shots_keep_switch_lock(g);
        start_anim(g, 0x11u);
        index = (uint8_t)g->y;
    }
    draw_on_screen(g);
    g->y = index;
    step_anim(g);
}

ROUTINE(vile_jump_off) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: vile_jump_off_begin(g); break;
    case 2u: vile_jump_off_fall(g); break;
    case 4u: vile_jump_off_land(g); break;
    case 6u: vile_jump_off_change_sprites(g); break;
    case 8u: vile_jump_off_pause(g); break;
    case 0x0Au: vile_jump_off_wait_for_load(g); break;
    default: break;
    }
}

ROUTINE(vile_jump_off_begin) {
    object_face_player(g);
    uint8_t value = 0u;
    if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
        value = 1u;
    } else {
        value = 0xFFu;
    }
    set_obj8(g, OBJ_X_SPEED + 1u, value);
    set_obj8(g, OBJ_X_SPEED, 0u);
    set_obj8(g, OBJ_Y_SPEED, 0u);
    set_obj8(g, OBJ_Y_SPEED + 1u, 6u);
    set_obj8(g, OBJ_Y_ACCEL, 0x40u);
    set_obj8(g, OBJ_SUB_STATE, 2u);
    start_anim(g, 0x11u);
    draw_on_screen(g);
    step_anim(g);
}

ROUTINE(vile_jump_off_fall) {
    move_brake_both(g);
    collide_terrain(g);
    uint8_t index = 0u;
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 4u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, OBJ_SUB_STATE, 4u);
        start_anim(g, 0x12u);
        index = (uint8_t)g->y;
    }
    draw_on_screen(g);
    g->y = index;
    step_anim(g);
}

ROUTINE(vile_jump_off_land) {
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        draw_on_screen(g);
        step_anim(g);
        return;
    }
    set_obj8(g, OBJ_SUB_STATE, 6u);
    draw_on_screen(g);
}

ROUTINE(vile_jump_off_change_sprites) {
    set_obj16(g, OBJ_TILE_SET, (uint16_t)VILE_JUMP_OFF_FRAME_TILES);
    set_obj8(g, OBJ_TILE_BASE, 0u);
    set_obj8(g, OBJ_SPRITE_SET, 0x76u);
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xF8u);
    set_obj8(g, OBJ_SUB_STATE, 8u);
    g->a = (high_byte((uint16_t)VILE_JUMP_OFF_FRAME_TILES) << 8) | 0u;
    set_anim(g);
    draw_on_screen(g);
    step_anim(g);
    load_frame_tiles(g);
    set_obj8(g, OBJ_TILE_BASE, 0x30u);
    set_obj8(g, 0x39u, 0x3Cu);
}

ROUTINE(vile_jump_off_pause) {
    add_obj8(g, 0x39u, -1);
    if (obj8(g, 0x39u) == 0u) {
        set_obj8(g, OBJ_SUB_STATE, 0x0Au);
        set_ram8(g, WRAM_SECTION_DATA, 7u);
        start_load_section_sprites_long(g);
    }
    draw_on_screen(g);
}

ROUTINE(vile_jump_off_wait_for_load) {
    if (ram8(g, WRAM_GAME_SUB_STEP + 6u) == 0u) {
        set_obj8(g, OBJ_STATE, 0u);
        set_obj8(g, OBJ_SUB_STATE, 0u);
        set_obj8(g, OBJ_STEP, 0u);
        set_obj8(g, OBJ_PARAM, 2u);
    }
    draw_on_screen(g);
}

ROUTINE(vile_on_foot) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: vile_start(g); break;
    case 2u: vile_run(g); break;
    case 4u: vile_defeat(g); break;
    case 6u: vile_caught(g); break;
    case 8u: vile_resume(g); break;
    case 0x0Au: vile_stunned(g); break;
    default: break;
    }
}

ROUTINE(vile_caught) {
    if ((obj8(g, 0x33u) & 0x80u) == 0u) {
        add_obj8(g, OBJ_INVULNERABLE, -1);
    }
    run_gravity_well_catch(g);
}

ROUTINE(vile_resume) {
    set_obj8(g, OBJ_STATE, 2u);
    vile_run(g);
}

ROUTINE(vile_stunned) {
    run_enemy_stun_undrawn(g);
    vile_run(g);
}

ROUTINE(vile_start) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: vile_start_place(g); break;
    case 2u: vile_start_fill_health(g); break;
    default: break;
    }
}

ROUTINE(vile_start_place) {
    if (ram8(g, WRAM_STAGE) == 9u) {
        if (ram8(g, WRAM_GAME_SUB_STEP + 6u) != 0u) {
            return;
        }
        reload_weapon_tiles_long(g);
        set_ram8(g, WRAM_WEAPON_SWITCH_OFF, 0u);
        set_ram8(g, WRAM_PAUSE_OFF, 0u);
    }
    init_object(g);
    set_ram8(g, WRAM_SCENE_VARS + 4u, obj8(g, OBJ_WEAKNESS));
    set_ram8(g, 0x1CD91u, 0u);
    set_obj8(g, OBJ_STATE, 0u);
    set_obj8(g, OBJ_SUB_STATE, 2u);
    set_obj8(g, OBJ_LAYER, 6u);
    set_obj8(g, OBJ_TILE_BASE, 0u);
    set_obj8(g, OBJ_GROUP, 0u);
    set_obj8(g, OBJ_ATTR, 0x29u);
    set_obj8(g, 0x38u, 0x29u);
    object_face_player(g);
    set_obj16(g, OBJ_HITBOX, (uint16_t)VILE_RIDING_START_DATA);
    set_obj16(g, OBJ_TILE_SET, (uint16_t)VILE_FRAME_TILES);
    set_ram16(g, WRAM_BOSS_OBJECT, g->dp);
    set_obj8(g, OBJ_HEALTH, 0u);
    set_obj8(g, 0x39u, 2u);
    set_obj8(g, 0x37u, 0u);
    g->a = (high_byte(g->dp) << 8) | 0u;
    set_anim(g);
    draw_on_screen(g);
    step_anim(g);
    load_frame_tiles(g);
}

ROUTINE(vile_start_fill_health) {
    add_obj8(g, 0x39u, -1);
    if (obj8(g, 0x39u) == 0u) {
        set_obj8(g, 0x39u, 2u);
        if ((obj8(g, OBJ_HEALTH) & 0x7Fu) == 0x20u) {
            set_obj8(g, OBJ_STATE, 2u);
            set_obj8(g, OBJ_SUB_STATE, 0u);
            set_obj8(g, OBJ_STEP, 0u);
            player_end_scene_wait(g);
        } else {
            set_obj8(g, OBJ_HEALTH, ((obj8(g, OBJ_HEALTH) & 0x7Fu) + 1u) | 0x80u);
            play_sound_centred(g, 0x15u);
        }
    }
    draw_on_screen(g);
    step_anim(g);
    load_frame_tiles(g);
}

ROUTINE(vile_run) {
    end_if_player_dead(g);
    blink_boss_after_hit(g);
    uint8_t index = 0u;
    if (ram8(g, WRAM_STAGE) != 9u) {
        switch (obj8(g, OBJ_SUB_STATE)) {
        case 0u: vile_leap(g); break;
        case 2u: vile_hover_volley(g); break;
        case 4u: vile_wait(g); break;
        case 6u: vile_hover_capture_shot(g); break;
        case 8u: vile_grab(g); break;
        default: break;
        }
        index = (uint8_t)g->y;
    } else {
        switch (obj8(g, OBJ_SUB_STATE)) {
        case 0u:
        case 6u: vile_leap(g); break;
        case 2u:
        case 8u: vile_hover_volley(g); break;
        case 4u:
        case 0x0Au: vile_wait(g); break;
        case 0x0Cu: vile_hover_capture_shot(g); break;
        case 0x0Eu: vile_grab(g); break;
        default: break;
        }
        index = (uint8_t)g->y;
    }
    g->y = index;
    take_shot_hits(g);
    uint16_t second = g->y;
    uint8_t index_2 = 0u;
    if (!g->n) {
        if (!g->z) {
            play_sound_here(g, 0x21u);
            set_obj8(g, 0x37u, 0x3Cu);
            set_obj8(g, OBJ_WEAKNESS, 1u);
            set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xF1u);
            index_2 = second;
        } else if (obj8(g, OBJ_HEALTH) == 0u) {
            if (ram8(g, WRAM_HIT_SHOT_TYPE) != 0x0Au && ram8(g, WRAM_HIT_SHOT_TYPE) != 0x13u && ram8(g, WRAM_HIT_SHOT_TYPE) != 0x0Bu && ram8(g, WRAM_HIT_SHOT_TYPE) != 0x14u && ram8(g, WRAM_HIT_SHOT_TYPE) != 0x1Cu) {
                set_obj8(g, 0x3Cu, 0u);
            } else {
                add_obj8(g, 0x3Cu, 1);
            }
            set_obj8(g, OBJ_STATE, 4u);
            set_obj8(g, OBJ_SUB_STATE, 0u);
            set_obj8(g, OBJ_STEP, 0u);
            set_obj8(g, 0x3Au, 0u);
            set_obj8(g, 0x34u, 0u);
            set_obj16(g, OBJ_X_SPEED, 0u);
            set_obj16(g, OBJ_Y_SPEED, 0u);
            set_a8(g, 0xF6u);
            g->y = 1u;
            sound_queue_long(g);
            player_enter_door(g);
            index_2 = 1u;
        } else {
            hurt_player_on_touch(g);
            index_2 = (uint8_t)g->y;
        }
        set_ram8(g, WRAM_SCENE_VARS + 1u, obj8(g, OBJ_STATE));
        set_ram8(g, WRAM_SCENE_VARS + 2u, obj8(g, OBJ_SUB_STATE));
        set_ram8(g, WRAM_SCENE_VARS + 3u, obj8(g, OBJ_STEP));
        draw_on_screen(g);
        g->y = index_2;
        step_anim(g);
        load_frame_tiles(g);
        return;
    }
    if (ram8(g, WRAM_HIT_SHOT_TYPE) != 0x0Au && ram8(g, WRAM_HIT_SHOT_TYPE) != 0x13u && ram8(g, WRAM_HIT_SHOT_TYPE) != 0x0Bu && ram8(g, WRAM_HIT_SHOT_TYPE) != 0x14u && ram8(g, WRAM_HIT_SHOT_TYPE) != 0x1Cu) {
        set_obj8(g, 0x3Cu, 0u);
    } else {
        add_obj8(g, 0x3Cu, 1);
    }
    set_obj8(g, OBJ_STATE, 4u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
    set_obj8(g, 0x3Au, 0u);
    set_obj8(g, 0x34u, 0u);
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_a8(g, 0xF6u);
    g->y = 1u;
    sound_queue_long(g);
    player_enter_door(g);
    index_2 = 1u;
    set_ram8(g, WRAM_SCENE_VARS + 1u, obj8(g, OBJ_STATE));
    set_ram8(g, WRAM_SCENE_VARS + 2u, obj8(g, OBJ_SUB_STATE));
    set_ram8(g, WRAM_SCENE_VARS + 3u, obj8(g, OBJ_STEP));
    draw_on_screen(g);
    g->y = index_2;
    step_anim(g);
    load_frame_tiles(g);
}

ROUTINE(vile_leap) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: vile_leap_begin(g); break;
    case 2u: vile_leap_take_off(g); break;
    case 4u: vile_leap_rise(g); break;
    case 6u: vile_leap_fall(g); break;
    case 8u: vile_leap_land(g); break;
    default: break;
    }
}

ROUTINE(vile_leap_begin) {
    object_face_player(g);
    set_obj8(g, OBJ_STEP, 2u);
    uint8_t value = 0u;
    if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
        value = 0xFDu;
    } else {
        value = 3u;
    }
    set_obj8(g, OBJ_X_SPEED + 1u, value);
    set_obj8(g, OBJ_X_SPEED, 0u);
    set_obj8(g, OBJ_Y_SPEED, 0u);
    set_obj8(g, OBJ_Y_SPEED + 1u, 7u);
    set_obj8(g, OBJ_Y_ACCEL, 0x40u);
    set_obj8(g, 0x3Bu, 0u);
    start_anim(g, 2u);
}

ROUTINE(vile_leap_take_off) {
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, OBJ_FLOOR_SNAP_OFF, 1u);
        set_obj8(g, OBJ_STEP, 4u);
        start_anim(g, 3u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(vile_leap_rise) {
    move_brake_both(g);
    collide_terrain(g);
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 3u) != 0u) {
        set_obj8(g, OBJ_X_SPEED, 0u);
        set_obj8(g, OBJ_X_SPEED + 1u, 0u);
    }
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, OBJ_STEP, 6u);
        vile_spawn_flame_bomb(g);
        start_anim(g, 4u);
        uint16_t second = g->y;
        play_sound_centred(g, 0x58u);
        index = second;
    }
    g->y = index;
}

ROUTINE(vile_leap_fall) {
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
        set_obj8(g, OBJ_STEP, 8u);
        set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0u);
        start_anim(g, 8u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(vile_leap_land) {
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        if (ram8(g, WRAM_STAGE) != 9u) {
            random(g);
            if (((uint8_t)g->a & 1u) != 0u) {
                set_obj8(g, 0x36u, 6u);
                set_obj8(g, OBJ_SUB_STATE, 4u);
                set_obj8(g, 0x39u, 0x1Eu);
                object_face_player(g);
                start_anim(g, 0u);
                index = (uint8_t)g->y;
                g->y = index;
                return;
            }
        }
        set_obj8(g, 0x36u, 2u);
        set_obj8(g, OBJ_SUB_STATE, 4u);
        set_obj8(g, 0x39u, 0x1Eu);
        object_face_player(g);
        start_anim(g, 0u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(vile_hover_volley) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: vile_hover_begin(g); break;
    case 2u: vile_hover_rise(g); break;
    case 4u: vile_hover_volley_begin(g); break;
    case 6u: vile_hover_volley_fire(g); break;
    case 8u: vile_hover_fall(g); break;
    case 0x0Au: vile_hover_land(g); break;
    default: break;
    }
}

ROUTINE(vile_hover_volley_begin) {
    set_obj8(g, OBJ_STEP, 6u);
    set_obj8(g, 0x3Au, 5u);
    set_obj8(g, 0x3Bu, 0u);
    start_anim(g, 7u);
}

ROUTINE(vile_hover_volley_fire) {
    uint8_t index = 0u;
    if (obj8(g, 0x3Bu) != 0u) {
        index = (uint8_t)g->y;
    } else if ((obj8(g, OBJ_FRAME_FLAGS) & 0x40u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        add_obj8(g, 0x3Bu, 1);
        vile_spawn_aimed_shot(g);
        vile_spawn_muzzle_smoke(g);
        uint16_t second = g->y;
        play_sound_centred(g, 0x70u);
        index = second;
    }
    uint8_t index_2 = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        index_2 = index;
    } else {
        start_anim(g, 7u);
        set_obj8(g, 0x3Bu, 0u);
        add_obj8(g, 0x3Au, -1);
        if ((obj8(g, 0x3Au) & 0x80u) == 0u) {
            index_2 = (uint8_t)g->y;
        } else {
            set_obj8(g, OBJ_STEP, 8u);
            set_obj16(g, OBJ_X_SPEED, 0u);
            set_obj16(g, OBJ_Y_SPEED, 0u);
            start_anim(g, 2u);
            index_2 = (uint8_t)g->y;
        }
    }
    g->y = index_2;
}

ROUTINE(vile_hover_fall) {
    move_brake_both(g);
    collide_terrain(g);
    uint8_t index = 0u;
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 4u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, OBJ_STEP, 0x0Au);
        set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0u);
        start_anim(g, 8u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(vile_hover_land) {
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        object_face_player(g);
        if (ram8(g, WRAM_STAGE) != 9u && ram8(g, 0x1CD91u) != 0u) {
            set_obj8(g, OBJ_SUB_STATE, 8u);
            set_obj8(g, OBJ_STEP, 0u);
        } else {
            set_obj8(g, 0x36u, 0u);
            set_obj8(g, OBJ_STEP, 0u);
            set_obj8(g, OBJ_SUB_STATE, 4u);
            set_obj8(g, 0x39u, 0x1Eu);
        }
        start_anim(g, 0u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(vile_wait) {
    add_obj8(g, 0x39u, -1);
    if (obj8(g, 0x39u) == 0u) {
        set_obj8(g, OBJ_SUB_STATE, obj8(g, 0x36u));
        set_obj8(g, OBJ_STEP, 0u);
    }
}

ROUTINE(vile_hover_begin) {
    object_face_player(g);
    set_obj8(g, OBJ_STEP, 2u);
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 1u);
    start_anim(g, 5u);
    vile_hover_rise(g);
}

ROUTINE(vile_hover_rise) {
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u) {
        add_obj8(g, OBJ_Y, -1);
        add_obj8(g, OBJ_Y, -1);
        if ((uint16_t)(ram16(g, WRAM_CAMERA_Y) + 0x0040u) >= obj16(g, OBJ_Y)) {
            add_obj8(g, OBJ_STEP, 1);
            add_obj8(g, OBJ_STEP, 1);
        }
    }
}

ROUTINE(vile_hover_capture_shot) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: vile_hover_begin(g); break;
    case 2u: vile_hover_rise(g); break;
    case 4u: vile_hover_capture_shot_begin(g); break;
    case 6u: vile_hover_capture_shot_fire(g); break;
    case 8u: vile_hover_fall(g); break;
    case 0x0Au: vile_hover_land(g); break;
    default: break;
    }
}

ROUTINE(vile_hover_capture_shot_begin) {
    set_obj8(g, OBJ_STEP, 6u);
    set_obj8(g, 0x3Bu, 0u);
    start_anim(g, 6u);
}

ROUTINE(vile_hover_capture_shot_fire) {
    uint16_t second = g->y;
    if (obj8(g, 0x3Bu) == 0u && (obj8(g, OBJ_FRAME_FLAGS) & 0x40u) != 0u) {
        add_obj8(g, 0x3Bu, 1);
        vile_spawn_capture_shot(g);
        play_sound_centred(g, 0x5Au);
    }
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        index = second;
    } else {
        set_obj8(g, OBJ_STEP, 8u);
        set_obj16(g, OBJ_X_SPEED, 0u);
        set_obj16(g, OBJ_Y_SPEED, 0u);
        start_anim(g, 2u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(vile_grab) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: vile_grab_begin(g); break;
    case 2u: vile_grab_dash(g); break;
    case 4u: vile_grab_lift(g); break;
    case 6u: vile_grab_hold(g); break;
    default: break;
    }
}

ROUTINE(vile_grab_begin) {
    object_face_player(g);
    uint8_t value = 0u;
    if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
        value = 0xFCu;
    } else {
        value = 4u;
    }
    set_obj8(g, OBJ_X_SPEED + 1u, value);
    set_obj8(g, OBJ_X_SPEED, 0u);
    set_obj8(g, OBJ_STEP, 2u);
    start_anim(g, 9u);
}

ROUTINE(vile_grab_dash) {
    vile_spawn_dash_smoke(g);
    move_object_x(g);
    collide_terrain(g);
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 3u) != 0u) {
        set_obj8(g, 0x36u, 0u);
        set_obj8(g, OBJ_STEP, 0u);
        set_obj8(g, OBJ_SUB_STATE, 4u);
        set_obj8(g, 0x39u, 0x1Eu);
        start_anim(g, 0u);
        return;
    }
    g->y = 0x0020u;
    check_player_near_x(g);
    uint8_t index = 0u;
    if (g->c) {
        index = 0x20u;
    } else {
        g->y = 0x0018u;
        check_player_near_y(g);
        if (g->c) {
            index = 0x18u;
        } else if (ram8(g, WRAM_PLAYER_HURT_OFF) != 0u) {
            index = 0x18u;
        } else {
            set_obj8(g, OBJ_STEP, 4u);
            start_anim(g, 0x0Au);
            index = (uint8_t)g->y;
        }
    }
    g->y = index;
}

ROUTINE(vile_grab_lift) {
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        if (ram8(g, WRAM_PLAYER_SUB_STATE) == 0x1Eu) {
            player_end_scene_wait(g);
        }
        vile_grab_place_player(g);
        player_held_by_boss(g);
        damage_player(g);
        set_obj8(g, OBJ_STEP, 6u);
        set_obj8(g, 0x39u, 0x3Cu);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(vile_grab_hold) {
    uint16_t second = g->y;
    uint8_t index = 0u;
    if (obj8(g, 0x39u) == 0u) {
        if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
            index = (uint8_t)g->y;
        } else {
            set_obj8(g, 0x36u, 0u);
            set_obj8(g, OBJ_STEP, 0u);
            set_obj8(g, OBJ_SUB_STATE, 4u);
            set_obj8(g, 0x39u, 0x1Eu);
            start_anim(g, 0u);
            index = (uint8_t)g->y;
        }
    } else {
        vile_grab_place_player(g);
        add_obj8(g, 0x39u, -1);
        if (obj8(g, 0x39u) == 0u) {
            damage_player(g);
            player_release_grab(g);
            start_anim(g, 0x0Bu);
            return;
        }
        index = second;
    }
    g->y = index;
}

ROUTINE(vile_grab_place_player) {
    uint16_t value = 0u;
    if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
        value = 0xFFEEu;
    } else {
        value = 0x0012u;
    }
    set_ram16(g, WRAM_PLAYER_X, value + obj16(g, OBJ_X));
    set_ram16(g, WRAM_PLAYER_Y, obj16(g, OBJ_Y) - 0x0018u);
    g->a = ram16(g, WRAM_PLAYER_Y);
}

ROUTINE(vile_defeat) {
    if (obj8(g, 0x3Cu) == 0u && ram8(g, WRAM_STAGE) == 9u) {
        g->x = obj8(g, 0x3Au);
        switch (obj8(g, 0x3Au)) {
        case 0u:
        case 0x0Eu: vile_defeat_fall(g); break;
        case 2u: vile_retreat_pause(g); break;
        case 4u: vile_retreat_wait(g); break;
        case 6u: beam_out_as_two_images_begin(g); break;
        case 8u: beam_out_as_two_images(g); break;
        case 0x0Au: vile_open_factory_exit(g); break;
        case 0x0Cu:
        case 0x1Au: vile_defeat_wait_for_load(g); break;
        case 0x10u: vile_defeat_open_message(g); break;
        case 0x12u: vile_defeat_talk(g); break;
        case 0x14u: vile_mark_destroyed(g); break;
        case 0x16u: vile_defeat_explode(g); break;
        case 0x18u: vile_defeat_end(g); break;
        default: break;
        }
        return;
    }
    g->x = obj8(g, 0x3Au);
    switch (obj8(g, 0x3Au)) {
    case 0u: vile_defeat_fall(g); break;
    case 2u: vile_defeat_open_message(g); break;
    case 4u: vile_defeat_talk(g); break;
    case 6u: vile_mark_destroyed(g); break;
    case 8u: vile_defeat_explode(g); break;
    case 0x0Au: vile_defeat_end(g); break;
    case 0x0Cu: vile_defeat_wait_for_load(g); break;
    default: break;
    }
}

ROUTINE(vile_defeat_fall) {
    uint8_t index = 0u;
    if (obj8(g, OBJ_FLOOR_SNAP_OFF) != 0u) {
        move_brake_both(g);
        collide_terrain(g);
        if ((obj8(g, OBJ_TERRAIN_TOUCH) & 4u) == 0u) {
            index = (uint8_t)g->y;
            g->y = index;
            draw_on_screen(g);
            return;
        }
        set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0u);
    }
    start_anim(g, 0u);
    uint16_t second = g->y;
    set_obj8(g, 0x39u, 0x1Eu);
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | obj8(g, 0x38u));
    set_ram8(g, WRAM_BOSS_OBJECT, 0u);
    set_ram8(g, WRAM_BOSS_OBJECT + 1u, 0u);
    set_ram8(g, WRAM_PLAYER_FACING, ram8(g, WRAM_PLAYER_FACING) & 0xBFu);
    object_face_player(g);
    set_ram8(g, WRAM_PLAYER_FACING, ((obj8(g, OBJ_ATTR) & 0x40u) ^ 0x40u) | ram8(g, WRAM_PLAYER_FACING));
    set_obj8(g, 0x3Au, 2u);
    index = second;
    g->y = index;
    draw_on_screen(g);
}

ROUTINE(vile_retreat_pause) {
    add_obj8(g, 0x39u, -1);
    if (obj8(g, 0x39u) != 0u) {
        draw_on_screen(g);
        return;
    }
    set_obj8(g, 0x3Au, 4u);
    set_obj8(g, 0x39u, 0x50u);
    vile_retreat_wait(g);
}

ROUTINE(vile_retreat_wait) {
    add_obj8(g, 0x39u, -1);
    if (obj8(g, 0x39u) == 0u) {
        set_obj8(g, 0x3Au, 6u);
    }
    draw_on_screen(g);
}

ROUTINE(vile_defeat_open_message) {
    add_obj8(g, 0x39u, -1);
    if (obj8(g, 0x39u) == 0u) {
        set_obj8(g, 0x3Au, 4u);
        set_ram8(g, WRAM_SCENE_VARS + 3u, 4u);
        set_ram8(g, 8u, 0x1Bu);
        set_a8(g, 0x1Bu);
        open_message_window(g);
    }
    draw_on_screen(g);
}

ROUTINE(vile_defeat_talk) {
    uint8_t index = 0u;
    if ((ram8(g, WRAM_MESSAGE_STATE) & 0x80u) != 0u) {
        set_ram8(g, 0u, 0u);
        set_ram8(g, 1u, 1u);
        set_talking_anim(g);
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, 0x3Au, 6u);
        index = (uint8_t)g->y;
    }
    g->y = index;
    draw_on_screen(g);
}

ROUTINE(vile_mark_destroyed) {
    set_ram8(g, WRAM_FIXED_RED, 0u);
    set_ram8(g, WRAM_FIXED_GREEN, 0u);
    set_ram8(g, WRAM_FIXED_BLUE, 0u);
    if (ram8(g, WRAM_STAGE) == 9u) {
        set_ram8(g, WRAM_RIVALS_BEATEN, ram8(g, WRAM_RIVALS_BEATEN) | 0x10u);
    }
    set_obj8(g, 0x3Au, 8u);
    draw_on_screen(g);
}

ROUTINE(vile_defeat_explode) {
    if (obj8(g, 0x39u) != 0u) {
        add_obj8(g, 0x39u, -1);
        draw_on_screen(g);
        return;
    }
    boss_explode(g);
    if ((obj8(g, 0x34u) & 0x80u) == 0u) {
        return;
    }
    set_obj8(g, 0x3Au, 0x0Au);
    set_obj8(g, 0x39u, 0x1Eu);
}

ROUTINE(vile_defeat_end) {
    add_obj8(g, 0x39u, -1);
    if (obj8(g, 0x39u) != 0u) {
        return;
    }
    if (ram8(g, WRAM_STAGE) != 9u) {
        set_ram8(g, WRAM_FINAL_STAGE, 2u);
        add_ram8(g, WRAM_STAGE_END, 1);
        remove_object(g);
        return;
    }
    g->x = 0x00A0u;
    g->y = 0x001Cu;
    load_palette_set_at(g);
    vile_open_factory_exit(g);
}

ROUTINE(beam_out_as_two_images_begin) {
    set_obj16(g, 0x3Bu, 1u);
    set_obj16(g, OBJ_Y_SPEED, obj16(g, OBJ_Y));
    set_obj8(g, 0x39u, 1u);
    set_obj8(g, 0x3Au, 8u);
    draw_on_screen(g);
}

ROUTINE(beam_out_as_two_images) {
    if ((ram8(g, WRAM_FRAME_COUNTER) & 7u) == 0u) {
        set_obj8(g, 0x39u, obj8(g, 0x39u) << 1);
    }
    if ((ram8(g, WRAM_FRAME_COUNTER) & 1u) == 0u) {
        set_obj16(g, OBJ_Y, obj16(g, OBJ_Y_SPEED) - obj16(g, 0x3Bu));
        if ((uint16_t)(obj16(g, OBJ_Y) + 0x0030u) < ram16(g, WRAM_CAMERA_Y)) {
            set_obj8(g, 0x3Au, 0x0Au);
        }
    } else {
        set_obj16(g, 0x3Bu, obj8(g, 0x39u) + obj16(g, 0x3Bu));
        set_obj16(g, OBJ_Y, obj16(g, 0x3Bu) + obj16(g, OBJ_Y_SPEED));
    }
    draw_on_screen(g);
}

ROUTINE(vile_open_factory_exit) {
    vile_blow_open_factory_wall(g);
    set_ram8(g, WRAM_RIVALS_BEATEN, ram8(g, WRAM_RIVALS_BEATEN) | 0x20u);
    set_ram8(g, WRAM_MESSAGE_FLAGS + 1u, ram8(g, WRAM_MESSAGE_FLAGS + 1u) & 0x7Eu);
    set_ram8(g, WRAM_FREEZE_PALETTE_SCRIPTS, 0u);
    set_obj8(g, 0x3Au, 0x0Cu);
    set_ram8(g, WRAM_SECTION_DATA, 3u);
    start_load_section_sprites_long(g);
}

ROUTINE(vile_defeat_wait_for_load) {
    if (ram8(g, WRAM_GAME_SUB_STEP + 6u) != 0u) {
        return;
    }
    set_a8(g, 0x2Cu);
    sound_play_song_long(g);
    player_end_scene_wait(g);
    remove_object(g);
}

ROUTINE(vile_spawn_muzzle_smoke) {
    set_ram16(g, 0u, 8u);
    set_ram16(g, 2u, 0xFFF0u);
    set_ram16(g, 4u, 0u);
    set_ram16(g, 6u, 0u);
    spawn_moving_smoke(g);
}

ROUTINE(vile_spawn_dash_smoke) {
    if ((ram8(g, WRAM_FRAME_COUNTER) & 3u) == 0u) {
        set_ram16(g, 0u, 0x0018u);
        set_ram16(g, 2u, 0x0018u);
        set_ram16(g, 4u, 0u);
        set_ram16(g, 6u, 0x00C0u);
        spawn_moving_smoke(g);
    }
}

ROUTINE(vile_spawn_flame_bomb) {
    find_enemy_shot_slot(g);
    uint16_t slot = g->x;
    if (g->z) {
        vile_init_shot(g);
        set_near8(g, slot + OBJ_PARAM, 2u);
    }
}

ROUTINE(vile_spawn_aimed_shot) {
    uint16_t second = g->y;
    find_enemy_shot_slot(g);
    uint16_t slot = g->x;
    if (g->z) {
        vile_init_shot(g);
        set_near8(g, slot + OBJ_PARAM, 4u);
    }
    g->y = (uint8_t)second;
}

ROUTINE(vile_spawn_capture_shot) {
    uint16_t second = g->y;
    find_enemy_shot_slot(g);
    uint16_t slot = g->x;
    if (g->z) {
        vile_init_shot(g);
        set_near8(g, slot + OBJ_PARAM, 6u);
    }
    g->y = (uint8_t)second;
}

ROUTINE(vile_init_shot) {
    set_near8(g, g->x, near8(g, g->x) + 1u);
    set_near8(g, g->x + OBJ_TYPE, 0x2Bu);
    set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET) + 1u);
    set_near8(g, g->x + OBJ_ATTR, (obj8(g, OBJ_ATTR) | obj8(g, 0x38u)) + 2u);
    set_near16(g, g->x + 0x3Cu, g->dp);
    g->a = g->dp;
}

ROUTINE(vile_blow_open_factory_wall) {
    play_sound_centred(g, 0x23u);
    set_ram16(g, 0u, 0x08F8u);
    set_ram16(g, 2u, 0x0230u);
    set_ram16(g, 4u, 0x0508u);
    spawn_effect_at(g);
    set_ram16(g, 2u, 0x0240u);
    spawn_effect_at(g);
    set_ram16(g, 2u, 0x0250u);
    spawn_effect_at(g);
    set_obj8(g, 0x39u, 5u);
    do {
        set_ram16(g, 8u, rom16(g, VILE_BLOW_OPEN_FACTORY_WALL_DATA + (uint8_t)(obj8(g, 0x39u) << 1)));
        set_ram16(g, 0u, rom16(g, VILE_BLOW_OPEN_FACTORY_WALL_DATA_2 + (uint8_t)(obj8(g, 0x39u) << 1)));
        set_ram16(g, 2u, rom16(g, VILE_BLOW_OPEN_FACTORY_WALL_DATA_3 + (uint8_t)(obj8(g, 0x39u) << 1)));
        set_block_long(g);
        redraw_front_block_long(g);
        add_obj8(g, 0x39u, -1);
    } while ((obj8(g, 0x39u) & 0x80u) == 0u);
}
