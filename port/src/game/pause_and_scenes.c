#include "game/common.h"

#define SAVED_DRAW_COUNTS 0x1B400u
#define SAVED_DRAW_LISTS 0x1B40Cu
#define WEAPON_ENERGY_WORDS (WRAM_WEAPON_ENERGY - 1u)
#define SCRATCH_COLUMN 0x0000u
#define SCRATCH_ROWS 0x0002u

static void copy_block(Game *g, uint32_t to, uint32_t from, uint32_t size) {
    uint32_t i;
    for (i = 0u; i < size; i++) {
        set_ram8(g, to + i, ram8(g, from + i));
    }
}

ROUTINE(check_pause) {
    if (ram8(g, WRAM_PAUSE_OFF) == 0u && (ram8(g, WRAM_PLAYER_SHOT_FLAGS) & 1u) == 0u && (ram8(g, WRAM_PLAYER_HEALTH) & 0x7Fu) != 0u) {
        uint8_t value_2 = ram8(g, WRAM_SCENE_VARS + 10u) & 0x20u;
        if (value_2 != 0u && ram8(g, WRAM_PLAYER_SUB_STATE) != 0x76u) {
            set_ram8(g, WRAM_SCENE_VARS + 10u, ram8(g, WRAM_SCENE_VARS + 10u) & (value_2 ^ 0xFFu));
            uint8_t value = value_2 << 1;
            set_ram8(g, WRAM_SCENE_VARS + 10u, ram8(g, WRAM_SCENE_VARS + 10u) | value);
        } else {
            if ((ram8(g, WRAM_PLAYER_PAD_PRESSED + 1u) & 0x10u) == 0u) {
                return;
            }
            if (ram8(g, WRAM_STAGE) == 2u) {
                set_ram8(g, WRAM_SCENE_VARS + 8u, obj8(g, 0xB4u) & 0x0Fu);
            }
        }
        set_a8(g, 0xF1u);
        sound_queue(g);
        set_ram8(g, WRAM_PAUSE_REQUEST, 1u);
        set_ram8(g, WRAM_FREEZE_PLAYER, 0u);
        save_draw_lists(g);
        draw_all_sprites(g);
        set_a8(g, 0xF1u);
        sound_queue(g);
        g->x = 1u;
        g->y = 2u;
        fade_out_step(g);
        do {
            task_yield(g);
        } while (ram8(g, WRAM_GAME_SUB_STEP + 6u) != 0u);
        set_obj8(g, 0xD6u, ram8(g, WRAM_NMI_MODE));
        set_ram8(g, WRAM_NMI_MODE, 0u);
        g->y = 0x0080u;
        sound_lower_music(g);
        set_ram8(g, WRAM_PAUSE_MENU + 1u, 0u);
        set_ram8(g, WRAM_PAUSE_MENU + 2u, 0u);
        set_ram8(g, WRAM_PAUSE_MENU + 3u, 0u);
        set_ram8(g, WRAM_HYPER_ENERGY + 2u, 0u);
        set_ram8(g, WRAM_HYPER_ENERGY + 3u, 0u);
    }
}

ROUTINE(save_draw_lists) {
    copy_block(g, SAVED_DRAW_COUNTS, WRAM_DRAW_COUNTS - 6u, 0x0Cu);
    copy_block(g, SAVED_DRAW_LISTS, WRAM_DRAW_LIST_0, 0x180u);
}

ROUTINE(load_draw_lists) {
    copy_block(g, WRAM_DRAW_COUNTS - 6u, SAVED_DRAW_COUNTS, 0x0Cu);
    copy_block(g, WRAM_DRAW_LIST_0, SAVED_DRAW_LISTS, 0x180u);
    g->a = 0xFFFFu;
    g->x = 0x80u;
    g->y = 0x80u;
}

ROUTINE(clear_weapon_energy) {
    int at;
    for (at = 0x14; at >= 0; at -= 2) {
        set_ram16(g, WEAPON_ENERGY_WORDS + (uint32_t)at, 0u);
    }
    g->x = 0xFEu;
}

ROUTINE(refill_weapons) {
    uint8_t index = 0x14u;
    for (;;) {
        if ((ram16(g, WRAM_SUB_TANKS + 4u + index) & 0x4000u) != 0u) {
            if (index == 0x10u) {
                if ((int16_t)((ram16(g, WRAM_SUB_TANKS + 4u + index) & 0x1F00u) - 0x1C00u) < 0) {
                    index = index - 2u;
                    if ((index & 0x80u) != 0u) {
                        break;
                    }
                    continue;
                }
                set_ram16(g, WRAM_PLAYER_SHOT_CONTROL, ram16(g, WRAM_PLAYER_SHOT_CONTROL) | 2u);
            }
            set_ram16(g, WRAM_SUB_TANKS + 4u + index, 0xDC00u);
        }
        index = index - 2u;
        if ((index & 0x80u) != 0u) {
            break;
        }
    }
}

ROUTINE(count_weapons_long) {
    uint16_t page = g->dp;
    g->dp = 0u;
    count_weapons(g);
    g->dp = page;
}

ROUTINE(count_weapons) {
    int at;
    uint8_t owned;
    set_obj8(g, 0x00u, 0u);
    set_obj8(g, 0x01u, 0u);
    for (at = 0x0E; at >= 0; at -= 2) {
        set_obj8(g, 0x00u, (uint8_t)(obj8(g, 0x00u) << 1));
        if ((ram8(g, WRAM_WEAPON_ENERGY + (uint32_t)at) & 0x40u) != 0u) {
            set_obj8(g, 0x00u, obj8(g, 0x00u) | 1u);
            bump_obj8(g, 0x01u, 1);
        }
    }
    owned = obj8(g, 0x00u);
    set_a8(g, owned);
    g->x = 0xFEu;
    g->z = owned == 0xFFu;
    g->c = owned == 0xFFu;
    g->n = ((uint8_t)(owned - 0xFFu) & 0x80u) != 0u;
}

ROUTINE(build_picture_tilemap_long) {
    build_picture_tilemap(g);
}

ROUTINE(build_picture_tilemap) {
    uint32_t at;
    uint16_t tile = 0x2000u;
    for (at = 0u; at < 0x1000u; at += 2u) {
        set_ram16(g, WRAM_PICTURE_TILEMAP + at, 0x0200u);
    }
    set_ram16(g, SCRATCH_COLUMN, 0u);
    set_ram16(g, SCRATCH_ROWS, 0x000Cu);
    do {
        uint16_t place = ram16(g, SCRATCH_COLUMN);
        unsigned i;
        for (i = 0u; i < 0x0Cu; i++) {
            set_ram16(g, WRAM_PICTURE_TILEMAP + place, tile);
            tile = (uint16_t)(tile + 1u);
            place = (uint16_t)(place + 2u);
        }
        set_ram16(g, SCRATCH_COLUMN, (uint16_t)(ram16(g, SCRATCH_COLUMN) + 0x40u));
        set_ram16(g, SCRATCH_ROWS, (uint16_t)(ram16(g, SCRATCH_ROWS) - 1u));
        g->x = (uint8_t)place;
    } while (ram16(g, SCRATCH_ROWS) != 0u);
    g->a = tile;
    g->y = 0u;
}

ROUTINE(reset_shots_after_weapon_change) {
    if (ram8(g, WRAM_PLAYER_FIRST_SHOT_READY) == 0u) {
        load_weapon_palette_long(g);
        set_ram8(g, WRAM_PLAYER_CHARGE_FLASH_LEVEL, 0u);
        set_ram8(g, WRAM_PLAYER_CHARGE_FLASH_TIMER, 0u);
        set_ram8(g, WRAM_PLAYER_FIRST_SHOT_READY, 0u);
        set_ram8(g, WRAM_PLAYER_SECOND_SHOT_READY, 0u);
        set_ram8(g, WRAM_PLAYER_SABRE_READY, 0u);
    }
    set_ram8(g, WRAM_WEAPON_SWITCH_OFF, 0u);
    set_ram8(g, WRAM_SLOW_TIME, 0u);
    set_ram8(g, WRAM_SHOT_BUFFERS_USED, 0u);
    set_ram8(g, WRAM_SHOTS_AFTER_ENEMIES, 0u);
    set_ram8(g, WRAM_PLAYER_SCENE_FLAGS, ram8(g, WRAM_PLAYER_SCENE_FLAGS) & 0xFBu);
    set_obj16(g, OBJ_ACTIVE, ram16(g, WRAM_CAMERA_X) + 0x0180u);
    uint16_t index = 0x003Eu;
    do {
        if ((ram16(g, WRAM_DRAW_LIST_1 + index) >= 0x10D8u && ram16(g, WRAM_DRAW_LIST_1 + index) < 0x1318u) || (ram16(g, WRAM_DRAW_LIST_1 + index) >= 0x0B48u && ram16(g, WRAM_DRAW_LIST_1 + index) < 0x0CC8u)) {
            set_near16(g, ram16(g, WRAM_DRAW_LIST_1 + index) + OBJ_X, obj16(g, OBJ_ACTIVE));
        }
        index = index - 2u;
    } while ((index & 0x8000u) == 0u);
    uint16_t index_2 = 0x003Eu;
    do {
        if ((ram16(g, WRAM_DRAW_LIST_2 + index_2) >= 0x10D8u && ram16(g, WRAM_DRAW_LIST_2 + index_2) < 0x1318u) || (ram16(g, WRAM_DRAW_LIST_2 + index_2) >= 0x0B48u && ram16(g, WRAM_DRAW_LIST_2 + index_2) < 0x0CC8u)) {
            set_near16(g, ram16(g, WRAM_DRAW_LIST_2 + index_2) + OBJ_X, obj16(g, OBJ_ACTIVE));
        }
        index_2 = index_2 - 2u;
    } while ((index_2 & 0x8000u) == 0u);
    uint16_t index_3 = 0x003Eu;
    do {
        if ((ram16(g, WRAM_DRAW_LIST_3 + index_3) >= 0x10D8u && ram16(g, WRAM_DRAW_LIST_3 + index_3) < 0x1318u) || (ram16(g, WRAM_DRAW_LIST_3 + index_3) >= 0x0B48u && ram16(g, WRAM_DRAW_LIST_3 + index_3) < 0x0CC8u)) {
            set_near16(g, ram16(g, WRAM_DRAW_LIST_3 + index_3) + OBJ_X, obj16(g, OBJ_ACTIVE));
        }
        index_3 = index_3 - 2u;
    } while ((index_3 & 0x8000u) == 0u);
    uint16_t index_4 = 0x003Eu;
    do {
        if ((ram16(g, WRAM_DRAW_LIST_4 + index_4) >= 0x10D8u && ram16(g, WRAM_DRAW_LIST_4 + index_4) < 0x1318u) || (ram16(g, WRAM_DRAW_LIST_4 + index_4) >= 0x0B48u && ram16(g, WRAM_DRAW_LIST_4 + index_4) < 0x0CC8u)) {
            set_near16(g, ram16(g, WRAM_DRAW_LIST_4 + index_4) + OBJ_X, obj16(g, OBJ_ACTIVE));
        }
        index_4 = index_4 - 2u;
    } while ((index_4 & 0x8000u) == 0u);
}

ROUTINE(prepare_scene) {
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
    g->y = 0x0020u;
    load_graphics_set(g);
    task_yield(g);
}

ROUTINE(load_scene) {
    clear_spawn_flags(g);
    load_stage_full_health(g);
    set_ram8(g, WRAM_WEAPON_BAR_STATE, 4u);
    set_ram8(g, WRAM_HEALTH_BAR_STATE, 4u);
    task_yield(g);
    set_obj16(g, 0xD6u, ram16(g, WRAM_CAMERA_Y));
    set_ram16(g, WRAM_CAMERA_Y, ram16(g, WRAM_CAMERA_Y) - 0x0100u);
    set_ram16(g, WRAM_CAMERA_LAST_Y, obj16(g, 0xD6u) - 0x0120u);
}

ROUTINE(load_hunter_base_scene) {
    set_ram8(g, WRAM_STAGE, 0u);
    set_ram8(g, WRAM_CHECKPOINT, 3u);
    prepare_scene(g);
    g->y = 0x000Au;
    load_graphics_set(g);
    task_yield(g);
    load_scene(g);
}

ROUTINE(load_doppler_lab_scene) {
    set_ram8(g, WRAM_STAGE, 0x0Cu);
    set_ram8(g, WRAM_CHECKPOINT, 7u);
    prepare_scene(g);
    g->y = 0x000Au;
    load_graphics_set(g);
    task_yield(g);
    load_scene(g);
}
