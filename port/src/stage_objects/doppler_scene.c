#include "helpers.h"

ROUTINE(update_doppler_scene) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: doppler_scene_start(g); break;
    case 2u: doppler_scene_run(g); break;
    default: break;
    }
}

ROUTINE(doppler_scene_start) {
    set_obj8(g, OBJ_TILE_BASE, ram8(g, 0x182D5u));
    set_obj8(g, OBJ_ATTR, rom8(g, DOPPLER_SCENE_START_DATA + obj8(g, OBJ_PARAM)) + ram8(g, 0x183D5u));
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj8(g, OBJ_SPRITE_SET, 0xACu);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, obj8(g, OBJ_PARAM) << 1);
    set_obj8(g, OBJ_STEP, 0u);
    g->a = (high_byte((uint16_t)(obj8(g, OBJ_PARAM) << 2)) << 8) | obj8(g, OBJ_SUB_STATE);
    g->y = (uint8_t)g->y;
    doppler_scene_run(g);
}

ROUTINE(doppler_scene_run) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: doppler_scene_doppler(g); break;
    case 2u: doppler_scene_bit(g); break;
    case 4u: doppler_scene_byte(g); break;
    case 6u: doppler_scene_vile(g); break;
    default: break;
    }
}

ROUTINE(doppler_scene_doppler) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: doppler_scene_place_doppler(g); break;
    case 2u: doppler_scene_open_first_text(g); break;
    case 4u: doppler_scene_wait_first_text(g); break;
    case 6u: doppler_scene_send_byte(g); break;
    case 8u: doppler_scene_open_second_text(g); break;
    case 0x0Au: doppler_scene_wait_second_text(g); break;
    case 0x0Cu: doppler_scene_send_vile(g); break;
    case 0x0Eu: doppler_scene_wait_vile_text(g); break;
    case 0x10u: doppler_scene_open_last_text(g); break;
    case 0x12u: doppler_scene_wait_last_text(g); break;
    case 0x14u: doppler_scene_end(g); break;
    default: break;
    }
}

ROUTINE(doppler_scene_place_doppler) {
    set_obj8(g, OBJ_WALL_TILE, 0xB4u);
    add_obj8(g, OBJ_STEP, 1);
    add_obj8(g, OBJ_STEP, 1);
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xBFu);
    start_anim(g, 0u);
    set_obj16(g, OBJ_X, ram16(g, WRAM_CAMERA_X) + 0x00C0u);
    set_obj16(g, OBJ_Y, ram16(g, WRAM_CAMERA_Y) + 0x00A0u);
    uint8_t index = 0u;
    if ((ram8(g, WRAM_MESSAGE_PAUSED) != 0u || ram8(g, WRAM_MESSAGE_CUE) != rom8(g, DOPPLER_SCENE_SPAWN_GHOST_DATA + obj8(g, OBJ_PARAM))) && obj8(g, OBJ_FRAME_FLAGS) == 0u) {
        index = (uint8_t)g->y;
    } else {
        g->y = (uint8_t)g->y;
        step_anim(g);
        index = (uint8_t)g->y;
    }
    g->y = index;
    draw_on_screen(g);
}

ROUTINE(doppler_scene_open_first_text) {
    add_obj8(g, OBJ_WALL_TILE, -1);
    uint8_t index = 0u;
    if (obj8(g, OBJ_WALL_TILE) != 0u) {
        index = (uint8_t)g->y;
    } else {
        add_obj8(g, OBJ_STEP, 1);
        add_obj8(g, OBJ_STEP, 1);
        set_a8(g, 0x3Fu);
        open_message_window(g);
        start_anim(g, 1u);
        index = (uint8_t)g->y;
    }
    uint8_t index_2 = 0u;
    if ((ram8(g, WRAM_MESSAGE_PAUSED) != 0u || ram8(g, WRAM_MESSAGE_CUE) != rom8(g, DOPPLER_SCENE_SPAWN_GHOST_DATA + obj8(g, OBJ_PARAM))) && obj8(g, OBJ_FRAME_FLAGS) == 0u) {
        index_2 = index;
    } else {
        g->y = index;
        step_anim(g);
        index_2 = (uint8_t)g->y;
    }
    g->y = index_2;
    draw_on_screen(g);
}

ROUTINE(doppler_scene_wait_first_text) {
    uint16_t second = g->y;
    if ((ram8(g, WRAM_MESSAGE_STATE) & 0x80u) == 0u) {
        add_obj8(g, OBJ_STEP, 1);
        add_obj8(g, OBJ_STEP, 1);
        set_obj8(g, OBJ_WALL_TILE, 0xB4u);
        doppler_scene_spawn_bit(g);
    }
    uint8_t index = 0u;
    if ((ram8(g, WRAM_MESSAGE_PAUSED) != 0u || ram8(g, WRAM_MESSAGE_CUE) != rom8(g, DOPPLER_SCENE_SPAWN_GHOST_DATA + obj8(g, OBJ_PARAM))) && obj8(g, OBJ_FRAME_FLAGS) == 0u) {
        index = second;
    } else {
        g->y = (uint8_t)second;
        step_anim(g);
        index = (uint8_t)g->y;
    }
    g->y = index;
    draw_on_screen(g);
}

ROUTINE(doppler_scene_send_byte) {
    uint16_t second = g->y;
    add_obj8(g, OBJ_WALL_TILE, -1);
    if (obj8(g, OBJ_WALL_TILE) == 0u) {
        add_obj8(g, OBJ_STEP, 1);
        add_obj8(g, OBJ_STEP, 1);
        set_obj8(g, OBJ_WALL_TILE, 0xB4u);
        doppler_scene_spawn_byte(g);
    }
    uint8_t index = 0u;
    if ((ram8(g, WRAM_MESSAGE_PAUSED) != 0u || ram8(g, WRAM_MESSAGE_CUE) != rom8(g, DOPPLER_SCENE_SPAWN_GHOST_DATA + obj8(g, OBJ_PARAM))) && obj8(g, OBJ_FRAME_FLAGS) == 0u) {
        index = second;
    } else {
        g->y = (uint8_t)second;
        step_anim(g);
        index = (uint8_t)g->y;
    }
    g->y = index;
    draw_on_screen(g);
}

ROUTINE(doppler_scene_open_second_text) {
    uint16_t second = g->y;
    add_obj8(g, OBJ_WALL_TILE, -1);
    if (obj8(g, OBJ_WALL_TILE) == 0u) {
        add_obj8(g, OBJ_STEP, 1);
        add_obj8(g, OBJ_STEP, 1);
        set_a8(g, 0x0Fu);
        open_message_window(g);
    }
    uint8_t index = 0u;
    if ((ram8(g, WRAM_MESSAGE_PAUSED) != 0u || ram8(g, WRAM_MESSAGE_CUE) != rom8(g, DOPPLER_SCENE_SPAWN_GHOST_DATA + obj8(g, OBJ_PARAM))) && obj8(g, OBJ_FRAME_FLAGS) == 0u) {
        index = second;
    } else {
        g->y = (uint8_t)second;
        step_anim(g);
        index = (uint8_t)g->y;
    }
    g->y = index;
    draw_on_screen(g);
}

ROUTINE(doppler_scene_wait_second_text) {
    if ((ram8(g, WRAM_MESSAGE_STATE) & 0x80u) == 0u) {
        add_obj8(g, OBJ_STEP, 1);
        add_obj8(g, OBJ_STEP, 1);
        set_obj8(g, OBJ_WALL_TILE, 0x78u);
    }
    uint8_t index = 0u;
    if ((ram8(g, WRAM_MESSAGE_PAUSED) != 0u || ram8(g, WRAM_MESSAGE_CUE) != rom8(g, DOPPLER_SCENE_SPAWN_GHOST_DATA + obj8(g, OBJ_PARAM))) && obj8(g, OBJ_FRAME_FLAGS) == 0u) {
        index = (uint8_t)g->y;
    } else {
        g->y = (uint8_t)g->y;
        step_anim(g);
        index = (uint8_t)g->y;
    }
    g->y = index;
    draw_on_screen(g);
}

ROUTINE(doppler_scene_send_vile) {
    uint16_t second = g->y;
    add_obj8(g, OBJ_WALL_TILE, -1);
    if (obj8(g, OBJ_WALL_TILE) == 0u) {
        add_obj8(g, OBJ_STEP, 1);
        add_obj8(g, OBJ_STEP, 1);
        doppler_scene_spawn_vile(g);
    }
    uint8_t index = 0u;
    if ((ram8(g, WRAM_MESSAGE_PAUSED) != 0u || ram8(g, WRAM_MESSAGE_CUE) != rom8(g, DOPPLER_SCENE_SPAWN_GHOST_DATA + obj8(g, OBJ_PARAM))) && obj8(g, OBJ_FRAME_FLAGS) == 0u) {
        index = second;
    } else {
        g->y = (uint8_t)second;
        step_anim(g);
        index = (uint8_t)g->y;
    }
    g->y = index;
    draw_on_screen(g);
}

ROUTINE(doppler_scene_wait_vile_text) {
    if ((ram8(g, WRAM_MESSAGE_STATE) & 0x80u) == 0u) {
        add_obj8(g, OBJ_STEP, 1);
        add_obj8(g, OBJ_STEP, 1);
        set_obj8(g, OBJ_WALL_TILE, 0x78u);
    }
    uint8_t index = 0u;
    if ((ram8(g, WRAM_MESSAGE_PAUSED) != 0u || ram8(g, WRAM_MESSAGE_CUE) != rom8(g, DOPPLER_SCENE_SPAWN_GHOST_DATA + obj8(g, OBJ_PARAM))) && obj8(g, OBJ_FRAME_FLAGS) == 0u) {
        index = (uint8_t)g->y;
    } else {
        g->y = (uint8_t)g->y;
        step_anim(g);
        index = (uint8_t)g->y;
    }
    g->y = index;
    draw_on_screen(g);
}

ROUTINE(doppler_scene_open_last_text) {
    uint16_t second = g->y;
    add_obj8(g, OBJ_WALL_TILE, -1);
    if (obj8(g, OBJ_WALL_TILE) == 0u) {
        add_obj8(g, OBJ_STEP, 1);
        add_obj8(g, OBJ_STEP, 1);
        set_a8(g, 0x11u);
        open_message_window(g);
    }
    uint8_t index = 0u;
    if ((ram8(g, WRAM_MESSAGE_PAUSED) != 0u || ram8(g, WRAM_MESSAGE_CUE) != rom8(g, DOPPLER_SCENE_SPAWN_GHOST_DATA + obj8(g, OBJ_PARAM))) && obj8(g, OBJ_FRAME_FLAGS) == 0u) {
        index = second;
    } else {
        g->y = (uint8_t)second;
        step_anim(g);
        index = (uint8_t)g->y;
    }
    g->y = index;
    draw_on_screen(g);
}

ROUTINE(doppler_scene_wait_last_text) {
    if ((ram8(g, WRAM_MESSAGE_STATE) & 0x80u) == 0u) {
        add_obj8(g, OBJ_STEP, 1);
        add_obj8(g, OBJ_STEP, 1);
        set_obj8(g, OBJ_WALL_TILE, 0x78u);
    }
    uint8_t index = 0u;
    if ((ram8(g, WRAM_MESSAGE_PAUSED) != 0u || ram8(g, WRAM_MESSAGE_CUE) != rom8(g, DOPPLER_SCENE_SPAWN_GHOST_DATA + obj8(g, OBJ_PARAM))) && obj8(g, OBJ_FRAME_FLAGS) == 0u) {
        index = (uint8_t)g->y;
    } else {
        g->y = (uint8_t)g->y;
        step_anim(g);
        index = (uint8_t)g->y;
    }
    g->y = index;
    draw_on_screen(g);
}

ROUTINE(doppler_scene_end) {
    add_obj8(g, OBJ_WALL_TILE, -1);
    if (obj8(g, OBJ_WALL_TILE) == 0u) {
        set_ram8(g, WRAM_STAGE_END, 0xFFu);
    }
    uint8_t index = 0u;
    if ((ram8(g, WRAM_MESSAGE_PAUSED) != 0u || ram8(g, WRAM_MESSAGE_CUE) != rom8(g, DOPPLER_SCENE_SPAWN_GHOST_DATA + obj8(g, OBJ_PARAM))) && obj8(g, OBJ_FRAME_FLAGS) == 0u) {
        index = (uint8_t)g->y;
    } else {
        g->y = (uint8_t)g->y;
        step_anim(g);
        index = (uint8_t)g->y;
    }
    g->y = index;
    draw_on_screen(g);
}

ROUTINE(doppler_scene_spawn_bit) {
    set_ram8(g, 0u, 1u);
    find_item_slot(g);
    if (g->z) {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, obj8(g, OBJ_TYPE));
        set_near8(g, g->x + OBJ_PARAM, ram8(g, 0u));
    }
}

ROUTINE(doppler_scene_spawn_byte) {
    set_ram8(g, 0u, 2u);
    find_item_slot(g);
    if (g->z) {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, obj8(g, OBJ_TYPE));
        set_near8(g, g->x + OBJ_PARAM, ram8(g, 0u));
    }
}

ROUTINE(doppler_scene_spawn_vile) {
    set_ram8(g, 0u, 3u);
    find_item_slot(g);
    if (g->z) {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, obj8(g, OBJ_TYPE));
        set_near8(g, g->x + OBJ_PARAM, ram8(g, 0u));
    }
}

ROUTINE(doppler_scene_bit) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: doppler_scene_bit_enter(g); break;
    case 2u: doppler_scene_slide_in(g); break;
    case 4u: doppler_scene_wait_text_open(g); break;
    case 6u: doppler_scene_wait_text_end(g); break;
    case 8u: doppler_scene_start_leaving(g); break;
    case 0x0Au: doppler_scene_slide_out(g); break;
    default: break;
    }
}

ROUTINE(doppler_scene_byte) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: doppler_scene_byte_enter(g); break;
    case 2u: doppler_scene_slide_in(g); break;
    case 4u: doppler_scene_wait_text_open(g); break;
    case 6u: doppler_scene_wait_text_end(g); break;
    case 8u: doppler_scene_start_leaving(g); break;
    case 0x0Au: doppler_scene_slide_out(g); break;
    default: break;
    }
}

ROUTINE(doppler_scene_vile) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: doppler_scene_vile_enter(g); break;
    case 2u: doppler_scene_slide_in(g); break;
    case 4u: doppler_scene_wait_text_open(g); break;
    case 6u: doppler_scene_wait_text_end(g); break;
    case 8u: doppler_scene_start_leaving(g); break;
    case 0x0Au: doppler_scene_slide_out(g); break;
    default: break;
    }
}

ROUTINE(doppler_scene_vile_enter) {
    set_a8(g, 0x10u);
    open_message_window(g);
    start_anim(g, 2u);
    set_obj16(g, OBJ_Y_SPEED, 0xF800u);
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_TERRAIN_TOUCH, ram16(g, WRAM_CAMERA_Y) + 0x00A0u);
    set_obj16(g, OBJ_Y, ram16(g, WRAM_CAMERA_Y) - 0x0060u);
    set_obj16(g, OBJ_X, ram16(g, WRAM_CAMERA_X) + 0x0060u);
    set_obj16(g, OBJ_HITBOX, obj16(g, OBJ_X));
    set_ram16(g, 0u, obj8(g, OBJ_PARAM) + 0x001Cu);
    doppler_scene_spawn_ghost_from_below(g);
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | 0x40u);
    add_obj8(g, OBJ_STEP, 1);
    add_obj8(g, OBJ_STEP, 1);
    doppler_scene_slide_in(g);
}

ROUTINE(doppler_scene_byte_enter) {
    start_anim(g, 6u);
    set_obj16(g, OBJ_X_SPEED, 0xF800u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj16(g, OBJ_HITBOX, ram16(g, WRAM_CAMERA_X) + 0x0030u);
    set_obj16(g, OBJ_X, ram16(g, WRAM_CAMERA_X) + 0x0130u);
    set_obj16(g, OBJ_Y, ram16(g, WRAM_CAMERA_Y) + 0x00A0u);
    set_obj16(g, OBJ_TERRAIN_TOUCH, obj16(g, OBJ_Y));
    set_ram16(g, 0u, obj8(g, OBJ_PARAM) + 0x001Cu);
    doppler_scene_spawn_ghost_from_left(g);
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | 0x40u);
    add_obj8(g, OBJ_STEP, 1);
    add_obj8(g, OBJ_STEP, 1);
    doppler_scene_slide_in(g);
}

ROUTINE(doppler_scene_bit_enter) {
    start_anim(g, 4u);
    set_obj16(g, OBJ_X_SPEED, 0xF800u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj16(g, OBJ_HITBOX, ram16(g, WRAM_CAMERA_X) + 0x0070u);
    set_obj16(g, OBJ_X, ram16(g, WRAM_CAMERA_X) + 0x0170u);
    set_obj16(g, OBJ_Y, ram16(g, WRAM_CAMERA_Y) + 0x00A0u);
    set_obj16(g, OBJ_TERRAIN_TOUCH, obj16(g, OBJ_Y));
    set_ram16(g, 0u, obj8(g, OBJ_PARAM) + 0x001Cu);
    doppler_scene_spawn_ghost_from_left(g);
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | 0x40u);
    add_obj8(g, OBJ_STEP, 1);
    add_obj8(g, OBJ_STEP, 1);
    doppler_scene_slide_in(g);
}

ROUTINE(doppler_scene_slide_in) {
    move_object(g);
    uint16_t own_page = g->dp;
    g->dp = obj16(g, OBJ_Y_ACCEL);
    move_object(g);
    g->dp = own_page;
    if (obj16(g, OBJ_HITBOX) != obj16(g, OBJ_X)) {
        if (((uint16_t)(obj16(g, OBJ_HITBOX) - obj16(g, OBJ_X)) & 0x8000u) != 0u) {
            set_near8(g, obj16(g, OBJ_Y_ACCEL) + OBJ_STEP, ram8(g, WRAM_TASK_FRAMES) & 1u);
            if (near8(g, obj16(g, OBJ_Y_ACCEL) + OBJ_STEP) == 0u) {
                return;
            }
            draw_on_screen(g);
            return;
        }
        set_obj16(g, OBJ_X, obj16(g, OBJ_HITBOX));
    }
    if (obj16(g, OBJ_TERRAIN_TOUCH) != obj16(g, OBJ_Y)) {
        if (((uint16_t)(obj16(g, OBJ_TERRAIN_TOUCH) - obj16(g, OBJ_Y)) & 0x8000u) == 0u) {
            set_near8(g, obj16(g, OBJ_Y_ACCEL) + OBJ_STEP, ram8(g, WRAM_TASK_FRAMES) & 1u);
            if (near8(g, obj16(g, OBJ_Y_ACCEL) + OBJ_STEP) == 0u) {
                return;
            }
            draw_on_screen(g);
            return;
        }
        set_obj16(g, OBJ_Y, obj16(g, OBJ_TERRAIN_TOUCH));
    }
    set_obj8(g, OBJ_FLOOR_TILE, 0u);
    add_obj8(g, OBJ_STEP, 1);
    add_obj8(g, OBJ_STEP, 1);
    set_near8(g, obj16(g, OBJ_Y_ACCEL) + OBJ_STEP, ram8(g, WRAM_TASK_FRAMES) & 1u);
    if (near8(g, obj16(g, OBJ_Y_ACCEL) + OBJ_STEP) == 0u) {
        return;
    }
    draw_on_screen(g);
}

ROUTINE(doppler_scene_wait_text_open) {
    if ((ram8(g, WRAM_MESSAGE_STATE) & 0x80u) != 0u) {
        add_obj8(g, OBJ_STEP, 1);
        add_obj8(g, OBJ_STEP, 1);
    }
    uint8_t index = 0u;
    if ((ram8(g, WRAM_MESSAGE_PAUSED) != 0u || ram8(g, WRAM_MESSAGE_CUE) != rom8(g, DOPPLER_SCENE_SPAWN_GHOST_DATA + obj8(g, OBJ_PARAM))) && obj8(g, OBJ_FRAME_FLAGS) == 0u) {
        index = (uint8_t)g->y;
    } else {
        g->y = (uint8_t)g->y;
        step_anim(g);
        index = (uint8_t)g->y;
    }
    g->y = index;
    draw_on_screen(g);
}

ROUTINE(doppler_scene_wait_text_end) {
    if ((ram8(g, WRAM_MESSAGE_STATE) & 0x80u) == 0u) {
        add_obj8(g, OBJ_STEP, 1);
        add_obj8(g, OBJ_STEP, 1);
        set_obj8(g, OBJ_WALL_TILE, 0x3Cu);
    }
    uint8_t index = 0u;
    if ((ram8(g, WRAM_MESSAGE_PAUSED) != 0u || ram8(g, WRAM_MESSAGE_CUE) != rom8(g, DOPPLER_SCENE_SPAWN_GHOST_DATA + obj8(g, OBJ_PARAM))) && obj8(g, OBJ_FRAME_FLAGS) == 0u) {
        index = (uint8_t)g->y;
    } else {
        g->y = (uint8_t)g->y;
        step_anim(g);
        index = (uint8_t)g->y;
    }
    g->y = index;
    draw_on_screen(g);
}

ROUTINE(doppler_scene_start_leaving) {
    uint16_t second = g->y;
    add_obj8(g, OBJ_WALL_TILE, -1);
    if (obj8(g, OBJ_WALL_TILE) == 0u) {
        set_obj8(g, OBJ_X_SPEED + 1u, 0u - obj8(g, OBJ_X_SPEED + 1u));
        set_obj8(g, OBJ_Y_SPEED + 1u, 0u - obj8(g, OBJ_Y_SPEED + 1u));
        add_obj8(g, OBJ_STEP, 1);
        add_obj8(g, OBJ_STEP, 1);
        set_ram8(g, 0u, obj8(g, OBJ_PARAM) + 0x1Cu);
        doppler_scene_spawn_ghost(g);
    }
    uint8_t index = 0u;
    if ((ram8(g, WRAM_MESSAGE_PAUSED) != 0u || ram8(g, WRAM_MESSAGE_CUE) != rom8(g, DOPPLER_SCENE_SPAWN_GHOST_DATA + obj8(g, OBJ_PARAM))) && obj8(g, OBJ_FRAME_FLAGS) == 0u) {
        index = second;
    } else {
        g->y = (uint8_t)second;
        step_anim(g);
        index = (uint8_t)g->y;
    }
    g->y = index;
    draw_on_screen(g);
}

ROUTINE(doppler_scene_slide_out) {
    move_object(g);
    uint16_t own_page = g->dp;
    g->dp = obj16(g, OBJ_Y_ACCEL);
    move_object(g);
    g->dp = own_page;
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        set_obj8(g, OBJ_FLOOR_TILE, 0u);
        remove_object(g);
        return;
    }
    set_near8(g, obj16(g, OBJ_Y_ACCEL) + OBJ_STEP, ram8(g, WRAM_TASK_FRAMES) & 1u);
    if (near8(g, obj16(g, OBJ_Y_ACCEL) + OBJ_STEP) == 0u) {
        return;
    }
    draw_on_screen(g);
}

ROUTINE(doppler_scene_spawn_ghost_from_left) {
    uint16_t second = g->y;
    set_ram16(g, 2u, obj16(g, OBJ_X) - 0x0200u);
    set_ram16(g, 4u, obj16(g, OBJ_Y));
    find_effect_slot(g);
    if (g->z) {
        add_obj8(g, OBJ_FLOOR_TILE, 1);
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x10u);
        set_near8(g, g->x + OBJ_PARAM, ram8(g, 0u));
        set_near8(g, g->x + OBJ_SUB_STATE, 0x1Eu);
        set_near8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR));
        set_near16(g, g->x + OBJ_SPAWN_FLAG, g->dp + 0x002Eu);
        set_obj16(g, OBJ_Y_ACCEL, g->x);
        set_near16(g, g->x + OBJ_X_SPEED, 0u - obj16(g, OBJ_X_SPEED));
        set_near16(g, g->x + OBJ_Y_SPEED, 0u - obj16(g, OBJ_Y_SPEED));
        set_near16(g, g->x + OBJ_X, ram16(g, 2u));
        set_near16(g, g->x + OBJ_Y, ram16(g, 4u));
    }
    g->y = (uint8_t)second;
}

ROUTINE(doppler_scene_spawn_ghost_from_below) {
    uint16_t second = g->y;
    set_ram16(g, 2u, obj16(g, OBJ_X));
    set_ram16(g, 4u, obj16(g, OBJ_Y) + 0x0200u);
    find_effect_slot(g);
    if (g->z) {
        add_obj8(g, OBJ_FLOOR_TILE, 1);
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x10u);
        set_near8(g, g->x + OBJ_PARAM, ram8(g, 0u));
        set_near8(g, g->x + OBJ_SUB_STATE, 0x1Eu);
        set_near8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR));
        set_near16(g, g->x + OBJ_SPAWN_FLAG, g->dp + 0x002Eu);
        set_obj16(g, OBJ_Y_ACCEL, g->x);
        set_near16(g, g->x + OBJ_X_SPEED, 0u - obj16(g, OBJ_X_SPEED));
        set_near16(g, g->x + OBJ_Y_SPEED, 0u - obj16(g, OBJ_Y_SPEED));
        set_near16(g, g->x + OBJ_X, ram16(g, 2u));
        set_near16(g, g->x + OBJ_Y, ram16(g, 4u));
    }
    g->y = (uint8_t)second;
}

ROUTINE(doppler_scene_spawn_ghost) {
    uint16_t second = g->y;
    set_ram16(g, 2u, obj16(g, OBJ_X));
    set_ram16(g, 4u, obj16(g, OBJ_Y));
    find_effect_slot(g);
    if (g->z) {
        add_obj8(g, OBJ_FLOOR_TILE, 1);
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x10u);
        set_near8(g, g->x + OBJ_PARAM, ram8(g, 0u));
        set_near8(g, g->x + OBJ_SUB_STATE, 0x1Eu);
        set_near8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR));
        set_near16(g, g->x + OBJ_SPAWN_FLAG, g->dp + 0x002Eu);
        set_obj16(g, OBJ_Y_ACCEL, g->x);
        set_near16(g, g->x + OBJ_X_SPEED, 0u - obj16(g, OBJ_X_SPEED));
        set_near16(g, g->x + OBJ_Y_SPEED, 0u - obj16(g, OBJ_Y_SPEED));
        set_near16(g, g->x + OBJ_X, ram16(g, 2u));
        set_near16(g, g->x + OBJ_Y, ram16(g, 4u));
    }
    g->y = (uint8_t)second;
}
