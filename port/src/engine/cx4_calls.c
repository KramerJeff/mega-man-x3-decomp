#include "engine/hardware.h"

#define CX4_BUSY 0x40u
#define HALF_TEXT 8u
#define ROM_TEXT_BYTES 0x10u
#define IS_OTHER_ROM_MODE (WRAM_FADE_PALETTE + 0x0Fu)
#define FIRST_ROM_TEXT (WRAM_FADE_PALETTE + 0x10u)
#define SECOND_ROM_TEXT (WRAM_FADE_PALETTE + 0x20u)

static void wait_for_cx4(Game *g) {
    while ((reg_read8(g, CX4_STATUS) & CX4_BUSY) != 0u) {
        wait_a_little(g);
    }
}

static void hold_nmi(Game *g) {
    reg_write8(g, NMITIMEN, ram8(g, WRAM_NMITIMEN) & PAD_READ_ON);
}

static void allow_nmi(Game *g) {
    reg_write8(g, NMITIMEN, ram8(g, WRAM_NMITIMEN));
}

static void choose_page(Game *g) {
    reg_write8(g, CX4_PAGE, (uint8_t)g->a);
    reg_write8(g, CX4_PAGE + 1u, 0u);
}

static void load_page(Game *g) {
    choose_page(g);
    reg_write8(g, CX4_CACHE_PAGE, (uint8_t)g->x);
    wait_for_cx4(g);
}

static void run_program(Game *g) {
    reg_write8(g, CX4_RUN, (uint8_t)g->y);
    wait_for_cx4(g);
}

ROUTINE(cx4_load_and_run) {
    wait_for_cx4(g);
    hold_nmi(g);
    load_page(g);
    run_program(g);
    allow_nmi(g);
}

ROUTINE(cx4_run) {
    wait_for_cx4(g);
    choose_page(g);
    hold_nmi(g);
    run_program(g);
    allow_nmi(g);
}

ROUTINE(cx4_load_page) {
    wait_for_cx4(g);
    hold_nmi(g);
    load_page(g);
    allow_nmi(g);
}

ROUTINE(cx4_start_dma) {
    wait_for_cx4(g);
    hold_nmi(g);
    reg_write8(g, CX4_COPY_START, (uint8_t)g->a);
    wait_for_cx4(g);
    allow_nmi(g);
}

ROUTINE(cx4_run_last_page) {
    cx4_run_last_page_body(g);
}

ROUTINE(cx4_load_page_no_guard) {
    wait_for_cx4(g);
    load_page(g);
}

ROUTINE(cx4_run_no_guard) {
    wait_for_cx4(g);
    choose_page(g);
    run_program(g);
}

ROUTINE(cx4_run_last_page_body) {
    wait_for_cx4(g);
    hold_nmi(g);
    reg_write8(g, CX4_RUN, (uint8_t)g->a);
    wait_for_cx4(g);
    allow_nmi(g);
}

ROUTINE(cx4_copy_stubs) {
    uint16_t index = 0x014Eu;
    do {
        set_ram8(g, 0x26A0u + index, rom8(g, RELEASE_CAUGHT_UNUSED_RETURN + 19u + index));
        index = index - 1u;
    } while ((index & 0x8000u) == 0u);
}

static bool read_rom_text(Game *g, uint32_t copy) {
    bool is_right = true;
    for (uint32_t i = 0u; i < HALF_TEXT; i++) {
        set_ram8(g, copy + i, rom8(g, BOOT_CX4_FADE_PALETTE + i));
        set_ram8(g, copy + HALF_TEXT + i, rom8(g, BOOT_CX4_FADE_PALETTE_2 + i));
    }
    for (uint32_t i = 0u; i < ROM_TEXT_BYTES; i++) {
        is_right = is_right && ram8(g, copy + i) == rom8(g, BOOT_CX4_DATA + i);
    }
    return is_right;
}

static void choose_rom_mode(Game *g) {
    set_ram8(g, IS_OTHER_ROM_MODE, 0u);
    reg_write8(g, CX4_ROM_MODE, 0u);
    if (!read_rom_text(g, FIRST_ROM_TEXT)) {
        reg_write8(g, CX4_ROM_MODE, 1u);
        set_ram8(g, IS_OTHER_ROM_MODE, read_rom_text(g, SECOND_ROM_TEXT) ? 1u : 0u);
    }
}

ROUTINE(boot_cx4) {
    g->x = 1u;
    g->y = 2u;
    fade_in_step(g);
    cx4_setup(g);
    choose_rom_mode(g);
    run_cx4_self_test(g);
    g->x = 1u;
    g->y = 1u;
    fade_out_step(g);
    clear_screen(g);
    task_yield(g);
}
