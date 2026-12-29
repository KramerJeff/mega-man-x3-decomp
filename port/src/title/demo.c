#include "title/common.h"

ROUTINE(run_demo) {
    if (obj8(g, 0x3Au) != 0u) {
        switch (obj8(g, 0x3Bu)) {
        case 0u: demo_load_stage(g); break;
        case 2u: demo_fade_in(g); break;
        case 4u: demo_run(g); break;
        case 6u: demo_end(g); break;
        default: break;
        }
        return;
    }
    set_obj8(g, 0x3Au, 2u);
    set_ram8(g, WRAM_ARMOUR, 0u);
    set_ram8(g, WRAM_RIDE_ARMOURS_AND_CHIPS, 0u);
    set_ram8(g, WRAM_MAX_HEALTH, 0x10u);
    set_ram8(g, 0x18400u, 0u);
    set_ram8(g, WRAM_CHECKPOINT, ram8(g, 0x1840Cu));
    g->x = 0u;
    clear_tilemap(g);
    g->x = 1u;
    clear_tilemap(g);
    set_display_defaults(g);
    reset_display(g);
    clear_objects(g);
    clear_hdma(g);
    clear_screen(g);
}

ROUTINE(demo_load_stage) {
    if (obj8(g, 0x3Cu) != 0u) {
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
        set_obj8(g, 0x3Bu, 2u);
        set_obj8(g, 0x3Cu, 0u);
        return;
    }
    set_a8(g, 2u);
    g->x = 0u;
    cx4_load_page(g);
    reg_write8(g, 0x7F4Cu, 1u);
    add_obj8(g, 0x3Cu, 1);
    clear_tilemap(g);
    g->x = 1u;
    clear_tilemap(g);
    g->y = 0x0020u;
    load_graphics_set(g);
    clear_screen(g);
    task_yield(g);
    set_ram8(g, 0x18400u, 0u);
    set_ram16(g, WRAM_RANDOM_SEED, ram16(g, 0x18406u));
    g->y = 0x002Au;
    load_graphics_set(g);
    task_yield(g);
    if (ram8(g, WRAM_STAGE_STARTED) == 0u) {
        clear_spawn_flags(g);
    }
    load_stage_full_health(g);
    set_obj16(g, 0xD6u, ram16(g, WRAM_CAMERA_Y));
    set_ram16(g, WRAM_CAMERA_Y, ram16(g, WRAM_CAMERA_Y) - 0x0100u);
    set_ram16(g, WRAM_CAMERA_LAST_Y, obj16(g, 0xD6u) - 0x0120u);
}

ROUTINE(demo_fade_in) {
    if (obj8(g, 0x3Cu) != 0u) {
        uint16_t own_page = g->dp;
        update_effects(g);
        update_camera(g);
        update_back_layer(g);
        g->dp = own_page;
        draw_all_sprites(g);
        if (ram8(g, 0x1CF8u) == 0u) {
            set_obj8(g, 0x3Bu, 4u);
            set_obj8(g, 0x3Cu, 0u);
            add_ram8(g, WRAM_BOSS_MUSIC_ON, 1);
        }
        return;
    }
    add_obj8(g, 0x3Cu, 1);
    set_ram8(g, WRAM_WEAPON_BAR_STATE, 4u);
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
        set_ram8(g, WRAM_CAMERA_TARGET_MIN_X + 1u, 5u);
        set_ram8(g, WRAM_CAMERA_Y + 4u, 4u);
        set_ram8(g, WRAM_CAMERA_Y + 2u, 4u);
        index = (uint8_t)g->y;
    }
    set_ram16(g, WRAM_CAMERA_WINDOW_TOP, 0x0060u);
    set_ram16(g, WRAM_CAMERA_WINDOW_BOTTOM, 0x0080u);
    set_ram16(g, WRAM_CAMERA_WINDOW_LEFT, 0x0080u);
    set_ram16(g, WRAM_CAMERA_WINDOW_RIGHT, 0x0080u);
    set_ram8(g, WRAM_PROGRESS_FLAGS, ram8(g, WRAM_PROGRESS_FLAGS) | 1u);
    g->y = index;
    start_fade_in(g);
}

ROUTINE(demo_run) {
    set_ram8(g, 0x1E18u, 1u);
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
        run_demo_input(g);
    }
    if (ram8(g, WRAM_PAUSE_REQUEST) != 0u) {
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
        set_ram8(g, WRAM_RETURNING_FROM_PAUSE, 1u);
        load_draw_lists(g);
        if ((ram8(g, WRAM_PAUSE_REQUEST) & 0x40u) != 0u) {
            reset_shots_after_weapon_change(g);
        }
        draw_all_sprites(g);
        set_ram8(g, WRAM_PAUSE_REQUEST, 0u);
        set_ram8(g, WRAM_NMI_MODE, obj8(g, 0xD6u));
        g->x = 1u;
        g->y = 2u;
        fade_in_step(g);
        return;
    }
    random(g);
    update_objects(g);
    spawn_on_scroll(g);
    check_pause(g);
    draw_all_sprites(g);
    if (ram8(g, 0x18400u) != 4u) {
        if ((ram8(g, WRAM_STAGE_END) & 0x80u) != 0u) {
            set_ram8(g, WRAM_PROGRESS_FLAGS, ram8(g, WRAM_PROGRESS_FLAGS) & 0xFEu);
            set_obj8(g, 0x39u, 0u);
            set_obj8(g, 0x3Au, 0u);
            set_obj8(g, 0x3Bu, 0u);
            set_obj8(g, 0x3Cu, 0u);
            g->x = 0x0030u;
            task_stop(g);
            g->x = 0x0040u;
            task_stop(g);
            fade_out(g);
            return;
        }
        set_ram8(g, WRAM_RETURNING_FROM_PAUSE, 0u);
        if (ram8(g, WRAM_PLAYER_HEALTH) != 0u) {
            index = (uint8_t)g->y;
            g->y = index;
            return;
        }
    }
    set_obj8(g, 0x3Bu, 6u);
    set_ram8(g, WRAM_PLAYER_PAD_HELD, 0u);
    set_ram8(g, WRAM_PLAYER_PAD_LAST, 0u);
    set_ram8(g, WRAM_PLAYER_PAD_PRESSED, 0u);
    index = (uint8_t)g->y;
    g->y = index;
}

ROUTINE(demo_draw_unless_frozen) {
    if (ram8(g, 0x1E18u) == 0u) {
        draw_all_sprites(g);
    }
    if (ram8(g, 0x18400u) != 4u) {
        if ((ram8(g, WRAM_STAGE_END) & 0x80u) != 0u) {
            set_ram8(g, WRAM_PROGRESS_FLAGS, ram8(g, WRAM_PROGRESS_FLAGS) & 0xFEu);
            set_obj8(g, 0x39u, 0u);
            set_obj8(g, 0x3Au, 0u);
            set_obj8(g, 0x3Bu, 0u);
            set_obj8(g, 0x3Cu, 0u);
            g->x = 0x0030u;
            task_stop(g);
            g->x = 0x0040u;
            task_stop(g);
            fade_out(g);
            return;
        }
        set_ram8(g, WRAM_RETURNING_FROM_PAUSE, 0u);
        if (ram8(g, WRAM_PLAYER_HEALTH) != 0u) {
            return;
        }
    }
    set_obj8(g, 0x3Bu, 6u);
    set_ram8(g, WRAM_PLAYER_PAD_HELD, 0u);
    set_ram8(g, WRAM_PLAYER_PAD_LAST, 0u);
    set_ram8(g, WRAM_PLAYER_PAD_PRESSED, 0u);
}

ROUTINE(demo_reset_bar_and_run) {
    set_obj16(g, 0xE4u, 0u);
    set_obj16(g, 0xE7u, 0u);
    set_obj16(g, 0xE9u, 0u);
    set_obj16(g, 0xEBu, 0u);
    if ((ram8(g, WRAM_SLOW_TIME) & 0x80u) != 0u) {
        add_ram8(g, WRAM_SLOW_TIME, 1);
        set_ram8(g, WRAM_SLOW_TIME, ram8(g, WRAM_SLOW_TIME) | 0x80u);
        if ((ram8(g, WRAM_SLOW_TIME) & ram8(g, WRAM_SLOW_TIME_MASK)) != 0u) {
            return;
        }
    }
    if (ram8(g, WRAM_FREEZE_PLAYER) == 0u) {
        run_demo_input(g);
    }
    if (ram8(g, WRAM_PAUSE_REQUEST) != 0u) {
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
        set_ram8(g, WRAM_RETURNING_FROM_PAUSE, 1u);
        load_draw_lists(g);
        if ((ram8(g, WRAM_PAUSE_REQUEST) & 0x40u) != 0u) {
            reset_shots_after_weapon_change(g);
        }
        draw_all_sprites(g);
        set_ram8(g, WRAM_PAUSE_REQUEST, 0u);
        set_ram8(g, WRAM_NMI_MODE, obj8(g, 0xD6u));
        g->x = 1u;
        g->y = 2u;
        fade_in_step(g);
        return;
    }
    random(g);
    update_objects(g);
    spawn_on_scroll(g);
    check_pause(g);
    draw_all_sprites(g);
    if (ram8(g, 0x18400u) != 4u) {
        if ((ram8(g, WRAM_STAGE_END) & 0x80u) != 0u) {
            set_ram8(g, WRAM_PROGRESS_FLAGS, ram8(g, WRAM_PROGRESS_FLAGS) & 0xFEu);
            set_obj8(g, 0x39u, 0u);
            set_obj8(g, 0x3Au, 0u);
            set_obj8(g, 0x3Bu, 0u);
            set_obj8(g, 0x3Cu, 0u);
            g->x = 0x0030u;
            task_stop(g);
            g->x = 0x0040u;
            task_stop(g);
            fade_out(g);
            return;
        }
        set_ram8(g, WRAM_RETURNING_FROM_PAUSE, 0u);
        if (ram8(g, WRAM_PLAYER_HEALTH) != 0u) {
            return;
        }
    }
    set_obj8(g, 0x3Bu, 6u);
    set_ram8(g, WRAM_PLAYER_PAD_HELD, 0u);
    set_ram8(g, WRAM_PLAYER_PAD_LAST, 0u);
    set_ram8(g, WRAM_PLAYER_PAD_PRESSED, 0u);
}

ROUTINE(demo_nothing) {
    (void)g;
}

ROUTINE(demo_end) {
    add_ram8(g, WRAM_FRAME_COUNTER, 1);
    update_objects(g);
    spawn_on_scroll(g);
    draw_all_sprites(g);
    if (ram8(g, 0x18400u) != 4u && ram8(g, WRAM_DEATH_DONE) == 0u) {
        return;
    }
    set_ram8(g, WRAM_PROGRESS_FLAGS, ram8(g, WRAM_PROGRESS_FLAGS) & 0xFEu);
    set_obj8(g, 0x39u, 0u);
    set_obj8(g, 0x3Au, 0u);
    set_obj8(g, 0x3Bu, 0u);
    set_obj8(g, 0x3Cu, 0u);
    g->x = 0x0030u;
    task_stop(g);
    g->x = 0x0040u;
    task_stop(g);
    fade_out(g);
}
