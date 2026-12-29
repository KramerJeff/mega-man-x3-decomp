#include "game/common.h"

#define BOSS_PAGE 0x0D18u
#define SCENE_COUNT 0x35u
#define INTRO_STAGE 0x0D3Eu
#define INTRO_BOSS_STEP 0x00D4u

static void next_intro_step(Game *g, uint8_t step) {
    set_ram8(g, WRAM_PLAY_SUB_SUB_STEP, step);
}

static bool fade_grey(Game *g) {
    uint8_t level = obj8(g, SCENE_COUNT);
    set_a8(g, level);
    if ((level & 0x80u) != 0u) {
        return false;
    }
    boss_intro_set_flash(g);
    bump_obj8(g, SCENE_COUNT, -1);
    return true;
}

ROUTINE(boss_intro_load) {
    add_obj8(g, OBJ_ACTIVE, 1);
    add_ram8(g, 0x0D58u, 1);
    uint16_t own_page = g->dp;
    g->dp = 0u;
    prepare_scene(g);
    set_ram8(g, WRAM_HEALTH_BAR_STATE, 4u);
    set_ram8(g, WRAM_WEAPON_BAR_STATE, 4u);
    set_ram8(g, WRAM_BOSS_BAR_STATE, 4u);
    set_ram8(g, WRAM_PLAYER_HEALTH, 4u);
    uint8_t index = 2u;
    do {
        set_ram8(g, 0x1CD90u + index, near8(g, index + 0xCBu));
        index = index - 1u;
    } while ((index & 0x80u) == 0u);
    g->y = 0x0038u;
    load_graphics_set(g);
    task_yield(g);
    g->y = 0x0036u;
    load_graphics_set(g);
    task_yield(g);
    g->y = 0x00DEu;
    load_graphics_set(g);
    task_yield(g);
    g->y = 0x0020u;
    load_graphics_set(g);
    uint16_t slot = g->x;
    task_yield(g);
    set_ram8(g, 0x0D3Eu, ram8(g, WRAM_STAGE));
    set_ram8(g, WRAM_SECTION_DATA, ram8(g, WRAM_STAGE) - 1u);
    set_ram8(g, WRAM_STAGE, 0x0Fu);
    start_load_section_sprites(g);
    do {
        task_yield(g);
    } while (ram8(g, WRAM_GAME_SUB_STEP + 6u) != 0u);
    g->x = slot;
    g->y = 0x007Eu;
    load_palette_set(g);
    g->y = 0x000Eu;
    load_palette_set(g);
    g->y = 0x01F6u;
    load_palette_set(g);
    set_ram8(g, WRAM_MAIN_LAYERS, 0x17u);
    g->dp = own_page;
    g->dp = 0u;
    g->dp = 0x0D18u;
    set_a8(g, 0x20u);
    g->x = (uint8_t)g->x;
    g->y = (uint8_t)g->y;
    sound_play_song_long(g);
    set_obj8(g, 0x35u, 0u);
    set_ram8(g, WRAM_PLAY_SUB_SUB_STEP, 2u);
}

ROUTINE(boss_intro_brighten) {
    if (obj8(g, 0x35u) < 0x20u) {
        set_ram8(g, WRAM_BRIGHTNESS, obj8(g, 0x35u) >> 1);
        add_obj8(g, 0x35u, 1);
        return;
    }
    set_obj8(g, 0x35u, 0x18u);
    set_obj8(g, OBJ_PROBE_X, 0x6Fu);
    set_obj8(g, OBJ_PROBE_Y, 0u);
    set_ram8(g, 0u, 3u);
    set_ram8(g, 1u, 5u);
    spawn_boss_intro_pieces(g);
    set_ram8(g, WRAM_PLAY_SUB_SUB_STEP, 4u);
}

ROUTINE(boss_intro_spawn_pieces) {
    add_obj8(g, 0x35u, -1);
    if (obj8(g, 0x35u) != 0u) {
        if (obj8(g, 0x35u) == 4u) {
            set_ram8(g, 0u, 5u);
            set_ram8(g, 1u, 9u);
            spawn_boss_intro_pieces(g);
        }
        return;
    }
    uint8_t own_bank = g->db;
    copy_bytes(g, 0x000000u + 0x08D1u, 0x060000u + (uint16_t)BOSS_INTRO_SPAWN_PIECES_DATA, 7u);
    g->db = 0u;
    g->db = own_bank;
    g->y = 0x00D8u;
    boss_intro_build_window(g);
    set_obj8(g, 0x35u, 0x60u);
    set_ram8(g, WRAM_PLAY_SUB_SUB_STEP, 6u);
}

ROUTINE(boss_intro_open_window) {
    add_obj8(g, 0x35u, -1);
    if (obj8(g, 0x35u) != 0u) {
        boss_intro_build_window(g);
        return;
    }
    set_ram8(g, WRAM_MAIN_LAYERS, 0x17u);
    set_ram8(g, WRAM_COLOUR_SELECT, 0u);
    set_ram8(g, WRAM_COLOUR_MATH, 0x3Fu);
    set_obj8(g, 0x35u, 0x1Fu);
    boss_intro_set_flash(g);
    load_boss_intro_first_palette(g);
    g->dp = 0u;
    clear_hdma(g);
    g->y = 0x00C8u;
    load_graphics_set(g);
    task_yield(g);
    g->dp = 0x0D18u;
    set_a8(g, 0u);
    play_boss_intro_flash_sound(g);
    set_ram8(g, WRAM_PLAY_SUB_SUB_STEP, 8u);
}

ROUTINE(boss_intro_fade_flash) {
    if ((obj8(g, 0x35u) & 0x80u) == 0u) {
        boss_intro_set_flash(g);
        add_obj8(g, 0x35u, -1);
        return;
    }
    set_obj8(g, 0x35u, 0x30u);
    set_obj8(g, 0x35u, 0xFFu);
    set_ram8(g, WRAM_PLAY_SUB_SUB_STEP, 0x0Au);
}

ROUTINE(boss_intro_second_flash) {
    uint16_t second = g->y;
    add_obj8(g, 0x35u, -1);
    uint8_t index = 0u;
    if (obj8(g, 0x35u) == 0u) {
        set_ram8(g, WRAM_COLOUR_MATH, 0x3Fu);
        set_obj8(g, 0x35u, 0x1Fu);
        boss_intro_set_flash(g);
        load_boss_intro_second_palette(g);
        uint16_t second_2 = g->y;
        set_a8(g, 1u);
        play_boss_intro_flash_sound(g);
        set_ram8(g, WRAM_PLAY_SUB_SUB_STEP, 0x0Cu);
        index = second_2;
    } else if (obj8(g, 0x35u) != 0x18u) {
        index = (uint8_t)g->y;
    } else {
        set_ram8(g, 0u, 0u);
        set_ram8(g, 1u, 3u);
        spawn_boss_intro_pieces(g);
        play_sound_centred(g, 0x2Bu);
        index = second;
    }
    g->y = index;
}

ROUTINE(boss_intro_fade_second_flash) {
    if (!fade_grey(g)) {
        set_a8(g, 0x0Eu);
        next_intro_step(g, 0x0Eu);
    }
}

ROUTINE(boss_intro_boss) {
    switch (ram8(g, WRAM_PLAY_SUB_SUB_STEP + 1u)) {
    case 0u: boss_intro_boss_start(g); break;
    case 2u: boss_intro_boss_appear(g); break;
    case 4u: boss_intro_boss_pose(g); break;
    case 6u: boss_intro_show_name(g); break;
    default: break;
    }
}

ROUTINE(boss_intro_boss_start) {
    set_obj8(g, OBJ_TILE_BASE, 0u);
    set_obj8(g, OBJ_GROUP, 0xFFu);
    set_obj8(g, OBJ_ATTR, 0x39u);
    set_obj8(g, OBJ_SPRITE_SET, rom8(g, BOSS_INTRO_BOSS_START_DATA_2 + ram8(g, WRAM_SECTION_DATA)));
    set_obj16(g, OBJ_TILE_SET, rom16(g, BOSS_INTRO_BOSS_START_DATA + (uint8_t)(ram8(g, WRAM_SECTION_DATA) << 1)));
    set_obj16(g, OBJ_SPAWN_FLAG, rom16(g, BOSS_INTRO_BOSS_START_DATA_3 + (uint8_t)(ram8(g, WRAM_SECTION_DATA) << 1)));
    set_obj16(g, OBJ_X, 0x0080u);
    set_obj16(g, OBJ_Y, 0x0070u);
    g->a = mem8(g, 0x060000u + (uint32_t)obj16(g, OBJ_SPAWN_FLAG)) & 0x3Fu;
    set_anim(g);
    uint8_t index = 0u;
    if ((obj8(g, OBJ_TILE_SET) | obj8(g, OBJ_TILE_SET + 1u)) == 0u) {
        index = (uint8_t)g->y;
    } else {
        load_frame_tiles(g);
        index = (uint8_t)g->y;
    }
    set_obj8(g, OBJ_LAYER, 2u);
    set_ram8(g, WRAM_MAIN_LAYERS, 0x17u);
    set_ram8(g, WRAM_COLOUR_SELECT, 0u);
    set_ram8(g, WRAM_COLOUR_MATH, 0x90u);
    set_obj8(g, 0x35u, 0x1Fu);
    boss_intro_set_flash(g);
    set_ram8(g, WRAM_PLAY_SUB_SUB_STEP + 1u, 2u);
    if (ram8(g, WRAM_SECTION_DATA) == 0u) {
        spawn_boss_intro_effect(g);
    }
    g->y = index;
}

ROUTINE(boss_intro_boss_appear) {
    if (!fade_grey(g)) {
        set_ram8(g, WRAM_COLOUR_MATH, 0x3Fu);
        set_a8(g, 4u);
        set_ram8(g, INTRO_BOSS_STEP, 4u);
    }
    draw_on_screen(g);
}

ROUTINE(boss_intro_boss_pose) {
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        add_obj16(g, OBJ_SPAWN_FLAG, 1);
        if ((mem8(g, 0x060000u + (uint32_t)obj16(g, OBJ_SPAWN_FLAG)) & 0x80u) != 0u) {
            set_obj8(g, 0x35u, 0x14u);
            set_ram8(g, WRAM_PLAY_SUB_SUB_STEP + 1u, 6u);
            draw_on_screen(g);
            return;
        }
        start_anim(g, mem8(g, 0x060000u + (uint32_t)obj16(g, OBJ_SPAWN_FLAG)) & 0x3Fu);
        index = (uint8_t)g->y;
    }
    draw_on_screen(g);
    g->y = index;
    step_anim(g);
    uint8_t index_2 = 0u;
    if ((obj8(g, OBJ_TILE_SET) | obj8(g, OBJ_TILE_SET + 1u)) == 0u) {
        index_2 = (uint8_t)g->y;
    } else {
        load_frame_tiles(g);
        index_2 = (uint8_t)g->y;
    }
    g->y = index_2;
}

ROUTINE(boss_intro_show_name) {
    add_obj8(g, 0x35u, -1);
    uint8_t index = 0u;
    if (obj8(g, 0x35u) != 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, 0x35u, 0x1Fu);
        boss_intro_set_flash(g);
        set_ram8(g, WRAM_MAIN_LAYERS, 0x15u);
        uint8_t value = obj8(g, OBJ_DAMAGE) + 0x37u;
        g->dp = 0u;
        set_a8(g, value);
        draw_text(g);
        g->y = 0x0036u;
        load_graphics_set(g);
        uint16_t second = g->y;
        task_yield(g);
        g->dp = 0x0D18u;
        play_sound_centred(g, 0x60u);
        set_ram8(g, WRAM_PLAY_SUB_SUB_STEP, 0x10u);
        index = second;
    }
    draw_on_screen(g);
    g->y = index;
}

ROUTINE(boss_intro_fade_name_flash) {
    if (!fade_grey(g)) {
        set_obj8(g, SCENE_COUNT, 0x5Au);
        set_a8(g, 0x12u);
        next_intro_step(g, 0x12u);
    }
    draw_on_screen(g);
}

ROUTINE(boss_intro_end) {
    bump_obj8(g, SCENE_COUNT, -1);
    if (obj8(g, SCENE_COUNT) == 0u) {
        g->y = 4u;
        sound_fade_out(g);
        g->dp = 0u;
        fade_out(g);
        g->dp = BOSS_PAGE;
        set_a8(g, ram8(g, INTRO_STAGE));
        set_ram8(g, WRAM_STAGE, (uint8_t)g->a);
        set_ram8(g, WRAM_PLAY_SUB_STEP, 4u);
        set_ram8(g, WRAM_PLAY_SUB_SUB_STEP, 0u);
        set_ram8(g, INTRO_BOSS_STEP, 0u);
        set_ram8(g, INTRO_BOSS_STEP + 1u, 0u);
    }
    draw_on_screen(g);
}
