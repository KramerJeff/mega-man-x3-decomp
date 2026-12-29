#include "game/common.h"

#define ENDING_STEP 0xD4u
#define ENDING_SUB_STEP 0xD5u
#define ENDING_TIMER 0xE0u

static void set_byte(Game *g, uint32_t field, uint8_t value) {
    set_a8(g, value);
    set_obj8(g, field, value);
}

static bool count_down(Game *g) {
    uint8_t left = (uint8_t)(obj8(g, ENDING_TIMER) - 1u);
    set_obj8(g, ENDING_TIMER, left);
    return left == 0u;
}

ROUTINE(ending_burning_lab) {
    switch (obj8(g, 0xD3u)) {
    case 0u: ending_lab_load(g); break;
    case 2u: ending_lab_run(g); break;
    case 4u: ending_lab_end(g); break;
    default: break;
    }
}

ROUTINE(ending_lab_load) {
    prepare_scene(g);
    set_ram8(g, WRAM_STAGE, 0u);
    set_ram8(g, WRAM_CHECKPOINT, 4u);
    g->y = 0x00BEu;
    load_graphics_set(g);
    task_yield(g);
    g->y = 0x00BAu;
    load_graphics_set(g);
    task_yield(g);
    g->y = 0x00BCu;
    load_graphics_set(g);
    task_yield(g);
    set_ram8(g, WRAM_WEAPON_BAR_STATE, 4u);
    set_ram8(g, WRAM_HEALTH_BAR_STATE, 4u);
    set_ram8(g, WRAM_FINAL_STAGE, 0u);
    g->y = 0x00ACu;
    load_palette_set(g);
    g->y = 0x000Eu;
    load_palette_set(g);
    add_obj8(g, 0xD3u, 1);
    add_obj8(g, 0xD3u, 1);
    set_obj8(g, 0xD4u, 0u);
    task_yield(g);
    add_ram8(g, WRAM_FREEZE_CAMERA, 1);
    reg_write8(g, BG1SC, 0x51u);
    start_scene_window(g);
    set_ram16(g, WRAM_BG1_X, 0xFFC8u);
    set_ram16(g, WRAM_BG1_Y, 0x0020u);
    set_ram16(g, WRAM_BG2_Y, 0xFFE0u);
    set_ram16(g, WRAM_BG3_X, 0u);
    set_ram16(g, WRAM_BG3_Y, 0u);
    uint16_t own_page = g->dp;
    g->dp = 0x00D6u;
    set_obj16(g, OBJ_ACTIVE, 0x0038u);
    set_obj16(g, OBJ_SUB_STATE, 0x00C8u);
    set_obj16(g, OBJ_X_SUB, 0x0020u);
    set_obj16(g, OBJ_X + 1u, 0x007Fu);
    build_window_box_long(g);
    update_player(g);
    set_ram16(g, WRAM_PLAYER_X, 0x00A8u);
    set_ram16(g, WRAM_VEHICLE_X, 0x00D0u);
    set_ram16(g, WRAM_PLAYER_Y, 0x00A0u);
    set_ram16(g, WRAM_VEHICLE_Y, 0x0098u);
    g->dp = own_page;
    set_ram8(g, WRAM_PLAYER_VISIBLE, 0u);
    set_a8(g, 0x14u);
    start_zero_scene(g);
    set_a8(g, 0x26u);
    sound_play_song_long(g);
    set_obj8(g, 0xDEu, 0x78u);
    start_fade_in(g);
}

ROUTINE(ending_lab_run) {
    switch (obj8(g, 0xD4u)) {
    case 0u: ending_lab_wait(g); break;
    case 2u: ending_lab_fade_to_white(g); break;
    case 4u: ending_lab_fade_to_red(g); break;
    case 6u: ending_lab_fade_red(g); break;
    case 8u: ending_lab_slide_window(g); break;
    case 0x0Au: ending_lab_open_window(g); break;
    case 0x0Cu: ending_lab_start_text(g); break;
    case 0x0Eu: ending_lab_wait_text(g); break;
    default: break;
    }
    update_objects(g);
    draw_all_sprites(g);
}

ROUTINE(ending_lab_wait) {
    add_obj8(g, 0xDEu, -1);
    if (obj8(g, 0xDEu) == 0u) {
        add_obj8(g, 0xD4u, 1);
        add_obj8(g, 0xD4u, 1);
    }
}

ROUTINE(ending_lab_fade_to_white) {
    uint16_t value = 0u;
    if ((ram8(g, WRAM_TASK_FRAMES) & 3u) != 0u) {
        value = (high_byte(g->a) << 8) | (ram8(g, WRAM_TASK_FRAMES) & 3u);
    } else {
        add_ram8(g, WRAM_FIXED_RED, 1);
        add_ram8(g, WRAM_FIXED_GREEN, 1);
        add_ram8(g, WRAM_FIXED_BLUE, 1);
        if ((ram8(g, WRAM_FIXED_RED) & 0x1Fu) != 0x1Fu) {
            value = (high_byte(g->a) << 8) | (ram8(g, WRAM_FIXED_RED) & 0x1Fu);
        } else {
            add_obj8(g, 0xD4u, 1);
            add_obj8(g, 0xD4u, 1);
            set_ram16(g, WRAM_BG1_X, 0xFEC8u);
            value = 0xFEC8u;
        }
    }
    g->a = value;
}

ROUTINE(ending_lab_fade_to_red) {
    if ((ram8(g, WRAM_TASK_FRAMES) & 3u) == 0u) {
        add_ram8(g, WRAM_FIXED_GREEN, -1);
        add_ram8(g, WRAM_FIXED_BLUE, -1);
        if ((ram8(g, WRAM_FIXED_GREEN) & 0x1Fu) == 0u) {
            add_obj8(g, 0xD4u, 1);
            add_obj8(g, 0xD4u, 1);
        }
    }
}

ROUTINE(ending_lab_fade_red) {
    if ((ram8(g, WRAM_TASK_FRAMES) & 7u) == 0u) {
        add_ram8(g, WRAM_FIXED_RED, -1);
        if ((ram8(g, WRAM_FIXED_RED) & 0x1Fu) == 0u) {
            add_obj8(g, 0xD4u, 1);
            add_obj8(g, 0xD4u, 1);
            set_obj8(g, 0xDEu, 0x78u);
        }
    }
}

ROUTINE(ending_lab_slide_window) {
    uint16_t value = obj16(g, 0xDEu);
    if (value != 0u) {
        add_obj16(g, 0xDEu, -1);
        g->a = value;
        return;
    }
    task_yield(g);
    add_ram16(g, WRAM_BG1_X, 1);
    uint16_t own_page = g->dp;
    g->dp = 0x00D6u;
    add_obj16(g, OBJ_ACTIVE, -1);
    add_obj16(g, OBJ_SUB_STATE, -1);
    if (obj16(g, OBJ_ACTIVE) == 0u) {
        add_ram8(g, WRAM_PLAYER_VISIBLE, 1);
        add_ram8(g, WRAM_VEHICLE_STEP, 1);
        add_ram8(g, WRAM_PLAY_SUB_SUB_STEP + 1u, 1);
        add_ram8(g, WRAM_PLAY_SUB_SUB_STEP + 1u, 1);
    }
    build_window_box_long(g);
    g->dp = own_page;
}

ROUTINE(ending_lab_open_window) {
    task_yield(g);
    if (ram16(g, WRAM_BG1_Y) != 0u && (ram8(g, WRAM_TASK_FRAMES) & 3u) == 0u) {
        add_ram16(g, WRAM_BG1_Y, -1);
        add_ram16(g, WRAM_BG2_Y, 1);
        add_ram16(g, WRAM_PLAYER_Y, -1);
        add_ram16(g, WRAM_VEHICLE_Y, -1);
    }
    uint16_t own_page = g->dp;
    g->dp = 0x00D6u;
    add_obj16(g, OBJ_SUB_STATE, 1);
    add_obj16(g, OBJ_SUB_STATE, 1);
    if ((ram8(g, WRAM_TASK_FRAMES) & 3u) == 0u) {
        add_obj16(g, OBJ_X_SUB, -1);
        if ((int16_t)(obj16(g, OBJ_X + 1u) - 0x009Fu) < 0) {
            add_obj16(g, OBJ_X + 1u, 1);
        }
    }
    build_window_box_long(g);
    if (g->a == 1u) {
        add_ram8(g, WRAM_PLAY_SUB_SUB_STEP + 1u, 1);
        add_ram8(g, WRAM_PLAY_SUB_SUB_STEP + 1u, 1);
        ending_start_colour_subtract(g);
    }
    build_window_box_long(g);
    g->dp = own_page;
}

ROUTINE(ending_lab_start_text) {
    add_obj8(g, 0xDEu, -1);
    if (obj8(g, 0xDEu) == 0u) {
        set_ram8(g, WRAM_MESSAGE_FLAGS, 0x40u);
        set_a8(g, 0x52u);
        start_message(g);
        set_ram8(g, WRAM_MESSAGE_SCROLL_SPEED, 1u);
        set_ram8(g, WRAM_MESSAGE_SCROLL_SLOW, 1u);
        add_obj8(g, 0xD4u, 1);
        add_obj8(g, 0xD4u, 1);
    }
}

ROUTINE(ending_lab_wait_text) {
    uint8_t index = 0u;
    if (ram8(g, WRAM_MESSAGE_RUNNING) != 0u) {
        index = (uint8_t)g->y;
    } else {
        add_obj8(g, 0xD3u, 1);
        add_obj8(g, 0xD3u, 1);
        set_obj8(g, 0xD4u, 0u);
        set_ram8(g, WRAM_MAIN_LAYERS, ram8(g, WRAM_MAIN_LAYERS) & 0xFBu);
        set_obj8(g, 0xDEu, 0xB4u);
        g->y = 2u;
        sound_fade_out(g);
        index = 2u;
    }
    g->y = index;
}

ROUTINE(ending_lab_end) {
    add_obj8(g, 0xDEu, -1);
    if (obj8(g, 0xDEu) != 0u) {
        update_objects(g);
        draw_all_sprites(g);
        return;
    }
    add_obj8(g, 0xD2u, 1);
    add_obj8(g, 0xD2u, 1);
    set_obj8(g, 0xD3u, 0u);
    fade_out(g);
    set_ram8(g, WRAM_HDMA_CHANNELS, 0u);
    set_ram8(g, WRAM_HDMA_CHANNELS + 7u, 0u);
}

ROUTINE(ending_cast) {
    switch (obj8(g, 0xD3u)) {
    case 0u: ending_cast_load(g); break;
    case 2u: ending_cast_run(g); break;
    case 4u: ending_logo(g); break;
    default: break;
    }
}

ROUTINE(ending_cast_load) {
    if (obj8(g, 0xD4u) != 0u) {
        set_a8(g, 0x2Fu);
        g->x = obj8(g, 0xD4u);
        sound_play_song_long(g);
        set_obj8(g, 0xD3u, 2u);
        set_obj8(g, 0xD4u, 0u);
        set_ram16(g, WRAM_PLAYER_Y, 0x07B0u);
        set_ram16(g, 0x10DDu, ram16(g, WRAM_BG1_X));
        set_ram16(g, 0x10DDu, ram16(g, WRAM_BG1_X));
        set_ram16(g, 0x10B2u, 0xFE80u);
        set_ram16(g, 0x10F2u, 0xFF80u);
        update_ending_cast_window(g);
        reg_write8(g, BG3SC, 0x0Au);
        set_ram8(g, WRAM_MAIN_LAYERS, 0x17u);
        set_ram8(g, WRAM_SUB_LAYERS, 0x17u);
        reg_write8(g, TMW, 0x17u);
        set_ram8(g, WRAM_WINDOW_BG12, 0x33u);
        set_ram8(g, WRAM_WINDOW_OBJ, 3u);
        set_ram8(g, WRAM_BRIGHTNESS, 0x0Fu);
        return;
    }
    prepare_scene(g);
    set_ram8(g, WRAM_STAGE, 0u);
    set_ram8(g, WRAM_CHECKPOINT, 4u);
    g->y = 4u;
    load_graphics_set(g);
    task_yield(g);
    load_ending_stage(g);
    set_ram8(g, WRAM_FINAL_STAGE, 0u);
    g->y = 0x000Eu;
    load_palette_set(g);
    add_obj8(g, 0xD4u, 1);
    set_ram8(g, WRAM_ENDING_STARTED, 2u);
    uint8_t index = (uint8_t)g->y;
    for (;;) {
        task_yield(g);
        add_ram16(g, WRAM_CAMERA_TARGET_MAX_X, -8);
        if (ram16(g, WRAM_CAMERA_TARGET_MAX_X) == 0x0100u) {
            break;
        }
        g->a = ram16(g, WRAM_CAMERA_TARGET_MAX_X);
        g->y = index;
        update_objects(g);
        index = (uint8_t)g->y;
    }
    add_ram8(g, WRAM_FREEZE_CAMERA, 1);
    reg_write8(g, BG1SC, 0x52u);
    reg_write8(g, BG2SC, 0x5Au);
    set_a8(g, 0x16u);
    start_zero_scene(g);
    set_ram16(g, WRAM_BG1_Y, 0u);
    set_ram16(g, WRAM_BG2_Y, 0u);
    set_ram16(g, WRAM_PLAYER_X, 0x00A8u);
    set_ram16(g, WRAM_VEHICLE_X, 0x00D0u);
    set_ram16(g, WRAM_CAMERA_X, 0u);
    set_ram16(g, WRAM_BACK_LAYER_X, 0u);
    g->y = 0x0020u;
    load_graphics_set(g);
    task_yield(g);
    add_ram8(g, WRAM_HDMA_CHANNELS, 1);
    set_obj16(g, 0xD6u, 0x00FEu);
    set_obj16(g, 0xD8u, 0x00FFu);
    set_obj16(g, 0xDAu, 0u);
    set_obj16(g, 0xDCu, 0x00E0u);
    task_yield(g);
}

ROUTINE(ending_cast_run) {
    uint16_t own_page = g->dp;
    g->dp = 0x1098u;
    move_object_x(g);
    g->dp = 0x10D8u;
    move_object_x(g);
    g->dp = own_page;
    set_ram16(g, WRAM_BG1_X, ram16(g, 0x109Du));
    set_ram16(g, WRAM_BG2_X, ram16(g, 0x10DDu));
    g->a = ram16(g, 0x10DDu);
    switch (obj8(g, 0xD4u)) {
    case 0u: ending_cast_open_window(g); break;
    case 2u: ending_cast_enemy_names(g); break;
    case 4u: ending_cast_set_up_bosses(g); break;
    case 6u: ending_cast_load_boss(g); break;
    case 8u: ending_cast_show_boss_name(g); break;
    case 0x0Au: ending_cast_wait_boss_name(g); break;
    case 0x0Cu: ending_cast_fade_in_boss(g); break;
    case 0x0Eu: ending_cast_hold_boss(g); break;
    case 0x10u: ending_cast_fade_out_boss(g); break;
    case 0x12u: ending_cast_last_wait(g); break;
    case 0x14u: ending_cast_close_window(g); break;
    default: break;
    }
    if ((ram8(g, WRAM_STAGE_END) & 0x80u) == 0u) {
        update_objects(g);
        draw_all_sprites(g);
        return;
    }
    set_ram8(g, WRAM_BRIGHTNESS, 0u);
    set_obj8(g, 0xD3u, 4u);
    set_obj8(g, 0xD4u, 0u);
    set_obj8(g, 0xD5u, 0u);
}

ROUTINE(ending_cast_open_window) {
    set_ram16(g, WRAM_VEHICLE_Y, ram16(g, WRAM_PLAYER_Y) - 8u);
    add_obj16(g, 0xD6u, -8);
    if ((obj16(g, 0xD6u) & 0x8000u) == 0u) {
        update_ending_cast_window(g);
        return;
    }
    add_obj8(g, 0xD4u, 1);
    add_obj8(g, 0xD4u, 1);
    set_ram8(g, WRAM_MESSAGE_FLAGS, 0x40u);
    set_obj8(g, 0xDEu, 0u);
    set_a8(g, 0x92u);
    start_message(g);
    update_ending_cast_window(g);
}

ROUTINE(update_ending_cast_window) {
    uint16_t own_page = g->dp;
    g->dp = 0x00D6u;
    build_window_box_long(g);
    g->dp = own_page;
}

ROUTINE(ending_cast_enemy_names) {
    if (ram8(g, WRAM_MESSAGE_RUNNING) == 0u) {
        add_obj8(g, 0xD4u, 1);
        add_obj8(g, 0xD4u, 1);
    } else if (ram8(g, WRAM_MESSAGE_CUE) == obj8(g, 0xDEu)) {
        set_obj8(g, 0xDEu, ram8(g, WRAM_MESSAGE_CUE));
        return;
    }
    set_ram8(g, WRAM_TILEMAP_DIRTY, ram8(g, WRAM_TILEMAP_DIRTY) | 4u);
    task_yield(g);
    set_obj8(g, 0xDEu, ram8(g, WRAM_MESSAGE_CUE));
}

ROUTINE(ending_cast_set_up_bosses) {
    uint8_t own_bank = g->db;
    copy_bytes(g, 0x000000u + 0x08D1u, 0x060000u + (uint16_t)ENDING_CAST_SET_UP_BOSSES_DATA, 0x000Eu);
    g->db = 0u;
    copy_bytes(g, 0x000000u + 0x0952u, 0x060000u + (uint16_t)ENDING_CAST_SET_UP_BOSSES_DATA_2, 0x000Bu);
    g->db = 0u;
    g->db = own_bank;
    set_ram8(g, WRAM_COLOUR_SELECT, 2u);
    set_ram8(g, WRAM_WINDOW_BG12, 0u);
    set_ram8(g, WRAM_WINDOW_BG34, 0u);
    set_ram8(g, WRAM_WINDOW_OBJ, 3u);
    set_ram8(g, WRAM_COLOUR_MATH, 3u);
    add_obj8(g, 0xD4u, 1);
    add_obj8(g, 0xD4u, 1);
    set_obj8(g, 0xE0u, 0x78u);
    set_obj8(g, 0xE1u, 0u);
    set_ram8(g, WRAM_SECTION_DATA, 0x13u);
    set_obj8(g, 0xDFu, 0x69u);
    g->a = 0xFF69u;
    g->y = 0x005Du;
}

ROUTINE(ending_cast_load_boss) {
    add_obj8(g, 0xE0u, -1);
    if (obj8(g, 0xE0u) == 0u) {
        if ((int8_t)(ram8(g, WRAM_SECTION_DATA) - 0x22u) < 0) {
            start_load_section_sprites_long(g);
        }
        add_obj8(g, 0xD4u, 1);
        add_obj8(g, 0xD4u, 1);
        set_obj8(g, 0xE0u, 0x3Cu);
    }
}

ROUTINE(ending_cast_show_boss_name) {
    uint8_t index = 0u;
    if (ram8(g, WRAM_GAME_SUB_STEP + 6u) != 0u) {
        index = (uint8_t)g->y;
    } else {
        add_obj8(g, 0xE0u, -1);
        if (obj8(g, 0xE0u) != 0u) {
            index = (uint8_t)g->y;
        } else {
            add_obj8(g, 0xD4u, 1);
            add_obj8(g, 0xD4u, 1);
            save_and_clear_cast_palette(g);
            uint16_t second = g->y;
            set_ram8(g, WRAM_MESSAGE_FLAGS, 0x40u);
            set_a8(g, obj8(g, 0xDFu) | 0x80u);
            start_message(g);
            add_ram8(g, WRAM_SECTION_DATA, 1);
            add_obj8(g, 0xDFu, 1);
            set_obj8(g, 0xE0u, 0xF0u);
            index = second;
        }
    }
    g->y = index;
}

ROUTINE(ending_cast_wait_boss_name) {
    uint8_t index = 0u;
    if (ram8(g, WRAM_MESSAGE_RUNNING) != 0u) {
        index = (uint8_t)g->y;
    } else {
        add_obj8(g, 0xD4u, 1);
        add_obj8(g, 0xD4u, 1);
        set_a8(g, obj8(g, 0xE1u));
        spawn_ending_cast_boss(g);
        add_obj8(g, 0xE1u, 1);
        add_obj8(g, 0xE1u, 1);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(ending_cast_fade_in_boss) {
    set_ram8(g, 8u, 0x10u);
    set_ram8(g, 9u, 0u);
    g->x = 0x0180u;
    step_palette_to_target(g);
    if (!g->c) {
        add_obj8(g, 0xD4u, 1);
        add_obj8(g, 0xD4u, 1);
    }
}

ROUTINE(ending_cast_hold_boss) {
    add_obj8(g, 0xE0u, -1);
    if (obj8(g, 0xE0u) == 0u) {
        set_ram8(g, WRAM_TILEMAP_DIRTY, ram8(g, WRAM_TILEMAP_DIRTY) | 4u);
        task_yield(g);
        clear_cast_target_palette(g);
        add_obj8(g, 0xD4u, 1);
        add_obj8(g, 0xD4u, 1);
    }
}

ROUTINE(ending_cast_fade_out_boss) {
    set_ram8(g, 8u, 0x10u);
    set_ram8(g, 9u, 0u);
    g->x = 0x0180u;
    step_palette_to_target(g);
    if (!g->c) {
        set_obj8(g, 0xDEu, 0u);
        set_obj8(g, 0xE0u, 0x78u);
        if (obj8(g, 0xDFu) < 0x7Au) {
            set_obj8(g, 0xD4u, 6u);
        } else {
            set_ram8(g, WRAM_HDMA_CHANNELS, 0u);
            set_ram8(g, WRAM_COLOUR_SELECT, 0u);
            set_obj8(g, 0xD4u, 0x12u);
        }
    }
}

ROUTINE(ending_cast_last_wait) {
    add_obj8(g, 0xE0u, -1);
    if (obj8(g, 0xE0u) != 0u) {
        return;
    }
    add_obj8(g, 0xD4u, 1);
    add_obj8(g, 0xD4u, 1);
    set_ram8(g, WRAM_HDMA_CHANNELS + 7u, 0u);
    start_scene_window(g);
    ending_cast_close_window(g);
}

ROUTINE(ending_cast_close_window) {
    add_obj16(g, 0xDAu, 4);
    add_obj16(g, 0xDCu, -4);
    if (((uint16_t)(obj16(g, 0xDCu) - obj16(g, 0xDAu)) & 0x8000u) == 0u) {
        update_ending_cast_window(g);
        return;
    }
    set_ram8(g, WRAM_STAGE_END, 0xFFu);
    g->a = (high_byte(obj16(g, 0xDCu)) << 8) | 0xFFu;
}

ROUTINE(ending_logo) {
    switch (obj8(g, 0xD4u)) {
    case 0u: ending_logo_load(g); break;
    case 2u: ending_logo_wait(g); break;
    case 4u: ending_logo_run(g); break;
    default: break;
    }
}

ROUTINE(ending_logo_load) {
    prepare_scene(g);
    set_ram8(g, WRAM_HEALTH_BAR_STATE, 4u);
    set_ram8(g, WRAM_WEAPON_BAR_STATE, 4u);
    set_ram8(g, WRAM_BOSS_BAR_STATE, 6u);
    g->y = 0x002Cu;
    load_graphics_set(g);
    task_yield(g);
    g->y = 0x005Eu;
    load_palette_set(g);
    g->y = 0x0012u;
    load_palette_set(g);
    g->y = 0x00D0u;
    load_palette_set(g);
    set_ram16(g, WRAM_CAMERA_X, 0u);
    set_ram16(g, WRAM_CAMERA_Y, 0u);
    set_ram16(g, WRAM_BG1_X, 0u);
    set_ram16(g, WRAM_BG1_Y, 0u);
    set_ram16(g, WRAM_BG2_X, 0u);
    set_ram16(g, WRAM_BG2_Y, 0u);
    set_ram8(g, WRAM_SCENE_VARS + 1u, 0u);
    set_obj8(g, 0xE0u, 0x0Eu);
    set_obj8(g, 0xD4u, 2u);
    fade_in(g);
}

ROUTINE(ending_logo_wait) {
    if (count_down(g)) {
        set_byte(g, ENDING_STEP, 4u);
        set_obj8(g, ENDING_SUB_STEP, 0u);
    }
}

ROUTINE(ending_logo_run) {
    for (;;) {
        add_ram8(g, WRAM_FRAME_COUNTER, 1);
        switch (obj8(g, 0xD5u)) {
        case 0u: ending_logo_thanks_text(g); break;
        case 2u: ending_logo_presented_text(g); break;
        case 4u: ending_logo_capcom_text(g); break;
        case 6u: ending_logo_fade_text(g); break;
        case 8u: ending_logo_nothing(g); break;
        default: break;
        }
        task_yield(g);
    }
}

ROUTINE(ending_logo_thanks_text) {
    set_a8(g, 0x48u);
    draw_text(g);
    set_obj8(g, 0xD5u, 2u);
}

ROUTINE(ending_logo_presented_text) {
    set_a8(g, 0x49u);
    draw_text(g);
    set_obj8(g, 0xD5u, 4u);
}

ROUTINE(ending_logo_capcom_text) {
    set_a8(g, 0x4Au);
    draw_text(g);
    set_ram8(g, WRAM_SCENE_VARS + 2u, 0u);
    set_ram8(g, WRAM_SCENE_VARS + 3u, 0x4Bu);
    set_obj8(g, 0xD5u, 6u);
}

ROUTINE(ending_logo_fade_text) {
    fade_last_scene_text(g);
    if (g->z) {
        ending_logo_nothing(g);
        return;
    }
    set_obj8(g, 0xD5u, 8u);
    ending_logo_nothing(g);
}

ROUTINE(ending_logo_nothing) {
    (void)g;
}

ROUTINE(load_ending_stage) {
    clear_spawn_flags(g);
    load_stage_full_health(g);
    set_ram8(g, WRAM_WEAPON_BAR_STATE, 4u);
    set_ram8(g, WRAM_HEALTH_BAR_STATE, 4u);
    task_yield(g);
}

ROUTINE(spawn_ending_cast_boss) {
    set_ram8(g, 0u, (uint8_t)g->a);
    set_ram8(g, 2u, (uint8_t)g->a >> 1);
    uint8_t index = 0u;
    uint16_t value = 0u;
    if ((int8_t)(obj8(g, 0xDFu) - 0x79u) >= 0) {
        value = (high_byte(g->a) << 8) | obj8(g, 0xDFu);
        index = (uint8_t)g->a;
    } else {
        add_obj8(g, 0xDEu, 1);
        if (rom16(g, SPAWN_ENDING_CAST_BOSS_TILE_SET + (uint8_t)g->a) == 0xFFFFu) {
            value = rom16(g, SPAWN_ENDING_CAST_BOSS_TILE_SET + (uint8_t)g->a);
            index = (uint8_t)g->a;
        } else {
            g->y = (uint8_t)g->a;
            spawn_ending_cast_part(g);
            if (ram8(g, 0u) != 0u) {
                value = (high_byte(g->a) << 8) | ram8(g, 0u);
                index = (uint8_t)g->y;
            } else {
                set_ram8(g, 2u, 0x0Fu);
                spawn_ending_cast_part(g);
                value = g->a;
                index = (uint8_t)g->y;
            }
        }
    }
    g->a = value;
    g->y = index;
}

ROUTINE(spawn_ending_cast_part) {
    uint16_t second = g->y;
    find_enemy_slot(g);
    uint16_t index = 0u;
    uint16_t value = 0u;
    if (!g->z) {
        value = g->a;
        index = (uint8_t)second;
    } else {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x66u);
        set_near8(g, g->x + OBJ_PARAM, ram8(g, 2u) + 0x2Fu);
        set_near8(g, g->x + OBJ_ATTR, 0x60u);
        set_near8(g, g->x + OBJ_GROUP, 0xFFu);
        set_near8(g, g->x + OBJ_SUB_STATE, 0x20u);
        set_near16(g, g->x + OBJ_X, 0x0038u);
        set_near16(g, g->x + OBJ_Y, 0x0740u);
        set_near16(g, g->x + OBJ_TILE_SET, rom16(g, SPAWN_ENDING_CAST_BOSS_TILE_SET + ram8(g, 0u)));
        set_near16(g, g->x + OBJ_SPAWN_FLAG, 0x00DEu);
        value = 0x00DEu;
        index = ram8(g, 0u);
    }
    g->a = value;
    g->y = (uint8_t)index;
}

ROUTINE(save_and_clear_cast_palette) {
    uint8_t own_bank = g->db;
    copy_bytes(g, 0x7F0000u + 0xCAC0u, 0x000000u + 0x0480u, 0x0020u);
    g->db = 0x7Fu;
    g->db = own_bank;
    uint16_t index = 0x0020u;
    do {
        set_ram16(g, 0x0480u + index, 0u);
        index = index - 2u;
    } while ((index & 0x8000u) == 0u);
    g->y = 0x00E0u;
}

ROUTINE(clear_cast_target_palette) {
    uint16_t index = 0x0020u;
    do {
        set_ram16(g, 0x1CAC0u + index, 0u);
        index = index - 2u;
    } while ((index & 0x8000u) == 0u);
    g->a = 0u;
    g->y = (uint8_t)g->y;
}
