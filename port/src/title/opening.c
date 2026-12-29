#include "helpers.h"

ROUTINE(run_opening) {
    switch (obj8(g, 0x3Au)) {
    case 0u: opening_load_first_scene(g); break;
    case 2u: opening_first_scene(g); break;
    case 4u:
    case 0x0Au:
    case 0x10u: opening_wait(g); break;
    case 6u: opening_load_riot_scene(g); break;
    case 8u: opening_riot_scene(g); break;
    case 0x0Cu: opening_load_dispatch_scene(g); break;
    case 0x0Eu: opening_dispatch_scene(g); break;
    case 0x12u: opening_load_base_scene(g); break;
    case 0x14u: opening_base_scene(g); break;
    case 0x16u: opening_end(g); break;
    default: break;
    }
}

ROUTINE(opening_load_first_scene) {
    set_a8(g, 2u);
    g->x = 0u;
    cx4_load_page(g);
    reg_write8(g, 0x7F4Cu, 1u);
    set_obj8(g, 0x3Au, 2u);
    set_obj8(g, 0x3Bu, 0u);
    prepare_scene(g);
    set_ram8(g, WRAM_STAGE, 0u);
    set_ram8(g, WRAM_ARMOUR, 0u);
    set_ram8(g, WRAM_CHECKPOINT, 5u);
    load_scene(g);
    set_a8(g, 0x25u);
    sound_play_song(g);
    start_scene_window(g);
    opening_start_second_window(g);
}

ROUTINE(opening_first_scene) {
    switch (obj8(g, 0x3Bu)) {
    case 0u: opening_first_scene_start(g); break;
    case 2u: opening_first_scene_start_text(g); break;
    case 4u: opening_first_scene_wait_text(g); break;
    case 6u: opening_first_scene_end(g); break;
    default: break;
    }
}

ROUTINE(opening_first_scene_start) {
    set_obj8(g, 0xD8u, 0x30u);
    g->y = 0x011Cu;
    load_palette_set(g);
    set_obj8(g, 0x3Bu, 2u);
    g->y = (uint8_t)g->y;
    start_fade_in(g);
}

ROUTINE(opening_first_scene_start_text) {
    add_obj8(g, 0xD8u, -1);
    if (obj8(g, 0xD8u) == 0u) {
        set_obj8(g, 0xD8u, 4u);
        set_obj8(g, 0xD9u, 0x80u);
        set_a8(g, 0x3Eu);
        start_message(g);
        set_obj8(g, 0x3Bu, 4u);
    }
}

ROUTINE(opening_first_scene_wait_text) {
    opening_scroll_back_layer(g);
    run_opening_searchlight(g);
    if (ram8(g, WRAM_MESSAGE_RUNNING) == 0u) {
        add_obj8(g, 0x3Bu, 1);
        add_obj8(g, 0x3Bu, 1);
    }
}

ROUTINE(opening_first_scene_end) {
    opening_scroll_back_layer(g);
    run_opening_searchlight(g);
    if (obj8(g, 0xD9u) == 0x20u) {
        start_fade_out(g);
    }
    add_obj8(g, 0xD9u, -1);
    if (obj8(g, 0xD9u) == 0u) {
        set_obj8(g, 0xD9u, 0x60u);
        set_ram8(g, WRAM_STAGE_END, 0x80u);
        set_obj8(g, 0x3Au, 4u);
        set_obj8(g, 0x3Bu, 0u);
    }
}

ROUTINE(opening_wait) {
    add_obj8(g, 0xD9u, -1);
    if (obj8(g, 0xD9u) == 0u) {
        add_obj8(g, 0x3Au, 1);
        add_obj8(g, 0x3Au, 1);
    }
}

ROUTINE(opening_load_riot_scene) {
    add_obj8(g, 0x3Au, 1);
    add_obj8(g, 0x3Au, 1);
    set_obj8(g, 0x3Bu, 0u);
    prepare_scene(g);
    set_ram8(g, WRAM_STAGE, 0u);
    set_ram8(g, WRAM_ARMOUR, 0u);
    set_ram8(g, WRAM_CHECKPOINT, 6u);
    load_scene(g);
}

ROUTINE(opening_riot_scene) {
    switch (obj8(g, 0x3Bu)) {
    case 0u: opening_riot_scene_load_graphics(g); break;
    case 2u: opening_riot_scene_start(g); break;
    case 4u: opening_riot_scene_start_text(g); break;
    case 6u: opening_riot_scene_pan(g); break;
    case 8u: opening_riot_scene_fade_flash(g); break;
    case 0x0Au: opening_riot_scene_wait_text(g); break;
    case 0x0Cu: opening_riot_scene_end(g); break;
    default: break;
    }
}

ROUTINE(opening_riot_scene_load_graphics) {
    g->y = 0x01C4u;
    load_palette_set(g);
    g->y = 0x011Cu;
    load_palette_set(g);
    set_ram8(g, WRAM_TILEMAP_DIRTY, ram8(g, WRAM_TILEMAP_DIRTY) | 1u);
    task_yield(g);
    g->y = 0x0050u;
    load_graphics_set(g);
    task_yield(g);
    g->y = 0x0038u;
    load_graphics_set(g);
    task_yield(g);
    g->y = 0x00C8u;
    load_graphics_set(g);
    task_yield(g);
    set_obj16(g, 0xB5u, 0x0100u);
    set_obj16(g, 0xB7u, 0x0018u);
    set_obj16(g, 0xBBu, 0xFFE0u);
    opening_hide_player(g);
    add_obj8(g, 0x3Bu, 1);
    add_obj8(g, 0x3Bu, 1);
    start_scene_window(g);
    opening_start_second_window(g);
}

ROUTINE(opening_riot_scene_start) {
    set_obj8(g, 0xD8u, 0x30u);
    add_obj8(g, 0x3Bu, 1);
    add_obj8(g, 0x3Bu, 1);
    set_obj8(g, 0xCAu, 0x92u);
    set_obj8(g, 0xCBu, 0x1Fu);
    set_obj8(g, 0xCCu, 0x1Fu);
    set_obj8(g, 0xCDu, 0x1Fu);
    start_fade_in(g);
}

ROUTINE(opening_riot_scene_start_text) {
    add_obj8(g, 0xD8u, -1);
    uint8_t index = 0u;
    if (obj8(g, 0xD8u) != 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, 0xD8u, 4u);
        set_obj8(g, 0xD9u, 0x80u);
        set_a8(g, 0x19u);
        start_message(g);
        add_ram8(g, WRAM_FREEZE_CAMERA, 1);
        add_ram8(g, WRAM_SCENE_VARS + 2u, 1);
        opening_riot_spawn_lights(g);
        add_obj8(g, 0x3Bu, 1);
        add_obj8(g, 0x3Bu, 1);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(opening_riot_scene_pan) {
    uint16_t value = 0u;
    if ((ram8(g, WRAM_TASK_FRAMES) & 7u) != 0u) {
        value = (high_byte(g->a) << 8) | (ram8(g, WRAM_TASK_FRAMES) & 7u);
    } else {
        uint8_t value_3 = obj8(g, 0xCBu);
        if (value_3 == 0u) {
            value = (high_byte(g->a) << 8) | value_3;
        } else {
            add_obj8(g, 0xCBu, -1);
            add_obj8(g, 0xCCu, -1);
            add_obj8(g, 0xCDu, -1);
            add_obj16(g, 0xBBu, 1);
            add_ram16(g, WRAM_CAMERA_Y, 1);
            value = (high_byte(g->a) << 8) | value_3;
        }
    }
    uint8_t value_2 = 0u;
    if (ram8(g, WRAM_MESSAGE_CUE) == 0u) {
        value_2 = ram8(g, WRAM_MESSAGE_CUE);
    } else {
        set_obj8(g, 0xCAu, 1u);
        set_obj8(g, 0xCBu, 0x1Fu);
        set_obj8(g, 0xCCu, 0x1Fu);
        set_obj8(g, 0xCDu, 0x1Fu);
        add_obj8(g, 0x3Bu, 1);
        add_obj8(g, 0x3Bu, 1);
        value_2 = 0x1Fu;
    }
    g->a = (high_byte(value) << 8) | value_2;
    update_objects(g);
    draw_all_sprites(g);
}

ROUTINE(opening_riot_scene_fade_flash) {
    if (ram8(g, WRAM_MESSAGE_CUE) != 0u) {
        set_obj8(g, 0xB6u, 0u);
        if ((ram8(g, WRAM_TASK_FRAMES) & 1u) == 0u) {
            add_obj8(g, 0xCBu, -1);
            add_obj8(g, 0xCCu, -1);
            add_obj8(g, 0xCDu, -1);
            if (obj8(g, 0xCDu) == 0u) {
                add_obj8(g, 0x3Bu, 1);
                add_obj8(g, 0x3Bu, 1);
            }
        }
    }
}

ROUTINE(opening_riot_scene_wait_text) {
    if (ram8(g, WRAM_MESSAGE_RUNNING) == 0u) {
        add_obj8(g, 0x3Bu, 1);
        add_obj8(g, 0x3Bu, 1);
    }
}

ROUTINE(opening_riot_scene_end) {
    if (obj8(g, 0xD9u) == 0x20u) {
        start_fade_out(g);
    }
    add_obj8(g, 0xD9u, -1);
    if (obj8(g, 0xD9u) == 0u) {
        set_obj8(g, 0xD9u, 0x60u);
        set_ram8(g, WRAM_STAGE_END, 0x80u);
        add_obj8(g, 0x3Au, 1);
        add_obj8(g, 0x3Au, 1);
        set_obj8(g, 0x3Bu, 0u);
    }
}

ROUTINE(opening_load_dispatch_scene) {
    add_obj8(g, 0x3Au, 1);
    add_obj8(g, 0x3Au, 1);
    prepare_scene(g);
    g->y = 0x00B8u;
    load_graphics_set(g);
    task_yield(g);
    g->y = 0x00B4u;
    load_graphics_set(g);
    task_yield(g);
    g->y = 0x00B6u;
    load_graphics_set(g);
    task_yield(g);
    g->y = 0x0174u;
    load_palette_set(g);
    g->y = 0x011Cu;
    load_palette_set(g);
    reg_write8(g, BG2SC, 0x58u);
    set_obj8(g, 0xD8u, 0x30u);
    start_scene_window(g);
    set_obj16(g, 0xDAu, 0u);
    set_obj16(g, 0xDCu, 0x00FFu);
    set_obj16(g, 0xDEu, 0x0040u);
    set_obj16(g, 0xE0u, 0x009Fu);
    update_opening_window(g);
    start_fade_in(g);
}

ROUTINE(opening_dispatch_scene) {
    add_ram16(g, WRAM_BG2_X, -8);
    switch (obj8(g, 0x3Bu)) {
    case 0u: opening_dispatch_scene_start_text(g); break;
    case 2u: opening_dispatch_scene_wait_text(g); break;
    case 4u: opening_dispatch_scene_end(g); break;
    default: break;
    }
}

ROUTINE(opening_dispatch_scene_start_text) {
    add_obj8(g, 0xD8u, -1);
    if (obj8(g, 0xD8u) == 0u) {
        set_a8(g, 0x22u);
        start_message(g);
        set_obj8(g, 0x3Bu, 2u);
    }
}

ROUTINE(opening_dispatch_scene_wait_text) {
    if (ram8(g, WRAM_MESSAGE_RUNNING) == 0u) {
        set_obj8(g, 0xD9u, 0xC0u);
        set_obj8(g, 0x3Bu, 4u);
    }
}

ROUTINE(opening_dispatch_scene_end) {
    if (obj8(g, 0xD9u) == 0x20u) {
        start_fade_out(g);
    }
    add_obj8(g, 0xD9u, -1);
    if (obj8(g, 0xD9u) == 0u) {
        set_obj8(g, 0xD9u, 0x20u);
        add_obj8(g, 0x3Au, 1);
        add_obj8(g, 0x3Au, 1);
        set_obj8(g, 0x3Bu, 0u);
    }
}

ROUTINE(opening_load_base_scene) {
    add_obj8(g, 0x3Au, 1);
    add_obj8(g, 0x3Au, 1);
    prepare_scene(g);
    set_ram8(g, WRAM_CHECKPOINT, 1u);
    set_ram8(g, WRAM_MAIN_LAYERS, 0x14u);
    set_ram8(g, WRAM_SUB_LAYERS, 0u);
    set_ram8(g, WRAM_COLOUR_SELECT, 1u);
    set_ram8(g, WRAM_COLOUR_MATH, 0xA0u);
    set_ram8(g, WRAM_FIXED_RED, 0x10u);
    set_ram8(g, WRAM_FIXED_GREEN, 0x10u);
    set_ram8(g, WRAM_FIXED_BLUE, 0x10u);
    set_obj8(g, OBJ_DAMAGE, 0xFFu);
    set_obj8(g, OBJ_Y_ACCEL, 8u);
    load_scene(g);
    start_scene_window(g);
    set_ram8(g, WRAM_MAIN_LAYERS, 4u);
    update_opening_window(g);
    update_player(g);
    opening_hide_player(g);
    add_ram8(g, WRAM_FREEZE_SMALL_OBJECTS, 1);
    g->y = 0x011Cu;
    load_palette_set(g);
    g->y = (uint8_t)g->y;
}

ROUTINE(opening_base_scene) {
    switch (obj8(g, 0x3Bu)) {
    case 0u: opening_base_scene_start_text(g); break;
    case 2u: opening_base_scene_wait_text(g); break;
    case 4u: opening_base_scene_open_window(g); break;
    case 6u: opening_base_scene_attack(g); break;
    case 8u: opening_base_scene_pan_up(g); break;
    case 0x0Au: opening_base_scene_shrink_window(g); break;
    case 0x0Cu: opening_base_scene_wait_alert(g); break;
    case 0x0Eu: opening_base_scene_end(g); break;
    default: break;
    }
}

ROUTINE(opening_base_scene_start_text) {
    set_a8(g, 0x23u);
    start_message(g);
    set_ram8(g, WRAM_MAIN_LAYERS, 4u);
    add_obj8(g, 0x3Bu, 1);
    add_obj8(g, 0x3Bu, 1);
    start_fade_in(g);
}

ROUTINE(opening_base_scene_wait_text) {
    uint8_t index = 0u;
    if (ram8(g, WRAM_MESSAGE_RUNNING) != 0u) {
        index = (uint8_t)g->y;
    } else {
        set_ram8(g, WRAM_TILEMAP_DIRTY, ram8(g, WRAM_TILEMAP_DIRTY) | 4u);
        set_a8(g, 8u);
        task_wait(g);
        set_obj8(g, 0xD8u, 0x40u);
        set_obj8(g, 0xD9u, 0xFFu);
        add_obj8(g, 0x3Bu, 1);
        add_obj8(g, 0x3Bu, 1);
        set_ram8(g, WRAM_SECTION_DATA, 0x0Au);
        start_load_section_sprites(g);
        update_opening_window(g);
        set_ram8(g, WRAM_MAIN_LAYERS, 0x17u);
        set_ram8(g, WRAM_FREEZE_CAMERA, 0u);
        set_ram16(g, WRAM_CAMERA_TARGET_MIN_Y, 0x0100u);
        set_ram16(g, WRAM_PLAYER_Y, 0x0480u);
        set_obj16(g, 0xDAu, 0u);
        set_obj16(g, 0xDCu, 0x00FFu);
        set_obj16(g, 0xDEu, 0x0070u);
        set_obj16(g, 0xE0u, 0x0071u);
        update_opening_window(g);
        index = (uint8_t)g->y;
    }
    g->y = index;
    update_objects(g);
}

ROUTINE(opening_base_scene_open_window) {
    update_opening_window(g);
    if (obj16(g, 0xDEu) == 0x0018u) {
        add_obj8(g, 0x3Bu, 1);
        add_obj8(g, 0x3Bu, 1);
        set_ram8(g, WRAM_COLOUR_MATH, 3u);
        set_obj8(g, 0xD9u, 0u);
        set_obj8(g, 0xD8u, 0u);
        add_ram8(g, WRAM_SCENE_VARS + 2u, 1);
    } else {
        add_obj16(g, 0xDEu, -1);
        add_obj16(g, 0xDEu, -1);
        add_obj16(g, 0xE0u, 1);
        add_obj16(g, 0xE0u, 1);
    }
}

ROUTINE(opening_base_scene_attack) {
    opening_flash_randomly(g);
    opening_explode_low_at_random(g);
    opening_explode_right_at_random(g);
    opening_spawn_two_flyer_kinds(g);
    add_obj8(g, 0xD9u, -1);
    if (obj8(g, 0xD9u) == 0u) {
        add_obj8(g, 0x3Bu, 1);
        add_obj8(g, 0x3Bu, 1);
        set_ram8(g, WRAM_SCENE_VARS + 2u, 0u);
    }
    update_objects(g);
    draw_all_sprites(g);
}

ROUTINE(opening_base_scene_pan_up) {
    opening_flash_randomly(g);
    opening_explode_right_at_random(g);
    opening_spawn_two_flyer_kinds(g);
    uint16_t player_y = ram16(g, WRAM_PLAYER_Y);
    uint8_t value = 0u;
    uint8_t value_2 = 0u;
    if ((int16_t)(player_y - 0x0140u) < 0) {
        add_obj8(g, 0x3Bu, 1);
        add_obj8(g, 0x3Bu, 1);
        value = high_byte(player_y);
        value_2 = player_y;
    } else {
        set_ram16(g, WRAM_PLAYER_Y, player_y - 4u);
        value = high_byte(ram16(g, WRAM_PLAYER_Y));
        value_2 = ram16(g, WRAM_PLAYER_Y);
    }
    g->a = (value << 8) | value_2;
    update_objects(g);
    draw_all_sprites(g);
}

ROUTINE(opening_base_scene_shrink_window) {
    opening_flash_randomly(g);
    opening_spawn_random_flyer(g);
    uint16_t second = g->y;
    opening_spawn_passing_carrier(g);
    uint8_t index = 0u;
    if (obj16(g, 0xE0u) == 0x009Fu) {
        add_obj8(g, 0x3Bu, 1);
        add_obj8(g, 0x3Bu, 1);
        set_a8(g, 0x51u);
        start_message(g);
        index = second;
    } else {
        add_obj16(g, 0xE0u, -1);
        update_opening_window(g);
        index = (uint8_t)g->y;
    }
    g->y = index;
    update_objects(g);
    draw_all_sprites(g);
}

ROUTINE(opening_base_scene_wait_alert) {
    opening_flash_randomly(g);
    opening_spawn_random_flyer(g);
    opening_spawn_passing_carrier(g);
    if (ram8(g, WRAM_MESSAGE_RUNNING) != 0u) {
        update_objects(g);
        draw_all_sprites(g);
        return;
    }
    set_obj8(g, 0xD9u, 0xF0u);
    add_obj8(g, 0x3Bu, 1);
    add_obj8(g, 0x3Bu, 1);
    start_fade_out(g);
}

ROUTINE(opening_base_scene_end) {
    add_obj8(g, 0xD9u, -1);
    if (obj8(g, 0xD9u) == 0u) {
        add_obj8(g, 0x3Au, 1);
        add_obj8(g, 0x3Au, 1);
        set_obj8(g, 0x3Bu, 0u);
    }
}

ROUTINE(opening_end) {
    g->y = 2u;
    sound_fade_out(g);
    reg_write8(g, BG2SC, 0x59u);
    set_ram8(g, WRAM_MAIN_LAYERS, 0x13u);
    set_ram8(g, WRAM_COLOUR_SELECT, 0u);
    set_ram8(g, WRAM_COLOUR_MATH, 0u);
    set_ram8(g, WRAM_FIXED_RED, 0u);
    set_ram8(g, WRAM_FIXED_GREEN, 0u);
    set_ram8(g, WRAM_FIXED_BLUE, 0u);
    set_obj8(g, 0x39u, 4u);
    set_obj8(g, 0x3Au, 0u);
    prepare_scene(g);
}

ROUTINE(opening_hide_player) {
    set_ram8(g, WRAM_PLAYER_VISIBLE, 0u);
    player_held_by_boss(g);
    set_ram8(g, WRAM_HEALTH_BAR_STATE, 4u);
}

ROUTINE(start_scene_window) {
    reg_write8(g, BG3SC, 0x0Au);
    set_ram8(g, WRAM_MAIN_LAYERS, 0x17u);
    set_ram8(g, WRAM_SUB_LAYERS, 0x17u);
    reg_write8(g, TMW, 0x17u);
    set_ram8(g, WRAM_WINDOW_BG12, 0x33u);
    set_ram8(g, WRAM_WINDOW_OBJ, 0x33u);
    set_ram8(g, WRAM_WINDOW_BG34, 2u);
    set_ram8(g, WRAM_BG_MODE, ram8(g, WRAM_BG_MODE) & 0xF7u);
    set_ram8(g, WRAM_COLOUR_SELECT, 0u);
    set_ram8(g, WRAM_FIXED_RED, 0u);
    set_ram8(g, WRAM_FIXED_GREEN, 0u);
    set_ram8(g, WRAM_FIXED_BLUE, 0u);
    set_ram8(g, WRAM_COLOUR_MATH, 1u);
    set_ram16(g, WRAM_BG3_X, 0u);
    set_ram16(g, WRAM_BG3_Y, 0u);
    uint8_t own_bank = g->db;
    copy_bytes(g, 0x000000u + 0x08D1u, 0x060000u + (uint16_t)START_SCENE_WINDOW_DATA, 7u);
    g->db = 0u;
    g->db = own_bank;
    g->y = 0x00D8u;
}

ROUTINE(opening_start_second_window) {
    uint8_t own_bank = g->db;
    copy_bytes(g, 0x000000u + 0x08D8u, 0x060000u + (uint16_t)OPENING_START_SECOND_WINDOW_DATA, 7u);
    g->db = 0u;
    copy_bytes(g, 0x000000u + 0x0952u, 0x060000u + (uint16_t)OPENING_START_SECOND_WINDOW_DATA_2, 0x0014u);
    g->db = 0u;
    g->db = own_bank;
    g->y = 0x0066u;
}

ROUTINE(update_opening_window) {
    uint16_t own_page = g->dp;
    g->dp = 0x00DAu;
    build_window_box_long(g);
    g->dp = own_page;
}

ROUTINE(opening_flash_randomly) {
    if (obj8(g, 0xCBu) == 0u) {
        if (obj8(g, 0xD8u) != 0u) {
            add_obj8(g, 0xD8u, -1);
            if (obj8(g, 0xD8u) == 0u) {
                set_obj8(g, 0xCBu, 0x0Au);
                set_obj8(g, 0xCCu, 2u);
                set_obj8(g, 0xCDu, 2u);
            }
        } else {
            random(g);
            set_obj8(g, 0xD8u, (uint8_t)g->a & 0x1Fu);
        }
    } else {
        add_obj8(g, 0xCBu, -1);
        if (obj8(g, 0xCCu) != 0u) {
            add_obj8(g, 0xCCu, -1);
            add_obj8(g, 0xCDu, -1);
        }
    }
}

ROUTINE(opening_scroll_back_layer) {
    draw_next_back_column(g);
    add_obj8(g, 0xD8u, -1);
    if (obj8(g, 0xD8u) == 0u) {
        set_obj8(g, 0xD8u, 4u);
        add_ram16(g, WRAM_BG2_X, 1);
        if (ram16(g, WRAM_BG2_X) == 0x0200u) {
            set_ram16(g, WRAM_BG2_X, 0u);
        }
    }
}

ROUTINE(draw_next_back_column) {
    set_obj16(g, OBJ_ACTIVE, ram16(g, WRAM_BG2_X) + 0x0108u);
    set_obj16(g, OBJ_SUB_STATE, ram16(g, WRAM_BG2_Y));
    uint16_t own_page = g->dp;
    uint8_t own_bank = g->db;
    g->dp = 0u;
    select_back_layer(g);
    draw_map_column(g);
    g->dp = own_page;
    g->db = own_bank;
}

ROUTINE(open_wide_message_window) {
    set_ram8(g, 8u, (uint8_t)g->a);
    set_ram8(g, 0u, 0x7Fu);
    set_ram8(g, 2u, 0xC4u);
    set_ram8(g, 4u, 0x80u);
    set_ram8(g, 6u, 0x25u);
    open_message_window_at(g);
}

ROUTINE(task_title_flash) {
    play_sound_here(g, 0x1Du);
    task_yield(g);
    set_ram8(g, WRAM_FIXED_RED, 0u);
    set_ram8(g, WRAM_FIXED_GREEN, 0u);
    set_ram8(g, WRAM_FIXED_BLUE, 0u);
    set_ram8(g, WRAM_COLOUR_MATH, 0x3Fu);
    set_ram8(g, WRAM_COLOUR_SELECT, 0u);
    do {
        add_ram8(g, WRAM_FIXED_RED, 1);
        add_ram8(g, WRAM_FIXED_GREEN, 1);
        add_ram8(g, WRAM_FIXED_BLUE, 1);
        task_yield(g);
    } while (ram8(g, WRAM_FIXED_RED) != 0x1Fu);
    set_a8(g, 1u);
    draw_text_long(g);
    load_title_tilemap_long(g);
    set_ram8(g, WRAM_MAIN_LAYERS, 0x13u);
    set_a8(g, 0x1Fu);
    task_wait(g);
    do {
        add_ram8(g, WRAM_FIXED_RED, -1);
        add_ram8(g, WRAM_FIXED_GREEN, -1);
        add_ram8(g, WRAM_FIXED_BLUE, -1);
        task_yield(g);
    } while (ram8(g, WRAM_FIXED_RED) != 0u);
    task_end(g);
}

ROUTINE(task_wait_layer_3) {
    set_ram8(g, WRAM_MAIN_LAYERS, 0x17u);
    set_ram8(g, WRAM_BG3_MAP, 9u);
    set_ram8(g, WRAM_BG3_Y, 0xFFu);
    set_ram8(g, WRAM_BG3_Y + 1u, 0xFFu);
    uint8_t value = 0u;
    for (;;) {
        set_ram16(g, WRAM_BG3_X, ram16(g, WRAM_BG1_X));
        task_yield(g);
        if (ram8(g, WRAM_BG3_X) == 0u) {
            if (ram8(g, WRAM_STAGE) == 8u) {
                value = 0x0Fu;
            } else {
                value = 3u;
            }
            if (value == ram8(g, WRAM_BG3_X + 1u)) {
                break;
            }
        }
    }
    task_end(g);
}

ROUTINE(task_flash_to_white) {
    set_ram8(g, 0x0058u, 0u);
    uint8_t own_bank = g->db;
    copy_bytes(g, 0x7F0000u + 0xA400u, 0x000000u + 0x0300u, 0x0100u);
    g->db = 0x7Fu;
    copy_bytes(g, 0x7F0000u + 0xA500u, 0x000000u + 0x0480u, 0x0080u);
    g->db = 0x7Fu;
    g->db = own_bank;
    set_ram8(g, 0x0059u, 0x1Fu);
    do {
        set_a8(g, 2u);
        task_wait(g);
        set_ram16(g, 0u, 0x0400u);
        g->x = 0u;
        g->y = 0x0100u;
        palette_add(g);
        if (ram8(g, WRAM_CLEAR_ENEMIES) == 0u) {
            g->x = 0x0180u;
            g->y = 0x0200u;
            palette_add(g);
        }
        add_ram8(g, 0x0059u, -1);
    } while (ram8(g, 0x0059u) != 0u);
    add_ram8(g, 0x0058u, 1);
    flash_white(g);
    set_ram8(g, 0x0059u, 0x1Fu);
    do {
        set_a8(g, 2u);
        task_wait(g);
        set_ram16(g, 0u, 0x0020u);
        g->x = 0u;
        g->y = 0x0100u;
        palette_add(g);
        add_ram8(g, 0x0059u, -1);
    } while (ram8(g, 0x0059u) != 0u);
    add_ram8(g, 0x0058u, 1);
    flash_white(g);
    set_ram8(g, 0x0059u, 0x1Fu);
    do {
        set_a8(g, 2u);
        task_wait(g);
        set_ram16(g, 0u, 1u);
        g->x = 0u;
        g->y = 0x0100u;
        palette_add(g);
        if (ram8(g, WRAM_CLEAR_ENEMIES) == 0u) {
            set_ram16(g, 0u, 0x0421u);
            g->x = 0x0180u;
            g->y = 0x0200u;
            palette_subtract(g);
        }
        add_ram8(g, 0x0059u, -1);
    } while (ram8(g, 0x0059u) != 0u);
    add_ram8(g, 0x0058u, 1);
    if (ram8(g, WRAM_CLEAR_ENEMIES) == 0u) {
        set_a8(g, 0x3Cu);
        task_wait(g);
        set_ram8(g, 0x0059u, 0x1Fu);
        do {
            set_a8(g, 2u);
            task_wait(g);
            set_ram16(g, 0u, 0x0421u);
            g->x = 0x0180u;
            g->y = 0x0200u;
            palette_add(g);
            add_ram8(g, 0x0059u, -1);
        } while (ram8(g, 0x0059u) != 0u);
    }
    add_ram8(g, 0x0058u, 1);
    if (ram8(g, WRAM_CLEAR_ENEMIES) != 0u) {
        task_end(g);
        return;
    }
    set_a8(g, 0x78u);
    task_wait(g);
    add_ram8(g, 0x0058u, 1);
    set_ram16(g, 0x005Au, 0x7FFFu);
    do {
        task_yield(g);
        load_palette_saved(g);
        set_ram16(g, 0u, ram16(g, 0x005Au));
        g->x = 0u;
        g->y = 0x0100u;
        palette_add(g);
        g->x = 0x0180u;
        g->y = 0x0200u;
        palette_add(g);
        set_ram16(g, 0x005Au, ram16(g, 0x005Au) - 0x0421u);
    } while ((ram16(g, 0x005Au) & 0x8000u) == 0u);
    set_ram8(g, 0x0058u, 0xFFu);
    task_end(g);
}
