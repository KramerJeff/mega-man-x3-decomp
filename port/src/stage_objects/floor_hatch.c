#include "helpers.h"

ROUTINE(update_floor_hatch) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: floor_hatch_start(g); break;
    case 2u: floor_hatch_wait(g); break;
    case 4u: floor_hatch_open(g); break;
    case 6u: floor_hatch_pass(g); break;
    case 8u: floor_hatch_close(g); break;
    case 0x0Au: floor_hatch_wait_for_landing(g); break;
    default: break;
    }
}

ROUTINE(floor_hatch_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_TILE_BASE, ram8(g, 0x18238u));
    set_obj8(g, OBJ_ATTR, ram8(g, 0x18338u) | 0x20u);
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj16(g, OBJ_X_SPEED, obj16(g, OBJ_Y));
    set_obj16(g, OBJ_HITBOX, (uint16_t)FLOOR_HATCH_START_DATA);
    set_obj8(g, OBJ_SPRITE_SET, 0x1Bu);
    g->a = (high_byte((uint16_t)FLOOR_HATCH_START_DATA) << 8) | 2u;
    set_anim(g);
}

ROUTINE(floor_hatch_wait) {
    uint16_t second = g->y;
    uint8_t index = 0u;
    if (ram8(g, WRAM_PLAYER_INVULNERABLE) != 0u && ram8(g, WRAM_PLAYER_BLINK_TIMER) == 0u) {
        index = (uint8_t)g->y;
    } else {
        g->x = 0x09D8u;
        check_overlap(g);
        if (g->c) {
            player_hold_for_scene(g);
            set_obj16(g, OBJ_Y_SPEED, ram16(g, WRAM_PLAYER_Y_SPEED));
            load_weapon_palette_long(g);
            set_ram8(g, WRAM_PLAYER_VISIBLE, ram8(g, WRAM_PLAYER_VISIBLE) | 1u);
            set_ram8(g, WRAM_FREEZE_SHOTS, 1u);
            set_ram8(g, WRAM_FREEZE_ENEMY_SHOTS, 1u);
            set_ram8(g, WRAM_FREEZE_ENEMIES, 1u);
            set_ram8(g, WRAM_FREEZE_ITEMS, 1u);
            set_ram8(g, WRAM_FREEZE_EFFECTS, 1u);
            set_ram8(g, WRAM_FREEZE_SMALL_OBJECTS, 1u);
            clear_enemies(g);
            clear_enemy_shots(g);
            clear_items(g);
            clear_shots(g);
            set_obj8(g, OBJ_ACTIVE, 0xFFu);
            set_obj8(g, OBJ_STATE, 4u);
            if (ram8(g, WRAM_STAGE) != 0x0Du) {
                floor_hatch_draw_open(g);
                draw_on_screen(g);
            }
            set_a8(g, 0xF6u);
            g->y = 1u;
            sound_queue_long(g);
            set_a8(g, 0xF1u);
            sound_queue_long(g);
            play_sound_centred(g, 0x36u);
            return;
        }
        index = second;
    }
    g->y = index;
}

ROUTINE(floor_hatch_open) {
    uint8_t index = 0u;
    if (ram8(g, WRAM_STAGE) == 0x0Du) {
        set_obj8(g, OBJ_STATE, 6u);
        set_ram16(g, WRAM_PLAYER_Y_SPEED, 0x00C0u);
        set_ram16(g, WRAM_CAMERA_TARGET_MIN_Y, 0x0A00u);
        set_ram16(g, WRAM_CAMERA_TARGET_MAX_Y, 0x0A00u);
        index = (uint8_t)g->y;
    } else {
        step_anim(g);
        if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
            draw_on_screen(g);
            return;
        }
        floor_hatch_draw_open(g);
        set_obj8(g, OBJ_STATE, 6u);
        set_ram16(g, WRAM_PLAYER_Y_SPEED, 0xFF40u);
        set_ram16(g, WRAM_CAMERA_TARGET_MIN_Y, obj16(g, OBJ_X_SPEED) + 8u);
        set_ram16(g, WRAM_CAMERA_TARGET_MAX_Y, ram16(g, WRAM_CAMERA_TARGET_MIN_Y));
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(floor_hatch_pass) {
    uint16_t second_2 = g->y;
    uint16_t own_page = g->dp;
    g->dp = 0x09D8u;
    move_object_y(g);
    g->dp = own_page;
    uint8_t index = 0u;
    if (ram16(g, WRAM_CAMERA_Y) != ram16(g, WRAM_CAMERA_TARGET_MIN_Y)) {
        index = second_2;
    } else {
        g->a = (ram8(g, WRAM_CAMERA_Y + 1u) << 8) | 3u;
        set_anim(g);
        uint16_t second = g->y;
        set_obj8(g, OBJ_STATE, 8u);
        if (ram8(g, WRAM_STAGE) == 0x0Du) {
            set_obj16(g, OBJ_Y, obj16(g, OBJ_X_SPEED));
        } else {
            set_obj16(g, OBJ_Y, obj16(g, OBJ_X_SPEED) + 0x0010u);
        }
        if ((obj8(g, OBJ_PARAM) & 0x80u) == 0u) {
            play_sound_centred(g, 0x36u);
            return;
        }
        play_sound_centred(g, 0x37u);
        index = second;
    }
    g->y = index;
}

ROUTINE(floor_hatch_close) {
    step_anim(g);
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        draw_on_screen(g);
        return;
    }
    uint8_t index = 0u;
    if (ram8(g, WRAM_STAGE) == 0x0Du) {
        floor_hatch_draw_closed_one_row(g);
        index = (uint8_t)g->y;
    } else {
        floor_hatch_draw_closed(g);
        index = (uint8_t)g->y;
    }
    player_resume(g);
    player_enter_door(g);
    set_ram8(g, WRAM_FREEZE_SHOTS, 0u);
    set_ram8(g, WRAM_FREEZE_ENEMY_SHOTS, 0u);
    set_ram8(g, WRAM_FREEZE_ENEMIES, 0u);
    set_ram8(g, WRAM_FREEZE_ITEMS, 0u);
    set_ram8(g, WRAM_FREEZE_EFFECTS, 0u);
    set_ram8(g, WRAM_FREEZE_SMALL_OBJECTS, 0u);
    set_ram16(g, WRAM_PLAYER_Y_SPEED, obj16(g, OBJ_Y_SPEED));
    if (ram8(g, WRAM_STAGE) == 0x0Du) {
        set_obj8(g, OBJ_STATE, 0x0Au);
        g->y = index;
        return;
    }
    remove_object(g);
    g->y = index;
}

ROUTINE(floor_hatch_wait_for_landing) {
    if ((ram8(g, WRAM_PLAYER_TERRAIN_TOUCH) & 4u) == 0u) {
        return;
    }
    player_end_scene_wait(g);
    remove_object(g);
}

ROUTINE(floor_hatch_draw_closed) {
    set_obj16(g, OBJ_HEALTH, ram8(g, WRAM_STAGE) << 1);
    set_obj16(g, OBJ_HEALTH, (((ram8(g, WRAM_STAGE) << 2) + obj16(g, OBJ_HEALTH)) + (((ram8(g, WRAM_STAGE) & 0x4000u) != 0u) ? 1u : 0u)) + (uint16_t)FLOOR_HATCH_DRAW_CLOSED_DATA);
    set_ram16(g, 8u, mem16(g, 0x060000u + (uint32_t)obj16(g, OBJ_HEALTH)));
    set_ram16(g, 0u, obj16(g, OBJ_X) - 0x0010u);
    set_ram16(g, 2u, obj16(g, OBJ_X_SPEED));
    set_block_long(g);
    redraw_front_block_long(g);
    set_ram16(g, 2u, obj16(g, OBJ_X_SPEED) + 0x0010u);
    set_block_long(g);
    redraw_front_block_long(g);
    add_obj16(g, OBJ_HEALTH, 1);
    add_obj16(g, OBJ_HEALTH, 1);
    set_ram16(g, 0u, obj16(g, OBJ_X));
    set_ram16(g, 2u, obj16(g, OBJ_X_SPEED));
    set_ram16(g, 8u, mem16(g, 0x060000u + (uint32_t)obj16(g, OBJ_HEALTH)));
    set_block_long(g);
    redraw_front_block_long(g);
    set_ram16(g, 2u, obj16(g, OBJ_X_SPEED) + 0x0010u);
    set_block_long(g);
    redraw_front_block_long(g);
    add_obj16(g, OBJ_HEALTH, 1);
    add_obj16(g, OBJ_HEALTH, 1);
    set_ram16(g, 0u, obj16(g, OBJ_X) + 0x0010u);
    set_ram16(g, 2u, obj16(g, OBJ_X_SPEED));
    set_ram16(g, 8u, mem16(g, 0x060000u + (uint32_t)obj16(g, OBJ_HEALTH)));
    set_block_long(g);
    redraw_front_block_long(g);
    set_ram16(g, 2u, obj16(g, OBJ_X_SPEED) + 0x0010u);
    set_block_long(g);
    redraw_front_block_long(g);
}

ROUTINE(floor_hatch_draw_open) {
    set_ram16(g, 0u, (obj8(g, OBJ_PARAM) & 0x3Fu) << 2);
    set_obj16(g, OBJ_HEALTH, ((((obj8(g, OBJ_PARAM) & 0x3Fu) << 3) + ram16(g, 0u)) + ((((obj8(g, OBJ_PARAM) & 0x3Fu) & 0x2000u) != 0u) ? 1u : 0u)) + (uint16_t)FLOOR_HATCH_DRAW_OPEN_DATA);
    set_ram16(g, 8u, mem16(g, 0x060000u + (uint32_t)obj16(g, OBJ_HEALTH)));
    set_ram16(g, 0u, obj16(g, OBJ_X) - 0x0010u);
    set_ram16(g, 2u, obj16(g, OBJ_X_SPEED));
    set_block_long(g);
    redraw_front_block_long(g);
    add_obj16(g, OBJ_HEALTH, 1);
    add_obj16(g, OBJ_HEALTH, 1);
    set_ram16(g, 8u, mem16(g, 0x060000u + (uint32_t)obj16(g, OBJ_HEALTH)));
    set_ram16(g, 0u, obj16(g, OBJ_X));
    set_block_long(g);
    redraw_front_block_long(g);
    add_obj16(g, OBJ_HEALTH, 1);
    add_obj16(g, OBJ_HEALTH, 1);
    set_ram16(g, 8u, mem16(g, 0x060000u + (uint32_t)obj16(g, OBJ_HEALTH)));
    set_ram16(g, 0u, obj16(g, OBJ_X) + 0x0010u);
    set_block_long(g);
    redraw_front_block_long(g);
    add_obj16(g, OBJ_HEALTH, 1);
    add_obj16(g, OBJ_HEALTH, 1);
    set_ram16(g, 8u, mem16(g, 0x060000u + (uint32_t)obj16(g, OBJ_HEALTH)));
    set_ram16(g, 0u, obj16(g, OBJ_X) - 0x0010u);
    set_ram16(g, 2u, obj16(g, OBJ_X_SPEED) + 0x0010u);
    set_block_long(g);
    redraw_front_block_long(g);
    add_obj16(g, OBJ_HEALTH, 1);
    add_obj16(g, OBJ_HEALTH, 1);
    set_ram16(g, 8u, mem16(g, 0x060000u + (uint32_t)obj16(g, OBJ_HEALTH)));
    set_ram16(g, 0u, obj16(g, OBJ_X));
    set_block_long(g);
    redraw_front_block_long(g);
    add_obj16(g, OBJ_HEALTH, 1);
    add_obj16(g, OBJ_HEALTH, 1);
    set_ram16(g, 8u, mem16(g, 0x060000u + (uint32_t)obj16(g, OBJ_HEALTH)));
    set_ram16(g, 0u, obj16(g, OBJ_X) + 0x0010u);
    set_block_long(g);
    redraw_front_block_long(g);
}

ROUTINE(floor_hatch_draw_closed_one_row) {
    set_obj16(g, OBJ_HEALTH, ram8(g, WRAM_STAGE) << 1);
    set_obj16(g, OBJ_HEALTH, (((ram8(g, WRAM_STAGE) << 2) + obj16(g, OBJ_HEALTH)) + (((ram8(g, WRAM_STAGE) & 0x4000u) != 0u) ? 1u : 0u)) + (uint16_t)FLOOR_HATCH_DRAW_CLOSED_DATA);
    set_ram16(g, 8u, mem16(g, 0x060000u + (uint32_t)obj16(g, OBJ_HEALTH)));
    set_ram16(g, 0u, obj16(g, OBJ_X) - 0x0010u);
    set_ram16(g, 2u, obj16(g, OBJ_X_SPEED));
    set_block_long(g);
    redraw_front_block_long(g);
    add_obj16(g, OBJ_HEALTH, 1);
    add_obj16(g, OBJ_HEALTH, 1);
    set_ram16(g, 0u, obj16(g, OBJ_X));
    set_ram16(g, 8u, mem16(g, 0x060000u + (uint32_t)obj16(g, OBJ_HEALTH)));
    set_block_long(g);
    redraw_front_block_long(g);
    add_obj16(g, OBJ_HEALTH, 1);
    add_obj16(g, OBJ_HEALTH, 1);
    set_ram16(g, 0u, obj16(g, OBJ_X) + 0x0010u);
    set_ram16(g, 8u, mem16(g, 0x060000u + (uint32_t)obj16(g, OBJ_HEALTH)));
    set_block_long(g);
    redraw_front_block_long(g);
}
