#include "engine/hardware.h"

#define TEST_MODE WRAM_PLAY_MODE
#define TEST_STEP WRAM_PLAY_STEP
#define TEST_RESULT 0x00D6u
#define TEST_NUMBER 0x00D8u
#define TEST_SHOWN 0x00DAu
#define TEST_ERRORS WRAM_SCENE_VARS
#define PAD_B 0x80u
#define ROM_PAGE_ADDRESS WRAM_FADE_PALETTE
#define ROUNDS_LEFT (WRAM_FADE_PALETTE + 3u)
#define CACHE_HALF (WRAM_FADE_PALETTE + 9u)
#define PAGE_NUMBER (WRAM_FADE_PALETTE + 10u)
#define PAGE_ENTRY (WRAM_FADE_PALETTE + 11u)
#define TEST_PAGE 0x0Eu
#define TEXT_TEST_HEAD 0x4Bu
#define TEXT_TEST_NAMES 0x4Cu
#define TEXT_OK_BYTES 6u
#define TEXT_BAD_BYTES 0x0Cu
#define TEXT_BAD_PLACE 8u
#define RESULT_VRAM 0x08F8u

enum {
    TEST_DATA_ROM,
    TEST_REGISTERS,
    TEST_RAM,
    TEST_ROM_CHECKSUM,
    TEST_PROGRAM_PAGES,
    TEST_SQUARES,
    TEST_FIXED_NUMBERS,
    TEST_TABLE_SUM
};

enum {
    MODE_START = 0,
    MODE_SHOWN = 2,
    MODE_QUIET = 4
};

static void show_text(Game *g, uint8_t text) {
    set_a8(g, text);
    draw_text_long(g);
}

static void wait_one_frame(Game *g) {
    set_a8(g, 1u);
    task_wait_long(g);
}

ROUTINE(run_cx4_self_test) {
    set_ram8(g, WRAM_PLAY_MODE, 0u);
    set_ram8(g, WRAM_PLAY_STEP, 0u);
    set_ram8(g, WRAM_PLAY_SUB_STEP, 0u);
    set_ram8(g, WRAM_PLAY_SUB_SUB_STEP + 5u, 0u);
    set_ram8(g, WRAM_PLAY_SUB_SUB_STEP + 7u, 0u);
    set_ram8(g, WRAM_PLAY_SUB_SUB_STEP + 3u, 0u);
    do {
        switch (ram8(g, WRAM_PLAY_MODE)) {
        case 0u: cx4_self_test_start(g); break;
        case 2u: cx4_self_test_shown(g); break;
        case 4u: cx4_self_test_quiet(g); break;
        default: break;
        }
        set_a8(g, 1u);
        task_wait_long(g);
    } while (ram8(g, WRAM_PLAY_SUB_SUB_STEP + 3u) == 0u);
    if ((ram8(g, WRAM_PLAY_SUB_SUB_STEP + 3u) & 0x80u) != 0u) {
        set_a8(g, 0x54u);
        draw_text_long(g);
        while ((((ram8(g, WRAM_PAD1_PRESSED) | ram8(g, WRAM_PAD1_PRESSED + 1u)) | ram8(g, WRAM_PAD2_PRESSED)) | ram8(g, WRAM_PAD2_PRESSED + 1u)) == 0u) {
            set_a8(g, 1u);
            task_wait_long(g);
        }
    }
    set_ram8(g, WRAM_PLAY_MODE, 0u);
    set_ram8(g, WRAM_PLAY_STEP, 0u);
    set_ram8(g, WRAM_PLAY_SUB_STEP, 0u);
    set_ram8(g, WRAM_PLAY_SUB_SUB_STEP, 0u);
    set_ram8(g, WRAM_PLAY_SUB_SUB_STEP + 1u, 0u);
    set_ram8(g, WRAM_PLAY_SUB_SUB_STEP + 2u, 0u);
    set_ram8(g, WRAM_PLAY_SUB_SUB_STEP + 5u, 0u);
    set_ram8(g, WRAM_PLAY_SUB_SUB_STEP + 7u, 0u);
    set_ram8(g, WRAM_PLAY_SUB_SUB_STEP + 3u, 0u);
}

ROUTINE(cx4_self_test_start) {
    for (uint32_t i = 0u; i < 9u; i++) {
        set_ram8(g, TEST_ERRORS + i, 0u);
    }
    if ((ram8(g, WRAM_PAD2_HELD + 1u) & PAD_B) != 0u) {
        add_ram8(g, TEST_SHOWN, 1);
        show_text(g, TEXT_TEST_HEAD);
        set_ram8(g, TEST_MODE, MODE_SHOWN);
    } else {
        set_ram8(g, TEST_MODE, MODE_QUIET);
    }
}

ROUTINE(cx4_self_test_shown) {
    switch (ram8(g, TEST_STEP)) {
    case 0x00u: cx4_test_data_rom(g); break;
    case 0x02u: cx4_test_registers(g); break;
    case 0x04u: cx4_test_ram(g); break;
    case 0x06u: cx4_test_rom_checksum(g); break;
    case 0x08u: cx4_test_program_pages(g); break;
    case 0x0Au: cx4_test_squares(g); break;
    case 0x0Cu: cx4_test_fixed_numbers(g); break;
    case 0x0Eu: cx4_test_table_sum(g); break;
    case 0x10u: cx4_test_data_rom(g); break;
    case 0x12u: cx4_self_test_result(g); break;
    default: break;
    }
}

ROUTINE(cx4_self_test_quiet) {
    switch (ram8(g, WRAM_PLAY_STEP)) {
    case 0u:
    case 0x0Au: cx4_test_data_rom(g); break;
    case 2u: cx4_test_registers(g); break;
    case 4u: cx4_test_ram(g); break;
    case 6u: cx4_test_fixed_numbers(g); break;
    case 8u: cx4_test_table_sum(g); break;
    case 0x0Cu: cx4_self_test_result(g); break;
    default: break;
    }
}

ROUTINE(cx4_self_test_result) {
    uint8_t result = 1u;
    if (ram8(g, TEST_SHOWN) != 0u) {
        result = 0xFFu;
    }
    for (uint32_t i = 0u; i < 8u; i++) {
        if (ram8(g, TEST_ERRORS + i) != 0u) {
            result = 0xFFu;
        }
    }
    set_ram8(g, TEST_RESULT, result);
}

ROUTINE(cx4_test_data_rom) {
    set_a8(g, 0u);
    cx4_self_test_show_name(g);
    cx4_self_test_nmi_off(g);
    if (reg_read8(g, 0x7F52u) != ram8(g, WRAM_FADE_PALETTE + 15u)) {
        add_ram8(g, WRAM_SCENE_VARS, 1);
    }
    uint16_t index = 3u;
    while ((rom16(g, CX4_TEST_DATA_ROM_DATA + index) & 0x8000u) == 0u) {
        if (rom8(g, CX4_TEST_DATA_ROM_DATA_2 + index) != near8(g, rom16(g, CX4_TEST_DATA_ROM_DATA + index))) {
            add_ram8(g, WRAM_SCENE_VARS, 1);
        }
        index = index + 3u;
    }
    cx4_self_test_nmi_on(g);
    add_ram8(g, WRAM_PLAY_STEP, 1);
    add_ram8(g, WRAM_PLAY_STEP, 1);
    set_ram8(g, WRAM_PLAY_SUB_SUB_STEP + 5u, 0u);
    uint8_t value = 0u;
    if (ram8(g, WRAM_SCENE_VARS + 0u) != 0u) {
        set_a8(g, ram8(g, WRAM_PLAY_SUB_SUB_STEP + 5u) + 0x4Cu);
        draw_text_long(g);
        value = 0x0Cu;
    } else {
        if (ram8(g, WRAM_PLAY_SUB_SUB_STEP + 7u) == 0u) {
            return;
        }
        value = 6u;
    }
    uint8_t index_2 = 0u;
    if (value != 6u) {
        index_2 = 8u;
    } else {
        index_2 = 0u;
    }
    set_ram8(g, WRAM_TILEMAP_QUEUE + 3u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), value);
    set_ram8(g, WRAM_TILEMAP_QUEUE + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), 0x80u);
    set_ram16(g, WRAM_TILEMAP_QUEUE + (uint8_t)(ram8(g, WRAM_TILEMAP_QUEUE_SIZE) + 1u), (ram8(g, WRAM_PLAY_SUB_SUB_STEP + 5u) << 6) + 0x08F8u);
    uint8_t index_3 = ram8(g, WRAM_TILEMAP_QUEUE_SIZE) + 4u;
    uint8_t index_4 = index_2;
    while (rom16(g, CX4_SELF_TEST_SHOW_NAME_DATA + index_4) != 0u) {
        set_ram16(g, WRAM_TILEMAP_QUEUE + index_3, rom16(g, CX4_SELF_TEST_SHOW_NAME_DATA + index_4));
        index_3 = index_3 + 2u;
        index_4 = index_4 + 2u;
    }
    set_ram8(g, WRAM_TILEMAP_QUEUE_SIZE, index_3);
}

static void begin_test(Game *g, uint8_t number) {
    set_a8(g, number);
    cx4_self_test_show_name(g);
    cx4_self_test_nmi_off(g);
}

static void show_result(Game *g, uint8_t number, uint8_t bytes, uint8_t from) {
    uint8_t to = ram8(g, WRAM_TILEMAP_QUEUE_SIZE);
    uint16_t letter;
    set_ram8(g, WRAM_TILEMAP_QUEUE + 3u + to, bytes);
    set_ram8(g, WRAM_TILEMAP_QUEUE + to, 0x80u);
    to++;
    set_ram16(g, WRAM_TILEMAP_QUEUE + to, (uint16_t)(number * 0x40u + RESULT_VRAM));
    to = (uint8_t)(to + 3u);
    while ((letter = rom16(g, CX4_SELF_TEST_SHOW_NAME_DATA + from)) != 0u) {
        set_ram16(g, WRAM_TILEMAP_QUEUE + to, letter);
        to = (uint8_t)(to + 2u);
        from = (uint8_t)(from + 2u);
    }
    set_ram8(g, WRAM_TILEMAP_QUEUE_SIZE, to);
}

static void end_test(Game *g, uint8_t number) {
    cx4_self_test_nmi_on(g);
    add_ram8(g, TEST_STEP, 2);
    set_ram8(g, TEST_NUMBER, number);
    if (ram8(g, TEST_ERRORS + number) != 0u) {
        show_text(g, (uint8_t)(number + TEXT_TEST_NAMES));
        show_result(g, number, TEXT_BAD_BYTES, TEXT_BAD_PLACE);
    } else if (ram8(g, TEST_SHOWN) != 0u) {
        show_result(g, number, TEXT_OK_BYTES, 0u);
    }
}

static void run_test_program(Game *g, uint8_t half, uint8_t entry) {
    set_a8(g, TEST_PAGE);
    g->x = half;
    g->y = entry;
    cx4_load_and_run(g);
}

static bool register_keeps(Game *g, uint32_t place, uint8_t value) {
    for (uint32_t i = 0u; i < 3u; i++) {
        reg_write8(g, place + i, value);
    }
    for (uint32_t i = 0u; i < 3u; i++) {
        if (reg_read8(g, place + i) != value) {
            return false;
        }
    }
    return true;
}

static bool do_registers_work(Game *g) {
    for (uint32_t at = 0u; at < 0x30u; at += 3u) {
        for (uint32_t value = 0u; value <= 0xFFu; value += 0x11u) {
            if (!register_keeps(g, CX4_REGISTERS + at, (uint8_t)value)) {
                return false;
            }
        }
    }
    return true;
}

ROUTINE(cx4_test_registers) {
    begin_test(g, TEST_REGISTERS);
    if (!do_registers_work(g)) {
        set_ram8(g, TEST_ERRORS + TEST_REGISTERS, 1u);
    }
    end_test(g, TEST_REGISTERS);
}

ROUTINE(cx4_test_ram) {
    begin_test(g, TEST_RAM);
    for (int32_t at = 0x0BFF; at >= 0; at--) {
        for (int32_t value = 0xFF; value >= 0; value -= 0x11) {
            reg_write8(g, CX4_RAM + (uint32_t)at, (uint8_t)value);
            if (reg_read8(g, CX4_RAM + (uint32_t)at) != (uint8_t)value) {
                set_ram8(g, TEST_ERRORS + TEST_RAM, 1u);
            }
        }
    }
    end_test(g, TEST_RAM);
}

ROUTINE(cx4_test_rom_checksum) {
    begin_test(g, TEST_ROM_CHECKSUM);
    cx4_sum_rom(g);
    end_test(g, TEST_ROM_CHECKSUM);
}

ROUTINE(cx4_test_program_pages) {
    begin_test(g, TEST_PROGRAM_PAGES);
    cx4_check_program_pages(g);
    end_test(g, TEST_PROGRAM_PAGES);
}

ROUTINE(cx4_test_squares) {
    begin_test(g, TEST_SQUARES);
    for (uint32_t left = 16u; left > 0u; left--) {
        uint8_t value = (uint8_t)((left - 1u) * 0x11u);
        for (uint32_t i = 0u; i < 3u; i++) {
            reg_write8(g, CX4_REGISTERS + i, value);
        }
        run_test_program(g, 0u, 0x54u);
        for (uint32_t i = 6u; i > 0u; i--) {
            if (reg_read8(g, CX4_REGISTERS + 2u + i) != rom8(g, CX4_TEST_SQUARES_DATA + (left - 1u) * 6u + i - 1u)) {
                set_ram8(g, TEST_ERRORS + TEST_SQUARES, 1u);
            }
        }
    }
    end_test(g, TEST_SQUARES);
}

ROUTINE(cx4_test_fixed_numbers) {
    begin_test(g, TEST_FIXED_NUMBERS);
    run_test_program(g, 0u, 0x5Cu);
    for (uint32_t i = 0u; i < 0x30u; i++) {
        if (reg_read8(g, CX4_RAM + i) != rom8(g, CX4_TEST_FIXED_NUMBERS_DATA + i)) {
            set_ram8(g, TEST_ERRORS + TEST_FIXED_NUMBERS, 1u);
        }
    }
    end_test(g, TEST_FIXED_NUMBERS);
}

ROUTINE(cx4_test_table_sum) {
    static const uint8_t SUM[] = {0x36u, 0x43u, 0x05u};
    begin_test(g, TEST_TABLE_SUM);
    run_test_program(g, 0u, 0x89u);
    for (uint32_t i = 0u; i < 3u; i++) {
        if (reg_read8(g, CX4_REGISTERS + i) != SUM[i]) {
            set_ram8(g, TEST_ERRORS + TEST_TABLE_SUM, 1u);
        }
    }
    end_test(g, TEST_TABLE_SUM);
}

ROUTINE(cx4_self_test_show_name) {
    uint8_t number = (uint8_t)g->a;
    set_ram8(g, TEST_NUMBER, number);
    if (ram8(g, TEST_SHOWN) != 0u) {
        show_text(g, (uint8_t)(number + TEXT_TEST_NAMES));
        wait_one_frame(g);
    }
}

ROUTINE(cx4_self_test_nmi_on) {
    set_ram8(g, WRAM_NMITIMEN, ram8(g, WRAM_NMITIMEN) | NMI_ON);
    nmi_on(g);
}

ROUTINE(cx4_self_test_nmi_off) {
    set_ram8(g, WRAM_NMITIMEN, ram8(g, WRAM_NMITIMEN) & (uint8_t)~NMI_ON);
    nmi_off(g);
}

ROUTINE(cx4_sum_rom) {
    reg_write8(g, 0x7F4Cu, 0u);
    set_ram8(g, WRAM_FADE_PALETTE + 9u, 0u);
    set_ram8(g, WRAM_FADE_PALETTE + 5u, 0u);
    set_ram8(g, WRAM_FADE_PALETTE + 6u, 0u);
    set_ram8(g, WRAM_FADE_PALETTE + 7u, 0u);
    set_ram8(g, WRAM_FADE_PALETTE + 8u, 0u);
    set_ram8(g, WRAM_FADE_PALETTE, 0u);
    set_ram8(g, WRAM_FADE_PALETTE + 1u, 0x80u);
    set_ram8(g, WRAM_FADE_PALETTE + 2u, 0u);
    set_ram8(g, WRAM_FADE_PALETTE + 3u, 0x40u);
    do {
        set_ram8(g, WRAM_FADE_PALETTE + 4u, 0x10u);
        uint8_t value = 0x10u;
        for (;;) {
            set_a8(g, value);
            cx4_copy_rom_page(g);
            set_a8(g, 0x0Eu);
            g->x = ram8(g, WRAM_FADE_PALETTE + 9u);
            g->y = 0x0040u;
            cx4_load_and_run(g);
            set_ram8(g, WRAM_FADE_PALETTE + 9u, ram8(g, WRAM_FADE_PALETTE + 9u) ^ 1u);
            set_ram16(g, WRAM_FADE_PALETTE + 5u, ram16(g, WRAM_FADE_PALETTE + 5u) + reg_read16(g, 0x7F80u));
            if (ram16(g, WRAM_FADE_PALETTE + 1u) >= 0x2000u) {
                set_ram16(g, WRAM_FADE_PALETTE + 7u, ram16(g, WRAM_FADE_PALETTE + 7u) + reg_read16(g, 0x7F80u));
            }
            add_ram16(g, WRAM_FADE_PALETTE + 1u, 8);
            add_ram8(g, WRAM_FADE_PALETTE + 4u, -1);
            if (ram8(g, WRAM_FADE_PALETTE + 4u) == 0u) {
                break;
            }
            value = ram16(g, WRAM_FADE_PALETTE + 1u);
        }
        set_ram8(g, WRAM_FADE_PALETTE + 1u, 0x80u);
        add_ram8(g, WRAM_FADE_PALETTE + 3u, -1);
    } while (ram8(g, WRAM_FADE_PALETTE + 3u) != 0u);
    reg_read8(g, 0x7F52u);
    if (ram16(g, WRAM_FADE_PALETTE + 5u) != rom16(g, CX4_SUM_ROM_DATA)) {
        add_ram8(g, WRAM_SCENE_VARS + 3u, 1);
    }
}

static void swap_cache_half(Game *g) {
    set_ram8(g, CACHE_HALF, ram8(g, CACHE_HALF) ^ 1u);
}

ROUTINE(cx4_check_program_pages) {
    set_ram8(g, CACHE_HALF, 0u);
    set_ram8(g, PAGE_NUMBER, 0u);
    set_ram8(g, ROUNDS_LEFT, 0x10u);
    set_ram8(g, PAGE_ENTRY, 0u);
    do {
        run_test_program(g, ram8(g, CACHE_HALF), ram8(g, PAGE_ENTRY));
        add_ram8(g, PAGE_ENTRY, 4);
        swap_cache_half(g);
        if (ram8(g, PAGE_NUMBER) != reg_read8(g, CX4_REGISTERS)) {
            add_ram8(g, TEST_ERRORS + TEST_PROGRAM_PAGES, 1);
            return;
        }
        add_ram8(g, PAGE_NUMBER, 1);
        add_ram8(g, ROUNDS_LEFT, -1);
    } while (ram8(g, ROUNDS_LEFT) != 0u);
}

ROUTINE(cx4_copy_rom_page) {
    while ((reg_read8(g, CX4_STATUS) & 0x40u) != 0u) {
        wait_a_little(g);
    }
    for (uint32_t i = 0u; i < 3u; i++) {
        reg_write8(g, CX4_ROM_SOURCE + i, ram8(g, ROM_PAGE_ADDRESS + i));
    }
    reg_write16(g, CX4_COPY_SIZE, 0x0800u);
    reg_write8(g, CX4_COPY_TARGET, 0u);
    reg_write8(g, CX4_COPY_TARGET + 1u, 0x60u);
    set_a8(g, 0u);
    cx4_start_dma(g);
}
