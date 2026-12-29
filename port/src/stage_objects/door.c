#include "helpers.h"

ROUTINE(update_door) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: door_start(g); break;
    case 2u: door_wait(g); break;
    case 4u: door_open(g); break;
    case 6u: door_pass(g); break;
    case 8u: door_close(g); break;
    case 0x0Au: door_remove(g); break;
    case 0x0Cu: door_nothing(g); break;
    default: break;
    }
    if (obj8(g, OBJ_STATE) == 0x0Au) {
        door_remove(g);
        return;
    }
    if (obj8(g, OBJ_PARAM) != 0x87u) {
        check_far_off_screen(g);
        if (g->c) {
            remove_and_respawn(g);
        }
    }
}

ROUTINE(door_remove) {
    remove_object(g);
}

ROUTINE(door_start) {
    set_obj8(g, OBJ_STATE, 2u);
    uint8_t index = 0u;
    uint8_t index_2 = 0u;
    if (obj8(g, OBJ_TYPE) == 7u) {
        index = 0x19u;
        index_2 = 0x1Bu;
    } else {
        index = 0x56u;
        index_2 = 0x4Cu;
    }
    set_obj8(g, OBJ_SPRITE_SET, index_2);
    set_obj8(g, OBJ_TILE_BASE, ram8(g, 0x18200u + index));
    set_obj8(g, OBJ_ATTR, ram8(g, 0x18300u + index) | 0x20u);
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj16(g, OBJ_X_SPEED, obj16(g, OBJ_X));
    uint16_t value = 0u;
    if (obj8(g, OBJ_PARAM) != 0x11u) {
        value = (uint16_t)DOOR_START_DATA;
    } else {
        value = (uint16_t)DOOR_START_DATA_2;
    }
    set_obj16(g, OBJ_HITBOX, value);
    g->a = (high_byte(value) << 8) | 0u;
    set_anim(g);
}

ROUTINE(door_wait) {
    uint16_t second_2 = g->y;
    uint8_t index = 0u;
    if ((ram8(g, WRAM_MESSAGE_FLAGS + 1u) & 1u) != 0u) {
        index = (uint8_t)g->y;
    } else if (ram8(g, WRAM_PLAYER_SUB_STATE) == 0x58u) {
        index = (uint8_t)g->y;
    } else if (ram8(g, WRAM_PLAYER_SUB_STATE) == 0x12u) {
        index = (uint8_t)g->y;
    } else if ((ram8(g, WRAM_PLAYER_SCENE_FLAGS) & 0x10u) != 0u) {
        index = (uint8_t)g->y;
    } else if (ram8(g, WRAM_PLAYER_INVULNERABLE) != 0u && ram8(g, WRAM_PLAYER_BLINK_TIMER) == 0u) {
        index = (uint8_t)g->y;
    } else {
        if (((uint16_t)((obj16(g, OBJ_Y) - 8u) - ram16(g, WRAM_PLAYER_Y)) & 0x8000u) == 0u) {
            return;
        }
        g->x = 0x09D8u;
        check_overlap(g);
        if (g->c) {
            player_hold_for_scene(g);
            set_ram8(g, WRAM_SCENE_VARS + 10u, ram8(g, WRAM_SCENE_VARS + 10u) | 0x80u);
            set_obj16(g, OBJ_Y_SPEED, ram16(g, WRAM_PLAYER_X_SPEED));
            load_weapon_palette_long(g);
            uint16_t second_3 = g->y;
            set_ram8(g, WRAM_PLAYER_VISIBLE, ram8(g, WRAM_PLAYER_VISIBLE) | 1u);
            set_ram8(g, WRAM_FREEZE_SHOTS, 1u);
            set_ram8(g, WRAM_FREEZE_ENEMY_SHOTS, 1u);
            set_ram8(g, WRAM_FREEZE_ITEMS, 1u);
            set_ram8(g, WRAM_FREEZE_EFFECTS, 1u);
            set_ram8(g, WRAM_FREEZE_SMALL_OBJECTS, 1u);
            door_freezes_enemies(g);
            if (!g->z) {
                set_ram8(g, WRAM_FREEZE_ENEMIES, (uint8_t)g->a);
            }
            clear_enemies(g);
            clear_enemy_shots(g);
            clear_shots(g);
            set_obj8(g, OBJ_ACTIVE, 0xFFu);
            set_obj8(g, OBJ_STATE, 4u);
            uint8_t index_2 = 0u;
            if ((obj8(g, OBJ_PARAM) & 0x40u) != 0u) {
                index_2 = second_3;
            } else {
                door_draw_open(g);
                uint16_t second = g->y;
                if ((obj8(g, OBJ_PARAM) & 0x1Fu) == 0x11u) {
                    index_2 = (uint8_t)g->y;
                } else {
                    draw_on_screen(g);
                    index_2 = second;
                }
            }
            uint8_t index_3 = 0u;
            if ((obj8(g, OBJ_PARAM) & 0x80u) == 0u) {
                index_3 = index_2;
            } else {
                set_a8(g, 0xF6u);
                g->y = 1u;
                sound_queue_long(g);
                set_a8(g, 0xF1u);
                sound_queue_long(g);
                index_3 = 1u;
            }
            play_sound_centred(g, 0x36u);
            g->y = index_3;
            return;
        }
        index = second_2;
    }
    g->y = index;
}

ROUTINE(door_open) {
    if ((obj8(g, OBJ_PARAM) & 0x40u) == 0u) {
        step_anim(g);
        if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
            if ((obj8(g, OBJ_PARAM) & 0x1Fu) != 0x11u) {
                draw_on_screen(g);
            }
            return;
        }
    }
    player_resume(g);
    player_grab(g);
    door_draw_open(g);
    set_obj8(g, OBJ_STATE, 6u);
    set_ram16(g, WRAM_PLAYER_X_SPEED, 0x0074u);
    set_ram16(g, WRAM_CAMERA_TARGET_MAX_X, obj16(g, OBJ_X_SPEED) + 8u);
    set_ram16(g, WRAM_CAMERA_TARGET_MIN_X, ram16(g, WRAM_CAMERA_TARGET_MAX_X));
    door_freezes_enemies(g);
    if (g->z) {
        g->a = 0x96BFu;
        g->x = 0x0050u;
        task_start_long(g);
        start_layer_3_scene(g);
    }
}

ROUTINE(door_pass) {
    uint16_t second_2 = g->y;
    uint16_t own_page = g->dp;
    g->dp = 0x09D8u;
    move_object_x(g);
    g->dp = own_page;
    uint8_t index = 0u;
    if (ram16(g, WRAM_CAMERA_X) != ram16(g, WRAM_CAMERA_TARGET_MAX_X)) {
        index = second_2;
    } else {
        g->a = (ram8(g, WRAM_CAMERA_X + 1u) << 8) | 1u;
        set_anim(g);
        uint16_t second = g->y;
        set_obj8(g, OBJ_STATE, 8u);
        set_obj16(g, OBJ_X, obj16(g, OBJ_X_SPEED) + 0x0010u);
        player_let_go(g);
        player_enter_door(g);
        if ((obj8(g, OBJ_PARAM) & 0x80u) == 0u) {
            play_sound_centred(g, 0x36u);
            return;
        }
        play_sound_centred(g, 0x37u);
        index = second;
    }
    g->y = index;
}

ROUTINE(door_close) {
    step_anim(g);
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        if ((obj8(g, OBJ_PARAM) & 0x1Fu) != 0x11u) {
            draw_on_screen(g);
        }
        return;
    }
    uint8_t index = 0u;
    uint8_t index_2 = 0u;
    if ((obj8(g, OBJ_PARAM) & 0x1Fu) == 0x11u) {
        index = (uint8_t)g->y;
    } else {
        door_draw_closed(g);
        if (obj8(g, OBJ_TYPE) != 0x11u) {
            index = (uint8_t)g->y;
        } else {
            if (obj8(g, OBJ_PARAM) == 0x0Au) {
                index_2 = (uint8_t)g->y;
                set_ram8(g, WRAM_FREEZE_EFFECTS, 0u);
                set_ram8(g, WRAM_FREEZE_ITEMS, 0u);
                set_ram8(g, WRAM_FREEZE_SMALL_OBJECTS, 0u);
                set_ram16(g, WRAM_PLAYER_X_SPEED, obj16(g, OBJ_Y_SPEED));
                set_obj16(g, OBJ_X, obj16(g, OBJ_X) + 0x0400u);
                set_ram8(g, WRAM_WEAPON_SWITCH_OFF, 0u);
                set_ram8(g, WRAM_SHOT_BUFFERS_USED, 0u);
                set_ram8(g, WRAM_SHOTS_AFTER_ENEMIES, 0u);
                set_ram8(g, WRAM_PLAYER_SCENE_FLAGS, ram8(g, WRAM_PLAYER_SCENE_FLAGS) & 0xFBu);
                set_obj8(g, OBJ_STATE, 0x0Au);
                g->y = index_2;
                return;
            }
            index = (uint8_t)g->y;
        }
    }
    player_end_scene_wait(g);
    set_ram8(g, WRAM_FREEZE_SHOTS, 0u);
    set_ram8(g, WRAM_FREEZE_ENEMY_SHOTS, 0u);
    set_ram8(g, WRAM_FREEZE_ENEMIES, 0u);
    index_2 = index;
    set_ram8(g, WRAM_FREEZE_EFFECTS, 0u);
    set_ram8(g, WRAM_FREEZE_ITEMS, 0u);
    set_ram8(g, WRAM_FREEZE_SMALL_OBJECTS, 0u);
    set_ram16(g, WRAM_PLAYER_X_SPEED, obj16(g, OBJ_Y_SPEED));
    set_obj16(g, OBJ_X, obj16(g, OBJ_X) + 0x0400u);
    set_ram8(g, WRAM_WEAPON_SWITCH_OFF, 0u);
    set_ram8(g, WRAM_SHOT_BUFFERS_USED, 0u);
    set_ram8(g, WRAM_SHOTS_AFTER_ENEMIES, 0u);
    set_ram8(g, WRAM_PLAYER_SCENE_FLAGS, ram8(g, WRAM_PLAYER_SCENE_FLAGS) & 0xFBu);
    set_obj8(g, OBJ_STATE, 0x0Au);
    g->y = index_2;
}

ROUTINE(door_nothing) {
    (void)g;
}

ROUTINE(door_draw_closed) {
    uint16_t value = 0u;
    if (obj8(g, OBJ_TYPE) == 7u) {
        value = (uint16_t)DOOR_DRAW_CLOSED_DATA;
    } else {
        value = (uint16_t)DOOR_DRAW_CLOSED_DATA_2;
    }
    set_ram16(g, 0u, value);
    set_obj16(g, OBJ_HEALTH, ram8(g, WRAM_STAGE) << 1);
    set_obj16(g, OBJ_HEALTH, (((ram8(g, WRAM_STAGE) << 2) + obj16(g, OBJ_HEALTH)) + (((ram8(g, WRAM_STAGE) & 0x4000u) != 0u) ? 1u : 0u)) + ram16(g, 0u));
    set_ram16(g, 8u, mem16(g, 0x060000u + (uint32_t)obj16(g, OBJ_HEALTH)));
    set_ram16(g, 0u, obj16(g, OBJ_X_SPEED));
    set_ram16(g, 2u, obj16(g, OBJ_Y) - 0x0010u);
    set_block_long(g);
    redraw_front_block_long(g);
    set_ram16(g, 0u, obj16(g, OBJ_X_SPEED) + 0x0010u);
    set_block_long(g);
    redraw_front_block_long(g);
    add_obj16(g, OBJ_HEALTH, 1);
    add_obj16(g, OBJ_HEALTH, 1);
    set_ram16(g, 0u, obj16(g, OBJ_X_SPEED));
    set_ram16(g, 2u, obj16(g, OBJ_Y));
    set_ram16(g, 8u, mem16(g, 0x060000u + (uint32_t)obj16(g, OBJ_HEALTH)));
    set_block_long(g);
    redraw_front_block_long(g);
    set_ram16(g, 0u, obj16(g, OBJ_X_SPEED) + 0x0010u);
    set_block_long(g);
    redraw_front_block_long(g);
    add_obj16(g, OBJ_HEALTH, 1);
    add_obj16(g, OBJ_HEALTH, 1);
    set_ram16(g, 0u, obj16(g, OBJ_X_SPEED));
    set_ram16(g, 2u, obj16(g, OBJ_Y) + 0x0010u);
    set_ram16(g, 8u, mem16(g, 0x060000u + (uint32_t)obj16(g, OBJ_HEALTH)));
    set_block_long(g);
    redraw_front_block_long(g);
    set_ram16(g, 0u, obj16(g, OBJ_X_SPEED) + 0x0010u);
    set_block_long(g);
    redraw_front_block_long(g);
}

ROUTINE(door_draw_open) {
    uint16_t value = 0u;
    if (obj8(g, OBJ_TYPE) == 7u) {
        value = (uint16_t)DOOR_DRAW_OPEN_DATA;
    } else {
        value = (uint16_t)DOOR_DRAW_OPEN_DATA_2;
    }
    set_ram16(g, 2u, value);
    set_ram16(g, 0u, (obj8(g, OBJ_PARAM) & 0x3Fu) << 2);
    set_obj16(g, OBJ_HEALTH, ((((obj8(g, OBJ_PARAM) & 0x3Fu) << 3) + ram16(g, 0u)) + ((((obj8(g, OBJ_PARAM) & 0x3Fu) & 0x2000u) != 0u) ? 1u : 0u)) + ram16(g, 2u));
    set_ram16(g, 8u, mem16(g, 0x060000u + (uint32_t)obj16(g, OBJ_HEALTH)));
    set_ram16(g, 0u, obj16(g, OBJ_X_SPEED));
    set_ram16(g, 2u, obj16(g, OBJ_Y) - 0x0010u);
    set_block_long(g);
    redraw_front_block_long(g);
    add_obj16(g, OBJ_HEALTH, 1);
    add_obj16(g, OBJ_HEALTH, 1);
    set_ram16(g, 8u, mem16(g, 0x060000u + (uint32_t)obj16(g, OBJ_HEALTH)));
    set_ram16(g, 2u, obj16(g, OBJ_Y));
    set_block_long(g);
    redraw_front_block_long(g);
    add_obj16(g, OBJ_HEALTH, 1);
    add_obj16(g, OBJ_HEALTH, 1);
    set_ram16(g, 8u, mem16(g, 0x060000u + (uint32_t)obj16(g, OBJ_HEALTH)));
    set_ram16(g, 2u, obj16(g, OBJ_Y) + 0x0010u);
    set_block_long(g);
    redraw_front_block_long(g);
    add_obj16(g, OBJ_HEALTH, 1);
    add_obj16(g, OBJ_HEALTH, 1);
    set_ram16(g, 8u, mem16(g, 0x060000u + (uint32_t)obj16(g, OBJ_HEALTH)));
    set_ram16(g, 0u, obj16(g, OBJ_X_SPEED) + 0x0010u);
    set_ram16(g, 2u, obj16(g, OBJ_Y) - 0x0010u);
    set_block_long(g);
    redraw_front_block_long(g);
    add_obj16(g, OBJ_HEALTH, 1);
    add_obj16(g, OBJ_HEALTH, 1);
    set_ram16(g, 8u, mem16(g, 0x060000u + (uint32_t)obj16(g, OBJ_HEALTH)));
    set_ram16(g, 2u, obj16(g, OBJ_Y));
    set_block_long(g);
    redraw_front_block_long(g);
    add_obj16(g, OBJ_HEALTH, 1);
    add_obj16(g, OBJ_HEALTH, 1);
    set_ram16(g, 8u, mem16(g, 0x060000u + (uint32_t)obj16(g, OBJ_HEALTH)));
    set_ram16(g, 2u, obj16(g, OBJ_Y) + 0x0010u);
    set_block_long(g);
    redraw_front_block_long(g);
}

ROUTINE(door_freezes_enemies) {
    set_a8(g, 1u);
    g->z = false;
}

ROUTINE(start_layer_3_scene) {
    set_ram8(g, WRAM_COPY_SPRITES, 1u);
    uint16_t index = 0x007Fu;
    do {
        reg_write8(g, 0x6B00u + index, 0u);
        index = index - 1u;
    } while ((index & 0x8000u) == 0u);
    uint8_t index_2 = 0x1Fu;
    do {
        reg_write8(g, 0x6A00u + index_2, rom8(g, START_LAYER_3_SCENE_DATA + index_2));
        index_2 = index_2 - 1u;
    } while ((index_2 & 0x80u) == 0u);
    set_ram8(g, WRAM_POOL_SURFACE_SHAPE, 0u);
    set_ram8(g, WRAM_POOL_SURFACE_SHAPE + 1u, 0u);
    add_ram8(g, WRAM_POOL_SURFACE_DRAW, 1);
    g->y = (uint8_t)g->y;
}

ROUTINE(stop_layer_3_scene_unused) {
    set_ram8(g, WRAM_MESSAGE_STATE, ram8(g, WRAM_MESSAGE_STATE) & 0x7Fu);
    set_ram8(g, WRAM_MAIN_LAYERS, 0x13u);
    reg_write8(g, TM, 0x13u);
    set_ram8(g, WRAM_SUB_LAYERS, 0u);
    reg_write8(g, TS, 0u);
    reg_write8(g, W34SEL, 0u);
    set_ram8(g, WRAM_WINDOW_BG34, 0u);
    reg_write8(g, CGWSEL, 0u);
    set_ram8(g, WRAM_COLOUR_SELECT, 0u);
    reg_write8(g, CGADSUB, 0u);
    set_ram8(g, WRAM_COLOUR_MATH, 0u);
    reg_write8(g, TMW, 0u);
    set_ram8(g, WRAM_WINDOW_MAIN, 0u);
    set_ram8(g, WRAM_HDMA_CHANNELS + obj8(g, OBJ_SUB_STATE), 0u);
}
