#include "helpers.h"

ROUTINE(update_mac) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: mac_start(g); break;
    case 2u:
    case 6u:
    case 8u:
    case 0x0Au: mac_run(g); break;
    case 4u: mac_defeat(g); break;
    default: break;
    }
}

ROUTINE(mac_start) {
    init_object(g);
    set_obj8(g, 0x37u, 0u);
    set_obj8(g, 0x39u, obj8(g, OBJ_WEAKNESS));
    if (obj8(g, OBJ_PARAM) == 0u) {
        set_obj16(g, OBJ_Y, 0u);
        g->a = 0x1140u;
        force_walk_to_x(g);
    }
    set_obj8(g, OBJ_LAYER, 6u);
    set_obj8(g, OBJ_HITBOX, 3u);
    set_obj8(g, OBJ_HITBOX + 1u, 0xCFu);
    set_obj8(g, 0x38u, obj8(g, OBJ_ATTR));
    uint8_t value = 0u;
    if (obj8(g, OBJ_PARAM) != 0u) {
        set_obj8(g, 0x34u, 0x3Cu);
        value = 0x0Cu;
    } else {
        value = 0u;
    }
    start_anim(g, value);
}

ROUTINE(mac_run) {
    if (obj8(g, OBJ_PARAM) == 0u) {
        set_a8(g, obj8(g, OBJ_PARAM));
        g->x = obj8(g, OBJ_SUB_STATE);
        switch (obj8(g, OBJ_SUB_STATE)) {
        case 0u: mac_scene_set_up(g); break;
        case 2u: mac_scene_wait_for_player(g); break;
        case 4u: mac_scene_open_message(g); break;
        case 6u: mac_scene_wait_for_message(g); break;
        case 8u: mac_scene_pause(g); break;
        case 0x0Au: mac_scene_shoot_player(g); break;
        case 0x0Cu: mac_scene_wait_for_carrier(g); break;
        case 0x0Eu: mac_scene_leave_begin(g); break;
        case 0x10u: mac_scene_leave(g); break;
        case 0x12u: mac_scene_end(g); break;
        default: break;
        }
        return;
    }
    blink_boss_after_hit(g);
    uint8_t value = 0u;
    if (obj8(g, 0x37u) != 0u) {
        value = obj8(g, 0x37u);
    } else {
        set_obj8(g, OBJ_WEAKNESS, obj8(g, 0x39u));
        value = obj8(g, 0x39u);
    }
    set_a8(g, value);
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: mac_fight_enter(g); break;
    case 2u: mac_fight_enter_fall(g); break;
    case 4u: mac_fight_wait(g); break;
    case 6u: mac_fight_attack(g); break;
    default: break;
    }
}

ROUTINE(mac_scene_set_up) {
    set_ram16(g, 0x1CD98u, ram16(g, WRAM_CAMERA_TARGET_MIN_X));
    set_ram16(g, 0x1CD9Au, ram16(g, WRAM_CAMERA_TARGET_MAX_X));
    set_ram16(g, WRAM_CAMERA_TARGET_MIN_X, 0x1120u);
    set_ram16(g, WRAM_CAMERA_TARGET_MAX_X, 0x1120u);
    set_obj16(g, OBJ_X, 0x11F0u);
    set_obj16(g, OBJ_Y, 0x06A0u);
    set_obj8(g, 0x34u, 0x78u);
    add_obj8(g, OBJ_SUB_STATE, 1);
    add_obj8(g, OBJ_SUB_STATE, 1);
    draw_on_screen(g);
}

ROUTINE(mac_scene_wait_for_player) {
    add_obj8(g, 0x34u, -1);
    if (obj8(g, 0x34u) == 0u) {
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_obj8(g, OBJ_SUB_STATE, 1);
    }
    draw_on_screen(g);
}

ROUTINE(mac_scene_open_message) {
    add_obj8(g, OBJ_SUB_STATE, 1);
    add_obj8(g, OBJ_SUB_STATE, 1);
    set_ram8(g, 8u, 0x34u);
    set_a8(g, 0x34u);
    open_message_window(g);
    draw_on_screen(g);
}

ROUTINE(mac_scene_wait_for_message) {
    if ((ram8(g, WRAM_MESSAGE_STATE) & 0x80u) == 0u) {
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_obj8(g, OBJ_SUB_STATE, 1);
        set_obj8(g, 0x34u, 0x3Cu);
    }
    draw_on_screen(g);
}

ROUTINE(mac_scene_pause) {
    add_obj8(g, 0x34u, -1);
    uint8_t index = 0u;
    if (obj8(g, 0x34u) != 0u) {
        index = (uint8_t)g->y;
    } else {
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_obj8(g, OBJ_SUB_STATE, 1);
        set_ram16(g, WRAM_CAMERA_TARGET_MIN_X, 0x1120u);
        set_ram16(g, WRAM_CAMERA_TARGET_MAX_X, 0x1120u);
        g->a = 0x110Bu;
        set_anim(g);
        index = (uint8_t)g->y;
    }
    g->y = index;
    draw_on_screen(g);
}

ROUTINE(mac_scene_shoot_player) {
    step_anim(g);
    uint16_t second = g->y;
    uint8_t value = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x40u) == 0u) {
        value = high_byte(g->a);
    } else {
        find_enemy_shot_slot(g);
        if (!g->z) {
            value = high_byte(g->a);
        } else {
            set_near8(g, g->x, near8(g, g->x) + 1u);
            set_near8(g, g->x + OBJ_PARAM, 0x80u);
            set_near8(g, g->x + OBJ_TYPE, 0x1Cu);
            set_near8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR));
            set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
            set_near8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
            add_ram8(g, WRAM_VEHICLE_ACTIVE, 1);
            set_ram8(g, WRAM_VEHICLE_TYPE, 1u);
            set_ram8(g, WRAM_VEHICLE_STATE, 2u);
            set_ram8(g, WRAM_VEHICLE_SUB_STATE, 0u);
            set_ram8(g, WRAM_VEHICLE_STEP, 0u);
            set_ram16(g, WRAM_RIDE_ARMOUR_FLAGS + 1u, g->x);
            set_ram16(g, 0x0CE6u, g->dp);
            set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X) - 0x0018u);
            set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y) + 4u);
            value = high_byte(near16(g, g->x + OBJ_Y));
        }
    }
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        index = second;
    } else {
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_obj8(g, OBJ_SUB_STATE, 1);
        g->a = (value << 8) | 1u;
        set_anim(g);
        index = (uint8_t)g->y;
    }
    g->y = index;
    draw_on_screen(g);
}

ROUTINE(mac_scene_wait_for_carrier) {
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

ROUTINE(mac_scene_leave_begin) {
    add_obj8(g, OBJ_SUB_STATE, 1);
    add_obj8(g, OBJ_SUB_STATE, 1);
    start_anim(g, 7u);
    mac_scene_leave(g);
}

ROUTINE(mac_scene_leave) {
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        step_anim(g);
        draw_on_screen(g);
        return;
    }
    add_obj8(g, OBJ_SUB_STATE, 1);
    add_obj8(g, OBJ_SUB_STATE, 1);
    set_a8(g, 0xF6u);
    g->y = 1u;
    sound_queue_long(g);
    set_a8(g, 0xF1u);
    sound_queue_long(g);
}

ROUTINE(mac_scene_end) {
    if (ram8(g, WRAM_VEHICLE_ACTIVE) != 0u) {
        return;
    }
    set_obj8(g, OBJ_STATE, 4u);
    set_obj8(g, OBJ_SUB_STATE, 4u);
    set_ram16(g, WRAM_CAMERA_TARGET_MAX_X, ram16(g, 0x1CD9Au));
    set_a8(g, 0x31u);
    sound_play_song_long(g);
}

ROUTINE(mac_fight_enter) {
    step_anim(g);
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u) {
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_obj8(g, OBJ_SUB_STATE, 1);
        set_obj8(g, 0x34u, 0x78u);
        set_obj8(g, OBJ_Y_ACCEL, 0x40u);
    }
    draw_on_screen(g);
}

ROUTINE(mac_fight_enter_fall) {
    move_brake_both(g);
    collide_terrain(g);
    uint8_t index = 0u;
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 4u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_obj8(g, OBJ_SUB_STATE, 1);
        start_anim(g, 4u);
        uint16_t second = g->y;
        player_resume(g);
        index = second;
    }
    g->y = index;
    draw_on_screen(g);
}

ROUTINE(mac_fight_wait) {
    mac_check_touch(g);
    object_face_player(g);
    add_obj8(g, 0x34u, -1);
    if (obj8(g, 0x34u) == 0u) {
        random(g);
        set_obj8(g, OBJ_STEP, rom8(g, MAC_FIGHT_WAIT_DATA + ((uint8_t)g->a & 0x0Fu)));
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_obj8(g, OBJ_SUB_STATE, 1);
    }
    draw_on_screen(g);
}

ROUTINE(mac_fight_attack) {
    mac_check_touch(g);
    if (g->c) {
        draw_on_screen(g);
        return;
    }
    object_face_player(g);
    switch (obj8(g, OBJ_STEP)) {
    case 0u: mac_jump_begin(g); break;
    case 2u:
    case 0x14u: mac_jump_wait_anim(g); break;
    case 4u: mac_jump_rise(g); break;
    case 6u: mac_jump_fall_and_fire(g); break;
    case 8u: mac_big_shot_fire(g); break;
    case 0x0Au: mac_big_shot_wait(g); break;
    case 0x0Cu:
    case 0x10u: mac_rapid_fire(g); break;
    case 0x0Eu: mac_rapid_fire_begin(g); break;
    case 0x12u: mac_leap_begin(g); break;
    case 0x16u: mac_leap_fly(g); break;
    default: break;
    }
}

ROUTINE(mac_jump_begin) {
    start_anim(g, 3u);
    set_obj16(g, OBJ_Y_SPEED, 0x0700u);
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_Y_ACCEL, 0x0040u);
    add_obj16(g, OBJ_STEP, 1);
    add_obj16(g, OBJ_STEP, 1);
    draw_on_screen(g);
}

ROUTINE(mac_jump_wait_anim) {
    step_anim(g);
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u) {
        add_obj8(g, OBJ_STEP, 1);
        add_obj8(g, OBJ_STEP, 1);
    }
    draw_on_screen(g);
}

ROUTINE(mac_jump_rise) {
    move_brake_both(g);
    collide_terrain(g);
    if ((obj8(g, OBJ_Y_SPEED + 1u) & 0x80u) != 0u) {
        set_obj8(g, 0x34u, 8u);
        set_obj8(g, OBJ_FLOOR_SNAP_OFF, 8u);
        add_obj8(g, OBJ_STEP, 1);
        add_obj8(g, OBJ_STEP, 1);
    }
    draw_on_screen(g);
}

ROUTINE(mac_jump_fall_and_fire) {
    move_brake_both(g);
    collide_terrain(g);
    uint16_t second = g->y;
    mac_limit_fall_speed(g);
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 4u) != 0u) {
        start_anim(g, 4u);
        set_obj8(g, OBJ_SUB_STATE, 4u);
        set_obj8(g, OBJ_STEP, 0u);
        set_obj8(g, 0x34u, 0x3Cu);
        g->y = (uint8_t)g->y;
        draw_on_screen(g);
        return;
    }
    add_obj8(g, 0x34u, -1);
    uint8_t index = 0u;
    if (obj8(g, 0x34u) != 0u) {
        index = second;
    } else {
        set_obj8(g, 0x34u, 8u);
        mac_spawn_shot(g);
        start_anim(g, 5u);
        index = (uint8_t)g->y;
    }
    g->y = index;
    draw_on_screen(g);
}

ROUTINE(mac_big_shot_fire) {
    mac_spawn_big_shot(g);
    start_anim(g, 6u);
    add_obj8(g, OBJ_STEP, 1);
    add_obj8(g, OBJ_STEP, 1);
    set_obj8(g, 0x34u, 0x78u);
    set_obj8(g, 0x35u, 8u);
    draw_on_screen(g);
}

ROUTINE(mac_big_shot_wait) {
    add_obj8(g, 0x34u, -1);
    if (obj8(g, 0x34u) == 0u) {
        add_obj8(g, OBJ_STEP, 1);
        add_obj8(g, OBJ_STEP, 1);
        set_obj8(g, 0x34u, 8u);
    }
    step_anim(g);
    draw_on_screen(g);
}

ROUTINE(mac_rapid_fire) {
    add_obj8(g, 0x34u, -1);
    uint8_t index = 0u;
    if (obj8(g, 0x34u) != 0u) {
        index = (uint8_t)g->y;
    } else {
        add_obj8(g, 0x35u, -1);
        if (obj8(g, 0x35u) == 0u) {
            start_anim(g, 4u);
            set_obj8(g, OBJ_SUB_STATE, 4u);
            set_obj8(g, OBJ_STEP, 0u);
            set_obj8(g, 0x34u, 0x3Cu);
            g->y = (uint8_t)g->y;
            draw_on_screen(g);
            return;
        }
        set_obj8(g, 0x34u, 8u);
        mac_spawn_shot(g);
        index = (uint8_t)g->y;
    }
    g->y = index;
    step_anim(g);
    draw_on_screen(g);
}

ROUTINE(mac_rapid_fire_begin) {
    start_anim(g, 6u);
    add_obj8(g, OBJ_STEP, 1);
    add_obj8(g, OBJ_STEP, 1);
    set_obj8(g, 0x34u, 8u);
    set_obj8(g, 0x35u, 8u);
    draw_on_screen(g);
}

ROUTINE(mac_leap_begin) {
    uint16_t value = 0u;
    if (((uint16_t)(ram16(g, WRAM_PLAYER_X) - obj16(g, OBJ_X)) & 0x8000u) == 0u) {
        value = ram16(g, WRAM_PLAYER_X) - obj16(g, OBJ_X);
    } else {
        value = 0u - (ram16(g, WRAM_PLAYER_X) - obj16(g, OBJ_X));
    }
    uint8_t index = 0u;
    if ((int16_t)(value - 0x0080u) < 0) {
        if ((int16_t)(value - 0x0040u) < 0) {
            index = 8u;
        } else {
            index = 4u;
        }
    } else {
        index = 0u;
    }
    uint16_t value_2 = 0u;
    if ((obj16(g, OBJ_GROUP) & 0x4000u) == 0u) {
        value_2 = rom16(g, MAC_LEAP_BEGIN_DATA + index);
    } else {
        value_2 = 0u - rom16(g, MAC_LEAP_BEGIN_DATA + index);
    }
    set_obj16(g, OBJ_X_SPEED, value_2);
    set_obj16(g, OBJ_Y_SPEED, rom16(g, MAC_LEAP_BEGIN_DATA_2 + index));
    move_brake_both(g);
    collide_terrain(g);
    mac_limit_fall_speed(g);
    add_obj8(g, OBJ_STEP, 1);
    add_obj8(g, OBJ_STEP, 1);
    start_anim(g, 3u);
    draw_on_screen(g);
}

ROUTINE(mac_leap_fly) {
    move_brake_both(g);
    collide_terrain(g);
    mac_limit_fall_speed(g);
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 4u) == 0u) {
        draw_on_screen(g);
        return;
    }
    set_obj8(g, 0x34u, 8u);
    start_anim(g, 4u);
    set_obj8(g, OBJ_SUB_STATE, 4u);
    set_obj8(g, OBJ_STEP, 0u);
    set_obj8(g, 0x34u, 0x3Cu);
    g->y = (uint8_t)g->y;
    draw_on_screen(g);
}

ROUTINE(mac_check_touch) {
    g->y = (uint8_t)g->y;
    take_shot_hits(g);
    uint16_t second = g->y;
    if (g->n) {
        set_obj8(g, OBJ_STATE, 4u);
        set_obj8(g, OBJ_SUB_STATE, 0u);
        set_obj8(g, OBJ_STEP, 0u);
        g->c = true;
        return;
    }
    uint8_t index = 0u;
    if (!g->z) {
        play_sound_here(g, 0x21u);
        set_obj8(g, 0x37u, 0x3Cu);
        set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xF1u);
        set_obj8(g, OBJ_WEAKNESS, 1u);
        index = second;
    } else {
        hurt_player_on_touch(g);
        index = (uint8_t)g->y;
    }
    g->y = index;
    g->c = false;
}

ROUTINE(mac_limit_fall_speed) {
    if (((uint16_t)(0xFA00u - obj16(g, OBJ_Y_SPEED)) & 0x8000u) == 0u) {
        set_obj16(g, OBJ_Y_SPEED, 0xFA00u);
    }
    g->a = 0xFA00u;
}

ROUTINE(mac_spawn_big_shot) {
    set_ram8(g, 0u, 0u);
    find_enemy_shot_slot(g);
    uint16_t slot = g->x;
    uint8_t value_2 = 0u;
    uint8_t value_3 = 0u;
    if (!g->z) {
        value_2 = high_byte(g->a);
        value_3 = (uint8_t)g->a;
    } else {
        set_near8(g, slot, near8(g, slot) + 1u);
        set_near8(g, slot + OBJ_PARAM, ram8(g, 0u));
        set_near8(g, slot + OBJ_TYPE, 0x1Cu);
        set_near8(g, slot + OBJ_ATTR, obj8(g, 0x38u));
        set_near8(g, slot + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
        set_near8(g, slot + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
        uint16_t value = 0u;
        if ((obj16(g, OBJ_GROUP) & 0x4000u) == 0u) {
            value = 0xFFE8u;
        } else {
            value = 0x0018u;
        }
        set_near16(g, slot + OBJ_X, value + obj16(g, OBJ_X));
        set_near16(g, slot + OBJ_Y, obj16(g, OBJ_Y) + 4u);
        direction_to_player(g);
        uint16_t value_5 = ((uint8_t)g->a & 0x1Fu) << 2;
        set_near16(g, slot + OBJ_X_SPEED, rom16(g, DIRECTION_X_SPEEDS + value_5) << 2);
        uint16_t value_4 = rom16(g, DIRECTION_Y_SPEEDS + value_5) << 2;
        set_near16(g, slot + OBJ_Y_SPEED, value_4);
        value_2 = high_byte(value_4);
        value_3 = value_4;
    }
    g->a = (value_2 << 8) | value_3;
}

ROUTINE(mac_spawn_shot) {
    uint16_t second = g->y;
    set_ram8(g, 0u, 1u);
    find_enemy_shot_slot(g);
    uint16_t slot = g->x;
    uint16_t index = 0u;
    uint8_t value_2 = 0u;
    uint8_t value_3 = 0u;
    if (!g->z) {
        value_2 = high_byte(g->a);
        value_3 = (uint8_t)g->a;
        index = (uint8_t)second;
    } else {
        set_near8(g, slot, near8(g, slot) + 1u);
        set_near8(g, slot + OBJ_PARAM, ram8(g, 0u));
        set_near8(g, slot + OBJ_TYPE, 0x1Cu);
        set_near8(g, slot + OBJ_ATTR, obj8(g, 0x38u));
        set_near8(g, slot + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
        set_near8(g, slot + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
        uint16_t value = 0u;
        if ((obj16(g, OBJ_GROUP) & 0x4000u) == 0u) {
            value = 0xFFE8u;
        } else {
            value = 0x0018u;
        }
        set_near16(g, slot + OBJ_X, value + obj16(g, OBJ_X));
        set_near16(g, slot + OBJ_Y, obj16(g, OBJ_Y) + 4u);
        direction_to_player(g);
        uint16_t value_5 = ((uint8_t)g->a & 0x1Fu) << 2;
        set_near16(g, slot + OBJ_X_SPEED, rom16(g, DIRECTION_X_SPEEDS + value_5) << 2);
        uint16_t value_4 = rom16(g, DIRECTION_Y_SPEEDS + value_5) << 2;
        set_near16(g, slot + OBJ_Y_SPEED, value_4);
        value_2 = high_byte(value_4);
        value_3 = value_4;
        index = slot;
    }
    g->a = (value_2 << 8) | value_3;
    g->y = (uint8_t)index;
}

ROUTINE(mac_defeat) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: mac_defeat_begin(g); break;
    case 2u: mac_defeat_explode(g); break;
    case 4u: mac_defeat_remove(g); break;
    default: break;
    }
}

ROUTINE(mac_defeat_begin) {
    set_obj8(g, 0x34u, 0xB4u);
    add_obj8(g, OBJ_SUB_STATE, 1);
    add_obj8(g, OBJ_SUB_STATE, 1);
    start_anim(g, 0x0Du);
    mac_defeat_explode(g);
}

ROUTINE(mac_defeat_explode) {
    set_ram16(g, 0u, 0u);
    set_ram16(g, 2u, 0u);
    set_ram16(g, 4u, 0x001Fu);
    set_ram16(g, 6u, 0x001Fu);
    set_ram16(g, 8u, 7u);
    spawn_random_explosions(g);
    add_obj8(g, 0x34u, -1);
    if (obj8(g, 0x34u) == 0u) {
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_obj8(g, OBJ_SUB_STATE, 1);
    }
    draw_on_screen(g);
}

ROUTINE(mac_defeat_remove) {
    remove_object(g);
}
