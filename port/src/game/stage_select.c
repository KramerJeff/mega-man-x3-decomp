#include "game/common.h"

#define SELECT_STEP 0x02u
#define SELECT_TIMER 0x26u
#define SELECT_LEVEL 0x28u

static void next_select_step(Game *g, uint8_t step) {
    set_a8(g, step);
    set_obj8(g, SELECT_STEP, step);
}

static void select_sound(Game *g, uint8_t number) {
    set_a8(g, number);
    sound_queue_centred_long(g);
}

ROUTINE(stage_select_load) {
    clear_objects(g);
    uint16_t own_page = g->dp;
    g->dp = 0u;
    count_beaten_stages(g);
    g->y = 0x002Eu;
    load_graphics_set(g);
    task_yield(g);
    g->y = 0x0072u;
    load_graphics_set(g);
    task_yield(g);
    uint8_t index = 0u;
    if (ram8(g, 0x002Cu) < 8u) {
        index = 0x40u;
    } else {
        set_ram16(g, WRAM_BG1_X, 0x0100u);
        index = 0xE0u;
    }
    g->y = index;
    load_graphics_set(g);
    task_yield(g);
    g->y = 0u;
    load_graphics_set(g);
    task_yield(g);
    g->y = 0x0020u;
    load_graphics_set(g);
    task_yield(g);
    g->y = 0x007Au;
    load_graphics_set(g);
    task_yield(g);
    g->dp = own_page;
    g->x = 0x0020u;
    g->y = 0x001Cu;
    load_palette_set_at(g);
    g->y = 0x0018u;
    load_palette_set(g);
    g->x = 0x0040u;
    g->y = 0x00F6u;
    load_palette_set_at(g);
    g->x = 0x0060u;
    g->y = 2u;
    load_palette_set_at(g);
    set_ram8(g, WRAM_WEAPON_BAR_STATE, 4u);
    set_a8(g, 2u);
    g->x = 0u;
    cx4_load_page(g);
    reg_write8(g, 0x7F4Cu, 1u);
    set_ram8(g, WRAM_BG_MODE, 9u);
    set_obj8(g, OBJ_PROBE_X, ram8(g, WRAM_STAGE_SELECT_CURSOR));
    count_beaten_stages(g);
    if (g->z) {
        set_obj8(g, OBJ_PROBE_X, 0x3Fu);
        set_a8(g, 0x23u);
        sound_play_song_long(g);
    } else {
        set_a8(g, 0x1Du);
        sound_play_song_long(g);
    }
    set_obj8(g, OBJ_PROBE_Y, 0xFFu);
    set_obj8(g, OBJ_FLOOR_TILE, 0u);
    set_obj8(g, OBJ_TERRAIN_TOUCH, 0u);
    set_ram8(g, WRAM_SCENE_VARS + 4u, 0u);
    set_ram8(g, WRAM_SCENE_VARS + 5u, 0u);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
}

ROUTINE(stage_select_draw_map) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: stage_select_draw_lab(g); break;
    case 2u: stage_select_draw_beaten_stages(g); break;
    default: break;
    }
}

ROUTINE(stage_select_draw_lab) {
    if (obj8(g, OBJ_CONTACT) >= 8u) {
        check_lab_not_revealed(g);
        if (!g->c) {
            set_a8(g, 0u);
            stage_select_queue_picture(g);
        }
    }
    set_obj8(g, OBJ_SUB_STATE, 2u);
}

ROUTINE(stage_select_draw_beaten_stages) {
    count_weapons_long(g);
    uint8_t result = (uint8_t)g->a;
    uint8_t index = 0u;
    for (;;) {
        if ((rom8(g, STAGE_SELECT_DRAW_BEATEN_STAGES_DATA_2 + index) & result) != 0u) {
            set_a8(g, rom8(g, STAGE_SELECT_DRAW_BEATEN_STAGES_DATA + index));
            stage_select_queue_picture(g);
            task_yield(g);
        }
        if (index == 7u) {
            break;
        }
        index = index + 1u;
    }
    set_obj8(g, OBJ_STATE, 4u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
}

ROUTINE(stage_select_fade_in) {
    g->x = obj8(g, SELECT_STEP);
    switch (g->x) {
    case 0u: stage_select_fade_in_start(g); break;
    case 2u: stage_select_fade_in_step(g); break;
    default: break;
    }
}

ROUTINE(stage_select_fade_in_start) {
    set_obj8(g, SELECT_LEVEL, 1u);
    set_obj8(g, SELECT_TIMER, 2u);
    next_select_step(g, 2u);
}

ROUTINE(stage_select_fade_in_step) {
    add_obj8(g, OBJ_DAMAGE, -1);
    if (obj8(g, OBJ_DAMAGE) != 0u) {
        return;
    }
    set_obj8(g, OBJ_DAMAGE, 2u);
    set_ram8(g, WRAM_BRIGHTNESS, obj8(g, OBJ_WEAKNESS));
    add_obj8(g, OBJ_WEAKNESS, 1);
    if (obj8(g, OBJ_WEAKNESS) < 0x10u) {
        return;
    }
    uint16_t own_page = g->dp;
    g->dp = 0x0D98u;
    set_obj8(g, 0x34u, 0u);
    set_obj8(g, 0x35u, 0xFFu);
    g->dp = own_page;
    set_obj8(g, OBJ_DAMAGE, 0u);
    check_lab_not_revealed(g);
    uint8_t value = 0u;
    if (!g->c) {
        value = 0x0Au;
    } else {
        value = 6u;
    }
    set_obj8(g, OBJ_STATE, value);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
}

ROUTINE(stage_select_reveal_lab) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: reveal_lab_start(g); break;
    case 2u: reveal_lab_start_sound(g); break;
    case 4u: reveal_lab_shake(g); break;
    case 6u: reveal_lab_show(g); break;
    case 8u: reveal_lab_hold(g); break;
    default: break;
    }
}

ROUTINE(reveal_lab_start) {
    set_ram8(g, WRAM_PROGRESS_FLAGS, ram8(g, WRAM_PROGRESS_FLAGS) | 0x20u);
    set_obj8(g, OBJ_DAMAGE, 0x50u);
    set_obj8(g, OBJ_SUB_STATE, 2u);
}

ROUTINE(reveal_lab_start_sound) {
    add_obj8(g, OBJ_DAMAGE, -1);
    if (obj8(g, OBJ_DAMAGE) == 0u) {
        play_sound_centred(g, 0x48u);
        set_obj8(g, OBJ_DAMAGE, 0x3Cu);
        set_obj8(g, OBJ_SUB_STATE, 4u);
    }
}

ROUTINE(reveal_lab_shake) {
    if ((obj8(g, OBJ_DAMAGE) & 2u) == 0u) {
        set_ram16(g, WRAM_BG1_Y, 0u);
        set_ram16(g, WRAM_BG2_Y, 0u);
    } else {
        set_ram16(g, WRAM_BG1_Y, 2u);
        set_ram16(g, WRAM_BG2_Y, 2u);
    }
    if ((obj8(g, OBJ_DAMAGE) & 1u) == 0u) {
        play_sound_centred(g, 0x23u);
        spawn_lab_reveal_explosion(g);
    }
    add_obj8(g, OBJ_DAMAGE, -1);
    if (obj8(g, OBJ_DAMAGE) == 0u) {
        set_obj8(g, OBJ_DAMAGE, 0x78u);
        set_obj8(g, OBJ_SUB_STATE, 6u);
    }
}

ROUTINE(reveal_lab_show) {
    if (obj8(g, OBJ_DAMAGE) == 0x74u) {
        set_a8(g, 0u);
        stage_select_queue_picture(g);
    }
    add_obj8(g, OBJ_DAMAGE, -1);
    if (obj8(g, OBJ_DAMAGE) == 0u) {
        set_obj8(g, OBJ_DAMAGE, 0x50u);
        set_obj8(g, OBJ_SUB_STATE, 8u);
    }
}

ROUTINE(reveal_lab_hold) {
    add_obj8(g, OBJ_DAMAGE, -1);
    if (obj8(g, OBJ_DAMAGE) == 0u) {
        set_obj8(g, OBJ_STATE, 0x0Au);
        set_obj8(g, OBJ_SUB_STATE, 0u);
        set_obj8(g, OBJ_STEP, 0u);
    }
}

ROUTINE(check_lab_not_revealed) {
    if (obj8(g, OBJ_CONTACT) == 8u && ram8(g, WRAM_FINAL_STAGE) == 0u && (ram8(g, WRAM_PROGRESS_FLAGS) & 0x20u) == 0u) {
        g->c = true;
        return;
    }
    g->c = false;
}

ROUTINE(stage_select_nothing) {
    (void)g;
}

ROUTINE(stage_select_choose) {
    stage_select_cursor(g);
    stage_select_map_marker(g);
    stage_select_scroll(g);
    stage_select_portrait(g);
    stage_select_item_list(g);
    stage_select_move_cursor(g);
    uint8_t value_3 = 0u;
    if (!g->z) {
        if (obj8(g, OBJ_CONTACT) != 8u || ram8(g, WRAM_BACK_LAYER_LAST_Y + 3u) != 0u) {
            if ((rom8(g, STAGE_SELECT_CHOOSE_DATA + obj8(g, OBJ_PROBE_X)) & 0x80u) != 0u) {
                if (rom8(g, STAGE_SELECT_CHOOSE_DATA + obj8(g, OBJ_PROBE_X)) != 0xFFu) {
                    set_obj8(g, OBJ_TERRAIN_TOUCH, obj8(g, OBJ_TERRAIN_TOUCH) ^ 0xFFu);
                    play_sound_centred(g, 0x1Fu);
                    return;
                }
                set_ram8(g, WRAM_BACK_LAYER_LAST_Y + 3u, 0xFFu);
                uint8_t value_5 = 0u;
                if (ram8(g, WRAM_FINAL_STAGE) < 4u) {
                    value_5 = ram8(g, WRAM_FINAL_STAGE) + 0x0Au;
                } else {
                    value_5 = 5u;
                }
                set_ram8(g, WRAM_STAGE, value_5);
                if (value_5 == 0x0Bu && (ram8(g, WRAM_RIVALS_BEATEN) & 0x10u) == 0u) {
                    set_ram8(g, WRAM_STAGE, 0x0Eu);
                }
            } else {
                set_ram8(g, WRAM_STAGE, rom8(g, STAGE_SELECT_CHOOSE_DATA + obj8(g, OBJ_PROBE_X)));
                set_ram8(g, WRAM_BACK_LAYER_LAST_Y + 3u, 1u);
            }
            set_obj8(g, OBJ_STATE, 0x0Cu);
            set_obj8(g, OBJ_SUB_STATE, 0u);
            set_obj8(g, OBJ_STEP, 0u);
            set_ram8(g, WRAM_STAGE_SELECT_CURSOR, obj8(g, OBJ_PROBE_X));
            play_sound_centred(g, 0x1Du);
            return;
        }
        uint8_t value_4 = 0u;
        if (obj8(g, OBJ_PROBE_X) == 0x3Fu) {
            value_4 = 0xFFu;
        } else {
            value_4 = 1u;
        }
        set_ram8(g, WRAM_BACK_LAYER_LAST_Y + 3u, value_4);
        set_ram8(g, WRAM_BACK_LAYER_LAST_Y + 5u, 0u);
    } else {
        if (obj8(g, OBJ_PROBE_X) == obj8(g, OBJ_PROBE_Y)) {
            value_3 = obj8(g, OBJ_PROBE_X);
            set_ram8(g, 0x0DCCu, value_3);
            set_ram8(g, 0x0E0Eu, value_3);
            return;
        }
        if (obj8(g, OBJ_CONTACT) >= 8u) {
            uint8_t value_2 = 0u;
            if (obj8(g, OBJ_PROBE_X) != 0x3Fu) {
                value_2 = 4u;
            } else {
                value_2 = 2u;
            }
            set_ram8(g, WRAM_BACK_LAYER_STATE, value_2);
        } else if (obj8(g, OBJ_PROBE_X) == 0x3Fu) {
            uint8_t value = 0u;
            if (obj8(g, OBJ_PROBE_X) >= obj8(g, OBJ_PROBE_Y)) {
                value = obj8(g, OBJ_PROBE_X) + 9u;
            } else {
                value = obj8(g, OBJ_PROBE_X) - 9u;
            }
            set_obj8(g, OBJ_PROBE_X, value);
        }
    }
    set_obj8(g, OBJ_DAMAGE, 0u);
    set_obj8(g, OBJ_PROBE_Y, obj8(g, OBJ_PROBE_X));
    value_3 = obj8(g, OBJ_PROBE_X);
    set_ram8(g, 0x0DCCu, value_3);
    set_ram8(g, 0x0E0Eu, value_3);
}

ROUTINE(play_stage_select_sound) {
    select_sound(g, 0x01u);
}

ROUTINE(stage_select_leave) {
    stage_select_cursor(g);
    stage_select_map_marker(g);
    stage_select_scroll(g);
    stage_select_portrait(g);
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: stage_select_leave_start(g); break;
    case 2u: stage_select_leave_flash(g); break;
    case 4u: stage_select_leave_dark(g); break;
    case 6u: stage_select_leave_fade_out(g); break;
    default: break;
    }
}

ROUTINE(stage_select_leave_start) {
    set_obj8(g, OBJ_DAMAGE, 2u);
    set_obj8(g, OBJ_WEAKNESS, 0x0Eu);
    set_obj8(g, OBJ_HEALTH, 8u);
    set_ram8(g, WRAM_MAIN_LAYERS, 0x17u);
    set_ram8(g, WRAM_COLOUR_SELECT, 0u);
    set_ram8(g, WRAM_COLOUR_MATH, 0x3Fu);
    set_obj8(g, OBJ_SUB_STATE, 2u);
    set_obj8(g, OBJ_STEP, 0u);
}

static void set_fixed_colour(Game *g, uint8_t level) {
    set_ram8(g, WRAM_FIXED_RED, level);
    set_ram8(g, WRAM_FIXED_GREEN, level);
    set_ram8(g, WRAM_FIXED_BLUE, level);
}

ROUTINE(stage_select_leave_flash) {
    set_fixed_colour(g, 0x1Fu);
    next_select_step(g, 4u);
}

ROUTINE(stage_select_leave_dark) {
    set_ram8(g, WRAM_FIXED_RED, 0u);
    set_ram8(g, WRAM_FIXED_GREEN, 0u);
    set_ram8(g, WRAM_FIXED_BLUE, 0u);
    add_obj8(g, OBJ_HEALTH, -1);
    if (obj8(g, OBJ_HEALTH) != 0u) {
        set_obj8(g, OBJ_SUB_STATE, 2u);
        return;
    }
    set_ram8(g, WRAM_COLOUR_SELECT, 0u);
    set_ram8(g, WRAM_COLOUR_MATH, 0u);
    g->dp = 0u;
    set_a8(g, 8u);
    task_stop_mask(g);
    g->dp = 0x1E58u;
    g->y = 4u;
    sound_fade_out(g);
    set_obj8(g, OBJ_SUB_STATE, 6u);
}

ROUTINE(stage_select_leave_fade_out) {
    add_obj8(g, OBJ_DAMAGE, -1);
    if (obj8(g, OBJ_DAMAGE) != 0u) {
        return;
    }
    set_obj8(g, OBJ_DAMAGE, 2u);
    set_ram8(g, WRAM_BRIGHTNESS, obj8(g, OBJ_WEAKNESS));
    add_obj8(g, OBJ_WEAKNESS, -1);
    if ((obj8(g, OBJ_WEAKNESS) & 0x80u) == 0u) {
        return;
    }
    add_ram8(g, WRAM_PLAY_STEP, 1);
    add_ram8(g, WRAM_PLAY_STEP, 1);
    set_ram8(g, WRAM_PLAY_SUB_STEP, 0u);
    set_ram8(g, WRAM_PLAY_SUB_SUB_STEP, 0u);
    set_ram8(g, WRAM_PLAY_SUB_SUB_STEP + 1u, 0u);
    set_ram8(g, WRAM_PLAY_SUB_SUB_STEP + 2u, 0u);
    reg_write8(g, BG1SC, 0x51u);
}
