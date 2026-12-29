#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "board.h"
#include "chip.h"
#include "chip_registry.h"
#include "console.h"
#include "cpu.h"
#include "cx4.h"
#include "draw_lines.h"

#define MESSAGE_BYTES 1024u
#define ROUNDS 2048u
#define CLOCKS_A_ROUND 4096u
#define NOBODY 0xFFFFFFFFu

typedef struct {
    uint32_t hits;
    uint32_t same;
    uint32_t different;
    uint32_t endless;
    uint32_t tried;
    char message[MESSAGE_BYTES];
} Tally;

typedef struct {
    Console *console;
    Tally *tallies;
    const uint8_t *rom;
    uint32_t limit;
    uint32_t tries;
    uint32_t random;
    uint32_t frame;
    Cx4 start;
    Cx4 core;
} Checker;

static void say(Tally *tally, const char *format, ...) {
    size_t used = strlen(tally->message);
    va_list items;
    va_start(items, format);
    vsnprintf(tally->message + used, MESSAGE_BYTES - used, format, items);
    va_end(items);
}

static uint32_t roll(Checker *checker, uint32_t sides) {
    checker->random ^= checker->random << 13;
    checker->random ^= checker->random >> 17;
    checker->random ^= checker->random << 5;
    return checker->random % sides;
}

static bool finish(Cx4 *chip) {
    for (uint32_t i = 0u; i < ROUNDS; i++) {
        if (!chip->running && chip->dma_clocks == 0u) {
            return true;
        }
        cx4_run(chip, CLOCKS_A_ROUND);
    }
    return false;
}

static uint32_t compare(const Cx4 *want, const uint8_t *ram, const uint32_t *registers, uint32_t outputs, Tally *tally) {
    uint32_t found = 0u;
    for (uint32_t i = 0u; i < 16u; i++) {
        uint32_t got = registers[i] & CHIP_MASK;
        if ((outputs & CHIP_R(i)) != 0u && got != want->general[i]) {
            found++;
            if (tally) {
                say(tally, " r%u is %06X not %06X;", i, got, want->general[i]);
            }
        }
    }
    for (uint32_t i = 0u; i < CX4_RAM_BYTES; i++) {
        if (ram[i] != want->ram[i]) {
            found++;
            if (tally && found < 12u) {
                say(tally, " RAM %04X is %02X not %02X;", 0x6000u + i, ram[i], want->ram[i]);
            }
        }
    }
    return found;
}

static void check_job(Checker *checker, uint32_t number, bool random) {
    const ChipEntry *entry = &chip_registry[number];
    Tally *tally = &checker->tallies[number];
    uint8_t ram[CHIP_RAM_BYTES];
    Chip chip = {.ram = ram, .rom = checker->rom};
    checker->core = checker->start;
    if (!finish(&checker->core)) {
        tally->endless++;
        return;
    }
    memcpy(ram, checker->start.ram, sizeof(ram));
    memcpy(chip.r, checker->start.general, sizeof(chip.r));
    entry->run(&chip);
    if (compare(&checker->core, ram, chip.r, entry->outputs, NULL) == 0u) {
        tally->same++;
        return;
    }
    if (tally->different++ == 0u) {
        say(tally, "frame %u%s:", checker->frame, random ? ", random state" : "");
        compare(&checker->core, ram, chip.r, entry->outputs, tally);
        say(tally, " given");
        for (uint32_t i = 0u; i < 16u; i++) {
            say(tally, " %06X", checker->start.general[i]);
        }
    }
}

static uint32_t new_word(Checker *checker, uint32_t old) {
    uint32_t word = roll(checker, 0x1000000u);
    switch (roll(checker, 6u)) {
    case 0u: return word;
    case 1u: return word & 0xFFu;
    case 2u: return word & 0x1FFu;
    case 3u: return (word & 0xFFFFu) ^ ((word & 0x10000u) ? 0xFF0000u : 0u);
    case 4u: return 0u;
    default: return (old + word % 33u - 16u) & CHIP_MASK;
    }
}

static void change(Checker *checker) {
    for (uint32_t times = roll(checker, 4u) + 1u; times > 0u; times--) {
        uint32_t *word = &checker->start.general[roll(checker, 16u)];
        *word = new_word(checker, *word);
    }
    for (uint32_t times = roll(checker, 6u); times > 0u; times--) {
        checker->start.ram[roll(checker, CX4_RAM_BYTES)] = (uint8_t)roll(checker, 256u);
    }
}

static void borrow(Checker *checker, const Cx4 *chip, uint32_t base) {
    uint32_t number = roll(checker, chip_registry_count);
    Tally *tally = &checker->tallies[number];
    uint32_t words = (chip_registry[number].address - base) / 2u;
    if (tally->hits > 0u || tally->tried >= checker->tries) {
        return;
    }
    tally->tried++;
    checker->start = *chip;
    checker->start.page = (uint16_t)(words / CX4_PAGE_WORDS);
    checker->start.pc = (uint8_t)words;
    change(checker);
    check_job(checker, number, true);
}

static void check_start(Checker *checker, const Cx4 *chip) {
    uint32_t base = chip->ports[0x09u] | ((uint32_t)chip->ports[0x0Au] << 8) | ((uint32_t)chip->ports[0x0Bu] << 16);
    uint32_t address = base + chip->page * 0x200u + chip->pc * 2u;
    if (chip_registry_count > 0u) {
        borrow(checker, chip, base);
    }
    for (uint32_t i = 0u; i < chip_registry_count; i++) {
        Tally *tally = &checker->tallies[i];
        if (chip_registry[i].address != address) {
            continue;
        }
        tally->hits++;
        if (tally->hits > checker->limit && tally->hits % 64u != 0u) {
            return;
        }
        checker->start = *chip;
        check_job(checker, i, false);
        for (uint32_t j = 0u; j < 8u && tally->tried < checker->tries; j++) {
            tally->tried++;
            checker->start = *chip;
            change(checker);
            check_job(checker, i, true);
        }
        return;
    }
}

Checker *chip_new(const uint8_t *rom, uint32_t rom_size, uint32_t limit, uint32_t tries, uint32_t seed) {
    Checker *checker = calloc(1u, sizeof(*checker));
    checker->console = console_new(rom, rom_size);
    checker->rom = rom;
    checker->tallies = calloc(chip_registry_count + 1u, sizeof(*checker->tallies));
    checker->limit = limit;
    checker->tries = tries;
    checker->random = seed | 1u;
    draw_lines = false;
    return checker;
}

void chip_free(Checker *checker) {
    console_free(checker->console);
    free(checker->tallies);
    free(checker);
}

uint8_t *chip_work_ram(const Checker *checker) {
    return checker->console->snes->ram;
}

static void step(Checker *checker) {
    Snes *snes = checker->console->snes;
    const Cx4 *chip = &((Board *)snes->cart)->chip;
    bool running = chip->running;
    cpu_runOpcode(snes->cpu);
    if (!running && chip->running) {
        check_start(checker, chip);
    }
}

void chip_frame(Checker *checker, uint32_t buttons) {
    Snes *snes = checker->console->snes;
    snes->input1->currentState = (uint16_t)buttons;
    while (snes->inVblank) {
        step(checker);
    }
    uint32_t frame = snes->frames;
    while (!snes->inVblank && frame == snes->frames) {
        step(checker);
    }
    checker->frame++;
}

void chip_tally(const Checker *checker, uint32_t number, uint32_t *counts, char *message) {
    const Tally *tally = &checker->tallies[number];
    counts[0] = tally->hits;
    counts[1] = tally->same;
    counts[2] = tally->different;
    counts[3] = tally->endless;
    counts[4] = tally->tried;
    memcpy(message, tally->message, MESSAGE_BYTES);
}
