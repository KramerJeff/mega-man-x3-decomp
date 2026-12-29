#include "game/common.h"

#define CAMERA_ACTIVE 0x1E58u
#define BACK_LAYER_ACTIVE 0x1E98u
#define SCENE_PAGE_D3 0x00D3u

static bool boss_intro_skipped(Game *g) {
    uint8_t stage = ram8(g, WRAM_STAGE);
    g->x = stage;
    if (stage == 0u || rom8(g, STAGE_INTRO_CHECK_DATA + stage) == 0u) {
        return true;
    }
    count_weapons(g);
    g->x = ram8(g, WRAM_STAGE);
    set_a8(g, (uint8_t)(g->a & rom8(g, STAGE_INTRO_CHECK_DATA_2 + g->x)));
    return (uint8_t)g->a != 0u;
}

ROUTINE(init_new_game) {
    set_ram8(g, WRAM_STAGE, 0u);
    set_ram8(g, WRAM_FINAL_STAGE, 0u);
    set_ram8(g, WRAM_STORY_SCENES, 0u);
    set_ram8(g, WRAM_STORY_SCENES + 1u, 0u);
    set_ram8(g, WRAM_PROGRESS_FLAGS, 0u);
    set_ram8(g, WRAM_ENDING_STARTED, 0u);
    set_ram8(g, WRAM_STAGE_SELECT_CURSOR, 0u);
    set_ram8(g, WRAM_RIDE_ARMOURS_AND_CHIPS, 0u);
    set_ram8(g, WRAM_REMATCHES_WON, 0u);
    set_ram8(g, WRAM_LIVES, 2u);
    set_ram8(g, WRAM_MAX_HEALTH, 0x10u);
    set_ram8(g, WRAM_ARMOUR, 0u);
    set_ram8(g, WRAM_OPENING_DONE, 0u);
    set_ram8(g, WRAM_STAGE_STARTED, 0u);
    set_ram8(g, WRAM_HEART_TANKS, 0u);
    set_ram8(g, WRAM_RIDE_ARMOURS_AND_CHIPS, 0u);
    set_ram16(g, WRAM_SUB_TANKS, 0u);
    set_ram16(g, WRAM_SUB_TANKS + 2u, 0u);
    clear_weapon_energy(g);
    set_ram8(g, WRAM_HYPER_ENERGY + 5u, 0x40u);
    set_obj8(g, 0xD0u, 2u);
    set_obj8(g, 0xD1u, 0u);
    set_obj8(g, 0xD2u, 0u);
    g->x = 0u;
    clear_tilemap(g);
    g->x = 1u;
    clear_tilemap(g);
    reset_display(g);
    clear_objects(g);
    clear_hdma(g);
    clear_screen(g);
}

ROUTINE(run_play) {
    switch (obj8(g, 0xD1u)) {
    case 0u: open_stage_select(g); break;
    case 2u: run_stage_intro(g); break;
    case 4u: run_stage(g); break;
    case 6u: run_ending_step(g); break;
    case 8u: play_nothing(g); break;
    case 0x0Au: run_game_over_step(g); break;
    default: break;
    }
}

ROUTINE(open_stage_select) {
    uint8_t value = 0u;
    if (obj8(g, 0xD2u) != 0u) {
        value = (uint8_t)g->a;
    } else {
        add_obj8(g, 0xD2u, 1);
        reset_display(g);
        clear_objects(g);
        clear_hdma(g);
        clear_screen(g);
        if (ram8(g, WRAM_OPENING_DONE) == 0u) {
            set_ram8(g, WRAM_STAGE, 0u);
            set_ram8(g, WRAM_ARMOUR, 0u);
            set_obj8(g, 0xD1u, 2u);
            set_obj8(g, 0xD2u, 0u);
            set_obj8(g, 0xD3u, 0u);
            set_obj8(g, 0xD4u, 0u);
            set_obj8(g, 0xD5u, 0u);
            set_ram8(g, 0x1E59u, 0u);
            set_ram8(g, 0x1E5Au, 0u);
            set_ram8(g, 0x1E5Bu, 0u);
            return;
        }
        value = ram8(g, WRAM_OPENING_DONE);
    }
    uint16_t own_page = g->dp;
    g->dp = 0x1E58u;
    set_a8(g, value);
    switch (obj8(g, OBJ_STATE)) {
    case 0u: stage_select_load(g); break;
    case 2u: stage_select_draw_map(g); break;
    case 4u: stage_select_fade_in(g); break;
    case 6u: stage_select_reveal_lab(g); break;
    case 8u: stage_select_nothing(g); break;
    case 0x0Au: stage_select_choose(g); break;
    case 0x0Cu: stage_select_leave(g); break;
    default: break;
    }
    g->dp = own_page;
    set_ram8(g, WRAM_HEALTH_BAR_STATE, 8u);
    set_ram8(g, WRAM_BAR_X, 0u);
    set_ram8(g, WRAM_BAR_X + 1u, 0u);
    set_ram8(g, WRAM_BAR_SPRITE_COUNT, 0u);
    uint16_t own_page_2 = g->dp;
    g->dp = 0u;
    update_effects(g);
    g->dp = own_page_2;
    draw_all_sprites(g);
}

ROUTINE(run_stage_intro) {
    switch (obj8(g, 0xD2u)) {
    case 0u: stage_intro_check(g); break;
    case 2u: stage_intro_show_boss(g); break;
    case 4u: stage_intro_load(g); break;
    default: break;
    }
}

ROUTINE(stage_intro_check) {
    set_ram8(g, WRAM_SKIP_WEAPON_GET, 0u);
    if (boss_intro_skipped(g)) {
        set_ram8(g, WRAM_SKIP_WEAPON_GET, 1u);
        set_a8(g, 4u);
        set_obj8(g, PLAY_SUB_STEP, 4u);
    } else {
        set_a8(g, 2u);
        set_obj8(g, PLAY_SUB_STEP, 2u);
    }
}

ROUTINE(stage_intro_show_boss) {
    uint16_t own_page = g->dp;
    g->dp = 0x0D18u;
    switch (ram8(g, WRAM_PLAY_SUB_SUB_STEP)) {
    case 0u: boss_intro_load(g); break;
    case 2u: boss_intro_brighten(g); break;
    case 4u: boss_intro_spawn_pieces(g); break;
    case 6u: boss_intro_open_window(g); break;
    case 8u: boss_intro_fade_flash(g); break;
    case 0x0Au: boss_intro_second_flash(g); break;
    case 0x0Cu: boss_intro_fade_second_flash(g); break;
    case 0x0Eu: boss_intro_boss(g); break;
    case 0x10u: boss_intro_fade_name_flash(g); break;
    case 0x12u: boss_intro_end(g); break;
    default: break;
    }
    g->dp = own_page;
    update_enemies(g);
    update_effects(g);
    if (ram8(g, WRAM_PLAY_SUB_SUB_STEP) >= 4u && ram8(g, WRAM_PLAY_SUB_SUB_STEP) < 0x12u && (ram8(g, WRAM_PAD1_HELD + 1u) & 0xD0u) != 0u) {
        set_ram8(g, 0x0D4Du, 1u);
        set_ram8(g, WRAM_PLAY_SUB_SUB_STEP, 0x12u);
    }
    g->dp = 0u;
    draw_all_sprites(g);
}

ROUTINE(stage_intro_load) {
    set_ram8(g, WRAM_CHECKPOINT, 0u);
    uint8_t value = 0u;
    if (ram8(g, WRAM_ENDING_STARTED) == 0u) {
        value = ram8(g, WRAM_ENDING_STARTED);
    } else {
        set_ram8(g, WRAM_CHECKPOINT, 4u);
        value = 4u;
    }
    set_a8(g, value);
    refill_weapons(g);
    set_ram8(g, WRAM_BG_MODE, 9u);
    set_ram8(g, 0xFFC6u, 1u);
    g->x = 0u;
    clear_tilemap(g);
    g->x = 1u;
    clear_tilemap(g);
    reset_display(g);
    clear_objects(g);
    clear_hdma(g);
    clear_screen(g);
    g->y = 0x0012u;
    load_palette_set(g);
    task_yield(g);
    g->x = 1u;
    clear_tilemap(g);
    g->y = 0x0020u;
    load_graphics_set(g);
    task_yield(g);
    uint8_t value_2 = 0u;
    if (ram8(g, WRAM_STAGE) != 0x0Eu) {
        value_2 = ram8(g, WRAM_STAGE);
    } else {
        value_2 = 0x0Bu;
    }
    g->y = (uint8_t)((value_2 << 1) + 4u);
    load_graphics_set(g);
    set_obj8(g, 0xD1u, 4u);
    set_obj8(g, 0xD2u, 0u);
    set_obj8(g, 0xD3u, 0u);
}

ROUTINE(run_stage) {
    switch (obj8(g, 0xD2u)) {
    case 0u: stage_load(g); break;
    case 2u: stage_fade_in(g); break;
    case 4u: stage_play(g); break;
    case 6u: stage_player_died(g); break;
    case 8u: stage_clear_wait(g); break;
    case 0x0Au: run_stage_exit(g); break;
    case 0x0Cu: play_nothing(g); break;
    case 0x0Eu: run_section_change(g); break;
    case 0x10u: run_zero_lost_scene(g); break;
    default: break;
    }
}

ROUTINE(stage_load) {
    if (obj8(g, 0xD3u) != 0u) {
        uint16_t value = ram16(g, WRAM_CAMERA_Y) + 0x0020u;
        add_ram16(g, WRAM_CAMERA_Y, 32);
        if (value == obj16(g, 0xD6u) || ((uint16_t)(value - obj16(g, 0xD6u)) & 0x8000u) != 0u) {
            spawn_on_scroll(g);
            return;
        }
        set_ram16(g, WRAM_CAMERA_Y, obj16(g, 0xD6u));
        set_ram16(g, WRAM_CAMERA_LAST_Y, obj16(g, 0xD6u));
        g->c = value >= obj16(g, 0xD6u);
        set_max_health(g);
        uint16_t own_page = g->dp;
        g->dp = 0x09D8u;
        place_player_at_checkpoint(g);
        g->dp = own_page;
        set_ram8(g, WRAM_WEAPON_SWITCH_OFF, 1u);
        set_ram8(g, WRAM_PAUSE_OFF, 1u);
        set_obj8(g, 0xD2u, 2u);
        set_obj8(g, 0xD3u, 0u);
        set_a8(g, rom8(g, STAGE_LOAD_DATA + ram8(g, WRAM_STAGE)));
        g->x = ram8(g, WRAM_STAGE);
        sound_play_song(g);
        return;
    }
    set_a8(g, 2u);
    g->x = 0u;
    cx4_load_page(g);
    reg_write8(g, 0x7F4Cu, 1u);
    add_obj8(g, 0xD3u, 1);
    clear_tilemap(g);
    g->x = 1u;
    clear_tilemap(g);
    g->y = 0x0020u;
    load_graphics_set(g);
    clear_screen(g);
    task_yield(g);
    set_ram8(g, 0x18400u, 0u);
    set_ram16(g, 0x18406u, ram16(g, WRAM_RANDOM_SEED));
    g->y = 0x002Au;
    load_graphics_set(g);
    task_yield(g);
    if (ram8(g, WRAM_STAGE_STARTED) == 0u) {
        set_ram8(g, WRAM_STAGE_KEPT_FLAGS, 0u);
        set_ram8(g, WRAM_STAGE_FLAGS, 0u);
        clear_spawn_flags(g);
    }
    load_stage_full_health(g);
    set_ram8(g, WRAM_STAGE_STARTED, 1u);
    set_obj16(g, 0xD6u, ram16(g, WRAM_CAMERA_Y));
    set_ram16(g, WRAM_CAMERA_Y, ram16(g, WRAM_CAMERA_Y) - 0x0100u);
    set_ram16(g, WRAM_CAMERA_LAST_Y, obj16(g, 0xD6u) - 0x0120u);
}

ROUTINE(stage_fade_in) {
    if (obj8(g, 0xD3u) != 0u) {
        uint16_t own_page = g->dp;
        update_effects(g);
        update_camera(g);
        update_back_layer(g);
        g->dp = own_page;
        draw_all_sprites(g);
        if (ram8(g, 0x1CF8u) == 0u) {
            set_obj8(g, 0xD2u, 4u);
            set_obj8(g, 0xD3u, 0u);
            add_ram8(g, WRAM_BOSS_MUSIC_ON, 1);
        }
        return;
    }
    add_obj8(g, 0xD3u, 1);
    set_ram8(g, WRAM_WEAPON_BAR_STATE, 4u);
    set_ram16(g, 0x18406u, ram16(g, WRAM_RANDOM_SEED));
    draw_all_sprites(g);
    add_ram8(g, 0x1CF8u, 1);
    set_ram8(g, 0x1D02u, 0x0Au);
    uint8_t index = 0u;
    if ((ram8(g, WRAM_STAGE) | ram8(g, WRAM_SECTION_DATA)) != 0u) {
        if (ram8(g, WRAM_ENDING_STARTED) == 0u) {
            index = (uint8_t)g->y;
        } else {
            set_ram8(g, 0x1CF8u, 0u);
            index = (uint8_t)g->y;
        }
    } else {
        update_camera(g);
        set_ram8(g, WRAM_CAMERA_TARGET_MIN_X + 1u, 1u);
        set_ram8(g, WRAM_CAMERA_Y + 4u, 8u);
        set_ram8(g, WRAM_CAMERA_Y + 2u, 4u);
        index = (uint8_t)g->y;
    }
    set_ram16(g, WRAM_CAMERA_WINDOW_TOP, 0x0060u);
    set_ram16(g, WRAM_CAMERA_WINDOW_BOTTOM, 0x0080u);
    set_ram16(g, WRAM_CAMERA_WINDOW_LEFT, 0x0080u);
    set_ram16(g, WRAM_CAMERA_WINDOW_RIGHT, 0x0080u);
    g->y = index;
    start_fade_in(g);
}

ROUTINE(stage_play) {
    uint8_t index = 0u;
    if ((ram8(g, WRAM_SLOW_TIME) & 0x80u) != 0u) {
        add_ram8(g, WRAM_SLOW_TIME, 1);
        set_ram8(g, WRAM_SLOW_TIME, ram8(g, WRAM_SLOW_TIME) | 0x80u);
        if ((ram8(g, WRAM_SLOW_TIME) & ram8(g, WRAM_SLOW_TIME_MASK)) != 0u) {
            index = (uint8_t)g->y;
            g->y = index;
            return;
        }
    }
    if (ram8(g, WRAM_FREEZE_PLAYER) == 0u) {
        read_player_pad(g);
    }
    if (ram8(g, WRAM_PAUSE_REQUEST) == 0u) {
        random(g);
        update_objects(g);
        spawn_on_scroll(g);
        check_pause(g);
        draw_all_sprites(g);
        set_ram8(g, WRAM_RETURNING_FROM_PAUSE, 0u);
        if (ram8(g, WRAM_PLAYER_HEALTH) == 0u) {
            set_obj8(g, 0xD2u, 6u);
            set_obj8(g, 0xD6u, 0xF0u);
            set_ram16(g, WRAM_PLAYER_PAD_HELD, 0u);
            set_ram16(g, WRAM_PLAYER_PAD_LAST, 0u);
            set_ram16(g, WRAM_PLAYER_PAD_PRESSED, 0u);
            return;
        }
        if (ram8(g, WRAM_STAGE_END) == 0u) {
            index = (uint8_t)g->y;
        } else {
            if ((ram8(g, WRAM_STAGE_END) & 0x80u) != 0u) {
                set_obj8(g, 0xD2u, 0x0Eu);
                set_ram8(g, WRAM_FREEZE_PLAYER, 0u);
                return;
            }
            set_obj8(g, 0xD2u, 8u);
            set_ram8(g, WRAM_FREEZE_PLAYER, 0u);
            set_obj8(g, 0xD6u, 0xE0u);
            set_obj8(g, 0xD7u, 1u);
            index = (uint8_t)g->y;
        }
        g->y = index;
        return;
    }
    if ((ram8(g, WRAM_PAUSE_REQUEST) & 0x80u) == 0u) {
        uint16_t own_page = g->dp;
        g->dp = 0x1ED8u;
        switch (obj8(g, OBJ_STATE)) {
        case 0u: pause_menu_open(g); break;
        case 2u: pause_menu_choose(g); break;
        case 4u: pause_menu_close(g); break;
        default: break;
        }
        g->dp = own_page;
        draw_all_sprites(g);
        return;
    }
    if ((ram8(g, WRAM_PAUSE_REQUEST) & 1u) != 0u) {
        set_obj8(g, 0xD2u, 0x0Au);
        set_obj8(g, 0xD3u, 0u);
        set_ram8(g, WRAM_SKIP_WEAPON_GET, 0x0Au);
        return;
    }
    set_ram8(g, WRAM_RETURNING_FROM_PAUSE, 1u);
    load_draw_lists(g);
    if ((ram8(g, WRAM_PAUSE_REQUEST) & 0x40u) != 0u) {
        reset_shots_after_weapon_change(g);
    }
    draw_all_sprites(g);
    set_ram8(g, WRAM_PAUSE_REQUEST, 0u);
    set_ram8(g, WRAM_NMI_MODE, obj8(g, 0xD6u));
    if (ram8(g, WRAM_STAGE) != 2u) {
        g->x = 1u;
        g->y = 2u;
        fade_in_step(g);
        return;
    }
    uint8_t index_2 = (uint8_t)g->y;
    uint8_t index_3 = 0u;
    uint8_t value = 0u;
    while (obj8(g, 0xB4u) != ram8(g, WRAM_SCENE_VARS + 8u)) {
        uint8_t value_2 = ((obj8(g, 0xB4u) + 2u) + ((obj8(g, 0xB4u) >= ram8(g, WRAM_SCENE_VARS + 8u)) ? 1u : 0u)) & 0x7Fu;
        if (value_2 < ram8(g, WRAM_SCENE_VARS + 8u)) {
            value = value_2;
            index_3 = index_2;
        } else {
            value = ram8(g, WRAM_SCENE_VARS + 8u);
            index_3 = index_2;
        }
        set_obj8(g, 0xB4u, value);
        task_yield(g);
        index_2 = index_3;
    }
    g->y = index_2;
}

ROUTINE(stage_player_died) {
    add_obj8(g, 0xD6u, -1);
    uint8_t index_2 = 0u;
    if (obj8(g, 0xD6u) != 0u) {
        add_ram8(g, WRAM_FRAME_COUNTER, 1);
        update_objects(g);
        spawn_on_scroll(g);
        draw_all_sprites(g);
        if (ram8(g, WRAM_DEATH_DONE) == 0u) {
            index_2 = (uint8_t)g->y;
            g->y = index_2;
            return;
        }
    }
    g->y = 4u;
    sound_fade_out(g);
    set_a8(g, 0xF1u);
    sound_queue(g);
    uint16_t second = g->y;
    set_a8(g, 4u);
    task_stop_mask(g);
    uint8_t index = 0u;
    if ((ram8(g, WRAM_DEATH_DONE) & 0x80u) == 0u) {
        if (ram8(g, WRAM_LIVES) == 0u) {
            index = second;
            set_obj8(g, 0xD1u, 0x0Au);
            set_obj8(g, 0xD2u, 0u);
            set_obj8(g, 0xD3u, 0u);
            index_2 = index;
            g->y = index_2;
            return;
        }
        add_ram8(g, WRAM_LIVES, -1);
        set_obj8(g, 0xD1u, 4u);
        set_obj8(g, 0xD2u, 0u);
        set_obj8(g, 0xD3u, 0u);
        fade_out(g);
        if (ram8(g, WRAM_STAGE) == 0x0Cu && ram8(g, WRAM_CHECKPOINT) != 0u) {
            set_ram8(g, WRAM_CHECKPOINT, 1u);
        }
    } else {
        fade_out(g);
        if (ram8(g, WRAM_STAGE) == 0u) {
            index = (uint8_t)g->y;
            set_obj8(g, 0xD1u, 0x0Au);
            set_obj8(g, 0xD2u, 0u);
            set_obj8(g, 0xD3u, 0u);
            index_2 = index;
            g->y = index_2;
            return;
        }
        set_ram8(g, WRAM_PROGRESS_FLAGS, ram8(g, WRAM_PROGRESS_FLAGS) | 0x40u);
        set_obj8(g, 0xD2u, 0x10u);
        set_obj8(g, 0xD3u, 0u);
    }
    g->x = 0u;
    clear_tilemap(g);
    g->x = 1u;
    clear_tilemap(g);
    reset_display(g);
    clear_objects(g);
    clear_hdma(g);
    clear_screen(g);
}

ROUTINE(stage_clear_wait) {
    add_obj16(g, 0xD6u, -1);
    uint8_t index = 0u;
    uint8_t index_2 = 0u;
    if (obj16(g, 0xD6u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        update_objects(g);
        draw_all_sprites(g);
        if ((ram8(g, WRAM_STAGE_END) & 0x80u) == 0u) {
            index_2 = (uint8_t)g->y;
            g->y = index_2;
            return;
        }
        index = (uint8_t)g->y;
    }
    set_obj8(g, 0xD2u, 0x0Au);
    set_obj8(g, 0xD3u, 0u);
    index_2 = index;
    g->y = index_2;
}

ROUTINE(run_stage_exit) {
    switch (obj8(g, 0xD3u)) {
    case 0u: stage_exit_start(g); break;
    case 2u: stage_exit_choose_scene(g); break;
    case 4u:
    case 0x0Cu:
    case 0x12u:
    case 0x18u:
    case 0x1Eu: stage_exit_scroll_in(g); break;
    case 6u:
    case 0x0Eu:
    case 0x14u:
    case 0x1Au:
    case 0x20u: stage_exit_fade_in(g); break;
    case 8u:
    case 0x10u:
    case 0x16u:
    case 0x1Cu:
    case 0x22u: stage_exit_play_scene(g); break;
    case 0x0Au: stage_exit_text_wait(g); break;
    default: break;
    }
}

static void run_layers(Game *g) {
    update_effects(g);
    update_camera(g);
    update_back_layer(g);
}

ROUTINE(stage_exit_start) {
    set_ram8(g, WRAM_STAGE_STARTED, 0u);
    set_obj8(g, SCENE_PAGE_D3, 2u);
    g->y = 2u;
    sound_fade_out(g);
    set_obj8(g, SCENE_TIMER, 0x3Cu);
    set_a8(g, 0x3Cu);
}

ROUTINE(stage_exit_choose_scene) {
    add_obj8(g, 0xD6u, -1);
    if (obj8(g, 0xD6u) != 0u) {
        return;
    }
    set_obj8(g, 0xD3u, 4u);
    set_obj8(g, 0xD6u, 0x3Cu);
    fade_out(g);
    set_ram8(g, WRAM_NMI_MODE, 0u);
    prepare_scene(g);
    if (ram8(g, WRAM_SKIP_WEAPON_GET) == 0u && ram8(g, WRAM_STAGE) != 0u) {
        run_weapon_get(g);
    }
    prepare_scene(g);
    if (ram8(g, WRAM_FINAL_STAGE) == 5u) {
        set_obj8(g, 0xD1u, 6u);
        set_obj8(g, 0xD2u, 0u);
        set_obj8(g, 0xD3u, 0u);
        set_obj8(g, 0xD4u, 0u);
        set_obj8(g, 0xD5u, 0u);
        set_ram8(g, WRAM_ENDING_STARTED, 1u);
        return;
    }
    set_a8(g, ram8(g, WRAM_FINAL_STAGE));
    count_weapons(g);
    if (obj8(g, OBJ_STATE) == 2u && (ram8(g, WRAM_STORY_SCENES) & 0x40u) == 0u) {
        set_a8(g, 0x1Bu);
        sound_play_song(g);
        load_doppler_lab_scene(g);
        g->y = 0x001Cu;
        load_graphics_set(g);
        task_yield(g);
        set_ram8(g, WRAM_STORY_SCENES, ram8(g, WRAM_STORY_SCENES) | 0x40u);
        set_obj8(g, 0xD3u, 0x0Cu);
        return;
    }
    set_a8(g, obj8(g, OBJ_STATE));
    count_weapons(g);
    if (!g->z || ram8(g, WRAM_FINAL_STAGE) != 0u || (ram8(g, WRAM_STORY_SCENES) & 0x80u) != 0u) {
        run_password_display(g);
        set_obj8(g, 0xD1u, 0u);
        set_obj8(g, 0xD2u, 0u);
        return;
    }
    set_a8(g, 0x21u);
    sound_play_song(g);
    load_hunter_base_scene(g);
    set_ram8(g, WRAM_STORY_SCENES, ram8(g, WRAM_STORY_SCENES) | 0xE0u);
    set_obj8(g, 0xD3u, 0x18u);
}

ROUTINE(show_stage_exit_text) {
    prepare_scene(g);
    set_ram8(g, WRAM_FINAL_STAGE, 0u);
    set_ram8(g, WRAM_ENDING_STARTED, 0u);
    set_obj8(g, 0xD3u, 0x0Au);
    set_obj8(g, 0xD6u, 0xB4u);
    set_a8(g, 3u);
    draw_text(g);
    fade_in(g);
}

ROUTINE(stage_exit_text_wait) {
    add_obj8(g, 0xD6u, -1);
    if (obj8(g, 0xD6u) != 0u) {
        return;
    }
    fade_out(g);
    set_obj8(g, 0x38u, 0u);
    set_obj8(g, 0x39u, 0u);
    set_obj8(g, 0x3Au, 0u);
    set_obj8(g, 0x3Cu, 0u);
    uint8_t index = (uint8_t)g->y;
    for (;;) {
        g->y = index;
        switch (obj8(g, 0x38u)) {
        case 0u: run_attract_mode(g); break;
        case 2u: run_title_menu(g); break;
        case 4u: run_title_screen(g); break;
        default: break;
        }
        uint16_t second = g->y;
        task_yield(g);
        index = second;
    }
}

ROUTINE(stage_exit_scroll_in) {
    add_ram16(g, WRAM_CAMERA_Y, 32);
    if (ram16(g, WRAM_CAMERA_Y) == obj16(g, 0xD6u) || ((uint16_t)(ram16(g, WRAM_CAMERA_Y) - obj16(g, 0xD6u)) & 0x8000u) != 0u) {
        spawn_on_scroll(g);
        return;
    }
    set_ram16(g, WRAM_CAMERA_Y, obj16(g, 0xD6u));
    set_ram16(g, WRAM_CAMERA_LAST_Y, obj16(g, 0xD6u));
    uint16_t own_page = g->dp;
    g->dp = 0x09D8u;
    place_player_at_checkpoint(g);
    g->dp = own_page;
    set_ram16(g, WRAM_CAMERA_WINDOW_TOP, 0u);
    set_ram16(g, WRAM_CAMERA_WINDOW_BOTTOM, 0x00E0u);
    set_ram16(g, WRAM_CAMERA_WINDOW_LEFT, 0u);
    set_ram16(g, WRAM_CAMERA_WINDOW_RIGHT, 0x00E0u);
    add_obj8(g, 0xD3u, 1);
    add_obj8(g, 0xD3u, 1);
    start_fade_in(g);
}

static void lock_controls(Game *g) {
    set_a8(g, 1u);
    set_ram8(g, WRAM_WEAPON_SWITCH_OFF, 1u);
    set_ram8(g, WRAM_PAUSE_OFF, 1u);
}

ROUTINE(stage_exit_fade_in) {
    if ((obj8(g, WRAM_BRIGHTNESS) & 0x0Fu) == 0x0Fu) {
        bump_obj8(g, SCENE_PAGE_D3, 2);
    }
    lock_controls(g);
    update_objects(g);
    draw_all_sprites(g);
}

ROUTINE(stage_exit_play_scene) {
    add_ram8(g, WRAM_FRAME_COUNTER, 1);
    read_player_pad(g);
    set_ram8(g, WRAM_WEAPON_SWITCH_OFF, 1u);
    set_ram8(g, WRAM_PAUSE_OFF, 1u);
    update_objects(g);
    draw_all_sprites(g);
    if ((ram8(g, WRAM_STAGE_END) & 0x80u) == 0u) {
        return;
    }
    g->y = 2u;
    sound_fade_out(g);
    fade_out(g);
    set_ram8(g, WRAM_NMI_MODE, 0u);
    prepare_scene(g);
    run_password_display(g);
    set_obj8(g, 0xD1u, 0u);
    set_obj8(g, 0xD2u, 0u);
}

ROUTINE(stage_exit_load_unused_scene) {
    set_obj8(g, 0xD3u, 0x12u);
    set_a8(g, 0x31u);
    sound_play_song(g);
    set_ram8(g, WRAM_STAGE, 3u);
    set_ram8(g, WRAM_CHECKPOINT, 4u);
    prepare_scene(g);
    g->y = 0x000Au;
    load_graphics_set(g);
    task_yield(g);
    load_scene(g);
}

ROUTINE(run_section_change) {
    switch (obj8(g, 0xD3u)) {
    case 0u: section_change_load(g); break;
    case 2u: section_change_scroll_in(g); break;
    case 4u: section_change_fade_in(g); break;
    default: break;
    }
}

ROUTINE(section_change_load) {
    set_obj8(g, 0xD3u, 2u);
    fade_out(g);
    set_a8(g, 0xF1u);
    sound_queue(g);
    set_a8(g, 0x20u);
    task_stop_mask(g);
    g->x = 0u;
    clear_tilemap(g);
    g->x = 1u;
    clear_tilemap(g);
    set_ram8(g, 0x1BE00u, ram8(g, WRAM_PLAYER_HEALTH));
    set_ram8(g, 0x1BE01u, ram8(g, WRAM_PLAYER_WEAPON));
    set_ram8(g, 0x1BE02u, ram8(g, WRAM_PLAYER_FIRST_SHOT_READY));
    set_ram8(g, 0x1BE03u, ram8(g, WRAM_PLAYER_SECOND_SHOT_READY));
    set_ram8(g, 0x1BE04u, ram8(g, WRAM_PLAYER_SABRE_READY));
    set_ram8(g, 0x1BE05u, ram8(g, WRAM_PLAYER_HYPER_STEP));
    reset_display(g);
    clear_objects(g);
    clear_hdma(g);
    g->y = 0x0020u;
    load_graphics_set(g);
    clear_screen(g);
    task_yield(g);
    set_ram8(g, 0x18400u, 0u);
    set_ram16(g, 0x18406u, ram16(g, WRAM_RANDOM_SEED));
    clear_spawn_flags(g);
    load_stage(g);
    set_ram8(g, WRAM_PLAYER_HEALTH, ram8(g, 0x1BE00u));
    set_ram8(g, WRAM_PLAYER_WEAPON, ram8(g, 0x1BE01u));
    if (ram8(g, WRAM_PLAYER_WEAPON) == 0x12u && ram8(g, 0x1BE05u) != 0u) {
        set_ram8(g, WRAM_PLAYER_FIRST_SHOT_READY, ram8(g, 0x1BE02u));
        set_ram8(g, WRAM_PLAYER_SECOND_SHOT_READY, ram8(g, 0x1BE03u));
        set_ram8(g, WRAM_PLAYER_SABRE_READY, ram8(g, 0x1BE04u));
        set_ram8(g, WRAM_PLAYER_HYPER_STEP, 6u);
    }
    if (ram8(g, WRAM_PLAYER_WEAPON) != 0u) {
        g->x = 0x0030u;
        g->y = (uint8_t)(ram8(g, WRAM_PLAYER_WEAPON) + 0x40u);
        load_palette_set_at(g);
        set_ram8(g, WRAM_WEAPON_BAR_STATE, 0u);
        queue_weapon_tiles(g);
    }
    draw_all_sprites(g);
    set_obj16(g, 0xD6u, ram16(g, WRAM_CAMERA_Y));
    set_ram16(g, WRAM_CAMERA_Y, ram16(g, WRAM_CAMERA_Y) - 0x0100u);
    set_ram16(g, WRAM_CAMERA_LAST_Y, obj16(g, 0xD6u) - 0x0120u);
    if (ram8(g, WRAM_RESTART_SONG) != 9u) {
        return;
    }
    set_ram8(g, WRAM_RESTART_SONG, 0u);
    set_a8(g, rom8(g, STAGE_LOAD_DATA + ram8(g, WRAM_STAGE)));
    g->x = ram8(g, WRAM_STAGE);
    sound_play_song(g);
}

ROUTINE(section_change_scroll_in) {
    uint16_t second_2 = g->y;
    add_ram16(g, WRAM_CAMERA_Y, 32);
    if (ram16(g, WRAM_CAMERA_Y) == obj16(g, 0xD6u) || ((uint16_t)(ram16(g, WRAM_CAMERA_Y) - obj16(g, 0xD6u)) & 0x8000u) != 0u) {
        spawn_on_scroll(g);
        return;
    }
    set_ram16(g, WRAM_CAMERA_Y, obj16(g, 0xD6u));
    set_ram16(g, WRAM_CAMERA_LAST_Y, obj16(g, 0xD6u));
    set_ram16(g, 0x18406u, ram16(g, WRAM_RANDOM_SEED));
    set_ram16(g, WRAM_CAMERA_WINDOW_TOP, 0x0060u);
    set_ram16(g, WRAM_CAMERA_WINDOW_BOTTOM, 0x0080u);
    set_ram16(g, WRAM_CAMERA_WINDOW_LEFT, 0x0080u);
    set_ram16(g, WRAM_CAMERA_WINDOW_RIGHT, 0x0080u);
    uint16_t own_page = g->dp;
    g->dp = 0x09D8u;
    place_player_at_checkpoint(g);
    g->dp = own_page;
    set_obj8(g, 0xD3u, 4u);
    set_ram8(g, WRAM_WEAPON_SWITCH_OFF, 4u);
    set_ram8(g, WRAM_PAUSE_OFF, 4u);
    uint8_t index = 0u;
    if (ram8(g, WRAM_STAGE) >= 0x0Au) {
        index = second_2;
    } else {
        g->y = (uint8_t)((ram8(g, WRAM_STAGE) << 1) + 4u);
        load_graphics_set(g);
        uint16_t second = g->y;
        task_yield(g);
        index = second;
    }
    g->y = index;
    start_fade_in(g);
}

ROUTINE(section_change_fade_in) {
    with_page_kept(g, run_layers);
    draw_all_sprites(g);
    set_a8(g, (uint8_t)(obj8(g, WRAM_BRIGHTNESS) & 0x0Fu));
    if ((uint8_t)g->a == 0x0Fu) {
        set_obj8(g, PLAY_SUB_STEP, 4u);
        set_obj8(g, SCENE_PAGE_D3, 0u);
        bump8(g, WRAM_BOSS_MUSIC_ON, 1);
        g->x = 0x40u;
        task_stop(g);
    }
}

ROUTINE(run_zero_lost_scene) {
    g->x = obj8(g, 0xD3u);
    switch (obj8(g, 0xD3u)) {
    case 0u: zero_lost_scene_start(g); break;
    case 2u: zero_lost_scene_load(g); break;
    case 4u: zero_lost_scene_scroll_in(g); break;
    case 6u: zero_lost_scene_fade_in(g); break;
    case 8u: zero_lost_scene_play(g); break;
    default: break;
    }
}

ROUTINE(zero_lost_scene_start) {
    set_obj8(g, 0xD3u, 2u);
    set_ram8(g, WRAM_SAVED_STAGE, ram8(g, WRAM_STAGE));
    set_ram8(g, WRAM_SAVED_CHECKPOINT, ram8(g, WRAM_CHECKPOINT));
    g->y = 2u;
    sound_fade_out(g);
    set_obj8(g, 0xD6u, 0x3Cu);
}

ROUTINE(zero_lost_scene_load) {
    add_obj8(g, 0xD6u, -1);
    uint8_t index = 0u;
    if (obj8(g, 0xD6u) != 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, 0xD3u, 4u);
        set_obj8(g, 0xD6u, 0x3Cu);
        set_ram8(g, WRAM_NMI_MODE, 0u);
        set_a8(g, 0x2Cu);
        sound_play_song(g);
        load_hunter_base_scene(g);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(zero_lost_scene_scroll_in) {
    add_ram16(g, WRAM_CAMERA_Y, 32);
    if (ram16(g, WRAM_CAMERA_Y) == obj16(g, 0xD6u) || ((uint16_t)(ram16(g, WRAM_CAMERA_Y) - obj16(g, 0xD6u)) & 0x8000u) != 0u) {
        spawn_on_scroll(g);
        return;
    }
    set_ram16(g, WRAM_CAMERA_Y, obj16(g, 0xD6u));
    set_ram16(g, WRAM_CAMERA_LAST_Y, obj16(g, 0xD6u));
    uint16_t own_page = g->dp;
    g->dp = 0x09D8u;
    place_player_at_checkpoint(g);
    g->dp = own_page;
    set_ram16(g, WRAM_CAMERA_WINDOW_TOP, 0u);
    set_ram16(g, WRAM_CAMERA_WINDOW_BOTTOM, 0x00E0u);
    set_ram16(g, WRAM_CAMERA_WINDOW_LEFT, 0u);
    set_ram16(g, WRAM_CAMERA_WINDOW_RIGHT, 0x00E0u);
    add_obj8(g, 0xD3u, 1);
    add_obj8(g, 0xD3u, 1);
    start_fade_in(g);
}

ROUTINE(zero_lost_scene_fade_in) {
    if ((obj8(g, 0xB4u) & 0x0Fu) == 0x0Fu) {
        add_obj8(g, 0xD3u, 1);
        add_obj8(g, 0xD3u, 1);
    }
    set_ram8(g, WRAM_WEAPON_SWITCH_OFF, 1u);
    set_ram8(g, WRAM_PAUSE_OFF, 1u);
    update_objects(g);
    draw_all_sprites(g);
}

ROUTINE(zero_lost_scene_play) {
    add_ram8(g, WRAM_FRAME_COUNTER, 1);
    read_player_pad(g);
    set_ram8(g, WRAM_WEAPON_SWITCH_OFF, 1u);
    set_ram8(g, WRAM_PAUSE_OFF, 1u);
    update_objects(g);
    draw_all_sprites(g);
    if ((ram8(g, WRAM_STAGE_END) & 0x80u) == 0u) {
        return;
    }
    g->y = 2u;
    sound_fade_out(g);
    fade_out(g);
    set_ram8(g, WRAM_NMI_MODE, 0u);
    set_ram8(g, WRAM_STAGE, ram8(g, WRAM_SAVED_STAGE));
    set_ram8(g, WRAM_CHECKPOINT, ram8(g, WRAM_SAVED_CHECKPOINT));
    set_ram8(g, WRAM_BG_MODE, 9u);
    set_ram8(g, 0xFFC6u, 1u);
    g->x = 0u;
    clear_tilemap(g);
    g->x = 1u;
    clear_tilemap(g);
    reset_display(g);
    clear_objects(g);
    clear_hdma(g);
    clear_screen(g);
    g->y = 0x0012u;
    load_palette_set(g);
    task_yield(g);
    g->x = 1u;
    clear_tilemap(g);
    g->y = 0x0020u;
    load_graphics_set(g);
    task_yield(g);
    uint8_t value = 0u;
    if (ram8(g, WRAM_STAGE) != 0x0Eu) {
        value = ram8(g, WRAM_STAGE);
    } else {
        value = 0x0Bu;
    }
    g->y = (uint8_t)((value << 1) + 4u);
    load_graphics_set(g);
    set_obj8(g, 0xD1u, 4u);
    set_obj8(g, 0xD2u, 0u);
    set_obj8(g, 0xD3u, 0u);
}

ROUTINE(run_ending_step) {
    g->y = (uint8_t)g->y;
    switch (obj8(g, 0xD2u)) {
    case 0u: ending_burning_lab(g); break;
    case 2u: ending_cast(g); break;
    default: break;
    }
}

ROUTINE(play_nothing) {
    (void)g;
}

ROUTINE(run_game_over_step) {
    fade_out(g);
    set_ram8(g, WRAM_NMI_MODE, 0u);
    set_ram8(g, WRAM_STAGE_STARTED, 0u);
    set_ram8(g, WRAM_REMATCHES_WON, 0u);
    set_ram8(g, WRAM_MAIN_LAYERS, 0x17u);
    reset_display(g);
    clear_hdma(g);
    g->x = 0x0010u;
    g->y = 0u;
    load_palette_set_at(g);
    g->y = 0x0012u;
    load_palette_set(g);
    task_yield(g);
    g->x = 0u;
    clear_tilemap(g);
    g->x = 1u;
    clear_tilemap(g);
    reset_display(g);
    clear_objects(g);
    clear_hdma(g);
    clear_screen(g);
    run_password_display(g);
    set_ram8(g, WRAM_LIVES, 2u);
    set_obj8(g, 0xD1u, 0u);
    set_obj8(g, 0xD2u, 0u);
    set_obj8(g, 0xD3u, 0u);
}

ROUTINE(load_stage_full_health) {
    set_ram8(g, WRAM_PLAYER_HEALTH, 0xA0u);
    load_stage(g);
}

static void read_first_section(Game *g) {
    find_checkpoint(g);
    set_ram8(g, WRAM_SECTION_DATA, rom8(g, LOAD_STAGE_SECTION_DATA + g->x));
    set_ram8(g, WRAM_SECTION_DATA + 1u, rom8(g, LOAD_STAGE_SECTION_DATA_2 + g->x));
    set_ram8(g, WRAM_SECTION_DATA + 2u, rom8(g, LOAD_STAGE_SECTION_DATA_3 + g->x));
    set_ram8(g, WRAM_SECTION_DATA + 3u, rom8(g, LOAD_STAGE_SECTION_DATA_4 + g->x));
}

static void load_graphics_and_wait(Game *g, uint8_t set) {
    load_graphics(g, set);
    yield_task(g);
}

static void load_palettes_at(Game *g, uint8_t colour, uint8_t set) {
    g->x = colour;
    g->y = set;
    load_palette_set_at(g);
}

static void load_stage_graphics(Game *g) {
    if ((ram8(g, WRAM_STAGE_FLAGS) & 2u) == 0u) {
        uint8_t stage = ram8(g, WRAM_STAGE);
        if (stage != 0u && rom8(g, LOAD_STAGE_DATA + stage) != 0u && (ram8(g, WRAM_ARMOUR) & 1u) != 0u && ram8(g, WRAM_SECTION_DATA) == 0u) {
            load_graphics_and_wait(g, 0x98u);
            load_graphics_and_wait(g, 0xCEu);
            return;
        }
        g->y = stage;
    }
    uint8_t set = rom8(g, LOAD_STAGE_DATA_2 + (uint8_t)g->y);
    if (set != 0u) {
        load_graphics_and_wait(g, set);
    }
}

static void draw_first_screens(Game *g) {
    load_stage_maps(g);
    g->x = 0u;
    clear_tilemap(g);
    yield_task(g);
    start_camera(g);
    draw_front_screen(g);
    draw_back_screen(g);
    yield_task(g);
}

static void load_first_section(Game *g) {
    start_load_section_sprites(g);
    do {
        yield_task(g);
    } while (ram8(g, TASK_SLOT_1) != 0u);
    start_load_section_tiles(g);
    do {
        yield_task(g);
    } while (ram8(g, TASK_SLOT_2) != 0u);
    load_section_palettes(g);
}

ROUTINE(load_stage) {
    set_ram8(g, WRAM_BG_MODE, 9u);
    reg_write8(g, BG1SC, 0x51u);
    reg_write8(g, BG2SC, 0x59u);
    set_ram8(g, WRAM_NMI_MODE, 0u);
    read_first_section(g);
    set_ram8(g, WRAM_DEATH_DONE, 0u);
    set_ram8(g, WRAM_WEAPON_BAR_STATE, 4u);
    set_ram8(g, WRAM_HEALTH_BAR_STATE, 0u);
    set_ram8(g, WRAM_BOSS_OBJECT, 0u);
    set_ram8(g, WRAM_BOSS_OBJECT + 1u, 0u);
    clear_tile_tables(g);
    load_graphics_and_wait(g, 0x20u);
    build_picture_tilemap(g);
    yield_task(g);
    load_stage_graphics(g);
    set_ram8(g, WRAM_MAIN_LAYERS, ram8(g, WRAM_MAIN_LAYERS) & 0xFBu);
    uint8_t stage = ram8(g, WRAM_STAGE);
    load_palettes(g, (uint8_t)((stage == 0x0Eu ? 0x0Bu : stage) * 2u + 0x60u));
    draw_first_screens(g);
    if (ram8(g, WRAM_STAGE) == 0u) {
        load_graphics_and_wait(g, 4u);
        if (ram8(g, WRAM_CHECKPOINT) == 3u) {
            load_graphics_and_wait(g, 0x62u);
        }
    }
    load_palettes_at(g, 0x10u, 0u);
    load_palettes_at(g, 0x30u, 0x40u);
    load_graphics(g, 0u);
    load_palettes_at(g, 0x20u, 0x1Cu);
    load_palettes(g, 0xA0u);
    yield_task(g);
    load_first_section(g);
    add_ram8(g, CAMERA_ACTIVE, 1);
    add_ram8(g, BACK_LAYER_ACTIVE, 1);
    build_spawn_columns(g);
    g->x = 0u;
    clear_tilemap(g);
    yield_task(g);
}
