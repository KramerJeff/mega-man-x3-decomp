#include "helpers.h"

ROUTINE(update_zero_scene) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: zero_opening(g); break;
    case 2u: x_captured(g); break;
    case 4u: x_freed(g); break;
    case 6u: zero_opening_end(g); break;
    case 8u: zero_wrecked_in_lab(g); break;
    case 0x0Au: zero_in_lab(g); break;
    case 0x0Cu: zero_stops_ceiling(g); break;
    case 0x0Eu: zero_lost(g); break;
    case 0x10u: zero_splits_up(g); break;
    case 0x12u: sigma_end_rescue(g); break;
    case 0x14u: ending_zero_stand(g); break;
    case 0x16u: credits_zero_run(g); break;
    default: break;
    }
}

ROUTINE(zero_opening) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: zero_opening_start(g); break;
    case 2u: zero_opening_jump_in(g); break;
    case 4u: zero_opening_ride(g); break;
    case 6u: zero_opening_leap(g); break;
    case 8u: zero_opening_slash(g); break;
    case 0x0Au: zero_opening_land(g); break;
    case 0x0Cu: zero_opening_talk(g); break;
    case 0x0Eu: zero_scene_wait_message(g); break;
    case 0x10u: zero_scene_wait_to_leave(g); break;
    case 0x12u: zero_scene_beam_up_begin(g); break;
    case 0x14u: zero_scene_beam_up(g); break;
    case 0x16u: zero_scene_remove(g); break;
    default: break;
    }
}

ROUTINE(zero_opening_start) {
    add_obj8(g, OBJ_SUB_STATE, 1);
    add_obj8(g, OBJ_SUB_STATE, 1);
    set_obj8(g, OBJ_TILE_BASE, 0x30u);
    zero_scene_use_main_look(g);
    start_anim(g, 0x52u);
    load_frame_tiles(g);
    set_obj8(g, OBJ_ATTR, 0x3Cu);
    g->x = 0x0050u;
    g->y = 0x00D0u;
    load_palette_set_at(g);
    g->x = 0x0070u;
    g->y = 0x00D2u;
    load_palette_set_at(g);
    set_obj16(g, OBJ_X, ram16(g, WRAM_CAMERA_X) + 0x0100u);
    set_obj16(g, OBJ_Y, ram16(g, WRAM_CAMERA_Y) + 0x00E0u);
    set_obj16(g, OBJ_Y_SPEED, 0x0700u);
    set_obj16(g, OBJ_X_SPEED, 0xFF00u);
    set_obj16(g, OBJ_Y_ACCEL, 0x0040u);
    g->y = (uint8_t)g->y;
}

ROUTINE(zero_opening_jump_in) {
    uint16_t second = g->y;
    move_brake_both(g);
    uint8_t index = 0u;
    if ((obj8(g, OBJ_Y_SPEED + 1u) & 0x80u) == 0u) {
        index = second;
    } else if ((int16_t)(obj16(g, OBJ_Y) - 0x0178u) < 0) {
        index = second;
    } else {
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_obj8(g, OBJ_SUB_STATE, 1);
        g->a = (obj8(g, OBJ_Y + 1u) << 8) | 0x6Fu;
        set_anim(g);
        load_frame_tiles(g);
        index = (uint8_t)g->y;
    }
    g->y = index;
    draw_on_screen(g);
}

ROUTINE(zero_opening_ride) {
    set_obj16(g, OBJ_X, near16(g, ram16(g, WRAM_SCENE_VARS + 4u) + OBJ_X) + 0x0018u);
    set_obj16(g, OBJ_Y, near16(g, ram16(g, WRAM_SCENE_VARS + 4u) + OBJ_Y));
    if ((int16_t)(ram16(g, WRAM_CAMERA_X) - 0x09D0u) < 0) {
        g->y = (uint8_t)g->y;
        zero_scene_step_anim(g);
        return;
    }
    set_obj16(g, OBJ_X_SPEED, 0x0600u);
    set_obj16(g, OBJ_Y_SPEED, 0x0380u);
    add_obj8(g, OBJ_SUB_STATE, 1);
    add_obj8(g, OBJ_SUB_STATE, 1);
    g->a = 0x0372u;
    zero_scene_set_anim(g);
}

ROUTINE(zero_opening_leap) {
    move_brake_both(g);
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        zero_scene_step_anim(g);
        return;
    }
    add_obj8(g, OBJ_SUB_STATE, 1);
    add_obj8(g, OBJ_SUB_STATE, 1);
    set_obj8(g, OBJ_X_SPEED, 0u);
    set_obj8(g, OBJ_X_SPEED + 1u, 0u);
    zero_scene_use_other_look(g);
    set_a8(g, 0x0Eu);
    zero_scene_set_anim(g);
}

ROUTINE(zero_opening_slash) {
    uint16_t second = g->y;
    move_brake_both(g);
    zero_scene_limit_fall_speed(g);
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u) {
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_obj8(g, OBJ_SUB_STATE, 1);
        zero_scene_use_main_look(g);
        set_a8(g, 0x55u);
        zero_scene_set_anim(g);
        return;
    }
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x40u) != 0u) {
        find_shot_slot(g);
        if (g->z) {
            set_near8(g, g->x, near8(g, g->x) + 1u);
            set_near8(g, g->x + OBJ_TYPE, 2u);
            set_near8(g, g->x + OBJ_PARAM, 0x82u);
            set_near8(g, g->x + OBJ_TILE_BASE, 0x28u);
            set_near8(g, g->x + OBJ_ATTR, (obj8(g, OBJ_ATTR) & 0x70u) | 0x0Eu);
            set_near8(g, g->x + 0x3Cu, 7u);
            set_ram8(g, WRAM_PLAYER_MUZZLE, 7u);
            set_near8(g, g->x + OBJ_LAYER, 0u);
        }
    }
    g->y = (uint8_t)second;
    zero_scene_step_anim(g);
}

ROUTINE(zero_opening_land) {
    zero_scene_limit_fall_speed(g);
    move_brake_both(g);
    collide_terrain(g);
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 4u) == 0u) {
        zero_scene_step_anim(g);
        return;
    }
    add_obj8(g, OBJ_SUB_STATE, 1);
    add_obj8(g, OBJ_SUB_STATE, 1);
    set_obj8(g, 0x3Cu, 0x3Cu);
    set_a8(g, 0x50u);
    zero_scene_set_anim(g);
}

ROUTINE(zero_opening_talk) {
    add_obj8(g, 0x3Cu, -1);
    if (obj8(g, 0x3Cu) != 0u) {
        step_anim(g);
        draw_on_screen(g);
        return;
    }
    add_obj8(g, OBJ_SUB_STATE, 1);
    add_obj8(g, OBJ_SUB_STATE, 1);
    set_obj8(g, 0x3Cu, 0x3Cu);
    set_a8(g, 0x30u);
    open_message_window(g);
    set_obj8(g, 0x43u, 0x50u);
    set_a8(g, 0x87u);
    zero_scene_set_anim(g);
}

ROUTINE(zero_scene_wait_to_leave) {
    add_obj8(g, 0x3Cu, -1);
    if (obj8(g, 0x3Cu) != 0u) {
        step_anim(g);
        draw_on_screen(g);
        return;
    }
    add_obj8(g, OBJ_SUB_STATE, 1);
    add_obj8(g, OBJ_SUB_STATE, 1);
    play_sound_centred(g, 0x11u);
    set_a8(g, 0x7Fu);
    zero_scene_set_anim(g);
}

ROUTINE(zero_scene_beam_up_begin) {
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        zero_scene_step_anim(g);
        return;
    }
    add_obj8(g, OBJ_SUB_STATE, 1);
    add_obj8(g, OBJ_SUB_STATE, 1);
    set_obj16(g, OBJ_Y_SPEED, 0x0AA6u);
    play_sound_centred(g, 0x10u);
    g->a = 0x0A7Du;
    zero_scene_set_anim(g);
}

ROUTINE(zero_scene_beam_up) {
    move_object_y(g);
    if (obj8(g, OBJ_VISIBLE) != 0u) {
        draw_on_screen(g);
        return;
    }
    add_obj8(g, OBJ_SUB_STATE, 1);
    add_obj8(g, OBJ_SUB_STATE, 1);
}

ROUTINE(zero_scene_remove) {
    set_obj8(g, OBJ_ACTIVE, 0u);
}

ROUTINE(x_captured) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: x_captured_start(g); break;
    case 2u: x_captured_wait_for_shot(g); break;
    case 4u: x_captured_open_message(g); break;
    case 6u: x_captured_wait_message(g); break;
    case 8u: x_captured_carrier_arrives(g); break;
    case 0x0Au: x_captured_carrier_waits(g); break;
    case 0x0Cu: x_captured_droop(g); break;
    case 0x0Eu: x_captured_lift(g); break;
    case 0x10u: x_captured_fly_off(g); break;
    case 0x12u:
    case 0x16u:
    case 0x1Eu: x_captured_wait(g); break;
    case 0x14u: x_captured_spawn_zero_arrival(g); break;
    case 0x18u: x_captured_switch_to_zero(g); break;
    case 0x1Au: x_captured_load_sprites(g); break;
    case 0x1Cu: x_captured_load_tiles(g); break;
    case 0x20u: x_captured_hand_over(g); break;
    default: break;
    }
}

ROUTINE(x_captured_start) {
    add_obj8(g, OBJ_SUB_STATE, 1);
    add_obj8(g, OBJ_SUB_STATE, 1);
    set_obj8(g, OBJ_TILE_BASE, 0x30u);
    set_obj8(g, OBJ_LAYER, 4u);
    zero_scene_use_x_look(g);
    add_ram8(g, WRAM_WEAPON_SWITCH_OFF, 1);
    add_ram8(g, WRAM_PAUSE_OFF, 1);
    add_ram8(g, WRAM_SCENE_RUNNING, 1);
    set_ram8(g, WRAM_PLAYER_VISIBLE, 0u);
    set_ram8(g, WRAM_PLAYER_BLINK_TIMER, 0u);
    add_obj8(g, OBJ_INVULNERABLE, 1);
    set_obj8(g, OBJ_ATTR, ram8(g, WRAM_PLAYER_ATTR));
    set_obj16(g, OBJ_X, ram16(g, WRAM_PLAYER_X));
    set_obj16(g, OBJ_Y, ram16(g, WRAM_PLAYER_Y));
    uint16_t player_hitbox = ram16(g, WRAM_PLAYER_HITBOX);
    set_obj16(g, OBJ_HITBOX, player_hitbox);
    set_obj8(g, 0x43u, 3u);
    g->a = (high_byte(player_hitbox) << 8) | (uint8_t)(ram8(g, WRAM_PLAYER_LOW_HEALTH_POSE) + 0x50u);
    set_anim(g);
    x_captured_wait_for_shot(g);
}

ROUTINE(x_captured_wait_for_shot) {
    uint16_t second = g->y;
    uint16_t spawn_flag = obj16(g, OBJ_SPAWN_FLAG);
    g->x = spawn_flag;
    check_overlap(g);
    uint16_t index = 0u;
    if (!g->c) {
        index = second;
    } else {
        play_sound_centred(g, 0x0Du);
        set_near8(g, spawn_flag + OBJ_STATE, 4u);
        reset_charge_with_sound(g);
        load_weapon_palette_long(g);
        add_ram8(g, WRAM_PLAYER_CHARGE_OFF, 1);
        set_near8(g, g->x + OBJ_STATE, 4u);
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_obj8(g, OBJ_SUB_STATE, 1);
        set_obj8(g, 0x3Cu, 0x78u);
        zero_scene_use_captured_x_look(g);
        start_anim(g, 0x1Cu);
        uint16_t second_2 = g->y;
        add_obj8(g, 0x3Du, 1);
        add_obj8(g, 0x3Eu, 1);
        find_effect_slot(g);
        if (!g->z) {
            index = second_2;
        } else {
            set_near8(g, g->x, near8(g, g->x) + 1u);
            set_near8(g, g->x + OBJ_TYPE, 0x10u);
            set_near8(g, g->x + OBJ_SUB_STATE, 0x1Eu);
            set_near8(g, g->x + OBJ_STEP, 1u);
            set_near8(g, g->x + OBJ_PARAM, 0x1Cu);
            set_near8(g, g->x + OBJ_ATTR, near8(g, obj16(g, OBJ_Y_ACCEL) + OBJ_ATTR) + 2u);
            set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X));
            set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y));
            set_near16(g, g->x + OBJ_SPAWN_FLAG, 0x0D05u);
            set_obj16(g, 0x3Fu, g->x);
            index = obj16(g, OBJ_Y_ACCEL);
        }
    }
    g->y = index;
    zero_scene_step_anim(g);
}

ROUTINE(x_captured_open_message) {
    x_captured_flicker_cage(g);
    add_obj8(g, 0x3Cu, -1);
    if (obj8(g, 0x3Cu) == 0u) {
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_obj8(g, OBJ_SUB_STATE, 1);
        set_a8(g, 0x31u);
        open_message_window(g);
    }
    zero_scene_step_anim(g);
}

ROUTINE(x_captured_wait_message) {
    uint16_t second = g->y;
    x_captured_flicker_cage(g);
    uint8_t index = 0u;
    if ((ram8(g, WRAM_MESSAGE_STATE) & 0x80u) != 0u) {
        index = second;
    } else {
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_obj8(g, OBJ_SUB_STATE, 1);
        find_effect_slot(g);
        if (g->z) {
            set_near8(g, g->x, near8(g, g->x) + 1u);
            set_near8(g, g->x + OBJ_TYPE, 0x10u);
            set_near8(g, g->x + OBJ_SUB_STATE, 0x1Eu);
            set_near8(g, g->x + OBJ_STEP, 0x1Eu);
            set_near8(g, g->x + OBJ_PARAM, 0x1Au);
            set_near8(g, g->x + OBJ_ATTR, 0x21u);
            set_near16(g, g->x + OBJ_X, ram16(g, WRAM_CAMERA_X) + 0x0100u);
            set_near16(g, g->x + OBJ_Y, ram16(g, WRAM_CAMERA_Y) + 0x0040u);
            set_near16(g, g->x + OBJ_X_SPEED, 0xFC00u);
            set_near16(g, g->x + OBJ_Y_SPEED, 0xFF00u);
            set_near16(g, g->x + OBJ_SPAWN_FLAG, 0x0D06u);
            set_obj16(g, 0x41u, g->x);
        }
        index = second;
    }
    g->y = index;
    zero_scene_step_anim(g);
}

ROUTINE(x_captured_carrier_arrives) {
    x_captured_flicker_cage(g);
    uint16_t own_page = g->dp;
    g->dp = obj16(g, 0x41u);
    move_object(g);
    if (((uint16_t)(ram16(g, WRAM_VEHICLE_X) - obj16(g, OBJ_X)) & 0x8000u) == 0u) {
        set_obj16(g, OBJ_X_SPEED, 0u);
    }
    if ((int16_t)(obj16(g, OBJ_Y) - 0x068Fu) < 0) {
        g->dp = own_page;
        zero_scene_step_anim(g);
        return;
    }
    set_obj16(g, OBJ_Y, 0x068Fu);
    g->dp = own_page;
    add_obj8(g, OBJ_SUB_STATE, 1);
    add_obj8(g, OBJ_SUB_STATE, 1);
    set_obj8(g, 0x3Cu, 0x3Cu);
    zero_scene_step_anim(g);
}

ROUTINE(x_captured_carrier_waits) {
    x_captured_flicker_cage(g);
    add_obj8(g, 0x3Cu, -1);
    if (obj8(g, 0x3Cu) == 0u) {
        set_ram8(g, WRAM_HEALTH_BAR_STATE, 4u);
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_obj8(g, OBJ_SUB_STATE, 1);
        set_obj8(g, 0x3Du, 0u);
        set_near8(g, obj16(g, 0x41u) + OBJ_PARAM, 0x80u);
        set_obj8(g, 0x3Cu, 0x78u);
        set_obj16(g, OBJ_X_SPEED, 0x0300u);
        set_obj16(g, OBJ_Y_SPEED, 0x0200u);
    }
    zero_scene_step_anim(g);
}

ROUTINE(x_captured_droop) {
    x_captured_flicker_cage(g);
    add_obj8(g, 0x3Cu, -1);
    if (obj8(g, 0x3Cu) != 0u) {
        zero_scene_step_anim(g);
        return;
    }
    add_obj8(g, OBJ_SUB_STATE, 1);
    add_obj8(g, OBJ_SUB_STATE, 1);
    zero_scene_use_x_look(g);
    set_a8(g, 0x7Bu);
    zero_scene_set_anim(g);
}

ROUTINE(x_captured_wait) {
    add_obj8(g, 0x3Cu, -1);
    if (obj8(g, 0x3Cu) == 0u) {
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_obj8(g, OBJ_SUB_STATE, 1);
    }
}

ROUTINE(x_captured_lift) {
    x_captured_flicker_cage(g);
    if ((int16_t)(obj16(g, OBJ_Y) - 0x0680u) < 0) {
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_obj8(g, OBJ_SUB_STATE, 1);
    }
    move_object_y(g);
    set_near16(g, obj16(g, 0x3Fu) + OBJ_X, obj16(g, OBJ_X));
    set_near16(g, obj16(g, 0x41u) + OBJ_X, near16(g, obj16(g, 0x3Fu) + OBJ_X));
    set_near16(g, obj16(g, 0x3Fu) + OBJ_Y, obj16(g, OBJ_Y));
    set_near16(g, obj16(g, 0x41u) + OBJ_Y, near16(g, obj16(g, 0x3Fu) + OBJ_Y) - 0x0020u);
    g->y = obj16(g, 0x41u);
    zero_scene_step_anim(g);
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_obj8(g, OBJ_SUB_STATE, 1);
        set_obj8(g, 0x3Eu, 0u);
        set_obj8(g, 0x3Cu, 0xB4u);
        set_near8(g, obj16(g, OBJ_Y_ACCEL) + OBJ_SUB_STATE, near8(g, obj16(g, OBJ_Y_ACCEL) + OBJ_SUB_STATE) + 1u);
        set_near8(g, obj16(g, OBJ_Y_ACCEL) + OBJ_SUB_STATE, near8(g, obj16(g, OBJ_Y_ACCEL) + OBJ_SUB_STATE) + 1u);
    }
}

ROUTINE(x_captured_fly_off) {
    move_object_x(g);
    set_near16(g, obj16(g, 0x3Fu) + OBJ_X, obj16(g, OBJ_X));
    set_near16(g, obj16(g, 0x41u) + OBJ_X, near16(g, obj16(g, 0x3Fu) + OBJ_X));
    set_near16(g, obj16(g, 0x3Fu) + OBJ_Y, obj16(g, OBJ_Y));
    set_near16(g, obj16(g, 0x41u) + OBJ_Y, near16(g, obj16(g, 0x3Fu) + OBJ_Y) - 0x0020u);
    g->y = obj16(g, 0x41u);
    zero_scene_step_anim(g);
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_obj8(g, OBJ_SUB_STATE, 1);
        set_obj8(g, 0x3Eu, 0u);
        set_obj8(g, 0x3Cu, 0xB4u);
        set_near8(g, obj16(g, OBJ_Y_ACCEL) + OBJ_SUB_STATE, near8(g, obj16(g, OBJ_Y_ACCEL) + OBJ_SUB_STATE) + 1u);
        set_near8(g, obj16(g, OBJ_Y_ACCEL) + OBJ_SUB_STATE, near8(g, obj16(g, OBJ_Y_ACCEL) + OBJ_SUB_STATE) + 1u);
    }
}

ROUTINE(x_captured_spawn_zero_arrival) {
    add_obj8(g, OBJ_SUB_STATE, 1);
    add_obj8(g, OBJ_SUB_STATE, 1);
    set_obj8(g, 0x3Cu, 0x9Eu);
    find_enemy_slot(g);
    if (g->z) {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x20u);
        set_near8(g, g->x + OBJ_PARAM, 1u);
        set_near16(g, g->x + OBJ_X, 0x1170u);
        set_near16(g, g->x + OBJ_Y, 0x0606u);
    }
}

ROUTINE(x_captured_switch_to_zero) {
    add_obj8(g, OBJ_SUB_STATE, 1);
    add_obj8(g, OBJ_SUB_STATE, 1);
    g->y = 0x005Cu;
    queue_uploads_long(g);
    g->y = 0x00D0u;
    load_palette_set(g);
    set_obj8(g, 0x3Cu, 0x3Cu);
    set_ram8(g, WRAM_SCENE_RUNNING, 0u);
    add_ram8(g, WRAM_PLAYER_VISIBLE, 1);
    add_ram8(g, WRAM_PLAYER_CHARGE_OFF, -1);
    set_ram8(g, WRAM_PLAYER_CHARACTER, 2u);
    set_ram8(g, WRAM_PLAYER_FLAGS, ram8(g, WRAM_PLAYER_FLAGS) | 2u);
    set_ram8(g, WRAM_PLAYER_SUB_STATE, 4u);
    set_ram8(g, WRAM_PLAYER_STEP, 0u);
    set_ram8(g, WRAM_MAX_HEALTH, 0x1Cu);
    set_ram8(g, WRAM_PLAYER_HEALTH, 0x1Cu);
    set_ram8(g, WRAM_HEALTH_BAR_STATE, 0u);
    set_ram16(g, WRAM_PLAYER_X, 0x1170u);
    set_ram16(g, WRAM_PLAYER_Y, 0x05E0u);
    set_ram16(g, WRAM_PLAYER_HITBOX, (uint16_t)X_CAPTURED_SWITCH_TO_ZERO_PLAYER_HITBOX);
    set_ram8(g, WRAM_PLAYER_TERRAIN_TOUCH, ram8(g, WRAM_PLAYER_TERRAIN_TOUCH) & 0xFBu);
    load_player_palette_long(g);
    player_end_scene(g);
    player_enter_door(g);
}

ROUTINE(x_captured_load_sprites) {
    set_obj8(g, 0x43u, ram8(g, WRAM_SECTION_DATA));
    set_ram8(g, WRAM_SECTION_DATA, 0x0Fu);
    start_load_section_sprites_long(g);
    add_obj8(g, OBJ_SUB_STATE, 1);
    add_obj8(g, OBJ_SUB_STATE, 1);
}

ROUTINE(x_captured_load_tiles) {
    if (ram8(g, WRAM_GAME_SUB_STEP + 6u) == 0u) {
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_obj8(g, OBJ_SUB_STATE, 1);
        set_ram8(g, WRAM_SECTION_DATA + 1u, 1u);
        start_load_section_tiles_long(g);
    }
}

ROUTINE(x_captured_hand_over) {
    if ((ram8(g, WRAM_PLAYER_TERRAIN_TOUCH) & 4u) != 0u) {
        add_ram8(g, WRAM_WEAPON_SWITCH_OFF, -1);
        add_ram8(g, WRAM_PAUSE_OFF, -1);
        set_ram8(g, WRAM_SECTION_DATA, obj8(g, 0x43u));
        set_ram8(g, WRAM_SECTION_DATA + 1u, 0u);
        player_end_scene_wait(g);
        set_obj8(g, OBJ_ACTIVE, 0u);
    }
}

ROUTINE(x_captured_flicker_cage) {
    add_obj8(g, 0x43u, -1);
    if (obj8(g, 0x43u) == 0u) {
        set_obj8(g, 0x43u, 3u);
        set_near8(g, obj16(g, 0x3Fu) + OBJ_STEP, near8(g, obj16(g, 0x3Fu) + OBJ_STEP) ^ 1u);
    }
    g->y = (uint8_t)g->y;
}

ROUTINE(x_freed) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: x_freed_start(g); break;
    case 2u: x_freed_wait_anim(g); break;
    case 4u: x_freed_call_zero_over(g); break;
    case 6u: x_freed_fall(g); break;
    case 8u: x_freed_wait_for_zero(g); break;
    case 0x0Au: x_freed_switch_to_x(g); break;
    case 0x0Cu: x_freed_wait_message(g); break;
    case 0x0Eu: x_freed_zero_leaves(g); break;
    case 0x10u: x_freed_zero_beams_up(g); break;
    default: break;
    }
}

ROUTINE(x_freed_start) {
    add_obj8(g, OBJ_SUB_STATE, 1);
    add_obj8(g, OBJ_SUB_STATE, 1);
    set_obj8(g, OBJ_TILE_BASE, 0x20u);
    set_obj8(g, OBJ_ATTR, ((ram8(g, WRAM_PLAYER_ATTR) & 0x30u) | 1u) | obj8(g, OBJ_ATTR));
    zero_scene_use_x_look(g);
    set_obj8(g, OBJ_X_SPEED, 0u);
    set_obj8(g, OBJ_X_SPEED + 1u, 0u);
    set_obj8(g, OBJ_Y_SPEED, 0u);
    set_obj8(g, OBJ_Y_SPEED + 1u, 0u);
    set_obj8(g, OBJ_Y_ACCEL, 0x40u);
    set_obj8(g, OBJ_X_ACCEL, 0u);
    set_obj8(g, OBJ_HITBOX, 4u);
    set_obj8(g, OBJ_HITBOX + 1u, 0xB4u);
    start_anim(g, 0x7Bu);
    load_frame_tiles_second_page(g);
    draw_on_screen(g);
}

ROUTINE(x_freed_wait_anim) {
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u) {
        index = (uint8_t)g->y;
    } else {
        step_anim(g);
        load_frame_tiles_second_page(g);
        index = (uint8_t)g->y;
    }
    g->y = index;
    draw_on_screen(g);
}

ROUTINE(x_freed_call_zero_over) {
    g->a = ram16(g, WRAM_CAMERA_X) + 0x0050u;
    force_walk_to_x(g);
    reset_charge_with_sound(g);
    load_weapon_palette_long(g);
    add_ram8(g, WRAM_PLAYER_CHARGE_OFF, 1);
    add_obj8(g, OBJ_SUB_STATE, 1);
    add_obj8(g, OBJ_SUB_STATE, 1);
    start_anim(g, 0x57u);
    load_frame_tiles_second_page(g);
    draw_on_screen(g);
}

ROUTINE(x_freed_fall) {
    move_brake_both(g);
    zero_scene_limit_fall_speed(g);
    collide_terrain(g);
    x_freed_check_player_arrived(g);
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 4u) == 0u) {
        draw_on_screen(g);
        return;
    }
    add_obj8(g, OBJ_SUB_STATE, 1);
    add_obj8(g, OBJ_SUB_STATE, 1);
    start_anim(g, 0x50u);
    load_frame_tiles_second_page(g);
    draw_on_screen(g);
}

ROUTINE(x_freed_wait_for_zero) {
    x_freed_check_player_arrived(g);
    if (g->c) {
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_obj8(g, OBJ_SUB_STATE, 1);
    }
    draw_on_screen(g);
}

ROUTINE(x_freed_switch_to_x) {
    uint16_t x = obj16(g, OBJ_X);
    set_obj16(g, OBJ_X, ram16(g, WRAM_PLAYER_X));
    set_ram16(g, WRAM_PLAYER_X, x);
    uint16_t y = obj16(g, OBJ_Y);
    uint16_t player_y = ram16(g, WRAM_PLAYER_Y);
    set_obj16(g, OBJ_Y, player_y);
    set_ram16(g, WRAM_PLAYER_Y, y);
    uint16_t own_page = g->dp;
    g->dp = 0x09D8u;
    set_obj8(g, PLAYER_CHARACTER, 0u);
    set_ram8(g, WRAM_PLAYER_FLAGS, 0u);
    set_obj8(g, PLAYER_HITBOX, 4u);
    set_obj8(g, PLAYER_HITBOX + 1u, 0xB4u);
    set_obj8(g, PLAYER_ATTR, obj8(g, PLAYER_ATTR) & 0xBFu);
    set_obj8(g, PLAYER_FACING, obj8(g, PLAYER_FACING) & 0xBFu);
    g->a = (high_byte(player_y) << 8) | 0x40u;
    g->y = 0x0100u;
    load_palette_set(g);
    zero_scene_use_x_look(g);
    start_anim(g, 0x50u);
    load_frame_tiles(g);
    g->dp = own_page;
    g->a = (((obj8(g, OBJ_ATTR) & 0x0Eu) - 2u) & 0x0Eu) << 3;
    g->x = g->a;
    g->y = 0x00D0u;
    load_palette_set_at(g);
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | 0x40u);
    zero_scene_use_main_look(g);
    start_anim(g, 0x87u);
    load_frame_tiles_second_page(g);
    add_obj8(g, OBJ_SUB_STATE, 1);
    add_obj8(g, OBJ_SUB_STATE, 1);
    set_a8(g, 0x3Bu);
    open_message_window(g);
    set_obj8(g, 0x43u, 0x7Fu);
    draw_on_screen(g);
}

ROUTINE(x_freed_wait_message) {
    if ((ram8(g, WRAM_MESSAGE_STATE) & 0x80u) == 0u) {
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_obj8(g, OBJ_SUB_STATE, 1);
        start_anim(g, obj8(g, 0x43u));
        load_frame_tiles_second_page(g);
        draw_on_screen(g);
        return;
    }
    uint8_t index = 0u;
    if ((ram8(g, WRAM_MESSAGE_PAUSED) != 0u || ram8(g, WRAM_MESSAGE_CUE) != 1u) && obj8(g, OBJ_FRAME_FLAGS) == 0u) {
        index = (uint8_t)g->y;
    } else {
        step_anim(g);
        index = (uint8_t)g->y;
    }
    g->y = index;
    draw_on_screen(g);
}

ROUTINE(x_freed_zero_leaves) {
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        step_anim(g);
        load_frame_tiles_second_page(g);
        draw_on_screen(g);
        return;
    }
    add_obj8(g, OBJ_SUB_STATE, 1);
    add_obj8(g, OBJ_SUB_STATE, 1);
    set_obj16(g, OBJ_Y_SPEED, 0x0AA6u);
    play_sound_centred(g, 0x10u);
    g->a = 0x0A7Du;
    set_anim(g);
    load_frame_tiles_second_page(g);
    draw_on_screen(g);
}

ROUTINE(x_freed_zero_beams_up) {
    move_object_y(g);
    if (obj8(g, OBJ_VISIBLE) != 0u) {
        draw_on_screen(g);
        return;
    }
    set_max_health(g);
    set_ram8(g, WRAM_PLAYER_HEALTH, ram8(g, WRAM_MAX_HEALTH));
    g->y = 0x005Au;
    queue_uploads_long(g);
    add_ram8(g, WRAM_PLAYER_CHARGE_OFF, -1);
    load_player_palette_long(g);
    set_obj8(g, OBJ_ACTIVE, 0u);
    set_a8(g, 0x12u);
    sound_play_song_long(g);
}

ROUTINE(x_freed_nothing) {
    (void)g;
}

ROUTINE(x_freed_check_player_arrived) {
    if ((ram8(g, WRAM_PLAYER_TERRAIN_TOUCH) & 4u) == 0u || ram8(g, WRAM_PLAYER_STEP) != 8u) {
        g->c = false;
        return;
    }
    set_ram8(g, WRAM_PLAYER_ATTR, ram8(g, WRAM_PLAYER_ATTR) | 0x40u);
    g->c = true;
}

ROUTINE(zero_opening_end) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: zero_opening_end_start(g); break;
    case 2u: zero_opening_end_beam_down(g); break;
    case 4u: zero_opening_end_talk(g); break;
    case 6u: zero_scene_wait_message(g); break;
    case 8u: zero_scene_wait_to_leave(g); break;
    case 0x0Au: zero_scene_beam_up_begin(g); break;
    case 0x0Cu: zero_scene_beam_up(g); break;
    case 0x0Eu: zero_opening_end_finish(g); break;
    default: break;
    }
}

ROUTINE(zero_opening_end_start) {
    zero_scene_use_main_look(g);
    zero_scene_load_palettes_and_set_up(g);
    set_obj8(g, 0x3Cu, 7u);
    set_obj16(g, OBJ_ATTR, obj16(g, OBJ_ATTR) & 0xFFBFu);
    uint16_t value = 0u;
    if ((int16_t)((ram16(g, WRAM_PLAYER_X) - ram16(g, WRAM_CAMERA_X)) - 0x0080u) < 0) {
        value = 0x0030u;
    } else {
        set_obj16(g, OBJ_ATTR, obj16(g, OBJ_ATTR) | 0x0040u);
        value = 0xFFD0u;
    }
    set_obj16(g, OBJ_X, value + ram16(g, WRAM_PLAYER_X));
    set_obj16(g, OBJ_Y, ram16(g, WRAM_CAMERA_Y) - 0x0020u);
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0xF55Au);
    play_sound_centred(g, 0x10u);
    g->a = 0xF57Du;
    zero_scene_set_anim(g);
}

ROUTINE(zero_opening_end_beam_down) {
    uint16_t second = g->y;
    move_object(g);
    uint8_t index = 0u;
    if (obj8(g, 0x3Cu) == 0u) {
        collide_terrain(g);
        if ((obj8(g, OBJ_TERRAIN_TOUCH) & 4u) != 0u) {
            add_obj8(g, OBJ_SUB_STATE, 1);
            add_obj8(g, OBJ_SUB_STATE, 1);
            set_a8(g, 0x7Eu);
            zero_scene_set_anim(g);
            return;
        }
        index = (uint8_t)g->y;
    } else {
        add_obj8(g, 0x3Cu, -1);
        index = second;
    }
    g->y = index;
    zero_scene_step_anim(g);
}

ROUTINE(zero_opening_end_talk) {
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        zero_scene_step_anim(g);
        return;
    }
    add_obj8(g, OBJ_SUB_STATE, 1);
    add_obj8(g, OBJ_SUB_STATE, 1);
    set_ram8(g, WRAM_PLAYER_FACING, ram8(g, WRAM_PLAYER_FACING) & 0xBFu);
    set_ram8(g, WRAM_PLAYER_FACING, ram8(g, WRAM_PLAYER_FACING) | ((obj8(g, OBJ_ATTR) & 0x40u) ^ 0x40u));
    set_obj8(g, 0x43u, 0x50u);
    set_obj8(g, 0x3Cu, 0x3Cu);
    set_a8(g, 0x3Cu);
    open_raised_message_window(g);
    set_a8(g, 0x87u);
    zero_scene_set_anim(g);
}

ROUTINE(zero_opening_end_finish) {
    set_ram8(g, WRAM_VEHICLE_ACTIVE, 0u);
    add_ram8(g, WRAM_STAGE_END, 1);
}

ROUTINE(open_raised_message_window) {
    set_ram8(g, 8u, (uint8_t)g->a);
    set_ram8(g, 0u, 0x80u);
    set_ram8(g, 2u, 0x30u);
    set_ram8(g, 4u, 0x60u);
    set_ram8(g, 6u, 0x20u);
    open_message_window_at(g);
}

ROUTINE(zero_wrecked_in_lab) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: zero_wrecked_in_lab_start(g); break;
    case 2u: zero_wrecked_in_lab_wait_message(g); break;
    case 4u: zero_scene_wait_message(g); break;
    case 6u: zero_wrecked_in_lab_sit(g); break;
    default: break;
    }
}

ROUTINE(zero_wrecked_in_lab_start) {
    set_obj16(g, OBJ_X, ram16(g, WRAM_CAMERA_X) + 0x0090u);
    set_obj16(g, OBJ_Y, ram16(g, WRAM_CAMERA_Y) + 0x00A7u);
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0x0AA6u);
    zero_scene_use_other_look(g);
    zero_scene_load_palettes_and_set_up(g);
    set_obj8(g, 0x43u, 0x1Cu);
    set_a8(g, 0x1Fu);
    zero_scene_set_anim(g);
}

ROUTINE(zero_wrecked_in_lab_wait_message) {
    if ((ram8(g, WRAM_MESSAGE_STATE) & 0x80u) != 0u) {
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_obj8(g, OBJ_SUB_STATE, 1);
    }
    draw_on_screen(g);
}

ROUTINE(zero_wrecked_in_lab_sit) {
    zero_scene_step_anim(g);
}

ROUTINE(zero_in_lab) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: zero_in_lab_start(g); break;
    case 2u: zero_scene_beam_down(g); break;
    case 4u: zero_in_lab_stand(g); break;
    case 6u:
    case 0x0Au:
    case 0x0Eu:
    case 0x12u: zero_in_lab_wait_message(g); break;
    case 8u:
    case 0x0Cu:
    case 0x10u:
    case 0x14u: zero_scene_wait_message(g); break;
    case 0x16u: zero_in_lab_wait_for_x_to_leave(g); break;
    case 0x18u: zero_scene_beam_up_begin(g); break;
    case 0x1Au: zero_scene_beam_up(g); break;
    case 0x1Cu: zero_scene_remove(g); break;
    default: break;
    }
}

ROUTINE(zero_in_lab_start) {
    if ((ram8(g, WRAM_PROGRESS_FLAGS) & 0x40u) != 0u) {
        zero_scene_remove(g);
        return;
    }
    if (ram8(g, WRAM_PLAYER_SUB_STATE) != 0x22u) {
        return;
    }
    set_obj16(g, OBJ_X, ram16(g, WRAM_PLAYER_X) - 0x0020u);
    set_obj16(g, OBJ_Y, ram16(g, WRAM_PLAYER_Y));
    zero_scene_use_main_look(g);
    zero_scene_load_palettes_and_set_up(g);
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0xF55Au);
    play_sound_centred(g, 0x10u);
    g->a = 0xF57Du;
    zero_scene_set_anim(g);
}

ROUTINE(zero_scene_beam_down) {
    uint16_t second = g->y;
    move_object(g);
    uint8_t index = 0u;
    if (((uint16_t)((ram16(g, WRAM_CAMERA_Y) + 0x0080u) - obj16(g, OBJ_Y)) & 0x8000u) == 0u) {
        index = second;
    } else {
        collide_terrain(g);
        if ((obj8(g, OBJ_TERRAIN_TOUCH) & 4u) != 0u) {
            add_obj8(g, OBJ_SUB_STATE, 1);
            add_obj8(g, OBJ_SUB_STATE, 1);
            set_a8(g, 0x7Eu);
            zero_scene_set_anim(g);
            return;
        }
        index = (uint8_t)g->y;
    }
    g->y = index;
    zero_scene_step_anim(g);
}

ROUTINE(zero_in_lab_stand) {
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | 0x40u);
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        zero_scene_step_anim(g);
        return;
    }
    add_obj8(g, OBJ_SUB_STATE, 1);
    add_obj8(g, OBJ_SUB_STATE, 1);
    set_obj8(g, 0x43u, 0x50u);
    set_obj8(g, 0x3Cu, 0x3Cu);
    set_a8(g, 0x50u);
    zero_scene_set_anim(g);
}

ROUTINE(zero_in_lab_wait_message) {
    if ((ram8(g, WRAM_MESSAGE_STATE) & 0x80u) == 0u) {
        zero_scene_step_anim(g);
        return;
    }
    add_obj8(g, OBJ_SUB_STATE, 1);
    add_obj8(g, OBJ_SUB_STATE, 1);
    set_a8(g, 0x87u);
    zero_scene_set_anim(g);
}

ROUTINE(zero_in_lab_wait_for_x_to_leave) {
    if (ram8(g, WRAM_PLAYER_SUB_STATE) != 0x34u) {
        step_anim(g);
        draw_on_screen(g);
        return;
    }
    add_obj8(g, OBJ_SUB_STATE, 1);
    add_obj8(g, OBJ_SUB_STATE, 1);
    play_sound_centred(g, 0x11u);
    set_a8(g, 0x7Fu);
    zero_scene_set_anim(g);
}

ROUTINE(zero_stops_ceiling) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: zero_stops_ceiling_start(g); break;
    case 2u: zero_scene_beam_down(g); break;
    case 4u: zero_stops_ceiling_talk(g); break;
    case 6u:
    case 0x10u: zero_scene_wait_message(g); break;
    case 8u: zero_stops_ceiling_run_begin(g); break;
    case 0x0Au: zero_stops_ceiling_run_off(g); break;
    case 0x0Cu: zero_stops_ceiling_wait_for_fight(g); break;
    case 0x0Eu: zero_stops_ceiling_meet_x(g); break;
    case 0x12u: zero_scene_leave(g); break;
    case 0x14u: zero_scene_beam_up_begin(g); break;
    case 0x16u: zero_scene_beam_up(g); break;
    case 0x18u: zero_stops_ceiling_finish(g); break;
    default: break;
    }
}

ROUTINE(zero_stops_ceiling_start) {
    add_ram8(g, WRAM_FREEZE_ENEMIES, 1);
    set_obj16(g, OBJ_X, ram16(g, WRAM_CAMERA_X) + 0x00C0u);
    set_obj16(g, OBJ_Y, ram16(g, WRAM_CAMERA_Y));
    set_obj16(g, 0x3Cu, 0x0708u);
    add_ram16(g, WRAM_PAUSE_OFF, 1);
    add_ram16(g, WRAM_WEAPON_SWITCH_OFF, 1);
    zero_scene_use_main_look(g);
    zero_scene_set_up(g);
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0xF55Au);
    play_sound_centred(g, 0x10u);
    g->a = 0xF57Du;
    zero_scene_set_anim(g);
}

ROUTINE(zero_stops_ceiling_talk) {
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xBFu);
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        zero_scene_step_anim(g);
        return;
    }
    add_obj8(g, OBJ_SUB_STATE, 1);
    add_obj8(g, OBJ_SUB_STATE, 1);
    set_a8(g, 0x48u);
    open_message_window(g);
    set_obj8(g, 0x43u, 0x50u);
    set_obj8(g, 0x3Cu, 0x3Cu);
    set_a8(g, 0x87u);
    zero_scene_set_anim(g);
}

ROUTINE(zero_stops_ceiling_run_begin) {
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | 0x40u);
    add_obj8(g, OBJ_SUB_STATE, 1);
    add_obj8(g, OBJ_SUB_STATE, 1);
    set_obj8(g, OBJ_X_SPEED, 0x78u);
    set_obj8(g, OBJ_X_SPEED + 1u, 1u);
    set_a8(g, 0x5Cu);
    zero_scene_set_anim(g);
    zero_stops_ceiling_run_off(g);
}

ROUTINE(zero_stops_ceiling_run_off) {
    move_object_x(g);
    if (obj8(g, OBJ_VISIBLE) != 0u) {
        zero_scene_step_anim(g);
        return;
    }
    add_obj8(g, OBJ_SUB_STATE, 1);
    add_obj8(g, OBJ_SUB_STATE, 1);
    reload_weapon_tiles(g);
    add_ram8(g, WRAM_PAUSE_OFF, -1);
    add_ram8(g, WRAM_WEAPON_SWITCH_OFF, -1);
    player_end_scene_wait(g);
    set_ram8(g, WRAM_FREEZE_ENEMIES, 0u);
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xBFu);
    set_obj16(g, OBJ_X, 0x0BB8u);
}

ROUTINE(zero_stops_ceiling_wait_for_fight) {
    if (obj16(g, 0x3Cu) != 0u) {
        add_obj16(g, 0x3Cu, -1);
        if (obj16(g, 0x3Cu) == 0u) {
            set_ram8(g, WRAM_MESSAGE_FLAGS + 1u, 2u);
        }
    }
    if (near8(g, obj16(g, OBJ_SPAWN_FLAG)) != 0u) {
        return;
    }
    add_obj8(g, OBJ_SUB_STATE, 1);
    add_obj8(g, OBJ_SUB_STATE, 1);
    set_ram8(g, WRAM_MESSAGE_FLAGS + 1u, 2u);
    clear_shots_keep_switch_lock(g);
    start_anim(g, 0x50u);
    load_frame_tiles(g);
    g->a = obj16(g, OBJ_X) - 0x0030u;
    force_walk_to_x(g);
    add_ram16(g, WRAM_WEAPON_SWITCH_OFF, 1);
    draw_on_screen(g);
}

ROUTINE(zero_stops_ceiling_meet_x) {
    if (ram8(g, WRAM_PLAYER_SUB_STATE) != 0x66u) {
        g->a = obj16(g, OBJ_X) - 0x0030u;
        force_walk_to_x(g);
        zero_scene_step_anim(g);
        return;
    }
    if (ram8(g, WRAM_PLAYER_STEP) != 8u) {
        zero_scene_step_anim(g);
        return;
    }
    add_obj8(g, OBJ_SUB_STATE, 1);
    add_obj8(g, OBJ_SUB_STATE, 1);
    set_a8(g, 0x49u);
    open_message_window(g);
    set_a8(g, 0x87u);
    zero_scene_set_anim(g);
}

ROUTINE(zero_scene_leave) {
    add_obj8(g, OBJ_SUB_STATE, 1);
    add_obj8(g, OBJ_SUB_STATE, 1);
    zero_scene_use_main_look(g);
    play_sound_centred(g, 0x11u);
    set_a8(g, 0x7Fu);
    zero_scene_set_anim(g);
}

ROUTINE(zero_stops_ceiling_finish) {
    set_obj8(g, OBJ_ACTIVE, 0u);
    add_ram8(g, WRAM_WEAPON_SWITCH_OFF, -1);
    reload_weapon_tiles(g);
    player_end_scene(g);
}

ROUTINE(zero_lost) {
    set_ram8(g, WRAM_PAUSE_OFF, 7u);
    set_ram8(g, WRAM_WEAPON_SWITCH_OFF, 7u);
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: zero_lost_start(g); break;
    case 2u: zero_lost_collapse(g); break;
    case 4u: zero_lost_bring_x_in(g); break;
    case 6u: zero_lost_talk(g); break;
    case 8u: zero_scene_wait_message(g); break;
    case 0x0Au: zero_scene_leave(g); break;
    case 0x0Cu: zero_scene_beam_up_begin(g); break;
    case 0x0Eu: zero_scene_beam_up(g); break;
    case 0x10u: zero_lost_finish(g); break;
    default: break;
    }
}

ROUTINE(zero_lost_start) {
    set_ram8(g, WRAM_PLAYER_VISIBLE, 0u);
    set_obj16(g, OBJ_X, ram16(g, WRAM_PLAYER_X));
    set_obj16(g, OBJ_Y, ram16(g, WRAM_PLAYER_Y));
    set_obj8(g, 0x3Cu, 0x78u);
    zero_scene_use_other_look(g);
    zero_scene_set_up(g);
    set_obj8(g, OBJ_TYPE, 0x5Bu);
    list_same_enemies(g);
    set_obj8(g, OBJ_Y_ACCEL, ram8(g, 0u));
    set_obj8(g, OBJ_X_ACCEL, ram8(g, 1u));
    set_obj8(g, OBJ_TYPE, 1u);
    uint16_t value = ram16(g, WRAM_CAMERA_X) + 0x0080u;
    if (((uint16_t)(value - obj16(g, OBJ_X)) & 0x8000u) != 0u) {
        set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xBFu);
    } else {
        set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | 0x40u);
    }
    reset_charge_with_sound(g);
    add_ram8(g, WRAM_PLAYER_CHARGE_OFF, 1);
    play_sound_centred(g, 0x0Du);
    g->a = (high_byte(value) << 8) | 0x1Du;
    zero_scene_set_anim(g);
}

ROUTINE(zero_lost_collapse) {
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        zero_scene_step_anim(g);
        return;
    }
    add_obj8(g, OBJ_SUB_STATE, 1);
    add_obj8(g, OBJ_SUB_STATE, 1);
    set_a8(g, 0x1Cu);
    zero_scene_set_anim(g);
}

ROUTINE(zero_lost_bring_x_in) {
    uint8_t index = 0u;
    if ((near8(g, obj16(g, OBJ_Y_ACCEL) + 0x34u) & 0x80u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        add_obj8(g, 0x3Cu, -1);
        if (obj8(g, 0x3Cu) == 0u) {
            add_obj8(g, OBJ_SUB_STATE, 1);
            add_obj8(g, OBJ_SUB_STATE, 1);
            add_ram8(g, WRAM_FREEZE_ENEMIES, 1);
            uint16_t own_page = g->dp;
            g->dp = 0x09D8u;
            place_player_at_checkpoint(g);
            g->dp = own_page;
            uint16_t value = 0u;
            if (((uint16_t)((ram16(g, WRAM_CAMERA_X) + 0x0080u) - obj16(g, OBJ_X)) & 0x8000u) != 0u) {
                value = 0xFFD0u;
            } else {
                value = 0x0030u;
            }
            set_ram16(g, WRAM_PLAYER_X, value + obj16(g, OBJ_X));
            set_ram16(g, WRAM_PLAYER_Y, ram16(g, WRAM_CAMERA_Y));
            set_obj8(g, 0x33u, ram8(g, WRAM_CAMERA_Y + 1u));
            set_ram8(g, WRAM_PLAYER_CHARACTER, 0u);
            set_ram8(g, WRAM_PLAYER_FLAGS, 0u);
            g->a = (ram8(g, WRAM_CAMERA_Y) << 8) | ram8(g, WRAM_CAMERA_Y + 1u);
            load_weapon_palette_long(g);
            load_player_palette_long(g);
            set_ram8(g, WRAM_PLAYER_SCENE_FLAGS, ram8(g, WRAM_PLAYER_SCENE_FLAGS) & 0x7Fu);
            set_ram8(g, WRAM_PLAYER_ARRIVE_FLAGS, ram8(g, WRAM_PLAYER_ARRIVE_FLAGS) | 0x80u);
            set_ram8(g, WRAM_PLAYER_FORCED_STATE, 0xA2u);
            add_ram8(g, WRAM_PLAYER_VISIBLE, 1);
            set_obj8(g, 0x43u, 0x1Cu);
            set_a8(g, 0x1Fu);
            zero_scene_set_anim(g);
            return;
        }
        index = (uint8_t)g->y;
    }
    g->y = index;
    zero_scene_step_anim(g);
}

ROUTINE(zero_lost_talk) {
    if (ram8(g, WRAM_PLAYER_SUB_STATE) == 0u) {
        set_ram8(g, WRAM_PLAYER_FACING, ram8(g, WRAM_PLAYER_FACING) & 0xBFu);
        set_ram8(g, WRAM_PLAYER_FACING, ram8(g, WRAM_PLAYER_FACING) | ((obj8(g, OBJ_ATTR) & 0x40u) ^ 0x40u));
        player_enter_door(g);
        set_a8(g, 0x4Du);
        open_message_window(g);
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_obj8(g, OBJ_SUB_STATE, 1);
    }
    draw_on_screen(g);
}

ROUTINE(zero_lost_finish) {
    set_max_health(g);
    set_ram8(g, WRAM_PLAYER_HEALTH, ram8(g, WRAM_PLAYER_X_HEALTH));
    g->y = 0x005Au;
    queue_uploads_long(g);
    set_ram8(g, WRAM_PROGRESS_FLAGS, ram8(g, WRAM_PROGRESS_FLAGS) | 0xC0u);
    set_ram8(g, WRAM_FREEZE_ENEMIES, 0u);
    set_obj8(g, OBJ_ACTIVE, 0u);
    add_ram8(g, WRAM_PLAYER_CHARGE_OFF, -1);
    set_a8(g, rom8(g, STAGE_LOAD_DATA + ram8(g, WRAM_STAGE)));
    g->x = ram8(g, WRAM_STAGE);
    sound_play_song_long(g);
    set_ram8(g, WRAM_MESSAGE_FLAGS + 1u, ram8(g, WRAM_MESSAGE_FLAGS + 1u) & 0xFEu);
    set_ram8(g, WRAM_PAUSE_OFF, 0u);
    set_ram8(g, WRAM_WEAPON_SWITCH_OFF, 0u);
    player_end_scene_wait(g);
}

ROUTINE(zero_splits_up) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: zero_splits_up_start(g); break;
    case 2u:
    case 0x0Au: zero_splits_up_run(g); break;
    case 4u: zero_splits_up_talk(g); break;
    case 6u: zero_scene_wait_message(g); break;
    case 8u: zero_splits_up_run_on(g); break;
    case 0x0Cu: zero_splits_up_wait_at_wall(g); break;
    case 0x0Eu: zero_splits_up_break_wall(g); break;
    case 0x10u: zero_splits_up_dash_off(g); break;
    case 0x12u: zero_splits_up_finish(g); break;
    case 0x14u: zero_splits_up_fall(g); break;
    default: break;
    }
}

ROUTINE(zero_splits_up_start) {
    if (ram8(g, WRAM_PLAYER_SUB_STATE) != 0x66u || ram8(g, WRAM_PLAYER_STEP) != 8u) {
        return;
    }
    zero_scene_use_main_look(g);
    zero_scene_load_palettes_and_set_up(g);
    add_ram8(g, WRAM_WEAPON_SWITCH_OFF, 1);
    add_ram8(g, WRAM_PAUSE_OFF, 1);
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | 0x40u);
    set_obj16(g, OBJ_X, ram16(g, WRAM_CAMERA_X));
    set_obj16(g, OBJ_Y, ram16(g, WRAM_CAMERA_Y) + 0x0097u);
    set_obj16(g, OBJ_X_SPEED, 0x0178u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj16(g, OBJ_Y_ACCEL, 0x0040u);
    g->a = 0x005Cu;
    zero_scene_set_anim(g);
}

ROUTINE(zero_splits_up_run) {
    if (((uint16_t)(obj16(g, OBJ_SPAWN_FLAG) - obj16(g, OBJ_X)) & 0x8000u) != 0u) {
        set_obj16(g, OBJ_X, obj16(g, OBJ_SPAWN_FLAG));
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_obj8(g, OBJ_SUB_STATE, 1);
        g->a = (obj8(g, OBJ_SPAWN_FLAG + 1u) << 8) | 0x50u;
        zero_scene_set_anim(g);
        return;
    }
    move_object(g);
    collide_terrain(g);
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 4u) != 0u) {
        zero_scene_step_anim(g);
        return;
    }
    set_obj8(g, OBJ_STEP, obj8(g, OBJ_SUB_STATE));
    set_obj8(g, OBJ_SUB_STATE, 0x14u);
    set_a8(g, 0x51u);
    zero_scene_set_anim(g);
}

ROUTINE(zero_splits_up_talk) {
    set_ram8(g, WRAM_PLAYER_FACING, ram8(g, WRAM_PLAYER_FACING) & 0xBFu);
    add_obj8(g, OBJ_SUB_STATE, 1);
    add_obj8(g, OBJ_SUB_STATE, 1);
    set_a8(g, 0x4Fu);
    open_message_window(g);
    set_obj8(g, 0x43u, 0x50u);
    set_a8(g, 0x87u);
    zero_scene_set_anim(g);
}

ROUTINE(zero_splits_up_run_on) {
    add_obj8(g, OBJ_SUB_STATE, 1);
    add_obj8(g, OBJ_SUB_STATE, 1);
    set_obj16(g, OBJ_X_SPEED, 0x0178u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj16(g, OBJ_Y_ACCEL, 0x0040u);
    set_obj16(g, OBJ_SPAWN_FLAG, ram16(g, WRAM_CAMERA_X) + 0x00C8u);
    set_obj16(g, 0x3Cu, 0x003Cu);
    g->a = 0x005Cu;
    zero_scene_set_anim(g);
}

ROUTINE(zero_splits_up_wait_at_wall) {
    add_obj8(g, 0x3Cu, -1);
    if (obj8(g, 0x3Cu) != 0u) {
        zero_scene_step_anim(g);
        return;
    }
    add_obj8(g, OBJ_SUB_STATE, 1);
    add_obj8(g, OBJ_SUB_STATE, 1);
    zero_scene_use_other_look(g);
    set_a8(g, 0u);
    zero_scene_set_anim(g);
}

ROUTINE(zero_splits_up_unused_reset) {
    set_obj8(g, 0x3Cu, 0u);
    zero_scene_step_anim(g);
}

ROUTINE(zero_splits_up_break_wall) {
    uint16_t second = g->y;
    uint8_t index = 0u;
    if (obj8(g, OBJ_FRAME_FLAGS) != 6u) {
        if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u) {
            add_obj8(g, OBJ_SUB_STATE, 1);
            add_obj8(g, OBJ_SUB_STATE, 1);
            zero_scene_use_main_look(g);
            set_obj16(g, OBJ_X_SPEED, 0x0375u);
            play_sound_centred(g, 0x0Au);
            g->a = 0x0366u;
            zero_scene_set_anim(g);
            return;
        }
        if ((obj8(g, OBJ_FRAME_FLAGS) & 0x40u) == 0u) {
            index = (uint8_t)g->y;
        } else {
            find_shot_slot(g);
            if (!g->z) {
                index = second;
            } else {
                set_near8(g, g->x, near8(g, g->x) + 1u);
                set_near8(g, g->x + OBJ_TYPE, 2u);
                set_near8(g, g->x + OBJ_PARAM, 0x82u);
                set_near8(g, g->x + OBJ_TILE_BASE, 0x28u);
                set_near8(g, g->x + OBJ_ATTR, (obj8(g, OBJ_ATTR) & 0x70u) | 0x0Eu);
                set_near8(g, g->x + 0x3Cu, 0u);
                set_ram8(g, WRAM_PLAYER_MUZZLE, 0u);
                set_near8(g, g->x + OBJ_LAYER, 0u);
                index = second;
            }
        }
    } else {
        zero_splits_up_explode_wall(g);
        index = (uint8_t)g->y;
    }
    g->y = index;
    zero_scene_step_anim(g);
}

ROUTINE(zero_splits_up_dash_off) {
    move_object_x(g);
    if (obj8(g, OBJ_VISIBLE) != 0u) {
        zero_scene_step_anim(g);
        return;
    }
    add_obj8(g, OBJ_SUB_STATE, 1);
    add_obj8(g, OBJ_SUB_STATE, 1);
}

ROUTINE(zero_splits_up_finish) {
    add_ram8(g, WRAM_WEAPON_SWITCH_OFF, -1);
    add_ram8(g, WRAM_PAUSE_OFF, -1);
    reload_weapon_tiles(g);
    player_end_scene(g);
    set_obj8(g, OBJ_ACTIVE, 0u);
    set_ram8(g, WRAM_STAGE_KEPT_FLAGS, ram8(g, WRAM_STAGE_KEPT_FLAGS) | 1u);
}

ROUTINE(zero_splits_up_fall) {
    zero_scene_limit_fall_speed(g);
    move_brake_both(g);
    collide_terrain(g);
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 4u) == 0u) {
        zero_scene_step_anim(g);
        return;
    }
    set_obj8(g, OBJ_SUB_STATE, 4u);
    set_obj16(g, OBJ_X_SPEED, 0x0178u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    g->a = 0x015Cu;
    zero_scene_set_anim(g);
}

ROUTINE(zero_splits_up_explode_wall) {
    if (obj8(g, 0x3Cu) == 0u) {
        set_a8(g, 0u);
        change_blocks(g);
    }
    add_obj8(g, 0x3Cu, 1);
    set_ram16(g, 0u, 0x001Eu);
    set_ram16(g, 2u, 0xFFE8u);
    set_ram16(g, 4u, 0x000Fu);
    set_ram16(g, 6u, 0x003Fu);
    set_ram16(g, 8u, 0u);
    uint8_t index = 8u;
    do {
        spawn_random_explosions(g);
        index = index - 1u;
    } while (index != 0u);
    g->y = index;
}

ROUTINE(sigma_end_rescue) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: sigma_end_rescue_start(g); break;
    case 2u: sigma_end_rescue_break_wall(g); break;
    case 4u: sigma_end_rescue_choose_helper(g); break;
    case 6u: sigma_end_rescue_zero_land(g); break;
    case 8u: sigma_end_rescue_zero_strike(g); break;
    case 0x0Au: sigma_end_rescue_zero_talk(g); break;
    case 0x0Cu: zero_scene_wait_message(g); break;
    case 0x0Eu: sigma_end_rescue_zero_wait_for_sigma(g); break;
    case 0x10u: sigma_end_rescue_zero_pause(g); break;
    case 0x12u: sigma_end_rescue_zero_run(g); break;
    case 0x14u: zero_scene_beam_up_begin(g); break;
    case 0x16u: sigma_end_rescue_zero_beam_up(g); break;
    case 0x18u: sigma_end_rescue_zero_flash(g); break;
    case 0x1Au: sigma_end_rescue_doppler_land(g); break;
    case 0x1Cu: sigma_end_rescue_doppler_crouch(g); break;
    case 0x1Eu: sigma_end_rescue_doppler_crouch_wait(g); break;
    case 0x20u: sigma_end_rescue_doppler_leap(g); break;
    case 0x22u: sigma_end_rescue_doppler_drop(g); break;
    case 0x24u: sigma_end_rescue_doppler_talk(g); break;
    case 0x26u: sigma_end_rescue_doppler_wait_message(g); break;
    case 0x28u: sigma_end_rescue_doppler_wait_for_sigma(g); break;
    case 0x2Au: sigma_end_rescue_doppler_send_x_out(g); break;
    case 0x2Cu: sigma_end_rescue_flash(g); break;
    default: break;
    }
}

ROUTINE(sigma_end_rescue_start) {
    add_obj8(g, OBJ_SUB_STATE, 1);
    add_obj8(g, OBJ_SUB_STATE, 1);
    set_obj8(g, OBJ_STEP, 0u);
    set_obj8(g, 0x3Cu, 0x3Cu);
    set_ram8(g, WRAM_PLAYER_FACING, ram8(g, WRAM_PLAYER_FACING) | 0x30u);
    uint8_t value = 0u;
    if ((ram8(g, WRAM_PROGRESS_FLAGS) & 0x40u) != 0u) {
        value = 0x22u;
    } else {
        value = 0x31u;
    }
    set_a8(g, value);
    sound_play_song_long(g);
}

ROUTINE(sigma_end_rescue_break_wall) {
    add_obj8(g, 0x3Cu, -1);
    if (obj8(g, 0x3Cu) != 0u) {
        return;
    }
    add_obj8(g, OBJ_SUB_STATE, 1);
    add_obj8(g, OBJ_SUB_STATE, 1);
    set_a8(g, 1u);
    change_blocks(g);
    set_ram8(g, WRAM_SCENE_VARS + 10u, ram8(g, WRAM_SCENE_VARS + 10u) | 1u);
    set_obj16(g, OBJ_X, 0x0A70u);
    set_obj16(g, OBJ_Y, ram16(g, WRAM_CAMERA_Y));
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj16(g, OBJ_Y_ACCEL, 0x0040u);
    sigma_end_rescue_explode_wall(g);
}

ROUTINE(sigma_end_rescue_explode_wall) {
    set_ram16(g, 0u, 0u);
    set_ram16(g, 2u, 0xFFF0u);
    set_ram16(g, 4u, 0x001Fu);
    set_ram16(g, 6u, 0x003Fu);
    set_ram16(g, 8u, 0u);
    uint16_t value = 0x003Fu;
    uint8_t index = 0x10u;
    for (;;) {
        g->a = value;
        spawn_random_explosions(g);
        index = index - 1u;
        if (index == 0u) {
            break;
        }
        value = g->a;
    }
    g->y = index;
}

ROUTINE(sigma_end_rescue_choose_helper) {
    sigma_end_rescue_explode_wall(g);
    if ((ram8(g, WRAM_PROGRESS_FLAGS) & 0x40u) == 0u) {
        zero_scene_use_main_look(g);
        zero_scene_load_palettes_and_set_up(g);
        set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | 0x40u);
        set_a8(g, 0x57u);
        zero_scene_set_anim(g);
        return;
    }
    set_obj8(g, OBJ_SUB_STATE, 0x1Au);
    set_obj8(g, OBJ_TILE_BASE, ram8(g, 0x182D9u));
    set_obj8(g, OBJ_ATTR, ram8(g, 0x183D9u) | 0x40u);
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj8(g, OBJ_HITBOX, 0x4Du);
    set_obj8(g, OBJ_HITBOX + 1u, 0xB5u);
    set_obj8(g, OBJ_SPRITE_SET, 0xBAu);
    start_anim(g, 0u);
    draw_on_screen(g);
}

ROUTINE(sigma_end_rescue_zero_land) {
    zero_scene_limit_fall_speed(g);
    move_brake_both(g);
    collide_terrain(g);
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 4u) == 0u) {
        zero_scene_step_anim(g);
        return;
    }
    add_obj8(g, OBJ_SUB_STATE, 1);
    add_obj8(g, OBJ_SUB_STATE, 1);
    zero_scene_use_other_look(g);
    set_a8(g, 0u);
    zero_scene_set_anim(g);
}

ROUTINE(sigma_end_rescue_zero_strike) {
    uint16_t second = g->y;
    if (obj8(g, OBJ_FRAME_FLAGS) != 6u) {
        if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u) {
            add_obj8(g, OBJ_SUB_STATE, 1);
            add_obj8(g, OBJ_SUB_STATE, 1);
            zero_scene_use_main_look(g);
            set_obj16(g, OBJ_X_SPEED, 0xFE88u);
            set_obj16(g, OBJ_Y_SPEED, 0x0553u);
            g->a = 0x0551u;
            zero_scene_set_anim(g);
            return;
        }
        if ((obj8(g, OBJ_FRAME_FLAGS) & 0x40u) != 0u) {
            find_shot_slot(g);
            if (g->z) {
                set_near8(g, g->x, near8(g, g->x) + 1u);
                set_near8(g, g->x + OBJ_TYPE, 2u);
                set_near8(g, g->x + OBJ_PARAM, 0x82u);
                set_near8(g, g->x + OBJ_TILE_BASE, 0x28u);
                set_near8(g, g->x + OBJ_ATTR, (obj8(g, OBJ_ATTR) & 0x70u) | 0x0Eu);
                set_near8(g, g->x + 0x3Cu, 0u);
                set_ram8(g, WRAM_PLAYER_MUZZLE, 0u);
                set_near8(g, g->x + OBJ_LAYER, 0u);
            }
        }
    } else {
        set_ram8(g, WRAM_SCENE_VARS, ram8(g, WRAM_SCENE_VARS) & 0xFDu);
    }
    g->y = (uint8_t)second;
    zero_scene_step_anim(g);
}

ROUTINE(sigma_end_rescue_zero_talk) {
    move_brake_both(g);
    zero_scene_limit_fall_speed(g);
    collide_terrain(g);
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 4u) == 0u) {
        zero_scene_step_anim(g);
        return;
    }
    add_obj8(g, OBJ_SUB_STATE, 1);
    add_obj8(g, OBJ_SUB_STATE, 1);
    set_a8(g, 0u);
    open_raised_message_window(g);
    set_ram8(g, WRAM_SCENE_VARS, ram8(g, WRAM_SCENE_VARS) & 0xFEu);
    set_obj8(g, 0x43u, 0x50u);
    set_a8(g, 0x87u);
    zero_scene_set_anim(g);
}

ROUTINE(sigma_end_rescue_zero_wait_for_sigma) {
    if ((ram8(g, WRAM_SCENE_VARS) & 1u) != 0u) {
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_obj8(g, OBJ_SUB_STATE, 1);
        set_obj8(g, 0x3Cu, 0x1Eu);
        set_obj16(g, OBJ_X_SPEED, 0x0178u);
    }
    zero_scene_step_anim(g);
}

ROUTINE(sigma_end_rescue_zero_pause) {
    add_obj8(g, 0x3Cu, -1);
    if (obj8(g, 0x3Cu) != 0u) {
        zero_scene_step_anim(g);
        return;
    }
    add_obj8(g, OBJ_SUB_STATE, 1);
    add_obj8(g, OBJ_SUB_STATE, 1);
    set_obj8(g, 0x3Cu, 0x1Eu);
    set_a8(g, 0x5Cu);
    zero_scene_set_anim(g);
}

ROUTINE(sigma_end_rescue_zero_run) {
    set_ram8(g, WRAM_PLAYER_FACING, ram8(g, WRAM_PLAYER_FACING) & 0xBFu);
    set_ram8(g, WRAM_PLAYER_ATTR, ram8(g, WRAM_PLAYER_ATTR) & 0xBFu);
    if (obj8(g, 0x3Cu) != 0u) {
        add_obj8(g, 0x3Cu, -1);
        if (obj8(g, 0x3Cu) == 0u) {
            g->a = 0x0A70u;
            force_walk_to_x(g);
        }
    }
    move_object_x(g);
    if (((uint16_t)(0x0A70u - obj16(g, OBJ_X)) & 0x8000u) == 0u) {
        zero_scene_step_anim(g);
        return;
    }
    set_obj16(g, OBJ_X, 0x0A70u);
    set_obj16(g, OBJ_Y_SPEED, 0x0AA6u);
    add_obj8(g, OBJ_SUB_STATE, 1);
    add_obj8(g, OBJ_SUB_STATE, 1);
    play_sound_centred(g, 0x11u);
    g->a = 0x0A7Fu;
    zero_scene_set_anim(g);
}

ROUTINE(sigma_end_rescue_zero_beam_up) {
    sigma_end_rescue_beam_x_up(g);
    zero_scene_beam_up(g);
}

ROUTINE(sigma_end_rescue_zero_flash) {
    sigma_end_rescue_beam_x_up(g);
    set_ram8(g, WRAM_STAGE_END, 0u);
    switch (obj8(g, OBJ_STEP)) {
    case 0u: sigma_end_flash_start(g); break;
    case 2u: sigma_end_flash_widen(g); break;
    case 4u: sigma_end_flash_heighten(g); break;
    case 6u: sigma_end_flash_hold(g); break;
    default: break;
    }
}

ROUTINE(sigma_end_rescue_beam_x_up) {
    set_ram8(g, WRAM_PLAYER_FACING, ram8(g, WRAM_PLAYER_FACING) & 0xBFu);
    set_ram8(g, WRAM_PLAYER_ATTR, ram8(g, WRAM_PLAYER_ATTR) & 0xBFu);
    if (ram8(g, WRAM_PLAYER_SUB_STATE) == 0x66u && ram8(g, WRAM_PLAYER_STEP) == 8u) {
        set_ram8(g, WRAM_MESSAGE_FLAGS + 1u, ram8(g, WRAM_MESSAGE_FLAGS + 1u) | 0x20u);
        force_teleport_out(g);
    }
}

ROUTINE(sigma_end_rescue_doppler_land) {
    zero_scene_limit_fall_speed(g);
    move_brake_both(g);
    collide_terrain(g);
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 4u) != 0u) {
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_obj8(g, OBJ_SUB_STATE, 1);
    }
    draw_on_screen(g);
}

ROUTINE(sigma_end_rescue_doppler_crouch) {
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_obj8(g, OBJ_SUB_STATE, 1);
        start_anim(g, 1u);
        set_obj16(g, OBJ_X_SPEED, 0x0178u);
        set_obj16(g, OBJ_Y_SPEED, 0x0553u);
        index = (uint8_t)g->y;
    }
    g->y = index;
    step_anim(g);
    draw_on_screen(g);
}

ROUTINE(sigma_end_rescue_doppler_crouch_wait) {
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u) {
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_obj8(g, OBJ_SUB_STATE, 1);
    }
    step_anim(g);
    draw_on_screen(g);
}

ROUTINE(sigma_end_rescue_doppler_leap) {
    uint16_t second = g->y;
    move_brake_both(g);
    g->x = obj16(g, OBJ_SPAWN_FLAG);
    check_overlap(g);
    uint8_t index = 0u;
    if (!g->c) {
        index = second;
    } else {
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_obj8(g, OBJ_SUB_STATE, 1);
        set_ram8(g, WRAM_SCENE_VARS, ram8(g, WRAM_SCENE_VARS) & 0xFDu);
        set_obj8(g, OBJ_X_SPEED, 0u);
        set_obj8(g, OBJ_X_SPEED + 1u, 0u);
        set_obj8(g, OBJ_Y_SPEED, 0u);
        set_obj8(g, OBJ_Y_SPEED + 1u, 0u);
        start_anim(g, 3u);
        index = (uint8_t)g->y;
    }
    g->y = index;
    draw_on_screen(g);
}

ROUTINE(sigma_end_rescue_doppler_drop) {
    move_brake_both(g);
    collide_terrain(g);
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 4u) != 0u) {
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_obj8(g, OBJ_SUB_STATE, 1);
    }
    draw_on_screen(g);
}

ROUTINE(sigma_end_rescue_doppler_talk) {
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u) {
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_obj8(g, OBJ_SUB_STATE, 1);
        set_a8(g, 1u);
        open_raised_message_window(g);
        set_ram8(g, WRAM_SCENE_VARS, ram8(g, WRAM_SCENE_VARS) & 0xFEu);
    }
    step_anim(g);
    draw_on_screen(g);
}

ROUTINE(sigma_end_rescue_doppler_wait_message) {
    if ((ram8(g, WRAM_MESSAGE_STATE) & 0x80u) == 0u) {
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_obj8(g, OBJ_SUB_STATE, 1);
        draw_on_screen(g);
        return;
    }
    uint8_t index = 0u;
    if ((ram8(g, WRAM_MESSAGE_PAUSED) != 0u || ram8(g, WRAM_MESSAGE_CUE) != 3u) && obj8(g, OBJ_FRAME_FLAGS) == 0u) {
        index = (uint8_t)g->y;
    } else {
        step_anim(g);
        index = (uint8_t)g->y;
    }
    g->y = index;
    draw_on_screen(g);
}

ROUTINE(sigma_end_rescue_doppler_wait_for_sigma) {
    if ((ram8(g, WRAM_SCENE_VARS) & 1u) == 0u) {
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_obj8(g, OBJ_SUB_STATE, 1);
        set_obj8(g, 0x3Cu, 0xF0u);
    }
    draw_on_screen(g);
}

ROUTINE(sigma_end_rescue_doppler_send_x_out) {
    add_obj8(g, 0x3Cu, -1);
    if (obj8(g, 0x3Cu) == 0u) {
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_obj8(g, OBJ_SUB_STATE, 1);
        set_ram8(g, WRAM_MESSAGE_FLAGS + 1u, ram8(g, WRAM_MESSAGE_FLAGS + 1u) | 0x20u);
        force_teleport_out(g);
    }
    draw_on_screen(g);
}

ROUTINE(sigma_end_rescue_flash) {
    draw_on_screen(g);
    set_ram8(g, WRAM_STAGE_END, 0u);
    switch (obj8(g, OBJ_STEP)) {
    case 0u: sigma_end_flash_start(g); break;
    case 2u: sigma_end_flash_widen(g); break;
    case 4u: sigma_end_flash_heighten(g); break;
    case 6u: sigma_end_flash_hold(g); break;
    default: break;
    }
}

ROUTINE(sigma_end_flash_start) {
    uint8_t own_bank = g->db;
    copy_bytes(g, 0x000000u + 0x08D1u, 0x060000u + (uint16_t)START_SCENE_WINDOW_DATA, 7u);
    g->db = 0u;
    g->db = own_bank;
    save_window_settings(g);
    add_obj8(g, OBJ_STEP, 1);
    add_obj8(g, OBJ_STEP, 1);
    set_ram8(g, WRAM_MAIN_LAYERS, 0x13u);
    set_ram8(g, WRAM_SUB_LAYERS, 0u);
    reg_write8(g, TMW, 0u);
    reg_write8(g, TSW, 0u);
    set_ram8(g, WRAM_WINDOW_BG12, 0u);
    set_ram8(g, WRAM_WINDOW_BG34, 0u);
    set_ram8(g, WRAM_WINDOW_OBJ, 0x20u);
    set_ram8(g, WRAM_COLOUR_SELECT, 0x10u);
    set_ram8(g, WRAM_COLOUR_MATH, 0x13u);
    set_ram8(g, WRAM_FIXED_RED, 0x0Fu);
    set_ram8(g, WRAM_FIXED_GREEN, 0x0Fu);
    set_ram8(g, WRAM_FIXED_BLUE, 0x0Fu);
    set_obj16(g, 0x3Du, near8(g, obj16(g, OBJ_SPAWN_FLAG) + OBJ_X));
    set_obj16(g, 0x3Fu, near8(g, obj16(g, OBJ_SPAWN_FLAG) + OBJ_X) + 1u);
    set_obj16(g, 0x43u, near8(g, obj16(g, OBJ_SPAWN_FLAG) + OBJ_Y));
    set_obj16(g, 0x41u, near8(g, obj16(g, OBJ_SPAWN_FLAG) + OBJ_Y) - 1u);
    find_enemy_slot(g);
    if (g->z) {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x64u);
        set_near8(g, g->x + OBJ_PARAM, near8(g, g->x + OBJ_PARAM) + 1u);
        set_near8(g, g->x + OBJ_ATTR, near8(g, obj16(g, OBJ_SPAWN_FLAG) + OBJ_ATTR) & 0x31u);
        set_near16(g, g->x + OBJ_X, near16(g, obj16(g, OBJ_SPAWN_FLAG) + OBJ_X));
        set_near16(g, g->x + OBJ_Y, near16(g, obj16(g, OBJ_SPAWN_FLAG) + OBJ_Y));
        set_near16(g, g->x + OBJ_SPAWN_FLAG, obj16(g, OBJ_SPAWN_FLAG));
    }
    uint16_t own_page = g->dp;
    g->dp = 0x0D05u;
    build_window_box(g);
    g->dp = own_page;
}

ROUTINE(sigma_end_flash_widen) {
    add_obj16(g, 0x3Du, -4);
    add_obj16(g, 0x3Fu, 4);
    uint16_t own_page = g->dp;
    g->dp = 0x0D05u;
    build_window_box(g);
    g->dp = own_page;
    if ((int8_t)((uint8_t)g->a - 3u) < 0) {
        add_obj8(g, OBJ_STEP, 1);
        add_obj8(g, OBJ_STEP, 1);
    }
}

ROUTINE(sigma_end_flash_heighten) {
    add_obj16(g, 0x41u, -4);
    add_obj16(g, 0x43u, 4);
    uint16_t own_page = g->dp;
    g->dp = 0x0D05u;
    build_window_box(g);
    g->dp = own_page;
    if ((uint8_t)g->x == 0u) {
        add_obj8(g, OBJ_STEP, 1);
        add_obj8(g, OBJ_STEP, 1);
        set_obj8(g, 0x3Cu, 0xF0u);
    }
    g->y = (uint8_t)g->y;
}

ROUTINE(sigma_end_flash_hold) {
    set_ram8(g, WRAM_MESSAGE_FLAGS + 1u, ram8(g, WRAM_MESSAGE_FLAGS + 1u) | 0x80u);
    add_obj8(g, 0x3Cu, -1);
    if (obj8(g, 0x3Cu) == 0u) {
        set_ram8(g, WRAM_STAGE_END, 1u);
        set_ram8(g, WRAM_FINAL_STAGE, 5u);
    }
    fade_palette_white(g);
}

ROUTINE(build_window_box_long) {
    build_window_box(g);
}

ROUTINE(build_window_box) {
    uint8_t index = 0u;
    if (obj16(g, OBJ_ACTIVE) != 0u && (obj16(g, OBJ_ACTIVE) & 0x8000u) == 0u) {
        index = 4u;
    } else {
        set_obj16(g, OBJ_ACTIVE, 0u);
        index = 3u;
    }
    uint8_t index_2 = 0u;
    if ((int16_t)(obj16(g, OBJ_SUB_STATE) - 0x00FFu) < 0) {
        index_2 = index;
    } else {
        set_obj16(g, OBJ_SUB_STATE, 0x00FFu);
        index_2 = index - 1u;
    }
    uint8_t index_3 = 0u;
    if (obj16(g, OBJ_X_SUB) != 0u && (obj16(g, OBJ_X_SUB) & 0x8000u) == 0u) {
        index_3 = index_2;
    } else {
        set_obj16(g, OBJ_X_SUB, 0u);
        index_3 = index_2 - 1u;
    }
    uint8_t index_4 = 0u;
    uint16_t value = 0u;
    if ((int16_t)(obj16(g, OBJ_X + 1u) - 0x00FFu) < 0) {
        value = obj16(g, OBJ_X + 1u);
        index_4 = index_3;
    } else {
        set_obj16(g, OBJ_X + 1u, 0x00FFu);
        value = 0x00FFu;
        index_4 = index_3 - 1u;
    }
    uint8_t index_6 = 0u;
    if (obj8(g, OBJ_X_SUB) != 0u) {
        uint8_t index_5 = 0u;
        uint8_t value_2 = 0u;
        if (obj8(g, OBJ_X_SUB) < 0x7Fu) {
            value_2 = obj8(g, OBJ_X_SUB);
            index_5 = 3u;
        } else {
            set_ram8(g, WRAM_WINDOW_BOX_TABLE + 3u, obj8(g, OBJ_X_SUB) - 0x7Fu);
            set_ram8(g, WRAM_WINDOW_BOX_TABLE + 4u, 0xFFu);
            set_ram8(g, WRAM_WINDOW_BOX_TABLE + 5u, 0u);
            value_2 = 0x7Fu;
            index_5 = 6u;
        }
        set_ram8(g, WRAM_WINDOW_BOX_TABLE, value_2);
        set_ram8(g, WRAM_WINDOW_BOX_TABLE + 1u, 0xFFu);
        set_ram8(g, WRAM_WINDOW_BOX_TABLE + 2u, 0u);
        index_6 = index_5;
    } else {
        index_6 = 0u;
    }
    set_ram8(g, 0u, obj8(g, OBJ_X + 1u) - obj8(g, OBJ_X_SUB));
    uint8_t index_7 = index_6;
    for (;;) {
        set_ram8(g, WRAM_WINDOW_BOX_TABLE + 1u + index_7, obj8(g, OBJ_ACTIVE));
        set_ram8(g, WRAM_WINDOW_BOX_TABLE + 2u + index_7, obj8(g, OBJ_SUB_STATE));
        if (0x7Fu >= ram8(g, 0u)) {
            break;
        }
        set_ram8(g, WRAM_WINDOW_BOX_TABLE + index_7, 0x7Fu);
        add_ram8(g, 0u, -127);
        index_7 = index_7 + 3u;
    }
    set_ram8(g, WRAM_WINDOW_BOX_TABLE + index_7, ram8(g, 0u));
    uint8_t index_8 = 0u;
    if (obj8(g, OBJ_X + 1u) == 0xFFu) {
        index_8 = index_7;
    } else {
        set_ram8(g, WRAM_WINDOW_BOX_TABLE + 1u + (uint8_t)(index_7 + 3u), 0xFFu);
        set_ram8(g, WRAM_WINDOW_BOX_TABLE + 2u + (uint8_t)(index_7 + 3u), 0u);
        set_ram8(g, WRAM_WINDOW_BOX_TABLE + (uint8_t)(index_7 + 3u), 1u);
        index_8 = index_7 + 3u;
    }
    set_ram8(g, WRAM_WINDOW_BOX_TABLE + (uint8_t)(index_8 + 3u), 0u);
    g->a = (high_byte(value) << 8) | index_4;
    g->x = index_4;
    g->y = (uint8_t)(index_8 + 3u);
}

ROUTINE(ending_zero_stand) {
    if ((ram8(g, WRAM_PROGRESS_FLAGS) & 0x40u) != 0u) {
        return;
    }
    uint8_t index = 0u;
    if (obj8(g, OBJ_SUB_STATE) != 0u) {
        index = (uint8_t)g->y;
    } else {
        add_obj8(g, OBJ_SUB_STATE, 1);
        zero_scene_use_main_look(g);
        zero_scene_set_up(g);
        start_anim(g, 0x50u);
        index = (uint8_t)g->y;
    }
    uint8_t index_2 = 0u;
    if (ram8(g, WRAM_VRAM_QUEUE_LOAD) != 0u) {
        index_2 = index;
    } else {
        g->y = index;
        step_anim(g);
        load_frame_tiles(g);
        index_2 = (uint8_t)g->y;
    }
    g->y = index_2;
    draw_on_screen(g);
}

ROUTINE(credits_zero_run) {
    if ((ram8(g, WRAM_PROGRESS_FLAGS) & 0x40u) != 0u) {
        return;
    }
    uint8_t index = 0u;
    uint8_t index_2 = 0u;
    if (obj8(g, OBJ_SUB_STATE) != 0u) {
        if (ram8(g, WRAM_VRAM_QUEUE_LOAD) != 0u) {
            index_2 = (uint8_t)g->y;
            g->y = index_2;
            draw_on_screen(g);
            return;
        }
        index = (uint8_t)g->y;
    } else {
        add_obj8(g, OBJ_SUB_STATE, 1);
        zero_scene_use_main_look(g);
        zero_scene_set_up(g);
        g->x = 0x0020u;
        g->y = 0x00D0u;
        load_palette_set_at(g);
        set_obj8(g, OBJ_ATTR, 0x26u);
        start_anim(g, 0x5Cu);
        index = (uint8_t)g->y;
    }
    g->y = index;
    step_anim(g);
    load_frame_tiles(g);
    index_2 = (uint8_t)g->y;
    g->y = index_2;
    draw_on_screen(g);
}

ROUTINE(zero_scene_load_palettes_and_set_up) {
    g->x = 0x0070u;
    g->y = 0x00D2u;
    load_palette_set_at(g);
    zero_scene_set_up(g);
}

ROUTINE(zero_scene_set_up) {
    g->x = 0x0050u;
    g->y = 0x00D0u;
    load_palette_set_at(g);
    set_obj16(g, OBJ_HITBOX, (uint16_t)X_CAPTURED_SWITCH_TO_ZERO_PLAYER_HITBOX);
    set_obj8(g, 0x45u, 0xFFu);
    set_obj8(g, 0x44u, 0u);
    add_obj8(g, OBJ_SUB_STATE, 1);
    add_obj8(g, OBJ_SUB_STATE, 1);
    set_obj8(g, OBJ_TILE_BASE, 0x30u);
    set_obj8(g, OBJ_ATTR, 0x2Cu);
    g->a = (high_byte((uint16_t)X_CAPTURED_SWITCH_TO_ZERO_PLAYER_HITBOX) << 8) | 0x2Cu;
}

ROUTINE(zero_scene_wait_message) {
    if ((ram8(g, WRAM_MESSAGE_STATE) & 0x80u) == 0u) {
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_obj8(g, OBJ_SUB_STATE, 1);
        set_a8(g, obj8(g, 0x43u));
        zero_scene_set_anim(g);
        return;
    }
    uint8_t index = 0u;
    if ((ram8(g, WRAM_MESSAGE_PAUSED) != 0u || ram8(g, WRAM_MESSAGE_CUE) != 1u) && obj8(g, OBJ_FRAME_FLAGS) == 0u) {
        index = (uint8_t)g->y;
    } else {
        step_anim(g);
        index = (uint8_t)g->y;
    }
    g->y = index;
    draw_on_screen(g);
}

ROUTINE(zero_scene_limit_fall_speed) {
    if (((uint16_t)(0xFA80u - obj16(g, OBJ_Y_SPEED)) & 0x8000u) == 0u) {
        set_obj16(g, OBJ_Y_SPEED, 0xFA80u);
    }
    g->a = 0xFA80u;
}

ROUTINE(zero_scene_set_anim) {
    set_anim(g);
    zero_scene_load_tiles(g);
    draw_on_screen(g);
}

ROUTINE(zero_scene_step_anim) {
    g->y = (uint8_t)g->y;
    step_anim(g);
    zero_scene_load_tiles(g);
    draw_on_screen(g);
}

ROUTINE(zero_scene_load_tiles) {
    uint8_t value = obj8(g, 0x45u);
    set_obj8(g, 0x45u, obj8(g, OBJ_FRAME) & 0x7Fu);
    uint8_t index = 0u;
    if (obj8(g, 0x45u) == value && obj8(g, OBJ_TILE_SET) == obj8(g, 0x44u)) {
        index = (uint8_t)g->y;
    } else {
        load_frame_tiles(g);
        index = (uint8_t)g->y;
    }
    set_obj8(g, 0x44u, obj8(g, OBJ_TILE_SET));
    g->y = index;
}

ROUTINE(zero_scene_use_main_look) {
    set_obj8(g, OBJ_SPRITE_SET, 0x4Au);
    set_obj8(g, OBJ_TILE_SET, 0xA8u);
    set_obj8(g, 0x44u, 0xA8u);
    set_obj8(g, OBJ_TILE_SET + 1u, 0xD6u);
    set_obj8(g, OBJ_GROUP, 0xFFu);
    set_obj8(g, OBJ_HITBOX, 0x0Eu);
    set_obj8(g, OBJ_HITBOX + 1u, 0xB4u);
}

ROUTINE(zero_scene_use_other_look) {
    set_obj8(g, OBJ_SPRITE_SET, 0x4Bu);
    set_obj8(g, OBJ_TILE_SET, 0x47u);
    set_obj8(g, 0x44u, 0x47u);
    set_obj8(g, OBJ_TILE_SET + 1u, 0xDBu);
    set_obj8(g, OBJ_GROUP, 0xFFu);
    set_obj8(g, OBJ_HITBOX, 0x0Eu);
    set_obj8(g, OBJ_HITBOX + 1u, 0xB4u);
}

ROUTINE(zero_scene_use_x_look) {
    set_obj8(g, OBJ_SPRITE_SET, 0u);
    set_obj8(g, OBJ_TILE_SET, 0x45u);
    set_obj8(g, OBJ_TILE_SET + 1u, 0xCEu);
}

ROUTINE(zero_scene_use_captured_x_look) {
    set_obj8(g, OBJ_SPRITE_SET, 0x33u);
    set_obj8(g, OBJ_TILE_SET, 0x34u);
    set_obj8(g, OBJ_TILE_SET + 1u, 0xD3u);
}

ROUTINE(reload_weapon_tiles_long) {
    reload_weapon_tiles(g);
}

ROUTINE(reload_weapon_tiles) {
    uint8_t index = 0u;
    uint8_t value = 0u;
    if (ram8(g, WRAM_PLAYER_WEAPON) == 0u) {
        value = ram8(g, WRAM_PLAYER_WEAPON);
        index = (uint8_t)g->y;
    } else {
        g->y = (uint8_t)(ram8(g, WRAM_PLAYER_WEAPON) + 0x3Eu);
        queue_uploads_long(g);
        value = (uint8_t)g->a;
        index = (uint8_t)g->y;
    }
    set_a8(g, value);
    g->y = index;
}
