#include "helpers.h"

ROUTINE(update_opening_door_pair) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: opening_door_pair_start(g); break;
    case 2u: opening_door_pair_wait(g); break;
    case 4u: opening_door_pair_open(g); break;
    case 6u: opening_door_pair_pass(g); break;
    case 8u: opening_door_pair_close(g); break;
    case 0x0Au: opening_door_pair_remove(g); break;
    case 0x0Cu: opening_door_pair_delay(g); break;
    case 0x0Eu: opening_door_pair_wait_for_camera(g); break;
    default: break;
    }
    if (obj8(g, OBJ_STATE) == 0x0Au) {
        opening_door_pair_remove(g);
        return;
    }
    check_far_off_screen(g);
    if (!g->c) {
        return;
    }
    remove_and_respawn(g);
}

ROUTINE(opening_door_pair_remove) {
    remove_object(g);
}

ROUTINE(opening_door_pair_start) {
    set_obj8(g, OBJ_STATE, 0x0Eu);
    set_obj16(g, OBJ_X_SPEED, obj16(g, OBJ_X));
    set_obj16(g, OBJ_HITBOX, (uint16_t)OPENING_DOOR_PAIR_START_DATA);
    set_obj16(g, OBJ_Y_ACCEL, 0x00B4u);
}

ROUTINE(opening_door_pair_wait) {
    uint16_t second_2 = g->y;
    uint8_t index = 0u;
    if (ram8(g, WRAM_PLAYER_SUB_STATE) == 0x58u) {
        index = (uint8_t)g->y;
    } else if ((ram8(g, WRAM_PLAYER_SCENE_FLAGS) & 0x10u) != 0u) {
        index = (uint8_t)g->y;
    } else if (ram8(g, WRAM_PLAYER_INVULNERABLE) != 0u && ram8(g, WRAM_PLAYER_BLINK_TIMER) == 0u) {
        index = (uint8_t)g->y;
    } else {
        g->x = 0x09D8u;
        check_overlap(g);
        if (g->c) {
            player_hold_for_scene(g);
            set_obj16(g, OBJ_Y_SPEED, ram16(g, WRAM_PLAYER_X_SPEED));
            g->y = ram16(g, WRAM_PLAYER_WEAPON) + 0x0100u;
            load_palette_set(g);
            uint16_t second = g->y;
            set_ram8(g, WRAM_PLAYER_VISIBLE, ram8(g, WRAM_PLAYER_VISIBLE) | 1u);
            set_ram8(g, WRAM_FREEZE_SHOTS, 1u);
            set_ram8(g, WRAM_FREEZE_ENEMY_SHOTS, 1u);
            set_ram8(g, WRAM_FREEZE_ITEMS, 1u);
            set_ram8(g, WRAM_FREEZE_EFFECTS, 1u);
            set_ram8(g, WRAM_FREEZE_SMALL_OBJECTS, 1u);
            set_ram8(g, WRAM_FREEZE_ENEMIES, 1u);
            clear_enemies(g);
            clear_enemy_shots(g);
            clear_shots(g);
            if (ram8(g, WRAM_PLAYER_WEAPON) == 6u) {
                set_ram8(g, WRAM_PLAYER_CHARGE_STATE, 0u);
                set_ram8(g, WRAM_PLAYER_CHARGE_FLASH_LEVEL, 0u);
            }
            set_obj8(g, OBJ_ACTIVE, 0xFFu);
            set_obj8(g, OBJ_STATE, 4u);
            g->y = (uint8_t)second;
            return;
        }
        index = second_2;
    }
    g->y = index;
}

ROUTINE(opening_door_pair_open) {
    player_resume(g);
    player_grab(g);
    set_obj8(g, OBJ_STATE, 6u);
    set_ram16(g, WRAM_PLAYER_X_SPEED, 0x0074u);
    set_ram16(g, WRAM_CAMERA_TARGET_MAX_X, obj16(g, OBJ_X_SPEED) + 8u);
    set_ram16(g, WRAM_CAMERA_TARGET_MIN_X, ram16(g, WRAM_CAMERA_TARGET_MAX_X));
}

ROUTINE(opening_door_pair_pass) {
    uint16_t own_page = g->dp;
    g->dp = 0x09D8u;
    move_object_x(g);
    g->dp = own_page;
    if (ram16(g, WRAM_CAMERA_X) == ram16(g, WRAM_CAMERA_TARGET_MAX_X)) {
        set_obj8(g, OBJ_STATE, 8u);
        set_obj16(g, OBJ_X, obj16(g, OBJ_X_SPEED) + 0x0010u);
        player_let_go(g);
        player_enter_door(g);
    }
}

ROUTINE(opening_door_pair_close) {
    player_end_scene_wait(g);
    set_ram8(g, WRAM_FREEZE_SHOTS, 0u);
    set_ram8(g, WRAM_FREEZE_ENEMY_SHOTS, 0u);
    set_ram8(g, WRAM_FREEZE_ENEMIES, 0u);
    set_ram8(g, WRAM_FREEZE_EFFECTS, 0u);
    set_ram8(g, WRAM_FREEZE_ITEMS, 0u);
    set_ram8(g, WRAM_FREEZE_SMALL_OBJECTS, 0u);
    set_ram16(g, WRAM_PLAYER_X_SPEED, obj16(g, OBJ_Y_SPEED));
    set_obj16(g, OBJ_X, obj16(g, OBJ_X) + 0x0400u);
    set_ram8(g, WRAM_WEAPON_SWITCH_OFF, 0u);
    set_ram8(g, WRAM_SHOT_BUFFERS_USED, 0u);
    set_ram8(g, WRAM_SHOTS_AFTER_ENEMIES, 0u);
    set_ram8(g, WRAM_PLAYER_SCENE_FLAGS, ram8(g, WRAM_PLAYER_SCENE_FLAGS) & 0xFBu);
    if (obj8(g, OBJ_PARAM) != 0u) {
        set_obj8(g, OBJ_STATE, 0x0Au);
        set_ram8(g, WRAM_SCENE_VARS, 1u);
        return;
    }
    add_obj8(g, OBJ_PARAM, 1);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj16(g, OBJ_X_SPEED, obj16(g, OBJ_X_SPEED) + 0x0100u);
    set_obj16(g, OBJ_X, obj16(g, OBJ_X_SPEED));
}

ROUTINE(opening_door_pair_delay) {
    add_obj16(g, OBJ_Y_ACCEL, -1);
    uint8_t index = 0u;
    if (obj16(g, OBJ_Y_ACCEL) != 0u) {
        index = (uint8_t)g->y;
    } else {
        uint16_t own_page = g->dp;
        g->dp = 0x09D8u;
        start_anim(g, 0x52u);
        g->dp = own_page;
        set_ram8(g, WRAM_PLAYER_SAVED_STATE, 4u);
        set_ram8(g, WRAM_PLAYER_SCENE_FLAGS, 0u);
        set_obj8(g, OBJ_STATE, 4u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(opening_door_pair_wait_for_camera) {
    if (ram16(g, WRAM_CAMERA_X) >= 0x1400u) {
        set_ram8(g, WRAM_SCENE_VARS, 1u);
        set_obj8(g, OBJ_STATE, 0x0Au);
    }
}
