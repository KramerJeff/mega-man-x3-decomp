#include "title/common.h"

#define TASK_SLOT_4 (WRAM_TASKS + 0x40u)
#define VRAM_MODE_REGISTER 0x2115u
#define VRAM_ADDRESS_LOW 0x2116u
#define VRAM_ADDRESS_HIGH 0x2117u
#define VRAM_DATA_LOW 0x2118u
#define VRAM_DATA_HIGH 0x2119u
#define TILEMAP_BUFFER 0x10000u
#define UPLOAD_PALETTE_BITS 0x0000u

ROUTINE(run_title_menu) {
    switch (obj8(g, 0x39u)) {
    case 0u: title_menu_load(g); break;
    case 2u: title_menu_choose(g); break;
    case 4u: title_menu_shoot(g); break;
    default: break;
    }
}

ROUTINE(title_menu_load) {
    set_obj8(g, 0x39u, 2u);
    set_obj8(g, 0x3Cu, 0u);
    set_a8(g, 0x1Eu);
    task_stop_mask(g);
    fade_out(g);
    g->y = 2u;
    sound_fade_out(g);
    set_ram8(g, WRAM_NMI_MODE, 0u);
    g->x = 0u;
    clear_tilemap(g);
    g->x = 1u;
    clear_tilemap(g);
    set_display_defaults(g);
    reset_display(g);
    clear_objects(g);
    clear_hdma(g);
    clear_screen(g);
    set_ram8(g, WRAM_ARMOUR, 0u);
    set_ram8(g, WRAM_RIDE_ARMOURS_AND_CHIPS, 0u);
    clear_tile_tables(g);
    clear_maps(g);
    clear_block_map(g);
    g->x = 0x0010u;
    g->y = 0u;
    load_palette_set_at(g);
    g->y = 0x0012u;
    load_palette_set(g);
    g->x = 0x0030u;
    g->y = 0x0040u;
    load_palette_set_at(g);
    g->y = 0x0020u;
    load_graphics_set(g);
    task_yield(g);
    set_ram8(g, WRAM_STAGE, 0x11u);
    set_ram8(g, WRAM_SECTION_DATA, 0u);
    start_load_section_sprites(g);
    do {
        task_yield(g);
    } while (ram8(g, WRAM_GAME_SUB_STEP + 6u) != 0u);
    set_ram8(g, WRAM_PLAYER_STATE, 0u);
    set_ram8(g, WRAM_PLAYER_SHOT_FLAGS, ram8(g, WRAM_PLAYER_SHOT_FLAGS) | 0x10u);
    set_ram8(g, WRAM_STAGE, 0u);
    set_ram8(g, WRAM_CHECKPOINT, 0u);
    update_player(g);
    add_ram8(g, WRAM_PLAYER_VISIBLE, 1);
    set_ram8(g, WRAM_PLAYER_SUB_STATE, 0u);
    set_ram8(g, WRAM_PLAYER_STEP, 0u);
    set_ram8(g, WRAM_PLAYER_TERRAIN_TOUCH, 4u);
    set_ram8(g, WRAM_PLAYER_HEALTH, 0x1Eu);
    update_player(g);
    set_ram8(g, WRAM_PLAYER_FACING, 0x40u);
    set_ram8(g, WRAM_PLAYER_ATTR, 0x72u);
    set_ram8(g, WRAM_PLAYER_FLOOR_SNAP_OFF, 0u);
    set_ram16(g, WRAM_PLAYER_X, 0x0020u);
    set_ram16(g, WRAM_PLAYER_Y, 0x00A6u);
    set_ram16(g, WRAM_PLAYER_PAD_HELD, 0u);
    set_ram16(g, WRAM_PLAYER_PAD_HELD + 1u, 0u);
    set_ram16(g, WRAM_CAMERA_X, 0u);
    set_ram16(g, WRAM_CAMERA_Y, 0u);
    set_ram8(g, WRAM_HEALTH_BAR_STATE, 4u);
    set_ram8(g, WRAM_WEAPON_BAR_STATE, 4u);
    draw_all_sprites(g);
    set_ram8(g, WRAM_BAR_X, 0u);
    set_ram8(g, WRAM_BAR_SPRITE_COUNT, 0u);
    set_ram8(g, WRAM_HEALTH_BAR_STATE, 8u);
    set_a8(g, 4u);
    draw_text(g);
    set_a8(g, 0x10u);
    draw_text(g);
    screen_off(g);
    load_title_graphics(g);
    load_title_palette(g);
    set_ram8(g, WRAM_RIDE_ARMOUR_MISSILE_COUNT + 3u, 1u);
    set_ram8(g, WRAM_RIDE_ARMOUR_MISSILE_COUNT + 13u, 7u);
    set_ram8(g, WRAM_RIDE_ARMOUR_MISSILE_COUNT + 14u, 0u);
    uint8_t index = 4u;
    uint8_t index_2 = (uint8_t)g->y;
    for (;;) {
        uint16_t own_page = g->dp;
        g->y = index_2;
        update_enemies(g);
        draw_all_sprites(g);
        uint16_t second = g->y;
        task_yield(g);
        g->dp = own_page;
        index = index - 1u;
        if (index == 0u) {
            break;
        }
        index_2 = second;
    }
    set_ram8(g, WRAM_BRIGHTNESS, 0u);
    start_fade_in(g);
    set_obj8(g, 0x3Bu, 0xFFu);
}

ROUTINE(title_menu_choose) {
    uint8_t index = 0u;
    uint16_t own_page = 0u;
    uint8_t value = 0u;
    if ((obj8(g, 0xADu) & 8u) == 0u) {
        if ((obj8(g, 0xADu) & 0x24u) == 0u) {
            index = (uint8_t)g->y;
            if ((obj8(g, 0xADu) & 0x10u) != 0u) {
                set_obj8(g, 0x39u, 4u);
                set_obj8(g, 0x3Bu, 0x3Cu);
                set_ram8(g, WRAM_PLAYER_SHOT_LEVEL, 8u);
                g->y = index;
                return;
            }
            own_page = g->dp;
            g->y = index;
            update_enemies(g);
            g->dp = own_page;
            draw_all_sprites(g);
            random(g);
            add_obj8(g, 0x3Bu, -1);
            if (obj8(g, 0x3Bu) != 0u) {
                return;
            }
            set_obj8(g, 0x38u, 0u);
            set_obj8(g, 0x39u, 0u);
            set_obj8(g, 0x3Au, 0u);
            set_obj8(g, 0x3Bu, 0u);
            set_obj8(g, 0x3Cu, 0u);
            g->y = 4u;
            sound_fade_out(g);
            fade_out(g);
            return;
        }
        if ((uint8_t)(obj8(g, 0x3Cu) + 1u) != 3u) {
            value = obj8(g, 0x3Cu) + 1u;
        } else {
            value = 0u;
        }
    } else if ((int8_t)(obj8(g, 0x3Cu) - 1u) >= 0) {
        value = obj8(g, 0x3Cu) - 1u;
    } else {
        value = 2u;
    }
    set_obj8(g, 0x3Cu, value);
    set_ram8(g, WRAM_PLAYER_Y, rom8(g, TITLE_MENU_CHOOSE_PLAYER_Y + value));
    set_a8(g, obj8(g, 0x3Cu) + 0x10u);
    draw_text(g);
    uint16_t second = g->y;
    set_obj8(g, 0x3Bu, 0xF0u);
    play_sound_centred(g, 0x1Cu);
    index = second;
    if ((obj8(g, 0xADu) & 0x10u) != 0u) {
        set_obj8(g, 0x39u, 4u);
        set_obj8(g, 0x3Bu, 0x3Cu);
        set_ram8(g, WRAM_PLAYER_SHOT_LEVEL, 8u);
        g->y = index;
        return;
    }
    own_page = g->dp;
    g->y = index;
    update_enemies(g);
    g->dp = own_page;
    draw_all_sprites(g);
    random(g);
    add_obj8(g, 0x3Bu, -1);
    if (obj8(g, 0x3Bu) != 0u) {
        return;
    }
    set_obj8(g, 0x38u, 0u);
    set_obj8(g, 0x39u, 0u);
    set_obj8(g, 0x3Au, 0u);
    set_obj8(g, 0x3Bu, 0u);
    set_obj8(g, 0x3Cu, 0u);
    g->y = 4u;
    sound_fade_out(g);
    fade_out(g);
}

ROUTINE(title_menu_shoot) {
    uint16_t page;
    set_ram8(g, WRAM_PLAYER_TERRAIN_TOUCH, 4u);
    set_a8(g, 4u);
    update_player(g);
    page = g->dp;
    update_shots(g);
    update_effects(g);
    update_enemies(g);
    g->dp = page;
    draw_all_sprites(g);
    set_a8(g, obj8(g, SCENE_STEP));
    if (obj8(g, SCENE_STEP) != 0u) {
        set_obj8(g, SCENE_STEP, (uint8_t)(obj8(g, SCENE_STEP) - 1u));
        set_a8(g, ram8(g, PAD_PRESSED_HIGH));
        if ((g->a & PAD_START) != 0u) {
            set_obj8(g, SCENE_STEP, 0u);
        }
        return;
    }
    g->x = obj8(g, SCENE_STATE);
    if (g->x == 0u) {
        set_obj8(g, SCENE_STATE, (uint8_t)(obj8(g, SCENE_STATE) + 1u));
        start_fade_out(g);
        return;
    }
    set_a8(g, obj8(g, TASK_SLOT_4));
    if ((uint8_t)g->a != 0u) {
        return;
    }
    clear_player_and_slots(g);
    g->y = 2u;
    sound_fade_out(g);
    set_a8(g, (uint8_t)(obj8(g, SCENE_PHASE) * 2u));
    g->x = (uint8_t)g->a;
    switch (g->x) {
    case 0u: title_menu_new_game(g); break;
    case 2u: title_menu_password(g); break;
    case 4u: title_menu_options(g); break;
    default: break;
    }
}

ROUTINE(title_menu_new_game) {
    set_ram8(g, WRAM_PLAYER_STATE, 0u);
    set_ram8(g, WRAM_PLAYER_SUB_STATE, 0u);
    set_ram8(g, WRAM_PLAYER_STEP, 0u);
    set_obj8(g, 0xD0u, 0u);
    set_obj8(g, 0xD1u, 0u);
    set_obj8(g, 0xD2u, 0u);
    set_obj8(g, 0xD3u, 0u);
    uint8_t index = (uint8_t)g->y;
    for (;;) {
        g->y = index;
        switch (obj8(g, 0xD0u)) {
        case 0u: init_new_game(g); break;
        case 2u: run_play(g); break;
        default: break;
        }
        uint16_t second = g->y;
        task_yield(g);
        index = second;
    }
}

ROUTINE(title_menu_password) {
    g->x = 0u;
    clear_tilemap(g);
    g->x = 1u;
    clear_tilemap(g);
    reset_display(g);
    clear_objects(g);
    clear_hdma(g);
    clear_screen(g);
    run_password_entry(g);
    if (ram8(g, 0x1CFE0u) != 0u) {
        set_obj8(g, 0x39u, 0u);
        set_obj8(g, 0x3Au, 0u);
        set_obj8(g, 0x3Bu, 0u);
        set_obj8(g, 0x3Cu, 0u);
        return;
    }
    set_obj8(g, 0xD0u, 2u);
    set_obj8(g, 0xD1u, 0u);
    set_obj8(g, 0xD2u, 0u);
    uint8_t value = 2u;
    uint8_t index = (uint8_t)g->y;
    for (;;) {
        set_a8(g, value);
        g->y = index;
        switch (obj8(g, 0xD0u)) {
        case 0u: init_new_game(g); break;
        case 2u: run_play(g); break;
        default: break;
        }
        uint16_t second = g->y;
        task_yield(g);
        value = (uint8_t)g->a;
        index = second;
    }
}

ROUTINE(title_menu_options) {
    run_options_menu(g);
    set_obj8(g, 0x38u, 0u);
    set_obj8(g, 0x39u, 0u);
    set_obj8(g, 0x3Au, 0u);
    set_obj8(g, 0x3Bu, 0u);
    set_obj8(g, 0x3Cu, 0u);
    set_obj8(g, 0x38u, 2u);
}

ROUTINE(load_title_graphics) {
    load_title_palette(g);
    load_title_layers(g);
    task_yield(g);
}

ROUTINE(load_title_tilemap_long) {
    load_title_tilemap(g);
}

ROUTINE(load_title_palette) {
    g->y = 0x0012u;
    load_palette_set(g);
    task_yield(g);
    g->y = 0x0026u;
    load_graphics_set(g);
    task_yield(g);
    load_title_tilemap(g);
}

ROUTINE(load_title_tilemap) {
    g->y = 0x002Eu;
    load_palette_set(g);
    g->y = 0x0012u;
    queue_uploads(g);
    task_yield(g);
}

static void copy_layer(Game *g, uint8_t bits, uint16_t address) {
    set_a8(g, bits);
    g->y = address;
    copy_tilemap_to_vram(g);
}

ROUTINE(load_title_layers) {
    uint16_t tile;
    load_graphics(g, 0x28u);
    set_ram8(g, WRAM_VRAM_QUEUE_SIZE, (uint8_t)(ram8(g, WRAM_VRAM_QUEUE_SIZE) - 8u));
    nmi_off(g);
    copy_layer(g, 0x08u, 0x5000u);
    copy_layer(g, 0x0Cu, 0x5800u);
    reg_write8(g, VRAM_ADDRESS_LOW, 0u);
    reg_write8(g, VRAM_ADDRESS_HIGH, 0x38u);
    for (tile = 0x400u; tile != 0u; tile--) {
        reg_write8(g, VRAM_DATA_LOW, 0x20u);
        reg_write8(g, VRAM_DATA_HIGH, 0u);
    }
    g->x = 0u;
    nmi_on(g);
    load_graphics(g, 0x78u);
}

ROUTINE(copy_tilemap_to_vram) {
    uint16_t i;
    set_obj8(g, UPLOAD_PALETTE_BITS, (uint8_t)g->a);
    reg_write8(g, VRAM_MODE_REGISTER, 0x80u);
    reg_write16(g, VRAM_ADDRESS_LOW, g->y);
    for (i = 0u; i < 0x800u; i = (uint16_t)(i + 2u)) {
        reg_write8(g, VRAM_DATA_LOW, ram8(g, TILEMAP_BUFFER + i));
        reg_write8(g, VRAM_DATA_HIGH, (uint8_t)((ram8(g, TILEMAP_BUFFER + 1u + i) & 0xE3u) | obj8(g, UPLOAD_PALETTE_BITS)));
    }
    g->x = 0x800u;
    g->y = 0u;
}

ROUTINE(clear_player_and_slots) {
    int at;
    for (at = 0x10E; at >= 0; at -= 2) {
        set_ram16(g, WRAM_PLAYER_ACTIVE + (uint32_t)at, 0u);
    }
    g->x = 0xFEu;
}

static void clear_words(Game *g, uint32_t from, uint32_t size) {
    uint32_t at;
    for (at = 0u; at < size; at += 2u) {
        set_ram16(g, from + at, 0u);
    }
    g->x = 0xFEu;
}

ROUTINE(clear_block_map) {
    clear_words(g, WRAM_BLOCK_MAP, 0x7E00u);
    g->db = 0x06u;
}

ROUTINE(clear_maps) {
    clear_words(g, WRAM_MAP_FRONT, 0x400u);
    g->db = 0x06u;
}
