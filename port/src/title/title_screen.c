#include "title/common.h"

#define IRQ_VECTOR 0x1FF8u
#define IRQ_IDLE_IN_RAM 0x23C0u
#define NMI_AND_JOYPAD 0x81u
#define LOGO_LAYERS_FIRST 0x0A18u
#define LOGO_LAYERS_END 0x0A58u
#define LOGO_ACTIVE 0x00u
#define LOGO_INDEX 0x01u
#define LOGO_X_SUB 0x02u
#define LOGO_X 0x03u
#define LOGO_X_HIGH 0x04u
#define LOGO_Y_SUB 0x05u
#define LOGO_Y 0x06u
#define LOGO_Y_HIGH 0x07u
#define LOGO_STATE 0x08u
#define LOGO_Y_SPEED 0x09u
#define LOGO_X_SPEED 0x0Cu
#define LOGO_TIMER 0x0Fu
#define LOGO_PALETTE 0x10u
#define LOGO_FADE 0x11u
#define LOGO_REPEATS 0x13u

ROUTINE(run_title_screen) {
    run_wireframe_logo(g);
}

ROUTINE(move_logo_layers) {
    uint16_t page = g->dp;
    for (g->dp = LOGO_LAYERS_FIRST; g->dp != LOGO_LAYERS_END; g->dp = (uint16_t)(g->dp + 0x20u)) {
        if (obj8(g, LOGO_ACTIVE) != 0u) {
            uint8_t slot;
            run_logo_layer(g);
            slot = (uint8_t)(obj8(g, LOGO_INDEX) << 3);
            g->x = slot;
            set_ram8(g, WRAM_PLAYER_STATE + slot, obj8(g, LOGO_X));
            set_ram8(g, WRAM_PLAYER_SUB_STATE + slot, obj8(g, LOGO_X_HIGH));
            set_ram8(g, WRAM_PLAYER_X + slot, obj8(g, LOGO_Y));
            set_ram8(g, WRAM_PLAYER_X + 1u + slot, obj8(g, LOGO_Y_HIGH));
        }
    }
    g->a = LOGO_LAYERS_END;
    g->dp = page;
}

ROUTINE(run_logo_layer) {
    g->x = (uint8_t)(obj8(g, LOGO_INDEX) * 2u);
    if (g->x <= 2u) {
        logo_layer_run_state(g);
    }
}

ROUTINE(logo_layer_run_state) {
    g->x = (uint8_t)(obj8(g, LOGO_STATE) * 2u);
    switch (g->x) {
    case 0x00u: logo_layer_fade_start(g); break;
    case 0x02u:
    case 0x0Au: logo_layer_wait(g); break;
    case 0x04u:
    case 0x0Cu: logo_layer_move_start(g); break;
    case 0x06u: logo_layer_move(g); break;
    case 0x08u: logo_layer_fade_back(g); break;
    case 0x0Eu: logo_layer_repeat(g); break;
    default: break;
    }
}

static void next_layer_state(Game *g) {
    set_obj8(g, LOGO_STATE, (uint8_t)(obj8(g, LOGO_STATE) + 1u));
}

static void fade_layer(Game *g, uint8_t amount) {
    set_ram8(g, WRAM_FADE_PALETTE_INDEX, obj8(g, LOGO_PALETTE));
    set_a8(g, amount);
    g->y = 0x20u;
    fade_palette_long(g);
}

ROUTINE(logo_layer_fade_start) {
    set_logo_start(g);
    set_obj8(g, LOGO_REPEATS, 4u);
    g->x = obj8(g, LOGO_INDEX);
    set_obj8(g, LOGO_TIMER, rom8(g, LOGO_LAYER_FADE_START_DATA + g->x));
    set_obj8(g, LOGO_PALETTE, rom8(g, LOGO_LAYER_FADE_START_DATA_2 + g->x));
    set_a8(g, obj8(g, LOGO_INDEX));
    if ((uint8_t)g->a == 0u) {
        set_a8(g, 2u);
        g->y = 0x20u;
        save_fade_palette(g);
    }
    fade_layer(g, 0x1Fu);
    next_layer_state(g);
}

ROUTINE(logo_layer_wait) {
    set_obj8(g, LOGO_TIMER, (uint8_t)(obj8(g, LOGO_TIMER) - 1u));
    if (obj8(g, LOGO_TIMER) == 0u) {
        next_layer_state(g);
    }
}

ROUTINE(logo_layer_move_start) {
    set_obj8(g, LOGO_FADE, 0x1Fu);
    set_logo_start(g);
    set_obj8(g, LOGO_X_SUB, 0u);
    set_obj8(g, LOGO_Y_SUB, 0u);
    set_obj16(g, LOGO_X_SPEED, 0x03CFu);
    set_obj8(g, LOGO_X_SPEED + 2u, 0u);
    set_obj16(g, LOGO_Y_SPEED, 0xF983u);
    set_obj8(g, LOGO_Y_SPEED + 2u, 0xFFu);
    set_a8(g, 0xFFu);
    next_layer_state(g);
}

static uint32_t layer24(const Game *g, uint32_t field) {
    return obj16(g, field) | ((uint32_t)obj8(g, field + 2u) << 16);
}

static void add_layer24(Game *g, uint32_t field, uint32_t amount) {
    uint32_t sum = layer24(g, field) + amount;
    set_obj16(g, field, (uint16_t)sum);
    set_obj8(g, field + 2u, (uint8_t)(sum >> 16));
}

ROUTINE(logo_layer_move) {
    uint8_t fade;
    fade_layer(g, obj8(g, LOGO_FADE));
    fade = (uint8_t)(obj8(g, LOGO_FADE) - 2u);
    set_obj8(g, LOGO_FADE, (fade & 0x80u) != 0u ? 0u : fade);
    if ((obj8(g, LOGO_Y_SPEED + 2u) & 0x80u) != 0u) {
        add_layer24(g, LOGO_X_SUB, layer24(g, LOGO_X_SPEED));
        add_layer24(g, LOGO_Y_SUB, layer24(g, LOGO_Y_SPEED));
        add_layer24(g, LOGO_Y_SPEED, 0x50u);
        set_a8(g, obj8(g, LOGO_Y_SPEED + 2u));
        return;
    }
    set_obj8(g, LOGO_REPEATS, (uint8_t)(obj8(g, LOGO_REPEATS) - 1u));
    if (obj8(g, LOGO_REPEATS) != 0u) {
        next_layer_state(g);
    } else {
        set_obj8(g, LOGO_ACTIVE, 0u);
    }
}

ROUTINE(logo_layer_fade_back) {
    fade_layer(g, obj8(g, LOGO_FADE));
    set_obj8(g, LOGO_FADE, (uint8_t)(obj8(g, LOGO_FADE) + 3u));
    set_a8(g, obj8(g, LOGO_FADE));
    if (obj8(g, LOGO_FADE) >= 0x20u) {
        set_a8(g, 2u);
        set_obj8(g, LOGO_STATE, 2u);
    }
}

ROUTINE(logo_layer_repeat) {
    set_a8(g, 3u);
    set_obj8(g, LOGO_STATE, 3u);
}

ROUTINE(reset_logo_scroll_long) {
    reset_logo_scroll(g);
}

ROUTINE(reset_logo_scroll) {
    static const uint32_t cleared[] = {
        WRAM_PLAYER_ACTIVE, WRAM_PLAYER_SUB_STATE, WRAM_PLAYER_X_SUB, WRAM_PLAYER_X + 1u,
        WRAM_PLAYER_Y, 0x09E2u, 0x09E4u, WRAM_PLAYER_VISIBLE, 0x09E8u, WRAM_PLAYER_LAYER,
        WRAM_PLAYER_ANIM_STEP, WRAM_PLAYER_SPRITE_SET,
    };
    unsigned i;
    for (i = 0u; i < sizeof cleared / sizeof cleared[0]; i++) {
        set_ram16(g, cleared[i], 0u);
    }
}

ROUTINE(set_logo_start) {
    set_obj16(g, LOGO_X, 0xFFB1u);
    set_obj16(g, LOGO_Y, 0x0047u);
    g->a = 0x0047u;
}

ROUTINE(copy_logo_scroll_long) {
    copy_logo_scroll(g);
}

ROUTINE(copy_logo_scroll) {
    set_ram16(g, WRAM_BG1_X, ram16(g, WRAM_PLAYER_STATE));
    set_ram16(g, WRAM_BG1_Y, ram16(g, WRAM_PLAYER_X));
    set_ram16(g, WRAM_BG2_X, ram16(g, WRAM_PLAYER_Y + 1u));
    set_ram16(g, WRAM_BG2_Y, ram16(g, 0x09E5u));
    set_ram16(g, WRAM_BG3_X, ram16(g, WRAM_PLAYER_ATTR));
    g->a = ram16(g, WRAM_PLAYER_ANIM_STEP + 1u);
    set_ram16(g, WRAM_BG3_Y, g->a);
}

ROUTINE(check_intro_skip) {
    wait_frames(g, 1u);
    if ((obj8(g, PAD_PRESSED_HIGH) & PAD_START) != 0u) {
        leave_attract_mode(g);
        stop_split_screen(g);
        restart_title_state(g, 2u);
        run_screens_for_ever(g);
    }
}

ROUTINE(stop_split_screen_long) {
    stop_split_screen(g);
}

ROUTINE(stop_split_screen) {
    set_ram16(g, IRQ_VECTOR, IRQ_IDLE_IN_RAM);
    g->a = IRQ_IDLE_IN_RAM;
    set_a8(g, NMI_AND_JOYPAD);
    set_ram8(g, WRAM_NMITIMEN, NMI_AND_JOYPAD);
    nmi_on(g);
}

ROUTINE(run_attract_mode) {
    switch (obj8(g, 0x39u)) {
    case 0u: attract_mode_start(g); break;
    case 2u: attract_mode_opening(g); break;
    case 4u: run_title_logo(g); break;
    case 6u: run_demo(g); break;
    default: break;
    }
    if (obj8(g, 0x39u) == 0u || (obj8(g, 0xADu) & 0x10u) == 0u) {
        return;
    }
    set_ram8(g, WRAM_PROGRESS_FLAGS, ram8(g, WRAM_PROGRESS_FLAGS) & 0xFEu);
    leave_attract_mode(g);
}

ROUTINE(leave_attract_mode) {
    set_a8(g, 0xF1u);
    sound_queue(g);
    set_obj8(g, 0x38u, 2u);
    set_obj8(g, 0x39u, 0u);
    set_obj8(g, 0x3Au, 0u);
    set_obj8(g, 0x3Bu, 0u);
    set_obj8(g, 0x3Cu, 0u);
}

ROUTINE(attract_mode_start) {
    set_obj8(g, 0x39u, 2u);
    set_obj8(g, 0xD6u, 0x3Cu);
    set_ram8(g, WRAM_NMI_MODE, 0u);
    set_obj8(g, 0xC4u, 0u);
    set_obj8(g, 0xC4u, 0u);
    g->x = 0u;
    clear_tilemap(g);
    g->x = 1u;
    clear_tilemap(g);
    reset_display(g);
    clear_objects(g);
    clear_hdma(g);
    clear_screen(g);
}

ROUTINE(attract_mode_opening) {
    run_opening(g);
}

ROUTINE(run_title_logo) {
    switch (obj8(g, 0x3Au)) {
    case 0u: title_logo_load(g); break;
    case 2u: title_logo_move(g); break;
    case 4u: title_logo_pick_demo(g); break;
    default: break;
    }
}

ROUTINE(title_logo_load) {
    screen_off(g);
    set_obj8(g, 0x3Au, 2u);
    set_obj8(g, 0xD6u, 0xFFu);
    set_ram8(g, WRAM_STAGE, 0x11u);
    set_ram8(g, WRAM_SECTION_DATA, 0u);
    start_load_section_sprites(g);
    do {
        task_yield(g);
    } while (ram8(g, WRAM_GAME_SUB_STEP + 6u) != 0u);
    g->y = 0x0046u;
    load_graphics_set(g);
    g->y = 0x00CCu;
    load_palette_set(g);
    task_yield(g);
    set_ram8(g, WRAM_MAIN_LAYERS, 0x13u);
    set_ram8(g, WRAM_SUB_LAYERS, 0x12u);
    set_ram8(g, WRAM_COLOUR_MATH, 0x63u);
    set_ram8(g, WRAM_COLOUR_SELECT, 2u);
    reg_write8(g, BG1SC, 0x52u);
    reg_write8(g, BG2SC, 0x5Au);
    set_ram16(g, WRAM_BG1_X, 0u);
    set_ram16(g, WRAM_BG2_X, 0u);
    set_ram16(g, WRAM_BG1_Y, 0x0100u);
    set_ram16(g, WRAM_BG2_Y, 0x0100u);
    reset_logo_scroll(g);
    set_ram8(g, WRAM_PLAYER_X + 1u, 1u);
    set_ram8(g, WRAM_PLAYER_VISIBLE, 1u);
    check_intro_skip(g);
    load_title_graphics(g);
    set_a8(g, 0x1Cu);
    sound_play_song(g);
    nmi_off(g);
    set_wireframe_tilemap_long(g);
    clear_wireframe_picture_long(g);
    nmi_on(g);
    screen_on(g);
}

ROUTINE(title_logo_move) {
    set_ram8(g, WRAM_PLAYER_SHOT_BLOCKED + 4u, 0u);
    set_ram8(g, WRAM_PLAYER_SAVED_Y_SPEED, 1u);
    set_ram8(g, WRAM_PLAYER_SHOT_BLOCKED + 3u, 1u);
    set_ram8(g, WRAM_PLAYER_MAX_FALL_SPEED + 1u, 1u);
    set_ram8(g, WRAM_PLAYER_SHOT_BLOCKED + 11u, 0u);
    set_ram8(g, WRAM_PLAYER_FACING_WORD, 0u);
    uint8_t index = (uint8_t)g->y;
    for (;;) {
        g->y = index;
        move_logo_layers(g);
        uint16_t second = g->y;
        copy_logo_scroll(g);
        check_intro_skip(g);
        if ((ram8(g, WRAM_PLAYER_SHOT_BLOCKED + 3u) | ram8(g, WRAM_PLAYER_MAX_FALL_SPEED + 1u)) == 0u) {
            break;
        }
        index = second;
    }
    set_obj8(g, 0x38u, 4u);
    set_obj8(g, 0x39u, 0u);
    set_obj8(g, 0x3Au, 0u);
    set_obj8(g, 0x3Bu, 0u);
    set_obj8(g, 0x3Cu, 0u);
}

ROUTINE(title_logo_yield_then_pick_demo) {
    task_yield(g);
    title_logo_pick_demo(g);
}

ROUTINE(title_logo_pick_demo) {
    set_obj8(g, 0x39u, 6u);
    set_obj8(g, 0x3Au, 0u);
    sound_stop_all(g);
    fade_out(g);
    uint8_t own_bank = g->db;
    copy_bytes(g, 0x7F0000u + 0x8406u, 0x0C0000u + rom16(g, TITLE_LOGO_PICK_DEMO_DATA + (uint16_t)(ram8(g, 0xFFC7u) << 1)), (uint16_t)(rom16(g, TITLE_LOGO_PICK_DEMO_DATA_2 + (uint16_t)(ram8(g, 0xFFC7u) << 1)) + 1u));
    g->db = 0x7Fu;
    g->db = own_bank;
    uint8_t value = 0u;
    if ((uint8_t)(ram8(g, 0xFFC7u) + 1u) < 3u) {
        value = ram8(g, 0xFFC7u) + 1u;
    } else {
        value = 0u;
    }
    set_ram8(g, 0xFFC7u, value);
    set_ram8(g, WRAM_STAGE, ram8(g, 0x1840Bu));
    g->y = (uint8_t)((ram8(g, WRAM_STAGE) << 1) + 4u);
    load_graphics_set(g);
}

ROUTINE(load_demo_from_sram) {
    uint8_t own_bank = g->db;
    copy_bytes(g, 0x7F0000u + 0x8406u, 0x7F0000u + 0x8406u, 0x1C34u);
    g->db = 0x7Fu;
    g->db = own_bank;
    set_ram8(g, WRAM_STAGE, ram8(g, 0x1840Bu));
    g->y = (uint8_t)((ram8(g, WRAM_STAGE) << 1) + 4u);
    load_graphics_set(g);
}
