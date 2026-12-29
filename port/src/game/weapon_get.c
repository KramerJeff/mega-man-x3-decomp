#include "game/common.h"

#define MODE 0x01u
#define STEP 0x02u
#define TIMER 0x35u

static void set_mode(Game *g, uint8_t mode) {
    set_a8(g, mode);
    set_obj8(g, MODE, mode);
}

static void set_step_of_part(Game *g, uint8_t step) {
    set_a8(g, step);
    set_obj8(g, STEP, step);
}

static void set_fixed_colour(Game *g, uint8_t level) {
    set_ram8(g, WRAM_FIXED_RED, level);
    set_ram8(g, WRAM_FIXED_GREEN, level);
    set_ram8(g, WRAM_FIXED_BLUE, level);
}

ROUTINE(run_weapon_get) {
    for (;;) {
        add_ram8(g, WRAM_FRAME_COUNTER, 1);
        g->dp = 0x0D18u;
        if (obj8(g, OBJ_STATE) != 0u && obj8(g, OBJ_STATE) != 0x0Eu && (ram8(g, WRAM_PAD1_HELD + 1u) & 0xD0u) != 0u) {
            set_obj8(g, OBJ_STATE, 0x10u);
        }
        switch (obj8(g, OBJ_STATE)) {
        case 0u: weapon_get_load(g); break;
        case 2u: weapon_get_brighten(g); break;
        case 4u: weapon_get_skip_wipe(g); break;
        case 6u: weapon_get_fade_flash(g); break;
        case 8u: weapon_get_next(g); break;
        case 0x0Au: weapon_get_pause(g); break;
        case 0x0Cu: weapon_get_demo(g); break;
        case 0x0Eu: weapon_get_scroll_out(g); break;
        case 0x10u: weapon_get_leave(g); break;
        default: break;
        }
        if (obj8(g, 0x34u) != 0u) {
            break;
        }
        update_shots(g);
        update_effects(g);
        update_special_objects(g);
        update_shot_effects(g);
        set_ram8(g, WRAM_SHOT_FIRED, 0u);
        g->dp = 0u;
        draw_all_sprites(g);
        weapon_get_yield(g);
    }
    g->dp = 0u;
}

ROUTINE(weapon_get_load) {
    set_ram8(g, WRAM_BG_MODE, 9u);
    g->dp = 0u;
    clear_objects(g);
    set_ram8(g, WRAM_HEALTH_BAR_STATE, 4u);
    set_ram8(g, WRAM_WEAPON_BAR_STATE, 4u);
    clear_hdma(g);
    clear_screen(g);
    g->y = 0x0020u;
    load_graphics_set(g);
    task_yield(g);
    g->y = 0x0034u;
    load_graphics_set(g);
    task_yield(g);
    reg_write8(g, BG1SC, 0x52u);
    g->y = 0x0030u;
    load_graphics_set(g);
    task_yield(g);
    g->y = 0x0058u;
    load_graphics_set(g);
    task_yield(g);
    g->y = 0x000Eu;
    load_palette_set(g);
    g->x = 0x0010u;
    g->y = 0x00AAu;
    load_palette_set_at(g);
    g->x = 0x0020u;
    g->y = 0x001Cu;
    load_palette_set_at(g);
    uint8_t own_bank = g->db;
    copy_bytes(g, 0x000000u + 0x0320u, 0x0C0000u + (uint16_t)(((rom8(g, WEAPON_GET_LOAD_DATA + ram8(g, WRAM_STAGE)) + 2u) << 4) + (uint16_t)WEAPON_GET_LOAD_DATA_2), 0x0020u);
    g->db = 0u;
    g->db = own_bank;
    set_ram8(g, 0x0D4Fu, ram8(g, WRAM_STAGE));
    set_ram8(g, WRAM_STAGE, 0x10u);
    set_ram8(g, WRAM_SECTION_DATA, 0u);
    start_load_section_sprites(g);
    do {
        task_yield(g);
    } while (ram8(g, WRAM_GAME_SUB_STEP + 6u) != 0u);
    set_a8(g, 2u);
    g->x = 0u;
    cx4_load_page(g);
    reg_write8(g, 0x7F4Cu, 1u);
    set_a8(g, 0x28u);
    sound_play_song_long(g);
    g->dp = 0x0D18u;
    add_obj8(g, OBJ_ACTIVE, 1);
    set_obj16(g, OBJ_X, 0x0080u);
    set_obj16(g, OBJ_Y, 0x0080u);
    set_ram16(g, WRAM_BG1_Y, 0x0100u);
    set_ram16(g, WRAM_BG2_X, 0x0100u);
    set_obj8(g, OBJ_ATTR, ram8(g, 0x183A1u));
    set_obj8(g, OBJ_TILE_BASE, ram8(g, 0x182A1u));
    set_obj8(g, OBJ_LAYER, 6u);
    set_obj8(g, OBJ_SPRITE_SET, 0x9Du);
    set_obj8(g, 0x35u, 1u);
    set_obj8(g, 0x36u, 0u);
    do {
        add_obj8(g, 0x36u, 1);
        set_obj8(g, 0x35u, obj8(g, 0x35u) << 1);
    } while (obj8(g, 0x35u) < 0x10u);
    set_obj8(g, 0x36u, 0u);
    set_obj8(g, OBJ_Y_ACCEL, 0x10u);
    set_obj8(g, OBJ_Y_SPEED, 0u);
    set_obj8(g, OBJ_Y_SPEED + 1u, 8u);
    set_ram8(g, WRAM_MAIN_LAYERS, 0x14u);
    set_ram8(g, WRAM_SUB_LAYERS, 0u);
    set_obj8(g, 0x3Bu, 0u);
    set_obj8(g, 0x3Cu, 0u);
    set_obj8(g, OBJ_STATE, 2u);
}

ROUTINE(weapon_get_brighten) {
    if (obj8(g, 0x36u) >= 0x10u) {
        uint16_t value_3 = rom16(g, WEAPON_GET_BRIGHTEN_DATA + (uint8_t)((obj8(g, 0x37u) - 1u) << 1)) + 0x000Cu;
        set_ram16(g, 0u, rom8(g, WEAPON_GET_BRIGHTEN_PALETTE + value_3) & 0x1Fu);
        uint16_t value_2 = rom16(g, WEAPON_GET_BRIGHTEN_PALETTE + value_3) >> 5;
        uint8_t value = value_2 & 0x1Fu;
        set_ram16(g, 2u, value);
        set_ram16(g, 4u, (rom16(g, WEAPON_GET_BRIGHTEN_PALETTE + value_3) >> 10) & 0x1Fu);
        set_ram8(g, WRAM_FIXED_RED, ram8(g, 0u));
        set_ram8(g, WRAM_FIXED_GREEN, ram8(g, 2u));
        set_ram8(g, WRAM_FIXED_BLUE, ram8(g, 4u));
        set_ram8(g, WRAM_WINDOW_BG12, 0u);
        set_ram8(g, WRAM_WINDOW_BG34, 0u);
        set_ram8(g, WRAM_WINDOW_OBJ, 0x30u);
        set_ram8(g, WRAM_COLOUR_SELECT, 0x10u);
        set_ram8(g, WRAM_COLOUR_MATH, 0x30u);
        reg_write8(g, WH0, 0u);
        reg_write8(g, WH1, 0xFFu);
        set_obj8(g, 0x36u, 0u);
        set_obj8(g, OBJ_STATE, 4u);
    } else {
        set_ram8(g, WRAM_BRIGHTNESS, obj8(g, 0x36u));
        add_obj8(g, 0x36u, 1);
    }
}

ROUTINE(weapon_get_skip_wipe) {
    set_obj8(g, 0x36u, 0x1Fu);
    set_obj8(g, OBJ_STATE, 6u);
}

ROUTINE(weapon_get_wipe) {
    reg_write8(g, WH1, 0xFFu - obj8(g, 0x36u));
    reg_write8(g, WH0, obj8(g, 0x36u));
    add_obj8(g, 0x36u, 2);
    if ((obj8(g, 0x36u) & 1u) == 0u) {
        add_obj16(g, OBJ_Y, -1);
    }
    if (obj8(g, 0x36u) >= 0x81u) {
        uint16_t index = rom16(g, WEAPON_GET_BRIGHTEN_DATA + (uint8_t)((obj8(g, 0x37u) - 1u) << 1));
        uint16_t index_2 = 0u;
        do {
            set_ram16(g, 0x0480u + index_2, rom16(g, WEAPON_GET_BRIGHTEN_PALETTE + index));
            index = index + 2u;
            index_2 = index_2 + 2u;
        } while (index_2 < 0x0020u);
        uint16_t index_3 = rom16(g, WEAPON_GET_WIPE_DATA + (uint16_t)((obj8(g, 0x37u) - 1u) << 1));
        uint16_t index_4 = 0u;
        do {
            set_ram16(g, 0x04A0u + index_4, rom16(g, WEAPON_GET_BRIGHTEN_PALETTE + index_3));
            index_3 = index_3 + 2u;
            index_4 = index_4 + 2u;
        } while (index_4 < 0x0020u);
        add_ram8(g, WRAM_PALETTE_DIRTY, 1);
        set_ram8(g, WRAM_FIXED_RED, 0x1Fu);
        set_ram8(g, WRAM_FIXED_GREEN, 0x1Fu);
        set_ram8(g, WRAM_FIXED_BLUE, 0x1Fu);
        set_ram8(g, WRAM_WINDOW_OBJ, 0u);
        reg_write8(g, WOBJSEL, 0u);
        reg_write8(g, WH0, 0u);
        reg_write8(g, WH1, 0xFFu);
        set_ram8(g, WRAM_COLOUR_SELECT, 0u);
        set_ram8(g, WRAM_COLOUR_MATH, 0x3Fu);
        set_obj8(g, 0x3Bu, 1u);
        set_obj8(g, 0x36u, 0x1Fu);
        set_obj8(g, OBJ_STATE, 6u);
    }
}

ROUTINE(weapon_get_fade_flash) {
    if ((obj8(g, 0x36u) & 0x80u) != 0u) {
        set_obj8(g, 0x35u, 0x1Eu);
        set_obj8(g, OBJ_STATE, 8u);
    } else {
        set_ram8(g, WRAM_FIXED_RED, obj8(g, 0x36u));
        set_ram8(g, WRAM_FIXED_GREEN, obj8(g, 0x36u));
        set_ram8(g, WRAM_FIXED_BLUE, obj8(g, 0x36u));
        add_obj8(g, 0x36u, -1);
    }
}

ROUTINE(weapon_get_next) {
    set_mode(g, 0x0Au);
    set_obj8(g, STEP, 0u);
}

ROUTINE(weapon_get_pause) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: weapon_get_pause_start(g); break;
    case 2u: weapon_get_pause_set_time(g); break;
    case 4u: weapon_get_pause_wait(g); break;
    default: break;
    }
}

ROUTINE(weapon_get_pause_start) {
    set_obj8(g, OBJ_SUB_STATE, 2u);
}

ROUTINE(weapon_get_pause_set_time) {
    set_obj8(g, 0x35u, 0x1Eu);
    set_obj8(g, OBJ_SUB_STATE, 4u);
}

ROUTINE(weapon_get_pause_wait) {
    add_obj8(g, 0x35u, -1);
    if (obj8(g, 0x35u) == 0u) {
        set_obj8(g, OBJ_STATE, 0x0Cu);
        set_obj8(g, OBJ_SUB_STATE, 0u);
    }
}

ROUTINE(weapon_get_nothing) {
    (void)g;
}

ROUTINE(weapon_get_demo) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: weapon_get_demo_start(g); break;
    case 2u: weapon_get_demo_fade_flash(g); break;
    case 4u: weapon_get_demo_scroll(g); break;
    case 6u: weapon_get_demo_show_text(g); break;
    case 8u: weapon_get_demo_land(g); break;
    case 0x0Au: weapon_get_demo_press_shoot(g); break;
    case 0x0Cu: weapon_get_demo_watch_shot(g); break;
    case 0x0Eu: weapon_get_demo_wait(g); break;
    default: break;
    }
}

ROUTINE(weapon_get_demo_start) {
    set_obj8(g, TIMER, 0x1Fu);
    set_fixed_colour(g, 0x1Fu);
    set_ram8(g, WRAM_COLOUR_SELECT, 0u);
    set_ram8(g, WRAM_COLOUR_MATH, 0x81u);
    set_ram8(g, WRAM_MAIN_LAYERS, 0x17u);
    set_step_of_part(g, 2u);
}

ROUTINE(weapon_get_demo_fade_flash) {
    if ((obj8(g, 0x35u) & 0x80u) != 0u) {
        set_ram8(g, WRAM_COLOUR_MATH, 0u);
        set_ram8(g, WRAM_PLAYER_ATTR, 0x72u);
        set_obj8(g, 0x35u, 0x40u);
        set_obj8(g, OBJ_SUB_STATE, 4u);
        return;
    }
    set_ram8(g, WRAM_FIXED_RED, obj8(g, 0x35u));
    set_ram8(g, WRAM_FIXED_GREEN, obj8(g, 0x35u));
    set_ram8(g, WRAM_FIXED_BLUE, obj8(g, 0x35u));
    add_obj8(g, 0x35u, -1);
}

ROUTINE(weapon_get_demo_scroll) {
    add_ram16(g, WRAM_BG2_X, -4);
    add_obj8(g, 0x35u, -1);
    if (obj8(g, 0x35u) == 0u) {
        play_sound_here(g, 0x1Du);
        set_obj8(g, 0x35u, 0x1Fu);
        set_ram8(g, WRAM_FIXED_RED, 0x1Fu);
        set_ram8(g, WRAM_FIXED_GREEN, 0x1Fu);
        set_ram8(g, WRAM_FIXED_BLUE, 0x1Fu);
        set_ram8(g, WRAM_COLOUR_SELECT, 0u);
        set_ram8(g, WRAM_COLOUR_MATH, 0x3Fu);
        set_obj8(g, OBJ_SUB_STATE, 6u);
    }
}

ROUTINE(weapon_get_demo_show_text) {
    if ((obj8(g, 0x35u) & 0x80u) == 0u) {
        set_ram8(g, WRAM_FIXED_RED, obj8(g, 0x35u));
        set_ram8(g, WRAM_FIXED_GREEN, obj8(g, 0x35u));
        set_ram8(g, WRAM_FIXED_BLUE, obj8(g, 0x35u));
        add_obj8(g, 0x35u, -1);
        return;
    }
    update_weapon_get_picture(g);
    if (ram8(g, 0x08A7u) == 0u) {
        return;
    }
    set_ram8(g, WRAM_TILEMAP_DIRTY, ram8(g, WRAM_TILEMAP_DIRTY) | 4u);
    set_ram8(g, WRAM_DRAW_COUNTS + 10u, 0x20u);
    uint16_t own_page = g->dp;
    g->dp = 0u;
    start_load_graphics_set_long(g);
    g->dp = own_page;
    do {
        weapon_get_yield(g);
        add_ram16(g, WRAM_BG1_Y, -4);
    } while (ram16(g, WRAM_BG1_Y) != 0u);
    set_ram8(g, WRAM_STAGE_FLAGS, ram8(g, WRAM_STAGE_FLAGS) | 2u);
    weapon_get_yield(g);
    start_weapon_demo_player(g);
    weapon_get_yield(g);
    set_a8(g, 0x82u);
    start_message(g);
    set_obj8(g, OBJ_SUB_STATE, 8u);
}

ROUTINE(weapon_get_demo_land) {
    update_weapon_demo_player(g);
    if (0x00A0u < ram16(g, WRAM_PLAYER_Y)) {
        set_ram16(g, WRAM_PLAYER_Y, 0x00A0u);
        set_ram16(g, WRAM_PLAYER_LAST_X, ram16(g, WRAM_PLAYER_X));
        set_ram8(g, WRAM_PLAYER_TERRAIN_TOUCH, 4u);
        set_obj8(g, 0x35u, 0x3Cu);
        set_obj8(g, 0x36u, 2u);
        set_obj8(g, OBJ_SUB_STATE, 0x0Au);
    }
}

ROUTINE(weapon_get_demo_press_shoot) {
    add_obj8(g, 0x35u, -1);
    if (obj8(g, 0x35u) == 0u) {
        set_ram8(g, WRAM_PLAYER_PAD_PRESSED + 1u, 0x40u);
        set_obj8(g, 0x35u, 0x96u);
        set_obj8(g, OBJ_SUB_STATE, 0x0Cu);
    }
    update_weapon_demo_player(g);
}

ROUTINE(weapon_get_demo_watch_shot) {
    set_ram8(g, WRAM_PLAYER_PAD_PRESSED + 1u, 0u);
    if (ram8(g, WRAM_PLAYER_SHOT_COUNT) != 0u) {
        add_obj8(g, 0x35u, -1);
        if (obj8(g, 0x35u) != 0u) {
            update_weapon_demo_player(g);
            return;
        }
    }
    set_ram8(g, WRAM_PLAYER_PAD_HELD + 1u, 0u);
    set_ram8(g, WRAM_PLAYER_PAD_LAST + 1u, 0u);
    add_obj8(g, 0x36u, -1);
    if (obj8(g, 0x36u) != 0u) {
        uint8_t value = obj8(g, 0x37u) - 0x7Eu;
        g->dp = 0u;
        set_a8(g, value);
        start_message(g);
        g->dp = 0x0D18u;
        set_obj8(g, 0x35u, 0x3Cu);
        set_obj8(g, OBJ_SUB_STATE, 0x0Au);
    } else {
        set_obj8(g, 0x35u, 0x78u);
        set_obj8(g, OBJ_SUB_STATE, 0x0Eu);
    }
    update_weapon_demo_player(g);
}

ROUTINE(weapon_get_demo_wait) {
    add_obj8(g, 0x35u, -1);
    if (obj8(g, 0x35u) == 0u) {
        set_obj8(g, OBJ_STATE, 0x0Eu);
        set_obj8(g, OBJ_SUB_STATE, 0u);
        set_ram8(g, WRAM_MESSAGE_FLAGS + 1u, ram8(g, WRAM_MESSAGE_FLAGS + 1u) | 0x20u);
        set_ram8(g, WRAM_TILEMAP_DIRTY, 4u);
        force_teleport_out(g);
    }
    update_weapon_demo_player(g);
}

ROUTINE(weapon_get_scroll_out) {
    add_ram16(g, WRAM_BG1_Y, -4);
    if ((uint8_t)ram16(g, WRAM_BG1_Y) != 0u) {
        add_ram16(g, WRAM_BG2_X, -4);
        update_weapon_demo_player(g);
        return;
    }
    add_obj8(g, OBJ_STATE, 1);
    add_obj8(g, OBJ_STATE, 1);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    update_weapon_demo_player(g);
}

ROUTINE(weapon_get_leave) {
    g->y = 2u;
    sound_fade_out(g);
    g->dp = 0u;
    fade_out(g);
    g->dp = 0u;
    set_a8(g, 8u);
    task_stop_mask(g);
    g->dp = 0x0D18u;
    set_ram8(g, WRAM_STAGE, obj8(g, 0x37u));
    set_ram8(g, WRAM_CHECKPOINT, 0u);
    set_ram8(g, WRAM_PLAYER_CHARGE_OFF, 0u);
    set_obj8(g, 0x34u, 1u);
}

ROUTINE(weapon_get_yield) {
    uint16_t page = g->dp;
    g->dp = 0u;
    yield_task(g);
    g->dp = page;
}

ROUTINE(weapon_get_return_short_a) {
    (void)g;
}

ROUTINE(weapon_get_return_short_all) {
    (void)g;
}

ROUTINE(start_weapon_demo_player) {
    set_obj8(g, 0x40u, obj8(g, 0x37u));
    set_ram8(g, WRAM_STAGE, 1u);
    set_ram8(g, WRAM_CHECKPOINT, 0u);
    g->dp = 0x09D8u;
    set_obj8(g, PLAYER_STATE, 0u);
    set_obj8(g, PLAYER_SUB_STATE, 0u);
    set_obj8(g, PLAYER_STEP, 0u);
    set_obj8(g, PLAYER_SHOT_FLAGS, obj8(g, PLAYER_SHOT_FLAGS) | 0x10u);
    update_player(g);
    g->dp = 0x09D8u;
    set_obj8(g, PLAYER_FACING, 0x40u);
    set_obj8(g, PLAYER_FLOOR_SNAP_OFF, 0u);
    set_obj8(g, PLAYER_TERRAIN_OFF, 1u);
    set_obj8(g, PLAYER_HEALTH, 0x10u);
    set_obj8(g, PLAYER_WEAPON, rom8(g, WEAPON_GET_LOAD_DATA + ram8(g, 0x0D58u)) + 2u);
    set_ram8(g, WRAM_SUB_TANKS + 3u + obj8(g, PLAYER_WEAPON), 0xFFu);
    g->y = (uint8_t)(obj8(g, PLAYER_WEAPON) + 0x3Eu);
    queue_uploads_long(g);
    g->dp = 0x09D8u;
    set_obj8(g, PLAYER_SHOT_LIMIT, 1u);
    g->x = 0x0030u;
    g->y = (uint8_t)(obj8(g, PLAYER_WEAPON) + 0x40u);
    load_palette_set_at(g);
    g->dp = 0x09D8u;
    g->y = obj8(g, PLAYER_WEAPON) + 0x0100u;
    load_palette_set(g);
    g->dp = 0x09D8u;
    set_obj16(g, PLAYER_X, 0x0040u);
    set_obj16(g, PLAYER_Y, 0u);
    set_obj16(g, PLAYER_PAD_HELD, 0u);
    set_obj16(g, PLAYER_PAD_LAST, 0u);
    set_obj16(g, PLAYER_PAD_PRESSED, 0u);
    set_obj8(g, PLAYER_CHARGE_OFF, 1u);
    g->dp = 0x0D18u;
    set_ram8(g, WRAM_STAGE, 0x10u);
}

ROUTINE(update_weapon_demo_player) {
    set_ram8(g, WRAM_STAGE, 1u);
    set_ram8(g, WRAM_CHECKPOINT, 0u);
    set_ram8(g, WRAM_PLAYER_HEAL_TIMER, 0u);
    set_ram8(g, WRAM_PLAYER_HEAL_STARTED, 0u);
    update_player(g);
    set_ram8(g, WRAM_PLAYER_ATTR, 0x72u);
    set_ram8(g, WRAM_STAGE, 0x10u);
    weapon_demo_stop_shots_at_floor(g);
}

ROUTINE(weapon_demo_stop_shots_at_floor) {
    uint16_t index = 0x10D8u;
    for (;;) {
        if (near8(g, index) != 0u && (obj16(g, OBJ_Y_SPEED) & 0x8000u) == 0u) {
            if (near8(g, index + OBJ_TYPE) != 0x18u) {
                if ((int16_t)(near16(g, index + OBJ_Y) - 0x00A8u) < 0) {
                    if ((uint16_t)(index + 0x0040u) >= 0x1318u) {
                        break;
                    }
                    index = index + 0x0040u;
                    continue;
                }
            } else {
                if (((uint16_t)(0x00B0u - near16(g, index + OBJ_Y)) & 0x8000u) == 0u) {
                    if ((uint16_t)(index + 0x0040u) >= 0x1318u) {
                        break;
                    }
                    index = index + 0x0040u;
                    continue;
                }
                set_near16(g, index + OBJ_Y, 0x00B0u);
            }
            set_near16(g, index + OBJ_HITBOX, 0u);
            set_near8(g, index + OBJ_TERRAIN_TOUCH, near8(g, index + OBJ_TERRAIN_TOUCH) | 4u);
        }
        if ((uint16_t)(index + 0x0040u) >= 0x1318u) {
            break;
        }
        index = index + 0x0040u;
    }
}
